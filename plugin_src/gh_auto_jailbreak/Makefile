DEBUG_FLAGS = -D__FINAL__=1
LOG_TYPE = -D__USE_PRINTF__
ifeq ($(DEBUG),1)
  DEBUG_FLAGS = -D__FINAL__=0
endif
TYPE := _final
ifeq ($(DEBUG),1)
  TYPE := _debug
endif
ROOT := ../..
BUILD_FOLDER := $(ROOT)/bin/plugins
OUTPUT_PRX := gh_auto_jailbreak
TARGET := $(BUILD_FOLDER)/prx$(TYPE)/$(OUTPUT_PRX)
TARGET_ELF := $(BUILD_FOLDER)/elf$(TYPE)/$(OUTPUT_PRX)
TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
GH_SDK := $(GOLDHEN_SDK)
COMMON_DIR := $(ROOT)/common
INTDIR := build
PROJDIR := source
LIBS := -lSceLibcInternal -lGoldHEN_Hook -lkernel
CFLAGS := $(DEBUG_FLAGS) --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -c $(LOG_TYPE) -Wall -Wextra -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -I$(GH_SDK)/include -I$(COMMON_DIR)
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x -e _init --eh-frame-hdr -L$(TOOLCHAIN)/lib -L$(GH_SDK) $(LIBS)
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
  CC := clang
  LD := ld.lld
  CDIR := linux
else
  CC := /usr/local/opt/llvm/bin/clang
  LD := /usr/local/opt/llvm/bin/ld.lld
  CDIR := macos
endif
OBJS := $(INTDIR)/main.o $(INTDIR)/plugin_common.o
all: $(TARGET)
$(INTDIR):
	mkdir -p $(INTDIR)
$(INTDIR)/main.o: $(PROJDIR)/main.c | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<
$(INTDIR)/plugin_common.o: $(COMMON_DIR)/plugin_common.c | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ $<
$(TARGET): $(OBJS)
	mkdir -p $(BUILD_FOLDER)/prx$(TYPE) $(BUILD_FOLDER)/elf$(TYPE)
	$(LD) $(GH_SDK)/build/crtprx.o $(OBJS) -o $(TARGET_ELF).elf $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$(TARGET_ELF).elf -out=$(TARGET_ELF).oelf --lib=$(TARGET).prx --paid 0x3800000000000011
clean:
	rm -rf $(INTDIR) $(TARGET) $(TARGET_ELF).elf $(TARGET_ELF).oelf
.PHONY: all clean
