/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once
#include <cstdint>

#include <utl/bitfield.h>
#include <utl/bitflag.h>
#include <utl/bits.h>

namespace lac
{
	struct reg_f0_adc
	{
		volatile uint32_t ISR;
		volatile uint32_t IER;
		volatile uint32_t CR;
		volatile uint32_t CFGR1;
		volatile uint32_t CFGR2;
		volatile uint32_t SMPR;
		volatile uint32_t RESERVED1;
		volatile uint32_t RESERVED2;
		volatile uint32_t TR;
		volatile uint32_t RESERVED3;
		volatile uint32_t CHSELR;
		volatile uint32_t RESERVED4[5];
		volatile uint32_t DR;

		using ISR_AWD	= bitflag<7>;
		using ISR_OVR	= bitflag<4>;
		using ISR_EOSEQ = bitflag<3>;
		using ISR_EOC	= bitflag<2>;
		using ISR_EOSMP = bitflag<1>;
		using ISR_ADRDY = bitflag<0>;

		using IER_AWDIE	  = bitflag<7>;
		using IER_OVRIE	  = bitflag<4>;
		using IER_EOSEQIE = bitflag<3>;
		using IER_EOCIE	  = bitflag<2>;
		using IER_EOSMPIE = bitflag<1>;
		using IER_ADRDYIE = bitflag<0>;

		using CR_ADCAL	 = bitflag<31>;
		using CR_ADSTP	 = bitflag<4>;
		using CR_ADSTART = bitflag<2>;
		using CR_ADDIS	 = bitflag<1>;
		using CR_ADEN	 = bitflag<0>;

		using CFGR1_AWDCH	= bitfield<26, 5>;
		using CFGR1_AWDEN	= bitflag<23>;
		using CFGR1_AWDSGL	= bitflag<22>;
		using CFGR1_DISCEN	= bitflag<16>;
		using CFGR1_AUTOFF	= bitflag<15>;
		using CFGR1_WAIT	= bitflag<14>;
		using CFGR1_CONT	= bitflag<13>;
		using CFGR1_OVRMOD	= bitflag<12>;
		using CFGR1_EXTEN	= bitfield<10, 2>;
		using CFGR1_EXTSEL	= bitfield<6, 3>;
		using CFGR1_ALIGN	= bitflag<5>;
		using CFGR1_RES		= bitfield<3, 2>;
		using CFGR1_SCANDIR = bitflag<2>;
		using CFGR1_DMACFG	= bitflag<1>;
		using CFGR1_DMAEN	= bitflag<0>;

		using CFGR2_CKMODE = bitfield<30, 2>;

		using SMPR_SMP = bitfield<0, 3>;

		using TR_HT = bitfield<16, 12>;
		using TR_LT = bitfield<0, 12>;

		void set_chslr(int idx) { bits::reg_set(CHSELR, 1 << idx); }
		void clr_chslr(int idx) { bits::reg_clr(CHSELR, 1 << idx); }

		using DR_DATA = bitfield<0, 16>;

		void calibrate()
		{
			bits::reg_set(CR, CR_ADCAL::BIT);

			while(CR & CR_ADCAL::BIT)
				;
		}

		void configure()
		{
			CFGR1_CONT::set(CFGR1);
			CFGR1_OVRMOD::set(CFGR1);
			CFGR1_DMACFG::set(CFGR1);
			CFGR1_SCANDIR::set(CFGR1);
			CFGR2_CKMODE::set(CFGR2, 0);
		}

		void enable()
		{
			bits::reg_set(CR, CR_ADEN::BIT);

			while(!(ISR & ISR_ADRDY::BIT))
				;
		}

		bool is_enabled() { return (bits::reg_get(CR, CR_ADEN::BIT) != 0); }

		void enable_dma() { bits::reg_set(CFGR1, CFGR1_DMAEN::BIT); }

		const static uint32_t ALL_IRQ = reg_f0_adc::IER_EOCIE::BIT | reg_f0_adc::IER_EOSEQIE::BIT | reg_f0_adc::IER_OVRIE::BIT;

		void enable_irq(uint32_t flags = ALL_IRQ) { IER = flags; }

		void clear_irq(uint32_t flags = ALL_IRQ) { ISR = flags; }

		void start() { bits::reg_set(CR, CR_ADSTART::BIT); }

		uint32_t get_sampling_period_us(uint32_t smp)
		{
			const static uint32_t smp_periods[8] = {1, 1, 2, 3, 4, 5, 6, 18};
			return smp_periods[smp];
		}

		uint32_t get_sampling_period_us()
		{
			uint32_t smp = SMPR_SMP::get(SMPR);
			return get_sampling_period_us(smp);
		}
	};

	struct reg_f0_adc_common
	{
		volatile uint32_t CCR;

		using CCR_VBATEN = bitflag<24>;
		using CCR_TSEN	 = bitflag<23>;
		using CCR_VREFEN = bitflag<22>;
	};
} // namespace lac