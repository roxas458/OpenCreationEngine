// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/session_state.hpp"
#include <limits>
#include <iostream>
int main(){
    oce::SessionState state;
    OceSnapshot f{OCE_RUNTIME_ABI,sizeof(OceSnapshot),60,0,1,3,0,{1,2,3},{4,5,6}};
    if(!state.receive(&f)||state.latest()->player[1]!=2)return 1;
    f.sequence=2;f.interior=42;
    if(!state.receive(&f)||state.latest()->interior!=42)return 2;
    if(state.receive(&f)||!state.invalid())return 3;
    f.sequence=3;f.camera[0]=std::numeric_limits<double>::quiet_NaN();
    if(state.receive(&f)||state.latest()->sequence!=2)return 4;
    oce::SessionState bad;
    f.camera[0]=0;f.version=99;
    if(bad.receive(&f)||bad.latest())return 5;
    std::cout<<"Session ABI contracts passed\n";
}
