// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/session_state.hpp"
#include <cmath>
#include <cstddef>
static_assert(sizeof(OceSnapshot)==80);
static_assert(offsetof(OceSnapshot,sequence)==16);
static_assert(offsetof(OceSnapshot,player)==32);
namespace oce {
bool SessionState::receive(const OceSnapshot* f) noexcept {
    if(!f||f->version!=OCE_RUNTIME_ABI||f->size!=sizeof(OceSnapshot)||f->world==0||f->sequence==0||f->reserved!=0||(f->flags&~3u)||(latest_&&f->sequence<=latest_->sequence)){
        invalid_=true;return false;
    }
    for(int i=0;i<3;++i)if(!std::isfinite(f->player[i])||!std::isfinite(f->camera[i])){invalid_=true;return false;}
    if((f->flags&1u)&&!(f->flags&2u)){invalid_=true;return false;}
    latest_=*f;return true;
}
}
