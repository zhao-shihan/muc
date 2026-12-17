// -*- C++ -*-
//
// Copyright (C) 2021-2026  Shihan Zhao
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#pragma once

#include "muc/detail/c++17/math/constexpr_cmath.h++"
#include "muc/detail/c++17/numeric/tolerance.h++"

#include <algorithm>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>

namespace muc::find_root {

/// @brief Newton's method for finding roots of a function.
/// This function implements the Newton-Raphson method for finding roots of a
/// function. It iteratively calculates the next value using the function and
/// its derivative until convergence.
/// @tparam T The type of the input value.
/// @tparam F The type of the function to evaluate.
/// @tparam DF The type of the derivative function.
/// @param f The function to evaluate.
/// @param df The derivative function.
/// @param x0 The initial guess for the root.
/// @param max_iter The maximum number of iterations allowed (default is 300).
/// @param tol The tolerance configuration for convergence (default is
/// `tolerance<T>{}`).
/// @return A pair containing the root value and a boolean indicating if
/// convergence was achieved.
template<typename T, typename F, typename DF,
         std::enable_if_t<std::is_floating_point_v<T> and
                              std::is_invocable_r_v<T, F, T> and
                              std::is_invocable_r_v<T, DF, T>,
                          bool> = true>
constexpr auto newton(F&& f, DF&& df, T x0, int max_iter = 300,
                      tolerance<T> tol = {}) -> std::pair<T, bool> {
    auto x1{x0 - f(x0) / df(x0)};
    for (int i{}; i < max_iter; ++i) {
        if (muc::isnan(x1)) {
            break;
        }
        if (muc::abs(x1 - x0) <= tol.at(x0, x1)) {
            return {x1, true};
        }
        x0 = x1;
        x1 = x0 - f(x0) / df(x0);
    }
    return {x1, false};
}

/// @brief Secant method for finding roots of a function.
/// This function implements the secant method for finding roots of a function.
/// It iteratively calculates the next value using two initial guesses until
/// convergence.
/// @tparam T The type of the input value.
/// @tparam F The type of the function to evaluate.
/// @param f The function to evaluate.
/// @param x0 The first initial guess for the root.
/// @param x1O The optional second initial guess for the root (default is
/// empty).
/// @param max_iter The maximum number of iterations allowed (default is 300).
/// @param tol The tolerance configuration for convergence (default is
/// `tolerance<T>{}`).
/// @return A pair containing the root value and a boolean indicating if
/// convergence was achieved.
template<typename T, typename F,
         std::enable_if_t<std::is_floating_point_v<T> and
                              std::is_invocable_r_v<T, F, T>,
                          bool> = true>
constexpr auto secant(F&& f, T x0, std::optional<T> x1O = {},
                      int max_iter = 300, tolerance<T> tol = {})
    -> std::pair<T, bool> {
    auto fx0{f(x0)};
    if (fx0 == 0) {
        return {x0, true};
    }
    auto x1{x1O.value_or([&]() {
        const auto delta{tol.at(x0)};
        return x0 + fx0 * 2 * delta / (f(x0 - delta) - f(x0 + delta));
    }())};
    auto fx1{f(x1)};
    auto x2{(x0 * fx1 - x1 * fx0) / (fx1 - fx0)};
    for (int i{}; i < max_iter; ++i) {
        if (muc::isnan(x2)) {
            break;
        }
        if (muc::abs(x2 - x1) <= tol.at(x1, x2)) {
            return {x2, true};
        }
        x0 = x1;
        fx0 = fx1;
        x1 = x2;
        fx1 = f(x2);
        x2 = (x0 * fx1 - x1 * fx0) / (fx1 - fx0);
    }
    return {x2, false};
}

/// @brief Brent's method for finding roots of a function.
/// This function implements the Brent-Dekker method for finding roots of a
/// function. It iteratively narrows down the root using a combination of
/// bisection, secant, and inverse quadratic interpolation. The interval
/// [x1, x2] must bracket a zero: f(x1) and f(x2) must have opposite signs, or
/// one of them must be zero.
/// @tparam T The type of the input value.
/// @tparam F The type of the function to evaluate.
/// @param f The function to evaluate. If f returns NaN, the search fails;
/// infinite values are not rejected.
/// @param x1 One endpoint of the bracket.
/// @param x2 The other endpoint of the bracket.
/// @param max_iter The maximum number of iterations allowed (default is 300).
/// @param tol The tolerance configuration for convergence (default is
/// `tolerance<T>{}`). The convergence tolerance is bounded below by
/// `2 * std::numeric_limits<T>::epsilon() * |b|`.
/// @return A pair containing the estimated root and a boolean indicating if
/// convergence was achieved. On failure, the first element is the evaluated
/// point with the smallest |f|; NaN values are ignored, while infinite values
/// are compared normally. If both initial endpoint values are NaN, x2 is
/// returned.
template<typename T, typename F,
         std::enable_if_t<std::is_floating_point_v<T> and
                              std::is_invocable_r_v<T, F, T>,
                          bool> = true>
constexpr auto brent(F&& f, T x1, T x2, int max_iter = 300,
                     tolerance<T> tol = {}) -> std::pair<T, bool> {
    auto a{x1};
    auto b{x2};
    auto c{x2};
    auto d{x2 - x1};
    auto e{x2 - x1};
    T fa{f(a)};
    T fb{f(b)};
    T fc{fb};
    // Reject NaN endpoints
    if (muc::isnan(fa) or muc::isnan(fb)) {
        return {muc::isnan(fa) ? b : a, false};
    }
    // Reject an interval without a sign change
    if ((fa > 0 and fb > 0) or (fa < 0 and fb < 0)) {
        return {muc::abs(fa) <= muc::abs(fb) ? a : b, false};
    }
    // Select the candidate with the smallest |f| while ignoring NaN values.
    // Return fallback if all candidate values are NaN.
    const auto select_best{
        [](T x1, T f1, T x2, T f2, T x3, T f3, T fallback) -> T {
            auto best_x{fallback};
            auto best_f{std::numeric_limits<T>::quiet_NaN()};
            if (not muc::isnan(f1)) {
                best_x = x1;
                best_f = f1;
            }
            if (not muc::isnan(f2) and
                (muc::isnan(best_f) or muc::abs(f2) < muc::abs(best_f))) {
                best_x = x2;
                best_f = f2;
            }
            if (not muc::isnan(f3) and
                (muc::isnan(best_f) or muc::abs(f3) < muc::abs(best_f))) {
                best_x = x3;
                best_f = f3;
            }
            return best_x;
        }};
    // Start search
    for (int iter{}; iter < max_iter; ++iter) {
        if ((fb > 0 and fc > 0) or (fb < 0 and fc < 0)) {
            c = a;
            fc = fa;
            d = b - a;
            e = d;
        }
        if (muc::abs(fc) < muc::abs(fb)) {
            a = b;
            b = c;
            c = a;
            fa = fb;
            fb = fc;
            fc = fa;
        }
        const auto tolr{
            std::max(tol.at(b, c) / 2,
                     2 * std::numeric_limits<T>::epsilon() * muc::abs(b))};
        const auto xm{(c - b) / 2};
        if (muc::abs(xm) <= tolr or fb == 0) {
            return {b, true};
        }
        if (muc::abs(e) >= tolr and muc::abs(fa) > muc::abs(fb)) {
            T p{};
            T q{};
            const T s{fb / fa};
            if (a == c) {
                p = 2 * xm * s;
                q = 1 - s;
            } else {
                q = fa / fc;
                const auto r1{fb / fc};
                p = s * (2 * xm * q * (q - r1) - (b - a) * (r1 - 1));
                q = (q - 1) * (r1 - 1) * (s - 1);
            }
            if (p > 0) {
                q = -q;
            }
            p = muc::abs(p);
            if (2 * p <
                std::min(3 * xm * q - muc::abs(tolr * q), muc::abs(e * q))) {
                e = d;
                d = p / q;
            } else {
                d = xm;
                e = d;
            }
        } else {
            d = xm;
            e = d;
        }
        a = b;
        fa = fb;
        if (muc::abs(d) > tolr) {
            b += d;
        } else {
            b += (xm > 0) ? tolr : -tolr;
        }
        fb = f(b);
        if (muc::isnan(fb)) {
            return {select_best(a, fa, b, fb, c, fc, b), false};
        }
    }
    // max_iter reached without convergence
    return {select_best(a, fa, b, fb, c, fc, b), false};
}

} // namespace muc::find_root

#ifdef MUC_STATIC_TEST

static_assert([] {
    const auto [x, converged]{muc::find_root::newton(
        [](auto x) {
            return x * x - 1;
        },
        [](auto x) {
            return 2 * x;
        },
        0.5)};
    return converged and muc::abs(x - 1) < 2 * muc::tolerance<double>{}.at(x);
}());

static_assert([] {
    const auto [x, converged]{muc::find_root::secant(
        [](auto x) {
            return x * x - 1;
        },
        0.5)};
    return converged and muc::abs(x - 1) < 2 * muc::tolerance<double>{}.at(x);
}());

static_assert([] {
    const auto [x, converged]{muc::find_root::brent(
        [](auto x) {
            return x * x - 1;
        },
        0.5, 2.5)};
    return converged and muc::abs(x - 1) < 2 * muc::tolerance<double>{}.at(x);
}());

#endif
