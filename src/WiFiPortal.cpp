#include "WiFiPortal.h"
#include <WiFi.h>
#include <Preferences.h>

#define WIFI_CONNECT_TIMEOUT_MS 8000
#define WIFI_POLL_INTERVAL_MS   500
#define RSSI_NOT_VISIBLE        -999

// WHAT: Constructor binding references (_tft, _cfg) to global instances and setting HTTP port 80.
// WHEN: Runs once at global initialization before setup().
// HOW:  Stores references in _tft and _cfg and configures WebServer on port 80.
// WITH: tftRef (TFT_eSPI instance), cfgRef (RadioConfig instance).
WiFiPortal::WiFiPortal(TFT_eSPI& tftRef, RadioConfig& cfgRef)
    : _tft(tftRef), _cfg(cfgRef), _server(80) {}

// WHAT: Loads all 10 stored SSID/password pairs from NVS ("wifi_cfg") into _creds[].
// WHEN: Called at the start of connectOrStartBeacon() and before rendering Wi-Fi slots.
// HOW:  Reads keys s_0..s_9 and p_0..p_9 from read-only NVS namespace "wifi_cfg".
// WITH: Uses internal _creds[] array.
void WiFiPortal::loadCredentials() {
    Preferences prefs;
    prefs.begin("wifi_cfg", true);
    for (int i = 0; i < MAX_CREDS; i++) {
        _creds[i].ssid = prefs.getString(("s_" + String(i)).c_str(), "");
        _creds[i].pass = prefs.getString(("p_" + String(i)).c_str(), "");
    }
    prefs.end();
}

// WHAT: Writes one SSID/password pair to NVS and mirrors it into _creds[slot].
// WHEN: Called on HTTP POST /save in setupRoutes().
// HOW:  Validates slot bounds and writes s_<slot> and p_<slot> to NVS.
// WITH: slot (0..MAX_CREDS-1), ssid (network name), pass (network password).
void WiFiPortal::saveCredential(int slot, const String& ssid, const String& pass) {
    if (slot < 0 || slot >= MAX_CREDS) return;
    Preferences prefs;
    prefs.begin("wifi_cfg", false);
    prefs.putString(("s_" + String(slot)).c_str(), ssid);
    prefs.putString(("p_" + String(slot)).c_str(), pass);
    prefs.end();
    _creds[slot].ssid = ssid;
    _creds[slot].pass = pass;
}

// WHAT: Deletes one Wi-Fi slot from NVS and clears its RAM struct entry.
// WHEN: Called on HTTP GET /delete in setupRoutes().
// HOW:  Removes s_<slot> and p_<slot> keys from NVS and clears _creds[slot].
// WITH: slot (0..MAX_CREDS-1).
void WiFiPortal::deleteCredential(int slot) {
    if (slot < 0 || slot >= MAX_CREDS) return;
    Preferences prefs;
    prefs.begin("wifi_cfg", false);
    prefs.remove(("s_" + String(slot)).c_str());
    prefs.remove(("p_" + String(slot)).c_str());
    prefs.end();
    _creds[slot].ssid = "";
    _creds[slot].pass = "";
}

// WHAT: Wipes all 10 Wi-Fi credentials from NVS and RAM.
// WHEN: Called when user triggers Wi-Fi reset / beacon launch.
// HOW:  Clears "wifi_cfg" NVS namespace and resets _creds[] entries.
// WITH: Uses internal _creds[] array.
void WiFiPortal::clearAllCredentials() {
    Preferences prefs;
    prefs.begin("wifi_cfg", false);
    prefs.clear();
    prefs.end();
    for (int i = 0; i < MAX_CREDS; i++) {
        _creds[i].ssid = "";
        _creds[i].pass = "";
    }
}

// WHAT: Returns true if at least one slot in _creds[] contains an SSID.
// WHEN: Called by connectOrStartBeacon() to decide whether to attempt STA connection.
// HOW:  Scans _creds[0..MAX_CREDS-1] for any non-empty SSID string.
// WITH: Returns bool (true if >= 1 credential exists).
bool WiFiPortal::hasAnyCredential() const {
    for (int i = 0; i < MAX_CREDS; i++) {
        if (_creds[i].ssid.length() > 0) return true;
    }
    return false;
}

// WHAT: Scans nearby 2.4 GHz networks and builds HTML <option> tags in _scannedOptionsHtml.
// WHEN: Called during portal startup and on HTTP GET /rescan.
// HOW:  Runs WiFi.scanNetworks(), formats SSID + RSSI options, and frees scan buffer.
// WITH: Populates _scannedOptionsHtml String.
void WiFiPortal::scanNetworks() {
    int n = WiFi.scanNetworks();
    _scannedOptionsHtml = (n <= 0) ? "<option value=''>No networks found</option>" : "";
    for (int i = 0; i < n; i++) {
        String net = WiFi.SSID(i);
        if (net.length() > 0) {
            _scannedOptionsHtml += "<option value='" + net + "'>" + net + " (" + String(WiFi.RSSI(i)) + " dBm)</option>";
        }
    }
    WiFi.scanDelete();
}

// WHAT: Connects to the strongest-RSSI saved network first, falling back to SoftAP beacon.
// WHEN: Called once during setup() in main.cpp.
// HOW:  Scans visible APs, ranks saved slots by best RSSI descending, and tries strongest first.
// WITH: apName (open SoftAP SSID used if no saved network connects).
bool WiFiPortal::connectOrStartBeacon(const char* apName) {
    loadCredentials();
    if (hasAnyCredential()) {
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);

        int slotRssi[MAX_CREDS];
        int order[MAX_CREDS];
        for (int i = 0; i < MAX_CREDS; i++) {
            slotRssi[i] = RSSI_NOT_VISIBLE;
            order[i] = i;
        }

        int found = WiFi.scanNetworks();
        for (int s = 0; s < found; s++) {
            String scannedSsid = WiFi.SSID(s);
            int rssi = WiFi.RSSI(s);
            for (int i = 0; i < MAX_CREDS; i++) {
                if (_creds[i].ssid.length() > 0 && _creds[i].ssid == scannedSsid && rssi > slotRssi[i]) {
                    slotRssi[i] = rssi;
                }
            }
        }
        WiFi.scanDelete();

        for (int i = 0; i < MAX_CREDS - 1; i++) {
            for (int j = i + 1; j < MAX_CREDS; j++) {
                if (slotRssi[order[j]] > slotRssi[order[i]]) {
                    int tmp = order[i];
                    order[i] = order[j];
                    order[j] = tmp;
                }
            }
        }

        for (int k = 0; k < MAX_CREDS; k++) {
            int idx = order[k];
            if (_creds[idx].ssid.length() == 0) continue;
            Serial.printf("[WIFI] Trying Slot %d: %s (RSSI: %d dBm)\n",
                          idx + 1, _creds[idx].ssid.c_str(), slotRssi[idx]);
            WiFi.begin(_creds[idx].ssid.c_str(), _creds[idx].pass.c_str());
            WiFi.setTxPower(WIFI_POWER_15dBm);
            unsigned long start = millis();
            while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
                delay(WIFI_POLL_INTERVAL_MS);
                Serial.print(".");
            }
            if (WiFi.status() == WL_CONNECTED) {
                Serial.printf("\n[WIFI] Connected to %s! IP: %s\n",
                              _creds[idx].ssid.c_str(), WiFi.localIP().toString().c_str());
                startWebServer();
                return true;
            }
            WiFi.disconnect(true);
            delay(200);
        }
    }

    WiFi.mode(WIFI_AP_STA);
    scanNetworks();
    WiFi.softAP(apName, NULL);
    delay(200);
    IPAddress apIP = WiFi.softAPIP();
    displayBeaconScreen(apName, apIP);

    _dnsServer.start(53, "*", apIP);
    setupRoutes();
    _server.begin();

    while (true) {
        _dnsServer.processNextRequest();
        _server.handleClient();
        delay(5);
    }
    return false;
}
// END OF FILE
