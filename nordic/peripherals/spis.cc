/**
 * @file spis.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Perform transfers from the Nordic device acting as a SPI slave using DMA.
 */

#include "spis.h"
#include "spi_common.h"
#include "spis_debug.h"
#include "gpio.h"
#include "gpio_te.h"

#include "nordic_critical_section.h"

#include "nrf_cmsis.h"
#include "nrf_erratas.h"
#include "arm_utilities.h"

#include "logger.h"
#include "project_assert.h"

#include <array>
#include <iterator>
#include <limits>
#include <utility>

#if defined (NRF52840_XXAA)
static constexpr size_t const max_dma_length = std::numeric_limits<uint16_t>::max();
#else
static constexpr size_t const max_dma_length = std::numeric_limits<uint8_t>::max();
#endif

// Shortening the IRQ naming for readability. Ignore unused variable warnings.
static constexpr IRQn_Type SPIS0_IRQn = SPIM0_SPIS0_TWIM0_TWIS0_SPI0_TWI0_IRQn;   // NOLINT (clang-diagnostic-unused-const-variable)
static constexpr IRQn_Type SPIS1_IRQn = SPIM1_SPIS1_TWIM1_TWIS1_SPI1_TWI1_IRQn;   // NOLINT (clang-diagnostic-unused-const-variable)
static constexpr IRQn_Type SPIS2_IRQn = SPIM2_SPIS2_SPI2_IRQn;                    // NOLINT (clang-diagnostic-unused-const-variable)

static constexpr uint32_t spis_interrupt_mask = SPIS_INTENSET_ACQUIRED_Msk |
                                                SPIS_INTENSET_END_Msk      |
                                                0u;
/**
 * @struct spis_buffer_t
 * Provides easy conversions from uintptr_t to void* and back.
 * Keeps track of the TXD, RXD DMA buffer address and pointer.
 */
struct spis_buffer_t
{
    struct buffer_t
    {
        ~buffer_t()                          = default;
        buffer_t(buffer_t const&)            = delete;
        buffer_t(buffer_t &&)                = delete;
        buffer_t& operator=(buffer_t const&) = delete;
        buffer_t& operator=(buffer_t&&)      = delete;

        buffer_t(): address(0u), length(0u) {};

        void set(void* ptr, uint32_t len) {
            this->address = reinterpret_cast<uintptr_t>(ptr);
            this->length  = len;
        }

        void set(void const* ptr, uint32_t len) {
            this->address = reinterpret_cast<uintptr_t>(ptr);
            this->length  = len;
        }

        void set(uintptr_t addr, uint32_t len) {
            this->address = addr;
            this->length  = len;
        }

        void* get_pointer() const {
            return reinterpret_cast<void*>(this->address);
        }

        uintptr_t address;
        uint32_t  length;
    };

    ~spis_buffer_t()                               = default;
    spis_buffer_t()                                = default;
    spis_buffer_t(spis_buffer_t const&)            = delete;
    spis_buffer_t(spis_buffer_t &&)                = delete;
    spis_buffer_t& operator=(spis_buffer_t const&) = delete;
    spis_buffer_t& operator=(spis_buffer_t&&)      = delete;

    buffer_t mosi_buffer;
    buffer_t miso_buffer;
};

/**
 * @struct spis_double_buffer_t
 * The SPIS peripheral holds one buffer pair (TXD, RXD) at a time: the armed
 * buffer. One more buffer can be queued in the driver as pending; it is armed
 * once the armed buffer's transaction has ended and the SPIS has handed the
 * semaphore back to the CPU (END_ACQUIRE shortcut).
 */
struct spis_double_buffer_t
{
    /// When the armed or pending index does not refer to a buffer.
    static constexpr uint8_t buffer_index_none = std::numeric_limits<uint8_t>::max();

    ~spis_double_buffer_t()                                      = default;

    spis_double_buffer_t(spis_double_buffer_t const&)            = delete;
    spis_double_buffer_t(spis_double_buffer_t &&)                = delete;
    spis_double_buffer_t& operator=(spis_double_buffer_t const&) = delete;
    spis_double_buffer_t& operator=(spis_double_buffer_t&&)      = delete;

    spis_double_buffer_t()
    :   armed(buffer_index_none),
        pending(buffer_index_none)
    {}

    std::array<spis_buffer_t, 2u> buffer;

    /// Whether a buffer is pending; no further buffer can be queued.
    bool is_full() const { return this->pending != buffer_index_none; }

    /// The buffer index to use for the next queued buffer; not the armed one.
    uint8_t free_index() const { return (this->armed == 0u) ? 1u : 0u; }

    void reset() {
        this->armed   = buffer_index_none;
        this->pending = buffer_index_none;
    }

    /// The buffer set into the SPIS TXD, RXD registers.
    uint8_t armed;

    /// The buffer queued in the driver, waiting for the armed buffer's
    /// transaction to end.
    uint8_t pending;
};

struct spis_control_block_t
{
    ~spis_control_block_t()                                      = default;
    spis_control_block_t()                                       = delete;
    spis_control_block_t(spis_control_block_t const&)            = delete;
    spis_control_block_t(spis_control_block_t &&)                = delete;
    spis_control_block_t& operator=(spis_control_block_t const&) = delete;
    spis_control_block_t& operator=(spis_control_block_t&&)      = delete;

    spis_control_block_t(uintptr_t base_address, IRQn_Type irq_no)
    :   spis_registers(reinterpret_cast<NRF_SPIS_Type *>(base_address)),
        irq_type(irq_no),
        dma_buffer(),
        gpio_te_channel(gpio_te_channel_invalid),
        handler(nullptr),
        context(nullptr),
        ss_pin(spi_pin_not_used)
    {
    }

    /**
     * Pointer to the structure with SPIS peripheral instance registers.
     * This must be one of:
     * {NRF_SPIS0_BASE, NRF_SPIS1_BASE, NRF_SPIS2_BASE}
     * @note The instance of the registers must match the ISR found in the
     * vector table for this set of registers.
     * @example NRF_SPIS0_BASE must associate with
     *          irq_type SPIM0_SPIS0_TWIM0_TWIS0_SPI0_TWI0_IRQn whose ISR
     *          is SPIM0_SPIS0_TWIM0_TWIS0_SPI0_TWI0_IRQHandler().
     */
    NRF_SPIS_Type* const spis_registers;

    /**
     * SPIS peripheral instance IRQ number.
     * This will be one of
     * - SPIM0_SPIS0_TWIM0_TWIS0_SPI0_TWI0_IRQn,
     * - SPIM1_SPIS1_TWIM1_TWIS1_SPI1_TWI1_IRQn,
     * - SPIM2_SPIS2_SPI2_IRQn
     * @see association notes in .spis_registers above.
     */
    IRQn_Type const irq_type;

    /// User buffer interaction with DMA transfer bookkeeping structure.
    spis_double_buffer_t dma_buffer;

    /// Used to work around DMA anomaly 109; gpio_te_channel_invalid when the
    /// device does not have the anomaly.
    /// @see spis_init_dma_anomaly_109().
    gpio_te_channel_t gpio_te_channel;

    /// The user supplied callback function.
    /// When the spi transfer is complete this function is called.
    spi_event_handler_t handler;

    /// The user supplied context.
    /// This is carried by the SPI interface but not modified by the SPI driver.
    void* context;

    /// The slave select pin. Must not be set to spi_pin_not_used.
    gpio_pin_t ss_pin;
};

static void irq_handler_spis(spis_control_block_t* spis_control);
static gpio_te_channel_t spis_init_dma_anomaly_109(gpio_pin_t spis_ss_pin);
static void spis_deinit_dma_anomaly_109(gpio_te_channel_t gpio_te_channel);

#if defined SPIS0_ENABLED
static struct spis_control_block_t spis_instance_0(NRF_SPIS0_BASE, SPIS0_IRQn);
static struct spis_control_block_t* const spis_instance_ptr_0 = &spis_instance_0;

extern "C" void SPIM0_SPIS0_TWIM0_TWIS0_SPI0_TWI0_IRQHandler(void)
{
    irq_handler_spis(&spis_instance_0);
}
#else
static struct spis_control_block_t* const spis_instance_ptr_0 = nullptr;
#endif  // SPIS0_ENABLED

#if defined SPIS1_ENABLED
static struct spis_control_block_t spis_instance_1(NRF_SPIS1_BASE, SPIS1_IRQn);
static struct spis_control_block_t* const spis_instance_ptr_1 = &spis_instance_1;

extern "C" void SPIM1_SPIS1_TWIM1_TWIS1_SPI1_TWI1_IRQHandler(void)
{
    irq_handler_spis(&spis_instance_1);
}
#else
static struct spis_control_block_t* const spis_instance_ptr_1 = nullptr;
#endif  // SPIS1_ENABLED

#if defined SPIS2_ENABLED
static struct spis_control_block_t spis_instance_2(NRF_SPIS2_BASE, SPIS2_IRQn);
static struct spis_control_block_t* const spis_instance_ptr_2 = &spis_instance_2;

extern "C" void SPIM2_SPIS2_SPI2_IRQHandler(void)
{
    irq_handler_spis(&spis_instance_2);
}
#else
static struct spis_control_block_t* const spis_instance_ptr_2 = nullptr;
#endif  // SPIS2_ENABLED

static struct spis_control_block_t* const spis_instances[] =
{
    spis_instance_ptr_0,
    spis_instance_ptr_1,
    spis_instance_ptr_2,
};

/**
 * @return bool true  if the SPIS.ENABLE register is set for SPIS operation.
 *              false if the SPIS.ENABLE register is set for any other mode of
 *              operation or if it is disabled.
 */
static bool spis_is_initialized(struct spis_control_block_t const *spis_control)
{
    return spis_control->spis_registers->ENABLE ==
        (SPIS_ENABLE_ENABLE_Enabled << SPIS_ENABLE_ENABLE_Pos);
}

/**
 * @return bool true if the SPIS.ENABLE register is in use by any module
 *              {SPIM, SPIS, TWIM, TWIS}.
 *              false if the SPIS.ENABLE register is not in use.
 */
static bool spis_regs_in_use(struct spis_control_block_t const *spis_control)
{
    return bool(spis_control->spis_registers->ENABLE & SPIS_ENABLE_ENABLE_Msk);
}

static struct spis_control_block_t* spis_control_block(spi_port_t spi_port)
{
    if (spi_port < std::size(spis_instances))
    {
        return spis_instances[spi_port];
    }
    else
    {
        return nullptr;
    }
}

static void spis_clear_event_register(uint32_t volatile* spis_register)
{
    *spis_register = 0u;
    volatile uint32_t dummy = *spis_register;
    (void) dummy;
}

enum spi_result_t spis_init(spi_port_t                  spi_port,
                            struct spi_config_t const*  spi_config,
                            spi_event_handler_t         handler,
                            void*                       context)
{
    struct spis_control_block_t* const spis_control = spis_control_block(spi_port);
    ASSERT(spis_control);
    ASSERT(handler);

    ASSERT(not spis_regs_in_use(spis_control));

    ASSERT(spi_config);
    ASSERT(spi_config->ss_pin  != spi_pin_not_used);
    ASSERT(spi_config->sck_pin != spi_pin_not_used);
    ASSERT(interrupt_priority_is_valid(spi_config->irq_priority));

    spis_control->handler = handler;
    spis_control->context = context;
    spis_control->dma_buffer.reset();

    // The workaround uses up one of the GPIO TE channels.
    spis_control->gpio_te_channel =
        nrf52_errata_109() ? spis_init_dma_anomaly_109(spi_config->ss_pin)
                           : static_cast<gpio_te_channel_t>(gpio_te_channel_invalid);

    logger &logger = logger::instance();
    logger.debug("spis_init: pins: ss: %u, sck: %u, mosi: %u, miso: %u",
                spi_config->ss_pin,   spi_config->sck_pin,
                spi_config->mosi_pin, spi_config->miso_pin);

    // Note: In the NRF52 Product Specification (v1.4) SPIS states that the
    // SPIS pins must all be set as inputs prior to the enabling the peripheral.
    // See Table 71: GPIO configuration before enabling peripheral.
    // When the transaction is triggered via the SS assertion low then the SPIS
    // block controls the pin direction to output for MISO.
    // Only the SS pin gets a pull up/down configuration setting.
    gpio_configure_input(spi_config->ss_pin,
                         spi_config->input_pull,
                         gpio_sense_disable);

    gpio_configure_input(spi_config->sck_pin,
                         gpio_pull_none,
                         gpio_sense_disable);

    if (spi_config->miso_pin != spi_pin_not_used)
    {
        // See comments above: MISO pin set to input;
        // SPIS peripheral takes control on SS assertion/semaphore acquisition.
        bool const gpio_input_connect = true;
        gpio_configure(spi_config->miso_pin,
                       gpio_direction_in,
                       gpio_input_connect,
                       gpio_pull_none,
                       spi_config->output_drive,
                       gpio_sense_disable);
    }

    if (spi_config->mosi_pin != spi_pin_not_used)
    {
        gpio_configure_input(spi_config->mosi_pin,
                             gpio_pull_none,
                             gpio_sense_disable);
    }

    spis_control->spis_registers->PSEL.CSN  = spi_config->ss_pin;
    spis_control->spis_registers->PSEL.SCK  = spi_config->sck_pin;
    spis_control->spis_registers->PSEL.MISO = spi_pin_sel(spi_config->miso_pin);
    spis_control->spis_registers->PSEL.MOSI = spi_pin_sel(spi_config->mosi_pin);
    spis_control->spis_registers->CONFIG    =
        spi_configure_mode(spi_config->mode, spi_config->shift_order);

    spis_control->spis_registers->RXD.PTR    = 0u;
    spis_control->spis_registers->RXD.MAXCNT = 0u;

    spis_control->spis_registers->TXD.PTR    = 0u;
    spis_control->spis_registers->TXD.MAXCNT = 0u;

    /// @note DEF is set the same as ORC.
    spis_control->spis_registers->ORC = spi_config->orc;
    spis_control->spis_registers->DEF = spi_config->orc;

    // Clear the transfer completion event.
    spis_clear_event_register(&spis_control->spis_registers->EVENTS_END);

    // Clear the semaphore hand-off (peripheral to firmware) event.
    spis_clear_event_register(&spis_control->spis_registers->EVENTS_ACQUIRED);

    // Enable END_ACQUIRE shortcut.
    // When the END_ACQUIRE shortcut is enabled the semaphore is handed over to
    // the CPU automatically after the granted transaction has completed.
    // The CPU can update the TXPTR and RXPTR between every granted transaction.
    spis_control->spis_registers->SHORTS = SPIS_SHORTS_END_ACQUIRE_Msk;

    // Enable the SPIS peripheral.
    // The semaphore owner is read from SEMSTAT when a buffer is armed.
    spis_control->spis_registers->ENABLE =
        (SPIS_ENABLE_ENABLE_Enabled << SPIS_ENABLE_ENABLE_Pos);

    spis_control->spis_registers->INTENSET = spis_interrupt_mask;

    NVIC_SetPriority(spis_control->irq_type, spi_config->irq_priority);
    NVIC_ClearPendingIRQ(spis_control->irq_type);
    NVIC_EnableIRQ(spis_control->irq_type);

    return spi_result_success;
}

void spis_deinit(spi_port_t spi_port)
{
    struct spis_control_block_t* const spis_control = spis_control_block(spi_port);
    ASSERT(spis_control);
    ASSERT(spis_is_initialized(spis_control));

    NRF_SPIS_Type* const spis_registers = spis_control->spis_registers;

    NVIC_DisableIRQ(spis_control->irq_type);
    spis_registers->INTENCLR = spis_interrupt_mask;

    uint32_t const psel_csn  = spis_registers->PSEL.CSN;
    uint32_t const psel_sck  = spis_registers->PSEL.SCK;
    uint32_t const psel_miso = spis_registers->PSEL.MISO;
    uint32_t const psel_mosi = spis_registers->PSEL.MOSI;

    spis_registers->ENABLE = (SPIS_ENABLE_ENABLE_Disabled << SPIS_ENABLE_ENABLE_Pos);
    spis_registers->SHORTS = 0u;
    spis_clear_event_register(&spis_registers->EVENTS_END);
    spis_clear_event_register(&spis_registers->EVENTS_ACQUIRED);
    NVIC_ClearPendingIRQ(spis_control->irq_type);

    uint32_t const pin_disconnected = UINT32_MAX;
    spis_registers->PSEL.CSN  = pin_disconnected;
    spis_registers->PSEL.SCK  = pin_disconnected;
    spis_registers->PSEL.MISO = pin_disconnected;
    spis_registers->PSEL.MOSI = pin_disconnected;

    spi_pin_release(psel_csn);
    spi_pin_release(psel_sck);
    spi_pin_release(psel_miso);
    spi_pin_release(psel_mosi);

    if (spis_control->gpio_te_channel != gpio_te_channel_invalid)
    {
        spis_deinit_dma_anomaly_109(spis_control->gpio_te_channel);
        spis_control->gpio_te_channel = gpio_te_channel_invalid;
    }

    spis_control->dma_buffer.reset();
    spis_control->handler = nullptr;
    spis_control->context = nullptr;
}

/**
 * Arm the pending buffer, if there is one and the SPIS has no armed buffer.
 * Called inside a critical section.
 *
 * The buffer can be set into TXD, RXD only while the CPU holds the semaphore.
 * Otherwise the semaphore is requested; the ACQUIRED interrupt arms the buffer.
 *
 * @return bool true if the pending buffer was armed.
 */
static bool spis_arm_pending(struct spis_control_block_t* spis_control)
{
    spis_double_buffer_t& dma_buffer = spis_control->dma_buffer;
    if ((dma_buffer.pending == spis_double_buffer_t::buffer_index_none) or
        (dma_buffer.armed   != spis_double_buffer_t::buffer_index_none))
    {
        return false;
    }

    NRF_SPIS_Type* const spis_registers = spis_control->spis_registers;
    uint32_t const semaphore =
        (spis_registers->SEMSTAT & SPIS_SEMSTAT_SEMSTAT_Msk) >> SPIS_SEMSTAT_SEMSTAT_Pos;

    if (semaphore == SPIS_SEMSTAT_SEMSTAT_CPU)
    {
        spis_buffer_t const& buffer = dma_buffer.buffer[dma_buffer.pending];

        spis_registers->TXD.PTR    = buffer.miso_buffer.address;
        spis_registers->TXD.MAXCNT = buffer.miso_buffer.length;

        spis_registers->RXD.PTR    = buffer.mosi_buffer.address;
        spis_registers->RXD.MAXCNT = buffer.mosi_buffer.length;

        dma_buffer.armed   = dma_buffer.pending;
        dma_buffer.pending = spis_double_buffer_t::buffer_index_none;

        // Hand the semaphore to the SPIS for the transaction.
        spis_registers->TASKS_RELEASE = 1u;
        return true;
    }

    if (semaphore != SPIS_SEMSTAT_SEMSTAT_CPUPending)
    {
        // Free, or held by the SPIS with no armed buffer: request it.
        spis_registers->TASKS_ACQUIRE = 1u;
    }
    return false;
}

bool spis_enable_transfer(spi_port_t  spi_port,
                          void const* miso_buffer, size_t miso_length,
                          void*       mosi_buffer, size_t mosi_length)
{
    struct spis_control_block_t* const spis_control = spis_control_block(spi_port);
    ASSERT(spis_control);
    ASSERT(spis_is_initialized(spis_control));

    ASSERT(is_valid_ram(miso_buffer, miso_length));
    ASSERT(miso_length > 0u);
    ASSERT(miso_length <= max_dma_length);

    ASSERT(is_valid_ram(mosi_buffer, mosi_length));
    ASSERT(mosi_length > 0u);
    ASSERT(mosi_length <= max_dma_length);

    // Modify spis_control inside a critical section.
    nordic::auto_critical_section cs;

    spis_double_buffer_t& dma_buffer = spis_control->dma_buffer;
    logger::instance().debug("spis_enable_transfer, armed: %u, pending: %u",
                             dma_buffer.armed, dma_buffer.pending);
    if (dma_buffer.is_full())
    {
        return false;       // A buffer is armed and another is pending.
    }

    uint8_t const index = dma_buffer.free_index();
    dma_buffer.buffer[index].miso_buffer.set(miso_buffer, miso_length);
    dma_buffer.buffer[index].mosi_buffer.set(mosi_buffer, mosi_length);
    dma_buffer.pending = index;

    spis_arm_pending(spis_control);
    return true;
}

/**
 * @note Since multiple events can be pending for processing, END is handled
 * first: its transaction used the armed buffer, which must be reported before
 * the pending buffer is armed in its place.
 */
static void irq_handler_spis(spis_control_block_t* spis_control)
{
    logger &logger = logger::instance();

    // Handle the ISR in a critical section; unlocking the CS on event callbacks.
    nordic::critical_section cs;
    cs.enter();

    NRF_SPIS_Type* const spis_registers = spis_control->spis_registers;
    spis_double_buffer_t& dma_buffer = spis_control->dma_buffer;

    if (spis_registers->EVENTS_END)
    {
        spis_clear_event_register(&spis_registers->EVENTS_END);
        logger.debug("spis_irq: EVENTS_END, armed: %u, pending: %u",
                     dma_buffer.armed, dma_buffer.pending);

        if (dma_buffer.armed != spis_double_buffer_t::buffer_index_none)
        {
            // Notify the client that the armed MOSI, MISO buffers have been
            // used to complete a SPIS transfer.
            spis_buffer_t const& buffer = dma_buffer.buffer[dma_buffer.armed];
            struct spi_event_t const event = {
                .type         = spi_event_transfer_complete,
                .mosi_pointer = buffer.mosi_buffer.get_pointer(),
                .mosi_length  = spis_registers->RXD.AMOUNT,
                .miso_pointer = buffer.miso_buffer.get_pointer(),
                .miso_length  = spis_registers->TXD.AMOUNT
            };
            dma_buffer.armed = spis_double_buffer_t::buffer_index_none;

            cs.exit();
            spis_control->handler(&event, spis_control->context);
            cs.enter();
        }
    }

    // The semaphore owner is read from SEMSTAT; the event only wakes us.
    if (spis_registers->EVENTS_ACQUIRED)
    {
        spis_clear_event_register(&spis_registers->EVENTS_ACQUIRED);
    }

    if (spis_arm_pending(spis_control))
    {
        // The pending buffer is armed; the client can queue another.
        spis_buffer_t const& buffer = dma_buffer.buffer[dma_buffer.armed];
        struct spi_event_t const event = {
            .type         = spi_event_data_ready,
            .mosi_pointer = buffer.mosi_buffer.get_pointer(),
            .mosi_length  = buffer.mosi_buffer.length,
            .miso_pointer = buffer.miso_buffer.get_pointer(),
            .miso_length  = buffer.miso_buffer.length
        };

        cs.exit();
        spis_control->handler(&event, spis_control->context);
        cs.enter();
    }

    cs.exit();
}

static void gpio_te_pin_event_handler(gpio_te_channel_t gpio_te_channel,
                                      void*             context)
{
    (void)gpio_te_channel;
    (void)context;
    // This function does nothing other than provide the work around for
    // DMA anomaly 109. Provide debug output to check if the workaround is
    // enabled and working.
    logger::instance().debug("anomaly 109 event");
}

/**
 * Enable the DMA anomaly workaround
 *
 * @see http://infocenter.nordicsemi.com/pdf/nRF52_PAN_109_add_v1.1.pdf
 * System enters IDLE and stops the 64 MHz clock at the same time as the
 * peripheral that is using DMA is started. This results in the wrong data being
 * sent to the external device.
 *
 * @param spis_ss_pin       The SPIS SS pin
 * @return gpio_te_channel  The GPIO TE channel allocated to the workaround.
 */
static gpio_te_channel_t spis_init_dma_anomaly_109(gpio_pin_t spis_ss_pin)
{
    // If the application has not initialized GPIO TE, do it here.
    // A later gpio_te_init() call by the application keeps this channel.
    if (not gpio_te_is_initialized())
    {
        uint8_t const irq_priority = 7u;
        gpio_te_init(irq_priority);
    }

    // This prevents the system from entering idle (WFE) at the same time
    // that the DMA is started.
    gpio_te_channel_t const gpio_te_channel =
        gpio_te_allocate_channel_event(spis_ss_pin,
                                       gpio_te_polarity_falling,
                                       gpio_te_pin_event_handler,
                                       nullptr);
    ASSERT(gpio_te_channel != gpio_te_channel_invalid);

    gpio_te_channel_enable_event(gpio_te_channel);

    return gpio_te_channel;
}

/**
 * Release the GPIO TE channel allocated for the DMA anomaly workaround.
 * @param gpio_te_channel The GPIO TE channel to release.
 */
static void spis_deinit_dma_anomaly_109(gpio_te_channel_t gpio_te_channel)
{
    gpio_te_channel_release(gpio_te_channel);
}
