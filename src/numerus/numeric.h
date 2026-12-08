/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "../bug/eabi.h"

#include <bug/compiler.h>
#include "constants.h"
#include "ieee754.h"
#include "libm.h"

namespace numerus
{

	constexpr double taylor_eps = 1e-20;

	inline void not_constexpr() {}

	inline constexpr bool std_math_is_constexpr = bug_is_constexpr_expr(std::sqrt(2.0));

	template <typename T>
	static inline constexpr auto raw(T x)
	{
		if constexpr(std::is_floating_point_v<T>)
		{
			return x;
		}
		else
		{
			return x.v;
		}
	}

	template <typename number_t, class cb_t, typename... rest_t>
	constexpr number_t apply(cb_t&& cb, number_t x, rest_t... xs)
	{
		auto result = cb(raw(x), raw(xs)...);
		if constexpr(std::is_floating_point_v<number_t>)
		{
			return (number_t)result;
		}
		else
		{
			return number_t{(typename number_t::value_t)result};
		}
	}

	template <typename... args_t>
	constexpr bool all_raw_float_type_helper_v
		= (std::is_same_v<decltype(raw(std::declval<args_t>())), float> && ...);

	template <typename number_t, class cb_f32_t, class cb_std_t, typename... rest_t>
	constexpr number_t route_runtime(cb_f32_t&& cb_f32, cb_std_t&& cb_std, number_t x, rest_t... xs)
	{
		if constexpr(all_raw_float_type_helper_v<number_t, rest_t...>)
		{
			return apply(cb_f32, x, xs...);
		}
		else
		{
			return apply(cb_std, x, xs...);
		}
	}

	template <typename number_t,
			  class cb_const_t,
			  class cb_f32_t,
			  class cb_std_t,
			  typename... rest_t>
	constexpr number_t
	route(cb_const_t&& cb_const, cb_f32_t&& cb_f32, cb_std_t&& cb_std, number_t x, rest_t... xs)
	{
		if constexpr(std_math_is_constexpr)
		{
			return route_runtime(cb_f32, cb_std, x, xs...);
		}
		else if(bug_is_constant_evaluated())
		{
			return apply([cb_const](auto... v) { return cb_const((double)v...); }, x, xs...);
		}
		else
		{
			not_constexpr();
			return route_runtime(cb_f32, cb_std, x, xs...);
		}
	}

	constexpr double cexp_abs(double x)
	{ return x < 0 ? -x : x; }

	template <typename integer_t>
	constexpr integer_t isqrt_impl(integer_t sq, integer_t dlt, integer_t value)
	{ return sq <= value ? isqrt_impl(sq + dlt, dlt + 2, value) : (dlt >> 1) - 1; }

	template <typename integer_t>
	constexpr integer_t isqrt(integer_t value)
	{ return isqrt_impl<integer_t>(1, 3, value); }

	template <class approx_t>
	constexpr double cexp_newton(double x, double x0, double x1, approx_t d)
	{
		while(x1 != x0)
		{
			x0 = x1;
			x1 = d(x, x0);
		}
		return x1;
	}

	template <class cb_t>
	constexpr double cexp_taylor(double x, double first, cb_t cb)
	{
		double r = first;
		double t = first;
		double a = 0;

		for(;;)
		{
			a += 1;

			t = cb(a, x, t);

			if(r + t == r)
			{
				return r;
			}

			r += t;
		}
	}

	constexpr double cexp_sqrt(double x)
	{
		bug_assert(x >= 0);
		bug_assert(is_finite(x));

		return cexp_newton(x, 0, x, [&](double x, double x0) { return (x0 + x / x0) / 2; });
	}

	constexpr double cexp_cbrt(double x)
	{
		bug_assert(x >= 0);
		bug_assert(is_finite(x));

		if(x == 0)
		{
			return 0;
		}
		if(x == 1)
		{
			return 1;
		}

		uint64_t ix = 0;
		std::memcpy(&ix, &x, sizeof(double));
		ix		 = ix / 3 + 0x2a9f7893e0000000ULL;
		double y = 0.0;
		std::memcpy(&y, &ix, sizeof(double));

		for(int i = 0; i < 6; ++i)
		{
			y = (2 * y + x / (y * y)) / 3;
		}

		return y;
	}

	constexpr double cexp_fmod(double x, double y)
	{ return x - (double)(long long)(x / y) * y; }

	constexpr double cexp_sin(double x)
	{
		x = cexp_fmod(x, two_pi_d);
		if(x > pi_d)
		{
			x -= two_pi_d;
		}
		if(x < -pi_d)
		{
			x += two_pi_d;
		}
		return cexp_taylor(x, x, [](double a, double x, double t) {
			return t * -x * x / ((2 * a + 1) * (2 * a));
		});
	}

	constexpr double cexp_cos(double x)
	{
		x = cexp_fmod(x, two_pi_d);
		if(x > pi_d)
		{
			x -= two_pi_d;
		}
		if(x < -pi_d)
		{
			x += two_pi_d;
		}
		return cexp_taylor(x, 1.0, [](double a, double x, double t) {
			return t * -x * x / ((2 * a) * (2 * a - 1));
		});
	}

	constexpr double cexp_tan(double x)
	{ return cexp_sin(x) / cexp_cos(x); }

	constexpr double cexp_ldexp(double x, int exp)
	{
		if(x == 0 || exp == 0)
		{
			return x;
		}
		if(exp > 0)
		{
			for(int i = 0; i < exp; ++i)
			{
				x *= 2;
			}
		}
		else
		{
			for(int i = 0; i < -exp; ++i)
			{
				x /= 2;
			}
		}
		return x;
	}

	constexpr double cexp_exp(double x)
	{
		if(x == 0)
		{
			return 1;
		}
		if(x < 0)
		{
			return (double)1 / cexp_exp(-x);
		}

		if(cexp_abs(x) < (double)1e-8)
		{
			double sum	= 1;
			double term = 1;
			for(int n = 1; n < 32; ++n)
			{
				term *= x / n;
				sum += term;
				if(cexp_abs(term) < taylor_eps)
				{
					break;
				}
			}
			return sum;
		}

		const double LN2 = ln2_d;
		int			 k	 = static_cast<int>(x / LN2 + (x > 0 ? (double)0.5 : (double)-0.5));
		double		 r	 = x - k * LN2;

		double sum	= 1;
		double term = 1;
		for(int n = 1; n < 64; ++n)
		{
			term *= r / n;
			sum += term;
			if(cexp_abs(term) < taylor_eps)
			{
				break;
			}
		}

		return cexp_ldexp(sum, k);
	}

	constexpr double cexp_sinh(double x)
	{
		if(cexp_abs(x) < (double)1e-5)
		{
			double x2	= x * x;
			double term = x;
			double sum	= x;
			for(int n = 1; n < 40; ++n)
			{
				term *= x2 / ((2 * n) * (2 * n + 1));
				sum += term;
				if(cexp_abs(term) < taylor_eps)
				{
					break;
				}
			}
			return sum;
		}
		return (cexp_exp(x) - cexp_exp(-x)) / 2;
	}

	constexpr double cexp_cosh(double x)
	{
		return cexp_taylor(x, 1.0, [](double a, double x, double t) {
			return t * x * x / ((2 * a) * (2 * a - 1));
		});
	}

	constexpr double cexp_log(double x)
	{
		bug_assert(x > 0);
		bug_assert(is_finite(x));

		const double LN2 = ln2_d;
		int			 k	 = 0;
		double		 y	 = x;

		while(y > (double)1.5)
		{
			y *= (double)0.5;
			++k;
		}
		while(y < (double)0.75)
		{
			y *= 2;
			--k;
		}

		double z	= y - 1;
		double sum	= 0;
		double term = z;
		for(int n = 1; n < 64; ++n)
		{
			double add = (n & 1 ? 1 : -1) * term / n;
			sum += add;
			term *= z;
			if(cexp_abs(add) < taylor_eps)
			{
				break;
			}
		}
		return k * LN2 + sum;
	}

	constexpr double cexp_log10(double x)
	{ return cexp_log(x) / cexp_log(10.0); }

	constexpr double cexp_log2(double x)
	{ return cexp_log(x) / cexp_log(2.0); }

	constexpr double cexp_exp2(double x)
	{
		constexpr double ln2 = ln2_d;
		return cexp_exp(x * ln2);
	}

	constexpr double cexp_powi(double base, int exp)
	{
		bug_assert(exp >= 0);
		double res = 1.0;
		while(exp > 0)
		{
			if(exp % 2 == 1)
			{
				res *= base;
			}
			base *= base;
			exp /= 2;
		}
		return res;
	}

	constexpr double cexp_pow(double base, double exp)
	{
		if(exp < (double)0.0)
		{
			return (double)1.0 / cexp_pow(base, -exp);
		}
		int	   integer_part	   = (int)exp;
		double fractional_part = exp - integer_part;
		return cexp_powi(base, integer_part)
			   * (fractional_part == (double)0.5
					  ? cexp_sqrt(base)
					  : (fractional_part == (double)0.0
							 ? (double)1.0
							 : cexp_exp(fractional_part * cexp_log(base))));
	}

	template <typename fix_t>
	constexpr fix_t sqrt(fix_t x)
	{
		return route(
			cexp_sqrt,
			[](auto... v) { return libm::sqrt(v...); },
			[](auto... v) { return std::sqrt(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t cbrt(fix_t x)
	{
		return route(
			cexp_cbrt,
			[](auto... v) { return libm::cbrt(v...); },
			[](auto... v) { return std::cbrt(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t sin(fix_t x)
	{
		return route(
			cexp_sin,
			[](auto... v) { return libm::sin(v...); },
			[](auto... v) { return std::sin(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t cos(fix_t x)
	{
		return route(
			cexp_cos,
			[](auto... v) { return libm::cos(v...); },
			[](auto... v) { return std::cos(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t sinh(fix_t x)
	{
		return route(
			cexp_sinh,
			[](auto... v) { return libm::sinh(v...); },
			[](auto... v) { return std::sinh(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t cosh(fix_t x)
	{
		return route(
			cexp_cosh,
			[](auto... v) { return libm::cosh(v...); },
			[](auto... v) { return std::cosh(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t tan(fix_t x)
	{
		return route(
			cexp_tan,
			[](auto... v) { return libm::tan(v...); },
			[](auto... v) { return std::tan(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t exp(fix_t x)
	{
		return route(
			cexp_exp,
			[](auto... v) { return libm::exp(v...); },
			[](auto... v) { return std::exp(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t log(fix_t x)
	{
		return route(
			cexp_log,
			[](auto... v) { return libm::log(v...); },
			[](auto... v) { return std::log(v...); },
			x);
	}

	template <typename fix_t>
	constexpr fix_t abs(fix_t x)
	{ return x > 0 ? x : -x; }

	template <typename number_t>
	constexpr number_t clamp(number_t x, number_t lo, number_t hi)
	{ return x < lo ? lo : (x > hi ? hi : x); }

	template <typename fix_t>
	constexpr fix_t log10(fix_t x)
	{
		constexpr auto s = fix_t{1} / log(fix_t{10});
		return log(x) * s;
	}

	template <typename fix_t>
	constexpr fix_t log2(fix_t x)
	{
		constexpr auto s = fix_t{1} / log(fix_t{2});
		return log(x) * s;
	}

	template <typename fix_t>
	constexpr fix_t pow(fix_t base, fix_t exp)
	{
		return route(
			cexp_pow,
			[](auto... v) { return libm::pow(v...); },
			[](auto... v) { return std::pow(v...); },
			base,
			exp);
	}

	template <typename fix_t>
	constexpr fix_t atanbp(fix_t x)
	{
		bug_assert(x >= fix_t{-1.0f} && x <= fix_t{1.0f});

		constexpr fix_t a1	= fix_t{0.99997726f};
		constexpr fix_t a3	= fix_t{-0.33262347f};
		constexpr fix_t a5	= fix_t{0.19354346f};
		constexpr fix_t a7	= fix_t{-0.11643287f};
		constexpr fix_t a9	= fix_t{0.05265332f};
		constexpr fix_t a11 = fix_t{-0.01172120f};

		const fix_t xx = x * x;

		return x * (a1 + xx * (a3 + xx * (a5 + xx * (a7 + xx * (a9 + xx * a11)))));
	}

	constexpr double cexp_atan(double x)
	{
		const bool		 swap = (x > 1) || (x < -1);
		const double	 y	  = swap ? double{1} / x : x;
		const double	 xx	  = y * y;
		constexpr double a1 = 0.99997726, a3 = -0.33262347, a5 = 0.19354346;
		constexpr double a7 = -0.11643287, a9 = 0.05265332, a11 = -0.01172120;
		const double	 z = y * (a1 + xx * (a3 + xx * (a5 + xx * (a7 + xx * (a9 + xx * a11)))));
		return swap ? (x > 0 ? half_pi_d : -half_pi_d) - z : z;
	}

	template <typename fix_t>
	constexpr fix_t atan(fix_t x)
	{
		return route(
			cexp_atan,
			[](auto... v) { return libm::atan(v...); },
			[](auto... v) { return std::atan(v...); },
			x);
	}

	constexpr double cexp_asin_series(double y)
	{
		const double yy	 = y * y;
		double		 t	 = y;
		double		 sum = y;
		for(int n = 1; n <= 40; ++n)
		{
			t *= yy * (2 * n - 1) * (2 * n - 1) / ((2 * n) * (2 * n + 1));
			if(sum + t == sum)
			{
				break;
			}
			sum += t;
		}
		return sum;
	}

	constexpr double cexp_asin(double x)
	{
		if(x >= 1)
		{
			return half_pi_d;
		}
		if(x <= -1)
		{
			return -half_pi_d;
		}
		const double ax = x < 0 ? -x : x;
		const double a	= 2 * ax > 1 ? half_pi_d - 2 * cexp_asin_series(cexp_sqrt((1 - ax) / 2))
									 : cexp_asin_series(ax);
		return x < 0 ? -a : a;
	}

	template <typename fix_t>
	constexpr fix_t asin(fix_t x)
	{
		return route(
			cexp_asin,
			[](auto... v) { return libm::asin(v...); },
			[](auto... v) { return std::asin(v...); },
			x);
	}

	constexpr double cexp_i0(double x)
	{
		const double halfx = x / 2;
		double		 sum   = 1.0;
		double		 t	   = 1.0;
		for(int k = 1; k <= 50; ++k)
		{
			const double r = halfx / (double)k;
			t *= r * r;
			if(sum + t == sum)
			{
				break;
			}
			sum += t;
		}
		return sum;
	}

	template <typename fix_t>
	constexpr fix_t i0(fix_t x)
	{
		return apply([](auto v) { return cexp_i0((double)v); }, x);
	}

	template <typename number_t>
	constexpr bool num_is_up(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			return is_finite(x) && x >= (number_t)0 && x <= (number_t)1;
		}
		else
		{
			return x.is_finite() && x.is_up();
		}
	}

	template <typename number_t>
	constexpr bool num_is_bp(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			return is_finite(x) && x >= (number_t)-1 && x <= (number_t)1;
		}
		else
		{
			return x.is_finite() && x.is_bp();
		}
	}

	template <typename number_t>
	constexpr bool num_is_pi(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			return is_finite(x) && x >= (number_t)0 && x <= pi_v<number_t>;
		}
		else
		{
			return x.is_finite() && x.is_pi();
		}
	}

	template <typename number_t>
	constexpr bool num_is_rad(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			return is_finite(x) && x >= (number_t)0 && x <= two_pi_v<number_t>;
		}
		else
		{
			return x.is_finite() && x.is_gez() && x <= number_t::PI() + number_t::PI();
		}
	}
} // namespace numerus