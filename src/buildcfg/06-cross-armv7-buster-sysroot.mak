##############################################################################
## Sprint ARMv7 cross-build scaffolding (Phase 6.x)
##
## This file is auto-included by Makefile.* via `-include buildcfg/*.mak`.
## Nothing changes unless CROSS_SPRINT=1 is explicitly provided.
##
## Current scope: toolchain/sysroot wiring, shared-library target scaffolding
## (`jzIntvSO`), and static archive target scaffolding (`jzIntvA`).
##############################################################################

ifeq ($(CROSS_SPRINT),1)

# Place Sprint artifacts in a dedicated directory.
B = ../bin/arm-sprint

# Choose C library flavor for cross-builds.
# Supported values: glibc, musl
SPRINT_LIBC ?= glibc

# Toolchain root (Bootlin armv7-eabihf toolchains).
ifeq ($(SPRINT_LIBC),musl)
TOOLCHAIN_ROOT ?= ../_toolchains/armv7-eabihf--musl--stable-2018.11-1
TOOLCHAIN_TRIPLET ?= arm-buildroot-linux-musleabihf
else
TOOLCHAIN_ROOT ?= ../_toolchains/armv7-eabihf--glibc--stable-2018.11-1
TOOLCHAIN_TRIPLET ?= arm-buildroot-linux-gnueabihf
endif

TOOLCHAIN_BIN  := $(abspath $(TOOLCHAIN_ROOT)/bin)

CC    = $(TOOLCHAIN_BIN)/$(TOOLCHAIN_TRIPLET)-gcc -std=gnu99
CXX   = $(TOOLCHAIN_BIN)/$(TOOLCHAIN_TRIPLET)-g++ -std=c++14
AR    = $(TOOLCHAIN_BIN)/$(TOOLCHAIN_TRIPLET)-ar
STRIP = $(TOOLCHAIN_BIN)/$(TOOLCHAIN_TRIPLET)-strip

# Keep behavior predictable for cross builds.
LTO =
OPT_FLAGS ?= -O2
GNU_READLINE = 0

# Use timestamped build identity for Sprint cross builds (YYMMDDHHmm).
BUILD_ID ?= $(shell date +%y%m%d%H%M)

CFLAGS   += -fPIC
CXXFLAGS += -fPIC

ifeq ($(SPRINT_LIBC),musl)
# Musl cross-builds use the toolchain-provided sysroot by default.
MUSL_SYSROOT ?= $(TOOLCHAIN_ROOT)/$(TOOLCHAIN_TRIPLET)/sysroot
MUSL_SYSROOT := $(abspath $(MUSL_SYSROOT))

# Reuse project Buster sysroot for SDL2 development headers/libraries unless
# caller overrides. Bootlin musl sysroot often does not ship SDL2 dev files.
BUSTER_SYSROOT ?= ../_sysroot/buster-armhf
BUSTER_SYSROOT := $(abspath $(BUSTER_SYSROOT))

CFLAGS   += --sysroot=$(MUSL_SYSROOT)
CXXFLAGS += --sysroot=$(MUSL_SYSROOT)
LFLAGS   += --sysroot=$(MUSL_SYSROOT)

SPRINT_SDL2_INCLUDE ?= $(BUSTER_SYSROOT)/usr/include
SPRINT_SDL2_LIBDIR  ?= $(BUSTER_SYSROOT)/usr/lib/arm-linux-gnueabihf
else
# Sprint-compatible Debian Buster ARMHF sysroot.
BUSTER_SYSROOT ?= ../_sysroot/buster-armhf
BUSTER_SYSROOT := $(abspath $(BUSTER_SYSROOT))

# Route headers/libs through sysroot and include multiarch headers.
CFLAGS   += --sysroot=$(BUSTER_SYSROOT) -I$(BUSTER_SYSROOT)/usr/include/arm-linux-gnueabihf
CXXFLAGS += --sysroot=$(BUSTER_SYSROOT) -I$(BUSTER_SYSROOT)/usr/include/arm-linux-gnueabihf
LFLAGS   += --sysroot=$(BUSTER_SYSROOT)

# Prefer sysroot libraries over any host/toolchain defaults.
LFLAGS += -L$(BUSTER_SYSROOT)/lib/arm-linux-gnueabihf
LFLAGS += -L$(BUSTER_SYSROOT)/usr/lib/arm-linux-gnueabihf

# Help linker resolve transitive dynamic dependencies while cross-linking.
LFLAGS += -Wl,-rpath-link,$(BUSTER_SYSROOT)/lib/arm-linux-gnueabihf
LFLAGS += -Wl,-rpath-link,$(BUSTER_SYSROOT)/usr/lib/arm-linux-gnueabihf
LFLAGS += -Wl,-rpath-link,$(BUSTER_SYSROOT)/usr/lib/arm-linux-gnueabihf/pulseaudio

SPRINT_SDL2_INCLUDE ?= $(BUSTER_SYSROOT)/usr/include
SPRINT_SDL2_LIBDIR  ?= $(BUSTER_SYSROOT)/usr/lib/arm-linux-gnueabihf
endif

# Public library headers
CFLAGS   += -I../include
CXXFLAGS += -I../include

# SDL2 from sysroot.
# Use override because Makefile.linux_sdl2 assigns SDL2_* after including buildcfg.
override SDL2_CFLAGS := -I$(SPRINT_SDL2_INCLUDE) -DUSE_SDL=2 -DJZINTV_NO_SDL_SYSWM=1
override SDL2_LFLAGS := -L$(SPRINT_SDL2_LIBDIR) -lSDL2

# Keep link dynamic and prefer glibc sysroot libm to avoid newer toolchain symbol pull-in.
LFLAGS += -Wl,--as-needed
ifeq ($(SPRINT_LIBC),glibc)
LFLAGS += -Wl,--allow-shlib-undefined
LFLAGS += $(BUSTER_SYSROOT)/lib/arm-linux-gnueabihf/libm.so.6
endif
LFLAGS += -lrt -lpthread -ldl

# ARM library targets for jzintv_lib.
# Sprint host loader contract expects libjzintv.so.
PROG_SO = $(B)/libjzintv.so
PROG_SO_COMPAT = $(B)/jzintv_boolib.so
JZINTV_STATIC_LIB_DIR ?= $(B)
JZINTV_STATIC_LIB_NAME ?= libjzintv_boolib.a
PROG_A = $(JZINTV_STATIC_LIB_DIR)/$(JZINTV_STATIC_LIB_NAME)
JZINTV_LIB_OBJ = lib/jzintv_lib.o
OBJS_SO = $(OBJS) $(filter-out plat/main_sdl.o,$(OBJS_SDL2)) $(JZINTV_LIB_OBJ)
OBJS_A = $(OBJS_SO)

TOCLEAN += $(PROG_SO)
TOCLEAN += $(PROG_SO_COMPAT)
TOCLEAN += $(PROG_A)
TOCLEAN += $(JZINTV_LIB_OBJ)

.SECONDEXPANSION:

$(PROG_SO): $$(OBJS_SO)
	mkdir -p $(B)
	$(CXX) -shared -o $(PROG_SO) $(OBJS_SO) $(CFLAGS) $(SDL2_LFLAGS) $(LFLAGS) $(RL_LFLAGS)
	cp -f $(PROG_SO) $(PROG_SO_COMPAT)

$(PROG_A): $$(OBJS_A)
	mkdir -p $(JZINTV_STATIC_LIB_DIR)
	$(AR) rcs $(PROG_A) $(OBJS_A)

$(JZINTV_LIB_OBJ): lib/jzintv_lib.c ../include/jzintv_lib.h config.h
	$(CC) -o $@ $(CFLAGS) -DJZINTV_LIB_BUILD -c $<

jzIntvSO: $(PROG_SO)
jzIntvA: $(PROG_A)

endif
