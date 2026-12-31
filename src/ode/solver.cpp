#include "convergence/ode/solver.hpp"
#include "convergence/internal/errors.hpp"
#include "convergence/ir/table.hpp"
#include <cmath>
#include <cstdint>
#include <expected>
#include <format>
#include <source_location>
#include <utility>
#include <vector>

namespace conv::ode {

conv::ir::Table SimulationResults::to_table() const {
    conv::ir::Table table{};
    const auto result_t = table.add_column("times", this->times);
    const auto result_x = table.add_column("points", this->points);

    if (!result_t) {
        conv::internal::panic(result_t.error().message, std::source_location::current());
    }
    if (!result_x) {
        conv::internal::panic(result_x.error().message, std::source_location::current());
    }

    return table;
}

std::expected<SimulationResults, SolverError> Solver::solve() const {
    double t = this->problem_.t_start();
    double x = this->problem_.x_start();
    const double dt = this->options_.timestep;
    const double t_end = this->options_.t_end;
    const auto* f = &this->problem_.f();

    // Validate inputs
    if (!std::isfinite(dt) || dt == 0.0) {
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidTimestep,
            .message = std::format("Timestep must be finite and nonzero, got {}", dt),
        }};
    }

    if (!std::isfinite(t)) {
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidTStart,
            .message = std::format("t_start must be finite, got {}", t),
        }};
    }

    if (!std::isfinite(x)) {
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidXStart,
            .message = std::format("x_start must be finite, got {}", x),
        }};
    }

    if (!std::isfinite(t_end)) {
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidTEnd,
            .message = std::format("t_end must be finite, got {}", t_end),
        }};
    }

    if (dt > 0 && t_end < t) {
        const auto message = std::format(
            "With a positive timestep, t_end must be greater than t_start, got t_start "
            "= {} and t_end = {}",
            t,
            t_end
        );
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidTEnd,
            .message = message,
        }};
    }

    if (dt < 0 && t_end > t) {
        const auto message = std::format(
            "With a negative timestep, t_end must be less than t_start, got t_start "
            "= {} and t_end = {}",
            t,
            t_end
        );
        return std::unexpected{SolverError{
            .code = SolverError::Code::InvalidTEnd,
            .message = message,
        }};
    }

    // Integrate
    std::vector<double> ts{t};
    std::vector<double> xs{x};
    const std::uint64_t steps = std::ceil((t_end - t) / dt);
    if (steps == 0) { return {{.times = std::move(ts), .points = std::move(xs)}}; }

    // Integrate all but the last step
    for (std::uint64_t i = 0; i < steps - 1; i++) {
        x = this->method_(t, x, dt, *f);
        t += dt;
        ts.push_back(t);
        xs.push_back(x);
    }

    // Final step may be shorter
    const double last_dt = t_end - t;
    ts.push_back(t + last_dt);
    xs.push_back(this->method_(t, x, last_dt, *f));

    return {{.times = std::move(ts), .points = std::move(xs)}};
}

} // namespace conv::ode
