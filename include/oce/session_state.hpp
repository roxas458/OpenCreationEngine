// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/runtime_state.h"
#include <optional>
namespace oce {
class SessionState {
    std::optional<OceSnapshot> latest_;
    bool invalid_=false;
public:
    bool receive(const OceSnapshot* frame) noexcept;
    const auto& latest() const noexcept {return latest_;}
    bool invalid() const noexcept {return invalid_;}
};
}
