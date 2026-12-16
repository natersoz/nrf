/**
 * @file project_assert.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Define the ASSERT() macro on a project specific basis and avoid
 * the use of the standard library assert().
 */

#include "project_assert.h"
#include "logger.h"

#include <cstdint>

void debugger_break(void)
{
    // ARMv7-M Debug Halting Control and Status Register; C_DEBUGEN is set
    // while a debugger is attached. Without one BKPT escalates to HardFault.
    uint32_t volatile const* const dhcsr = reinterpret_cast<uint32_t volatile*>(0xE000EDF0u);
    uint32_t const c_debugen = 1u << 0u;
    if (*dhcsr & c_debugen)
    {
        __asm("bkpt #0");
    }
}

void assertion_failed(char const*  file_name,
                      char const*  func_name,
                      size_t       line_no,
                      char const*  condition)
{
    logger& logger = logger::instance();
    logger.error("file: %s, func: %s, line: %4zu: '%s'",
                 file_name, func_name, line_no, condition);
    logger.flush();

    debugger_break();

    while (true)
    {
    }
}

void assertion_check_failed(char const*  file_name,
                            char const*  func_name,
                            size_t       line_no,
                            char const*  param_1,
                            char const*  reason,
                            char const*  param_2)
{
    logger& logger = logger::instance();
    logger.error("file: %s, func: %s, line: %4zu: failed: '%s %s %s'",
                 file_name, func_name, line_no, param_1, reason, param_2);
    logger.flush();

    debugger_break();

    while (true)
    {
    }
}
