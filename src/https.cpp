#include "device.h"
#include "https.h"
#include <algorithm>

namespace https {
namespace {
esp_err_t collect(esp_http_client_event_t* e) {
    auto& buf = *static_cast<Response*>(e->user_data);
    if (e->event_id == HTTP_EVENT_ON_HEADER && !strcasecmp(e->header_key, "Retry-After"))
        desk::decimal(e->header_value, 2147483, buf.retry);
    if (e->event_id != HTTP_EVENT_ON_DATA) return ESP_OK;
    if (buf.overflow || size_t(e->data_len) >= buf.limit - buf.used) {
        buf.overflow = true;
        return ESP_FAIL;
    }
    // TLS needs large contiguous blocks during certificate verification.
    // Allocate the body only after the handshake. Grow chunked responses in 4 KiB steps.
    size_t needed = buf.used + e->data_len + 1;
    if (needed > buf.capacity) {
        size_t next = std::min(buf.limit, (needed + 4095) & ~size_t(4095));
        auto length = esp_http_client_get_content_length(e->client);
        if (length > 0 && uint64_t(length) < buf.limit && size_t(length) >= needed - 1)
            next = length + 1;
        auto grown = static_cast<char*>(realloc(buf.data.get(), next));
        if (!grown) {
            Serial.printf("[data] no buffer: need=%u largest=%u\n", next,
                          heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
            buf.overflow = true;
            return ESP_FAIL;
        }
        buf.data.release();
        buf.data.reset(grown);
        buf.capacity = next;
    }
    memcpy(buf.data.get() + buf.used, e->data, e->data_len);
    buf.used += e->data_len;
    return ESP_OK;
}
} // namespace

void Response::close() {
    if (client) esp_http_client_cleanup(client);
    client = nullptr;
}

int Response::request(const char* url, const char* ca, esp_http_client_method_t method,
                      const char* bearer, const char* form, const desk::Counter* source) {
    uint32_t started = millis();
    data.reset();
    capacity = 0;
    used = retry = 0;
    overflow = false;
    // Reuse only the authenticated player's connection. A different host must
    // never inherit the Authorization header or its TLS configuration.
    constexpr char origin[] = "https://api.spotify.com/";
    if (bearer && strncmp(url, origin, sizeof origin - 1)) return 0;
    bool player = bearer != nullptr;
    if (!player) close();
    if (client) {
        if (esp_http_client_set_url(client, url) != ESP_OK ||
            esp_http_client_set_method(client, method) != ESP_OK) {
            close();
            return 0;
        }
    } else {
        esp_http_client_config_t config = {};
        config.url = url;
        config.timeout_ms = player ? 5000 : 12000;
        config.disable_auto_redirect = true;
        config.max_authorization_retries = -1;
        config.method = method;
        config.cert_pem = ca;
        config.event_handler = collect;
        config.user_data = this;
        config.user_agent = "CYD-Studio/2";
        config.buffer_size = 1024;
        config.buffer_size_tx = bearer ? 2048 : 1024;
        client = esp_http_client_init(&config);
        if (!client) return 0;
    }
    bool ready = true;
    if (source && source->source == desk::Twitch) {
        char auth[144];
        snprintf(auth, sizeof auth, "Bearer %s", source->secret);
        ready = esp_http_client_set_header(client, "Client-Id", source->client) == ESP_OK &&
                esp_http_client_set_header(client, "Authorization", auth) == ESP_OK;
    }
    if (source && source->source == desk::Youtube)
        ready = esp_http_client_set_header(client, "X-Goog-Api-Key", source->secret) == ESP_OK;
    if (bearer) ready = esp_http_client_set_header(client, "Authorization", bearer) == ESP_OK;
    if (form)
        ready = esp_http_client_set_header(client, "Content-Type",
                                           "application/x-www-form-urlencoded") == ESP_OK &&
                esp_http_client_set_post_field(client, form, strlen(form)) == ESP_OK;
    esp_err_t err = ready ? esp_http_client_perform(client) : ESP_FAIL;
    int status = esp_http_client_get_status_code(client);
    bool complete = err == ESP_OK && !overflow && esp_http_client_is_complete_data_received(client);
    if (!player || !complete || status < 200 || status >= 300) close();
    if (data) data[used] = 0;
    Serial.printf("[%s] method=%d HTTP %d %s bytes=%u complete=%d free8=%u max8=%u ms=%u\n",
                  player ? "player" : "data", method, status, esp_err_to_name(err), used, complete,
                  heap_caps_get_free_size(MALLOC_CAP_8BIT),
                  heap_caps_get_largest_free_block(MALLOC_CAP_8BIT), millis() - started);
    // ESP-IDF 4.4 can return MAX_REDIRECT on 4xx with auto-redirect disabled.
    // The status and Retry-After header remain valid. Never use a partial success body.
    if (status >= 400 && status <= 599) return status;
    return complete ? status : 0;
}
} // namespace https
