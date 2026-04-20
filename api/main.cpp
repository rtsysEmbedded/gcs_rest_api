#include <crow.h>
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <csignal>
#include <atomic>

#include "gcs/vehicle.hpp"
#include "ws_broadcaster.hpp"
#include "rest_routes.cpp"

namespace fs = std::filesystem;

static std::atomic<bool> g_running{true};
void signal_handler(int) { g_running = false; }

crow::response serve_static(const std::string& www_root, const std::string& path) {
    std::string full = www_root + path;
    if (!fs::exists(full) || fs::is_directory(full))
        full = www_root + "/index.html";

    std::ifstream f(full, std::ios::binary);
    if (!f) return crow::response{404};

    std::string body((std::istreambuf_iterator<char>(f)),
                      std::istreambuf_iterator<char>());

    crow::response res{body};
    auto ext = fs::path(full).extension().string();
    if      (ext == ".html") res.set_header("Content-Type", "text/html");
    else if (ext == ".js")   res.set_header("Content-Type", "application/javascript");
    else if (ext == ".css")  res.set_header("Content-Type", "text/css");
    else if (ext == ".json") res.set_header("Content-Type", "application/json");
    else if (ext == ".svg")  res.set_header("Content-Type", "image/svg+xml");
    else if (ext == ".png")  res.set_header("Content-Type", "image/png");
    else if (ext == ".ico")  res.set_header("Content-Type", "image/x-icon");
    return res;
}

int main(int argc, char** argv) {
    spdlog::set_level(spdlog::level::info);
    spdlog::info("GCS starting...");

    uint16_t    port     = 8080;
    std::string conn_url = "udp://:14550";
    std::string www_root = "./www";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port"   && i+1 < argc) port     = std::stoi(argv[++i]);
        if (arg == "--device" && i+1 < argc) conn_url = argv[++i];
        if (arg == "--www"    && i+1 < argc) www_root = argv[++i];
    }

    auto vehicle = gcs::create_vehicle();
    if (!vehicle->connect(conn_url)) {
        spdlog::error("Failed to connect to vehicle at {}", conn_url);
        return 1;
    }

    gcs::WsBroadcaster ws;
    vehicle->on_telemetry([&ws](gcs::TelemetryData data) {
        nlohmann::json j;
        gcs::to_json(j, data);
        ws.broadcast(j.dump());
    });

    crow::SimpleApp app;
    app.loglevel(crow::LogLevel::Warning);

    gcs::register_rest_routes(app, *vehicle, ws);

    // ── WebSocket: telemetry stream (server → browser) ───────────────────────
    CROW_ROUTE(app, "/ws/telemetry")
    .websocket(&app)
    .onopen([&ws](crow::websocket::connection& conn) {
        spdlog::info("[WS] Client connected (total: {})", ws.count() + 1);
        ws.add(&conn);
    })
    .onclose([&ws](crow::websocket::connection& conn, const std::string&) {
        ws.remove(&conn);
        spdlog::info("[WS] Client disconnected (total: {})", ws.count());
    })
    .onmessage([](crow::websocket::connection&, const std::string&, bool) {});

    // ── WebSocket: RC input (browser → server → MAVLink) ─────────────────────
    CROW_ROUTE(app, "/ws/rc")
    .websocket(&app)
    .onopen([](crow::websocket::connection&) {
        spdlog::info("[RC] Controller client connected");
    })
    .onclose([](crow::websocket::connection&, const std::string&) {
        spdlog::info("[RC] Controller client disconnected");
    })
    .onmessage([&vehicle](crow::websocket::connection&,
                           const std::string& msg, bool) {
        try {
            auto j = nlohmann::json::parse(msg);
            if (j.value("type", "") != "rc_channels") return;

            auto channels = j["channels"].get<std::vector<uint16_t>>();
            if (channels.size() < 8) return;

            spdlog::trace("[RC] CH1:{} CH2:{} CH3:{} CH4:{} CH5:{}",
                channels[0], channels[1], channels[2], channels[3], channels[4]);

            vehicle->send_rc_channels(channels);

        } catch (const std::exception& e) {
            spdlog::warn("[RC] Parse error: {}", e.what());
        }
    });

    // ── Static file serving ───────────────────────────────────────────────────
    CROW_ROUTE(app, "/")([&www_root]{ return serve_static(www_root, "/index.html"); });
    CROW_ROUTE(app, "/<path>")([&www_root](const std::string& path) {
        return serve_static(www_root, "/" + path);
    });

    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);

    spdlog::info("GCS server listening on http://0.0.0.0:{}", port);
    spdlog::info("Open http://localhost:{} in your browser", port);

    app.port(port).multithreaded().run();

    spdlog::info("GCS shutting down...");
    vehicle->disconnect();
    return 0;
}