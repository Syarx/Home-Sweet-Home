#include "../src/partner_routine.h"
#include <cstdio>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
int main() {
    auto m = static_cast<unsigned char*>(VirtualAlloc(nullptr, 16u << 20, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)); CHECK(m); auto b = reinterpret_cast<std::uintptr_t>(m);
    auto p = [&](std::size_t o, std::uint32_t v) { std::memcpy(m+o,&v,4); }; auto q = [&](std::size_t o, std::uint64_t v) { std::memcpy(m+o,&v,8); };
    const std::size_t r = 0x600010; p(0x1000,0x457990f4); p(r,0x457990f4); p(r+4,0x7fe9b477); p(r+8,0x457990f4); p(r+12,0x81b1b9d0); q(r+0x70,b+r+0x100); p(r+0x78,0x00020002);
    q(r+0x100,b+r+0x200); p(r+0x208,3); p(r+0x210,1); p(r+0x214,1); q(r+0x218,b+r+0x300); p(r+0x300,0x01612dbb);
    house::PartnerRoutine g; g.range(b,b+(16u<<20)); bool hit=false;
    for (int i=0;i<40&&!hit;++i) { hit=g.search(0); g.require(0x47b03a5c); }   // asking early must not restart the search
    CHECK(hit); CHECK(g.require(0x47b03a5c) && g.current()==0x47b03a5c); CHECK(!g.require(0x1234)); g.restore(); CHECK(g.current()==0x01612dbb);
    p(r+0x220,1); CHECK(!g.require(0x47b03a5c) && !g.current());
    std::puts("PartnerRoutine tests passed"); return 0;
}
