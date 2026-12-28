#pragma once

#include <functional>
#include <utility>

namespace conv::ode {

using Derivative = std::function<double(double t, double x)>;

/**
 * This class represents an ODE problem, which consists of a
 * derivative function, as well as the boundary conditions.
 */
class Problem {
  private:
    double t_start_;
    double x_start_;
    Derivative f_;

  public:
    Problem(double t_start, double x_start, Derivative f)
        : t_start_{t_start}, x_start_{x_start}, f_{std::move(f)} {}

    [[nodiscard]] double t_start() const {
        return this->t_start_;
    }

    [[nodiscard]] double x_start() const {
        return this->x_start_;
    }

    [[nodiscard]] const Derivative& f() const {
        return this->f_;
    }
};

} // namespace conv::ode
