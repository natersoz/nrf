/**
 * @file gcc_stubs.cc
 */

#include "project_assert.h"
#include <new>

extern "C" void __cxa_pure_virtual()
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
