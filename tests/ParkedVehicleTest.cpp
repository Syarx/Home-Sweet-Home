#include "../src/parked_vehicle.h"
#include <cstdio>
#define CHECK(x) do{ if(!(x)){ std::printf("FAIL line %d: %s\n",__LINE__,#x); return 1; } }while(0)
int main() {
    using V = house::ParkedVehicle; using E = V::Event; house::Place home{0,0,0,0}, near{20,5,0,90}, far{2000,0,0,0}; V v;
    CHECK(!v.begin(far,home,0) && !v.watching()); CHECK(v.begin(near,home,0));
    CHECK(v.observe(true,false,near,false,10)==E::None);
    CHECK(v.observe(true,false,far,false,20)==E::None && v.watching());
    CHECK(v.observe(true,false,far,true,30)==E::Return && !v.watching() && v.place().heading==90);
    CHECK(v.observe(true,false,far,true,40)==E::None);
    v.begin(near,home,0); CHECK(v.observe(true,true,far,true,5)==E::None && !v.watching());
    v.begin(near,home,0); CHECK(v.observe(false,false,far,true,5)==E::Gone);
    v.begin(near,home,0); CHECK(v.observe(true,false,near,true,30000)==E::Finished);
    std::puts("ParkedVehicle tests passed"); return 0;
}
