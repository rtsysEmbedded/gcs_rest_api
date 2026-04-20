#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "gcs/telemetry_data.hpp"

namespace gcs {

enum class ArmResult   { Success, Denied, Failed };
enum class ModeResult  { Success, Unsupported, Failed };
enum class CommandResult { Success, Failed };

class IVehicle {
public:
    virtual ~IVehicle() = default;

    // Connection
    virtual bool connect(const std::string& connection_url) = 0;
    virtual void disconnect() = 0;
    virtual bool is_connected() const = 0;

    // Telemetry
    virtual TelemetryData telemetry() const = 0;
    virtual void on_telemetry(std::function<void(TelemetryData)> cb) = 0;

    // Commands
    virtual ArmResult   arm()    = 0;
    virtual ArmResult   disarm() = 0;
    virtual ModeResult  set_mode(const std::string& mode) = 0;
    virtual CommandResult return_to_launch() = 0;
    virtual CommandResult takeoff(float altitude_m) = 0;
    virtual CommandResult land() = 0;

    // RC override — forward gamepad channels (50Hz)
    virtual void send_rc_channels(const std::vector<uint16_t>& channels) = 0;

    // Mission
    virtual bool upload_mission(const std::vector<WaypointData>& waypoints) = 0;
    virtual std::vector<WaypointData> download_mission() = 0;
    virtual CommandResult start_mission() = 0;
    virtual CommandResult clear_mission() = 0;
};

// Factory — returns mock or real MAVSDK vehicle
std::unique_ptr<IVehicle> create_vehicle();

} // namespace gcs