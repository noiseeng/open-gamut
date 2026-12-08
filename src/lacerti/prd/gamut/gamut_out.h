/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <cstdint>
#include <numerus/color.h>

namespace lac
{

	struct gamut_out
	{
		uint16_t	   pitch[4] = {};
		bool		   gate[4]	= {};
		numerus::color led[6];

		static constexpr uint16_t chromatic_to_dac(uint32_t note) { return static_cast<uint16_t>(note * 1024u); }
	};

} // namespace lac
