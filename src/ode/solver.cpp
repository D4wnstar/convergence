#include "convergence/ode/solver.hpp"
#include "convergence/ir/table.hpp"
#include <vector>

namespace conv::ode {

conv::ir::Table SimulationResults::to_table() const {
    conv::ir::Table table{};
    table.add_column("times", this->times);
    table.add_column("points", this->points);
    return table;
}

SimulationResults Solver::solve() const {
    double t = this->problem.get_t_0();
    double x = this->problem.get_x_0();
    const auto f = this->problem.get_f();

    std::vector<double> ts{t};
    std::vector<double> xs{x};

    while (t < this->options.t_end) {
        x = this->method(t, x, this->options.timestep, f);
        t += this->options.timestep;
        ts.push_back(t);
        xs.push_back(x);
    }

    return {.times = ts, .points = xs};
}

} // namespace conv::ode
