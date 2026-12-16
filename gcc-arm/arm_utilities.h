/**
 * @file arm_utilities.h
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * ARM Cortex-M helpers: interrupt context and priority, memory ranges and
 * debugger detection.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include "nrf_cmsis.h"

#ifdef __cplusplus
extern "C" {
#endif

/// @return bool true if called from an exception or interrupt handler.
static inline bool interrupt_context_check()
{
    return bool(SCB->ICSR & SCB_ICSR_VECTACTIVE_Msk);
}

/**
 * @return bool true if [begin, end) holds [ptr, ptr + length).
 * @param end One past the last address of the region.
 * The check is arranged so that ptr + length cannot wrap around.
 */
static inline bool is_within_range(uintptr_t   begin,
                                   uintptr_t   end,
                                   void const* ptr,
                                   size_t      length)
{
    uintptr_t const addr = reinterpret_cast<uintptr_t>(ptr);
    return (addr >= begin) and (addr <= end) and (length <= end - addr);
}

/// @return bool true if the length bytes at ptr are application RAM.
static inline bool is_valid_ram(void const *ptr, size_t length)
{
    extern uint32_t __ram_begin__;      // Linker symbols; __ram_end__ is
    extern uint32_t __ram_end__;        // one past the end of RAM.

    return is_within_range(reinterpret_cast<uintptr_t>(&__ram_begin__),
                           reinterpret_cast<uintptr_t>(&__ram_end__),
                           ptr, length);
}

/// @return bool true if the length bytes at ptr are application flash.
static inline bool is_valid_flash(void const *ptr, size_t length)
{
    extern uint32_t __flash_begin__;    // Linker symbols; __flash_end__ is
    extern uint32_t __flash_end__;      // one past the end of flash.

    return is_within_range(reinterpret_cast<uintptr_t>(&__flash_begin__),
                           reinterpret_cast<uintptr_t>(&__flash_end__),
                           ptr, length);
}

/**
 * Priorities 0, 1, 4 are reserved for use by the softdevice.
 *
 * @param irq_priority The IRQ priority to check.
 * @return bool true if the IRQ priority is not used by the softdevice;
 *              false if the IRQ priority is reserved for use by the softdevice.
 */
static inline bool interrupt_priority_is_valid(uint8_t irq_priority)
{
#if defined NRF51
    #ifdef SOFTDEVICE_PRESENT
        return (irq_priority == 1u) or (irq_priority == 3u);
    #else
        return (irq_priority < 4u);
    #endif
#else
    #ifdef SOFTDEVICE_PRESENT
        return ((irq_priority > 1u) and (irq_priority < 4u)) or
               ((irq_priority > 4u) and (irq_priority < 8u));
    #else
        return (irq_priority < 8u);
    #endif
#endif
}

/**
 * Get the ARM interrupt priority of the running ISR of execution.
 * The ARM Cortex M series Interrupt Program Status Register (IPSR)
 * returns the ISR number in bits [8:0] IPSR_ISR_Msk.
 * The return value of the IPSR ISR number is mapped as:
 *
 *     0: Thread mode      7-10: Reserved
 *     1: Reserved         11: SVCall
 *     2: NMI              12: Reserved for Debug
 *     3: HardFault        13: Reserved
 *     4: MemManage        14: PendSV
 *     5: BusFault         15: SysTick
 *     6: UsageFault       16: IRQ0.
 *
 * By subtracting 16 from the IPSR number we get back to the original Cortex
 * enum IRQn_Type. In thread mode the result is -16, which is not an IRQn_Type
 * value; @see interrupt_context_check().
 *
 * https://developer.arm.com/docs/dui0553/latest/the-cortex-m4-processor/programmers-model/core-registers
 *
 * @return IRQn_Type The IRQ number when this function is called.
 */
static inline IRQn_Type interrupt_type_get(void)
{
    uint32_t const irq_num = __get_IPSR() & IPSR_ISR_Msk;
    return (IRQn_Type) (irq_num - 16);
}

/// The value interrupt_priority_get() returns in thread mode: lower in
/// urgency than any configurable priority.
static constexpr int32_t const thread_mode_priority = (1 << __NVIC_PRIO_BITS);

/**
 * @return int32_t The priority of the running exception or interrupt:
 *         0 is the most urgent configurable priority.
 * @retval -2 NMI.
 * @retval -1 HardFault.
 * @retval thread_mode_priority Thread mode: no exception is active.
 *
 * NVIC_GetPriority() reads the System Handler Priority Registers only for
 * MemManage and above; NMI and HardFault have fixed priorities.
 */
static inline int32_t interrupt_priority_get(void)
{
    uint32_t const irq_num = __get_IPSR() & IPSR_ISR_Msk;
    switch (irq_num)
    {
    case 0u: return thread_mode_priority;
    case 2u: return -2;
    case 3u: return -1;
    default: break;
    }

    return static_cast<int32_t>(NVIC_GetPriority(interrupt_type_get()));
}

static inline bool debugger_detected(void)
{
#if defined(CoreDebug)
    return (CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk)? true : false;
#else
    return false;
#endif
}

#ifdef __cplusplus
}
#endif
