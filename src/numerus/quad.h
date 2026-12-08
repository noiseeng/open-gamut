/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include "../bug/eabi.h"

namespace numerus
{
	template <typename number_t>
	struct quad
	{
		using element_t = number_t;
		using this_t	= quad<element_t>;

		static constexpr uint32_t COUNT = 4;

		element_t x;
		element_t y;
		element_t z;
		element_t w;

		static constexpr this_t ONE()
		{
			if constexpr(std::is_floating_point_v<element_t>)
			{
				return {element_t{1}, element_t{1}, element_t{1}, element_t{1}};
			}
			else
			{
				return {element_t::ONE(), element_t::ONE(), element_t::ONE(), element_t::ONE()};
			}
		}

		static constexpr this_t ZERO()
		{
			if constexpr(std::is_floating_point_v<element_t>)
			{
				return {element_t{0}, element_t{0}, element_t{0}, element_t{0}};
			}
			else
			{
				return {element_t::ZERO(), element_t::ZERO(), element_t::ZERO(), element_t::ZERO()};
			}
		}

		constexpr quad() : x{}, y{}, z{}, w{} {}

		constexpr quad(element_t x) : x(x), y(x), z(x), w(x) {}

		constexpr quad(element_t x, element_t y, element_t z, element_t w) : x(x), y(y), z(z), w(w)
		{}

		template <typename convert_t>
		constexpr explicit operator convert_t() const
		{
			return {(typename convert_t::element_t)x,
					(typename convert_t::element_t)y,
					(typename convert_t::element_t)z,
					(typename convert_t::element_t)w};
		}

		template <typename to_t>
		constexpr to_t to() const
		{
			return to_t{x.template to<typename to_t::element_t>(),
						y.template to<typename to_t::element_t>(),
						z.template to<typename to_t::element_t>(),
						w.template to<typename to_t::element_t>()};
		}

		template <typename from_t>
		static constexpr this_t from(from_t f)
		{
			return this_t{f.x.template from<typename from_t::element_t>(),
						  f.y.template from<typename from_t::element_t>(),
						  f.z.template from<typename from_t::element_t>(),
						  f.w.template from<typename from_t::element_t>()};
		}

		template <typename assign_t>
		constexpr this_t& operator=(const assign_t& s)
		{
			*this = this_t::from(s);
			return *this;
		}

		constexpr element_t& operator[](int i)
		{
			switch(i)
			{
				default: bug_assert(false);
				case 0: return x;
				case 1: return y;
				case 2: return z;
				case 3: return w;
			}
		}

		constexpr const element_t& operator[](int i) const
		{
			switch(i)
			{
				default: bug_assert(false);
				case 0: return x;
				case 1: return y;
				case 2: return z;
				case 3: return w;
			}
		}

		constexpr this_t operator()() const { return *this; }

		template <class cb_t>
		constexpr this_t map(cb_t&& cb)
		{ return this_t{cb(0, x), cb(1, y), cb(2, z), cb(3, w)}; }

		constexpr bool operator==(const this_t& a) const
		{ return x == a.x && y == a.y && z == a.z && w == a.w; }

		constexpr this_t operator+(const this_t& a) const
		{ return {x + a.x, y + a.y, z + a.z, w + a.w}; }

		constexpr this_t operator+(const element_t& a) const
		{ return {x + a, y + a, z + a, w + a}; }

		constexpr this_t operator-(const this_t& a) const
		{ return {x - a.x, y - a.y, z - a.z, w - a.w}; }

		constexpr this_t operator-(const element_t& a) const
		{ return {x - a, y - a, z - a, w - a}; }

		constexpr this_t operator*(const this_t& a) const
		{ return {x * a.x, y * a.y, z * a.z, w * a.w}; }

		constexpr this_t operator*(const element_t& a) const
		{ return {x * a, y * a, z * a, w * a}; }

		template <typename value_t>
		constexpr this_t operator*(const value_t& a) const
		{ return {x * a, y * a, z * a, w * a}; }

		constexpr this_t operator/(const this_t& a) const
		{ return {x / a.x, y / a.y, z / a.z, w / a.w}; }

		constexpr this_t operator/(const element_t& a) const
		{ return {x / a, y / a, z / a, w / a}; }

		template <typename value_t>
		constexpr this_t operator/(const value_t& a) const
		{ return {x / a, y / a, z / a, w / a}; }

		constexpr this_t operator<<(int s) const { return {x << s, y << s, z << s, w << s}; }

		constexpr this_t operator>>(int s) const { return {x >> s, y >> s, z >> s, w >> s}; }

		constexpr this_t operator-() const { return {-x, -y, -z, -w}; }

		constexpr this_t& operator+=(const this_t& a)
		{
			x += a.x;
			y += a.y;
			z += a.z;
			w += a.w;
			return *this;
		}

		constexpr this_t& operator-=(const this_t& a)
		{
			x -= a.x;
			y -= a.y;
			z -= a.z;
			w -= a.w;
			return *this;
		}

		constexpr this_t& operator*=(const this_t& a)
		{
			x *= a.x;
			y *= a.y;
			z *= a.z;
			w *= a.w;
			return *this;
		}

		constexpr this_t& operator*=(const element_t& a)
		{
			x *= a;
			y *= a;
			z *= a;
			w *= a;
			return *this;
		}

		constexpr element_t max() const { return x.max(y).max(z).max(w); }

		constexpr this_t max(this_t that) const
		{ return {x.max(that.x), y.max(that.y), z.max(that.z), w.max(that.w)}; }

		constexpr this_t min(this_t that) const
		{ return {x.min(that.x), y.min(that.y), z.min(that.z), w.min(that.w)}; }

		constexpr this_t min(element_t a) const { return {x.min(a), y.min(a), z.min(a), w.min(a)}; }

		constexpr this_t sqr() const { return {x.sqr(), y.sqr(), z.sqr(), w.sqr()}; }

		constexpr this_t sqrt() const { return {x.sqrt(), y.sqrt(), z.sqrt(), w.sqrt()}; }

		constexpr this_t inv() const { return {x.inv(), y.inv(), z.inv(), w.inv()}; }

		constexpr this_t safe_inv() const
		{ return {x.safe_inv(), y.safe_inv(), z.safe_inv(), w.safe_inv()}; }

		constexpr this_t round() const { return {x.round(), y.round(), z.round(), w.round()}; }

		constexpr element_t manhat() const { return x.abs() + y.abs() + z.abs() + w.abs(); }

		constexpr this_t sfrac() const
		{ return this_t{x.sfrac(), y.sfrac(), z.sfrac(), w.sfrac()}; }

		constexpr this_t ufrac() const
		{ return this_t{x.ufrac(), y.ufrac(), z.ufrac(), w.ufrac()}; }

		constexpr this_t clamp_bp() const
		{ return this_t{x.clamp_bp(), y.clamp_bp(), z.clamp_bp(), w.clamp_bp()}; }

		constexpr this_t exp2() const { return this_t{x.exp2(), y.exp2(), z.exp2(), w.exp2()}; }

		constexpr this_t nsinbp() const
		{ return this_t{x.nsinbp(), y.nsinbp(), z.nsinbp(), w.nsinbp()}; }

		constexpr this_t hard_clip() const
		{ return this_t{x.hard_clip(), y.hard_clip(), z.hard_clip(), w.hard_clip()}; }

		constexpr this_t soft_clip() const
		{ return this_t{x.soft_clip(), y.soft_clip(), z.soft_clip(), w.soft_clip()}; }

		constexpr this_t soft_clip3() const
		{ return this_t{x.soft_clip3(), y.soft_clip3(), z.soft_clip3(), w.soft_clip3()}; }

		constexpr this_t soft_clip5() const
		{ return this_t{x.soft_clip5(), y.soft_clip5(), z.soft_clip5(), w.soft_clip5()}; }

		constexpr this_t atanish() const
		{ return this_t{x.atanish(), y.atanish(), z.atanish(), w.atanish()}; }

		constexpr this_t nogain_clip() const
		{ return this_t{x.nogain_clip(), y.nogain_clip(), z.nogain_clip(), w.nogain_clip()}; }

		constexpr this_t lin_clip() const
		{ return this_t{x.lin_clip(), y.lin_clip(), z.lin_clip(), w.lin_clip()}; }

		constexpr this_t lin_clip(element_t scl) const
		{ return this_t{x.lin_clip(scl), y.lin_clip(scl), z.lin_clip(scl), w.lin_clip(scl)}; }

		constexpr this_t ave(this_t a) const
		{ return this_t{x.ave(a.x), y.ave(a.y), z.ave(a.z), w.ave(a.w)}; }

		constexpr element_t ave() const { return (x + y + z + w) / 4; }

		constexpr this_t abs() const { return this_t{x.abs(), y.abs(), z.abs(), w.abs()}; }

		constexpr this_t third() const
		{ return this_t{x.third(), y.third(), z.third(), w.third()}; }

		constexpr element_t len2() const { return x.sqr() + y.sqr() + z.sqr() + w.sqr(); }

		constexpr this_t set_maxabs(this_t a)
		{
			x = x.max(a.x.abs());
			y = y.max(a.y.abs());
			z = z.max(a.z.abs());
			w = w.max(a.w.abs());
			return *this;
		}

		constexpr this_t clamp(element_t a, element_t b) const
		{ return {x.clamp(a, b), y.clamp(a, b), z.clamp(a, b), w.clamp(a, b)}; }

		constexpr this_t lerp(const element_t& a, const element_t& b) const
		{ return this_t{x.lerp(a, b), y.lerp(a, b), z.lerp(a, b), w.lerp(a, b)}; }

		constexpr this_t lerp_peak(const this_t& a, const this_t& b) const
		{
			return this_t{x.lerp_peak(a.x, b.x),
						  y.lerp_peak(a.y, b.y),
						  z.lerp_peak(a.z, b.z),
						  w.lerp_peak(a.w, b.w)};
		}

		constexpr bool is_finite() const
		{ return x.is_finite() && y.is_finite() && z.is_finite() && w.is_finite(); }

		constexpr this_t assert_finite() const
		{
			return this_t{
				x.assert_finite(), y.assert_finite(), z.assert_finite(), w.assert_finite()};
		}

		constexpr void assert_valid() const
		{
			if constexpr(std::is_floating_point_v<element_t>)
			{
				bug_assert(x == x);
				bug_assert(y == y);
				bug_assert(z == z);
				bug_assert(w == w);
				bug_assert(x > -128.0f && x < 128.0f);
				bug_assert(y > -128.0f && y < 128.0f);
				bug_assert(z > -128.0f && z < 128.0f);
				bug_assert(w > -128.0f && w < 128.0f);
			}
		}

		void print() const
		{
			x.print();
			y.print();
			z.print();
			w.print();
		}

		struct iter
		{
			float*		 p0;
			float*		 p1;
			float*		 p2;
			float*		 p3;
			const float* e;

			constexpr iter(uint32_t c, float* p0, float* p1, float* p2, float* p3)
			{ reset(c, p0, p1, p2, p3); }

			constexpr bool operator++(int ignore)
			{
				p0 += 1;
				p1 += 1;
				p2 += 1;
				p3 += 1;
				return p0 < e;
			}

			constexpr bool operator++()
			{
				p0 += 1;
				p1 += 1;
				p2 += 1;
				p3 += 1;
				return p0 < e;
			}

			constexpr void reset(uint32_t c, float* p0, float* p1, float* p2, float* p3)
			{
				this->p0 = (p0 - 1);
				this->p1 = (p1 - 1);
				this->p2 = (p2 - 1);
				this->p3 = (p3 - 1);
				this->e	 = (p0 + c);
			}

			constexpr this_t operator()() const
			{ return this_t{(element_t)*p0, (element_t)*p1, (element_t)*p2, (element_t)*p3}; }

			constexpr const this_t& operator=(const this_t& s)
			{
				*p0 = (float)s.x;
				*p1 = (float)s.y;
				*p2 = (float)s.z;
				*p3 = (float)s.w;
				return s;
			}
		};

		struct read_iter
		{
			float*		 p0;
			float*		 p1;
			float*		 p2;
			float*		 p3;
			const float* e;

			constexpr read_iter(uint32_t c, float* p0, float* p1, float* p2, float* p3)
			: p0(p0), p1(p1), p2(p2), p3(p3), e(p0 + c)
			{}

			constexpr this_t operator()()
			{
				bug_assert(p0 < e);
				return this_t{
					(element_t)*p0++, (element_t)*p1++, (element_t)*p2++, (element_t)*p3++};
			}
		};
	};

} // namespace numerus
