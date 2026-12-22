# SPDX-License-Identifier: GPL-2.0-only
.DEFAULT_GOAL := all
APP_TITLE := Motion Check
APP_AUTHOR := MissionControl Joy-Con fork
APP_VERSION := 1.1.0
include $(DEVKITPRO)/libnx/switch_rules

ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE

.PHONY: all clean
all: MotionCheck.nro

MotionCheck.elf: main.cpp tilt.hpp view.hpp hold.hpp
	$(CXX) $(ARCH) -std=gnu++20 -O2 -Wall -Wextra -fno-rtti -fno-exceptions -D__SWITCH__ \
		-I$(LIBNX)/include -specs=$(LIBNX)/switch.specs main.cpp -L$(LIBNX)/lib -lnx -lm -o $@

MotionCheck.nro: MotionCheck.elf MotionCheck.nacp
	elf2nro $< $@ --icon=$(LIBNX)/default_icon.jpg --nacp=MotionCheck.nacp

clean:
	rm -f MotionCheck.elf MotionCheck.nro MotionCheck.nacp
