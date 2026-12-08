/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "hui_q24.h"
#include <array>
#include <stdint.h>
#include <utl/bug.h>

namespace lac
{
	enum hui_adc_flag : uint8_t
	{
		HUI_ADC_RAW	   = 0x001,
		HUI_ADC_MEDIAN = 0x002,
		HUI_ADC_LPF0   = 0x004,
		HUI_ADC_LPF1   = 0x008,
		HUI_ADC_LPF2   = 0x010,
		HUI_ADC_BP	   = 0x020,
		HUI_ADC_FLIP   = 0x040,
	};

	struct hui_conf_adcx
	{
		int8_t		 input_bits;
		hui_adc_flag flags;
		uint16_t	 lo_dz		= 0;
		uint16_t	 hi_dz		= 0;
		uint16_t	 c_dz		= 0;
		uint16_t	 hyst_count = 0;

		constexpr bool is(hui_adc_flag f) const { return (flags & f) != 0; }
	};

	template <uint32_t count>
	using hui_array_adcx = std::array<hui_conf_adcx, count>;

	struct hui_value_adcx
	{
		hui_q24 value;
		hui_q24 last_value;
		int32_t step   = 0;
		bool	change = false;

		constexpr void operator=(hui_q24 v)
		{
			change	   = value != v;
			last_value = value;
			value	   = v;
		}

		constexpr int32_t raw() const { return value.v; }
		constexpr int32_t motion_raw() const { return (value - last_value).v; }
		constexpr bool	  changed() const { return change; }

		template <typename T>
		constexpr T to_norm() const
		{ return value.template to_norm_clamp<T>(); }

		constexpr int32_t raw16() const { return value.to_q16(); }
	};

	struct hui_filter_adcx
	{
		static constexpr hui_q24 dz_scale(hui_q24 zone) { return (hui_q24::ONE() - zone - hui_q24::EPS()).inv().abs(); }

		static constexpr hui_q24 dzbp(hui_q24 x, hui_q24 zone, hui_q24 scale)
		{
			const hui_q24 a = x.abs();

			if(a > zone)
			{
				return (x.sign() * (a - zone) * scale).clamp_bp();
			}
			else
			{
				return hui_q24::ZERO();
			}
		}

		static constexpr hui_q24 dzbp(hui_q24 x, hui_q24 zone) { return dzbp(x, zone, dz_scale(zone)); }

		static constexpr hui_q24 dzup(hui_q24 x, hui_q24 zone, hui_q24 scale) { return dzbp(x.up2bp(), zone, scale).bp2up(); }

		static constexpr hui_q24 dzup(hui_q24 x, hui_q24 zone) { return dzup(x, zone, dz_scale(zone)); }

		static constexpr hui_q24 median3(hui_q24 a, hui_q24 b, hui_q24 c)
		{ return (b < a) ? (b < c) ? (c < a) ? c : a : b : (a < c) ? (c < b) ? c : b : a; }

		constexpr static hui_q24 zero = hui_q24::ZERO();
		constexpr static hui_q24 one  = hui_q24::ONE();
		constexpr static hui_q24 eps  = hui_q24::EPS();

		hui_adc_flag flags;

		hui_q24 lo_dz;
		hui_q24 lo_idz;
		hui_q24 hi_dz;
		hui_q24 c_dz;
		hui_q24 c_dz_scale;

		uint32_t adc_bits;
		uint32_t adc_one;
		uint32_t adc_mask;
		hui_q24	 adc_scale;

		hui_q24 history[3];
		hui_q24 lpf;

		hui_q24 hyst_step;
		int32_t hyst_count = 0;

		hui_q24 raw_value;

		hui_value_adcx value;

		constexpr bool is(hui_adc_flag f) const { return (flags & f) != 0; }

		constexpr void setup(const hui_conf_adcx& conf)
		{
			lac_assert(conf.input_bits);
			flags = conf.flags;

			adc_bits  = conf.input_bits;
			adc_one	  = (1 << conf.input_bits);
			adc_mask  = adc_one - 1;
			adc_scale = hui_q24::FRACTION(adc_one, adc_mask);

			if(conf.lo_dz)
			{
				lo_dz  = hui_q24::NTH(conf.lo_dz);
				lo_idz = (hui_q24::ONE() - lo_dz).inv();
			}

			if(conf.hi_dz)
			{
				hi_dz = (hui_q24::ONE() - hui_q24::NTH(conf.hi_dz)).inv();
			}

			if(conf.c_dz)
			{
				c_dz	   = hui_q24::NTH(conf.c_dz);
				c_dz_scale = dz_scale(c_dz);
			}

			if(conf.hyst_count)
			{
				hyst_count = conf.hyst_count;
				hyst_step  = hui_q24::NTH(hyst_count);
			}
		}

		constexpr hui_value_adcx operator=(uint32_t raw_adc)
		{
			lac_assert((raw_adc & (~adc_mask)) == 0);

			hui_q24 value = hui_q24::from_fix(adc_bits, raw_adc);

			raw_value = value;

			value = (value * adc_scale).clamp_up();

			if(is(HUI_ADC_MEDIAN))
			{
				history[0] = history[1];
				history[1] = history[2];
				history[2] = value;
				value	   = median3(history[0], history[1], history[2]);
			}

			value = value.clamp_up();

			if(is(HUI_ADC_LPF2))
			{
				value = lpf = hui_q24::NTH(8).lerp(lpf, value);
			}
			else if(is(HUI_ADC_LPF1))
			{
				value = lpf = hui_q24::NTH(32).lerp(lpf, value);
			}
			else if(is(HUI_ADC_LPF0))
			{
				value = lpf = hui_q24::NTH(128).lerp(lpf, value);
			}

			if(lo_dz != zero)
			{
				value = ((value - lo_dz) * lo_idz).clamp_up();
			}

			if(hi_dz != zero)
			{
				value = (value * hi_dz).clamp_up();
			}

			if(is(HUI_ADC_FLIP))
			{
				value = value.flip();
			}

			value = value.clamp_up();

			if(is(HUI_ADC_BP))
			{
				value = value.up2bp();
			}

			if(hyst_count)
			{
				hui_q24 thresh = hyst_step / 4;

				if(value.abs() < thresh && this->value.value != zero)
				{
					this->value = zero;
				}
				else if((value - one).abs() < thresh && this->value.value != one)
				{
					this->value = one;
				}
				else if((value - this->value.value).abs() > thresh)
				{
					this->value = value;
				}
				else
				{
					this->value.change = false;
				}

				this->value.step = (int32_t)(((int64_t)this->value.value.min(one - eps).v * hyst_count) >> hui_q24::FRAC_BITS);
			}
			else
			{
				this->value = value;
			}

			if(c_dz != zero)
			{
				this->value = dzup(this->value.value, c_dz, c_dz_scale);
			}

			return this->value;
		}

		constexpr const hui_value_adcx& operator()() const { return value; }
	};

} // namespace lac
