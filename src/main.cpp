#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <esp_timer.h>
#include "config.h"
#include "mock_feeds.h"
#include "sensors.h"

extern const uint8_t pageStart[] asm("_binary_web_index_html_start");
extern const uint8_t pageEnd[] asm("_binary_web_index_html_end");

namespace {
WebServer http(80);
WebSocketsServer sockets(81);
Readings latest;
constexpr uint32_t historyInterval = 300;
constexpr size_t historyCapacity = 86400 / historyInterval;
struct Point {
    uint32_t time;
    float front, back;
};
Point history[historyCapacity];
size_t nextPoint = 0, pointCount = 0;
uint32_t lastBucket = UINT32_MAX;
bool apStarted = false, wasConnected = false;
uint32_t disconnectedSince = 0, lastApAttempt = 0;

void startAp() {
    lastApAttempt = millis();
    WiFi.mode(WIFI_SSID[0] ? WIFI_AP_STA : WIFI_AP);
    apStarted = WiFi.softAP(AP_SSID, AP_PASSWORD);
    if (apStarted) {
        Serial.printf("AP: %s  http://%s/\n", AP_SSID, WiFi.softAPIP().toString().c_str());
    } else {
        Serial.println("Blad uruchamiania AP");
    }
}

void updateNetwork() {
    const bool connected = WiFi.status() == WL_CONNECTED;
    if (connected && !wasConnected) {
        Serial.printf("Wi-Fi: http://%s/\n", WiFi.localIP().toString().c_str());
    }
    if (!connected && wasConnected) disconnectedSince = millis();
    wasConnected = connected;
    if (!connected && !apStarted && millis() - disconnectedSince >= 15000 &&
        millis() - lastApAttempt >= 15000) startAp();
}

String address() {
    if (WiFi.status() == WL_CONNECTED) return WiFi.localIP().toString();
    if (apStarted) return WiFi.softAPIP().toString();
    return "Laczenie Wi-Fi...";
}

void recordHistory() {
    const uint32_t bucket = latest.uptimeS / historyInterval;
    if (bucket == lastBucket) return;
    lastBucket = bucket;
    history[nextPoint] = {latest.uptimeS, latest.frontC, latest.backC};
    nextPoint = (nextPoint + 1) % historyCapacity;
    if (pointCount < historyCapacity) ++pointCount;
}

String jsonNumber(float value) {
    return isfinite(value) ? String(value, 1) : String("null");
}

String readingsJson() {
    String json;
    json.reserve(124);
    json = "{\"uptimeS\":";
    json += latest.uptimeS;
    json += ",\"frontC\":" + jsonNumber(latest.frontC);
    json += ",\"backC\":" + jsonNumber(latest.backC);
    json += ",\"humidityPct\":" + jsonNumber(latest.humidity);
    json += ",\"pressureHpa\":" + jsonNumber(latest.pressureHpa);
    json += '}';
    return json;
}

void sendHistory() {
    const uint32_t now = esp_timer_get_time() / 1000000;
    http.setContentLength(CONTENT_LENGTH_UNKNOWN);
    http.send(200, "application/json", "");
    String chunk;
    chunk.reserve(640);
    chunk = "{\"uptimeS\":";
    chunk += now;
    chunk += ",\"samples\":[";
    bool first = true;
    for (size_t i = 0; i < pointCount; ++i) {
        const Point &p = history[(nextPoint + historyCapacity - pointCount + i) % historyCapacity];
        if (now - p.time >= 86400) continue;
        if (!first) chunk += ',';
        first = false;
        chunk += '[';
        chunk += p.time;
        chunk += ',' + jsonNumber(p.front) + ',' + jsonNumber(p.back) + ']';
        if (chunk.length() >= 560) {
            http.sendContent(chunk);
            chunk = "";
        }
    }
    chunk += "]}";
    http.sendContent(chunk);
    http.sendContent("");
}

void beginServers() {
    http.on("/", HTTP_GET, [] {
        http.send_P(200, "text/html; charset=utf-8", reinterpret_cast<const char *>(pageStart),
                    pageEnd - pageStart);
    });
    http.on("/api/sensors", HTTP_GET, [] { http.send(200, "application/json", readingsJson()); });
    http.on("/api/history", HTTP_GET, sendHistory);
    http.on("/api/weather", HTTP_GET, [] { http.send_P(200, "application/json", mock::weather); });
    http.on("/api/solar", HTTP_GET, [] { http.send_P(200, "application/json", mock::solar); });
    http.on("/api/departures", HTTP_GET, [] { http.send_P(200, "application/json", mock::transit); });
    http.onNotFound([] { http.send(404, "application/json", "{\"error\":\"not_found\"}"); });
    http.begin();
    sockets.begin();
    sockets.onEvent([](uint8_t id, WStype_t event, uint8_t *, size_t) {
        if (event == WStype_CONNECTED) {
            String data = readingsJson();
            sockets.sendTXT(id, data);
        }
    });
    sockets.enableHeartbeat(15000, 3000, 2);
}
}

void setup() {
    Serial.begin(115200);
    beginSensors();
    WiFi.persistent(false);
    if (WIFI_SSID[0]) {
        WiFi.mode(WIFI_STA);
        WiFi.setAutoReconnect(true);
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        disconnectedSince = millis();
    } else {
        startAp();
    }
    beginServers();
    showReadings(latest, address());
}

void loop() {
    updateNetwork();
    http.handleClient();
    sockets.loop();
    if (pollSensors(latest)) {
        recordHistory();
        showReadings(latest, address());
        String data = readingsJson();
        sockets.broadcastTXT(data);
    }
    delay(1);
}
