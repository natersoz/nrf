/* Linker script to configure memory regions. */

SEARCH_DIR(.)
GROUP(-lgcc -lc -lnosys)

__SOFTDEVICE_DATA_SIZE = 0x3000;

/* The Peer Manager keeps bonds in FDS, at the top of flash (no bootloader):
   FDS_VIRTUAL_PAGES (4) x FDS_VIRTUAL_PAGE_SIZE (1024 words) = 16 KiB,
   0x7c000 - 0x7ffff. Keep the image, including .version_info, out of it.
   Keep this in step with nordic/sdk-lib/sdk_config.h. */
__FDS_SIZE = 4 * 4096;

MEMORY
{
    FLASH (rx) : ORIGIN =    0x26000, LENGTH = 0x5a000 - __FDS_SIZE
    RAM  (rwx) : ORIGIN = 0x20000000 + __SOFTDEVICE_DATA_SIZE, LENGTH = 64K - __SOFTDEVICE_DATA_SIZE
}

SECTIONS
{
}

SECTIONS
{
    . = ALIGN(4);
    .mem_section_dummy_ram :
    {
    }

    .log_dynamic_data :
    {
        PROVIDE(__start_log_dynamic_data = .);
        KEEP(*(SORT(.log_dynamic_data*)))
        PROVIDE(__stop_log_dynamic_data = .);
    } > RAM

    .fs_data :
    {
        PROVIDE(__start_fs_data = .);
        KEEP(*(.fs_data))
        PROVIDE(__stop_fs_data = .);
    } > RAM

    .cli_sorted_cmd_ptrs :
    {
        PROVIDE(__start_cli_sorted_cmd_ptrs = .);
        KEEP(*(.cli_sorted_cmd_ptrs))
        PROVIDE(__stop_cli_sorted_cmd_ptrs = .);
    } > RAM

} INSERT AFTER .data;

SECTIONS
{
    .mem_section_dummy_rom :
    {
    }

    .sdh_soc_observers :
    {
        PROVIDE(__start_sdh_soc_observers = .);
        KEEP(*(SORT(.sdh_soc_observers*)))
        PROVIDE(__stop_sdh_soc_observers = .);
    } > FLASH

    .pwr_mgmt_data :
    {
        PROVIDE(__start_pwr_mgmt_data = .);
        KEEP(*(SORT(.pwr_mgmt_data*)))
        PROVIDE(__stop_pwr_mgmt_data = .);
    } > FLASH

    .sdh_ble_observers :
    {
        PROVIDE(__start_sdh_ble_observers = .);
        KEEP(*(SORT(.sdh_ble_observers*)))
        PROVIDE(__stop_sdh_ble_observers = .);
    } > FLASH

    .log_const_data :
    {
        PROVIDE(__start_log_const_data = .);
        KEEP(*(SORT(.log_const_data*)))
        PROVIDE(__stop_log_const_data = .);
    } > FLASH

    .sdh_req_observers :
    {
        PROVIDE(__start_sdh_req_observers = .);
        KEEP(*(SORT(.sdh_req_observers*)))
        PROVIDE(__stop_sdh_req_observers = .);
    } > FLASH

    .sdh_state_observers :
    {
        PROVIDE(__start_sdh_state_observers = .);
        KEEP(*(SORT(.sdh_state_observers*)))
        PROVIDE(__stop_sdh_state_observers = .);
    } > FLASH

    .sdh_stack_observers :
    {
        PROVIDE(__start_sdh_stack_observers = .);
        KEEP(*(SORT(.sdh_stack_observers*)))
        PROVIDE(__stop_sdh_stack_observers = .);
    } > FLASH

    .cli_command :
    {
        PROVIDE(__start_cli_command = .);
        KEEP(*(.cli_command))
        PROVIDE(__stop_cli_command = .);
    } > FLASH

} INSERT AFTER .text

INCLUDE "nrf5x_common.ld"
