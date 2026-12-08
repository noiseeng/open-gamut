/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <numerus/fixed.h>

namespace lac
{
	struct hui_step
	{
		using ifix16_t = numerus::ifix16_t;

		static constexpr ifix16_t MARGIN = ifix16_t::NTH(8);

		int32_t step = 0;

		constexpr int32_t operator()(uint16_t value, int32_t steps)
		{
			const ifix16_t pos	= ifix16_t{(int32_t)value} * steps;
			const ifix16_t base = ifix16_t::from_int(step);

			if(step >= steps || pos < base - MARGIN || pos >= base + ifix16_t::ONE() + MARGIN)
			{
				step = pos.ifloor();
			}

			return step;
		}
	};
} // namespace lac
