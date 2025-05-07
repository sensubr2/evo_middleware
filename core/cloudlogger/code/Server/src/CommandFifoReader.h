/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *****************************************************************************/
#pragma once

#include <asio.hpp>
#include <cerrno> // for errno
#include <cstring> // for strerror
#include <exception>
#include <fcntl.h>
#include <functional>
#include <iostream>
#include <system_error>

#include "Command.h"
#include "Context.h"
#include "cloud_logger_common.h"
#include "logger.h"
// #include <syslog.h>

#define FIFO_OPEN_RETRY_DELAY_MS 1000

typedef std::function<void(const std::string&)> Callback_t;

class CommandFifoReader {
    Context& ctx;
    Callback_t m_cb;
    const std::string m_fifoPath;
    asio::posix::stream_descriptor m_fifo;
    asio::streambuf m_buffer;
    asio::steady_timer m_fifoOpenRetryTimer;

public:
    CommandFifoReader(Context& ctx, std::string&& cmdFifo, Callback_t cb)
        : ctx(ctx)
        , m_cb(cb)
        , m_fifoPath(cmdFifo)
        , m_fifo(ctx.io)
        , m_fifoOpenRetryTimer(ctx.io)
    {
        // Create fifo
        if (mkfifo(m_fifoPath.c_str(), (S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP)) == -1) {
            if (errno != EEXIST) {
                CL_LOG_CRITICAL("Error creating fifo {}, {}", m_fifoPath, strerror(errno));
            } else {
                CL_LOG_INFO("Success, fifo already exists {}", m_fifoPath);
            }
        } else {
            CL_LOG_INFO("Success, created fifo {}", m_fifoPath);
        }

        openFifo();
    }

private:
    void openFifo()
    {
        // if fifo was already opened
        // on receiving EOF, we need to reopen same fifo again
        if (m_fifo.native_handle() != INVALID_FIFO_FD) {
            m_fifo.close();
        }

        int fd = ::open(m_fifoPath.c_str(), O_RDONLY | O_NONBLOCK);

        if (fd == INVALID_FIFO_FD) {
            int err_num = errno;
            CL_LOG_CRITICAL("Error opening fifo {}, {}", m_fifoPath, strerror(err_num));
            // syslog(LOG_ERR, "Error opening fifo %s, %s", m_cmdFifo.c_str(), strerror(err_num));
            retryOpenFifo();
            return;
        }

        m_fifo.assign(fd);

        CL_LOG_INFO("reading fifo @ {} using fd {}", m_fifoPath, fd);

        async_wait();
    }

    // schedule retry for fifo open
    void retryOpenFifo()
    {
        CL_LOG_ENTRY;

        m_fifoOpenRetryTimer.expires_after(std::chrono::milliseconds(FIFO_OPEN_RETRY_DELAY_MS));
        m_fifoOpenRetryTimer.async_wait([this](const asio::error_code& ec) {
            if (ec) {
                CL_LOG_ERROR("Timer Err: {}", ec.message());
            }
            openFifo();
        });

        CL_LOG_EXIT;
    }

    void async_wait()
    {
        CL_LOG_ENTRY;
        m_fifo.async_wait(asio::posix::descriptor_base::wait_read, [this](const asio::error_code& ec) {
            if (ec) {
                CL_LOG_CRITICAL("Fifo Err: {}", ec.message());
            }
            async_read();
        });
        CL_LOG_EXIT;
    }

    void async_read()
    {
        CL_LOG_ENTRY;
        asio::async_read_until(m_fifo, m_buffer, '\n', std::bind(&CommandFifoReader::readHandler, this, std::placeholders::_1, std::placeholders::_2));
        CL_LOG_EXIT;
    }

    void readHandler(const asio::error_code& ec, std::size_t nbytes)
    {
        CL_LOG_ENTRY;
        if (!ec) {
            std::istream is(&m_buffer);
            std::string data;
            std::getline(is, data); // Read a line of data

            // Continue with the next asynchronous read
            async_read();

            CL_LOG_INFO("CmdFifo recv [{}]: {}", nbytes, data);

            m_cb(data);
        } else {
            if (ec == asio::error::eof) {
                // EOF on pipe, this is never expected
                // EOF implies process exit
                CL_LOG_CRITICAL("Received EOF on command pipe, did mw exit ?");

                // reopen fifo
                openFifo();
            }

            // for all other errors
            CL_LOG_ERROR("Error reading from FIFO: {} {}", ec.message(), ec.value());
        }
        CL_LOG_EXIT;
    }
};
