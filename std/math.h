#ifndef STD_MATH_H
#define STD_MATH_H

#include <math.h>

// Standard math functions for Zeno language
double add(double a, double b);
double subtract(double a, double b);
double multiply(double a, double b);
double divide(double a, double b);
double power(double base, double exp);
double sqrt_zeno(double x);
double abs_zeno(double x);

// Math constants
extern const double PI;
extern const double E;

#endif