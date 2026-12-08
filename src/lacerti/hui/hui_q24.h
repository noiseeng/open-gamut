/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>
#include <utl/bug.h>

namespace lac
{
	struct hui_q24
	{
		int32_t v = 0;

		static constexpr int32_t FRAC_BITS = 24;
		static constexpr int64_t ACCUM_ONE = (int64_t)1 << FRAC_BITS;
		static constexpr int32_t VALUE_ONE = (int32_t)ACCUM_ONE;

		constexpr hui_q24() : v(0) {}
		explicit constexpr hui_q24(int32_t x) : v(x) {}

		static constexpr hui_q24 ONE() { return hui_q24{VALUE_ONE}; }
		static constexpr hui_q24 ZERO() { return hui_q24{0}; }
		static constexpr hui_q24 EPS() { return hui_q24{2}; }

		static constexpr hui_q24 FRACTION(int64_t n, int64_t m)
		{
			bug_assert(m != 0);
			return hui_q24{(int32_t)(n * VALUE_ONE / m)};
		}

		static constexpr hui_q24 NTH(int64_t n) { return FRACTION(1, n); }

		static constexpr int32_t shift(int32_t value, int32_t amt)
		{
			if(amt > 0)
			{
				value = (int32_t)((uint32_t)value << amt);
			}
			else if(amt < 0)
			{
				value = value >> (-amt);
			}
			return value;
		}

		static constexpr hui_q24 from_fix(int32_t bits, uint32_t c) { return hui_q24{shift((int32_t)c, FRAC_BITS - bits)}; }

		static constexpr hui_q24 from_a(int64_t a)
		{
			bug_assert((int32_t)a == a);
			return hui_q24{(int32_t)a};
		}

		static constexpr int64_t mul(int32_t a, int32_t b) { return ((int64_t)a * (int64_t)b) >> FRAC_BITS; }

		static constexpr int32_t div(int32_t n, int32_t d)
		{
			const int64_t a = (int64_t)((uint64_t)(int64_t)n << FRAC_BITS);
			const int64_t r = a / (int64_t)d;
			bug_assert((int32_t)r == r);
			return (int32_t)r;
		}

		constexpr hui_q24 operator+(hui_q24 a) const { return hui_q24{(int32_t)(v + a.v)}; }
		constexpr hui_q24 operator-(hui_q24 a) const { return hui_q24{(int32_t)(v - a.v)}; }
		constexpr hui_q24 operator-() const { return hui_q24{(int32_t)(-(uint32_t)v)}; }
		constexpr hui_q24 operator*(hui_q24 m) const { return from_a(mul(v, m.v)); }
		constexpr hui_q24 operator*(int32_t a) const { return hui_q24{(int32_t)(v * a)}; }
		constexpr hui_q24 operator/(hui_q24 b) const { return hui_q24{div(v, b.v)}; }
		constexpr hui_q24 operator/(int32_t b) const { return hui_q24{(int32_t)(v / b)}; }

		constexpr hui_q24 operator>>(int s) const
		{ return (s < 0 || s >= 32) ? hui_q24{(int32_t)(v < 0 ? -1 : 0)} : hui_q24{(int32_t)(v >> s)}; }

		constexpr bool operator<(hui_q24 a) const { return v < a.v; }
		constexpr bool operator<=(hui_q24 a) const { return v <= a.v; }
		constexpr bool operator>(hui_q24 a) const { return v > a.v; }
		constexpr bool operator>=(hui_q24 a) const { return v >= a.v; }
		constexpr bool operator==(hui_q24 a) const { return v == a.v; }
		constexpr bool operator!=(hui_q24 a) const { return v != a.v; }

		constexpr hui_q24 abs() const { return hui_q24{(int32_t)(v > 0 ? v : -(uint32_t)v)}; }
		constexpr hui_q24 sign() const { return v < 0 ? -ONE() : ONE(); }
		constexpr hui_q24 inv() const { return ONE() / *this; }
		constexpr hui_q24 min(hui_q24 a) const { return *this < a ? *this : a; }
		constexpr hui_q24 max(hui_q24 a) const { return *this > a ? *this : a; }
		constexpr int32_t ifloor() const { return v >> FRAC_BITS; }

		constexpr hui_q24 clamp_up() const { return min(ONE()).max(ZERO()); }
		constexpr hui_q24 clamp_bp() const { return min(ONE()).max(-ONE()); }
		constexpr hui_q24 flip() const { return ONE() - *this; }
		constexpr hui_q24 bp2up() const { return (*this >> 1) + NTH(2); }
		constexpr hui_q24 up2bp() const { return *this + *this - ONE(); }

		constexpr hui_q24 lerp(hui_q24 a, hui_q24 b) const { return (b - a) * *this + a; }

		template <typename T>
		constexpr T to_norm_clamp() const
		{
			static_assert(T(0) < T(~T(0)), "unsigned target required");
			constexpr int32_t to_bits = (int32_t)sizeof(T) * 8;
			constexpr int32_t mask	  = (int32_t)(((uint32_t)1 << to_bits) - 1);

			if(*this <= ZERO())
			{
				return 0;
			}
			if(*this >= ONE())
			{
				return (T) ~(T)0;
			}
			return (T)(shift(v, to_bits - FRAC_BITS) & mask);
		}

		constexpr int32_t to_q16() const { return from_a((int64_t)(v >> 8)).v; }
	};

} // namespace lac
