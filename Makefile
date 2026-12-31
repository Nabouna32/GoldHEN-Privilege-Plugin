# Source-level scaffold; align SDK paths with your OpenOrbis setup.
OO_TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)
GOLDHEN_SDK ?= $(GOLDHEN_SDK)
CC ?= clang
CFLAGS += -O2 -Wall -Wextra -I$(GOLDHEN_SDK)/include
# This Makefile deliberately does not pretend to emit a tested .prx/.pkg.
# Use the official GoldHEN plugin repository's per-plugin Makefile pattern
# once the target SDK/toolchain version is confirmed.
all:
	@echo "Set up OpenOrbis + GoldHEN SDK, then adapt official PRX linker flags."
	@echo "Sources: src/gh_auto_jailbreak.c, probes/probe_plain.c, probes/probe_sdk.c"
