/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

#include "../bug/eabi.h"

#include "constants.h"

namespace numerus
{
	template <typename value_t, typename accum_t, int32_t frac_bits>
	constexpr value_t form_fixed_sqrt(value_t v)
	{
		if(v <= 0)
		{
			return value_t{0};
		}

		accum_t x	= (accum_t)v << frac_bits;
		accum_t res = 0;
		accum_t bit = (accum_t)1 << ((sizeof(accum_t) * 8 - 2) & ~1);

		while(bit > x)
		{
			bit >>= 2;
		}

		while(bit != 0)
		{
			if(x >= res + bit)
			{
				x -= res + bit;
				res = (res >> 1) + bit;
			}
			else
			{
				res >>= 1;
			}
			bit >>= 2;
		}

		return (value_t)res;
	}

	template <typename number_t>
	constexpr number_t form_min(number_t a, number_t b)
	{ return a < b ? a : b; }

	template <typename number_t>
	constexpr number_t form_max(number_t a, number_t b)
	{ return a > b ? a : b; }

	template <typename number_t>
	constexpr number_t form_slice(number_t t, int32_t start, int32_t count, int32_t slices)
	{
		const number_t x  = t.clamp_up() * slices;
		const number_t fz = number_t::ONE() * start;
		const number_t fo = number_t::ONE() * (start + count);

		if(x <= fz)
		{
			return number_t::ZERO();
		}

		if(x >= fo)
		{
			return number_t::ONE();
		}

		return (x - fz) * number_t::NTH(count);
	}

	template <typename number_t>
	constexpr number_t form_slice(number_t t, int32_t n, int32_t slices)
	{ return form_slice(t, n, 1, slices); }

	template <typename number_t>
	constexpr number_t form_nsinup(number_t r)
	{
		constexpr number_t half = number_t::ONE() / 2;
		constexpr number_t two	= number_t::ONE() * 2;
		constexpr number_t four = number_t::ONE() * 4;

		const number_t s = r > half ? -four : four;
		const number_t t = (r - half).abs();

		return (t * t * -two + t) * s + half;
	}

	template <typename number_t>
	constexpr number_t form_nsinbp(number_t r)
	{
		constexpr number_t half = number_t::ONE() / 2;
		constexpr number_t two	= number_t::ONE() * 2;
		constexpr number_t eig	= number_t::ONE() * 8;

		const number_t s = r > half ? -eig : eig;
		const number_t t = (r - half).abs();

		return (t * t * -two + t) * s;
	}

	template <typename number_t>
	constexpr number_t form_ncosup(number_t r)
	{ return form_nsinup((r + number_t::NTH(4)).ufrac()); }

	template <typename number_t>
	constexpr number_t form_ncosbp(number_t r)
	{ return form_nsinbp((r + number_t::NTH(4)).ufrac()); }

	template <typename number_t>
	constexpr number_t form_nsinbp5(number_t r)
	{
		r = r.ufrac();
		r *= 4;

		number_t t = r.ufrac();

		const int32_t q = r.ifloor();

		switch(q)
		{
			case 0: break;
			case 1: t = t.flip(); break;
			case 2: break;
			case 3: t = t.flip(); break;
		}

		constexpr number_t a5 = number_t{0.0547170598130506};
		constexpr number_t a4 = number_t{0.0353231958623397};
		constexpr number_t a3 = number_t{-0.664001244368935};
		constexpr number_t a2 = number_t{0.00316466189864917};
		constexpr number_t a1 = number_t{1.57079632679490};

		const auto s = q >= 2 ? -1 : 1;

		return ((((a5 * t + a4) * t + a3) * t + a2) * t + a1) * t * s;
	}

	template <typename number_t>
	constexpr number_t form_sel3(int32_t i, number_t a, number_t b, number_t c)
	{
		switch(i)
		{
			default: bug_assert(false);
			//falls through
			case 0: return a;
			case 1: return b;
			case 2: return c;
		}
	}

	template <typename number_t>
	constexpr number_t form_sel4(int32_t i, number_t a, number_t b, number_t c, number_t d)
	{
		switch(i)
		{
			default: bug_assert(false);
			//falls through
			case 0: return a;
			case 1: return b;
			case 2: return c;
			case 3: return d;
		}
	}

	template <typename bits_t>
	constexpr std::uint32_t form_sel_bit(std::size_t pos, bits_t bit)
	{ return (std::uint32_t(bit) << pos); }

	template <std::size_t... Is, typename... bits_t>
	constexpr std::uint32_t form_sel_index(std::index_sequence<Is...>, bits_t... bits)
	{ return (form_sel_bit(Is, bits) + ... + 0u); }

	template <typename T, typename... bits_t>
	constexpr T form_sel(const std::array<T, (1u << sizeof...(bits_t))>& values, bits_t... bits)
	{ return values[form_sel_index(std::make_index_sequence<sizeof...(bits_t)>{}, bits...)]; }

	template <typename number_t, typename val_t>
	constexpr val_t form_lerp(number_t t, val_t a, val_t b)
	{ return (b - a) * t + a; }

	template <typename number_t, typename val_t>
	constexpr val_t
	form_lerp2d(number_t t, number_t s, val_t t0s0, val_t t1s0, val_t t0s1, val_t t1s1)
	{ return form_lerp(s, form_lerp(t, t0s0, t1s0), form_lerp(t, t0s1, t1s1)); }

	template <typename number_t, typename val_t>
	constexpr val_t form_lerp_peak(number_t t, val_t a, val_t b)
	{ return form_lerp(t, a, b).max(b); }

	template <typename number_t, typename... rest_t>
	constexpr number_t form_lerp(number_t t, number_t a, number_t b, number_t c, rest_t... rest)
	{
		constexpr uint32_t			  n = 3 + sizeof...(rest_t);
		const std::array<number_t, n> x = {a, b, c, rest...};
		const number_t				  l = t.clamp_up() * (n - 1);
		const uint32_t				  i = (uint32_t)l.ifloor_positive();
		return i >= n - 1 ? x[n - 1] : l.ufrac().lerp(x[i], x[i + 1]);
	}

	template <typename number_t>
	constexpr number_t form_lerp(number_t s, uint32_t n, const number_t* x)
	{
		const number_t l = s.clamp(number_t::ZERO(), number_t::ONE() - number_t::EPS()) * (n - 1);
		const uint32_t i = (uint32_t)l.ifloor_positive();
		const number_t t = l.sfrac();
		return t.lerp(x[i], x[i + 1]);
	}

	template <typename number_t, class cba_t, class cbb_t>
	constexpr number_t
	form_lerp_cb(number_t t, number_t a, number_t b, number_t c, cba_t ca, cbb_t cb)
	{
		const number_t l = t.clamp_up() * 2;
		const int32_t  i = l.ifloor_positive();
		const number_t f = l.sfrac();

		switch(i)
		{
			default: bug_assert(false);
			//falls through
			case 0: return ca(f).lerp(a, b);
			case 1: return cb(f).lerp(b, c);
			case 2: return c;
		}
	}

	template <typename number_t>
	constexpr number_t form_map(number_t t, number_t a, number_t b, number_t c, number_t d)
	{
		const number_t dx = b - a;

		dx.assert_positive();

		return form_lerp(((t - a) / dx).clamp_up(), c, d);
	}

	template <typename number_t, size_t count>
	constexpr number_t form_map(number_t t, std::array<std::pair<number_t, number_t>, count> pts)
	{
		if(t < pts[0].first)
		{
			return pts[0].second;
		}

		for(size_t i = 1; i < count; i++)
		{
			if(t <= pts[i].first)
			{
				const number_t dx = pts[i].first - pts[i - 1].first;
				dx.assert_positive();
				return form_lerp(
					((t - pts[i - 1].first) / dx).clamp_up(), pts[i - 1].second, pts[i].second);
			}
		}

		return pts[count - 1].second;
	}

	template <typename number_t>
	constexpr number_t form_dzbp(number_t x, number_t zone)
	{
		const number_t a = x.abs();

		if(a > zone)
		{
			const number_t scale = (number_t::ONE() - zone - number_t::EPS()).inv().abs();
			return (x.sign() * (a - zone) * scale).clamp_bp();
		}
		else
		{
			return number_t::ZERO();
		}
	}

	template <typename number_t>
	constexpr number_t form_dzup(number_t x, number_t zone)
	{ return form_dzbp(x.up2bp(), zone).bp2up(); }

	template <typename number_t>
	constexpr number_t form_sqrtish(number_t x)
	{
		constexpr number_t a1 = number_t::FRACTION(291, 130);
		constexpr number_t a2 = number_t::FRACTION(257, 130);
		constexpr number_t a3 = number_t::FRACTION(48, 65);
		return ((x * a3 - a2) * x + a1) * x;
	}

	template <typename number_t>
	constexpr number_t form_one_of_n(number_t x, uint32_t N, number_t* n)
	{
		for(size_t i = 0; i < N; i++)
		{
			n[i] = number_t{0};
		}

		number_t sn = x.clamp_up() * (N - 1);
		uint32_t in = (uint32_t)sn.ifloor_positive();
		number_t fn = sn.ufrac();

		in += 1;

		if(in == N)
		{
			n[N - 1] = number_t::ONE();
			return number_t::ONE();
		}

		n[in - 1] = fn.flip();
		n[in]	  = fn;

		return number_t::ONE();
	}

	template <typename number_t>
	constexpr number_t form_one_to_n(number_t x, uint32_t N, number_t* n)
	{
		number_t sn	 = x.clamp_up() * (N - 1);
		uint32_t in	 = (uint32_t)sn.ifloor_positive();
		number_t fn	 = sn.ufrac();
		number_t sum = number_t::ZERO();

		for(uint32_t i = 0; i < N; i++)
		{
			if(i <= in)
			{
				n[i] = number_t::ONE();
			}
			else if(i == in + 1)
			{
				n[i] = fn;
			}
			else
			{
				n[i] = number_t::ZERO();
			}
			sum += n[i];
		}

		return sum;
	}

	template <typename number_t>
	constexpr number_t form_knob_multi_blend(size_t n, size_t N, number_t x)
	{
		if(N == 1)
		{
			return number_t::ONE();
		}

		const auto nth = number_t::FRACTION(n, N - 1);

		return ((x - nth).abs() * (N - 1)).clamp_up().flip();
	}

	template <typename number_t>
	constexpr number_t form_nexp(number_t t)
	{
		const number_t x = t.clamp_up();

		switch((x * 4).ifloor())
		{
			default: bug_assert(false);
			//falls through
			case 0: {
				return (x * (x * (x * -20 + 17) - 6) + 1).clamp_up();
			}
			case 1: {
				constexpr number_t b0 = number_t::FRACTION(11, 16);
				constexpr number_t b1 = number_t::FRACTION(9, 4);
				return (b0 + x * (x * 2 - b1)).clamp_up();
			}
			case 2:
			case 3: {
				return (number_t::NTH(4) + x * ((x / 4) - number_t::NTH(2))).clamp_up();
			}
			case 4: return number_t::ZERO();
		}
	}

	template <typename number_t>
	constexpr number_t form_twooct(number_t x)
	{ return x * x * 2 + x + number_t::ONE(); }

	template <typename number_t>
	constexpr number_t form_oneoct(number_t x)
	{ return (x * x + x + number_t::ONE()) / 2; }

	template <typename number_t>
	constexpr number_t form_asymo(number_t x, number_t s = number_t::ONE() * 4)
	{
		x				 = x.clamp_up();
		const number_t d = number_t::ONE() + s - s * x;
		return x / d;
	}

	template <typename number_t>
	constexpr number_t form_asymz(number_t x, number_t s = number_t::ONE() * 4)
	{
		x				  = x.clamp_up();
		const number_t sx = s * x;
		const number_t n  = x + sx;
		const number_t d  = number_t::ONE() + sx;
		return n / d;
	}

	template <typename number_t>
	constexpr number_t form_smoothstep(number_t t)
	{ return t * t * (number_t::ONE() * 3 - t * 2); }

	template <typename number_t>
	constexpr number_t form_smootherstep(number_t t)
	{ return t * t * t * (t * (t * 6 - number_t::ONE() * 15) + number_t::ONE() * 10); }

	template <typename number_t>
	constexpr number_t form_smootheststep(number_t t)
	{
		const number_t t2 = t * t;
		const number_t t3 = t2 * t;
		const number_t t4 = t3 * t;
		return t4 * (number_t::ONE() * 35 - t * 84 + t2 * 70 - t3 * 20);
	}

	template <typename param_t, typename value_t>
	constexpr value_t form_hermite(param_t t, value_t p0, value_t m0, value_t p1, value_t m1)
	{
		const param_t tt  = t * t;
		const param_t ttt = tt * t;
		const param_t h00 = ttt * 2 - tt * 3 + param_t::ONE();
		const param_t h10 = ttt - tt * 2 + t;
		const param_t h01 = tt * 3 - ttt * 2;
		const param_t h11 = ttt - tt;
		return p0 * h00 + m0 * h10 + p1 * h01 + m1 * h11;
	}

	template <typename param_t, typename value_t>
	constexpr value_t form_bezier2(param_t t, value_t p0, value_t p1, value_t p2)
	{
		const param_t u	 = param_t::ONE() - t;
		const param_t uu = u * u;
		const param_t tt = t * t;
		return p0 * uu + p1 * (u * t * 2) + p2 * tt;
	}

	template <typename param_t, typename value_t>
	constexpr value_t form_bezier3(param_t t, value_t p0, value_t p1, value_t p2, value_t p3)
	{
		const param_t u	  = param_t::ONE() - t;
		const param_t uu  = u * u;
		const param_t uuu = uu * u;
		const param_t tt  = t * t;
		const param_t ttt = tt * t;
		return p0 * uuu + p1 * (uu * t * 3) + p2 * (u * tt * 3) + p3 * ttt;
	}

	template <typename param_t, typename value_t>
	constexpr value_t form_catmull_rom(param_t t, value_t p0, value_t p1, value_t p2, value_t p3)
	{
		const param_t tt  = t * t;
		const param_t ttt = tt * t;
		const value_t c1  = (p2 - p0) * t;
		const value_t c2  = (p0 * 2 - p1 * 5 + p2 * 4 - p3) * tt;
		const value_t c3  = (p1 * 3 - p0 + p3 - p2 * 3) * ttt;
		return (p1 * 2 + c1 + c2 + c3) * param_t::FRACTION(1, 2);
	}

	template <typename number_t>
	constexpr number_t form_soft_clip3(number_t x)
	{
		constexpr number_t one = number_t::ONE();
		constexpr number_t oh  = number_t::FRACTION(3, 2);
		constexpr number_t s   = number_t::FRACTION(4, 27);

		x = x.clamp(-oh, oh);

		return (x * (one - s * x * x)).clamp_bp();
	}

	template <typename number_t>
	constexpr number_t form_soft_clip5(number_t x)
	{
		constexpr number_t a5 = number_t::NTH(64);
		constexpr number_t a3 = number_t::FRACTION(3, 16);

		const number_t x2 = x * x;
		const number_t x3 = x2 * x;
		const number_t y  = x - x3 * (a3 + x2 * a5);

		return y.clamp_bp();
	}

	template <typename number_t>
	constexpr static number_t form_lin_clip(number_t x)
	{
		constexpr number_t tl = number_t::FRACTION(2, 3);
		constexpr number_t th = number_t::FRACTION(3, 2);
		constexpr number_t a3 = number_t::FRACTION(36, 125);
		constexpr number_t a2 = number_t::FRACTION(-192, 125);
		constexpr number_t a1 = number_t::FRACTION(333, 125);
		constexpr number_t a0 = number_t::FRACTION(-64, 125);

		const number_t xa = x.abs();

		if(xa <= tl)
		{
			return x;
		}
		else if(xa >= th)
		{
			return x.sign();
		}
		else
		{
			return ((((a3 * xa + a2) * xa + a1) * xa + a0) * x.sign()).clamp_bp();
		}
	}

	template <typename number_t>
	constexpr static number_t form_lin_clip(number_t x, number_t scl)
	{ return form_lin_clip(x * scl) / scl; }

	template <typename number_t>
	constexpr number_t form_limit_no_gain(number_t x)
	{
		if(x < number_t::ONE() / 2)
		{
			return number_t::ONE();
		}
		else if(x > number_t::ONE() * 2)
		{
			return x.inv();
		}
		else
		{
			constexpr number_t a0 = -number_t::FRACTION(5, 27);
			constexpr number_t a1 = number_t::FRACTION(16, 9);
			constexpr number_t a2 = -number_t::FRACTION(8, 9);
			constexpr number_t a3 = number_t::FRACTION(4, 27);

			const number_t y = a0 + x * (a1 + x * (a2 + x * a3));

			return y / x;
		}
	}

	template <typename number_t>
	constexpr number_t form_limit_soft(number_t x)
	{ return x > number_t::ONE() ? x.inv() : number_t::ONE() * 2 - x; }

	template <typename number_t>
	constexpr number_t form_limit_hard(number_t x)
	{ return x > number_t::ONE() ? x.inv() : number_t::ONE(); }

	template <typename number_t>
	constexpr number_t form_compress_knob(number_t b, bool increased_range)
	{
		const number_t t = b.flip().sqr();
		const number_t c = increased_range ? number_t{16.0f} : number_t{8.0f};
		return t > number_t{0.5f} ? ((t - number_t{0.5f}) * number_t{2.0f}).lerp(number_t{2.0f}, c)
								  : (t * number_t{2.0f}).lerp(number_t{0.1f}, number_t{2.0f});
	}

	template <typename number_t>
	constexpr number_t form_compress(number_t n, number_t t, bool increased_range)
	{
		n = n.clamp_up();
		n = form_compress_knob(n, increased_range);
		bug_assert(n > number_t{0.0f});
		const number_t x = t > number_t::ONE() ? t.inv() : (n + t - n * t).inv();
		bug_assert(x >= number_t{0.0f});
		return x;
	}

	template <typename number_t>
	constexpr number_t form_expand(number_t n, number_t t)
	{
		if(t >= n || n < number_t{1.0e-6f})
		{
			return number_t::ONE();
		}
		if(t == number_t::ZERO())
		{
			return number_t::ZERO();
		}
		return (n * number_t{2.0f} - t) * t / (n * n);
	}

	template <typename number_t>
	constexpr number_t form_hard_clip(number_t x)
	{ return x.clamp_bp(); }

	template <typename number_t>
	constexpr number_t form_atanish(number_t x)
	{
		const auto a  = x.abs();
		const auto xx = x * x;
		const auto t  = ((number_t{1.65f} * xx + 1) / (xx + 1)) * a / (a + 1);
		return x < 0 ? -t : t;
	}

	template <typename number_t, typename ms_t, std::enable_if_t<std::is_integral_v<ms_t>, int> = 0>
	constexpr number_t form_coef_ms(uint32_t sample_rate, ms_t ms, uint32_t tau = 3)
	{
		bug_assert(sample_rate != 0);

		return ms ? number_t::FRACTION((uint64_t)1000 * tau, (uint64_t)ms * sample_rate)
				  : number_t::ONE();
	}

	template <typename number_t, typename hz_t, std::enable_if_t<std::is_integral_v<hz_t>, int> = 0>
	constexpr number_t form_coef_hz(uint32_t sample_rate, hz_t hz, uint32_t tau = 3)
	{
		bug_assert(sample_rate != 0);

		return number_t::FRACTION((uint64_t)hz * tau, sample_rate);
	}

	template <typename number_t>
	constexpr number_t form_powi(number_t v, int32_t p)
	{
		number_t x = number_t::ONE();

		for(int i = 0; i < p; i++)
		{
			x *= v;
		}

		return x;
	}

	template <typename number_t>
	constexpr number_t form_median(number_t a, number_t b, number_t c)
	{ return (b < a) ? (b < c) ? (c < a) ? c : a : b : (a < c) ? (c < b) ? c : b : a; }

	template <typename number_t>
	inline constexpr number_t form_oct2hz(number_t oct)
	{ return oct.exp2() * (number_t)c0_hz_s; }

	template <typename param_t, typename value_t>
	inline constexpr value_t form_nurb(param_t t, value_t x0, value_t x1, value_t x2, value_t x3)
	{
		constexpr param_t scale = param_t::NTH(6);
		constexpr param_t one	= param_t::ONE();

		const param_t  t2	= t * t;
		const param_t  t3	= t2 * t;
		const param_t  t3_3 = t3 * 3;
		const param_t  t2_3 = t2 * 3;
		const param_t  t_3	= t * 3;
		const param_t  a0	= -t3 + t2_3 - t_3 + one;
		const param_t  a1	= t3_3 - t2 * 6 + one * 4;
		const param_t  a2	= -t3_3 + t2_3 + t_3 + one;
		const param_t& a3	= t3;
		return (x0 * a0 + x1 * a1 + x2 * a2 + x3 * a3) * scale;
	}

	template <typename value_t>
	inline constexpr value_t form_max(value_t x0, value_t x1, value_t x2, value_t x3)
	{ return x0.max(x1.max(x2.max(x3))); }

	template <typename value_t>
	constexpr void form_sort(value_t* x, size_t n)
	{
		const auto sift = [x](size_t root, size_t end) {
			while(2 * root + 1 < end)
			{
				size_t child = 2 * root + 1;
				if(child + 1 < end && x[child] < x[child + 1])
				{
					++child;
				}
				if(!(x[root] < x[child]))
				{
					return;
				}
				const value_t t = x[root];
				x[root]			= x[child];
				x[child]		= t;
				root			= child;
			}
		};
		for(size_t i = n / 2; i > 0; --i)
		{
			sift(i - 1, n);
		}
		for(size_t end = n; end > 1; --end)
		{
			const value_t t = x[0];
			x[0]			= x[end - 1];
			x[end - 1]		= t;
			sift(0, end - 1);
		}
	}

	template <typename value_t>
	constexpr std::array<value_t, 3> form_sort3(const std::array<value_t, 3>& m)
	{
		std::array<value_t, 3> n = m;

		if(n[0] > n[1])
		{
			std::swap(n[0], n[1]);
		}

		if(n[0] > n[2])
		{
			std::swap(n[0], n[2]);
		}

		if(n[1] > n[2])
		{
			std::swap(n[1], n[2]);
		}

		return n;
	}

	template <typename value_t>
	constexpr std::array<value_t, 4> form_sort4(const std::array<value_t, 4>& m)
	{
		std::array<value_t, 4> n = m;

		if(n[1] < n[0])
		{
			std::swap(n[0], n[1]);
		}

		if(n[3] < n[2])
		{
			std::swap(n[2], n[3]);
		}

		if(n[2] < n[0])
		{
			std::swap(n[0], n[2]);
		}

		if(n[3] < n[1])
		{
			std::swap(n[1], n[3]);
		}

		if(n[2] < n[1])
		{
			std::swap(n[1], n[2]);
		}

		return n;
	}

} // namespace numerus