#pragma once
#include "desk.h"
#include <memory>
#include <cstdlib>
#include <esp_http_client.h>

namespace https {
struct Response {
    std::unique_ptr<char[], decltype(&free)> data{nullptr, free};
    const size_t limit;
    size_t capacity = 0;
    explicit Response(size_t size = 4096) : limit(size) {}
    ~Response() { close(); }
    void close();
    size_t used = 0;
    bool overflow = false;
    unsigned retry = 0;
    int request(const char* url, const char* ca, esp_http_client_method_t method = HTTP_METHOD_GET,
                const char* bearer = nullptr, const char* form = nullptr,
                const desk::Counter* source = nullptr);

  private:
    esp_http_client_handle_t client = nullptr;
};
} // namespace https
