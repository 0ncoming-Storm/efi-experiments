#include "math_utils.h"
#include "uefi.h"

/**
 * Approximates the sine of an angle in radians using a Taylor series.
 *
 * @param x The angle in radians.
 * @return The approximate sine of x.
 */
float my_sinf(float x) {
    // Wrap the angle into the [0, 2*PI) range to maintain Taylor series accuracy
    float two_pi = 2.0f * PI;
    x = x - (two_pi * (int)(x / two_pi));
    if (x < 0.0f) {
        x += two_pi;
    }

    // Initialize the first term and running sum of the sine Taylor series:
    // sin(x) = x - x^3/3! + x^5/5! - x^7/7! + ...
    float term = x;
    float sum = x;
    float x_squared = x * x;

    // Compute the next 8 terms iteratively
    for (int i = 1; i <= 8; i++) {
        term *= -x_squared / ((2 * i) * (2 * i + 1));
        sum += term;
    }

    return sum;
}

/**
 * Approximates the cosine of an angle in radians using a Taylor series.
 *
 * @param x The angle in radians.
 * @return The approximate cosine of x.
 */
float my_cosf(float x) {
    // Wrap the angle into the [0, 2*PI) range to maintain Taylor series accuracy
    float two_pi = 2.0f * PI;
    x = x - (two_pi * (int)(x / two_pi));
    if (x < 0.0f) {
        x += two_pi;
    }

    // Initialize the first term and running sum of the cosine Taylor series:
    // cos(x) = 1 - x^2/2! + x^4/4! - x^6/6! + ... == -x_squared / ((2 * i - 1) * (2 * i))
    float term = 1.0f;
    float sum = 1.0f;
    float x_squared = x * x;

    // Compute the next 8 terms iteratively
    for (int i = 1; i <= 8; i++) {
        term *= -x_squared / ((2 * i - 1) * (2 * i));
        sum += term;
    }

    return sum;
}

/**
 * Computes the absolute value of a 32-bit signed integer.
 *
 * @param v The input integer.
 * @return The non-negative magnitude of v.
 */
int32_t manual_abs(int32_t v) {
    return (v < 0) ? -v : v;
}

/**
 * Generates a pseudo-random floating-point number in the range [0.0, 0.999].
 *
 * @return A random float between 0.0f and 0.999f.
 */
float random_float() {
    return (float)(rand() % 1000) / 1000.0f;
}
