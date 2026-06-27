#include "klipper.h"

void KlipperClient::begin(const char* host, uint16_t port) {
    _host = host;
    _port = port;
    _baseUrl = "http://" + String(host) + ":" + String(port);
}

bool KlipperClient::_jsonRequest(const String& objects, JsonDocument& doc) {
    HTTPClient http;
    String url = _baseUrl + "/printer/objects/query?" + objects;
    http.begin(url);
    http.setTimeout(3000);

    int code = http.GET();
    if (code != 200) {
        http.end();
        return false;
    }

    String raw = http.getString();
    DeserializationError err = deserializeJson(doc, raw);
    http.end();
    return !err;
}

bool KlipperClient::fetch(KlipperStatus& status) {
    JsonDocument doc;

    if (!_jsonRequest(
        "print_stats=state,filename,print_duration,total_duration,info&"
        "virtual_sdcard=progress&"
        "extruder=temperature,target&"
        "extruder1=temperature,target&"
        "extruder2=temperature,target&"
        "extruder3=temperature,target&"
        "heater_bed=temperature,target&"
        "filament_motion_sensor%20e0_filament=filament_detected&"
        "filament_motion_sensor%20e1_filament=filament_detected&"
        "filament_motion_sensor%20e2_filament=filament_detected&"
        "filament_motion_sensor%20e3_filament=filament_detected",
        doc)) {
        status.connected = false;
        return false;
    }

    status.connected = true;

    // State & filename
    const char* s = doc["result"]["status"]["print_stats"]["state"];
    status.state = s ? String(s) : "unknown";
    const char* fn = doc["result"]["status"]["print_stats"]["filename"];
    status.filename = fn ? String(fn) : "";

    // Progress
    status.progress = doc["result"]["status"]["virtual_sdcard"]["progress"] | 0.0f;

    // 4 extruders
    const char* eKeys[4] = {"extruder", "extruder1", "extruder2", "extruder3"};
    for (int i = 0; i < 4; i++) {
        status.nozzle_temp[i]   = doc["result"]["status"][eKeys[i]]["temperature"] | 0.0f;
        status.nozzle_target[i] = doc["result"]["status"][eKeys[i]]["target"] | 0.0f;
    }

    // Bed
    status.bed_temp   = doc["result"]["status"]["heater_bed"]["temperature"] | 0.0f;
    status.bed_target = doc["result"]["status"]["heater_bed"]["target"] | 0.0f;

    // Time
    float elapsed = doc["result"]["status"]["print_stats"]["print_duration"] | 0.0f;
    status.print_time = elapsed;
    status.total_duration = doc["result"]["status"]["print_stats"]["total_duration"] | 0.0f;
    status.remaining_time = status.total_duration - elapsed;
    if (status.remaining_time < 0) status.remaining_time = 0;

    // Layer info
    status.total_layer   = doc["result"]["status"]["print_stats"]["info"]["total_layer"]  | 0;
    status.current_layer = doc["result"]["status"]["print_stats"]["info"]["current_layer"] | 0;

    // Filament loaded sensors
    const char* fKeys[4] = {"filament_motion_sensor e0_filament","filament_motion_sensor e1_filament","filament_motion_sensor e2_filament","filament_motion_sensor e3_filament"};
    for (int i = 0; i < 4; i++) {
        status.filament_loaded[i] = doc["result"]["status"][fKeys[i]]["filament_detected"] | false;
    }

    return true;
}
