/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#include <cstdint>

#include "brd_gamut.h"
#include "gamut_open_ringing.h"
#include "gamut_usb.h"
#include <mcu/stm/f072/mcu_f072_isrv.h>
#include <mcu/stm/f072/mcu_f072_main.h>

using namespace lac;

using brd_t = brd_gamut<gamut_open_ringing, gamut_usb>;

extern "C"
{
	int main();

	void irq_dma1_c23() {}
	void irq_dma1_c45() {}
	void irq_adc1() {}
	void irq_spi1() {}
	void irq_usart1() {}
	void irq_usart2() {}
	void irq_usart3_8() {}
	void irq_usb()
	{ f072_board<brd_t>->irq_usb(); }
	void irq_i2c1_ev() {}
	void irq_systick() {}
	void irq_tim3() {}
}

int main()
{ return f072_main<brd_t>(); }
