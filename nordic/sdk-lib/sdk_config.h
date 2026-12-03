/**
 * Copyright (c) 2017 - 2017, Nordic Semiconductor ASA
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form, except as embedded into a Nordic
 *    Semiconductor ASA integrated circuit in a product or a software update for
 *    such product, must reproduce the above copyright notice, this list of
 *    conditions and the following disclaimer in the documentation and/or other
 *    materials provided with the distribution.
 *
 * 3. Neither the name of Nordic Semiconductor ASA nor the names of its
 *    contributors may be used to endorse or promote products derived from this
 *    software without specific prior written permission.
 *
 * 4. This software, with or without modification, must only be used with a
 *    Nordic Semiconductor ASA integrated circuit.
 *
 * 5. Any software provided in binary form under this license must not be reverse
 *    engineered, decompiled, modified and/or disassembled.
 *
 * THIS SOFTWARE IS PROVIDED BY NORDIC SEMICONDUCTOR ASA "AS IS" AND ANY EXPRESS
 * OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY, NONINFRINGEMENT, AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL NORDIC SEMICONDUCTOR ASA OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE
 * GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT
 * OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/**
 * Nordic SDK configuration: only the symbols the compiled SDK modules need.
 * SDK code tests most symbols with #if, where an undefined symbol reads as 0.
 * Symbols whose wanted value is that implicit 0 are left out
 * (e.g. NRF_SDH_DISPATCH_MODEL = NRF_SDH_DISPATCH_MODEL_INTERRUPT,
 * FDS_CRC_CHECK_ON_READ, FDS_CRC_CHECK_ON_WRITE).
 */

#pragma once

// Module enables
#define NRF_SDH_ENABLED                     1
#define NRF_SDH_BLE_ENABLED                 1
#define NRF_SDH_SOC_ENABLED                 1
#define NRF_FSTORAGE_ENABLED                1
#define FDS_ENABLED                         1
#define PEER_MANAGER_ENABLED                1
#define NRF_SECTION_ITER_ENABLED            1
#define NRF_STRERROR_ENABLED                1

// nrf_sdh: SoftDevice LF clock: XTAL, 20 ppm.
#define NRF_SDH_CLOCK_LF_SRC                1   // NRF_CLOCK_LF_SRC_XTAL
#define NRF_SDH_CLOCK_LF_RC_CTIV            0
#define NRF_SDH_CLOCK_LF_RC_TEMP_CTIV       0
#define NRF_SDH_CLOCK_LF_ACCURACY           7   // NRF_CLOCK_LF_ACCURACY_20_PPM

// nrf_sdh: observer priority levels
#define NRF_SDH_REQ_OBSERVER_PRIO_LEVELS    2
#define NRF_SDH_STATE_OBSERVER_PRIO_LEVELS  2
#define NRF_SDH_BLE_OBSERVER_PRIO_LEVELS    4
#define NRF_SDH_SOC_OBSERVER_PRIO_LEVELS    2

// BLE observer priorities
#define BLE_CONN_STATE_BLE_OBSERVER_PRIO    0
#define PM_BLE_OBSERVER_PRIO                1

// nrf_fstorage, using the SoftDevice backend
#define NRF_FSTORAGE_PARAM_CHECK_DISABLED   0
#define NRF_FSTORAGE_SD_QUEUE_SIZE          4
#define NRF_FSTORAGE_SD_MAX_RETRIES         8
#define NRF_FSTORAGE_SD_MAX_WRITE_SIZE      4096

// fds
#define FDS_BACKEND                         2   // NRF_FSTORAGE_SD
#define FDS_VIRTUAL_PAGES                   4
#define FDS_VIRTUAL_PAGE_SIZE               1024
#define FDS_VIRTUAL_PAGES_RESERVED          0
#define FDS_MAX_USERS                       4
#define FDS_OP_QUEUE_SIZE                   4

// peer_manager
#define PM_MAX_REGISTRANTS                  3
#define PM_FLASH_BUFFERS                    2

// Only read by a STATIC_ASSERT in security_dispatcher.c (passes for any value
// while PM_CENTRAL_ENABLED defaults to 1); the SoftDevice link count is set at
// runtime, not here.
#define NRF_SDH_BLE_CENTRAL_LINK_COUNT      2
