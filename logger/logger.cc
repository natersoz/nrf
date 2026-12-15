/**
 * @file logger.cc
 * @copyright (c) 2018, natersoz. Distributed under the Apache 2.0 license.
 */

#include "logger.h"
#include "vwritef.h"
#include "write_data.h"

static constexpr char const error_string[]  = { 'e', 'r', 'r', 'o', 'r', ':', ' ' };
static constexpr char const warn_string[]   = { 'w', 'a', 'r', 'n', 'i', 'n', 'g', ':', ' ' };
static constexpr char const info_string[]   = { 'i', 'n', 'f', 'o', ':', ' ' };
static constexpr char const debug_string[]  = { 'd', 'e', 'b', 'u', 'g', ':', ' ' };

static constexpr char const color_reset_string[]    = { 0x1B, '[', '3', '9', ';', '4', '9', 'm' };
static constexpr char const color_red_string[]      = { 0x1B, '[', '9', '1', 'm' };
static constexpr char const color_yellow_string[]   = { 0x1B, '[', '9', '3', 'm' };

static constexpr char const new_line = '\n';

static logger logger_instance;

namespace
{
/**
 * @class line_buffer_stream
 * Collect the pieces of a log entry and write them to the logger output
 * stream in one write() when the buffer fills or on flush().
 *
 * vwritef() writes one character at a time; each write() into the RTT stream
 * is a critical section of its own. Writing a whole log line at once makes
 * the line atomic with respect to log entries written from interrupts and
 * takes far fewer critical sections.
 */
class line_buffer_stream final: public io::output_stream
{
public:
    explicit line_buffer_stream(io::output_stream& os) : os_(os) {}
    ~line_buffer_stream() override { this->flush(); }

    size_t write(void const* buffer, size_t length) override
    {
        char const* data = static_cast<char const*>(buffer);
        for (size_t index = 0u; index < length; ++index)
        {
            if (this->length_ == sizeof(this->buffer_))
            {
                this->flush();
            }
            this->buffer_[this->length_++] = data[index];
        }
        return length;
    }

    size_t write_pending() const override
    {
        return this->length_ + this->os_.write_pending();
    }

    size_t write_avail() const override
    {
        size_t const avail = this->os_.write_avail();
        return (avail > this->length_) ? (avail - this->length_) : 0u;
    }

    /// Write the buffered data to the output stream; this does not wait for
    /// the output stream to send it.
    void flush() override
    {
        if (this->length_ > 0u)
        {
            this->written_ += this->os_.write(this->buffer_, this->length_);
            this->length_   = 0u;
        }
    }

    /// @return size_t The number of bytes written to the output stream.
    size_t written() const { return this->written_; }

private:
    io::output_stream&  os_;
    char                buffer_[128u];
    size_t              length_  = 0u;
    size_t              written_ = 0u;
};
} // anonymous namespace

logger& logger::instance()
{
    return logger_instance;
}

size_t logger::error(char const *fmt, ...)
{
    size_t n_written = 0u;
    if (this->os_ != nullptr)
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(logger::level::error, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::warn(char const *fmt, ...)
{
    size_t n_written = 0u;
    if ((this->os_ != nullptr) and (this->log_level_ >= level::warning))
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(logger::level::warning, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::info(char const *fmt, ...)
{
    size_t n_written = 0u;
    if ((this->os_ != nullptr) and (this->log_level_ >= level::info))
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(logger::level::info, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::debug(char const *fmt, ...)
{
    size_t n_written = 0u;
    if ((this->os_ != nullptr) and (this->log_level_ >= level::debug))
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(logger::level::debug, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::write(level log_level, char const *fmt, ...)
{
    size_t n_written = 0u;
    if ((this->os_ != nullptr) and (this->log_level_ >= log_level))
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(log_level, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::write(char const *fmt, ...)
{
    size_t n_written = 0u;
    if (this->os_ != nullptr)
    {
        va_list args;
        va_start(args, fmt);
        n_written += this->vwrite(logger::level::always, fmt, args);
        va_end(args);
    }

    return n_written;
}

size_t logger::vwrite(logger::level log_level, char const *fmt, va_list& args)
{
    size_t n_written = 0u;
    if (this->os_ != nullptr)
    {
        if (this->log_level_ >= log_level)
        {
            line_buffer_stream line(*this->os_);
            this->write_preamble(line, log_level);
            ::vwritef(line, fmt, args);
            this->write_postamble(line, log_level);
            line.flush();
            n_written = line.written();
        }
    }

    return n_written;
}

void logger::flush()
{
    if (this->os_ != nullptr)
    {
        this->os_->flush();
    }
}

size_t logger::write_data(level             log_level,
                          void const        *data,
                          size_t            length,
                          bool              char_data,
                          io::data_prefix   prefix)
{
    size_t n_written = 0u;
    if ((this->os_ != nullptr) and (this->log_level_ >= log_level))
    {
        line_buffer_stream line(*this->os_);
        io::write_data(line, data, length, char_data, prefix);
        line.flush();
        n_written = line.written();
    }

    return n_written;
}

size_t logger::write_data(level                 log_level,
                          void const volatile   *data,
                          size_t                length,
                          bool                  char_data,
                          io::data_prefix       prefix)
{
    return this->write_data(
        log_level, const_cast<void const*>(data), length, char_data, prefix);
}

size_t logger::log_time(io::output_stream& os)
{
    if (this->rtc_)
    {
        uint64_t const timer_ticks = this->rtc_->get_count_extend_64();
        uint64_t const timer_msec  = this->rtc_->ticks_to_msec(timer_ticks);

        return ::writef(os, "%6llu.%03llu ",
                        timer_msec / 1000u, timer_msec % 1000u);
    }

    return 0u;
}

size_t logger::write_preamble(io::output_stream& os, logger::level log_level)
{
    size_t n_written = this->log_time(os);

    switch (log_level)
    {
    case logger::level::error:
        n_written += os.write(color_red_string,
                                      sizeof(color_red_string));
        n_written += os.write(error_string, sizeof(error_string));
        break;

    case logger::level::warning:
        n_written += os.write(color_yellow_string,
                                      sizeof(color_yellow_string));
        n_written += os.write(warn_string, sizeof(warn_string));
        break;

    case logger::level::info:
        n_written += os.write(info_string, sizeof(info_string));
        break;

    case logger::level::debug:
        n_written += os.write(debug_string, sizeof(debug_string));
        break;

    default:
        break;
    }

    return n_written;
}

size_t logger::write_postamble(io::output_stream& os, logger::level log_level)
{
    size_t n_written = 0u;
    switch (log_level)
    {
    case logger::level::error:
    case logger::level::warning:
        n_written += os.write(color_reset_string,
                                      sizeof(color_reset_string));
        n_written += os.write(&new_line, sizeof(new_line));
        break;

    default:
        n_written += os.write(&new_line, sizeof(new_line));
        break;
    }

    return n_written;
}
