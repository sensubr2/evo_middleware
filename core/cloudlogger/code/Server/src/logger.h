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
#ifndef __LOGGER_H__
#define __LOGGER_H__

#pragma once

#ifdef SPDLOG_H
#error "don't include SPDLOG header! include this header instead"
#endif

// To enable debug logs in cloudlogger uncomment below line
// #define ENABLE_DEBUGS

#ifdef ENABLE_DEBUGS
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE
#else
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_OFF
#endif

#include <sstream>
#include <syslog.h>

#include <spdlog/fmt/bin_to_hex.h>
#include <spdlog/spdlog.h>

void init_logger();

#define CL_LOG_ENTRY SPDLOG_TRACE(">> {}", __PRETTY_FUNCTION__)
#define CL_LOG_EXIT  SPDLOG_TRACE("<< {}", __PRETTY_FUNCTION__)

#define CL_LOG_TRACE    SPDLOG_TRACE
#define CL_LOG_DEBUG    SPDLOG_DEBUG
#define CL_LOG_INFO     SPDLOG_INFO
#define CL_LOG_WARN     SPDLOG_WARN
#define CL_LOG_ERROR    SPDLOG_ERROR
#define CL_LOG_CRITICAL SPDLOG_CRITICAL

// Util functions
template <typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args)
{
    return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

template <class T>
bool is_shared_equal(const std::shared_ptr<T>& lhs, const std::shared_ptr<T>& rhs)
{
    if (lhs == rhs) {
        return true;
    }
    if (lhs && rhs) {
        return *lhs == *rhs;
    }
    return false;
}

template <typename T>
inline T time_diff(const std::chrono::system_clock::time_point end, const std::chrono::system_clock::time_point start)
{
    return std::chrono::duration_cast<T>(end - start);
}

template <typename T>
inline T elapsed(const std::chrono::steady_clock::time_point& start)
{
    return std::chrono::duration_cast<T>(std::chrono::steady_clock::now() - start);
}

template <typename R, typename P>
std::string duration_string(const std::chrono::duration<R, P>& duration)
{
    std::stringstream stream;
    auto hrs = std::chrono::duration_cast<std::chrono::hours>(duration).count();
    if (hrs) {
        stream << hrs << "hrs.";
    }
    auto mins = std::chrono::duration_cast<std::chrono::minutes>(duration).count() % 60;
    if (mins) {
        stream << mins << "m.";
    }
    auto secs = std::chrono::duration_cast<std::chrono::seconds>(duration).count() % 60;
    if (secs) {
        stream << secs << "s.";
    }
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count() % 1000;
    stream << ms << "ms";
    return stream.str();
}

#endif
