#pragma once

using Derivative = double(double t, double x);

// x_{n+1} = x_n + Delta t * f(t_n)
double euler(double t_n, double x_n, double delta_t, Derivative f);
