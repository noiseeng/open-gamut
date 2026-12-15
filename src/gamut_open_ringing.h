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

		static constexpr int32_t BOB_CHANCE	   = 0x8000 * 30 / 100;
		static constexpr int32_t SINGLE_CHANCE = 0x8000 * 5 / 100;

		static constexpr uint32_t SEED = 0x42454C4C;
		static constexpr int32_t  REST = -100;

		struct ctl_t
		{
			method_t method		  = gamut_open_method::PLAIN_HUNT;
			int32_t	 bells		  = gamut_open_method::MIN_BELLS;
			int32_t	 method_bells = gamut_open_method::MIN_BELLS;
			int32_t	 played		  = gamut_open_method::MIN_BELLS;
			bool	 gap		  = false;
			int32_t	 delay		  = 0;
			bool	 long_touch	  = false;
			bool	 deciding	  = false;
		};

		row_t	 row	 = gamut_open_method::rounds();
		row_t	 plain	 = gamut_open_method::rounds();
		method_t method	 = gamut_open_method::PLAIN_HUNT;
		call_t	 call	 = gamut_open_method::CALL_NONE;
		int32_t	 elapsed = 0;
		int32_t	 change	 = 0;
		uint32_t calls	 = 0;
		int32_t	 place	 = 0;
		int32_t	 rows	 = 0;
		int32_t	 played	 = gamut_open_method::MIN_BELLS;

		bool running	   = false;
		bool start_pending = false;
		bool stop_pending  = false;
		bool wants_long	   = false;
		bool to_plain	   = false;

		static constexpr call_t get_call(uint32_t index)
		{
			const int32_t chance = (int32_t)(numerus::hash::dual(SEED + index) >> 17);

			if(chance < BOB_CHANCE)
			{
				return gamut_open_method::CALL_BOB;
			}
			if(chance < BOB_CHANCE + SINGLE_CHANCE)
			{
				return gamut_open_method::CALL_SINGLE;
			}

			return gamut_open_method::CALL_NONE;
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

		constexpr bool is_handstroke() const { return (rows & 1) == 0; }

		constexpr int32_t row_beats(const ctl_t& ctl) const { return played + (ctl.gap && !is_handstroke() ? 1 : 0); }

		constexpr int32_t extras(const ctl_t& ctl) const { return played > ctl.bells ? played - ctl.bells : 0; }

		constexpr int32_t played_bell(const ctl_t& ctl, int32_t p) const
		{
			const int32_t extra = extras(ctl);

			return p < extra ? p - extra : row[p - extra];
		}

		constexpr void replay() { place = 0; }

		constexpr void to_rounds()
		{
			row	   = gamut_open_method::rounds();
			plain  = row;
			change = 0;
			calls  = 0;
		}

		constexpr void restart()
		{
			to_rounds();
			elapsed = 0;
			place	= 0;
			rows	= 0;
		}

		constexpr void request_start()
		{
			start_pending = true;
			stop_pending  = false;
		}

		constexpr void request_stop()
		{
			start_pending = false;
			stop_pending  = running;
		}

		constexpr void next_row(const ctl_t& ctl)
		{
			rows++;

			if(!ctl.gap || is_handstroke())
			{
				if(start_pending)
				{
					running = true;
					elapsed = 0;
				}
				if(stop_pending)
				{
					running = false;
				}
				start_pending = false;
				stop_pending  = false;
			}

			if(!running)
			{
				to_rounds();
				elapsed = 0;
				return;
			}

			elapsed++;

			if(elapsed <= ctl.delay)
			{
				to_rounds();
				return;
			}

			if(change == 0)
			{
				method = ctl.method;
				call   = gamut_open_method::CALL_NONE;

				for(int32_t i = gamut_open_method::working(method, ctl.method_bells); i < ctl.bells; i++)
				{
					if(row[i] != i)
					{
						to_rounds();
						return;
					}
				}
			}

			if(gamut_open_method::is_call_change(method, ctl.method_bells, change))
			{
				if(ctl.deciding)
				{
					wants_long = true;
				}

				call = ctl.long_touch || ctl.deciding ? get_call(calls) : gamut_open_method::CALL_NONE;
				calls++;

				if(call == gamut_open_method::CALL_BOB
				   && gamut_open_method::playable(method, ctl.method_bells) == gamut_open_method::STEDMAN
				   && gamut_open_method::working(method, ctl.method_bells) == 5)
				{
					call = gamut_open_method::CALL_SINGLE;
				}
			}

			const int32_t working = gamut_open_method::working(method, ctl.method_bells);
			gamut_open_method::apply(row, working, gamut_open_method::places(method, call, ctl.method_bells, change));
			gamut_open_method::apply(
				plain, working, gamut_open_method::places(method, gamut_open_method::CALL_NONE, ctl.method_bells, change));

			if(++change == gamut_open_method::lead_rows(method, ctl.method_bells))
			{
				change = 0;
			}

			if(to_plain)
			{
				row		 = plain;
				call	 = gamut_open_method::CALL_NONE;
				to_plain = false;
			}

			if(is_rounds(ctl.bells))
			{
				running = false;
				to_rounds();
			}
		}

		constexpr bool begin(const ctl_t& ctl)
		{
			if(place >= row_beats(ctl))
			{
				place = 0;
				next_row(ctl);
			}

			if(place == 0)
			{
				played = ctl.played;
			}

			return place < played;
		}

		constexpr int32_t ring_bell(const ctl_t& ctl)
		{
			if(!begin(ctl))
			{
				place++;
				return REST;
			}

			return played_bell(ctl, place++);
		}

		constexpr int32_t ring_row(const ctl_t& ctl, int32_t lane)
		{
			if(!begin(ctl))
			{
				place++;
				return REST;
			}

			place = played;
			return lane < played ? played_bell(ctl, lane) : ctl.bells - 1;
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

		enum tower_t
		{
			TOWER_ALL,
			TOWER_TOLL,
			TOWER_RING
		};

		static constexpr int32_t LANES		 = 4;
		static constexpr int32_t ROOTS		 = 36;
		static constexpr int32_t OCTAVE		 = 12;
		static constexpr int32_t FORMS		 = 3;
		static constexpr int32_t BELL_COUNTS = gamut_open_method::MAX_BELLS - gamut_open_method::MIN_BELLS + 1;
		static constexpr int32_t CANON_ROWS	 = 2;
		static constexpr int32_t HISTORY	 = (LANES - 1) * CANON_ROWS + 1;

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
		hui_step form_step;
		hui_step method_step;
		hui_step length_step;
		hui_step window_step;

		int32_t					   gate_count  = 0;
		std::array<int32_t, LANES> gate_starts = {};

		int32_t	 root		  = 0;
		int32_t	 played		  = gamut_open_method::MIN_BELLS;
		int32_t	 bells		  = gamut_open_method::MIN_BELLS;
		int32_t	 method_bells = gamut_open_method::MIN_BELLS;
		int32_t	 form		  = 0;
		method_t method		  = gamut_open_method::STEDMAN;
		mode_t	 mode		  = MODE_CANON;
		tower_t	 tower		  = TOWER_ALL;

		bool long_touch	  = false;
		bool deciding	  = false;
		bool held_ringing = false;
		bool stopped	  = false;

		std::array<gamut_open_ringer, LANES>   ringers;
		std::array<gamut_open_ringer, HISTORY> history;
		int32_t								   history_head	 = 0;
		int32_t								   history_count = 0;
		int32_t								   history_rows	 = -1;
		std::array<bool, LANES>				   ringing		 = {};

		static constexpr int32_t get_note(int32_t root, int32_t form, int32_t bells, int32_t bell)
		{
			const scale_t& scale  = SCALES[form];
			const int32_t  degree = bells - 1 - bell;

			return root + OCTAVE * (degree / scale.count) + scale.notes[degree % scale.count];
		}

		static constexpr int32_t get_delay(mode_t mode, int32_t lane) { return mode == MODE_CANON ? lane * CANON_ROWS : 0; }

		constexpr numerus::color get_bell_color(int32_t bell) const
		{
			const int32_t extra = played > bells ? played - bells : 0;
			const int32_t count = played > bells ? played : bells;

			int32_t position = bell + extra;
			position		 = position < 0 ? 0 : (position > count - 1 ? count - 1 : position);

			return numerus::color::rainbow12((uint32_t)(position * 9 / (count - 1)));
		}

		static constexpr numerus::color get_method_color(method_t method)
		{
			switch(method)
			{
				case gamut_open_method::PLAIN_BOB: return numerus::color::blue();
				case gamut_open_method::GRANDSIRE: return numerus::color::red();
				default: return numerus::color::green();
			}
		}

		constexpr ctl_t get_ctl(int32_t lane) const
		{ return {method, bells, method_bells, played, tower == TOWER_RING, get_delay(mode, lane), long_touch, deciding}; }

		constexpr bool is_ringing() const
		{
			for(const auto& ringer : ringers)
			{
				if(ringer.running)
				{
					return true;
				}
			}

			return ringers[0].start_pending;
		}

		constexpr void go()
		{
			for(auto& ringer : ringers)
			{
				ringer.request_start();
				ringer.wants_long = false;
			}

			long_touch = false;
			deciding   = true;
			stopped	   = false;
		}

		constexpr void that_is_all()
		{
			for(auto& ringer : ringers)
			{
				ringer.request_stop();
			}

			deciding = false;
			stopped	 = true;
		}

		constexpr void toggle_calls()
		{
			if(!long_touch)
			{
				long_touch = true;
				return;
			}

			long_touch = false;

			for(auto& ringer : ringers)
			{
				ringer.to_plain = true;
			}
		}

		constexpr void button(const gamut_inp& in)
		{
			if(in.mom_trig == 1)
			{
				if(is_ringing())
				{
					held_ringing = true;
				}
				else
				{
					go();
				}
			}

			if(held_ringing)
			{
				if(in.hold)
				{
					held_ringing = false;
					toggle_calls();
				}
				else if(in.mom_trig == -1)
				{
					held_ringing = false;
					that_is_all();
				}
			}

			if(deciding)
			{
				bool wants_long = in.hold;

				for(const auto& ringer : ringers)
				{
					wants_long = wants_long || ringer.wants_long;
				}

				if(wants_long)
				{
					long_touch = true;
					deciding   = false;
				}
				else if(in.mom_trig == -1)
				{
					deciding = false;
				}
			}
		}

		constexpr void restart()
		{
			for(auto& ringer : ringers)
			{
				ringer.restart();
			}

			ringing		  = {};
			history_count = 0;
			history_rows  = -1;
		}

		constexpr void remember()
		{
			if(ringers[0].rows == history_rows)
			{
				return;
			}

			history_head		  = (history_head + 1) % HISTORY;
			history[history_head] = ringers[0];
			history_rows		  = ringers[0].rows;
			history_count		  = history_count < HISTORY ? history_count + 1 : HISTORY;
		}

		constexpr void follow_lane_1()
		{
			const gamut_open_ringer& lead = ringers[0];

			for(int32_t lane = 1; lane < LANES; lane++)
			{
				gamut_open_ringer& ringer = ringers[lane];
				const int32_t	   back	  = get_delay(mode, lane);

				if(back == 0 || history_count <= back)
				{
					ringer = lead;

					if(back != 0)
					{
						ringer.to_rounds();
					}
				}
				else
				{
					ringer		  = history[(history_head - back + HISTORY) % HISTORY];
					ringer.place  = lead.place;
					ringer.played = lead.played;

					if(ringer.running)
					{
						ringer.elapsed += back;
					}
					else
					{
						ringer.running = lead.running;
						ringer.elapsed = lead.elapsed;
					}

					ringer.start_pending = lead.start_pending;
				}

				if(stopped)
				{
					ringer.request_stop();
				}
			}
		}

		constexpr void feed(const gamut_inp& in)
		{
			const mode_t   last_mode   = mode;
			const tower_t  last_tower  = tower;
			const method_t last_method = method;

			const int32_t spread = gamut_open_method::MIN_BELLS + bells_step(in.spread, BELL_COUNTS);

			root   = root_step(in.center, ROOTS);
			form   = form_step(in.form_cv, FORMS);
			method = (method_t)((method_step(in.flavor_cv, gamut_open_method::METHOD_COUNT) + in.toggle[0])
								% gamut_open_method::METHOD_COUNT);
			mode   = (mode_t)in.toggle[1];
			tower  = (tower_t)in.toggle[2];

			int32_t spread_method_bells = spread;

			switch(tower)
			{
				case TOWER_ALL:
					played				= spread;
					spread_method_bells = spread;
					break;
				case TOWER_TOLL:
					played				= spread;
					spread_method_bells = spread - 1;
					break;
				case TOWER_RING:
					played				= spread + (spread & 1);
					spread_method_bells = spread;
					break;
			}

			button(in);

			if(method != last_method)
			{
				long_touch = false;
			}

			const bool relock = tower != last_tower;

			if(relock)
			{
				restart();
			}
			else if(mode != last_mode)
			{
				follow_lane_1();
			}

			if(relock || !is_ringing())
			{
				bells		 = played;
				method_bells = spread_method_bells;
			}

			const int32_t slots = played > bells ? played : bells;
			gate_count			= length_step(in.length, slots + 1);

			const int32_t free	= slots - gate_count;
			const int32_t apart = window_step(in.direction, 6 * free + 1) - 3 * free;

			for(int32_t lane = 0; lane < LANES; lane++)
			{
				gate_starts[(uint32_t)lane] = (9 * free + apart * (2 * lane - 3)) / 18;
			}

			if(in.reset_trig == 1)
			{
				for(auto& ringer : ringers)
				{
					ringer.replay();
				}
			}
		}

		[[gnu::noinline]] constexpr void strike(gamut_out& out, int32_t lane, int32_t bell)
		{
			ringing[lane]	= true;
			out.pitch[lane] = gamut_out::chromatic_to_dac((uint32_t)get_note(root, form, bells, bell));
			out.led[lane]	= get_bell_color(bell);
			bug_print("lane %d bell %d\n", (int)lane, (int)bell + 1);
		}

		constexpr bool in_window(int32_t bell, int32_t lane) const
		{
			const int32_t position = bell + (played > bells ? played - bells : 0);
			const int32_t start	   = gate_starts[(uint32_t)lane];

			return position >= start && position < start + gate_count;
		}

		[[gnu::noinline]] constexpr void ring_lane(gamut_out& out, int32_t lane)
		{
			const ctl_t ctl = get_ctl(lane);

			if(mode == MODE_SPLIT)
			{
				const int32_t bell = ringers[0].ring_bell(ctl);

				ringing = {};
				if(bell != gamut_open_ringer::REST)
				{
					strike(out, (bell + ringers[0].extras(ctl)) % LANES, bell);
				}
				return;
			}

			const int32_t bell = mode == MODE_ROW ? ringers[lane].ring_row(ctl, lane) : ringers[lane].ring_bell(ctl);

			if(bell == gamut_open_ringer::REST || !in_window(bell, lane))
			{
				ringing[lane] = false;
			}
			else
			{
				strike(out, lane, bell);
			}
		}

		constexpr void write_status(gamut_out& out) const
		{
			const gamut_open_ringer& ringer = ringers[0];

			const numerus::color method_color = get_method_color(gamut_open_method::playable(method, method_bells));
			out.led[4]						  = long_touch ? method_color : method_color * (uint8_t)64;
			out.led[5]						  = ringer.is_rounds(bells)	 ? numerus::color::magenta()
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

			for(int32_t i = 0; i < clocks; i++)
			{
				if(in.trigs[i] == 1)
				{
					ring_lane(out, i);
				}
			}

			remember();

			for(int32_t i = 0; i < LANES; i++)
			{
				out.gate[i] = ringing[i] && in.gates[mode == MODE_SPLIT ? 0 : i];
			}

			write_status(out);
		}
	};
} // namespace lac
