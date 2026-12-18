#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "wifi_manager.h"
#include "credentials.h"
#include "config.h"

static bool synced;
bool WifiManager::ready() { return WiFi.status() == WL_CONNECTED && synced; }

bool WifiManager::connectAndSync() {
    if (!wifiName[0] || strcmp(wifiName,"YOUR_WIFI_SSID") == 0) {
        Serial.println("Set Wi-Fi credentials in include/secrets.h.");
        return false;
    }
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    for (unsigned attempt=1; WiFi.status()!=WL_CONNECTED && attempt<=3; ++attempt) {
        Serial.printf("Wi-Fi attempt %u/3\n", attempt);
        WiFi.begin(wifiName,wifiPassword);
        uint32_t start = millis();
        while (WiFi.status()!=WL_CONNECTED && millis()-start < WIFI_TIMEOUT_MS) delay(50);
        if (WiFi.status()!=WL_CONNECTED) WiFi.disconnect();
    }
    if (WiFi.status()!=WL_CONNECTED) {
        Serial.println("Wi-Fi connection failed. Check 2.4 GHz network and credentials.");
        return false;
    }
    Serial.print("Wi-Fi IP ");
    Serial.println(WiFi.localIP());
    configTime(0,0,"time.google.com","pool.ntp.org");
    uint32_t start = millis();
    while (time(nullptr)<1735689600 && millis()-start<TIME_SYNC_TIMEOUT_MS) delay(100);
    synced = time(nullptr)>=1735689600;
    Serial.println(synced ? "Clock ready for HTTPS." : "Time sync failed. Check Internet and NTP.");
    return ready();
}
