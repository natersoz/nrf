###
# nrf/unit_tests/Makefile
#
# Copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
###

PROJECT_ROOT		?= $(shell git rev-parse --show-toplevel)
BUILD_PATH			?= _build
VERBOSE				?= 0

include $(PROJECT_ROOT)/make_rules/jobs.mak

# make VERBOSE=1 (any value other than 0 or empty) runs cmake --build --verbose.
ifneq ($(filter-out 0,$(VERBOSE)),)
    BUILD_VERBOSE=--verbose
endif

.PHONY: all run clean relink info

all:
	cmake -S . -B $(BUILD_PATH)
	cmake --build $(BUILD_PATH) $(BUILD_VERBOSE) $(BUILD_PARALLEL)

run: all
	ctest --test-dir $(BUILD_PATH)

clean:
	rm -rf $(BUILD_PATH)

relink:
	@echo "relink ignored"

info:
	@echo "PROJECT_ROOT          : $(PROJECT_ROOT)"
	@echo "BUILD_PATH            : $(BUILD_PATH)"
