/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <stdint.h>
#include <utl/bug.h>

namespace lac
{
	template <typename spi_type>
	struct dev_max5715
	{
		enum dac_state
		{
			DAC_START0 = 0,
			DAC_START1 = 1,
			DAC_START2 = 2,
			DAC_START3 = 3,
			DAC_LATCH  = 4,
			DAC_IDLE   = 5
		};

		const static uint32_t CHANNEL_COUNT = 4;
		const static uint8_t  LOAD_COMMAND	= 0x18;
		const static uint8_t  VALUE_COMMAND = 0x00;

		const static uint32_t BUF_SIZE = 3;

		spi_type spi;

		uint8_t	 spi_buffer[BUF_SIZE]	   = {0, 0, 0};
		uint16_t data_cache[CHANNEL_COUNT] = {0, 0, 0, 0};
		bool	 send_flags[4]			   = {false, false, false, false};

		dac_state state = DAC_IDLE;

		static dac_state& next(dac_state& s) { return s = (dac_state)(((int)s) + 1); }

		void ref_ext()
		{
			spi_buffer[0] = 0b01110100;
			spi.blk_send(BUF_SIZE, spi_buffer);
		}

		void blk_send(const uint16_t data[CHANNEL_COUNT])
		{
			while(!pol_check())
				;

			pol_send(data);

			while(!pol_check())
				;
		}

		void blk_send(const std::array<uint16_t, CHANNEL_COUNT>& data) { blk_send(data.data()); }

		void state_latch()
		{
			spi_buffer[0] = LOAD_COMMAND;
			spi_buffer[1] = spi_buffer[2] = 0;
			spi.pol_send(BUF_SIZE, spi_buffer);
			next(state);
		}

		void state_data()
		{
			if(send_flags[state])
			{
				spi_buffer[0] = state;
				spi_buffer[1] = (uint8_t)((data_cache[state] >> 8) & 0xFF);
				spi_buffer[2] = (uint8_t)((data_cache[state] >> 0) & 0xFF);
				spi.pol_send(BUF_SIZE, spi_buffer);
			}
			next(state);
		}

		bool pol_check()
		{
			auto prev = state;

			for(;;)
			{
				if(spi.pol_check())
				{
					switch(state)
					{
						case DAC_START0:
						case DAC_START1:
						case DAC_START2:
						case DAC_START3: state_data(); break;
						case DAC_LATCH: state_latch(); break;
						case DAC_IDLE: return true;
						default: lac_assert(false); break;
					}
				}

				if(prev == state)
				{
					break;
				}
			}

			return false;
		}

		void pol_send(const uint16_t* data)
		{
			lac_assert(pol_check());
			lac_assert(state == DAC_IDLE);

			bool change = false;

			for(uint32_t i = 0; i < CHANNEL_COUNT; i++)
			{
				send_flags[i] = data_cache[i] != data[i];
				change |= send_flags[i];
				data_cache[i] = data[i];
			}

			if(change)
			{
				state = DAC_START0;
				pol_check();
			}
		}

		void pol_send(const std::array<uint16_t, 4>& data) { pol_send(data.data()); }

		void vegas_step()
		{
			uint16_t data[CHANNEL_COUNT];
			for(int i = 0; i < CHANNEL_COUNT; i++)
			{
				data[i] = data_cache[i] + ((i + 1) << 2);
			}
			blk_send(data);
		}
	};
} // namespace lac