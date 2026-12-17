#pragma once
#include <cstdint>

namespace house {
struct Place { float x = 0, y = 0, z = 0, heading = 0; };
inline float distanceSquared(const Place& a, const Place& b) {
    float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z; return x * x + y * y + z * z;
}
// Restoring the house makes the game send the parked personal vehicle to the
// chapter's home. Remember where it stood and undo that one move. Driving off,
// normal physics and a vehicle the game deleted are all left alone.
class ParkedVehicle {
    Place spot{};
    std::uint64_t until = 0;
public:
    enum class Event { None, Return, Gone, Finished };
    bool watching() const { return until != 0; }
    const Place& place() const { return spot; }
    void cancel() { until = 0; }
    bool begin(const Place& vehicle, const Place& home, std::uint64_t now) {
        if (distanceSquared(vehicle, home) > 80.0f * 80.0f) return false;
        spot = vehicle; until = now + 30000; return true;
    }
    Event observe(bool exists, bool inUse, const Place& vehicle, bool houseReady, std::uint64_t now) {
        if (!until) return Event::None;
        if (inUse) { until = 0; return Event::None; }
        if (!exists) { until = 0; return Event::Gone; }
        if (distanceSquared(vehicle, spot) > 25.0f * 25.0f) {
            if (!houseReady) return Event::None;      // wait for solid ground
            until = 0; return Event::Return;
        }
        if (now >= until) { until = 0; return Event::Finished; }
        return Event::None;
    }
};
}
