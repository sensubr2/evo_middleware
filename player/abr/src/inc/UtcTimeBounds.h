 /*
 * Copyright (c) 2017: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef UTCTIMEBOUNDS_H
#define UTCTIMEBOUNDS_H

#include "UtcTimeInstant.h"

namespace abr{

/**
 * @brief The UtcTimeBounds class
 * class to represent a time range.
 *
 * TODO_TechDebt: Based on BufferReceiver::UtcNavigationEventBounds - refactor so BufferReceiver uses this version (unless sync is deprecated)
 */
class UtcTimeBounds{
public:
    UtcTimeInstant m_start;
    UtcTimeInstant m_end;

    UtcTimeBounds(const UtcTimeInstant start, const UtcTimeInstant end)
        : m_start(start)
        , m_end(end)
    {}
    UtcTimeBounds(const porting::uint64_t start, const porting::uint64_t end)
        : m_start(UtcTimeInstant(start))
        , m_end(UtcTimeInstant(end))
    {}
    UtcTimeBounds(const UtcTimeBounds& other)
        : m_start(other.m_start)
        , m_end(other.m_end)
    {}
    UtcTimeBounds()
        : m_start()
        , m_end()
    {}
    /// @returns true if both bounds are valid
    bool closedBounds() const {
        return m_start.isValid() && m_end.isValid();
    }
    /// @returns true if either bounds are valid
    bool openBounds() const {
        return m_start.isValid() || m_end.isValid();
    }
    /// @returns true if neither bounds are valid
    bool unbounded() const {
        return !m_start.isValid() && !m_end.isValid();
    }

};

}

#endif // UTCTIMEBOUNDS_H
