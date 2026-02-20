#include <crow.h>
#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <filesystem>
#include <csignal>
#include <atomic>

#include "gcs/vehicle.hpp"
#include "ws_broadcaster.hpp"
#include "rest_routes.cpp"  // header-like, single TU for simplicity

namespace fs = std::filesystem;

static std::atomic<bool> g_running{true};

void signal_handler(int) { g_running = false; }

// Serve a static file from the www/ directory
crow::response serve_static(const std::string& www_root, const std::string& path) {
    std::string full = www_root + path;
    if (!fs::exists(full) || fs::is_directory(full))
        full = www_root + "/index.html";  // SPA fallback

    std::ifstream f(full, std::ios::binary);
    if (!f) return crow::response{404};

    std::string body((std::istreambuf_iterator<char>(f)),
                      std::istreambuf_iterator<char>());

    crow::response res{body};

    // Basic MIME types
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

    // ── Config from args ─────────────────────────────────────────────────────
    uint16_t    port       = 8080;
    std::string conn_url   = "udp://:14550";  // default MAVLink UDP
    std::string www_root   = "./www";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port"   && i+1 < argc) port     = std::stoi(argv[++i]);
        if (arg == "--device" && i+1 < argc) conn_url = argv[++i];
        if (arg == "--www"    && i+1 < argc) www_root = argv[++i];
    }

    // ── Vehicle ──────────────────────────────────────────────────────────────
    auto vehicle = gcs::create_vehicle();
    if (!vehicle->connect(conn_url)) {
        spdlog::error("Failed to connect to vehicle at {}", conn_url);
        return 1;
    }

    // ── WebSocket broadcaster ────────────────────────────────────────────────
    gcs::WsBroadcaster ws;

    // Push telemetry to all WS clients whenever it updates
    vehicle->on_telemetry([&ws](gcs::TelemetryData data) {
        nlohmann::json j;
        gcs::to_json(j, data);
        ws.broadcast(j.dump());
    });

    // ── Crow app ─────────────────────────────────────────────────────────────
    crow::SimpleApp app;
    app.loglevel(crow::LogLevel::Warning);

    // REST routes
    gcs::register_rest_routes(app, *vehicle, ws);

    // WebSocket — telemetry stream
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
    .onmessage([](crow::websocket::connection&, const std::string& msg, bool) {
        // Clients can send commands via WS too (future use)
        spdlog::debug("[WS] Message from client: {}", msg);
    });

    // Static file serving — SvelteKit build
    CROW_ROUTE(app, "/")(  [&www_root]{ return serve_static(www_root, "/index.html"); });
    CROW_ROUTE(app, "/<path>")([&www_root](const std::string& path) {
        return serve_static(www_root, "/" + path);
    });

    // ── Signal handling ──────────────────────────────────────────────────────
    std::signal(SIGINT,  signal_handler);
    std::signal(SIGTERM, signal_handler);

    spdlog::info("GCS server listening on http://0.0.0.0:{}", port);
    spdlog::info("Open http://localhost:{} in your browser", port);

    app.port(port)
       .multithreaded()
       .run();

    spdlog::info("GCS shutting down...");
    vehicle->disconnect();
    return 0;
}