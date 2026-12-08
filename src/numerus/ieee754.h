/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include "../bug/eabi.h"

namespace numerus
{

	template <typename T>
	struct ieee_format
	{
		static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>);

		using bits_t = std::conditional_t<std::is_same_v<T, float>, uint32_t, uint64_t>;
		inline static constexpr bits_t shift_exp  = sizeof(T) == 4 ? bits_t{23} : bits_t{52};
		inline static constexpr bits_t shift_sign = sizeof(T) == 4 ? bits_t{31} : bits_t{63};
		inline static constexpr bits_t mask_frac  = (bits_t{1} << shift_exp) - bits_t{1};
		inline static constexpr bits_t mask_exp
			= sizeof(T) == 4 ? (bits_t{1} << 8) - bits_t{1} : (bits_t{1} << 11) - bits_t{1};
		inline static constexpr bits_t mask_sign = bits_t{1};

		const bits_t i = 0;

		constexpr ieee_format(T f) : i(bug::bit_cast<bits_t>(f)) {}

		static constexpr T from_bits(bits_t bits) { return bug::bit_cast<T>(bits); }

		constexpr bits_t get_fraction() const { return i & mask_frac; }

		constexpr bits_t get_exponent() const { return (i >> shift_exp) & mask_exp; }

		constexpr bits_t get_sign() const { return (i >> shift_sign) & mask_sign; }

		constexpr bool is_finite() const { return get_exponent() != mask_exp; }
	};

	template <typename T>
	ieee_format(T) -> ieee_format<T>;

	template <typename T>
	constexpr bool is_within(T x, T limit)
	{ return x >= -limit && x <= limit; }

	constexpr bool is_finite(float x)
	{ return ieee_format<float>(x).is_finite(); }

	constexpr bool is_finite(double x)
	{ return ieee_format<double>(x).is_finite(); }

	template <typename number_t>
	constexpr number_t num_assert_finite(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			bug_assert(is_finite(x));
			return x;
		}
		else
		{
			return x.assert_finite();
		}
	}

	template <typename number_t>
	constexpr void num_assert_positive(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			bug_assert(x > 0);
		}
		else
		{
			x.assert_positive();
		}
	}

	template <typename number_t>
	constexpr void num_assert_nonzero(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			bug_assert(x != 0);
		}
		else
		{
			x.assert_nonzero();
		}
	}

	template <typename number_t>
	constexpr void num_assert_pi(number_t x)
	{
		if constexpr(std::is_floating_point_v<number_t>)
		{
			bug_assert(x >= 0 && x <= (number_t)3.14159265358979323846);
		}
		else
		{
			x.assert_pi();
		}
	}

} // namespace numerus