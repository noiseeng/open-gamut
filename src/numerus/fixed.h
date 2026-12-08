/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "../bug/eabi.h"

#include "concept.h"
#include "constants.h"
#include "formula.h"
#include "number_ops.h"
#include "numeric.h"

#if defined(min)
#error
#endif

#if defined(max)
#error
#endif

namespace numerus
{

	template <typename value_t, uint32_t fb>
	constexpr auto make_exp2_table()
	{
		constexpr uint32_t table_bits = (fb < 8u) ? fb : 8u;
		constexpr uint32_t table_size = (1u << table_bits) + 1u;

		constexpr double scale = cexp_exp2((double)fb);

		std::array<value_t, table_size> t{};
		for(uint32_t i = 0; i < table_size; ++i)
		{
			double x = (double)i / (double)(1u << table_bits);
			t[i]	 = (value_t)(cexp_exp2(x) * scale + (double)0.5);
		}
		return t;
	}

	template <typename value_type, typename accum_type, value_type frac_bits>
	struct fixed : number_ops<fixed<value_type, accum_type, frac_bits>>
	{
		using value_t	= value_type;
		using accum_t	= accum_type;
		using this_t	= fixed<value_t, accum_t, frac_bits>;
		using element_t = this_t;

		value_t v;

		static constexpr bool	 IS_SIGNED	= std::is_signed<value_t>();
		static constexpr int32_t BITS		= sizeof(value_t) * 8;
		static constexpr int32_t SIGN_BITS	= IS_SIGNED ? 1 : 0;
		static constexpr int32_t FRAC_BITS	= frac_bits;
		static constexpr int32_t WHOLE_BITS = BITS - FRAC_BITS - SIGN_BITS;
		static constexpr accum_t ACCUM_ONE	= (accum_t)1 << frac_bits;
		static constexpr accum_t ACCUM_FRAC = ACCUM_ONE - 1;
		static constexpr value_t VALUE_ONE	= (value_t)ACCUM_ONE;
		static constexpr value_t VALUE_FRAC = (value_t)ACCUM_FRAC;
		static constexpr value_t VALUE_INT	= (value_t)~VALUE_FRAC;
		static constexpr value_t MAX_INT	= ((uint64_t)1 << WHOLE_BITS) - 1;

		static constexpr uint32_t EXP2_TABLE_BITS
			= ((uint32_t)frac_bits < 8u) ? (uint32_t)frac_bits : 8u;
		static constexpr auto exp2_table = make_exp2_table<value_t, (uint32_t)frac_bits>();

		static_assert(IS_SIGNED == std::is_signed<accum_t>());
		static_assert(VALUE_FRAC == ((accum_t)1 << FRAC_BITS) - 1, "mask overflow");

		static constexpr this_t FRACTION(accum_t N, accum_t M)
		{
			bug_assert(M != 0);
			return this_t{(value_t)(N * VALUE_ONE / M)};
		}

		static constexpr this_t PERCENT(accum_t p) { return FRACTION(p, 100); }

		static constexpr this_t NTH(accum_t n) { return FRACTION(1, n); }

		static constexpr this_t EPS() { return this_t{(value_type)2}; };

		static constexpr this_t ZERO() { return this_t{(value_t)0}; }

		static constexpr this_t ONE() { return this_t{VALUE_ONE}; }

		static constexpr this_t TWO() { return ONE() * 2; }

		static constexpr this_t FOUR() { return ONE() * 4; }

		static constexpr this_t PI() { return this_t{pi_d}; }

		static constexpr this_t SQRT2() { return this_t{sqrt2_d}; }

		static constexpr this_t MAX_INV()
		{ return MAX_INT ? from_a(1 + (accum_t)ACCUM_ONE / (accum_t)MAX_INT) : ONE(); }

		template <typename shift_t>
		static constexpr shift_t shift(shift_t value, int32_t amt)
		{
			if(amt > 0)
			{
				using ushift_t = std::make_unsigned_t<shift_t>;
				value		   = (shift_t)((ushift_t)value << amt);
			}
			else if(amt < 0)
			{
				value = value >> (-amt);
			}

			return value;
		}

		template <int32_t amt, typename shift_t>
		static constexpr shift_t shift(shift_t value)
		{
			if constexpr(amt > 0)
			{
				using ushift_t = std::make_unsigned_t<shift_t>;
				value		   = (shift_t)((ushift_t)value << (amt));
			}
			else if constexpr(amt < 0)
			{
				value = (value >> (-amt));
			}

			return value;
		}

		template <int32_t src_bits, int32_t dst_bits, typename shift_t>
		static constexpr shift_t shift(shift_t value)
		{ return shift<dst_bits - src_bits>(value); }

		template <typename vala_t,
				  typename valb_t,
				  typename valc_t,
				  typename valr_t,
				  int fracb,
				  int fracc,
				  int fracr>
		static constexpr valr_t mul(valb_t b, valc_t c)
		{
			constexpr int fraca = fracb + fracc;
			const vala_t  a		= (vala_t)b * (vala_t)c;
			const valr_t  r		= shift<fracr - fraca>(a);
			return r;
		}

		static constexpr accum_t mul(value_t a, value_t b)
		{ return mul<accum_t, value_t, value_t, accum_t, frac_bits, frac_bits, frac_bits>(a, b); }

		static constexpr bool mul_fits(value_t a, value_t b)
		{
			if constexpr(sizeof(accum_t) > sizeof(value_t))
			{
				return true;
			}
			else
			{
				accum_t r = 0;
				return !__builtin_mul_overflow((accum_t)a, (accum_t)b, &r);
			}
		}

		static constexpr bool int_mul_fits(value_t a, value_t b)
		{
			value_t r = 0;
			return !__builtin_mul_overflow(a, b, &r);
		}

		template <typename vala_t,
				  typename valn_t,
				  typename vald_t,
				  typename valr_t,
				  int fracn,
				  int fracd,
				  int fracr>
		static constexpr valr_t div(valn_t n, vald_t d)
		{
			constexpr int fracv = fracd - fracn + fracr;

			const vala_t a = shift<fracv, vala_t>(n);
			const vala_t r = a / (vala_t)d;

			if((valr_t)r != r)
			{
				bug::print("0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x 0x%08x\n",
						   (unsigned)n,
						   (unsigned)d,
						   (unsigned)a,
						   (unsigned)r,
						   (unsigned)(valr_t)r,
						   (unsigned)WHOLE_BITS,
						   (unsigned)MAX_INT,
						   (unsigned)MAX_INV().v);

				bug_assert(false);
			}

			return (valr_t)r;
		}

		static constexpr value_t div(value_t n, value_t d)
		{ return div<accum_t, value_t, value_t, value_t, FRAC_BITS, FRAC_BITS, FRAC_BITS>(n, d); }

		static constexpr value_t shift_mask(value_t value, int32_t amt, value_t mask)
		{ return shift(value, amt) & mask; }

		static constexpr value_t iclamp(value_t value, value_t minimum, value_t maximum)
		{
			if(value < minimum)
			{
				value = minimum;
			}
			else if(value > maximum)
			{
				value = maximum;
			}
			return value;
		}

		constexpr fixed() : v(0) {}

		explicit constexpr fixed(value_t x) : v(x) {}

		template <typename float_t = float>
		static constexpr this_t from_float(float_t x)
		{
			const float_t scaled = x * (float_t)ONE().v;

			if(scaled >= (float_t)std::numeric_limits<value_t>::max())
			{
				return this_t{std::numeric_limits<value_t>::max()};
			}

			if(scaled <= (float_t)std::numeric_limits<value_t>::min())
			{
				return this_t{std::numeric_limits<value_t>::min()};
			}

			return this_t{(value_t)scaled};
		}

		static constexpr this_t from_a(accum_t a)
		{
			bug_assert((value_t)a == a);
			return this_t{(value_t)a};
		}

		constexpr accum_t a() const { return (accum_t)v; }

		constexpr uint32_t as_uint() const { return bug::bit_cast<uint32_t>(v); }

		constexpr this_t ufrac() const { return this_t{(value_t)(v & VALUE_FRAC)}; }

		constexpr this_t sfrac() const
		{
			if(v >= 0)
			{
				return ufrac();
			}
			else
			{
				return -(-*this).ufrac();
			}
		}

		constexpr value_t iceil() const { return ufrac().v == 0 ? ifloor() : ifloor() + 1; }

		constexpr value_t ifloor() const { return v >> FRAC_BITS; }

		constexpr value_t ifloor_positive() const
		{
			bug_assert_debug(v >= 0);
			return (value_t)(v >> FRAC_BITS);
		}

		constexpr value_t itrunc() const
		{ return (v >= 0 || ufrac().v == 0) ? ifloor() : ifloor() + 1; }

		constexpr value_t iround() const { return (NTH(2) + (*this)).ifloor(); }

		constexpr this_t ceil() const { return *this + sfrac().flip().sfrac(); }

		constexpr this_t floor() const { return *this - ufrac(); }

		constexpr this_t trunc() const { return from_int(itrunc()); }

		constexpr this_t round() const { return ((*this) + NTH(2)).floor(); }

		template <typename convert_t>
		static constexpr this_t from_int(convert_t c)
		{
			using uconvert_t = std::make_unsigned_t<
				std::conditional_t<(sizeof(convert_t) > sizeof(value_t)), convert_t, value_t>>;
			const this_t r = this_t{(value_t)((uconvert_t)c << FRAC_BITS)};

			bug_assert(c == (convert_t)(r.iround()));

			return r;
		}

		template <typename convert_t>
		static constexpr this_t from_fix(int32_t bits, convert_t c)
		{ return this_t{shift((value_t)c, frac_bits - bits)}; }

		template <int32_t bits, typename convert_t>
		static constexpr this_t from_fix(convert_t c)
		{ return this_t{shift<frac_bits - bits>((value_t)c)}; }

		template <typename float_t = float>
		constexpr float_t to_float() const
		{
			constexpr float_t TO_FLOAT = (float_t)1.0 / (float_t)VALUE_ONE;
			return (float_t)v * TO_FLOAT;
		}

		constexpr int32_t to_step(uint32_t count) const
		{
			bug_assert(count < 32767);

			using f16_t = fixed<int32_t, int64_t, 16>;

			auto x = f16_t::from(*this);

			return (x.clamp(x.EPS(), x.ONE() - x.EPS()) * count).ifloor();
		}

		template <typename convert_t>
		constexpr convert_t to_step(uint32_t count) const
		{ return (convert_t)to_step(count); }

		constexpr explicit operator float() const { return to_float(); }

		template <typename float_t, std::enable_if_t<std::is_floating_point_v<float_t>, int> = 0>
		constexpr fixed(float_t x) : v(from_float<float_t>(x).v)
		{}

		template <typename convert_t>
		constexpr explicit operator convert_t() const
		{
			if constexpr(is_fixed_num<convert_t>::value)
			{
				accum_t s = shift<FRAC_BITS, convert_t::FRAC_BITS, accum_t>(v);
				return convert_t::from_a((typename convert_t::accum_t)s);
			}
			else if constexpr(is_float_num<convert_t>::value)
			{
				return convert_t{to_float()};
			}
			else if constexpr(std::is_floating_point_v<convert_t>)
			{
				return convert_t{to_float()};
			}
			else if constexpr(std::is_integral_v<convert_t>)
			{
				return (convert_t)iround();
			}
			else
			{
				bug_assert(false);
				return convert_t{};
			}
		}

		template <typename convert_t>
		constexpr convert_t to_norm() const
		{
			constexpr bool	  to_signed = std::is_signed<convert_t>();
			constexpr int32_t to_bits	= sizeof(convert_t) * 8 - (to_signed ? 1 : 0);
			using mask_u_t				= std::make_unsigned_t<value_t>;
			constexpr value_t mask
				= (value_t)((to_bits >= BITS) ? (mask_u_t)~mask_u_t(0)
											  : (mask_u_t)((mask_u_t(1) << to_bits) - 1));

			if constexpr(IS_SIGNED && to_signed)
			{
				return (convert_t)shift(v, to_bits - FRAC_BITS);
			}

			if constexpr(IS_SIGNED && !to_signed)
			{
				return (convert_t)shift<to_bits - FRAC_BITS>(v) & mask;
			}

			if constexpr(!IS_SIGNED && to_signed)
			{
				return (convert_t)shift(v, to_bits - FRAC_BITS);
			}

			if constexpr(!IS_SIGNED && !to_signed)
			{
				return (convert_t)shift_mask(v, to_bits - FRAC_BITS, mask);
			}
		}

		template <typename convert_t>
		constexpr convert_t to_norm_clamp() const
		{
			constexpr bool to_signed = std::is_signed<convert_t>();

			if constexpr(IS_SIGNED && to_signed)
			{
				if(*this <= -ONE())
				{
					return std::numeric_limits<convert_t>::min();
				}

				if(*this >= ONE())
				{
					return std::numeric_limits<convert_t>::max();
				}
			}
			else
			{
				if(*this <= ZERO())
				{
					return 0;
				}

				if(*this >= ONE())
				{
					return std::numeric_limits<convert_t>::max();
				}
			}

			return to_norm<convert_t>();
		}

		template <typename to_t>
		constexpr to_t to() const
		{
			if constexpr(std::is_same<to_t, float>::value || std::is_same<to_t, double>::value)
			{
				return to_float<to_t>();
			}
			else if constexpr(is_float_num<to_t>::value)
			{
				return to_t{to_float()};
			}
			else if constexpr(is_fixed_num<to_t>::value)
			{
				return to_fix<to_t>();
			}
		}

		template <typename from_t>
		static constexpr this_t from(from_t f)
		{
			if constexpr(std::is_same<float, from_t>::value)
			{
				return this_t{f};
			}
			else if constexpr(std::is_same<value_t, from_t>::value)
			{
				return this_t{f};
			}
			else if constexpr(is_fixed_num<from_t>::value)
			{
				return this_t{shift<FRAC_BITS - from_t::FRAC_BITS>(f.v)};
			}
			else if constexpr(is_float_num<from_t>::value)
			{
				return this_t{f.v};
			}
			else
			{
				bug_assert(false);
			}
		}

		template <typename fixed_t>
		constexpr this_t& operator=(const fixed_t& s)
		{
			if constexpr(std::is_same<float, fixed_t>::value)
			{
				*this = (this_t)s;
				return *this;
			}
			else if constexpr(is_fixed_num<fixed_t>::value)
			{
				static_assert(is_fixed_num<fixed_t>::value, "must be fixed point type");
				v = shift(s.v, FRAC_BITS - fixed_t::FRAC_BITS);
				return *this;
			}
			else if constexpr(is_float_num<fixed_t>::value)
			{
				*this = this_t(s.v);
				return *this;
			}
			else
			{
				bug_assert(false);
				return ZERO();
			}
		}

		template <typename convert_t>
		constexpr convert_t to_fix() const
		{
			static_assert(is_fixed_num<convert_t>::value, "must be fixed point type");

			return convert_t{
				(typename convert_t::value_t)shift(v, FRAC_BITS - convert_t::FRAC_BITS)};
		}

		constexpr bool operator!() const { return v == 0; }

		constexpr bool operator!=(this_t a) const { return v != a.v; }

		constexpr bool operator==(this_t a) const { return v == a.v; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr bool operator<(T a) const
		{ return *this < from_int((value_t)a); }

		constexpr bool operator<(this_t a) const { return v < a.v; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr bool operator<=(T a) const
		{ return *this <= from_int((value_t)a); }

		constexpr bool operator<=(this_t a) const { return v <= a.v; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr bool operator>(T a) const
		{ return *this > from_int((value_t)a); }

		constexpr bool operator>(this_t a) const { return v > a.v; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr bool operator>=(T a) const
		{ return *this >= from_int((value_t)a); }

		constexpr bool operator>=(this_t a) const { return v >= a.v; }

		constexpr this_t operator<<(int s) const
		{
			using uvalue_t = std::make_unsigned_t<value_t>;
			return (s < 0 || s >= BITS) ? this_t{(value_t)0} : this_t{(value_t)((uvalue_t)v << s)};
		}

		constexpr this_t operator>>(int s) const
		{
			return (s < 0 || s >= BITS) ? this_t{(value_t)(v < 0 ? -1 : 0)}
										: this_t{(value_t)(v >> s)};
		}

		constexpr this_t operator-() const
		{
			using uvalue_t = std::make_unsigned_t<value_t>;
			return this_t{(value_t)(-(uvalue_t)v)};
		}

		constexpr this_t operator+(this_t a) const { return this_t{(value_t)(v + a.v)}; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t operator+(T a) const
		{ return *this + from_int((value_t)a); }

		constexpr this_t& operator+=(this_t a) { return *this = *this + a; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t& operator+=(T a)
		{ return *this = *this + from_int((value_t)a); }

		constexpr this_t operator-(this_t a) const { return this_t{(value_t)(v - a.v)}; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t operator-(T a) const
		{ return *this - from_int((value_t)a); }

		constexpr this_t& operator-=(this_t a) { return *this = *this - a; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t& operator-=(T a)
		{ return *this = *this - from_int((value_t)a); }

		constexpr this_t operator*(this_t m) const
		{
			bug_assert(mul_fits(v, m.v));
			return from_a(mul(v, m.v));
		}

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t operator*(T a) const
		{
			bug_assert(int_mul_fits(v, (value_t)a));
			return this_t{(value_t)(v * (value_t)a)};
		}

		constexpr this_t& operator*=(this_t a) { return *this = *this * a; }

		template <typename T, std::enable_if_t<std::is_integral_v<T>, int> = 0>
		constexpr this_t& operator*=(T a)
		{ return *this = *this * (value_t)a; }

		constexpr this_t operator/(this_t b) const { return this_t{div(v, b.v)}; }

		constexpr this_t operator/(value_t b) const { return this_t{(value_t)(v / b)}; }

		constexpr this_t& operator/=(this_t a) { return *this = *this / a; }

		constexpr this_t& operator/=(value_t a) { return *this = *this / a; }

		constexpr this_t operator()(this_t a) const { return *this * a; }

		constexpr this_t operator()() const { return *this; }

		constexpr this_t abs() const
		{
			using uvalue_t = std::make_unsigned_t<value_t>;
			return this_t{(value_t)(v > 0 ? v : -(uvalue_t)v)};
		}

		constexpr this_t inv() const { return ONE() / *this; }

		constexpr this_t hyst(int32_t count, this_t new_value)
		{
			const this_t threshold = NTH(4 * count);
			const this_t old_value = *this;
			const this_t change	   = (old_value - new_value).abs();

			if(change > threshold)
			{
				*this = new_value;
			}

			return *this;
		}

		constexpr this_t sqrt() const
		{ return this_t{form_fixed_sqrt<value_t, accum_t, FRAC_BITS>(v)}; }

		constexpr this_t max(this_t a) const { return *this > a ? *this : a; }

		constexpr this_t min(this_t a) const { return *this < a ? *this : a; }

		template <class cb_t>
		this_t map(cb_t&& cb)
		{ return cb(*this); }

		constexpr this_t map(this_t a, this_t b, this_t c, this_t d) const
		{ return form_map(*this, a, b, c, d); }

		static constexpr value_t exp2_frac(this_t fractional)
		{
			constexpr uint32_t lerp_bits = (uint32_t)frac_bits - EXP2_TABLE_BITS;
			const uint32_t	   idx		 = (uint32_t)(fractional.v >> lerp_bits);

			if constexpr(lerp_bits > 0)
			{
				const value_t lerp_frac = fractional.v & ((value_t(1) << lerp_bits) - 1);
				const value_t v0		= exp2_table[idx];
				const value_t v1		= exp2_table[idx + 1];
				const accum_t diff		= (accum_t)v1 - (accum_t)v0;
				return v0 + (value_t)((diff * lerp_frac) >> lerp_bits);
			}
			else
			{
				return exp2_table[idx];
			}
		}

		constexpr this_t inv2() const
		{
			bug_assert(*this >= ONE());

			const this_t  unit	   = ufrac();
			const value_t integral = unit.v ? ifloor() : ifloor() - 1;
			const value_t v		   = exp2_frac((ONE() - unit).ufrac());

			return this_t{(value_t)((accum_t)v >> integral)};
		}

		constexpr this_t exp2() const
		{
			bug_assert(!this->is_negative());

			const value_t integral = ifloor();
			const value_t v		   = exp2_frac(ufrac());

			return this_t{v} * (value_t(1) << integral);
		}

		constexpr this_t exp2_bp() const
		{ return this->is_negative() ? (ONE() - *this).inv2() : exp2(); }

		void print() const
		{
			this_t		p = abs();
			int32_t		i = p.ifloor_positive();
			const char* s = *this >= ZERO() ? " " : "-";

			p = p.ufrac();
			p *= 10;
			int32_t d0 = p.ifloor_positive();

			p = p.ufrac();
			p *= 10;
			int32_t d1 = p.ifloor_positive();

			p = p.ufrac();
			p *= 10;
			int32_t d2 = p.ifloor_positive();

			p = p.ufrac();
			p *= 10;
			int32_t d3 = p.ifloor_positive();

			bug::print(" %s%3d.%d%d%d%d", s, i, d0, d1, d2, d3);
		}

		constexpr bool is_zero() const { return v == 0; }

		constexpr bool is_finite() const { return true; }
	};

	using ifix24_t = fixed<int32_t, int64_t, 24>;
	using ifix20_t = fixed<int32_t, int64_t, 20>;
	using ifix16_t = fixed<int32_t, int64_t, 16>;
	using ifix8_t  = fixed<int32_t, int64_t, 8>;
	using ufix16_t = fixed<uint32_t, uint64_t, 16>;
	using sfix12_t = fixed<int16_t, int32_t, 12>;
	using lfix24_t = fixed<int64_t, int64_t, 24>;

	using lfix24x2_t = pair<lfix24_t>;
	using ifix24x2_t = pair<ifix24_t>;
	using ifix20x2_t = pair<ifix20_t>;
	using ifix16x2_t = pair<ifix16_t>;
	using ifix8x2_t	 = pair<ifix8_t>;

	using lfix24x4_t = quad<lfix24_t>;
	using ifix24x4_t = quad<ifix24_t>;
	using ifix20x4_t = quad<ifix20_t>;
	using ifix16x4_t = quad<ifix16_t>;
	using ifix8x4_t	 = quad<ifix8_t>;

} // namespace numerus