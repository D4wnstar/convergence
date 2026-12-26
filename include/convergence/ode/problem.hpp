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
    double t0_;
    double x0_;
    Derivative f_;

  public:
    Problem(double t_0, double x_0, Derivative f) : t0_{t_0}, x0_{x_0}, f_{std::move(f)} {}

    [[nodiscard]] constexpr double get_t_0() const {
        return this->t0_;
    }

    [[nodiscard]] constexpr double get_x_0() const {
        return this->x0_;
    }

    [[nodiscard]] constexpr const Derivative& get_f() const {
        return this->f_;
    }
};

} // namespace conv::ode
