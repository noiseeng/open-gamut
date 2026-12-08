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
#include <utl/bug.h>

namespace lac
{
	struct gamut_open_save
	{
		static constexpr uint32_t MAGIC = 0x4F504E31;

		uint32_t magic = 0;

		constexpr bool is_valid() const { return magic == MAGIC; }
		constexpr void defaults() { magic = MAGIC; }
	};

	struct gamut_open_chord
	{
		static constexpr int32_t OCTAVE = 12;
		static constexpr int32_t VOICES = 4;

		using voices_t = std::array<int32_t, VOICES>;

		struct scale_t
		{
			std::array<int32_t, 7> semitone;
			int32_t				   size;
		};

		static constexpr std::array<scale_t, 3> SCALES = {{
			{{0, 2, 4, 5, 7, 9, 11}, 7},
			{{0, 2, 3, 5, 7, 8, 10}, 7},
			{{0, 2, 4, 6, 8, 10, 0}, 6},
		}};

		static constexpr std::array<int32_t, 3> STRIDE		  = {2, 3, 1};
		static constexpr std::array<int32_t, 3> SUSPENSION	  = {0, 3, 1};
		static constexpr int32_t				CLIMBS		  = 9;
		static constexpr int32_t				CV_OCTAVES	  = 5;
		static constexpr int32_t				OCTAVE_DEGREE = 100;

		static constexpr std::array<voices_t, 6> LENGTHS = {{
			{0, 1, 2, OCTAVE_DEGREE},
			{0, 1, 2, 3},
			{0, 1, 3, 4},
			{0, 2, 3, 4},
			{0, 3, 4, 5},
			{0, 4, 5, 6},
		}};

		static constexpr std::array<voices_t, 5> VOICINGS = {{
			{0, 0, 0, 0},
			{0, 0, -1, 0},
			{0, -1, 0, 0},
			{-1, 0, -1, 0},
			{0, 1, 0, 1},
		}};

		struct params_t
		{
			int32_t scale	= 0;
			int32_t stack	= 0;
			int32_t flavor	= 0;
			int32_t degree	= 0;
			int32_t length	= 0;
			int32_t voicing = 0;
			int32_t climb	= 0;
		};

		static constexpr int32_t semitone(const scale_t& scale, int32_t degree)
		{ return scale.semitone[(size_t)(degree % scale.size)] + OCTAVE * (degree / scale.size); }

		static constexpr void sort(voices_t& v)
		{
			for(size_t i = 1; i < v.size(); i++)
			{
				for(size_t j = i; j > 0 && v[j] < v[j - 1]; j--)
				{
					const int32_t t = v[j];
					v[j]			= v[j - 1];
					v[j - 1]		= t;
				}
			}
		}

		static constexpr voices_t generate(const params_t& p)
		{
			const scale_t& scale  = SCALES[(size_t)p.scale];
			const int32_t  stride = STRIDE[(size_t)p.stack];
			voices_t	   notes  = {};

			for(size_t v = 0; v < notes.size(); v++)
			{
				const int32_t k		 = LENGTHS[(size_t)p.length][v];
				const int32_t degree = k == OCTAVE_DEGREE		 ? scale.size
									   : k == 1 && p.flavor != 0 ? SUSPENSION[(size_t)p.flavor]
																 : k * stride;
				notes[v]			 = OCTAVE + semitone(scale, p.degree + degree);
			}

			sort(notes);

			for(size_t v = 0; v < notes.size(); v++)
			{
				notes[v] += OCTAVE * VOICINGS[(size_t)p.voicing][v];
			}

			sort(notes);

			for(int32_t c = 0; c < p.climb; c++)
			{
				while(notes[0] <= notes[VOICES - 1])
				{
					notes[0] += OCTAVE;
				}

				sort(notes);
			}

			return notes;
		}
	};

	struct gamut_open_chords
	{
		using save_t  = gamut_open_save;
		using chord_t = gamut_open_chord;

		static constexpr int32_t LANES			 = chord_t::VOICES;
		static constexpr int32_t INPUT_SEMITONES = 60;
		static constexpr int32_t MAX_NOTE		 = 63;

		save_t save;

		hui_step transpose;
		hui_step degree_cv;
		hui_step root;
		hui_step length;
		hui_step voicing;
		hui_step climb;

		std::array<int32_t, LANES> note = {};

		constexpr chord_t::params_t get_params(const gamut_inp& in)
		{
			chord_t::params_t p;
			p.flavor = in.toggle[0];
			p.stack	 = in.toggle[1];
			p.scale	 = in.toggle[2];

			const int32_t size = chord_t::SCALES[(size_t)p.scale].size;

			p.degree  = root(in.center, size + 1) + degree_cv(in.flavor_cv, size * chord_t::CV_OCTAVES);
			p.length  = length(in.length, (int32_t)chord_t::LENGTHS.size());
			p.voicing = voicing(in.spread, (int32_t)chord_t::VOICINGS.size());
			p.climb	  = climb(in.direction, chord_t::CLIMBS);
			return p;
		}

		static constexpr int32_t fold(int32_t n)
		{
			while(n > MAX_NOTE)
			{
				n -= chord_t::OCTAVE;
			}

			return n;
		}

		constexpr void write(const gamut_inp& in, gamut_out& out) const
		{
			for(int32_t i = 0; i < LANES; i++)
			{
				out.pitch[i] = gamut_out::chromatic_to_dac((uint32_t)note[i]);
				out.gate[i]	 = in.gates[i];
				out.led[i]	 = numerus::color::rainbow12((uint32_t)(7 * note[i] % 12));
			}
		}

		constexpr void update(const gamut_inp& in, bool all)
		{
			const int32_t			shift = transpose(in.form_cv, INPUT_SEMITONES);
			const chord_t::params_t p	  = get_params(in);

			if(!all && in.trigs[0] != 1 && in.trigs[1] != 1 && in.trigs[2] != 1 && in.trigs[3] != 1)
			{
				return;
			}

			const chord_t::voices_t chord = chord_t::generate(p);

			for(size_t i = 0; i < LANES; i++)
			{
				if(all || in.trigs[i] == 1)
				{
					note[i] = fold(chord[i] + shift);
					bug_print("lane %d note %d\n", (int)i, (int)note[i]);
				}
			}
		}

		constexpr void init(const gamut_inp& in, gamut_out& out)
		{
			update(in, true);
			write(in, out);
		}

		constexpr void step(const gamut_inp& in, gamut_out& out)
		{
			update(in, false);
			write(in, out);
		}
	};
} // namespace lac
