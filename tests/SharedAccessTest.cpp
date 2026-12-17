#include "../src/shared_access.h"
#include <cstdio>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
using A = house::SharedAccess;
static unsigned char* m; static std::uintptr_t b;
static void p(std::size_t o, std::uint32_t v) { std::memcpy(m + o, &v, 4); }
static void q(std::size_t o, std::uint64_t v) { std::memcpy(m + o, &v, 8); }
static std::uint32_t g(std::size_t o) { std::uint32_t v; std::memcpy(&v, m + o, 4); return v; }
static void record(std::size_t at, bool bed, std::size_t rule, std::size_t scene) {
    std::size_t lists = rule + 0x100;
    p(at, bed ? A::BedId : A::StashId); p(at+0x10,1); p(at+0x14,1); q(at+0x18,b+lists); p(at+0x20,1); p(at+0x24,1); q(at+0x28,b+lists+0x40);
    q(at+0x30, bed ? A::BedObject : A::StashObject); q(lists,b+rule); p(rule+4,A::JasonOnly); p(rule+8,A::Tag); q(lists+0x40,b+scene);
    if (bed) { p(scene+0x1c8,A::SceneJason); p(scene+0x470,A::NameLucia); p(scene+0x3b0,A::BedX); p(scene+0x3b4,A::BedY); p(scene+0x3b8,A::BedZ); }
}
static bool run(A& a, std::uint64_t now = 0) { for (int i=0;i<90;++i) { if (a.search(now)) return true; a.apply(A::Lucia); } return false; }
int main() {
    const std::size_t size = 24u << 20;
    m = static_cast<unsigned char*>(VirtualAlloc(nullptr, size, MEM_COMMIT|MEM_RESERVE, PAGE_READWRITE)); CHECK(m); b = reinterpret_cast<std::uintptr_t>(m);
    const std::size_t bed=(4u<<20)-0x10, stash=0x5000, r1=0x10000, r2=0x12000, s1=0x20000;
    record(bed,true,r1,s1); record(stash,false,r2,0x30000); p(0x7000,A::JasonOnly); p(0x7004,A::Tag);
    A a; a.range(b,b+size); CHECK(run(a));
    CHECK(a.apply(A::Lucia) && g(r2+4)==A::Neutral && g(0x7000)==A::JasonOnly);
    CHECK(g(r1+4)==A::JasonOnly && g(s1+0x1c8)==A::SceneJason && g(s1+0x470)==A::NameLucia);   // bed untouched
    CHECK(a.apply(A::Jason) && g(r2+4)==A::Neutral && !a.apply(7)); a.restore(); CHECK(g(r2+4)==A::JasonOnly);
    std::memset(m,0,size); CHECK(!a.apply(A::Lucia) && !a.ready());
    record(0xa00000,false,0xa10000,0xa20000); CHECK(run(a,60000) && a.apply(A::Lucia) && g(0xa10000+4)==A::Neutral);
    std::puts("SharedAccess tests passed"); return 0;
}
