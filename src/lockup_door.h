#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>

namespace house {
// The lockup under the house (ky35_lok_1) is part of the permanent map. Its door
// is registered by map data, so its id is expected to hold between saves.
struct DoorRegistry {
    static constexpr std::uint64_t Lockup = 0x1e35a8a756c77ffbull;
    struct State { bool present = false, streamed = false, locked = false; std::uint32_t flags = 0; };
    template<class T> static bool get(std::uintptr_t at, T& out) {
        SIZE_T got = 0;
        return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), &out, sizeof(T), &got) && got == sizeof(T);
    }
    static State read(std::uintptr_t registry, std::uint64_t id) {
        struct { std::uint32_t groups, doors; std::uintptr_t table; } head{}; State s;
        if (!get(registry, head) || !head.groups || head.groups > 8192) return s;
        for (std::uint32_t g = 0; g < head.groups; ++g) {
            struct { unsigned char control[16]; struct { std::uint64_t id; std::uintptr_t record; } slot[16]; } group{};
            if (!get(head.table + g * sizeof(group), group)) return s;
            for (int i = 0; i < 16; ++i) {
                if (group.control[i] & 0x80 || group.slot[i].id != id) continue;
                std::uint64_t own = 0; std::uint32_t object = 0;
                if (!get(group.slot[i].record + 0x10, own) || own != id || !get(group.slot[i].record + 0x2c, object) || !get(group.slot[i].record + 0x34, s.flags)) return s;
                s.present = true; s.streamed = (object & 0x1ffff) != 0x1ffff; s.locked = s.flags & 1; return s;
            }
        }
        return s;
    }
};
}
