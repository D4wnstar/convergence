#pragma once

#include "args/setup.hpp"

namespace conv::cli::commands {

void ode_solve(const ODESolveArgs& args);

void ode_observed_order(const ODEObservedOrderArgs& args);

} // namespace conv::cli::commands
