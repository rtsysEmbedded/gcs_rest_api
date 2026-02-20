#pragma once
#include <string>
#include <cstdint>
#include <nlohmann/json.hpp>

namespace gcs {

struct TelemetryData {
    // Attitude
    float roll   = 0.0f;   // degrees
    float pitch  = 0.0f;   // degrees
    float yaw    = 0.0f;   // degrees

    // Position
    double lat     = 0.0;
    double lon     = 0.0;
    float  alt_msl = 0.0f;  // meters above sea level
    float  alt_rel = 0.0f;  // meters above home

    // Velocity
    float groundspeed = 0.0f;  // m/s
    float airspeed    = 0.0f;  // m/s
    float vspeed      = 0.0f;  // m/s vertical

    // Power
    float    battery_voltage = 0.0f;
    float    battery_percent = 0.0f;
    uint16_t battery_mah     = 0;

    // GPS
    uint8_t satellites = 0;
    uint8_t gps_fix    = 0;  // 0=no fix, 2=2D, 3=3D

    // Status
    std::string mode  = "UNKNOWN";
    bool        armed = false;
    bool        connected = false;

    // Timestamp
    uint64_t timestamp_ms = 0;
};

inline void to_json(nlohmann::json& j, const TelemetryData& t) {
    j = nlohmann::json{
        {"roll",             t.roll},
        {"pitch",            t.pitch},
        {"yaw",              t.yaw},
        {"lat",              t.lat},
        {"lon",              t.lon},
        {"alt_msl",          t.alt_msl},
        {"alt_rel",          t.alt_rel},
        {"groundspeed",      t.groundspeed},
        {"airspeed",         t.airspeed},
        {"vspeed",           t.vspeed},
        {"battery_voltage",  t.battery_voltage},
        {"battery_percent",  t.battery_percent},
        {"battery_mah",      t.battery_mah},
        {"satellites",       t.satellites},
        {"gps_fix",          t.gps_fix},
        {"mode",             t.mode},
        {"armed",            t.armed},
        {"connected",        t.connected},
        {"timestamp_ms",     t.timestamp_ms},
    };
}

struct WaypointData {
    uint16_t seq      = 0;
    double   lat      = 0.0;
    double   lon      = 0.0;
    float    alt      = 0.0f;
    uint16_t command  = 16;  // MAV_CMD_NAV_WAYPOINT
    float    param1   = 0.0f;
    float    param2   = 0.0f;
    float    param3   = 0.0f;
    float    param4   = 0.0f;
    bool     current  = false;
    bool     autocontinue = true;
};

inline void to_json(nlohmann::json& j, const WaypointData& w) {
    j = nlohmann::json{
        {"seq",         w.seq},
        {"lat",         w.lat},
        {"lon",         w.lon},
        {"alt",         w.alt},
        {"command",     w.command},
        {"param1",      w.param1},
        {"param2",      w.param2},
        {"param3",      w.param3},
        {"param4",      w.param4},
        {"current",     w.current},
        {"autocontinue", w.autocontinue},
    };
}

inline void from_json(const nlohmann::json& j, WaypointData& w) {
    j.at("seq").get_to(w.seq);
    j.at("lat").get_to(w.lat);
    j.at("lon").get_to(w.lon);
    j.at("alt").get_to(w.alt);
    if (j.contains("command"))  j.at("command").get_to(w.command);
    if (j.contains("param1"))   j.at("param1").get_to(w.param1);
    if (j.contains("autocontinue")) j.at("autocontinue").get_to(w.autocontinue);
}

} // namespace gcs
