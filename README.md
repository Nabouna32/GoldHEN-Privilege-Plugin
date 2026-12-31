# GoldHEN auto-jailbreak research prototype (PS4 11.00)

This repository contains an experimental, opt-in prototype and two diagnostic probes. It is **not yet a verified universal privilege grant**.

## Goal
Test whether a GoldHEN PRX loaded for a title can change the security context of the process that actually loads it, and compare that result against two homebrew probes:
- `probe_plain`: does not call GoldHEN syscall 500.
- `probe_sdk`: explicitly calls the documented GoldHEN jailbreak command.

## Important scope limitation
GoldHEN's public plugin loader documents loading PRX plugins for titles, including a `[default]` section. The SDK's command 2 is a jailbreak request made by the calling process; it does not, by itself, elevate every unrelated process on the console. This prototype must be tested per app type/title. Do not assume system apps, background services, or every homebrew process are covered.

## Safety / test protocol
1. Build on a machine with OpenOrbis PS4 Toolchain and GoldHEN Plugin SDK installed.
2. Start with a disposable homebrew test app and a harmless test file in an app-owned location.
3. Compare the same checks with the plugin disabled and enabled.
4. Record syscall return codes, `open()` results and `errno`; never treat a successful read of a normal app-accessible file as proof of sandbox escape.
5. Keep the existing PS4-Kit GoldHEN startup integration intact; this repo is a separate experiment.

## Status
Source scaffolding only until built with the exact installed SDK/toolchain and exercised on firmware 11.00. No prebuilt PRX or PKG is claimed here.
