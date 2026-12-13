###
# nrf/Makefile
# Top level Makefile to call all of the others.
# Copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
###

PROJECT_ROOT		?= $(shell git rev-parse --show-toplevel)
include $(PROJECT_ROOT)/make_rules/jobs.mak

sub_make_dirs := ./ble_peripheral ./ble_central ./nordic/tests ./unit_tests

.PHONY: all external relink clean scrub info doxygen clean-doxygen

all: external
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done

external:
	make -C external

checks:
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done
	make -C nordic/tests $@

clean-checks:
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done
	make -C nordic/tests $@

relink:
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@ $(MAKE_JOBS);	\
	done
	make -C nordic/tests $@

clean:
	@for make_dir in $(sub_make_dirs); do	\
		printf "make -C $$make_dir: $@\n";	\
		make -C $$make_dir $@;				\
	done
	make -C nordic/tests $@

doxygen:
	cd $(PROJECT_ROOT) && doxygen doxygen-config.txt

clean-doxygen:
	rm -rf $(PROJECT_ROOT)/_doxygen

scrub: clean
	make -C external $@

info:
	@echo "sub_make_dirs         = $(sub_make_dirs)"
	@echo "MAKE_JOBS             = $(MAKE_JOBS)"
