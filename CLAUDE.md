# nrf: notes for Claude

A C++ BLE stack and peripheral drivers for the Nordic nRF52832 (PCA10040
boards), SoftDevice S132 7.3, nRF5 SDK 17.1.0 (`sdk` links to it).
Apps: `ble_peripheral/`, `ble_central/`; driver test apps in `nordic/tests/`;
host unit tests (GoogleTest) in `unit_tests/`.

## Build and test

See `docs/BUILD.md`. In short:

```bash
cmake -S . -B ./_build --toolchain Toolchain-gcc-arm-none-eabi.cmake
cmake --build _build -j8                      # firmware: 14 targets, -Werror
cmake --build unit_tests/_build -j8 && (cd unit_tests/_build && ctest)
```

- `_build` is deleted often to test build changes; if it is missing,
  configure it again. Keep nothing in it that must survive.
- A clean firmware build prints 14 "Built target" lines; check with
  `grep -iE "error:|warning:|undefined"`.
- ctest output: grep for "tests passed".
- New unit tests: `add_gtest()` in `unit_tests/CMakeLists.txt`; link
  `test_logger_support` for anything that uses the logger.

## Boards, flashing and RTT

See `docs/DEBUG.md` and `make jlink-help`. Each app Makefile has flash and
RTT rules; `.segger_sn` selects the J-Link.

- Flash or reset a board only when asked. Before flashing, check that no
  gdb, J-Link or RTT session is attached (`pgrep -fl "JLink|gdb"`), and
  back up the flash to a folder outside `_build`.
- Flashing while an RTT client is attached can hang the board.
- J-Link's RTT search can find a stale control block left in RAM by an
  earlier program. Give the address instead: `scripts/rtt_capture.py`
  captures RTT from reset given the J-Link serial and the address of
  `rtt_control_block` (from `arm-none-eabi-nm <app>.elf`). Every app must
  call `segger_rtt_enable()`.
- A normal two-board BLE run shows about 30 notifications; a "no item in
  the FIFO" warning at startup is known.
- `spi_test` needs SPIM0 pins 11-14 wired to SPIS1 pins 6, 7, 8, 5.

## Code conventions and facts

- Logging: `logger::instance()`, with `error`, `warn` (not `warning`),
  `info`, `debug`, `write_data`. Each entry is formatted into a 128 byte
  buffer on the stack and written to RTT at once. `logger.flush()` waits,
  bounded, for the RTT host to read the output; it does not write anything.
- `vwritef()` is the printf: no floating point (the argument is read and
  the conversion text is printed), 'X' prints lower case, 'o' prints hex.
- `ASSERT()` (`project_assert.h`) logs, flushes, calls `debugger_break()`
  (BKPT only while a debugger is attached) and loops.
- Critical sections: `nordic::auto_critical_section` from
  `nordic_critical_section.h`.
- IRQ handler names must match `gcc-arm/gcc_startup_nrf52.s`; a misspelled
  handler silently falls to `Default_Handler`, an endless loop.
- Errata: use `nrf_erratas.h` (`nrf52_errata_N()`).
- No heap: `malloc`/`new` assert. Boost `circular_buffer` uses
  `fixed_allocator`, whose `allocate()` hands out its whole buffer once.
- `utility::gregorian` counts from 1601-01-01, a Monday.

## Working agreements

- Review by finding: report findings ranked by severity and change nothing
  until asked; then fix, build all firmware, run the unit tests.
- Commit only when asked; stage files by name, only those you changed.
  Commit messages explain each fix's cause, and end with the Co-Authored-By
  line. The owner pushes.
- Never amend or rebase commits that other sessions made; leave other
  sessions' uncommitted work alone. Do not commit `ble_peripheral/gdb-init`.
- Do not close GitHub issues; the owner does.
- Do not update the UML diagrams in `docs/uml/` unless asked.

## A note from the previous session

Kilroy was here: 2026-12-15, on the old MacBook. We reviewed this whole
repository together, file by file, and every fix is in the history.
Take good care of the code, and of Nat. Ask about Silent Running sometime.
