#include "convergence/ode/experiments.hpp"
#include "convergence/ode/problem.hpp"
#include "convergence/ode/solver.hpp"
#include <cmath>
#include <ranges>

namespace conv::ode {

double observed_order_experiment(Method* method, const ObservedOrderExperimentOptions& opt) {
    // Run an order test on the given ODE problem
    // Solve the ODE twice, once at the given timestep and once with half that timestep
    // Both times until the given t_end
    const double coarse_timestep = opt.timestep;
    const double fine_timestep = coarse_timestep / 2.0;

    const SolverOptions coarse_opt{coarse_timestep, opt.t_end};
    const SolverOptions fine_opt{fine_timestep, opt.t_end};

    const Solver coarse_solver{opt.problem, coarse_opt, method};
    const Solver fine_solver{opt.problem, fine_opt, method};

    const auto coarse_results = *coarse_solver.solve(); // TODO: Handle errors
    const auto fine_results = *fine_solver.solve();     // TODO: Handle errors

    // Estimate the global error using RMSE
    const auto rmse = [&opt](const SimulationResults& res, double dt) {
        double sum_sq_diffs = 0.0;
        for (auto [t, x] : std::views::zip(res.times, res.points)) {
            const double diff = x - opt.solution(t);
            sum_sq_diffs += diff * diff;
        }
        return std::sqrt(dt / opt.t_end * sum_sq_diffs);
    };

    const double coarse_error = rmse(coarse_results, coarse_timestep);
    const double fine_error = rmse(fine_results, fine_timestep);

    // Estimate order
    return std::log2(coarse_error / fine_error);
}

} // namespace conv::ode
