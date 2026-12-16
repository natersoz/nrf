C++ Notes
=========

Exceptions and RTTI
-------------------
Exceptions and RTTI are disabled due to an increase of ~20% in code size.
I would love to use exceptions, however, the size increase does not justify
the code improvements.

To enable exceptions and RTTI, the flags can be found in the
`Toolchain-gcc-arm-none-eabi.cmake` file (`-fno-exceptions`, `-fno-rtti`).
The toolchain's libstdc++ provides the exception runtime (personality
routine, `__cxa_*` functions and the ARM unwinder); stubs are not needed.

Static allocation of class based objects
----------------------------------------
This is common practice in small embedded systems.
Note that C++ does not guarantee object construction order across different
translation units (aka modules, source files).

### Boost Intrusive Usage
Specifically note that where intrusive lists are statically allocated they
should not be attached to their respective lists within a constructor.
The list owner may not have been constructed at the time of the list node
attachment. No compile error will be emitted since the list has valid memory
yet is not initialized. The list node will attach to the list only to have its
state blown away when the list is constructed.

