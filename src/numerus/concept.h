/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <type_traits>

namespace numerus
{
	template <typename value_type, typename accum_type, value_type frac_bits>
	struct fixed;

	template <typename value_type>
	struct floating;

	template <typename number_t>
	struct pair;

	template <typename number_t>
	struct quad;

	template <typename number_t>
	struct vector2;

	template <typename number_t>
	struct vector3;

	template <typename number_t>
	struct vector4;

	template <typename number_t>
	struct matrix4x4;

	template <typename number_t, uint32_t ROWS_, uint32_t COLS_>
	struct matrix;

	template <typename T>
	struct is_fixed_num : std::false_type
	{};

	template <typename V, typename A, V F>
	struct is_fixed_num<fixed<V, A, F>> : std::true_type
	{};

	template <typename T>
	struct is_float_num : std::false_type
	{};

	template <typename V>
	struct is_float_num<floating<V>> : std::true_type
	{};

	template <typename T>
	struct element_of
	{
		using type = T;
	};

	template <typename number_t>
	struct element_of<pair<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t>
	struct element_of<quad<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t>
	struct element_of<vector2<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t>
	struct element_of<vector3<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t>
	struct element_of<vector4<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t>
	struct element_of<matrix4x4<number_t>>
	{
		using type = number_t;
	};

	template <typename number_t, uint32_t ROWS_, uint32_t COLS_>
	struct element_of<matrix<number_t, ROWS_, COLS_>>
	{
		using type = number_t;
	};

	template <typename T>
	using element_of_t = typename element_of<T>::type;

	template <typename T>
	struct value_of
	{
		using type = T;
	};

	template <typename V>
	struct value_of<floating<V>>
	{
		using type = V;
	};

	template <typename V, typename A, V F>
	struct value_of<fixed<V, A, F>>
	{
		using type = V;
	};

	template <typename T>
	using value_of_t = typename value_of<T>::type;

} // namespace numerus