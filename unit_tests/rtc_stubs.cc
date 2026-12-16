/**
 * @file rtc_stubs.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "rtc.h"

// Fill the logger::log_time() requirement. The tick rate is 1, not 0,
// so that anything which divides by it cannot divide by zero.
uint32_t rtc::ticks_per_second() const { return 1u; }
uint64_t rtc::get_count_extend_64() const { return 0u; }
uint64_t rtc::ticks_to_msec(uint64_t) const { return 0u; }
