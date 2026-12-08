/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <cstdint>

namespace lac
{

	struct gamut_inp
	{
		static constexpr uint32_t CLK_HZ	 = 48000000;
		uint16_t				  center	 = 0;
		uint16_t				  spread	 = 0;
		uint16_t				  direction	 = 0;
		uint16_t				  length	 = 0;
		uint16_t				  form_cv	 = 0;
		uint16_t				  flavor_cv	 = 0;
		int32_t					  toggle[3]	 = {};
		bool					  gates[4]	 = {};
		int32_t					  trigs[4]	 = {};
		bool					  mom_gate	 = false;
		int32_t					  mom_trig	 = 0;
		bool					  reset_gate = false;
		int32_t					  reset_trig = 0;
		bool					  hold		 = false;
		uint32_t				  clk		 = 0;

		static constexpr int32_t rise(int32_t now, int32_t late) { return late == 1 ? 1 : now; }

		constexpr bool has_rise() const
		{
			for(const int32_t t : trigs)
			{
				if(t == 1)
				{
					return true;
				}
			}

			return reset_trig == 1 || mom_trig == 1;
		}

		constexpr void merge_late(const gamut_inp& late)
		{
			for(uint32_t i = 0; i < 4; i++)
			{
				trigs[i] = rise(trigs[i], late.trigs[i]);
				gates[i] = gates[i] || late.gates[i];
			}

			mom_trig   = rise(mom_trig, late.mom_trig);
			mom_gate   = mom_gate || late.mom_gate;
			reset_trig = rise(reset_trig, late.reset_trig);
			reset_gate = reset_gate || late.reset_gate;
			hold	   = hold || late.hold;
			clk		   = late.clk;
		}
	};

} // namespace lac
