/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <type_traits>
#include <utility>

#include "../bug/eabi.h"
#include <bug/compiler.h>
#include "formula.h"
#include "pair.h"
#include "quad.h"

namespace numerus
{

	template <typename derived_t>
	struct number_ops
	{
		constexpr const derived_t& self() const { return static_cast<const derived_t&>(*this); }

		constexpr bool is_gz() const { return self() > derived_t::ZERO(); }

		constexpr bool is_lz() const { return self() < derived_t::ZERO(); }

		constexpr bool is_gez() const { return self() >= derived_t::ZERO(); }

		constexpr bool is_lez() const { return self() <= derived_t::ZERO(); }

		constexpr bool is_go() const { return self() > derived_t::ONE(); }

		constexpr bool is_lo() const { return self() < derived_t::ONE(); }

		constexpr bool is_geo() const { return self() >= derived_t::ONE(); }

		constexpr bool is_leo() const { return self() <= derived_t::ONE(); }

		constexpr bool is_up() const { return is_gez() && is_leo(); }

		constexpr bool is_bp() const { return self() >= -derived_t::ONE() && is_leo(); }

		constexpr bool is_pi() const { return is_gez() && self() <= derived_t::PI(); }

		constexpr bool is_nonzero() const { return !self().is_zero(); }

		constexpr bool is_positive() const { return self() > derived_t::ZERO(); }

		constexpr bool is_negative() const { return self() < derived_t::ZERO(); }

		bug_no_inline void wrap_assert_fail() const { bug_assert(false); }

		constexpr void check(bool ok) const
		{
			if constexpr(!bug::is_build_ship())
			{
				if(!ok)
				{
					wrap_assert_fail();
				}
			}
		}

		constexpr derived_t assert_finite() const
		{
			check(self().is_finite());
			return self();
		}

		constexpr void assert_positive() const { check(is_positive()); }

		constexpr void assert_pi() const { check(is_pi()); }

		constexpr void assert_nonzero() const { check(is_nonzero()); }

		constexpr void assert_up() const { check(is_up()); }

		constexpr void assert_bp() const { check(is_bp()); }

		constexpr derived_t slice(int32_t zero_n, int32_t one_n, int32_t slices) const
		{ return form_slice(self(), zero_n, one_n, slices); }

		constexpr derived_t slice(int32_t n, int32_t s) const { return form_slice(self(), n, s); }

		constexpr derived_t f1() const { return slice(0, 5); }

		constexpr derived_t f2() const { return slice(1, 5); }

		constexpr derived_t f3() const { return slice(2, 5); }

		constexpr derived_t f4() const { return slice(3, 5); }

		constexpr derived_t f5() const { return slice(4, 5); }

		constexpr derived_t h1() const { return slice(0, 2); }

		constexpr derived_t h2() const { return slice(1, 2); }

		constexpr derived_t q1() const { return slice(0, 4); }

		constexpr derived_t q2() const { return slice(1, 4); }

		constexpr derived_t q3() const { return slice(2, 4); }

		constexpr derived_t q4() const { return slice(3, 4); }

		constexpr derived_t q123() const { return slice(0, 3, 4); }

		constexpr derived_t s1() const { return slice(0, 6); }

		constexpr derived_t s2() const { return slice(1, 6); }

		constexpr derived_t s3() const { return slice(2, 6); }

		constexpr derived_t s4() const { return slice(3, 6); }

		constexpr derived_t s5() const { return slice(4, 6); }

		constexpr derived_t s6() const { return slice(5, 6); }

		constexpr derived_t t1() const { return slice(0, 3); }

		constexpr derived_t t2() const { return slice(1, 3); }

		constexpr derived_t t3() const { return slice(2, 3); }

		constexpr derived_t t12() const { return slice(0, 2, 3); }

		constexpr derived_t t23() const { return slice(1, 2, 3); }

		constexpr derived_t ipow1() const { return self(); }

		constexpr derived_t ipow2() const { return self().sqr(); }

		constexpr derived_t ipow3() const { return self().cube(); }

		constexpr derived_t ipow4() const { return ipow2() * ipow2(); }

		constexpr derived_t ipow5() const { return ipow3() * ipow2(); }

		constexpr derived_t ipow6() const { return ipow3() * ipow3(); }

		constexpr derived_t ipow7() const { return ipow3() * ipow4(); }

		constexpr derived_t ncosbp() const { return form_ncosbp(self()); }

		constexpr derived_t ncosup() const { return form_ncosup(self()); }

		constexpr derived_t nsinbp() const { return form_nsinbp(self().ufrac()); }

		constexpr derived_t nsinup() const { return form_nsinup(self().ufrac()); }

		constexpr derived_t upnsinup() const { return self().ufrac().nsinup(); }

		constexpr derived_t upnsinbp() const { return self().ufrac().nsinbp(); }

		constexpr derived_t bpnsinup() const { return (self() / 2).ufrac().nsinup(); }

		constexpr derived_t bpnsinbp() const { return (self() / 2).ufrac().nsinbp(); }

		constexpr derived_t upncosup() const { return self().ufrac().ncosup(); }

		constexpr derived_t upncosbp() const { return self().ufrac().ncosbp(); }

		constexpr derived_t bpncosup() const { return (self() / 2).ufrac().ncosup(); }

		constexpr derived_t bpncosbp() const { return (self() / 2).ufrac().ncosbp(); }

		constexpr derived_t upsawup() const { return self().ufrac(); }

		constexpr derived_t upsawbp() const { return self().upsawup().up2bp(); }

		constexpr derived_t bpsawup() const { return self().bp2up().upsawup(); }

		constexpr derived_t bpsawbp() const { return self().bp2up().upsawup().up2bp(); }

		constexpr derived_t uptriup() const
		{
			return derived_t::ONE()
				   - ((self().ufrac() + derived_t::NTH(4)).ufrac() - derived_t::NTH(2)).abs() * 2;
		}

		constexpr derived_t uptribp() const { return self().uptriup().up2bp(); }

		constexpr derived_t bptriup() const { return self().bp2up().uptriup(); }

		constexpr derived_t bptribp() const { return -self().bp2up().uptriup().up2bp(); }

		constexpr derived_t upsqrup() const
		{ return self().ufrac() < derived_t::NTH(2) ? derived_t::ONE() : derived_t::ZERO(); }

		constexpr derived_t upsqrbp() const
		{ return self().ufrac() < derived_t::NTH(2) ? derived_t::ONE() : -derived_t::ONE(); }

		constexpr derived_t bpsqrup() const { return (self() / 2).upsqrup(); }

		constexpr derived_t bpsqrbp() const { return (self() / 2).upsqrbp(); }

		constexpr derived_t nexp() const { return form_nexp(self()); }

		constexpr derived_t twooct() const { return form_twooct(self()); }

		constexpr derived_t oneoct() const { return form_oneoct(self()); }

		constexpr derived_t soft_clip() const
		{
			const derived_t x  = self().clamp(-derived_t::TWO(), derived_t::TWO());
			const derived_t x1 = (x * x) >> 2;
			const derived_t x2 = x.abs() - x1;
			return x > derived_t::ZERO() ? x2 : -x2;
		}

		constexpr derived_t soft_clip3() const { return form_soft_clip3(self()); }

		constexpr derived_t soft_clip5() const { return form_soft_clip5(self()); }

		constexpr derived_t hard_clip() const { return form_hard_clip(self()); }

		constexpr derived_t atanish() const { return form_atanish(self()); }

		constexpr derived_t lin_clip() const { return form_lin_clip(self()); }

		constexpr derived_t lin_clip(derived_t scl) const { return form_lin_clip(self(), scl); }

		constexpr derived_t sqrtish() const { return form_sqrtish(self()); }

		constexpr derived_t asymo(derived_t s = derived_t::FOUR()) const
		{ return form_asymo(self(), s); }

		constexpr derived_t asymz(derived_t s = derived_t::FOUR()) const
		{ return form_asymz(self(), s); }

		constexpr derived_t smoothstep() const { return form_smoothstep(self()); }

		constexpr derived_t smootherstep() const { return form_smootherstep(self()); }

		constexpr derived_t smootheststep() const { return form_smootheststep(self()); }

		constexpr derived_t hermite(derived_t p0, derived_t m0, derived_t p1, derived_t m1) const
		{ return form_hermite(self(), p0, m0, p1, m1); }

		constexpr derived_t bezier2(derived_t p0, derived_t p1, derived_t p2) const
		{ return form_bezier2(self(), p0, p1, p2); }

		constexpr derived_t bezier3(derived_t p0, derived_t p1, derived_t p2, derived_t p3) const
		{ return form_bezier3(self(), p0, p1, p2, p3); }

		constexpr derived_t
		catmull_rom(derived_t p0, derived_t p1, derived_t p2, derived_t p3) const
		{ return form_catmull_rom(self(), p0, p1, p2, p3); }

		constexpr derived_t nurb(derived_t a, derived_t b, derived_t c, derived_t d) const
		{ return form_nurb(self(), a, b, c, d); }

		constexpr derived_t lerp(derived_t a, derived_t b) const { return form_lerp(self(), a, b); }

		constexpr pair<derived_t> lerp(pair<derived_t> a, pair<derived_t> b) const
		{ return form_lerp(self(), a, b); }

		constexpr quad<derived_t> lerp(quad<derived_t> a, quad<derived_t> b) const
		{ return form_lerp(self(), a, b); }

		constexpr derived_t lerp_peak(derived_t a, derived_t b) const
		{ return form_lerp_peak(self(), a, b); }

		template <typename... rest_t>
		constexpr derived_t lerp(derived_t a, derived_t b, derived_t c, rest_t... r) const
		{ return form_lerp(self(), a, b, c, r...); }

		template <class cba_t, class cbb_t>
		constexpr derived_t
		lerp_cb(derived_t a, derived_t b, derived_t c, cba_t&& ca, cbb_t&& cb) const
		{ return form_lerp_cb(self(), a, b, c, ca, cb); }

		constexpr derived_t lerp(uint32_t n, const derived_t* x) const
		{ return form_lerp(self(), n, x); }

		constexpr derived_t powi(int32_t p) const { return form_powi(self(), p); }

		constexpr derived_t one_of_n(uint32_t N, derived_t* n) const
		{ return form_one_of_n(self(), N, n); }

		constexpr derived_t one_to_n(uint32_t N, derived_t* n) const
		{ return form_one_to_n(self(), N, n); }

		constexpr derived_t one_of_n_to_n(uint32_t N, derived_t* n) const
		{
			if(self() < derived_t::NTH(2))
			{
				return self().h1().one_of_n(N, n);
			}
			else
			{
				derived_t sum = self().h2().one_to_n(N, n);
				for(uint32_t i = 0; i < N / 2; ++i)
				{
					std::swap(n[i], n[N - i - 1]);
				}
				return sum;
			}
		}

		constexpr derived_t dzbp(uint32_t n = 10) const
		{ return form_dzbp(self(), derived_t::NTH(n)); }

		constexpr derived_t dzup(uint32_t n = 10) const
		{ return form_dzup(self(), derived_t::NTH(n)); }

		constexpr derived_t& self_nc() { return static_cast<derived_t&>(*this); }

		constexpr int32_t isign() const { return self().v < 0 ? -1 : 1; }

		constexpr int32_t isignz() const { return self().v == 0 ? 0 : isign(); }

		constexpr derived_t sign() const
		{ return derived_t{self().v < 0 ? -derived_t::ONE() : derived_t::ONE()}; }

		constexpr derived_t signz() const { return derived_t{self().v == 0 ? 0 : self().sign()}; }

		constexpr derived_t safe_inv(derived_t eps = derived_t::MAX_INV()) const
		{
			if(self().abs() < eps)
			{
				return eps.inv() * isign();
			}
			else
			{
				return self().inv();
			}
		}

		constexpr derived_t qtize(uint32_t steps_per_one) const
		{ return (self() * steps_per_one).round() * derived_t::NTH(steps_per_one); }

		constexpr derived_t flip() const { return derived_t::ONE() - self(); }

		constexpr derived_t sqr() const { return self() * self(); }

		constexpr derived_t cube() const { return sqr() * self(); }

		constexpr derived_t bp2up() const { return (self() >> 1) + derived_t::NTH(2); }

		constexpr derived_t up2bp() const { return self() + self() - derived_t::ONE(); }

		constexpr derived_t clamp_bp() const
		{ return self().min(derived_t::ONE()).max(-derived_t::ONE()); }

		constexpr derived_t clamp_up() const
		{ return self().min(derived_t::ONE()).max(derived_t::ZERO()); }

		constexpr derived_t clamp_pos() const { return self().max(derived_t::ZERO()); }

		constexpr derived_t clamp_up_inpl() { return self_nc() = self().clamp_up(); }

		constexpr derived_t clamp(derived_t a, derived_t b) const { return self().min(b).max(a); }

		constexpr derived_t& set_max(derived_t a) { return self_nc() = self().max(a); }

		constexpr derived_t maxabs(derived_t a) const
		{ return self().abs() > a.abs() ? self() : a; }

		constexpr derived_t& set_min(derived_t a) { return self_nc() = self().min(a); }

		constexpr derived_t minabs(derived_t a) const
		{ return self().abs() < a.abs() ? self() : a; }

		constexpr derived_t drop(derived_t t) const
		{ return self().abs() < t ? derived_t::ZERO() : self(); }

		constexpr derived_t ave(derived_t a) const { return (self() + a) / 2; }

		constexpr derived_t height(derived_t s) const
		{ return self() * s + (derived_t::ONE() - s); }

		constexpr derived_t ebuc() const { return flip().cube().flip(); }

		constexpr derived_t ebuc_bp() const { return self().abs().flip().cube().flip() * sign(); }

		constexpr derived_t rqs() const { return flip().sqr().flip(); }

		constexpr derived_t rslight() const { return ave(rqs()); }

		constexpr derived_t srqs() const { return self().abs().rqs() * isign(); }

		constexpr derived_t slight() const { return ave(sqr()); }

		constexpr derived_t ssqr() const { return sqr() * isign(); }

		constexpr derived_t sslight() const { return self().abs().slight() * isign(); }

		constexpr derived_t sss() const { return this->lerp(ebuc(), cube()); }

		constexpr derived_t vee() const
		{ return this->lerp(derived_t::ONE(), derived_t::ZERO(), derived_t::ONE()); }

		constexpr derived_t aaa() const
		{ return this->lerp(derived_t::ZERO(), derived_t::ONE(), derived_t::ZERO()); }

		constexpr derived_t third() const { return (self() * 40).soft_clip(); }

		constexpr derived_t nogain_clip() const
		{
			constexpr auto t  = derived_t::NTH(3);
			constexpr auto tt = t * 2;
			const auto	   x  = self();
			return (x - x * x * x * t).clamp(-tt, tt);
		}

		template <typename ms_t, std::enable_if_t<std::is_integral_v<ms_t>, int> = 0>
		static constexpr derived_t coef_ms(uint32_t sample_rate, ms_t ms, uint32_t tau = 3)
		{ return form_coef_ms<derived_t>(sample_rate, ms, tau).clamp_up(); }

		template <typename hz_t, std::enable_if_t<std::is_integral_v<hz_t>, int> = 0>
		static constexpr derived_t coef_hz(uint32_t sample_rate, hz_t hz, uint32_t tau = 3)
		{ return form_coef_hz<derived_t>(sample_rate, hz, tau).clamp_up(); }
	};

} // namespace numerus
