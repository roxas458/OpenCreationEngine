// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/navigation.hpp"
#include <cmath>
#include <iostream>
int main(){
    std::array<double,1089> heights{};
    oce::TerrainNav mesh(heights);
    float a[3]{512,0,-512},b[3]{1536,0,-1536},out[64*3]{};
    auto n=mesh.path(a,b,out,64);
    if(n<2||std::abs(out[(n-1)*3]-b[0])>48||std::abs(out[(n-1)*3+2]-b[2])>48)return 1;
    b[0]=-10;if(mesh.path(a,b,out,64)!=0)return 2;
    if(mesh.path(a,a,out,0)!=0)return 3;
    std::cout<<"Terrain Recast/Detour contracts passed\n";
}
