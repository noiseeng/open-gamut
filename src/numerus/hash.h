/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

#include "../bug/eabi.h"

namespace numerus
{
	struct hash
	{
		static constexpr float to_float(uint32_t h)
		{
			constexpr uint32_t MASK = 0x7FFFFFF;
			return (float)(MASK & h) / (float)MASK;
		}

		static constexpr uint32_t xs32(uint32_t x)
		{
			x ^= x << 13;
			x ^= x >> 17;
			x ^= x << 5;
			return x;
		}

		static constexpr uint64_t xs64(uint64_t x)
		{
			x ^= x >> 12;
			x ^= x << 25;
			x ^= x >> 27;
			return x * 0x2545F4914F6CDD1D;
		}

		static constexpr uint32_t lehmer(uint32_t seed)
		{
			uint32_t hi = 16807 * (seed >> 16);
			uint32_t lo = 16807 * (seed & 0xFFFF);

			lo += (hi & 0x7FFF) << 16;
			lo += hi >> 15;

			if(lo > 0x7FFFFFFF)
			{
				lo -= 0x7FFFFFFF;
			}

			return lo;
		}

		static constexpr uint32_t fnv(uint32_t seed)
		{
			uint32_t hash = 102797;
			uint32_t a	  = (seed & 0x000000FF) >> 0;
			uint32_t b	  = (seed & 0x0000FF00) >> 8;
			uint32_t c	  = (seed & 0x00FF0000) >> 16;
			uint32_t d	  = (seed & 0xFF000000) >> 24;

			hash = hash ^ a;
			hash *= 94229;
			hash = hash ^ b;
			hash *= 101399;
			hash = hash ^ c;
			hash *= 101891;
			hash = hash ^ d;
			hash *= 98491;

			return hash;
		}

		static constexpr uint32_t lfsr(uint32_t seed)
		{
			bug_assert(seed);

			constexpr uint32_t M1 = 1u << 31;
			constexpr uint32_t M2 = 1u << 21;
			constexpr uint32_t M3 = 1u << 1;
			constexpr uint32_t M4 = 1u << 0;

			const uint32_t b = ((seed & M1) ? 1u : 0u) ^ ((seed & M2) ? 1u : 0u)
							   ^ ((seed & M3) ? 1u : 0u) ^ ((seed & M4) ? 1u : 0u);

			seed = seed >> 1;

			return (b << 31) | seed;
		}

		static constexpr uint32_t dual(uint32_t seed) { return fnv(lehmer(seed)); }

		static constexpr int32_t lfsrs(int32_t seed)
		{
			bug_assert(seed);
			return (int32_t)lfsr((uint32_t)seed);
		}

		static constexpr uint32_t djb2(const char* str)
		{
			if(!str)
			{
				return 0;
			}

			uint32_t hash = 5381;

			while(*str)
			{
				hash = ((hash << 5) + hash) + (uint8_t)*str++;
			}

			return hash;
		}
	};
} // namespace numerus