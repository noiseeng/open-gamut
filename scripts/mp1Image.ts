/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

import { crc32 } from "node:zlib";

export const BOOT_HDR_MAGIC = 0x43424453;
export const BOOT_HDR_MAGIC_OFFSET = 0x1c;
export const BOOT_HDR_LENGTH_OFFSET = 0x20;
export const BOOT_HDR_CRC_OFFSET = 0x24;
export const BOOT_HDR_SIZE = 0x30;

export const MP1_M4_IMAGE_SECTION = ".mp1_m4_image";
export const MP1_M4_IMAGE_START_SYMBOL = "lac_mp1_m4_image_start";
export const MP1_M4_IMAGE_SIZE_SYMBOL = "lac_mp1_m4_image_size";

const WORDS_PER_LINE = 8;
const VECTOR_TABLE_MIN_BYTES = 8;

export function applyBootHeader(bin: Buffer): Buffer {
  const magic = bin.readUInt32LE(BOOT_HDR_MAGIC_OFFSET);
  if (magic !== BOOT_HDR_MAGIC) {
    throw new Error(
      `applyBootHeader: bad magic 0x${magic.toString(16)} at offset 0x${BOOT_HDR_MAGIC_OFFSET.toString(16)}, want 0x${BOOT_HDR_MAGIC.toString(16)}`,
    );
  }

  const out = Buffer.from(bin);
  out.writeUInt32LE(out.length, BOOT_HDR_LENGTH_OFFSET);
  out.writeUInt32LE(crc32(out.subarray(BOOT_HDR_SIZE)) >>> 0, BOOT_HDR_CRC_OFFSET);
  return out;
}

function hex32(value: number): string {
  return `0x${(value >>> 0).toString(16).padStart(8, "0")}`;
}

export function encodeMp1M4ImageHeader(bin: Buffer): string {
  if (bin.length < VECTOR_TABLE_MIN_BYTES) {
    throw new Error(
      `encodeMp1M4ImageHeader: image is ${bin.length} bytes, too short to hold an M4 vector table ` +
        `(needs at least ${VECTOR_TABLE_MIN_BYTES})`,
    );
  }

  return `
#pragma once

#include <cstdint>

namespace lac
{
	struct mp1_m4_image
	{
		static constexpr uint32_t SIZE			= ${bin.length};
		static constexpr uint32_t WORDS			= ${Math.ceil(bin.length / 4)};
		static constexpr uint32_t INITIAL_SP	= ${hex32(bin.readUInt32LE(0))};
		static constexpr uint32_t RESET_VECTOR	= ${hex32(bin.readUInt32LE(4))};
	};
} // namespace lac

extern "C"
{
	extern const uint32_t ${MP1_M4_IMAGE_START_SYMBOL}[lac::mp1_m4_image::WORDS];
	extern const uint32_t ${MP1_M4_IMAGE_SIZE_SYMBOL};
}
`;
}

export function encodeMp1M4ImageSource(bin: Buffer, headerName: string): string {
  const words = Math.ceil(bin.length / 4);
  const padded = Buffer.alloc(words * 4);
  bin.copy(padded);

  const parts: string[] = [`\n#include <${headerName}>\n\nextern "C"\n{\n`];

  parts.push(
    `\t__attribute__((section("${MP1_M4_IMAGE_SECTION}"), used, aligned(8)))` +
      ` extern const uint32_t ${MP1_M4_IMAGE_START_SYMBOL}[lac::mp1_m4_image::WORDS] = {`,
  );
  for (let i = 0; i < words; i++) {
    if (i % WORDS_PER_LINE === 0) parts.push("\n\t\t");
    parts.push(`${hex32(padded.readUInt32LE(i * 4))},`);
  }
  parts.push("\n\t};\n\n");

  parts.push(
    `\t__attribute__((section("${MP1_M4_IMAGE_SECTION}"), used))` +
      ` extern const uint32_t ${MP1_M4_IMAGE_SIZE_SYMBOL} = lac::mp1_m4_image::SIZE;\n}\n`,
  );

  return parts.join("");
}
