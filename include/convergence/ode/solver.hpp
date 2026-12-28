#pragma once

#include "convergence/ir/table.hpp"
#include "convergence/ode/problem.hpp"
#include <expected>
#include <string>
#include <utility>
#include <vector>

namespace conv::ode {

using Method = double(double t_n, double x_n, double delta_t, const Derivative& f);

struct SolverError {
    enum class Code { InvalidTimestep, InvalidTEnd };

    Code code;
    std::string message;
};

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
    Problem problem_;
    SolverOptions options_;
    Method* method_;

  public:
    Solver(Problem problem, SolverOptions options, Method* method)
        : problem_{std::move(problem)}, options_{options}, method_{method} {}

    [[nodiscard]] std::expected<SimulationResults, SolverError> solve() const;
};

} // namespace conv::ode
