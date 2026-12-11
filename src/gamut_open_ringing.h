/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "gamut_inp.h"
#include "gamut_out.h"
#include <array>
#include <cstdint>
#include <hui/hui_step.h>
#include <numerus/color.h>
#include <numerus/hash.h>
#include <utl/bug.h>

namespace lac
{
	struct gamut_open_ringing_save
	{
		static constexpr uint32_t MAGIC = 0x52494E47;

		uint32_t magic = 0;

		constexpr bool is_valid() const { return magic == MAGIC; }
		constexpr void defaults() { magic = MAGIC; }
	};

	struct gamut_open_method
	{
		enum method_t
		{
			STEDMAN,
			PLAIN_BOB,
			GRANDSIRE,
			METHOD_COUNT,
			PLAIN_HUNT = METHOD_COUNT
		};

		enum call_t
		{
			CALL_NONE,
			CALL_BOB,
			CALL_SINGLE
		};

		static constexpr int32_t MIN_BELLS		= 3;
		static constexpr int32_t MAX_BELLS		= 12;
		static constexpr int32_t MIN_CALL_BELLS = 5;

		static constexpr std::array<int32_t, METHOD_COUNT + 1> MIN_METHOD_BELLS = {5, 4, 5, MIN_BELLS};

		static constexpr int32_t STEDMAN_ROWS = 12;

		static constexpr std::array<uint8_t, STEDMAN_ROWS> STEDMAN_PLACES = {3, 1, 0, 3, 1, 3, 1, 3, 0, 1, 3, 1};

		using row_t = std::array<uint8_t, MAX_BELLS>;

		static constexpr row_t rounds()
		{
			row_t row = {};

			for(int32_t i = 0; i < MAX_BELLS; i++)
			{
				row[i] = (uint8_t)i;
			}

			return row;
		}

		static constexpr uint32_t place(int32_t p) { return 1u << (p - 1); }

		static constexpr method_t playable(method_t method, int32_t bells)
		{ return bells < MIN_METHOD_BELLS[method] ? PLAIN_HUNT : method; }

		static constexpr int32_t working(method_t method, int32_t bells)
		{
			switch(playable(method, bells))
			{
				case STEDMAN:
				case GRANDSIRE: return bells - 1 + (bells & 1);
				default: return bells;
			}
		}

		static constexpr int32_t lead_rows(method_t method, int32_t bells)
		{ return playable(method, bells) == STEDMAN ? STEDMAN_ROWS : 2 * working(method, bells); }

		static constexpr bool is_call_change(method_t method, int32_t bells, int32_t change)
		{
			if(playable(method, bells) == STEDMAN)
			{
				return working(method, bells) == 5 ? change == 5 || change == 11 : STEDMAN_PLACES[change] == 0;
			}

			return change == lead_rows(method, bells) - 2;
		}

		static constexpr uint32_t stedman_places(call_t call, int32_t bells, int32_t change)
		{
			const bool called = is_call_change(STEDMAN, bells, change);

			if(STEDMAN_PLACES[change] != 0)
			{
				const bool single = called && call == CALL_SINGLE;
				return place(STEDMAN_PLACES[change]) | (single ? place(4) | place(5) : 0);
			}

			if(called && call == CALL_BOB)
			{
				return place(bells - 2);
			}
			if(called && call == CALL_SINGLE)
			{
				return place(bells - 2) | place(bells - 1) | place(bells);
			}

			return place(bells);
		}

		static constexpr uint32_t places(method_t method, call_t call, int32_t bells, int32_t change)
		{
			if(playable(method, bells) == STEDMAN)
			{
				return stedman_places(call, working(method, bells), change);
			}

			const int32_t last = lead_rows(method, bells) - 1;

			if(bells < MIN_CALL_BELLS)
			{
				call = CALL_NONE;
			}

			switch(playable(method, bells))
			{
				case PLAIN_BOB:
					if(change == last)
					{
						switch(call)
						{
							case CALL_NONE: return place(1) | place(2);
							case CALL_BOB: return place(1) | place(4);
							case CALL_SINGLE: return place(1) | place(2) | place(3) | (bells > 5 ? place(4) : 0);
						}
					}
					break;

				case GRANDSIRE:
					if(change == 0 || (call != CALL_NONE && change == last - 1))
					{
						return place(3);
					}
					if(call == CALL_SINGLE && change == last)
					{
						return place(1) | place(2) | place(3);
					}
					break;

				default: break;
			}

			return (change & 1) ? place(1) : 0;
		}

		static constexpr void apply(row_t& row, int32_t bells, uint32_t stay)
		{
			int32_t i = 0;

			while(i + 1 < bells)
			{
				if(stay & (1u << i))
				{
					i++;
				}
				else
				{
					const uint8_t bell = row[i];
					row[i]			   = row[i + 1];
					row[i + 1]		   = bell;
					i += 2;
				}
			}
		}
	};

	struct gamut_open_ringer
	{
		using method_t = gamut_open_method::method_t;
		using call_t   = gamut_open_method::call_t;
		using row_t	   = gamut_open_method::row_t;

		static constexpr int32_t  CENTER	= 0x8000;
		static constexpr int32_t  DEAD_ZONE = 0x1000;
		static constexpr uint32_t SEED		= 0x42454C4C;

		struct ctl_t
		{
			method_t method	   = gamut_open_method::PLAIN_HUNT;
			int32_t	 bells	   = gamut_open_method::MIN_BELLS;
			int32_t	 length	   = 0;
			int32_t	 delay	   = 0;
			uint16_t direction = CENTER;
			bool	 hold	   = false;
		};

		row_t	 row	 = gamut_open_method::rounds();
		method_t method	 = gamut_open_method::PLAIN_HUNT;
		call_t	 call	 = gamut_open_method::CALL_NONE;
		int32_t	 elapsed = 0;
		int32_t	 change	 = 0;
		uint32_t calls	 = 0;
		int32_t	 place	 = 0;

		static constexpr call_t get_call(uint16_t direction, uint32_t index)
		{
			const int32_t turn	 = (int32_t)direction - CENTER;
			const int32_t amount = (turn < 0 ? -turn : turn) - DEAD_ZONE;
			const int32_t chance = (int32_t)(numerus::hash::dual(SEED + index) & 0x7FFF);

			if(((chance * (CENTER - DEAD_ZONE)) >> 15) > amount)
			{
				return gamut_open_method::CALL_NONE;
			}

			return turn < 0 ? gamut_open_method::CALL_BOB : gamut_open_method::CALL_SINGLE;
		}

		constexpr bool is_rounds(int32_t bells) const
		{
			for(int32_t i = 0; i < bells; i++)
			{
				if(row[i] != i)
				{
					return false;
				}
			}

			return true;
		}

		constexpr bool is_handstroke() const { return (elapsed & 1) == 0; }

		constexpr void to_rounds()
		{
			row	   = gamut_open_method::rounds();
			change = 0;
			calls  = 0;
		}

		constexpr void restart()
		{
			to_rounds();
			elapsed = 0;
			place	= 0;
		}

		constexpr void next_row(const ctl_t& ctl)
		{
			elapsed++;

			const int32_t pos = elapsed - ctl.delay;

			if(pos <= 0 || (ctl.length != 0 && pos % ctl.length == 0))
			{
				to_rounds();
				return;
			}

			if(change == 0)
			{
				method = ctl.method;
				call   = gamut_open_method::CALL_NONE;

				const int32_t tenor = ctl.bells - 1;

				if(gamut_open_method::working(method, ctl.bells) == tenor && row[tenor] != tenor)
				{
					to_rounds();
					return;
				}
			}

			if(gamut_open_method::is_call_change(method, ctl.bells, change))
			{
				call = get_call(ctl.direction, calls++);
			}

			const uint32_t stay = gamut_open_method::places(method, call, ctl.bells, change);
			gamut_open_method::apply(row, gamut_open_method::working(method, ctl.bells), stay);

			if(++change == gamut_open_method::lead_rows(method, ctl.bells))
			{
				change = 0;
			}
		}

		constexpr void begin(const ctl_t& ctl)
		{
			if(place == ctl.bells)
			{
				place = 0;
				if(ctl.hold)
				{
					to_rounds();
					elapsed = 0;
				}
				else
				{
					next_row(ctl);
				}
			}
		}

		constexpr int32_t ring_bell(const ctl_t& ctl)
		{
			begin(ctl);
			return row[place++];
		}

		constexpr int32_t ring_row(const ctl_t& ctl, int32_t lane)
		{
			begin(ctl);
			place = ctl.bells;
			return lane < ctl.bells ? row[lane] : ctl.bells - 1;
		}
	};

	struct gamut_open_ringing
	{
		using save_t   = gamut_open_ringing_save;
		using method_t = gamut_open_method::method_t;
		using ctl_t	   = gamut_open_ringer::ctl_t;

		enum mode_t
		{
			MODE_CANON,
			MODE_SPLIT,
			MODE_ROW
		};

		static constexpr int32_t LANES		  = 4;
		static constexpr int32_t ROOTS		  = 36;
		static constexpr int32_t OCTAVE		  = 12;
		static constexpr int32_t FORMS		  = 3;
		static constexpr int32_t BELL_COUNTS  = gamut_open_method::MAX_BELLS - gamut_open_method::MIN_BELLS + 1;
		static constexpr int32_t LENGTH_COUNT = 13;

		static constexpr std::array<uint8_t, LENGTH_COUNT> LENGTHS = {1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 24, 32, 0};

		struct scale_t
		{
			int32_t				   count = 0;
			std::array<uint8_t, 7> notes = {};
		};

		static constexpr std::array<scale_t, FORMS> SCALES = {{
			{7, {0, 2, 4, 5, 7, 9, 11}},
			{7, {0, 2, 3, 5, 7, 8, 10}},
			{6, {0, 2, 4, 6, 8, 10}},
		}};

		save_t save;

		hui_step root_step;
		hui_step bells_step;
		hui_step length_step;
		hui_step form_step;
		hui_step method_step;

		int32_t	 root	= 0;
		int32_t	 bells	= gamut_open_method::MIN_BELLS;
		int32_t	 length = 0;
		int32_t	 form	= 0;
		method_t method = gamut_open_method::STEDMAN;
		mode_t	 mode	= MODE_CANON;

		std::array<gamut_open_ringer, LANES> ringers;
		std::array<bool, LANES>				 ringing	 = {};
		bool								 last_hold	 = false;
		int32_t								 held_clocks = 0;

		static constexpr int32_t get_note(int32_t root, int32_t form, int32_t bells, int32_t bell)
		{
			const scale_t& scale  = SCALES[form];
			const int32_t  degree = bells - 1 - bell;

			return root + OCTAVE * (degree / scale.count) + scale.notes[degree % scale.count];
		}

		static constexpr int32_t get_delay(mode_t mode, int32_t length, int32_t bells, int32_t lane)
		{
			if(mode != MODE_CANON)
			{
				return 0;
			}

			return length == 0 ? lane * 2 * bells : lane * length / LANES;
		}

		static constexpr numerus::color get_bell_color(int32_t bells, int32_t bell)
		{ return numerus::color::rainbow12((uint32_t)(bell * 9 / (bells - 1))); }

		static constexpr numerus::color get_method_color(method_t method)
		{
			switch(method)
			{
				case gamut_open_method::PLAIN_BOB: return numerus::color::blue();
				case gamut_open_method::GRANDSIRE: return numerus::color::red();
				default: return numerus::color::green();
			}
		}

		constexpr ctl_t get_ctl(const gamut_inp& in, int32_t lane) const
		{ return {method, bells, length, get_delay(mode, length, bells, lane), in.direction, in.reset_gate}; }

		constexpr void restart()
		{
			for(auto& ringer : ringers)
			{
				ringer.restart();
			}

			ringing = {};
		}

		constexpr void feed(const gamut_inp& in)
		{
			const int32_t last_bells  = bells;
			const int32_t last_length = length;
			const mode_t  last_mode	  = mode;

			root   = root_step(in.center, ROOTS);
			bells  = gamut_open_method::MIN_BELLS + bells_step(in.spread, BELL_COUNTS);
			length = LENGTHS[length_step(in.length, LENGTH_COUNT)];
			form   = (form_step(in.form_cv, FORMS) + in.toggle[2]) % FORMS;
			method = (method_t)((method_step(in.flavor_cv, gamut_open_method::METHOD_COUNT) + in.toggle[0])
								% gamut_open_method::METHOD_COUNT);
			mode   = (mode_t)in.toggle[1];

			const bool to_infinite_canon = mode == MODE_CANON && length == 0 && last_length != 0;

			if(bells != last_bells || mode != last_mode || to_infinite_canon || in.reset_trig == 1 || in.mom_trig == 1)
			{
				restart();
			}

			if(!in.reset_gate && last_hold)
			{
				if(held_clocks >= 2)
				{
					restart();
				}
				held_clocks = 0;
			}
			last_hold = in.reset_gate;
		}

		constexpr void strike(gamut_out& out, int32_t lane, int32_t bell)
		{
			ringing[lane]	= true;
			out.pitch[lane] = gamut_out::chromatic_to_dac((uint32_t)get_note(root, form, bells, bell));
			out.led[lane]	= get_bell_color(bells, bell);
			bug_print("lane %d bell %d\n", (int)lane, (int)bell + 1);
		}

		constexpr void ring_lane(const gamut_inp& in, gamut_out& out, int32_t lane)
		{
			const ctl_t ctl = get_ctl(in, lane);

			if(mode == MODE_ROW)
			{
				strike(out, lane, ringers[lane].ring_row(ctl, lane));
			}
			else if(mode == MODE_CANON)
			{
				strike(out, lane, ringers[lane].ring_bell(ctl));
			}
			else
			{
				const int32_t bell = ringers[0].ring_bell(ctl);

				ringing = {};
				strike(out, bell % LANES, bell);
			}
		}

		constexpr void write_status(gamut_out& out) const
		{
			const gamut_open_ringer& ringer = ringers[0];

			out.led[4] = get_method_color(gamut_open_method::playable(method, bells));
			out.led[5] = ringer.is_rounds(bells)  ? numerus::color::magenta()
						 : ringer.is_handstroke() ? numerus::color::red()
												  : numerus::color::blue();
		}

		constexpr void init(const gamut_inp& in, gamut_out& out)
		{
			feed(in);
			restart();

			for(int32_t i = 0; i < LANES; i++)
			{
				out.pitch[i] = gamut_out::chromatic_to_dac((uint32_t)root);
			}

			write_status(out);
		}

		constexpr void step(const gamut_inp& in, gamut_out& out)
		{
			feed(in);

			const int32_t clocks = mode == MODE_SPLIT ? 1 : LANES;
			bool		  rang	 = false;

			for(int32_t i = 0; i < clocks; i++)
			{
				if(in.trigs[i] == 1)
				{
					rang = true;
					ring_lane(in, out, i);
				}
			}

			for(int32_t i = 0; i < LANES; i++)
			{
				out.gate[i] = ringing[i] && in.gates[mode == MODE_SPLIT ? 0 : i];
			}

			if(in.reset_gate && rang)
			{
				held_clocks++;
			}

			write_status(out);
		}
	};
} // namespace lac
