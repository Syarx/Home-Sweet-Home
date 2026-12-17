#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <vector>

namespace house {
// Lucia's life at Key Lento comes from Rockstar's own safehouse script. Its launch
// rule names chapter 1; naming the current chapter lets it run after the fire.
// The game rebuilds this record on every save load, so it is always re-resolved.
class PartnerRoutine {
public:
    static constexpr std::uint32_t Chapters[] = {0x01612dbb, 0x63f7f2eb, 0x35c1167e, 0x47b03a5c, 0x98175b29};
    void range(std::uintptr_t lo, std::uintptr_t hi) { first = cursor = lo; last = hi; }
    bool searching(std::uint64_t now) const { return !record && last && now >= retry && cursor != first; }
    unsigned misses = 0;
    void reset() { record = 0; misses = 0; cursor = first; regionEnd = 0; retry = 0; }
    std::uint32_t current() const { std::uintptr_t at = 0; std::uint32_t v = 0; return record && resolve(record, at, v) ? v : 0; }
    bool search(std::uint64_t now, std::size_t budget = 4u << 20) {
        if (record || now < retry || !last) return false;
        buffer.resize(Slice); auto own = reinterpret_cast<std::uintptr_t>(buffer.data());
        while (budget && cursor < last) {
            if (cursor >= regionEnd) {   // ask once per region; the query is slow on huge ones
                MEMORY_BASIC_INFORMATION info{};
                if (!VirtualQuery(reinterpret_cast<void*>(cursor), &info, sizeof(info))) { cursor = last; break; }
                auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
                if (info.State != MEM_COMMIT || info.Type == MEM_IMAGE || info.Protect != PAGE_READWRITE) { cursor = end; budget -= budget < 0x4000 ? budget : 0x4000; continue; }
                regionEnd = end;
            }
            auto end = regionEnd < last ? regionEnd : last;
            std::size_t want = end - cursor; if (want > budget) want = budget; if (want > Slice) want = Slice;
            SIZE_T got = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(cursor), buffer.data(), want, &got)) got = 0;
            for (std::size_t i = 0; i + 4 <= got; i += 8) {
                std::uint32_t v; std::memcpy(&v, buffer.data() + i, 4);
                if (v != Name) continue;
                std::uintptr_t at = cursor + i, list = 0; std::uint32_t flag = 0;
                if ((at < own || at >= own + Slice) && resolve(at, list, flag)) { record = at; buffer.clear(); buffer.shrink_to_fit(); return true; }
            }
            cursor += want; budget -= want;
        }
        if (cursor >= last) { cursor = first; regionEnd = 0; retry = now + (++misses < 4 ? 5000 : 60000); }
        return false;
    }
    bool require(std::uint32_t flag) {
        std::uintptr_t at = 0; std::uint32_t v = 0;
        if (!record || !known(flag)) return false;
        if (!resolve(record, at, v)) { reset(); return false; }
        if (v != flag) InterlockedExchange(reinterpret_cast<volatile LONG*>(at), static_cast<LONG>(flag));
        return true;
    }
    void restore() { require(Chapters[0]); }
private:
    static constexpr std::size_t Slice = 4u << 20;
    static constexpr std::uint32_t Name = 0x457990f4, Entry = 0x7fe9b477, Content = 0x81b1b9d0;
    std::uintptr_t first = 0, last = 0, cursor = 0, record = 0, regionEnd = 0;
    std::uint64_t retry = 0;
    std::vector<unsigned char> buffer;
    static bool known(std::uint32_t flag) { for (auto c : Chapters) if (c == flag) return true; return false; }
    template<class T> static bool get(std::uintptr_t at, T& out) {
        SIZE_T got = 0;
        return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(at), &out, sizeof(T), &got) && got == sizeof(T);
    }
    static bool resolve(std::uintptr_t at, std::uintptr_t& list, std::uint32_t& flag) {
        std::uint32_t head[4]{}; std::uintptr_t rules = 0, rule = 0; std::uint16_t count = 0;
        struct { std::uint64_t type; std::uint32_t mode, pad; struct { std::uint32_t count, capacity; std::uintptr_t data; } all, any, none; } r{};
        if (!get(at, head) || head[0] != Name || head[1] != Entry || head[2] != Name || head[3] != Content ||
            !get(at + 0x70, rules) || !get(at + 0x78, count) || count != 2 || !get(rules, rule) || !get(rule, r) ||
            r.mode != 3 || r.all.count != 1 || r.any.count || r.none.count || !get(r.all.data, flag) || !known(flag)) return false;
        list = r.all.data; return !(list & 3);
    }
};
}
