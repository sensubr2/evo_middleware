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
#ifndef SEEKPOSITION_H
#define SEEKPOSITION_H

#include "UtcTimeInstant.h"
#include "AbrCommon.h"

namespace abr{

/**
 * @brief The SeekPosition class
 * class to represent a seek position
 *
 * Seeking can be to an absolute UTC time, or relative to the asset timeline
 * These require disparate types but are mostly handled in the same way. The
 * two sets of parameters are bundled together in this class to allow the
 * seek position to be simply referenced.
 *
 */
class SeekPosition{
private:
    UtcTimeInstant m_absolutePosition;
    DurationMs m_relativePosition;
    ABR_POSITION_TYPE m_relativePositionType;

public:
    SeekPosition(const UtcTimeInstant absolutePosition)
        : m_absolutePosition(absolutePosition)
        , m_relativePosition(0)
        , m_relativePositionType(ABR_POSITION_RELATIVE)
    {}

    SeekPosition(const DurationMs relativePosition, const ABR_POSITION_TYPE positionType)
        : m_absolutePosition()
        , m_relativePosition(relativePosition)
        , m_relativePositionType(positionType)
    {}

    SeekPosition(const SeekPosition& other)
        : m_absolutePosition(other.m_absolutePosition)
        , m_relativePosition(other.m_relativePosition)
        , m_relativePositionType(other.m_relativePositionType)
    {}

    SeekPosition()
        : m_absolutePosition()
        , m_relativePosition(0)
        , m_relativePositionType(ABR_POSITION_RELATIVE)
    {}

    bool isAbsolutePosition() const { return m_absolutePosition.isValid(); }
    UtcTimeInstant getAbsolutePosition() const { return m_absolutePosition; }
    DurationMs getRelativePosition() const { return m_relativePosition; }
    ABR_POSITION_TYPE getRelativePositionType() const { return m_relativePositionType; }
    void increaseRelativePosition(const DurationMs offset) { m_relativePosition += offset; }
};

}

#endif // SEEKPOSITION_H
