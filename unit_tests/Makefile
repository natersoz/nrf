###
# nrf/ble_peripheral/Makefile
#
# Copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
###

# Find all the Makefiles in subdirectories to build:
sub_make_files	= $(shell find . -maxdepth 3 -name Makefile -not \( -wholename \*/_build/\* -or -wholename ./Makefile -or -wholename ./external/Makefile \))
sub_make_dirs	= $(patsubst %/Makefile,%,$(sub_make_files))

PROJECT_ROOT		?= $(shell git rev-parse --show-toplevel)
BUILD_PATH			?= _build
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

ifneq ($(JOBS),)
    BUILD_PARALLEL=--parallel $(JOBS)
    MAKE_JOBS=JOBS=$(JOBS)
endif

# make VERBOSE=1 (any value other than 0 or empty) runs cmake --build --verbose.
ifneq ($(filter-out 0,$(VERBOSE)),)
    BUILD_VERBOSE=--verbose
endif

.PHONY: all clean

all:
	cmake -S . -B $(BUILD_PATH)
	cmake --build $(BUILD_PATH) $(BUILD_VERBOSE) $(BUILD_PARALLEL)
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done

run: all
	ctest --test-dir $(BUILD_PATH)
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done

clean:
	rm -rf $(BUILD_PATH)
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done

relink:
	@echo "relink ignored"

info:
	@echo "PROJECT_ROOT          : $(PROJECT_ROOT)"
	@echo "BUILD_PATH            : $(BUILD_PATH)"
	@echo "sub_make_files        : $(sub_make_files)"
	@echo "sub_make_dirs         : $(sub_make_dirs)"
