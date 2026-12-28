# SPDX-License-Identifier: GPL-2.0-only
# Build with GNU make in devkitpro/devkitarm:20260610.
.DEFAULT_GOAL := all
ifndef DEVKITPRO
$(error Set DEVKITPRO before building)
endif
DEVKITARM ?= $(DEVKITPRO)/devkitARM
export PATH := $(DEVKITARM)/bin:$(DEVKITPRO)/tools/bin:$(PATH)
ARM := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
TLS := build/mbedtls-3.6.8
PORT := $(DEVKITPRO)/portlibs/3ds
CTR := $(DEVKITPRO)/libctru
ARCH := $(ARM) -O2 -ffunction-sections -fdata-sections -D__3DS__
INCLUDES := -Ibuild -I../../libs/protocol -I$(TLS)/include -isystem $(CTR)/include -isystem $(PORT)/include
CXXFLAGS := $(ARCH) $(INCLUDES) -std=gnu++17 -Wall -Wextra -Wformat=2 -fno-rtti -fno-exceptions -MMD -MP
OBJECTS := $(patsubst source/%.cpp,build/%.o,$(wildcard source/*.cpp))
DIRECT_OBJECTS := $(patsubst build/%.o,build/direct/%.o,$(filter-out build/selector.o,$(OBJECTS)))
LDFLAGS := $(ARM) -specs=3dsx.specs -Wl,-Map,build/Dualink.map -L$(TLS)/library -L$(PORT)/lib -L$(CTR)/lib
LIBS := -lmbedtls -lmbedcrypto -lturbojpeg -lcitro2d -lcitro3d -lctru -lm

.PHONY: all direct cia verify
all: build/Dualink.3dsx
direct: build/direct/Dualink.3dsx

build/.prepared: tools/prepare.py assets/probe.h264
	python3 tools/prepare.py

$(TLS)/library/libmbedtls.a: build/.prepared source/tls_config.h
	cp source/tls_config.h $(TLS)/include/mbedtls/mbedtls_config.h
	$(MAKE) -C $(TLS)/library clean
	$(MAKE) -C $(TLS)/library CC=arm-none-eabi-gcc AR=arm-none-eabi-ar CFLAGS="$(ARCH)" libmbedtls.a libmbedcrypto.a

build/%.o: source/%.cpp $(TLS)/library/libmbedtls.a
	arm-none-eabi-g++ $(CXXFLAGS) -c $< -o $@

build/direct/%.o: source/%.cpp $(TLS)/library/libmbedtls.a
	mkdir -p build/direct
	arm-none-eabi-g++ $(CXXFLAGS) -DDUALINK_DIRECT -c $< -o $@

build/direct/Dualink.elf: $(DIRECT_OBJECTS) Makefile
	arm-none-eabi-g++ $(subst build/Dualink.map,build/direct/Dualink.map,$(LDFLAGS)) $(DIRECT_OBJECTS) $(LIBS) -o $@
	arm-none-eabi-size $@

build/Dualink.elf: $(OBJECTS) Makefile
	arm-none-eabi-g++ $(LDFLAGS) $(OBJECTS) $(LIBS) -o $@
	arm-none-eabi-size $@

build/Dualink.smdh: assets/icon.png build/.prepared
	smdhtool --create "Dualink" "PC remote and controller" "Dualink" $< $@

build/Dualink.3dsx: build/Dualink.elf build/Dualink.smdh
	3dsxtool $< $@ --smdh=build/Dualink.smdh

build/direct/Dualink.3dsx: build/direct/Dualink.elf build/Dualink.smdh
	3dsxtool $< $@ --smdh=build/Dualink.smdh

cia: all
	python3 tools/package.py

verify: cia direct
	python3 tools/verify.py
	python3 tools/package.py --direct
	python3 tools/verify.py --direct

-include $(OBJECTS:.o=.d) $(DIRECT_OBJECTS:.o=.d)
