/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

namespace lac
{
	struct hui_step
	{
		static constexpr int32_t FRAC_BITS = 16;
		static constexpr int32_t ONE	   = 1 << FRAC_BITS;
		static constexpr int32_t MARGIN	   = ONE / 8;

		int32_t step = 0;

		constexpr int32_t operator()(uint16_t value, int32_t steps)
		{
			const int32_t pos  = (int32_t)value * steps;
			const int32_t base = step * ONE;

			if(step >= steps || pos < base - MARGIN || pos >= base + ONE + MARGIN)
			{
				step = pos >> FRAC_BITS;
			}

			return step;
		}
	};
} // namespace lac
