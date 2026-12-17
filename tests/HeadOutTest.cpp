#include "../src/head_out.h"
#include <cstdio>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
static int shown = 0, hid = 0;
int main() {
    using H = house::HeadOut; H::label = [](void*){}; H::include = [](void*){ ++shown; }; H::inhibit = [](void*){ ++hid; };
    auto call = [](void(*fn)(void*), std::uint64_t a, std::uint64_t b = 0) { std::uint64_t args[2] = {a, b}; struct { std::uint64_t* args; void* result; int count; } c{args, nullptr, 2}; fn(&c); };
    call(H::onLabel, 7, H::Label); call(H::onLabel, 8, 0x11111111);
    call(H::onInclude, 7); CHECK(shown == 1 && hid == 0);                 // routine not in use: stock behaviour
    H::suppress = true; call(H::onInclude, 7); CHECK(hid == 1 && shown == 1);
    call(H::onInclude, 8); CHECK(shown == 2 && hid == 1);                 // other companion options untouched
    call(H::onLabel, 7, 0x22222222); call(H::onInclude, 7); CHECK(shown == 3 && hid == 1);   // number reused
    call(H::onLabel, 9, H::Label); H::suppress = false; call(H::onInclude, 9); CHECK(shown == 4 && hid == 1);
    std::puts("HeadOut tests passed"); return 0;
}
