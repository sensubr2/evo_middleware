/*
 * Copyright (c) 2011: NDS Limited 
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
#include "AbrCommon.h"

#include "SoftwarePCR.h"

namespace legacy_abr {

template<typename T>
static T distance(const T &v1, const T &v2) {
    return v1 > v2 ?
        v1 - v2 :
        v2 - v1;
}

SoftwarePCR::SoftwarePCR() :
    m_pcrOffset(0),
    m_estimatedMissingChunkDurationMs(0) {
}

void SoftwarePCR::reset() {
    m_pcrOffset = legacy_iso13818_1::PCR(0);
    m_estimatedMissingChunkDurationMs = 0;
    m_pcrDiffHistory.clear();
    m_lastPcr.invalidate();
}

legacy_iso13818_1::PCR SoftwarePCR::convertPCR(const legacy_iso13818_1::PCR &srcPcr, const legacy_iso13818_1::PCR discontinuityTolerance) {

    // Constant for jump in PCR value considered to be worth correcting.
    static const legacy_iso13818_1::PCR discontinuityJumpTolerance(legacy_iso13818_1::PCR().fromMilliseconds(3000));

    if (srcPcr.isValid()) {
        if (m_lastPcr.isValid()) {
            // The estimated last pcr is the last seen pcr value + the estimated elapsed pcr time during missed chunks.
            const legacy_iso13818_1::PCR estimatedLastPcr = m_lastPcr + legacy_iso13818_1::PCR().fromMilliseconds(m_estimatedMissingChunkDurationMs);
            // calculate the distance between the source pcr and the estimated last pcr.
            const legacy_iso13818_1::PCR pcrDiff = distance(srcPcr, estimatedLastPcr);

            if (pcrDiff > discontinuityJumpTolerance) {
                LOG_MESSAGE(
                    "PCR discontinuity detected and corrected.  Offset was " + porting::lexical_cast<porting::string>(pcrDiff.toMilliseconds()) + 
                    "ms " +
                    (srcPcr < estimatedLastPcr ? "backwards" : "forwards") + 
                    ". m_lastPcr=" + m_lastPcr.toHexString() + 
                    ", srcPcr=" + srcPcr.toHexString() + 
                    ", estimatedMissingChunkDurationMs=" + porting::lexical_cast<porting::string>(m_estimatedMissingChunkDurationMs));
                // Handle discontinuity with large jump forwards/backwards.
                if (srcPcr < estimatedLastPcr) {
                    // Clock went backwards.
                    m_pcrOffset += pcrDiff;
                } else {
                    // Clock went forwards.
                    m_pcrOffset -= pcrDiff;
                }

                // Advance a normal PCR tick.
                m_pcrOffset += legacy_iso13818_1::PCR(m_pcrDiffHistory.getAverage());

           } else if (pcrDiff > discontinuityTolerance) {
                // We need to support backward jump tolerance for two reasons:
                //  - PCR jolt between subchannel changes should not be corrected, else we'll slowly gobble up our buffer.
                //  - We may over estimate how long a missing chunk duration should have lasted and need to rewind the clock a few milliseconds.
                // For small discontinuities we'll do nothing.  However, it's friendly to log that we saw a discontinuity so we can demistify 
                // any other strange events around the same time.
                LOG_MESSAGE(
                    "PCR discontinuity detected but not corrected.  Offset was " + porting::lexical_cast<porting::string>(pcrDiff.toMilliseconds()) + 
                    "ms " +
                    (srcPcr < estimatedLastPcr ? "backwards" : "forwards") + 
                    ". m_lastPcr=" + m_lastPcr.toHexString() + 
                    ", srcPcr=" + srcPcr.toHexString() + 
                    ", estimatedMissingChunkDurationMs=" + porting::lexical_cast<porting::string>(m_estimatedMissingChunkDurationMs));

            } else if (!m_estimatedMissingChunkDurationMs) {
                // Looks sane.  Record PCR difference.
                recordPcrDifference(pcrDiff);
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }
        }
        m_lastPcr = srcPcr;
    }
    m_estimatedMissingChunkDurationMs = 0;
    
    return srcPcr.isValid() ? legacy_iso13818_1::PCR(m_lastPcr + m_pcrOffset) : srcPcr;
}

void SoftwarePCR::notifyChunksLost(const int numChunks, const int estimatedChunkDurationMs) {
    m_estimatedMissingChunkDurationMs += numChunks * estimatedChunkDurationMs;
}

void SoftwarePCR::recordPcrDifference(const legacy_iso13818_1::PCR &diff) {
    // Ignore zero differences.  This indicates a repeated PCR value.
    if (diff.getValue() != 0) {
        m_pcrDiffHistory.add(diff.getValue());
    }
}

} // namespace legacy_abr
