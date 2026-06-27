#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define NUM_EXTRUDERS 4

struct KlipperStatus {
    String state;
    float progress;
    float nozzle_temp[NUM_EXTRUDERS];
    float nozzle_target[NUM_EXTRUDERS];
    float bed_temp;
    float bed_target;
    float print_time;
    float remaining_time;
    float total_duration;
    String filename;
    int current_layer;
    int total_layer;
    bool filament_loaded[4];
    bool connected;
};

class KlipperClient {
public:
    void begin(const char* host, uint16_t port);
    bool fetch(KlipperStatus& status);
private:
    String _host;
    uint16_t _port;
    String _baseUrl;
    bool _jsonRequest(const String& objects, JsonDocument& doc);
};
