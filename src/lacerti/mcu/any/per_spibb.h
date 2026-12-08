/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <cstdint>
#include <utl/bits.h>
#include <utl/bug.h>

namespace lac
{
	template <typename timer_t,
			  typename spi_mosi,
			  typename spi_miso,
			  typename spi_clk,
			  typename spi_cs,
			  uint32_t delayck,		 //0
			  bool	   clk_polarity, //true
			  bool	   cs_polarity	 //false
			  >
	struct per_spibb
	{
		per_spibb()
		{
			spi_clk::init_out();
			spi_miso::init_in();
			spi_mosi::init_out();
			spi_cs::init_out();

			spi_cs::set(!cs_polarity);
		}

		static void cs_start() { spi_cs::set(cs_polarity); }
		static void cs_end() { spi_cs::set(!cs_polarity); }
		static void clk_start() { spi_clk::set(clk_polarity); }
		static void clk_end() { spi_clk::set(!clk_polarity); }

		static void delay()
		{
			if(delayck)
			{
				timer_t::delay_ck(delayck);
			}
		}

		static void step_send(uint32_t d, uint32_t bit)
		{
			spi_mosi::set(d & bit);
			delay();
			clk_start();
			delay();
			clk_end();
			delay();
		}

		static void step8_send(uint8_t d)
		{
			step_send(d, BIT7);
			step_send(d, BIT6);
			step_send(d, BIT5);
			step_send(d, BIT4);
			step_send(d, BIT3);
			step_send(d, BIT2);
			step_send(d, BIT1);
			step_send(d, BIT0);
		}

		static void blk_send_u16(uint16_t data)
		{
			cs_end();
			clk_end();
			delay();
			cs_start();
			step8_send((uint8_t)data);
			step8_send((uint8_t)(data >> 8));
			cs_end();
		}

		static void blk_send(uint32_t count, const uint8_t *bytes)
		{
			clk_end();
			cs_start();

			for(uint32_t i = 0; i < count; i++)
			{
				step8_send(bytes[i]);
			}
			cs_end();
		}

		static uint32_t step_recv(uint32_t d)
		{
			delay();
			clk_start();
			delay();
			d = (d << 1) | (spi_miso::get() ? 1 : 0);
			clk_end();
			delay();
			return d;
		}

		static uint8_t step8_recv()
		{
			uint32_t d = 0;

			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);
			d = step_recv(d);

			return (uint8_t)d;
		}

		static void blk_recv(uint32_t count, uint8_t *bytes)
		{
			cs_end();
			clk_end();
			cs_start();

			for(uint32_t i = 0; i < count; i++)
			{
				bytes[i] = step8_recv();
			}

			cs_end();
		}

		static uint32_t step_send_recv(uint32_t v, uint32_t bit, uint32_t d)
		{
			spi_mosi::set(v & bit);

			delay();
			clk_start();
			delay();
			d = (d << 1) | (spi_miso::get() ? 1 : 0);
			clk_end();
			delay();

			return d;
		}

		static uint8_t step8_send_recv(uint8_t v)
		{
			uint32_t d = 0;

			d = step_send_recv(v, BIT7, d);
			d = step_send_recv(v, BIT6, d);
			d = step_send_recv(v, BIT5, d);
			d = step_send_recv(v, BIT4, d);
			d = step_send_recv(v, BIT3, d);
			d = step_send_recv(v, BIT2, d);
			d = step_send_recv(v, BIT1, d);
			d = step_send_recv(v, BIT0, d);

			return (uint8_t)d;
		}

		static void blk_send_recv(uint32_t count, const uint8_t *bytes, uint8_t *recv)
		{
			cs_end();
			clk_end();
			cs_start();

			for(uint32_t i = 0; i < count; i++)
			{
				recv[i] = step8_send_recv(bytes[i]);
			}

			cs_end();
		}

		enum spi_state
		{
			SPI_IDLE,
			SPI_NSS_ON,
			SPI_LOAD,
			SPI_CLK_UP,
			SPI_CLK_DN,
			SPI_NSS_OFF,

		};

		spi_state state = SPI_IDLE;
		uint32_t  byte_count;
		uint32_t  bit_count;
		uint32_t  total_count;
		uint32_t  state_time = 0;

		bool pol_check() { return state == SPI_IDLE; }

		bool check_time() { return (timer_t::get_clk() - state_time) > delayck; }

		bool pol_send(uint32_t count, uint8_t *data)
		{
			bool started = false;

			switch(state)
			{
				case SPI_IDLE:
					cs_end();
					state_time	= timer_t::get_clk();
					total_count = count;
					byte_count	= 0;
					state		= SPI_NSS_ON;
					started		= true;
					break;
				case SPI_NSS_ON:
					if(check_time())
					{
						spi_mosi::set(0 != (data[byte_count] & (1 << (7 - bit_count))));
						state_time = timer_t::get_clk();
						state	   = SPI_LOAD;
					}
					break;
				case SPI_LOAD:
					if(check_time())
					{
						clk_start();
						state_time = timer_t::get_clk();
						state	   = SPI_CLK_UP;
					}
					break;
				case SPI_CLK_UP:
					if(check_time())
					{
						clk_end();
						state_time = timer_t::get_clk();
						state	   = SPI_CLK_DN;
					}
					break;
				case SPI_CLK_DN:
					if(check_time())
					{
						lac_assert(byte_count < total_count);

						bit_count += 1;

						if(bit_count >= 8)
						{
							bit_count = 0;
							byte_count += 1;
						}

						lac_assert(byte_count <= total_count);

						if(byte_count < total_count)
						{
							state_time = timer_t::get_clk();
							state	   = SPI_NSS_ON;
							lac_assert(byte_count < total_count);
						}
						else
						{
							lac_assert(byte_count == total_count);
							cs_end();
							state_time = timer_t::get_clk();
							state	   = SPI_NSS_OFF;
						}
					}
					break;
				case SPI_NSS_OFF:
					if(check_time())
					{
						spi_mosi::clr();
						state = SPI_IDLE;
					}
					break;
			}

			return started;
		}
	};
} // namespace lac
