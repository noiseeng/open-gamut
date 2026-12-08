/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstdint>
#include <utl/bits.h>
#include <utl/bug.h>

#include "per_f0_dma.h"
#include "reg_f0_adc.h"
#include "reg_f0_dma.h"
#include <mcu/arm/reg_v6m_nvic.h>

namespace lac
{
	template <uint32_t channel_count, uint32_t oversample_count, typename _value_t>
	struct per_f0_values
	{
		const static uint32_t CHANNEL_COUNT	   = channel_count;
		const static uint32_t OVERSAMPLE_COUNT = oversample_count;
		const static uint32_t VALUE_COUNT	   = OVERSAMPLE_COUNT * channel_count;

		using value_t = _value_t;

		std::array<value_t, VALUE_COUNT> values = {{}};

		constexpr void clear()
		{
			for(auto &v : values)
			{
				v = 0;
			}
		}

		constexpr uint32_t get_value(uint32_t c) const
		{
			uint32_t sum = 0;

			for(uint32_t i = 0; i < OVERSAMPLE_COUNT; i++)
			{
				sum += values[c + i * CHANNEL_COUNT];
			}

			return sum;
		}

		constexpr uint32_t get_median(uint32_t idx) const
		{
			lac_assert(OVERSAMPLE_COUNT == 3);

			const value_t a = values[idx + 0 * CHANNEL_COUNT];
			const value_t b = values[idx + 1 * CHANNEL_COUNT];
			const value_t c = values[idx + 2 * CHANNEL_COUNT];
			return (b < a) ? (b < c) ? (c < a) ? c : a : b : (a < c) ? (c < b) ? c : b : a;
		}

		constexpr uint16_t get_median16(uint32_t idx) const
		{
			lac_assert(OVERSAMPLE_COUNT == 3);
			return (uint16_t)(get_median(idx) << 4);
		}
	};

	template <typename mcu_t,
			  uint32_t common_base,
			  uint32_t base,
			  typename channel_spec,
			  uint32_t oversample_count,
			  bool	   isr		   = false,
			  uint32_t sample_rate = reg_f0_adc::SMPR_SMP::MSK>
	struct per_f0_adc
	{
		const static uint32_t CHANNEL_COUNT = channel_spec::pins.size();

		using values_t = per_f0_values<CHANNEL_COUNT, oversample_count, uint16_t>;

		using dma_t = per_f0_dma<mcu_t,
								 mcu_t::DMA1,
								 F0_DMA_CHAN_1,
								 F0_DMA_PRIORITY_VERY_HIGH,
								 uint16_t,
								 uint16_t,
								 reg_f0_dma_channel::DMA_P2M>;

		values_t *values;

		static reg_f0_adc *reg() { return (reg_f0_adc *)base; }

		static reg_f0_adc_common *com() { return (reg_f0_adc_common *)common_base; }

		static void init_channel(uint32_t ch)
		{
			auto *adc = reg();

			lac_assert(!(adc->CR & reg_f0_adc::CR_ADSTART::BIT));

			bits::reg_set(adc->CHSELR, 1 << ch);

			bits::reg_clrset(adc->SMPR, reg_f0_adc::SMPR_SMP::MSK, 1);
		}

		per_f0_adc() {}

		per_f0_adc(values_t &data) { init(&data); }

		void init(values_t *data)
		{
			mcu_t::template enable_clock<base>();

			auto *adc = reg();

			lac_assert(!adc->is_enabled());

			adc->calibrate();
			adc->configure();

			for(const auto &pin : channel_spec::pins)
			{
				pin.init();
				init_channel(pin.adc);
			}

			bits::reg_clrset(adc->SMPR, reg_f0_adc::SMPR_SMP::MSK, sample_rate);

			if(isr)
			{
				adc->enable_irq(reg_f0_adc::IER_EOSEQIE::BIT);
			}

			adc->enable();

			if(data)
			{
				values = data;

				values->clear();

				dma_t::start(&adc->DR, values->values.data(), values_t::VALUE_COUNT);

				adc->enable_dma();
			}

			adc->start();
		}

		void enable_irq() { mcu_t::get_nvic()->enable_irq(mcu_t::irq_t::IRQ_ADC1); }

		void clear_irq() { reg()->clear_irq(); }
	};
} // namespace lac
