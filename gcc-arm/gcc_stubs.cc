/**
 * @file gcc_stubs.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 *
 * Replacements for C and C++ runtime functions which this project does not
 * use. There is no heap: the startup file reserves none (__HEAP_SIZE is 0).
 * Each replacement asserts, so that a use is found rather than silently
 * taking RAM between .bss and the stack.
 */

#include "project_assert.h"

#include <cerrno>
#include <cstddef>
#include <new>

extern "C" void __cxa_pure_virtual()
{
    ASSERT(0);
    while (true) {}
}

/**
 * The newlib malloc() family obtains memory with _sbrk(). The library _sbrk()
 * grows the heap from the linker symbol 'end' without any limit, into the
 * stack. Since no heap is reserved, refuse every request: malloc() then
 * returns nullptr.
 *
 * @return void* (void*)-1 with errno set to ENOMEM.
 */
extern "C" void* _sbrk(ptrdiff_t increment)
{
    (void)increment;
    ASSERT(0);
    errno = ENOMEM;
    return reinterpret_cast<void*>(-1);
}

void* operator new(std::size_t)
{
    ASSERT(0);
    while (true) {}
}

void* operator new[](std::size_t)
{
    ASSERT(0);
    while (true) {}
}

void operator delete(void*) noexcept
{
    ASSERT(0);
    while (true) {}
}

void operator delete(void*, std::size_t) noexcept
{
    ASSERT(0);
    while (true) {}
}

void operator delete[] (void*) noexcept
{
    ASSERT(0);
    while (true) {}
}

void operator delete [](void*, std::size_t) noexcept
{
    ASSERT(0);
    while (true) {}
}

namespace std
{

void __throw_bad_function_call()
{
    ASSERT(0);
    while (true) {}
}

} // namespace std
