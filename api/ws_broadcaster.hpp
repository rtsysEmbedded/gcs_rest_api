#pragma once
#include <crow.h>
#include <mutex>
#include <unordered_set>
#include <string>

namespace gcs {

// Broadcasts messages to all connected WebSocket clients
class WsBroadcaster {
public:
    void add(crow::websocket::connection* conn) {
        std::lock_guard<std::mutex> lk(mtx_);
        clients_.insert(conn);
    }

    void remove(crow::websocket::connection* conn) {
        std::lock_guard<std::mutex> lk(mtx_);
        clients_.erase(conn);
    }

    void broadcast(const std::string& msg) {
        std::lock_guard<std::mutex> lk(mtx_);
        for (auto* c : clients_) {
            c->send_text(msg);
        }
    }

    size_t count() const {
        std::lock_guard<std::mutex> lk(mtx_);
        return clients_.size();
    }

private:
    mutable std::mutex mtx_;
    std::unordered_set<crow::websocket::connection*> clients_;
};

} // namespace gcs
