#pragma once
#include <windows.h>
#include <atomic>
#include <cstdint>
#include <cstring>
#include "MinHook.h"

namespace house {
// "Head Out" in Lucia's chapter 1 routine crashes the game in later chapters. The
// safehouse script shows or hides the option with _INCLUDE_INTERACTION and
// _INHIBIT_INTERACTION; answer "inhibit" for that option alone, and only while the
// restored routine is in use. No input is blocked and no other option is touched.
class HeadOut {
public:
    static constexpr std::uint32_t Label = 0xa6b9213d;
    using Handler = void(*)(void*);
    static inline std::atomic<bool> suppress{false};
    static inline std::atomic<unsigned> hidden{0};
    static inline Handler label = nullptr, include = nullptr, inhibit = nullptr;
    static std::uint32_t argument(void* call, unsigned index) {
        return static_cast<std::uint32_t>((*static_cast<std::uint64_t**>(call))[index]);
    }
    static void onLabel(void* call) {
        std::uint32_t option = argument(call, 0), text = argument(call, 1);
        label(call);
        for (auto& o : options) if (o.load() == option) o = 0;      // numbers are reused
        if (text != Label || !option) return;
        options[next++ % Room] = option;
    }
    static void onInclude(void* call) {
        if (suppress.load(std::memory_order_relaxed)) {
            std::uint32_t option = argument(call, 0);
            for (auto& o : options) if (option && o.load() == option) { ++hidden; inhibit(call); return; }
        }
        include(call);
    }
    static bool install(unsigned char* image) {
        static const unsigned char two[] = {0x56,0x57,0x48,0x83,0xec,0x28,0x83,0x79,0x10,0x00,0x48,0x89,0xce,0x78,0x2a};
        static const unsigned char one[] = {0x56,0x57,0x48,0x83,0xec,0x28,0x83,0x79,0x10,0x00,0x48,0x89,0xce,0x78,0x27};
        if (!image || std::memcmp(image + 0x4507870, two, sizeof(two)) || std::memcmp(image + 0x4502930, one, sizeof(one)) ||
            std::memcmp(image + 0x45029d0, one, sizeof(one))) return false;
        inhibit = reinterpret_cast<Handler>(image + 0x45029d0);
        auto init = MH_Initialize();
        if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) return false;
        void* a = image + 0x4507870; void* b = image + 0x4502930;
        if (MH_CreateHook(a, reinterpret_cast<void*>(&onLabel), reinterpret_cast<void**>(&label)) != MH_OK) return false;
        if (MH_CreateHook(b, reinterpret_cast<void*>(&onInclude), reinterpret_cast<void**>(&include)) != MH_OK) { MH_RemoveHook(a); return false; }
        if (MH_EnableHook(a) != MH_OK || MH_EnableHook(b) != MH_OK) { MH_DisableHook(a); MH_DisableHook(b); MH_RemoveHook(a); MH_RemoveHook(b); return false; }
        hooked[0] = a; hooked[1] = b; return true;
    }
    static void remove() {
        suppress = false;
        for (auto& h : hooked) if (h) { MH_DisableHook(h); MH_RemoveHook(h); h = nullptr; }
    }
private:
    static constexpr unsigned Room = 8;
    static inline std::atomic<std::uint32_t> options[Room]{};
    static inline std::atomic<unsigned> next{0};
    static inline void* hooked[2]{};
};
}
