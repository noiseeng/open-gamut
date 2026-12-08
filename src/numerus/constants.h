/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <limits>

namespace numerus
{
	template <class T>
	inline constexpr T max_v = std::numeric_limits<T>::max();

	template <class T>
	inline constexpr T min_v = std::numeric_limits<T>::min();

	template <class T>
	inline constexpr T lowest_v = std::numeric_limits<T>::lowest();

	template <class T>
	inline constexpr T		pi_v = T(3.141592653589793238462643383279502884L);
	inline constexpr float	pi_s = pi_v<float>;
	inline constexpr double pi_d = pi_v<double>;

	template <class T>
	inline constexpr T		two_pi_v = T(6.283185307179586476925286766559005768L);
	inline constexpr float	two_pi_s = two_pi_v<float>;
	inline constexpr double two_pi_d = two_pi_v<double>;

	template <class T>
	inline constexpr T		half_pi_v = T(1.570796326794896619231321691639751442L);
	inline constexpr float	half_pi_s = half_pi_v<float>;
	inline constexpr double half_pi_d = half_pi_v<double>;

	template <class T>
	inline constexpr T		inv_pi_v = T(0.318309886183790671537767526745028724L);
	inline constexpr float	inv_pi_s = inv_pi_v<float>;
	inline constexpr double inv_pi_d = inv_pi_v<double>;

	template <class T>
	inline constexpr T		e_v = T(2.718281828459045235360287471352662498L);
	inline constexpr float	e_s = e_v<float>;
	inline constexpr double e_d = e_v<double>;

	template <class T>
	inline constexpr T		sqrt2_v = T(1.414213562373095048801688724209698079L);
	inline constexpr float	sqrt2_s = sqrt2_v<float>;
	inline constexpr double sqrt2_d = sqrt2_v<double>;

	template <class T>
	inline constexpr T		inv_sqrt2_v = T(0.707106781186547524400844362104849039L);
	inline constexpr float	inv_sqrt2_s = inv_sqrt2_v<float>;
	inline constexpr double inv_sqrt2_d = inv_sqrt2_v<double>;

	template <class T>
	inline constexpr T		ln2_v = T(0.693147180559945309417232121458176568L);
	inline constexpr float	ln2_s = ln2_v<float>;
	inline constexpr double ln2_d = ln2_v<double>;

	template <class T>
	inline constexpr T		inv_ln2_v = T(1.442695040888963407359924681001892137L);
	inline constexpr float	inv_ln2_s = inv_ln2_v<float>;
	inline constexpr double inv_ln2_d = inv_ln2_v<double>;

	template <class T>
	inline constexpr T		phi_v = T(1.618033988749894848204586834365638118L);
	inline constexpr float	phi_s = phi_v<float>;
	inline constexpr double phi_d = phi_v<double>;

	template <class T>
	inline constexpr T		midi_note0_hz_v = T(8.175798915643707L);
	inline constexpr float	midi_note0_hz_s = midi_note0_hz_v<float>;
	inline constexpr double midi_note0_hz_d = midi_note0_hz_v<double>;

	template <class T>
	inline constexpr T		c0_hz_v = T(16.351597831287414L);
	inline constexpr float	c0_hz_s = c0_hz_v<float>;
	inline constexpr double c0_hz_d = c0_hz_v<double>;

	inline constexpr std::array<std::array<float, 5>, 11> BESSEL_ROOTS = {{
		{2.4048255577f, 5.5200781103f, 8.6537279129f, 11.7915344391f, 14.9309177086f},
		{3.8317059702f, 7.0155866698f, 10.1734681351f, 13.3236919363f, 16.4706300509f},
		{5.1356223018f, 8.4172441403f, 11.6198411721f, 14.7959517823f, 17.9598194946f},
		{6.3801618964f, 9.7610230730f, 13.0152007217f, 16.2234661603f, 19.4094152264f},
		{7.5883424345f, 11.0647094882f, 14.3725366644f, 17.6159660498f, 20.8269329569f},
		{8.7714838160f, 12.3386041833f, 15.7001738765f, 18.9801355886f, 22.2177999806f},
		{9.9361090513f, 13.5892901705f, 17.0036930798f, 20.3207892032f, 23.5860844837f},
		{11.0863614896f, 14.8212687270f, 18.2875828324f, 21.6415410198f, 24.9349278659f},
		{12.2250922640f, 16.0377742567f, 19.5545364309f, 22.9451731318f, 26.2668146950f},
		{13.3543004774f, 17.2411755327f, 20.8071447948f, 24.2339013667f, 27.5837707445f},
		{14.4755138767f, 18.4334647294f, 22.0469853767f, 25.5095233589f, 28.8873181946f},
	}};

} // namespace numerus
