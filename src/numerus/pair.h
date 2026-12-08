/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstdint>
#include <type_traits>

#include "../bug/eabi.h"

#include "formula.h"

namespace numerus
{
	template <typename number_t>
	struct pair
	{
		using element_t = number_t;
		using this_t	= pair<element_t>;

		static constexpr uint32_t COUNT = 2;

		element_t x;
		element_t y;

		static constexpr this_t ONE()
		{
			if constexpr(std::is_floating_point_v<element_t>)
			{
				return {element_t{1}, element_t{1}};
			}
			else
			{
				return {element_t::ONE(), element_t::ONE()};
			}
		}

		static constexpr this_t ZERO()
		{
			if constexpr(std::is_floating_point_v<element_t>)
			{
				return {element_t{0}, element_t{0}};
			}
			else
			{
				return {element_t::ZERO(), element_t::ZERO()};
			}
		}

		constexpr pair() : x{}, y{} {}

		constexpr pair(element_t x) : x(x), y(x) {}

		constexpr pair(element_t x, element_t y) : x(x), y(y) {}

		template <typename T>
		constexpr pair(const std::array<T, 2>& a) : x(a[0]), y(a[1])
		{}

		template <typename T>
		constexpr operator std::array<T, 2>() const
		{ return {(T)x, (T)y}; }

		constexpr element_t get_l() const { return x; }

		constexpr element_t get_r() const { return y; }

		template <typename convert_t>
		constexpr explicit operator convert_t() const
		{ return {(typename convert_t::element_t)x, (typename convert_t::element_t)y}; }

		template <typename T>
		constexpr this_t& operator=(const std::array<T, 2>& a)
		{
			x = a[0];
			y = a[1];
			return *this;
		}

		constexpr element_t& operator[](int i)
		{
			switch(i)
			{
				default: bug_assert(false);
				//falls through
				case 0: return x;
				case 1: return y;
			}
		}

		constexpr const element_t& operator[](int i) const
		{
			switch(i)
			{
				default: bug_assert(false);
				//falls through
				case 0: return x;
				case 1: return y;
			}
		}

		constexpr this_t operator()() const { return *this; }

		template <class cb_t>
		constexpr this_t map(cb_t&& cb)
		{ return this_t{cb(0, x), cb(1, y)}; }

		constexpr bool operator==(const this_t& a) const { return x == a.x && y == a.y; }

		constexpr this_t operator+(const this_t& a) const { return {a.x + x, a.y + y}; }

		constexpr this_t operator+(const element_t& a) const { return {x + a, y + a}; }

		constexpr this_t operator-(const this_t& a) const { return {x - a.x, y - a.y}; }

		constexpr this_t operator*(const this_t& a) const { return {x * a.x, y * a.y}; }

		constexpr this_t operator*(const element_t& a) const { return {x * a, y * a}; }

		template <typename value_t>
		constexpr this_t operator*(const value_t& a) const
		{ return {x * a, y * a}; }

		constexpr this_t operator/(const this_t& a) const { return {x / a.x, y / a.y}; }

		constexpr this_t operator/(const element_t& a) const { return {x / a, y / a}; }

		template <typename value_t>
		constexpr this_t operator/(const value_t& a) const
		{ return {x / a, y / a}; }

		constexpr this_t operator<<(int s) const { return {x << s, y << s}; }

		constexpr this_t operator>>(int s) const { return {x >> s, y >> s}; }

		constexpr this_t operator-() const { return {-x, -y}; }

		constexpr this_t& operator+=(const this_t& a)
		{
			x += a.x;
			y += a.y;
			return *this;
		}

		constexpr this_t& operator-=(const this_t& a)
		{
			x -= a.x;
			y -= a.y;
			return *this;
		}

		constexpr this_t& operator*=(const this_t& a)
		{
			x *= a.x;
			y *= a.y;
			return *this;
		}

		constexpr this_t& operator*=(const element_t& a)
		{
			x *= a;
			y *= a;
			return *this;
		}

		constexpr element_t max() const { return x.max(y); }

		constexpr this_t max(this_t that) const { return {x.max(that.x), y.max(that.y)}; }

		constexpr this_t min(this_t that) const { return {x.min(that.x), y.min(that.y)}; }

		constexpr this_t min(element_t a) const { return {x.min(a), y.min(a)}; }

		constexpr this_t sqr() const { return {x.sqr(), y.sqr()}; }

		constexpr this_t sqrt() const { return {x.sqrt(), y.sqrt()}; }

		constexpr this_t inv() const { return {x.inv(), y.inv()}; }

		constexpr this_t safe_inv() const { return {x.safe_inv(), y.safe_inv()}; }

		constexpr this_t round() const { return {x.round(), y.round()}; }

		constexpr this_t mono() const
		{
			element_t m = x.ave(y);
			return {m, m};
		}

		constexpr this_t mono(element_t amt) const { return form_lerp(amt, *this, mono()); }

		constexpr element_t manhat() const { return x.abs() + y.abs(); }

		constexpr this_t sfrac() const { return this_t{x.sfrac(), y.sfrac()}; }

		constexpr this_t ufrac() const { return this_t{x.ufrac(), y.ufrac()}; }

		constexpr this_t clamp_bp() const { return this_t{x.clamp_bp(), y.clamp_bp()}; }

		constexpr this_t exp2() const { return this_t{x.exp2(), y.exp2()}; }

		constexpr this_t nsinbp() const { return this_t{x.nsinbp(), y.nsinbp()}; }

		constexpr this_t hard_clip() const { return this_t{x.hard_clip(), y.hard_clip()}; }

		constexpr this_t soft_clip() const { return this_t{x.soft_clip(), y.soft_clip()}; }

		constexpr this_t soft_clip3() const { return this_t{x.soft_clip3(), y.soft_clip3()}; }

		constexpr this_t soft_clip5() const { return this_t{x.soft_clip5(), y.soft_clip5()}; }

		constexpr this_t atanish() const { return this_t{x.atanish(), y.atanish()}; }

		constexpr this_t nogain_clip() const { return this_t{x.nogain_clip(), y.nogain_clip()}; }

		constexpr this_t lin_clip() const { return this_t{x.lin_clip(), y.lin_clip()}; }

		constexpr this_t lin_clip(element_t scl) const
		{ return this_t{x.lin_clip(scl), y.lin_clip(scl)}; }

		constexpr this_t ave(this_t a) const { return this_t{x.ave(a.x), y.ave(a.y)}; }

		constexpr element_t ave() const { return x.ave(y); }

		constexpr this_t lr2ms() const { return {(x + y) / 2, (x - y) / 2}; }

		constexpr this_t ms2lr() const { return {x + y, x - y}; }

		static constexpr this_t ncircle(element_t p) { return this_t{p.ncosbp(), p.nsinbp()}; }

		constexpr this_t abs() const { return this_t{x.abs(), y.abs()}; }

		constexpr this_t third() const { return this_t{x.third(), y.third()}; }

		constexpr element_t len2() const { return x.sqr() + y.sqr(); }

		constexpr this_t set_maxabs(this_t a)
		{
			x = x.max(a.x.abs());
			y = y.max(a.y.abs());
			return *this;
		}

		constexpr this_t clamp(element_t a, element_t b) const
		{ return {x.clamp(a, b), y.clamp(a, b)}; }

		constexpr element_t lerp2d(const this_t& a, const this_t& b) const
		{ return y.lerp(x.lerp(a.x, b.x), x.lerp(a.y, b.y)); }

		constexpr this_t lerp(const element_t& a, const element_t& b) const
		{ return this_t{x.lerp(a, b), y.lerp(a, b)}; }

		constexpr this_t lerp_peak(const this_t& a, const this_t& b) const
		{ return this_t{x.lerp_peak(a.x, b.x), y.lerp_peak(a.y, b.y)}; }

		constexpr this_t swap() const { return this_t{y, x}; }

		constexpr bool is_finite() const { return x.is_finite() && y.is_finite(); }

		constexpr this_t assert_finite() const
		{ return this_t{x.assert_finite(), y.assert_finite()}; }

		void print() const
		{
			x.print();
			y.print();
		}
	};

} // namespace numerus