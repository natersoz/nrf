###
# nrf/external/Makefile
# Obtain and configure external dependencies.
# Copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
###

BOOST_VERSION   := 1.90.0
NRF_SDK_VERSION := 17.1.0_ddde560

# nRF5 SDK 17.1.0 ships S132 7.2.0; a newer standalone S132 is overlaid on it.
S132_VERSION    := 7.3.0

NRF_SDK_TARGET_DIR := nRF5_SDK_$(NRF_SDK_VERSION)
NRF_SDK_ZIP_FILE   := nrf5_sdk_$(NRF_SDK_VERSION).zip

S132_ZIP_FILE      := s132_nrf52_$(S132_VERSION).zip
S132_SDK_DIR       := $(NRF_SDK_TARGET_DIR)/components/softdevice/s132
S132_STAMP         := $(S132_SDK_DIR)/.installed_$(S132_VERSION)
S132_UNZIP_DIR     := downloads/s132_nrf52_$(S132_VERSION)

# Change boost version X.Y.Z => X_Y_Z
BOOST_VERSION_UNDER := $(shell echo $(BOOST_VERSION) | tr '.' '_')

.PHONY: all scrub s132

NRF_SDK_DOWNLOAD_URL := https://nsscprodmedia.blob.core.windows.net/prod/software-and-other-downloads/sdks/nrf5/binaries/nrf5_sdk_17.1.0_ddde560.zip
all: downloads nrf_sdk s132 boost

SDK_MODIFIED_FILES_DIR = ../nordic/sdk-modified/

downloads:
	mkdir $@

# Download the Nordic SDK, unzip it, and move some hated files out of the way.
$(NRF_SDK_TARGET_DIR): downloads/$(NRF_SDK_ZIP_FILE)
	unzip -q $^
	touch $@
	mv -v $@/components/libraries/util/nrf_assert.h         $@/components/libraries/util/nrf_assert.orig.h
	mv -v $@/components/toolchain/cmsis/include/cmsis_gcc.h $@/components/toolchain/cmsis/include/cmsis_gcc.orig.h
	cp -v $(SDK_MODIFIED_FILES_DIR)/cmsis_gcc.h             $@/components/toolchain/cmsis/include/cmsis_gcc.h

nrf_sdk : $(NRF_SDK_TARGET_DIR)
	ln -sfv $^ $@

# Replace the SDK's bundled S132 hex and headers with S132 $(S132_VERSION).
# Only one .hex may remain in s132/hex: jlink_rules.mak flashes every .hex it finds there.
# The original 7.2.0 files are kept under s132/orig_7.2.0.
s132: $(S132_STAMP)

$(S132_STAMP): downloads/$(S132_ZIP_FILE) | $(NRF_SDK_TARGET_DIR)
	rm -rf $(S132_UNZIP_DIR)
	unzip -q -o $< -d $(S132_UNZIP_DIR)
	@hex="$$(find $(S132_UNZIP_DIR) -name 's132_nrf52_$(S132_VERSION)_softdevice.hex' | head -1)"; \
	ble_h="$$(find $(S132_UNZIP_DIR) -name ble.h -not -path '*/nrf52/*' | head -1)"; \
	if [ -z "$$hex" ] || [ -z "$$ble_h" ] || [ ! -d "$$(dirname $$ble_h)/nrf52" ]; then \
	    echo "error: unexpected layout in $(S132_ZIP_FILE)"; exit 1; \
	fi; \
	if [ ! -d $(S132_SDK_DIR)/orig_7.2.0 ]; then \
	    mkdir -p $(S132_SDK_DIR)/orig_7.2.0 && \
	    mv -v $(S132_SDK_DIR)/hex $(S132_SDK_DIR)/headers $(S132_SDK_DIR)/orig_7.2.0/; \
	fi; \
	rm -rf $(S132_SDK_DIR)/hex $(S132_SDK_DIR)/headers $(S132_SDK_DIR)/.installed_*; \
	mkdir -p $(S132_SDK_DIR)/hex && \
	cp -v "$$hex" $(S132_SDK_DIR)/hex/ && \
	cp -Rv "$$(dirname $$ble_h)" $(S132_SDK_DIR)/headers
	rm -rf $(S132_UNZIP_DIR)
	touch $@

downloads/$(S132_ZIP_FILE): | downloads
	wget --directory-prefix=downloads https://nsscprodmedia.blob.core.windows.net/prod/software-and-other-downloads/softdevices/s132/$(S132_ZIP_FILE)

boost_$(BOOST_VERSION_UNDER): downloads/boost_$(BOOST_VERSION_UNDER).tar.gz
	tar -xf $^
	touch $@

boost: boost_$(BOOST_VERSION_UNDER)
	rm -fv $@
	ln -s $^ $@

downloads/$(NRF_SDK_ZIP_FILE):
	wget --directory-prefix=downloads https://nsscprodmedia.blob.core.windows.net/prod/software-and-other-downloads/sdks/nrf5/binaries/nrf5_sdk_$(NRF_SDK_VERSION).zip

downloads/boost_$(BOOST_VERSION_UNDER).tar.gz:
	wget --directory-prefix=downloads https://archives.boost.io/release/$(BOOST_VERSION)/source/boost_$(BOOST_VERSION_UNDER).tar.gz

scrub:
	rm -rf downloads
	rm -rf nRF5_$(NRF_SDK_VERSION)
	rm -rf boost_$(BOOST_VERSION_UNDER)

help:
	@echo "BOOST_VERSION       = $(BOOST_VERSION)"
	@echo "BOOST_VERSION_UNDER = $(BOOST_VERSION_UNDER)"
	@echo "NORDIC_SDK_VERSION  = $(NRF_SDK_VERSION)"
	@echo "NRF_SDK_ZIP_FILE    = $(NRF_SDK_ZIP_FILE)"
	@echo "S132_VERSION        = $(S132_VERSION)"
	@echo "S132_ZIP_FILE       = $(S132_ZIP_FILE)"
