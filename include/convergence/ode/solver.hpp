#pragma once

#include "convergence/ir/table.hpp"
#include "convergence/ode/problem.hpp"
#include <utility>
#include <vector>

namespace conv::ode {

using Method = double(double t_n, double x_n, double delta_t, const Derivative& f);

struct SimulationResults {
    std::vector<double> times;
    std::vector<double> points;

    [[nodiscard]] conv::ir::Table to_table() const;
};

struct SolverOptions {
    double timestep;
    double t_end;

    SolverOptions(double timestep, double t_end) : timestep{timestep}, t_end{t_end} {}
};

class Solver {
  private:
    Problem problem;
    SolverOptions options;
    Method* method;

  public:
    Solver(Problem problem, SolverOptions options, Method* method)
        : problem{std::move(problem)}, options{options}, method{method} {}

    [[nodiscard]] SimulationResults solve() const;
};

} // namespace conv::ode
