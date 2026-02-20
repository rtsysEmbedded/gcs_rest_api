#pragma once
#include <crow.h>
#include <nlohmann/json.hpp>
#include "gcs/vehicle.hpp"
#include "ws_broadcaster.hpp"

namespace gcs {

inline void register_rest_routes(
    crow::SimpleApp& app,
    IVehicle& vehicle,
    WsBroadcaster& ws)
{
    using json = nlohmann::json;

    // ── Health ───────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/health")([] {
        return crow::response{R"({"status":"ok"})"};
    });

    // ── Telemetry snapshot ───────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/telemetry")([&vehicle] {
        json j;
        to_json(j, vehicle.telemetry());
        return crow::response{j.dump()};
    });

    // ── ARM ──────────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/arm").methods("POST"_method)([&vehicle] {
        auto r = vehicle.arm();
        bool ok = (r == ArmResult::Success);
        return crow::response{json{{"success", ok}}.dump()};
    });

    // ── DISARM ───────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/disarm").methods("POST"_method)([&vehicle] {
        auto r = vehicle.disarm();
        bool ok = (r == ArmResult::Success);
        return crow::response{json{{"success", ok}}.dump()};
    });

    // ── Set mode ─────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/mode").methods("POST"_method)(
    [&vehicle](const crow::request& req) {
        auto body = json::parse(req.body, nullptr, false);
        if (body.is_discarded() || !body.contains("mode"))
            return crow::response{400, R"({"error":"missing mode"})"};

        std::string mode = body["mode"];
        auto r = vehicle.set_mode(mode);
        bool ok = (r == ModeResult::Success);
        return crow::response{json{{"success", ok}, {"mode", mode}}.dump()};
    });

    // ── Takeoff ──────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/takeoff").methods("POST"_method)(
    [&vehicle](const crow::request& req) {
        auto body = json::parse(req.body, nullptr, false);
        float alt = body.contains("altitude") ? body["altitude"].get<float>() : 10.0f;
        auto r = vehicle.takeoff(alt);
        return crow::response{json{{"success", r == CommandResult::Success}}.dump()};
    });

    // ── Land ─────────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/land").methods("POST"_method)([&vehicle] {
        auto r = vehicle.land();
        return crow::response{json{{"success", r == CommandResult::Success}}.dump()};
    });

    // ── RTL ──────────────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/rtl").methods("POST"_method)([&vehicle] {
        auto r = vehicle.return_to_launch();
        return crow::response{json{{"success", r == CommandResult::Success}}.dump()};
    });

    // ── Mission download ─────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/mission")([&vehicle] {
        auto wps = vehicle.download_mission();
        json arr = json::array();
        for (auto& wp : wps) {
            json j; to_json(j, wp); arr.push_back(j);
        }
        return crow::response{arr.dump()};
    });

    // ── Mission upload ───────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/mission").methods("POST"_method)(
    [&vehicle](const crow::request& req) {
        auto body = json::parse(req.body, nullptr, false);
        if (body.is_discarded() || !body.is_array())
            return crow::response{400, R"({"error":"expected array of waypoints"})"};

        std::vector<WaypointData> wps = body.get<std::vector<WaypointData>>();
        bool ok = vehicle.upload_mission(wps);
        return crow::response{json{{"success", ok}, {"count", wps.size()}}.dump()};
    });

    // ── Mission start ────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/mission/start").methods("POST"_method)([&vehicle] {
        auto r = vehicle.start_mission();
        return crow::response{json{{"success", r == CommandResult::Success}}.dump()};
    });

    // ── Mission clear ────────────────────────────────────────────────────────
    CROW_ROUTE(app, "/api/mission/clear").methods("POST"_method)([&vehicle] {
        auto r = vehicle.clear_mission();
        return crow::response{json{{"success", r == CommandResult::Success}}.dump()};
    });

    // ── WebSocket clients count ──────────────────────────────────────────────
    CROW_ROUTE(app, "/api/clients")([&ws] {
        return crow::response{json{{"clients", ws.count()}}.dump()};
    });
}

} // namespace gcs
