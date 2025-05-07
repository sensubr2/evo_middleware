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
#include <asio/buffer.hpp>
#include <fcntl.h>

#include "Context.h"

class ResponseFifoWriter {
    Context& ctx;
    const std::string m_respFifo;
    asio::posix::stream_descriptor m_fifo;

public:
    ResponseFifoWriter(Context& ctx, std::string&& respFifo)
        : ctx(ctx)
        , m_respFifo(respFifo)
        , m_fifo(ctx.io)
    {
    }

    bool write(const std::string& resp)
    {
        if (!openFifo()) {
            return false;
        }
        return m_fifo.write_some(asio::buffer(resp)) > 0;
    }

private:
    bool openFifo()
    {
        int fd = ::open(m_respFifo.c_str(), O_WRONLY | O_NONBLOCK);

        if (fd == INVALID_FIFO_FD) {
            int err_num = errno;
            CL_LOG_CRITICAL("Error opening fifo {}, {}", m_respFifo, strerror(err_num));
            // syslog(LOG_ERR, "Error opening fifo %s, %s", m_respFifo.c_str(), strerror(err_num));
            return false;
        }

        m_fifo.assign(fd);
        return true;
    }
};
