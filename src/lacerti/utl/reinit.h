/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <new>

namespace lac
{
	template <class type_t>
	inline void reinit(type_t* instance)
	{ new(instance) type_t(); }

	template <class type_t>
	inline void reinit(uint32_t count, type_t* array)
	{
		for(uint32_t i = 0; i < count; i++)
		{
			new(array + i) type_t();
		}
	}
} // namespace lac
