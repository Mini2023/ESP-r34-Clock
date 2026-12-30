#pragma once
#include <atomic>
#include <cstring>

namespace ui {
constexpr char DefaultLanguage[] = "en";

// Read by both the HTTP task and the renderer. The flag is the only mutable
// state. Text and lookup arrays stay in flash, with no runtime string keys.
inline std::atomic<bool>& german() {
    static std::atomic<bool> de{false};
    return de;
}
inline const char* language() {
    return german() ? "de" : DefaultLanguage;
}
inline bool validLanguage(const char* code) {
    return !strcmp(code, DefaultLanguage) || !strcmp(code, "de");
}

// Start in English unless this device has an explicit, saved German choice.
template <typename Store> void loadLanguage(Store& prefs, bool ready) {
    german() = false;
    if (!ready) return;
    if (prefs.isKey("lang")) {
        char code[3] = {};
        // A failed read must not overwrite a user's saved preference.
        if (!prefs.getString("lang", code, sizeof code)) return;
        if (validLanguage(code)) {
            german() = !strcmp(code, "de");
            return;
        }
    }
    prefs.putString("lang", DefaultLanguage);
}

struct Text {
    const char* en;
    const char* de;
    const char* operator()() const { return german() ? de : en; }
};

// Shared labels and product names
constexpr char timer[] = "Pomodoro";
constexpr char spotify[] = "Spotify";
constexpr char display[] = "Display";
constexpr char dashboard[] = "Dashboard";
constexpr char qr[] = "QR";
constexpr char ok[] = "OK";
constexpr char reset[] = "Reset";
constexpr char hold[] = "Pause";
constexpr char start[] = "Start";
constexpr char limit[] = "Limit   %u %%";
constexpr char autoCast[] = "Auto / ";
constexpr char autoTime[] = "Auto  %u s";
constexpr char cpuGpu[] = "CPU + GPU";
constexpr char btcEur[] = "Bitcoin  /  EUR";
constexpr char btcUsd[] = "Bitcoin  /  USD";

// Menus and modes
constexpr Text pixel{"Pixel clock", "Pixeluhr"};
constexpr Text weather{"Weather", "Wetter"};
constexpr Text live{"Live counter", "Live-Counter"};
constexpr Text usb{"USB / View", "USB / Ansicht"};
constexpr Text media{"Media", "Medien"};
constexpr Text error{"Error", "Fehler"};
constexpr Text look{"Style & cast", "Design & Figuren"};
constexpr Text grid{"Quick select", "Schnellwahl"};
constexpr Text night{"Night light", "Abendlicht"};
constexpr Text home{"Home network", "Heimnetz"};
constexpr Text active{"Active", "Aktiv"};
constexpr Text enable{"Enable", "Aktivieren"};
constexpr Text save{"Save", "Speichern"};
constexpr Text checkTime{"Check times", "Zeit pruefen"};
constexpr Text to{"To", "Bis"};
constexpr Text from{"From", "Ab"};
constexpr Text erase{"Delete", "Loeschen"};
constexpr Text light{"Light  %u %%", "Licht  %u %%"};
constexpr Text rotation{"Rotate  %d", "Drehung  %d"};
constexpr Text invert{"Invert colors", "Invertieren"};
constexpr Text network{"Network & QR", "Netzwerk & QR"};
constexpr Text lang{"Language  EN", "Sprache  DE"};
constexpr Text design{"Style", "Design"};
constexpr Text off{"Off", "Aus"};
constexpr Text calibrate{"Calibrate touch", "Touch kalibrieren"};
constexpr Text cross{"Tap the cross", "Auf das Kreuz tippen"};
constexpr Text item{"No.  %s  /  %u", "Nr.  %s  /  %u"};
constexpr Text postal{"Postcode   %-5s", "PLZ   %-5s"};
constexpr Text mediaCount{"Media  %u/%u", "Medien  %u/%u"};
constexpr Text tiles[] = {
    {"Clock", "Pixeluhr"}, weather, {timer, timer}, {"Counter", "Counter"}, {"USB", "USB"},
    {spotify, spotify},    media,
};
constexpr Text styles[] = {
    {"Night", "Nacht"},       {"Classic", "Klassik"}, {"Sakura", "Sakura"}, {"Blue", "Blau"},
    {"Aurora", "Polarlicht"}, {"Clouds", "Wolken"},   {"White", "Weiss"},   {"Harbor", "Hafen"},
};
constexpr Text casts[] = {
    {"Auto", "Auto"},     {"Original", "Original"}, {"Blue", "Blau"}, {"Star Guild", "Sternengilde"},
    {"Campus", "Campus"}, {"Pearl", "Perle"},
};

// Network and pairing
constexpr Text manual{"Join manually", "Manuell verbinden"};
constexpr Text connected{"Connected", "Verbunden"};
constexpr Text expired{"Code expired", "Code abgelaufen"};
constexpr Text password{"Password", "Passwort"};
constexpr Text then{"Then tap Dashboard", "Dann Dashboard tippen"};
constexpr Text pin{"One-time PIN / 2 min", "Einmalcode  /  2 min"};
constexpr Text first{"1. Wi-Fi code below", "1. WLAN-Code unten"};
constexpr Text second{"2. Scan this", "2. Diesen Code"};
constexpr Text scan{"code", "scannen"};
constexpr Text ap{"Join device", "Geraete-WLAN"};
constexpr Text connect{"Wi-Fi", "verbinden"};
constexpr Text wifiCode{"Wi-Fi code", "WLAN-Code"};
constexpr Text qrName{"QR by name", "QR mit Name"};
constexpr Text qrIp{"QR by IP", "QR mit IP"};
constexpr Text back{"Back", "Zurueck"};
constexpr Text newCode{"New code", "Neuer Code"};
constexpr Text close{"Close", "Schliessen"};

// Media
constexpr Text prev{"< Prev", "< Zurueck"};
constexpr Text next{"Next >", "Vor >"};
constexpr Text resume{"Resume", "Weiter"};
constexpr Text speed{"Speed  %u.%02ux", "Tempo  %u,%02ux"};
constexpr Text autoOff{"Auto off", "Auto aus"};
constexpr Text pick{"Pick number", "Nr. waehlen"};
constexpr Text more{"Add GIFs in the dashboard", "Weitere GIFs im Dashboard"};
constexpr Text noCard{"No SD card", "Keine SD-Karte"};
constexpr Text readFail{"Read error - upload again", "Lesefehler - erneut hochladen"};
constexpr Text homeDash{"Home dashboard", "Dashboard im Heimnetz"};
constexpr Text tapQR{"Tap and choose QR", "Antippen und QR waehlen"};
constexpr Text joinAp{"Join CYD-Display", "Mit CYD-Display verbinden"};
constexpr Text setupWifi{"Set up Wi-Fi in the dashboard", "Heimnetz im Dashboard einrichten"};
constexpr Text storage{"Storage error", "Speicherfehler"};
constexpr Text badFile{"Bad file - upload again", "Datei defekt - neu hochladen"};
constexpr Text sdReady{"SD ready for uploads", "SD bereit zum Upload"};
constexpr Text ready{"Ready for uploads", "Bereit zum Upload"};

// Clock and timer
constexpr Text h12{"12 hours", "12 Stunden"};
constexpr Text h24{"24 hours", "24 Stunden"};
constexpr Text utc{"Time zone  /  UTC", "Zeitzone  /  UTC"};
constexpr Text berlin{"Time zone  /  Berlin", "Zeitzone  /  Berlin"};
constexpr Text seconds{"Seconds", "Sekunden"};
constexpr Text dateFmt{"%s   %02d/%02d%s", "%s   %02d.%02d.%s"};
constexpr Text date{"Date", "Datum"};
constexpr Text setClock{"Tap > QR to set time", "Tippen > QR zum Stellen"};
constexpr Text swipe{"Tap   /   Swipe", "Tippen   /   Wischen"};
constexpr Text setup{"Set up  >  QR", "Zum Einrichten  >  QR"};
constexpr Text focus{"Focus", "Fokus"};
constexpr Text rest{"Break", "Erholung"};
constexpr Text focusTime{"Focus  %u min", "Fokus  %u min"};
constexpr Text restTime{"Break  %u min", "Pause  %u min"};
constexpr Text startFocus{"Start focus", "Fokus starten"};
constexpr Text startRest{"Start break", "Pause starten"};
constexpr Text restDone{"Break complete!", "Pause geschafft!"};
constexpr Text focusDone{"Focus complete!", "Fokus geschafft!"};
constexpr Text go{">   Resume", ">   Fortsetzen"};
constexpr Text pause{"II   Pause", "II   Anhalten"};
constexpr Text begin{">   Start focus", ">   Fokus starten"};
constexpr Text days[] = {
    {"Sun", "So"}, {"Mon", "Mo"}, {"Tue", "Di"}, {"Wed", "Mi"},
    {"Thu", "Do"}, {"Fri", "Fr"}, {"Sat", "Sa"},
};

// Data, USB and Spotify
constexpr Text reload{"Reload", "Neu laden"};
constexpr Text stampOn{"Timestamp on", "Zeitstempel an"};
constexpr Text stampOff{"Timestamp off", "Zeitstempel aus"};
constexpr Text source{"Set source in dashboard", "Quelle im Dashboard"};
constexpr Text coverOn{"Cover on", "Cover an"};
constexpr Text coverOff{"Cover off", "Cover aus"};
constexpr Text controls{"Previous, play and next", "Zurueck, Play und Weiter"};
constexpr Text fullScreen{"in full screen", "direkt im Vollbild"};
constexpr Text ram{"RAM view", "RAM im Fokus"};
constexpr Text alternate{"Switch every 5 s", "Wechsel alle 5 s"};
constexpr Text waitPC{"Waiting for PC data", "Warte auf PC-Daten"};
constexpr Text providers[] = {
    live,
    {"GitHub stars", "GitHub Stars"},
    {"Bitcoin", "Bitcoin"},
    {"YouTube subs", "YouTube Abos"},
    {"Twitch followers", "Twitch Follower"},
};
constexpr Text counterState[] = {
    {"Pick source in dashboard", "Quelle im Dashboard waehlen"},
    {"Offline", "Offline"},
    {"Sync clock", "Uhr synchronisieren"},
    {"Updating ...", "Aktualisiere ..."},
    {"", ""},
    {"Not found", "Nicht gefunden"},
    {"Update failed", "Abruf fehlgeschlagen"},
    {"Low memory", "Zu wenig Speicher"},
};
constexpr Text spotifyState[] = {
    {"Link in dashboard", "Im Dashboard verbinden"},
    {"Connect to home Wi-Fi", "Heim-WLAN verbinden"},
    {"Sync clock", "Uhr synchronisieren"},
    {"Connecting ...", "Verbinde ..."},
    {"Play music in Spotify", "In Spotify Musik starten"},
    {"", ""},
    {"Access denied", "Zugriff verweigert"},
    {"Spotify rate limit", "Spotify-Limit erreicht"},
    {"Connection failed", "Verbindung fehlgeschlagen"},
    {"Reconnect", "Erneut verbinden"},
    {"Storage error", "Speicherfehler"},
    {"Low memory", "Zu wenig Speicher"},
};

// Weather
constexpr Text refresh{"Update weather", "Wetter aktualisieren"};
constexpr Text location{"German postcode", "Ort per PLZ  /  DE"};
constexpr Text fahrenheit{"Degrees Fahrenheit", "Grad Fahrenheit"};
constexpr Text celsius{"Degrees Celsius", "Grad Celsius"};
constexpr Text wind{"Wind %u km/h    Humidity %u%%", "Wind %u km/h    Feuchte %u%%"};
constexpr Text updated{"Updated %02d/%02d  %02d:%02d", "Stand %02d.%02d.  %02d:%02d"};
constexpr Text sunny{"Sunny", "Sonnig"};
constexpr Text clear{"Clear", "Klar"};
constexpr Text fair{"Mostly clear", "Fast klar"};
constexpr Text cloudy{"Partly cloudy", "Wolkig"};
constexpr Text overcast{"Overcast", "Bedeckt"};
constexpr Text fog{"Fog", "Nebel"};
constexpr Text drizzle{"Drizzle", "Nieselregen"};
constexpr Text snow{"Snow", "Schnee"};
constexpr Text storm{"Thunderstorm", "Gewitter"};
constexpr Text showers{"Showers", "Schauer"};
constexpr Text rain{"Rain", "Regen"};
constexpr Text mixed{"Changeable", "Wechselhaft"};
constexpr Text weatherState[] = {
    {"Tap to enter postcode", "Tippen und PLZ eingeben"},
    {"Connect to home Wi-Fi", "Heim-WLAN verbinden"},
    {"Sync clock", "Uhr synchronisieren"},
    {"Updating ...", "Aktualisiere ..."},
    {"", ""},
    {"Place not found", "Ort nicht gefunden"},
    {"Update failed", "Abruf fehlgeschlagen"},
    {"Low memory", "Zu wenig Speicher"},
};

// HTTP responses
constexpr Text longStatus{"Status too long.", "Status zu lang."};
constexpr Text noCover{"No cover.", "Kein Cover."};
constexpr Text badInput{"Invalid input.", "Ungültige Eingabe."};
constexpr Text checkLogin{"Check the input or restart sign-in.",
                          "Eingabe prüfen oder Anmeldung neu starten."};
constexpr Text signIn{"Please sign in.", "Bitte anmelden."};
constexpr Text badAction{"Invalid action.", "Ungültige Aktion."};
constexpr Text saveFailed{"Could not save.", "Speichern fehlgeschlagen."};
constexpr Text badCode{"Code expired or incorrect.", "Code abgelaufen oder Eingabe falsch."};
constexpr Text forbidden{"Action not allowed.", "Aktion nicht freigegeben."};
constexpr Text badSetting{"Invalid setting. Check your input.",
                          "Ungültige Einstellung. Bitte die Eingaben prüfen."};
constexpr Text writeSetting{"Could not save setting.", "Einstellung konnte nicht gespeichert werden."};
constexpr Text badWifi{"Invalid Wi-Fi name or password.", "SSID oder WLAN-Passwort ungültig."};
constexpr Text badValue{"Invalid value.", "Ungültiger Wert."};
constexpr Text range{"Value out of range.", "Wert außerhalb des Bereichs."};
constexpr Text writeSettings{"Could not save settings.",
                             "Einstellungen konnten nicht gespeichert werden."};
constexpr Text noMedia{"No media.", "Kein Medium."};
constexpr Text unreadable{"Cannot read file.", "Datei nicht lesbar."};
constexpr Text noStorage{"No storage available.", "Kein Speicher verfügbar."};
constexpr Text missingMedia{"Missing media data.", "Mediendaten fehlen."};
constexpr Text libraryFull{"SD library full.", "SD-Bibliothek voll."};
constexpr Text noDir{"SD folder unavailable.", "SD-Verzeichnis nicht verfügbar."};
constexpr Text locked{"Temporary file locked.", "Temporäre Datei gesperrt."};
constexpr Text space{"Not enough space alongside the current file.",
                     "Nicht genug Platz neben der aktuellen Datei."};
constexpr Text noTemp{"Temporary file unavailable.", "Temporäre Datei nicht verfügbar."};
constexpr Text integrity{"Transfer or integrity check failed.",
                         "Übertragung oder Integritätsprüfung fehlgeschlagen."};
constexpr Text replace{"Could not replace the file.", "Datei konnte nicht ersetzt werden."};
constexpr Text required{"Sign-in required.", "Anmeldung erforderlich."};
constexpr Text unlock{"Please unlock the device.", "Bitte Gerät entsperren."};
constexpr Text unknown{"Unknown address.", "Unbekannte Adresse."};
} // namespace ui
