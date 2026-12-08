/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

#include "../bug/eabi.h"
#include <bug/compiler.h>
#include "constants.h"

namespace numerus
{
	struct libm
	{

		static constexpr float TWO_OVER_PI = 0.6366197723675813f;
		static constexpr float PI2_A	   = 1.5703125f;
		static constexpr float PI2_B	   = 4.8351287841796875e-04f;
		static constexpr float PI2_C	   = 3.13855707645416259765e-07f;

		static constexpr float c1 = -1.66666666e-01f;
		static constexpr float c2 = 8.33307858e-03f;
		static constexpr float c3 = -1.98106907e-04f;
		static constexpr float c4 = 2.60831598e-06f;

		static constexpr float cc1 = -5.00000000e-01f;
		static constexpr float cc2 = 4.16666667e-02f;
		static constexpr float cc3 = -1.38888889e-03f;
		static constexpr float cc4 = 2.48015873e-05f;

		static constexpr void sincos_reduce(float x, int& q, float& r)
		{
			const auto qf  = x * TWO_OVER_PI;
			q			   = (int)(qf >= 0.0f ? (qf + 0.5f) : (qf - 0.5f));
			const float fq = (float)q;
			r			   = x;
			r			   = r - fq * PI2_A;
			r			   = r - fq * PI2_B;
			r			   = r - fq * PI2_C;
		}

		static constexpr void sincos_eval(int q, float r, float& sv, float& cv)
		{
			const auto r2 = r * r;
			const auto r4 = r2 * r2;

			const auto se01 = c1 + c2 * r2;
			const auto se23 = c3 + c4 * r2;
			const auto sp	= se01 + r4 * se23;
			const auto s	= r + r * r2 * sp;

			const auto ce01 = cc1 + cc2 * r2;
			const auto ce23 = cc3 + cc4 * r2;
			const auto cp	= ce01 + r4 * ce23;
			const auto c	= 1.0f + r2 * cp;

			const int qm4 = q & 3;
			if(qm4 == 0)
			{
				sv = s;
				cv = c;
			}
			else if(qm4 == 1)
			{
				sv = c;
				cv = -s;
			}
			else if(qm4 == 2)
			{
				sv = -s;
				cv = -c;
			}
			else
			{
				sv = -c;
				cv = s;
			}
		}

		struct sincos_t
		{
			float s;
			float c;
		};

		static constexpr sincos_t sincos(float x)
		{
			int	  q = 0;
			float r = 0.0f;
			sincos_reduce(x, q, r);
			float sv = 0.0f, cv = 0.0f;
			sincos_eval(q, r, sv, cv);
			return {sv, cv};
		}

		static constexpr float sin(float x) { return sincos(x).s; }

		static constexpr float cos(float x) { return sincos(x).c; }

		static constexpr float tan(float x)
		{
			bug_assert(x < half_pi_s && x > -half_pi_s);
			const auto sc = sincos(x);
			return sc.s / sc.c;
		}

		static constexpr float sh1 = 1.66666666666666666667e-01f;
		static constexpr float sh2 = 8.33333333333333333333e-03f;
		static constexpr float sh3 = 1.98412698412698412698e-04f;
		static constexpr float sh4 = 2.75573192239858906526e-06f;
		static constexpr float sh5 = 2.50521083854417187751e-08f;

		static constexpr float sinh(float x)
		{
			const auto sign = x < 0.0f ? -1.0f : 1.0f;
			const auto ax	= x < 0.0f ? -x : x;

			if(ax > 1.0f)
			{
				if(ax > 88.0f)
				{
					return sign * 3.4028235e38f;
				}

				const auto exp_ax = exp(ax);

				if(ax > 5.0f)
				{
					return sign * exp_ax * 0.5f;
				}

				const auto exp_neg = 1.0f / exp_ax;
				return sign * (exp_ax - exp_neg) * 0.5f;
			}

			const auto x2 = ax * ax;
			auto	   p  = sh5;
			p			  = sh4 + x2 * p;
			p			  = sh3 + x2 * p;
			p			  = sh2 + x2 * p;
			p			  = sh1 + x2 * p;

			return sign * ax * (1.0f + x2 * p);
		}

		static constexpr float ex1 = 1.00000000000000000000e+00f;
		static constexpr float ex2 = 5.00000000000000000000e-01f;
		static constexpr float ex3 = 1.66666666666666666667e-01f;
		static constexpr float ex4 = 4.16666666666666666667e-02f;
		static constexpr float ex5 = 8.33333333333333333333e-03f;
		static constexpr float ex6 = 1.38888888888888888889e-03f;
		static constexpr float ex7 = 1.98412698412698412698e-04f;
		static constexpr float ex8 = 2.48015873015873015873e-05f;

		static constexpr float exp_poly(float r)
		{
			const auto r2  = r * r;
			const auto r4  = r2 * r2;
			const auto p01 = 1.0f + ex1 * r;
			const auto p23 = ex2 + ex3 * r;
			const auto p45 = ex4 + ex5 * r;
			const auto p67 = ex6 + ex7 * r;
			return (p01 + r2 * p23) + r4 * (p45 + r2 * p67);
		}

		static constexpr float exp(float x)
		{
			if(x > 88.0f)
			{
				return 3.4028235e38f;
			}
			if(x < -87.0f)
			{
				return 0.0f;
			}

			constexpr float INV_LN2 = inv_ln2_s;
			const auto		n		= (int)(x * INV_LN2 + (x >= 0.0f ? 0.5f : -0.5f));

			const auto scale = bug::bit_cast<float>((uint32_t)(127 + n) << 23);

			if(bug_is_constant_evaluated())
			{
				constexpr float LN2_HI = 6.93145752e-01f;
				constexpr float LN2_LO = 1.42860677e-06f;
				const auto		r	   = (x - (float)n * LN2_HI) - (float)n * LN2_LO;
				return exp_poly(r) * scale;
			}

			constexpr double LN2_D = ln2_d;
			const double	 r	   = (double)x - (double)n * LN2_D;
			const double	 r2	   = r * r;
			const double	 r4	   = r2 * r2;
			const double	 p01   = (double)1 + r;
			const double	 p23   = (double)1 / 2 + r / 6;
			const double	 p45   = (double)1 / 24 + r / 120;
			const double	 p67   = (double)1 / 720 + r / 5040;
			return (float)(((p01 + r2 * p23) + r4 * (p45 + r2 * p67)) * (double)scale);
		}

		static constexpr float cosh(float x)
		{
			const auto ax = x < 0.0f ? -x : x;

			if(ax > 1.0f)
			{
				if(ax > 88.0f)
				{
					return 3.4028235e38f;
				}

				const auto exp_ax = exp(ax);

				if(ax > 5.0f)
				{
					return exp_ax * 0.5f;
				}

				const auto exp_neg = 1.0f / exp_ax;
				return (exp_ax + exp_neg) * 0.5f;
			}

			const auto x2 = ax * ax;
			auto	   p  = ex8;
			p			  = ex6 + x2 * p;
			p			  = ex4 + x2 * p;
			p			  = ex2 + x2 * p;

			return 1.0f + x2 * p;
		}

		static constexpr float sqrt(float x)
		{
			if(x <= 0.0f)
			{
				return 0.0f;
			}

			auto bits = bug::bit_cast<uint32_t>(x);
			bits	  = (bits >> 1) + 0x1FBD1DF5u;
			auto r	  = bug::bit_cast<float>(bits);

			r = 0.5f * (r + x / r);
			r = 0.5f * (r + x / r);
			r = 0.5f * (r + x / r);

			return r;
		}

		static constexpr float log2(float x)
		{
			if(x <= 0.0f)
			{
				return 0.0f;
			}

			const auto bits = bug::bit_cast<uint32_t>(x);
			const auto e	= (int)((bits >> 23) & 0xFFu) - 127;
			const auto m_b	= (bits & 0x7FFFFFu) | 0x3F800000u;
			const auto m	= bug::bit_cast<float>(m_b);

			const auto u	 = (m - 1.0f) / (m + 1.0f);
			const auto u2	 = u * u;
			const auto u4	 = u2 * u2;
			const auto e01	 = 1.0f + (1.0f / 3.0f) * u2;
			const auto e23	 = (1.0f / 5.0f) + (1.0f / 7.0f) * u2;
			const auto e45	 = (1.0f / 9.0f) + (1.0f / 11.0f) * u2;
			const auto p	 = e01 + u4 * (e23 + u4 * (e45 + u4 * (1.0f / 13.0f)));
			const auto log_m = 2.0f * u * p;

			constexpr float INV_LN2 = inv_ln2_s;
			return (float)e + log_m * INV_LN2;
		}

		static constexpr float log(float x)
		{
			constexpr float LN2 = ln2_s;
			return log2(x) * LN2;
		}

		static constexpr float pow(float base, float exponent)
		{
			bug_assert(base >= 0.0f);
			if(base <= 0.0f)
			{
				return 0.0f;
			}

			const auto y = exponent * log2(base);

			if(y > 127.0f)
			{
				return 3.4028235e38f;
			}
			if(y < -126.0f)
			{
				return 0.0f;
			}

			constexpr float LN2 = ln2_s;
			const auto		n	= (int)(y + (y >= 0.0f ? 0.5f : -0.5f));
			const auto		r	= (y - (float)n) * LN2;

			const auto exp_r = exp_poly(r);

			const auto scale = bug::bit_cast<float>((uint32_t)(127 + n) << 23);
			return exp_r * scale;
		}

		static constexpr float tanh(float x)
		{
			const auto sign = x < 0.0f ? -1.0f : 1.0f;
			const auto ax	= x < 0.0f ? -x : x;

			if(ax > 9.0f)
			{
				return sign;
			}

			if(ax < 3.0f)
			{
				const auto x2 = ax * ax;
				return sign * ax * (27.0f + x2) / (27.0f + 9.0f * x2);
			}

			const auto e2 = exp(2.0f * ax);
			return sign * (1.0f - 2.0f / (e2 + 1.0f));
		}

		static constexpr float at3	= -0.333331018686294555664062f;
		static constexpr float at5	= 0.199926957488059997558594f;
		static constexpr float at7	= -0.142027363181114196777344f;
		static constexpr float at9	= 0.106347933411598205566406f;
		static constexpr float at11 = -0.0748900920152664184570312f;
		static constexpr float at13 = 0.0425049886107444763183594f;
		static constexpr float at15 = -0.0159569028764963150024414f;
		static constexpr float at17 = 0.00282363896258175373077393f;

		static constexpr float atan(float x)
		{
			const bool	swap = (x > 1.0f) || (x < -1.0f);
			const float y	 = swap ? 1.0f / x : x;
			const float xx	 = y * y;
			float		u	 = at17;
			u				 = u * xx + at15;
			u				 = u * xx + at13;
			u				 = u * xx + at11;
			u				 = u * xx + at9;
			u				 = u * xx + at7;
			u				 = u * xx + at5;
			u				 = u * xx + at3;
			const float z	 = y + y * xx * u;
			return swap ? (x > 0.0f ? half_pi_s : -half_pi_s) - z : z;
		}

		static constexpr float atan2(float y, float x)
		{
			if(x == 0.0f)
			{
				if(y > 0.0f)
				{
					return half_pi_s;
				}
				if(y < 0.0f)
				{
					return -half_pi_s;
				}
				return 0.0f;
			}
			const float a = atan(y / x);
			return x > 0.0f ? a : (y >= 0.0f ? a + pi_s : a - pi_s);
		}

		static constexpr float as3	= 1.6666752422e-1f;
		static constexpr float as5	= 7.4953002686e-2f;
		static constexpr float as7	= 4.5470025998e-2f;
		static constexpr float as9	= 2.4181311049e-2f;
		static constexpr float as11 = 4.2163199048e-2f;

		static constexpr float asin(float x)
		{
			if(x >= 1.0f)
			{
				return half_pi_s;
			}
			if(x <= -1.0f)
			{
				return -half_pi_s;
			}
			const float ax	  = x < 0.0f ? -x : x;
			const bool	outer = ax > 0.5f;
			const float z	  = outer ? 0.5f * (1.0f - ax) : ax * ax;
			const float y	  = outer ? sqrt(z) : ax;
			float		u	  = as11;
			u				  = u * z + as9;
			u				  = u * z + as7;
			u				  = u * z + as5;
			u				  = u * z + as3;
			const float r	  = y + y * z * u;
			const float a	  = outer ? half_pi_s - 2.0f * r : r;
			return x < 0.0f ? -a : a;
		}

		static constexpr float cbrt(float x)
		{
			if(x == 0.0f)
			{
				return 0.0f;
			}
			const float sign = x < 0.0f ? -1.0f : 1.0f;
			const float ax	 = x < 0.0f ? -x : x;
			auto		bits = bug::bit_cast<uint32_t>(ax);
			bits			 = bits / 3u + 0x2A51B000u;
			auto r			 = bug::bit_cast<float>(bits);
			r				 = (2.0f * r + ax / (r * r)) / 3.0f;
			r				 = (2.0f * r + ax / (r * r)) / 3.0f;
			r				 = (2.0f * r + ax / (r * r)) / 3.0f;
			return sign * r;
		}

		static constexpr float i0(float x)
		{
			const float halfx = x * 0.5f;
			float		sum	  = 1.0f;
			float		t	  = 1.0f;
			for(int k = 1; k <= 35; ++k)
			{
				const float r = halfx / (float)k;
				t *= r * r;
				if(sum + t == sum)
				{
					break;
				}
				sum += t;
			}
			return sum;
		}
	};
} // namespace numerus