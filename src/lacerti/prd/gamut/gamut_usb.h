/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <mcu/stm/f072/per_f072_usb_log.h>
#include <usb/usbd.h>
#include <usb/usbd_core.h>
#include <usb/usbd_dfu_log.h>

namespace lac
{
	using usbd_gamut = usbd_dfu_runtime_log<usbd_device{
												.bcdUSB			= USBD_VER_2_1,
												.bMaxPacketSize = 32,
												.idVendor		= 0x0483,
												.idProduct		= 0x4E47,
												.bcdDevice		= 0x0001,
											},
											false,
											32>;

	using gamut_usb = per_f072_usb_log<usbd_gamut, u"Gamut Repetitor">;
} // namespace lac
