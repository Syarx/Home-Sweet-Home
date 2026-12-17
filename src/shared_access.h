#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <vector>

namespace house {
// Key Lento's stash (eb41f01f) lists rule 49a51058, whose only condition is "is
// Jason". Point that one list entry at a7468da4 and leave the shared rule alone.
// The bed has the same rule but its scene only casts Jason, so it stays stock.
class SharedAccess {
public:
    static constexpr std::uint32_t Jason = 0x072b3ff4, Lucia = 0xd058819f;
    static constexpr std::uint32_t JasonOnly = 0x49a51058, Neutral = 0xa7468da4, Tag = 0x8a6a62bf;
    static constexpr std::uint32_t BedId = 0xe2ad4e4c, StashId = 0xeb41f01f;
    static constexpr std::uint64_t BedObject = 0xdc93ec851305dd4eull, StashObject = 0x1c1ca6558278bb62ull;
    static constexpr std::uint32_t SceneJason = 0xa3d28a62, SceneLucia = 0xbf75a474, NameJason = 0x257e5bac, NameLucia = 0x2fe5af54;
    static constexpr std::uint32_t BedX = 0xc51324c8, BedY = 0xc5acfc57, BedZ = 0x40bf6c8b;
    void range(std::uintptr_t lo, std::uintptr_t hi) { first = cursor = lo; last = hi; }
    void likely(std::uintptr_t lo, std::uintptr_t hi) { wideFirst = first; wideLast = last; nearFirst = lo; nearLast = hi; range(lo, hi); }
    bool ready() const { return stashCount != 0; }
    unsigned misses = 0;
    // Forget addresses after a save load; the game rebuilds these records.
    bool searching(std::uint64_t now) const { return !ready() && last && now >= retry && cursor != first; }
    void reset() { bedCount = stashCount = 0; misses = 0; cursor = first; regionEnd = 0; retry = 0; }
    // One bounded slice per call. True when a full pass found both records.
    bool search(std::uint64_t now, std::size_t budget = 4u << 20) {
        if (ready() || now < retry || !last) return false;
        if (cursor == first) bedCount = stashCount = 0;
        buffer.resize(Slice);
        auto own = reinterpret_cast<std::uintptr_t>(buffer.data());
        while (budget && cursor < last) {
            // Asking about a gigabyte-sized region is slow, so ask once per region.
            if (cursor >= regionEnd) {
                MEMORY_BASIC_INFORMATION info{};
                if (!VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info))) { cursor = last; break; }
                auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
                if (info.State != MEM_COMMIT || info.Type == MEM_IMAGE || info.Protect != PAGE_READWRITE) { cursor = end; budget -= budget < 0x4000 ? budget : 0x4000; continue; }
                regionEnd = end;
            }
            auto end = regionEnd; if (end > last) end = last;
            std::size_t want = end - cursor; if (want > budget) want = budget; if (want > Slice) want = Slice;
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(cursor), buffer.data(), want, &got)) got = 0;
            for (std::size_t i = 0; i + 4 <= got; i += 4) {
                std::uint32_t v; std::memcpy(&v, buffer.data() + i, 4);
                if (v != StashId) continue;
                std::uintptr_t at = cursor + i; Target t;
                if (at >= own && at < own + Slice) continue;
                if (v == BedId ? resolve(at, true, t) : resolve(at, false, t)) {
                    auto& n = v == BedId ? pendingBeds : pendingStashes; auto* list = v == BedId ? beds : stashes;
                    if (n < Room) list[n++] = at;
                }
            }
            cursor += want; budget -= want;
        }
        if (cursor < last) return false;
        cursor = first; regionEnd = 0; retry = now + (++misses < 4 ? 5000 : 60000); buffer.clear(); buffer.shrink_to_fit();
        stashCount = pendingStashes;
        pendingBeds = pendingStashes = 0;
        if (!ready() && nearLast) { if (first == nearFirst && last == nearLast) { range(wideFirst, wideLast); retry = now; } else range(nearFirst, nearLast); }
        return ready();
    }
    // Opens the stash to both residents.
    bool apply(std::uint32_t who) {
        if (!ready() || (who != Jason && who != Lucia)) return false;   // a pending search must not be restarted
        return write(Neutral);
    }
    void restore() { if (ready()) write(JasonOnly); }
private:
    static constexpr std::size_t Slice = 4u << 20;
    static constexpr unsigned Room = 4;
    struct Target { std::uintptr_t rule = 0, scene = 0; };
    std::uintptr_t first = 0, last = 0, cursor = 0, nearFirst = 0, nearLast = 0, wideFirst = 0, wideLast = 0, beds[Room]{}, stashes[Room]{};
    unsigned bedCount = 0, stashCount = 0, pendingBeds = 0, pendingStashes = 0;
    std::uint64_t retry = 0;
    std::vector<unsigned char> buffer;
    std::uintptr_t regionEnd = 0;
    static bool get(std::uintptr_t at, void* out, std::size_t size) {
        SIZE_T got = 0;
        return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), out, size, &got) && got == size;
    }
    static std::uint32_t word(std::uintptr_t at) { std::uint32_t v = 0; return get(at, &v, 4) ? v : 0; }
    // Interaction record: id, rule list, data list, then the object it belongs to.
    static bool resolve(std::uintptr_t at, bool isBed, Target& out) {
        struct { std::uint32_t id, zero[3], rules, rulesCap; std::uintptr_t ruleList; std::uint32_t data, dataCap; std::uintptr_t dataList; std::uint64_t object; } r{};
        if (!get(at, &r, sizeof(r)) || r.id != (isBed ? BedId : StashId) || r.zero[0] || r.zero[1] || r.zero[2] ||
            !r.rules || r.rules > 8 || r.rules > r.rulesCap || !r.data || r.data > 8 || r.data > r.dataCap ||
            r.object != (isBed ? BedObject : StashObject)) return false;
        out = {};
        for (unsigned i = 0; i < r.rules; ++i) {
            std::uintptr_t item = 0; if (!get(r.ruleList + i * 0x20, &item, 8)) return false;
            std::uint32_t id = word(item + 4);
            if ((id == JasonOnly || id == Neutral) && word(item + 8) == Tag) out.rule = item + 4;
        }
        if (!out.rule || !isBed) return out.rule != 0;
        for (unsigned i = 0; i < r.data; ++i) {
            std::uintptr_t item = 0; if (!get(r.dataList + i * 0x20, &item, 8)) return false;
            std::uint32_t s = word(item + 0x1c8), n = word(item + 0x470);
            if ((s == SceneJason || s == SceneLucia) && (n == NameJason || n == NameLucia) &&
                word(item + 0x3b0) == BedX && word(item + 0x3b4) == BedY && word(item + 0x3b8) == BedZ) out.scene = item;
        }
        return out.scene != 0;
    }
    static void set(std::uintptr_t at, std::uint32_t v) {
        if (word(at) != v) InterlockedExchange(reinterpret_cast<volatile LONG*>(at), static_cast<LONG>(v));
    }
    bool write(std::uint32_t rule) {
        bool done = false; Target t;
        for (unsigned i = 0; i < stashCount; ++i) if (resolve(stashes[i], false, t)) { set(t.rule, rule); done = true; }
        if (!done) reset();   // data was reloaded; look again
        return done;
    }
};
}
