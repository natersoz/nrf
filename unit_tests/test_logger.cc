/**
 * @file test_logger.cc
 * @copyright (c) 2026, natersoz. Distributed under the Apache 2.0 license.
 */

#include "gtest/gtest.h"
#include "logger.h"
#include "buffer_stream.h"

#include <cstddef>
#include <string>

namespace
{
/// A buffer_stream that counts the write() calls it receives.
class counting_stream: public io::buffer_stream
{
public:
    std::size_t write(void const *buffer, std::size_t length) override
    {
        this->write_count += 1u;
        return io::buffer_stream::write(buffer, length);
    }

    std::size_t write_count = 0u;
};

/// Point the logger at a counting_stream for the duration of a test.
class logger_test: public ::testing::Test
{
protected:
    void SetUp() override
    {
        logger& logger = logger::instance();
        this->saved_os_    = logger.get_output_stream();
        this->saved_level_ = logger.get_level();
        logger.set_output_stream(this->os);
        logger.set_level(logger::level::debug);
    }

    void TearDown() override
    {
        logger& logger = logger::instance();
        if (this->saved_os_) { logger.set_output_stream(*this->saved_os_); }
        logger.set_level(this->saved_level_);
    }

    counting_stream os;

private:
    io::output_stream*  saved_os_    = nullptr;
    logger::level       saved_level_ = logger::level::warning;
};
} // anonymous namespace

// A log line is written to the output stream in one write().
TEST_F(logger_test, line_is_one_write)
{
    std::size_t const n_written =
        logger::instance().info("value: %u, name: %s", 42u, "abc");

    EXPECT_EQ(this->os.text, "info: value: 42, name: abc\n");
    EXPECT_EQ(this->os.write_count, 1u);
    EXPECT_EQ(n_written, this->os.text.size());
}

// A line longer than the line buffer is written in pieces, intact.
TEST_F(logger_test, long_line_is_intact)
{
    std::string const long_text(300u, 'x');
    logger::instance().info("%s", long_text.c_str());

    EXPECT_EQ(this->os.text, "info: " + long_text + "\n");
    EXPECT_GT(this->os.write_count, 1u);
}

// Entries below the logger level are not written.
TEST_F(logger_test, level_filters)
{
    logger::instance().set_level(logger::level::warning);
    logger::instance().info("hidden");
    logger::instance().debug("hidden");

    EXPECT_TRUE(this->os.text.empty());
    EXPECT_EQ(this->os.write_count, 0u);
}

// write_data() output is buffered as well.
TEST_F(logger_test, write_data_is_buffered)
{
    unsigned char const data[4u] = { 0x01, 0x02, 0x03, 0x04 };
    logger::instance().write_data(logger::level::info, data, sizeof(data));

    EXPECT_FALSE(this->os.text.empty());
    EXPECT_EQ(this->os.write_count, 1u);
}
