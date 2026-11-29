###
# File: jobs.mak
# @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
# Determine the number of parallel build jobs.
#
#   make --jobs=N, make -jN, make JOBS=N    N jobs
#   make -j, make --jobs, make JOBS=unlimited  no job limit
#   make                                    one job per online CPU
#
# Sets:
#   JOBS            N, or unlimited
#   BUILD_PARALLEL  Option for cmake --build: --parallel N, or --parallel
#                   (no limit). Without a number, --parallel must be the
#                   last cmake --build argument.
#   MAKE_JOBS       JOBS=$(JOBS), for passing to sub-makes
###

ifndef JOBS
    # GNU make >= 4.2 reports -jN, or -j for no limit, in MAKEFLAGS.
    JOBS := $(patsubst -j%,%,$(filter -j%,$(MAKEFLAGS)))
    ifneq ($(filter -j,$(MAKEFLAGS)),)
        JOBS := unlimited
    endif
    # Older make (macOS 3.81) does not, so parse the invoking make command line.
    ifeq ($(JOBS),)
        JOBS := $(shell ps -o args= -p $$PPID | sed -nE \
                    -e 's/.* (--jobs[= ]|-[[:alpha:]]*j ?)([0-9]+).*/\2/p' -e t \
                    -e 's/^(.* )?(--jobs|-[[:alpha:]]*j)( .*)?$$/unlimited/p')
    endif
    # No job count given: default to the number of online CPUs.
    ifeq ($(JOBS),)
        JOBS := $(shell getconf _NPROCESSORS_ONLN)
    endif
endif

ifeq ($(JOBS),unlimited)
    BUILD_PARALLEL := --parallel
else
    BUILD_PARALLEL := --parallel $(JOBS)
endif

MAKE_JOBS := JOBS=$(JOBS)
