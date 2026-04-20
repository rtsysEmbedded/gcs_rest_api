#include "gcs/vehicle.hpp"
#include <spdlog/spdlog.h>

// ── Mock vehicle (no hardware needed) ────────────────────────────────────────
#ifdef GCS_MOCK_VEHICLE

#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <thread>

namespace gcs {

class MockVehicle : public IVehicle {
public:
    MockVehicle() = default;
    ~MockVehicle() override { disconnect(); }

    bool connect(const std::string& url) override {
        spdlog::info("[Mock] Connecting to {}", url);
        connected_ = true;
        start_sim_thread();
        return true;
    }
    void disconnect() override {
        connected_ = false;
        if (sim_thread_.joinable()) sim_thread_.join();
    }
    bool is_connected() const override { return connected_; }
    TelemetryData telemetry() const override {
        std::lock_guard<std::mutex> lk(mtx_); return telem_;
    }
    void on_telemetry(std::function<void(TelemetryData)> cb) override {
        std::lock_guard<std::mutex> lk(cb_mtx_); telem_cb_ = std::move(cb);
    }
    ArmResult arm() override {
        std::lock_guard<std::mutex> lk(mtx_);
        telem_.armed = true; telem_.mode = "GUIDED";
        return ArmResult::Success;
    }
    ArmResult disarm() override {
        std::lock_guard<std::mutex> lk(mtx_);
        telem_.armed = false; telem_.mode = "STABILIZE";
        return ArmResult::Success;
    }
    ModeResult set_mode(const std::string& mode) override {
        std::lock_guard<std::mutex> lk(mtx_); telem_.mode = mode;
        return ModeResult::Success;
    }
    CommandResult return_to_launch() override {
        std::lock_guard<std::mutex> lk(mtx_); telem_.mode = "RTL";
        return CommandResult::Success;
    }
    CommandResult takeoff(float alt) override { target_alt_ = alt; return CommandResult::Success; }
    CommandResult land() override {
        std::lock_guard<std::mutex> lk(mtx_); telem_.mode = "LAND"; target_alt_ = 0;
        return CommandResult::Success;
    }
    bool upload_mission(const std::vector<WaypointData>& wps) override {
        std::lock_guard<std::mutex> lk(mtx_); mission_ = wps; return true;
    }
    std::vector<WaypointData> download_mission() override {
        std::lock_guard<std::mutex> lk(mtx_); return mission_;
    }
    void send_rc_channels(const std::vector<uint16_t>& ch) override {
        spdlog::trace("[Mock] RC CH1:{} CH2:{} CH3:{} CH4:{}", ch[0], ch[1], ch[2], ch[3]);
    }
    CommandResult start_mission() override {
        std::lock_guard<std::mutex> lk(mtx_); telem_.mode = "AUTO";
        return CommandResult::Success;
    }
    CommandResult clear_mission() override {
        std::lock_guard<std::mutex> lk(mtx_); mission_.clear();
        return CommandResult::Success;
    }
private:
    void start_sim_thread() {
        sim_thread_ = std::thread([this] {
            using namespace std::chrono;
            float t = 0.0f;
            while (connected_) {
                t += 0.1f;
                TelemetryData d;
                d.connected = true; d.armed = telem_.armed; d.mode = telem_.mode;
                d.roll  = 15.0f * std::sin(t * 0.3f);
                d.pitch = 8.0f  * std::sin(t * 0.5f);
                d.yaw   = std::fmod(t * 10.0f, 360.0f);
                d.lat = 48.8566 + 0.001 * std::sin(t * 0.1);
                d.lon = 2.3522  + 0.001 * std::cos(t * 0.1);
                float cur = telem_.alt_rel;
                cur += (target_alt_ - cur) * 0.05f;
                d.alt_rel = cur; d.alt_msl = cur + 50.0f;
                d.groundspeed = 5.0f + 2.0f * std::sin(t * 0.2f);
                d.airspeed = d.groundspeed + 0.5f;
                d.vspeed = (target_alt_ - cur) * 0.1f;
                d.battery_voltage = 12.6f - t * 0.001f;
                d.battery_percent = std::max(0.0f, 100.0f - t * 0.1f);
                d.satellites = 14; d.gps_fix = 3;
                d.timestamp_ms = duration_cast<milliseconds>(
                    system_clock::now().time_since_epoch()).count();
                { std::lock_guard<std::mutex> lk(mtx_); telem_ = d; }
                { std::lock_guard<std::mutex> lk(cb_mtx_); if (telem_cb_) telem_cb_(d); }
                std::this_thread::sleep_for(milliseconds(100));
            }
        });
    }
    std::atomic<bool> connected_{false};
    float target_alt_{0.0f};
    mutable std::mutex mtx_;
    TelemetryData telem_;
    std::vector<WaypointData> mission_;
    mutable std::mutex cb_mtx_;
    std::function<void(TelemetryData)> telem_cb_;
    std::thread sim_thread_;
};

std::unique_ptr<IVehicle> create_vehicle() { return std::make_unique<MockVehicle>(); }

} // namespace gcs

// ── Real MAVSDK vehicle ───────────────────────────────────────────────────────
#else

#include <mavsdk/mavsdk.h>
#include <mavsdk/plugins/action/action.h>
#include <mavsdk/plugins/telemetry/telemetry.h>
#include <mavsdk/plugins/mission/mission.h>
#include <mavsdk/plugins/mavlink_passthrough/mavlink_passthrough.h>
#include <chrono>
#include <cmath>
#include <mutex>
#include <thread>

namespace gcs {

class MavsdkVehicle : public IVehicle {
public:
    MavsdkVehicle()
        : mavsdk_(mavsdk::Mavsdk::Configuration{
              mavsdk::ComponentType::GroundStation}) {}
    ~MavsdkVehicle() override { disconnect(); }

    bool connect(const std::string& url) override {
        spdlog::info("[MAVSDK] Connecting to {}", url);
        auto result = mavsdk_.add_any_connection(url);
        if (result != mavsdk::ConnectionResult::Success) {
            spdlog::error("[MAVSDK] Connection failed: {}", (int)result);
            return false;
        }
        spdlog::info("[MAVSDK] Waiting for vehicle (up to 30s)...");
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
        while (std::chrono::steady_clock::now() < deadline) {
            for (auto& sys : mavsdk_.systems())
                if (sys->has_autopilot()) { system_ = sys; break; }
            if (system_) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        if (!system_) { spdlog::error("[MAVSDK] No autopilot found"); return false; }

        telemetry_    = std::make_shared<mavsdk::Telemetry>(system_);
        action_       = std::make_shared<mavsdk::Action>(system_);
        mission_p_    = std::make_shared<mavsdk::Mission>(system_);
        passthrough_  = std::make_shared<mavsdk::MavlinkPassthrough>(system_);
        subscribe_telemetry();
        connected_ = true;
        spdlog::info("[MAVSDK] Vehicle connected!");
        return true;
    }

    void disconnect() override { connected_ = false; }
    bool is_connected() const override { return connected_ && system_ && system_->is_connected(); }

    TelemetryData telemetry() const override {
        std::lock_guard<std::mutex> lk(mtx_); return telem_;
    }
    void on_telemetry(std::function<void(TelemetryData)> cb) override {
        std::lock_guard<std::mutex> lk(cb_mtx_); telem_cb_ = std::move(cb);
    }

    ArmResult arm() override {
        auto r = action_->arm();
        return r == mavsdk::Action::Result::Success ? ArmResult::Success : ArmResult::Failed;
    }
    ArmResult disarm() override {
        auto r = action_->disarm();
        return r == mavsdk::Action::Result::Success ? ArmResult::Success : ArmResult::Failed;
    }
    ModeResult set_mode(const std::string&) override { return ModeResult::Success; }
    CommandResult return_to_launch() override {
        auto r = action_->return_to_launch();
        return r == mavsdk::Action::Result::Success ? CommandResult::Success : CommandResult::Failed;
    }
    CommandResult takeoff(float alt) override {
        action_->set_takeoff_altitude(alt);
        auto r = action_->takeoff();
        return r == mavsdk::Action::Result::Success ? CommandResult::Success : CommandResult::Failed;
    }
    CommandResult land() override {
        auto r = action_->land();
        return r == mavsdk::Action::Result::Success ? CommandResult::Success : CommandResult::Failed;
    }

    bool upload_mission(const std::vector<WaypointData>& waypoints) override {
        mavsdk::Mission::MissionPlan plan;
        for (auto& wp : waypoints) {
            mavsdk::Mission::MissionItem item{};
            item.latitude_deg  = wp.lat;
            item.longitude_deg = wp.lon;
            item.relative_altitude_m = wp.alt;
            item.speed_m_s = 5.0f;
            item.is_fly_through = wp.autocontinue;
            plan.mission_items.push_back(item);
        }
        return mission_p_->upload_mission(plan) == mavsdk::Mission::Result::Success;
    }

    std::vector<WaypointData> download_mission() override {
        auto [result, plan] = mission_p_->download_mission();
        if (result != mavsdk::Mission::Result::Success) return {};
        std::vector<WaypointData> wps;
        uint16_t seq = 0;
        for (auto& item : plan.mission_items) {
            WaypointData wp;
            wp.seq = seq++; wp.lat = item.latitude_deg;
            wp.lon = item.longitude_deg; wp.alt = item.relative_altitude_m;
            wps.push_back(wp);
        }
        return wps;
    }

    void send_rc_channels(const std::vector<uint16_t>& ch) override {
        if (!passthrough_) return;
        // Build MAVLink RC_CHANNELS_OVERRIDE message
        mavlink_message_t msg;
        auto pad = [&](int i) -> uint16_t {
            return (i < (int)ch.size()) ? ch[i] : 0;
        };
        mavlink_msg_rc_channels_override_pack(
            passthrough_->get_our_sysid(),
            passthrough_->get_our_compid(),
            &msg,
            system_->get_system_id(), // target system
            1,                         // target component (autopilot)
            pad(0), pad(1), pad(2), pad(3),
            pad(4), pad(5), pad(6), pad(7),
            pad(8), pad(9), pad(10), pad(11),
            pad(12), pad(13), pad(14), pad(15),
            0, 0  // buttons (not used)
        );
        passthrough_->send_message(msg);
    }
    CommandResult start_mission() override {
        auto r = mission_p_->start_mission();
        return r == mavsdk::Mission::Result::Success ? CommandResult::Success : CommandResult::Failed;
    }
    CommandResult clear_mission() override {
        auto r = mission_p_->clear_mission();
        return r == mavsdk::Mission::Result::Success ? CommandResult::Success : CommandResult::Failed;
    }

private:
    void subscribe_telemetry() {
        telemetry_->subscribe_position([this](mavsdk::Telemetry::Position p) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.lat = p.latitude_deg; telem_.lon = p.longitude_deg;
            telem_.alt_msl = p.absolute_altitude_m; telem_.alt_rel = p.relative_altitude_m;
            push();
        });
        telemetry_->subscribe_attitude_euler([this](mavsdk::Telemetry::EulerAngle a) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.roll = a.roll_deg; telem_.pitch = a.pitch_deg; telem_.yaw = a.yaw_deg;
            push();
        });
        telemetry_->subscribe_velocity_ned([this](mavsdk::Telemetry::VelocityNed v) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.groundspeed = std::sqrt(v.north_m_s*v.north_m_s + v.east_m_s*v.east_m_s);
            telem_.vspeed = -v.down_m_s;
            push();
        });
        telemetry_->subscribe_battery([this](mavsdk::Telemetry::Battery b) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.battery_voltage = b.voltage_v;
            telem_.battery_percent = b.remaining_percent * 100.0f;
            push();
        });
        telemetry_->subscribe_gps_info([this](mavsdk::Telemetry::GpsInfo g) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.satellites = g.num_satellites; telem_.gps_fix = (uint8_t)g.fix_type;
            push();
        });
        telemetry_->subscribe_armed([this](bool armed) {
            std::lock_guard<std::mutex> lk(mtx_); telem_.armed = armed; push();
        });
        telemetry_->subscribe_flight_mode([this](mavsdk::Telemetry::FlightMode m) {
            std::lock_guard<std::mutex> lk(mtx_);
            telem_.mode = mode_str(m); telem_.connected = true; push();
        });
    }

    void push() {
        telem_.timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        TelemetryData copy = telem_;
        std::lock_guard<std::mutex> lk(cb_mtx_);
        if (telem_cb_) telem_cb_(copy);
    }

    static std::string mode_str(mavsdk::Telemetry::FlightMode m) {
        using FM = mavsdk::Telemetry::FlightMode;
        switch (m) {
            case FM::Ready:          return "READY";
            case FM::Takeoff:        return "TAKEOFF";
            case FM::Hold:           return "HOLD";
            case FM::Mission:        return "MISSION";
            case FM::ReturnToLaunch: return "RTL";
            case FM::Land:           return "LAND";
            case FM::Offboard:       return "OFFBOARD";
            case FM::Manual:         return "MANUAL";
            case FM::Altctl:         return "ALT_CTL";
            case FM::Posctl:         return "POS_CTL";
            case FM::Stabilized:     return "STABILIZED";
            default:                 return "UNKNOWN";
        }
    }

    mavsdk::Mavsdk                                   mavsdk_;
    std::shared_ptr<mavsdk::System>                  system_;
    std::shared_ptr<mavsdk::Telemetry>               telemetry_;
    std::shared_ptr<mavsdk::Action>                  action_;
    std::shared_ptr<mavsdk::Mission>                 mission_p_;
    std::shared_ptr<mavsdk::MavlinkPassthrough>      passthrough_;
    bool                               connected_{false};
    mutable std::mutex                 mtx_;
    TelemetryData                      telem_;
    mutable std::mutex                 cb_mtx_;
    std::function<void(TelemetryData)> telem_cb_;
};

std::unique_ptr<IVehicle> create_vehicle() { return std::make_unique<MavsdkVehicle>(); }

} // namespace gcs
#endif