/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <hui/hui_adcx.h>
#include <mcu/stm/f0/per_f0_adc.h>
#include <mcu/stm/f0/per_f0_flash_sequence.h>
#include <mcu/stm/f0/per_f0_spi.h>
#include <mcu/stm/f0/reg_f0_flash.h>
#include <mcu/stm/f072/adr_f072.h>
#include <mcu/stm/stm32/per_adc.h>
#include <numerus/color.h>
#include <utl/reinit.h>

#include <dev/dev_led_rgb.h>
#include <dev/dev_led_rgb_pwm.h>
#include <dev/dev_max5715.h>
#include <hui/hui_tac.h>
#include <hui/hui_tog3.h>
#include <mcu/any/per_spibb.h>
#include <mcu/stm/f072/mcu_f072.h>
#include <mcu/stm/f072/STM32F072C8Ux.pin.h>

#include "gamut_inp.h"
#include "gamut_out.h"
#include <mcu/stm/stm32/per_gpio.h>

namespace lac
{
	template <typename app_t, typename usb_t>
	struct brd_gamut : mcu_f072
	{
		using pin_t = pin_stm32f072c8ux;

		static_assert(gamut_inp::CLK_HZ == tim2_t::get_hz());
		constexpr static uint32_t FLASH_SAVE_SIZE = 8 * 2048;

		alignas(reg_f0_flash::PAGE_ALIGN) static inline const uint8_t FLASH_SAVE[FLASH_SAVE_SIZE] = {};

		enum gamut_sr_pin
		{
			GAMUT_UN0,
			GAMUT_SW3B,
			GAMUT_SW1B,
			GAMUT_SW2B,
			GAMUT_SW2A,
			GAMUT_SW1A,
			GAMUT_SW3A,
			GAMUT_UN7,
			GAMUT_G0,
			GAMUT_G1,
			GAMUT_G2,
			GAMUT_G3,
			GAMUT_MOM,
			GAMUT_UN14,
			GAMUT_UN15,
			GAMUT_RESET
		};

		using adc_flavor_t = pin_t::adc_a0;
		using adc_form_t   = pin_t::adc_a1;
		using adc_length_t = pin_t::adc_a2;
		using adc_center_t = pin_t::adc_a3;
		using adc_dir_t	   = pin_t::adc_a4;
		using adc_spread_t = pin_t::adc_a5;
		using gpo_led1r_t  = pin_t::gpo_a6;
		using gpo_led2b_t  = pin_t::gpo_a7;
		using gpo_led4g_t  = pin_t::gpo_a8;
		using gpo_led4r_t  = pin_t::gpo_a9;
		using gpo_led6r_t  = pin_t::gpo_a10;
		using spi1_dcs_t   = pin_t::gpio_a15;
		using gpo_led2g_t  = pin_t::gpo_b0;
		using gpo_led2r_t  = pin_t::gpo_b1;
		using gpo_led3b_t  = pin_t::gpo_b2;
		using spi1_sck_t   = pin_t::spi1_sck_b3;
		using gpo_led6b_t  = pin_t::gpo_b4;
		using spi1_mosi_t  = pin_t::spi1_mosi_b5;
		using gpo_gate0_t  = pin_t::gpo_b6;
		using gpo_gate1_t  = pin_t::gpo_b7;
		using gpo_gate2_t  = pin_t::gpo_b8;
		using gpo_gate3_t  = pin_t::gpo_b9;
		using spi2_sck_bb  = pin_t::gpio_b10;
		using gpo_led3g_t  = pin_t::gpo_b11;
		using spi2_nss_bb  = pin_t::gpio_b12;
		using gpo_led3r_t  = pin_t::gpo_b13;
		using spi2_miso_bb = pin_t::gpio_b14;
		using gpo_led4b_t  = pin_t::gpo_b15;
		using gpo_led1b_t  = pin_t::gpo_f0;
		using gpo_led1g_t  = pin_t::gpo_f1;
		using gpo_led5b_t  = pin_t::gpo_c13;
		using gpo_led5g_t  = pin_t::gpo_c14;
		using gpo_led5r_t  = pin_t::gpo_c15;

		using led1_t = dev_led_rgb<gpo_led1r_t, gpo_led1g_t, gpo_led1b_t, 1>;
		using led2_t = dev_led_rgb<gpo_led2r_t, gpo_led2g_t, gpo_led2b_t, 1>;
		using led3_t = dev_led_rgb<gpo_led3r_t, gpo_led3g_t, gpo_led3b_t, 1>;
		using led4_t = dev_led_rgb<gpo_led4r_t, gpo_led4g_t, gpo_led4b_t, 1>;
		using led5_t = dev_led_rgb<gpo_led5r_t, gpo_led5g_t, gpo_led5b_t, 1>;
		using led6_t = dev_led_rgb<gpo_led6r_t, gpio_null, gpo_led6b_t, 1>;

		using rgb1_t = dev_led_rgb_pwm<led1_t, 8>;
		using rgb2_t = dev_led_rgb_pwm<led2_t, 8>;
		using rgb3_t = dev_led_rgb_pwm<led3_t, 8>;
		using rgb4_t = dev_led_rgb_pwm<led4_t, 8>;
		using rgb5_t = dev_led_rgb_pwm<led5_t, 8>;
		using rgb6_t = dev_led_rgb_pwm<led6_t, 8>;

		using spi_dac_t = per_f0_spi<mcu_f072, adr_f072::SPI1, spi1_mosi_t, gpio_null, spi1_sck_t, spi1_dcs_t, 1000000>;
		using dac_t		= dev_max5715<spi_dac_t>;
		using spi_sr_t	= per_spibb<tim2_t, gpio_null, spi2_miso_bb, spi2_sck_bb, spi2_nss_bb, 24, false, true>;
		using flash_save_t
			= per_f0_flash_sequence<mcu_f072::tim2_t, mcu_f072::flash_t, typename app_t::save_t, FLASH_SAVE_SIZE>;

		enum
		{
			ADC_LEN = 0,
			ADC_DIR,
			ADC_SPREAD,
			ADC_CENTER,
			ADC_FLAVOR,
			ADC_FORM,
			ADC_COUNT
		};

		struct adc_pins
		{
			static constexpr std::array<adc_pin_config, ADC_COUNT> pins = {{ADC_PIN(adc_length_t),
																			ADC_PIN(adc_dir_t),
																			ADC_PIN(adc_spread_t),
																			ADC_PIN(adc_center_t),
																			ADC_PIN(adc_flavor_t),
																			ADC_PIN(adc_form_t)}};
		};

		using adc_t						  = per_f0_adc<mcu_f072, adr_f072::ADC, adr_f072::ADC1, adc_pins, 3>;
		using vals_t					  = typename adc_t::values_t;
		static constexpr int32_t HOLD_CLK = (int32_t)(tim2_t::get_hz() * 2);

		uint32_t last_sr = 0;
		uint32_t this_sr = 0;
		uint32_t xor_sr	 = 0;
		uint32_t recv_sr = 0;

		rgb1_t							  rgb1;
		rgb2_t							  rgb2;
		rgb3_t							  rgb3;
		rgb4_t							  rgb4;
		rgb5_t							  rgb5;
		rgb6_t							  rgb6;
		[[no_unique_address]] gpo_gate0_t gate0_pin;
		[[no_unique_address]] gpo_gate1_t gate1_pin;
		[[no_unique_address]] gpo_gate2_t gate2_pin;
		[[no_unique_address]] gpo_gate3_t gate3_pin;
		spi_sr_t						  sr;
		vals_t							  vals;
		adc_t							  adc = {vals};
		dac_t							  dac;
		gamut_inp						  in;
		gamut_out						  out;
		app_t							  app;
		flash_save_t					  flash_save;
		typename app_t::save_t			  save_tmp;
		hui_filter_tac					  hold;
		usb_t							  usb;

		constexpr static std::array<uint16_t, 4> DAC_INIT_VALUES = {1, 1, 1, 1};

		constexpr static std::array<uint8_t, 3> TOGGLE_LEVELS = {0x00, 0x20, 0xFF};

		constexpr static hui_conf_adcx ADC_CONF = {
			.input_bits = 12,
			.flags		= (hui_adc_flag)(HUI_ADC_MEDIAN | HUI_ADC_LPF2 | HUI_ADC_FLIP),
		};

		hui_filter_adcx adc_filter[ADC_COUNT];

		constexpr static std::array<uint16_t gamut_inp::*, ADC_COUNT> ADC_FIELDS = {
			&gamut_inp::length,
			&gamut_inp::direction,
			&gamut_inp::spread,
			&gamut_inp::center,
			&gamut_inp::flavor_cv,
			&gamut_inp::form_cv,
		};

		constexpr static gamut_sr_pin TOGGLE_PINS[3][2] = {
			{GAMUT_SW1A, GAMUT_SW1B},
			{GAMUT_SW2A, GAMUT_SW2B},
			{GAMUT_SW3A, GAMUT_SW3B},
		};

		constexpr static numerus::color LEDS_OFF[6]	 = {numerus::color::black(),
														numerus::color::black(),
														numerus::color::black(),
														numerus::color::black(),
														numerus::color::black(),
														numerus::color::black()};
		constexpr static bool			GATES_OFF[4] = {};

		void set_leds(const numerus::color (&c)[6])
		{
			rgb1 = c[0];
			rgb2 = c[1];
			rgb3 = c[2];
			rgb4 = c[3];
			rgb5 = c[4];
			rgb6 = c[5];
		}

		static void set_gates(const bool (&g)[4])
		{
			gpo_gate0_t::set(g[0]);
			gpo_gate1_t::set(g[1]);
			gpo_gate2_t::set(g[2]);
			gpo_gate3_t::set(g[3]);
		}

		brd_gamut()
		{
			dac.ref_ext();

			dac.blk_send(DAC_INIT_VALUES);

			for(uint32_t i = 0; i < ADC_COUNT; i++)
			{
				adc_filter[i].setup(ADC_CONF);
			}

			tim2_t::delay_ms(100);
		}

		static constexpr uint32_t get_flag(gamut_sr_pin s) { return 1 << s; }

		static constexpr bool is_flag(gamut_sr_pin s, uint32_t v) { return (get_flag(s) & v) != 0; }

		constexpr bool get_gate(gamut_sr_pin s) const { return is_flag(s, this_sr); }

		constexpr int32_t get_trig(gamut_sr_pin s) const
		{
			if(is_flag(s, xor_sr))
			{
				return is_flag(s, this_sr) ? 1 : -1;
			}
			else
			{
				return 0;
			}
		}

		constexpr int32_t get_tog(gamut_sr_pin a, gamut_sr_pin b) const
		{ return hui_filter_tog3::tog3_encode(is_flag(a, this_sr), is_flag(b, this_sr)); }

		void irq_usb() { usb.irq(); }

		void tick()
		{
			usb.poll();
			dac.pol_check();
			rgb1();
			rgb2();
			rgb3();
			rgb4();
			rgb5();
			rgb6();
		}

		void read(gamut_inp& in)
		{
			for(uint32_t i = 0; i < ADC_COUNT; i++)
			{
				adc_filter[i]	  = vals.get_median(i);
				in.*ADC_FIELDS[i] = adc_filter[i]().template to_norm<uint16_t>();
			}

			read_sr(in);
		}

		[[gnu::noinline]] void read_sr(gamut_inp& in)
		{
			sr.blk_recv(2, (uint8_t*)&recv_sr);
			last_sr = this_sr;
			this_sr = recv_sr;
			xor_sr	= last_sr ^ this_sr;

			for(uint32_t i = 0; i < 3; i++)
			{
				in.toggle[i] = get_tog(TOGGLE_PINS[i][0], TOGGLE_PINS[i][1]);
			}

			for(uint32_t i = 0; i < 4; i++)
			{
				const gamut_sr_pin g = (gamut_sr_pin)(GAMUT_G0 + i);

				in.trigs[i] = get_trig(g);
				in.gates[i] = get_gate(g);
			}

			in.mom_trig	  = -get_trig(GAMUT_MOM);
			in.mom_gate	  = !get_gate(GAMUT_MOM);
			in.reset_trig = get_trig(GAMUT_RESET);
			in.reset_gate = get_gate(GAMUT_RESET);

			in.hold = hold(tim2_t::get_clk(), 0, 0, HOLD_CLK, in.mom_gate).held_reached(1);
			in.clk	= tim2_t::get_clk();
		}

		bool vegas()
		{
			read(in);
			read(in);
			read(in);

			const bool normal_mode = in.mom_gate == 0;

			constexpr static uint32_t steps = 256;

			for(uint32_t i = 0; i < steps; i++)
			{
				read(in);

				for(uint32_t n = 0; n < 4; n++)
				{
					out.pitch[n] = gamut_out::chromatic_to_dac(i / 8 + 5 * n);
					out.gate[n]	 = (i & (1 << n)) != 0;
					out.led[n]	 = numerus::color::rainbow12(7 * (i / 8 + 5 * n) % 12);
				}

				out.led[4] = numerus::color::rainbow12(i / 2);
				out.led[5] = numerus::color::rainbow12(i / 4);

				tim2_t::delay_ms_poll(16, [&]() {
					read(in);
					write(out);
					tick();
					return true;
				});
			}

			reinit(&out);

			set_leds(LEDS_OFF);
			set_gates(GATES_OFF);

			hold(tim2_t::get_clk(), 0, 0, HOLD_CLK, false);

			return normal_mode;
		}

		void test(const gamut_inp& in)
		{
			if(dac.pol_check())
			{
				dac_cache[0] = 1024 * 1 * 12;
				dac_cache[1] = 1024 * 2 * 12;
				dac_cache[2] = 1024 * 3 * 12;
				dac_cache[3] = 1024 * 4 * 12;
				dac.pol_send(dac_cache);
			}

			numerus::color colors[6] = {
				numerus::color::fracbow13(in.center),
				numerus::color::fracbow13(in.spread),
				numerus::color::fracbow13(in.length),
				numerus::color::fracbow13(in.direction),
				numerus::color(TOGGLE_LEVELS[in.toggle[2]], TOGGLE_LEVELS[in.toggle[1]], TOGGLE_LEVELS[in.toggle[0]]),
				numerus::color((uint8_t)(in.form_cv >> 8), 0, (uint8_t)(in.flavor_cv >> 8)),
			};

			bool gates[4] = {in.gates[0], in.gates[1], in.gates[2], in.gates[3]};

			if(in.reset_gate || in.mom_gate)
			{
				for(auto& c : colors)
				{
					c = numerus::color::white();
				}

				for(auto& g : gates)
				{
					g = true;
				}
			}

			set_leds(colors);
			set_gates(gates);
		}

		uint16_t dac_cache[4] = {0, 0, 0, 0};

		void write(const gamut_out& out)
		{
			if(dac.pol_check())
			{
				memcpy(dac_cache, out.pitch, sizeof(dac_cache));
				dac.pol_send(dac_cache);
			}

			set_leds(out.led);
			set_gates(out.gate);
		}

		void main()
		{
			flash_save.init(FLASH_SAVE, app.save);

			usb.init();

			if(vegas())
			{
				read(in);
				app.init(in, out);

				for(;;)
				{
					tick();
					read(in);
					tick();
					if(in.has_rise())
					{
						tim2_t::delay_us(222);

						gamut_inp late = in;
						read_sr(late);
						in.merge_late(late);
					}
					app.step(in, out);
					tick();
					write(out);
					tick();
					flash_save.pol_save(&app.save, &save_tmp, tim2_t::ms_to_clk(2000));
				}
			}
			else
			{
				for(;;)
				{
					tick();
					read(in);
					tick();
					test(in);
					tick();
				}
			}
		}
	};
} // namespace lac