/**
 * @file buffer_stream.h
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#pragma once

#include "stream.h"
#include <limits>
#include <cstddef>
#include <string>

namespace io
{

/**
 * @class buffer_stream
 * Implement io::output_stream by appending to a std::string, so that tests
 * can check what was written.
 */
class buffer_stream: public io::output_stream
{
private:
    using super = io::output_stream;
public:
    using super::super;

    virtual std::size_t write(void const *buffer, size_t length) override
    {
        this->text.append(static_cast<char const*>(buffer), length);
        return length;
    }

    virtual std::size_t write_pending() const override
    {
        return 0u;
    }

    virtual std::size_t write_avail() const override
    {
        return std::numeric_limits<std::size_t>::max();
    }

    virtual void flush() override
    {
    }

    std::string text;
};

} // namespace io
