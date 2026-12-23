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
    double t_0;
    double x_0;
    Derivative f;

  public:
    Problem(double t_0, double x_0, Derivative f) : t_0{t_0}, x_0{x_0}, f{std::move(f)} {}

    [[nodiscard]] constexpr double get_t_0() const {
        return this->t_0;
    }

    [[nodiscard]] constexpr double get_x_0() const {
        return this->x_0;
    }

    [[nodiscard]] constexpr const Derivative& get_f() const {
        return this->f;
    }
};

} // namespace conv::ode
