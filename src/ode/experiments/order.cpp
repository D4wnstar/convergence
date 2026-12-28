#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include <cmath>
#include <cstdlib>
#include <expected>
#include <ranges>

namespace conv::ode {

std::expected<double, SolverError>
observed_order_experiment(Method* method, const ObservedOrderExperimentOptions& opt) {
    // Run an order test on the given ODE problem
    // Solve the ODE twice, once at the given timestep and once with half that timestep
    // Both times until the given t_end
    const SolverOptions coarse_opt = opt.solver_opt;
    const SolverOptions fine_opt{.timestep = coarse_opt.timestep / 2.0, .t_end = coarse_opt.t_end};

    const Solver coarse_solver{opt.problem, coarse_opt, method};
    const Solver fine_solver{opt.problem, fine_opt, method};

    const auto coarse_results = coarse_solver.solve();
    if (!coarse_results) { return std::unexpected{coarse_results.error()}; }

    const auto fine_results = fine_solver.solve();
    if (!fine_results) { return std::unexpected{fine_results.error()}; }

    // Estimate the global error using RMSE
    const auto rmse = [&opt](const SimulationResults& res, double dt) {
        double sum_sq_diffs = 0.0;
        for (auto [t, x] : std::views::zip(res.times, res.points)) {
            const double diff = x - opt.solution(t);
            sum_sq_diffs += diff * diff;
        }
        const double timespan = std::abs(opt.solver_opt.t_end - opt.problem.t_start());
        return std::sqrt(dt / timespan * sum_sq_diffs);
    };

    const double coarse_error = rmse(*coarse_results, coarse_opt.timestep);
    const double fine_error = rmse(*fine_results, fine_opt.timestep);

    // Estimate order
    return std::log2(coarse_error / fine_error);
}

} // namespace conv::ode
