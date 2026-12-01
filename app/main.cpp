#include "convergence/ode/euler.hpp"
#include <iostream>
#include <vector>

int main() {
    auto dahlquist = [](double, double x) { return -2.0 * x; };
    const double x_0 = 4.0;
    const double t_0 = 0.0;
    const double t_end = 5.0;
    const double delta_t = 0.1;

    std::vector<double> ts{t_0};
    std::vector<double> xs{x_0};
    double x = x_0;
    double t = t_0;
    while (t < t_end) {
        x = euler(t, x, delta_t, dahlquist);
        t += delta_t;
        ts.push_back(t);
        xs.push_back(x);
    }

    std::cout << "x values:\n";
    for (double x : xs) {
        std::cout << x << ", ";
    }
    std::cout << "\n";
}
