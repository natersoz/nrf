###
# nrf/nordic/test/buttons_leds_test/Makefile
#
# Copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
###

# Note: TARGET_NAME is required for the jlink rules to work.
TARGET_NAME			?= buttons_leds_test
PROJECT_ROOT		?= $(shell git rev-parse --show-toplevel)
BUILD_PATH			?= _build
BUILD_TYPE			?= Debug
VERBOSE				?= 0

# Parallel build jobs for cmake --build: make --jobs=N, make -jN, or make JOBS=N.
# GNU make >= 4.2 reports N in MAKEFLAGS; older make (macOS 3.81) does not,
# so fall back to parsing the invoking make command line.
ifndef JOBS
    JOBS := $(patsubst -j%,%,$(filter -j%,$(MAKEFLAGS)))
    ifeq ($(JOBS),)
        JOBS := $(shell ps -o args= -p $$PPID | sed -nE 's/.*(--jobs[= ]|-[[:alpha:]]*j ?)([0-9]+).*/\2/p')
    endif
endif

# make VERBOSE=1 (any value other than 0 or empty) runs cmake --build --verbose.
ifneq ($(filter-out 0,$(VERBOSE)),)
    BUILD_VERBOSE=--verbose
endif

ifneq ($(JOBS),)
    BUILD_PARALLEL=--parallel $(JOBS)
endif

.DEFAULT_GOAL := all
TARGETS       := all relink clean

.PHONY: $(TARGETS) info scrub

$(TARGETS):
	cmake -S . -B $(BUILD_PATH) -D CMAKE_BUILD_TYPE=$(BUILD_TYPE) --toolchain $(PROJECT_ROOT)/Toolchain-gcc-arm-none-eabi.cmake
	cmake --build $(BUILD_PATH) --target $@ $(BUILD_VERBOSE) $(BUILD_PARALLEL)

scrub:
	rm -rf $(BUILD_PATH)

info:
	@echo "TARGET_NAME:  $(TARGET_NAME)"
	@echo "PROJECT_ROOT: $(PROJECT_ROOT)"
	@echo "BUILD_PATH:   $(BUILD_PATH)"

include $(PROJECT_ROOT)/make_rules/jlink_rules.mak
