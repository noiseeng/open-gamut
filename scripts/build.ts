/* Copyright (C) Noise Engineering
 * SPDX-License-Identifier: MIT
 */

import { spawn, spawnSync } from "node:child_process";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import {
  binPath,
  buildDir,
  compileArgs,
  compileCommands,
  genDir,
  linkArgs,
  loadBuildConfig,
  m4ImageHeader,
  m4Target,
  objcopyArgs,
  parseBuildCli,
  parseSystemIncludes,
  sizeArgs,
  sourcesOf,
  variantOf,
  withM4Image,
} from "./buildArgs.ts";
import type { BuildConfig, CompileCommand, FirmwareConfig } from "./buildArgs.ts";
import { applyBootHeader, encodeMp1M4ImageHeader, encodeMp1M4ImageSource } from "./mp1Image.ts";
import { REPO_ROOT, toolPath } from "./tools.ts";

interface RunResult {
  code: number;
  output: string;
}

function run(exe: string, args: string[]): Promise<RunResult> {
  return new Promise((resolve) => {
    const child = spawn(exe, args, { cwd: REPO_ROOT });
    let output = "";
    child.stdout.on("data", (d) => (output += String(d)));
    child.stderr.on("data", (d) => (output += String(d)));
    child.on("error", (e) => resolve({ code: 1, output: `${exe}: ${e.message} (cwd ${REPO_ROOT})\n` }));
    child.on("close", (code) => resolve({ code: code ?? 1, output }));
  });
}

async function step(exe: string, args: string[]): Promise<string> {
  const result = await run(exe, args);
  if (result.code !== 0) {
    process.stderr.write(`${exe} ${args.join(" ")}\n${result.output}`);
    process.exit(1);
  }
  return result.output;
}

async function buildFirmware(config: BuildConfig, name: string, firmware: FirmwareConfig): Promise<void> {
  const gcc = toolPath("gcc", "bin/arm-none-eabi-gcc");
  const gxx = toolPath("gcc", "bin/arm-none-eabi-g++");
  const objcopy = toolPath("gcc", "bin/arm-none-eabi-objcopy");
  const size = toolPath("gcc", "bin/arm-none-eabi-size");
  mkdirSync(join(REPO_ROOT, buildDir(name, firmware)), { recursive: true });
  await Promise.all(
    sourcesOf(config, name, firmware).map(async (source) => {
      const out = await step(source.endsWith(".c") ? gcc : gxx, compileArgs(config, name, firmware, source));
      process.stdout.write(out);
    }),
  );
  process.stdout.write(await step(gxx, linkArgs(config, name, firmware)));
  await step(objcopy, objcopyArgs(name, firmware));
  if (config.bootHeader) {
    const bin = join(REPO_ROOT, binPath(name, firmware));
    writeFileSync(bin, applyBootHeader(readFileSync(bin)));
  }
  process.stdout.write(await step(size, sizeArgs(name, firmware)));
  process.stdout.write(`${binPath(name, firmware)}\n`);
}

async function buildWithM4(config: BuildConfig, name: string, firmware: FirmwareConfig): Promise<void> {
  const m4 = m4Target(config, name);
  if (m4 !== undefined) {
    await buildFirmware(m4.config, name, m4.firmware);
    const image = readFileSync(join(REPO_ROOT, binPath(name, m4.firmware)));
    const gen = join(REPO_ROOT, genDir(name, firmware));
    const header = m4ImageHeader(firmware);
    mkdirSync(gen, { recursive: true });
    writeFileSync(join(gen, header), encodeMp1M4ImageHeader(image));
    writeFileSync(join(gen, "mp1_m4_image.cpp"), encodeMp1M4ImageSource(image, header));
  }
  const target = withM4Image(config, name, firmware);
  await buildFirmware(target.config, name, target.firmware);
}

function systemIncludes(config: BuildConfig, cxx: string): string[] {
  const r = spawnSync(cxx, [`-std=${config.std}`, ...config.cpuFlags, "-xc++", "-E", "-v", "-"], {
    cwd: REPO_ROOT,
    input: "",
    encoding: "utf8",
  });
  if (r.status !== 0) throw new Error(`${cxx} -E -v failed with status ${r.status}: ${r.stderr} (cwd ${REPO_ROOT})`);
  return parseSystemIncludes(r.stderr);
}

function writeCompileCommands(config: BuildConfig, name: string, firmwares: FirmwareConfig[]): void {
  const compiler = { c: toolPath("gcc", "bin/arm-none-eabi-gcc"), cxx: toolPath("gcc", "bin/arm-none-eabi-g++") };
  const m4 = m4Target(config, name);
  const targets = [...firmwares.map((f) => withM4Image(config, name, f)), ...(m4 === undefined ? [] : [m4])];
  const commands: CompileCommand[] = targets.flatMap((t) =>
    compileCommands(REPO_ROOT, t.config, name, t.firmware, compiler, systemIncludes(t.config, compiler.cxx)),
  );
  writeFileSync(join(REPO_ROOT, "compile_commands.json"), `${JSON.stringify(commands, null, 2)}\n`);
}

async function main(): Promise<void> {
  const config = loadBuildConfig(REPO_ROOT);
  const cli = parseBuildCli(process.argv.slice(2));
  variantOf(config, cli.config);
  const unknown = cli.names.filter((n) => !config.firmwares.some((f) => f.name === n));
  if (unknown.length > 0) {
    process.stderr.write(
      `unknown firmware ${unknown.join(", ")}; build.json lists ${config.firmwares.map((f) => f.name).join(", ")}\n`,
    );
    process.exit(1);
  }
  writeCompileCommands(config, cli.config, config.firmwares);
  for (const firmware of config.firmwares)
    if (cli.names.length === 0 || cli.names.includes(firmware.name)) await buildWithM4(config, cli.config, firmware);
}

await main();
