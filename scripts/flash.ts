/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

import { DEFAULT_CONFIG, firmwareName, flashAddress, loadBuildConfig, usbPids } from "./buildArgs.ts";
import { REPO_ROOT } from "./tools.ts";
import { findImage, flashImage, listDevices, loadUsb } from "./usbFlash.ts";
import { isMain } from "./isMain.ts";

async function main(): Promise<void> {
  const args = process.argv.slice(2);
  const host = await loadUsb();
  if (args.includes("--list")) {
    await listDevices(host);
    return;
  }
  const config = loadBuildConfig(REPO_ROOT);
  const firmwares = config.firmwares.map((f) => f.name);
  const name = args.find((a) => !a.startsWith("-"));
  await flashImage(
    host,
    findImage(DEFAULT_CONFIG, firmwareName(firmwares, name)),
    flashAddress(config),
    usbPids(config),
  );
}

if (isMain(import.meta.url)) {
  main().then(
    () => process.exit(0),
    (e) => {
      process.stderr.write(`flash: ${(e as Error).message} (cwd ${process.cwd()})\n`);
      process.exit(1);
    },
  );
}
