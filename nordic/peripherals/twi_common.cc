/**
 * @file twi_common.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "twi_common.h"
#include "nrf_cmsis.h"
#include "nrf_erratas.h"
#include "project_assert.h"

void twi_pin_config(twi_gpio_config_t const* twi_gpio)
{
    ASSERT((twi_gpio->drive == gpio_drive_d1s0) or
           (twi_gpio->drive == gpio_drive_d1h0));

    ASSERT((twi_gpio->pull == gpio_pull_none) or
           (twi_gpio->pull == gpio_pull_up));

    bool const connect_pin_input = true;
    gpio_configure(twi_gpio->pin_no,
                   gpio_direction_in,
                   connect_pin_input,
                   twi_gpio->pull,
                   twi_gpio->drive,
                   gpio_sense_disable);
}

void twi_pin_release(uint32_t psel)
{
    // TWIM and TWIS share the PSEL register layout.
    static_assert(TWIM_PSEL_SCL_CONNECT_Msk == TWIS_PSEL_SCL_CONNECT_Msk);
    static_assert(TWIM_PSEL_SCL_PIN_Msk     == TWIS_PSEL_SCL_PIN_Msk);
    static_assert(TWIM_PSEL_SDA_CONNECT_Msk == TWIM_PSEL_SCL_CONNECT_Msk);
    static_assert(TWIM_PSEL_SDA_PIN_Msk     == TWIM_PSEL_SCL_PIN_Msk);

    if ((psel & TWIM_PSEL_SCL_CONNECT_Msk) == 0u)
    {
        gpio_pin_t const pin_no = static_cast<gpio_pin_t>(psel & TWIM_PSEL_SCL_PIN_Msk);
        bool const connect_pin_input = false;
        gpio_configure(pin_no,
                       gpio_direction_in,
                       connect_pin_input,
                       gpio_pull_none,
                       gpio_drive_s1s0,
                       gpio_sense_disable);
    }
}

void twi_power_cycle(void volatile* twi_registers)
{
    if (nrf52_errata_89())
    {
        uintptr_t const power_address = reinterpret_cast<uintptr_t>(twi_registers) + 0xFFCu;
        uint32_t volatile* const power = reinterpret_cast<uint32_t volatile*>(power_address);

        *power = 0u;
        (void) *power;
        *power = 1u;
    }
}

