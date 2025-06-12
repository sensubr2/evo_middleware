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
#ifndef SOFTWAREPCR_H
#define SOFTWAREPCR_H

#include "AbrCommon.h"
#include "PCR.h"
#include "ValueHistory.h"

namespace legacy_abr {

/**
 * This class provides a software PCR counter which, given a source PCR, takes 
 * account of the following:
 *  - Loop points are detected and corrected, marking discontinuities.
 *  - Small PCR discontinuities are detected but not corrected.
 *  - Larger discontinuities are detected and corrected.
 * Sane PCR differences are recorded and are used to calculate sensible
 * estimates of the next PCR offset for loop points and large discontinuities.
 */
class SoftwarePCR : private porting::noncopyable, private NotAllocatable {
    friend class SoftwarePCRTest;
public:
    /**
     * Default constructor.
     */
    SoftwarePCR();

    /**
     * Converts a PCR to a normalized form, detecting and correcting some
     * discontinuities.
     * @param srcPcr The source PCR counter.
     */
    legacy_iso13818_1::PCR convertPCR(const legacy_iso13818_1::PCR &srcPcr, const legacy_iso13818_1::PCR discontinuityTolerance);

    /**
     * Notify the software PCR that a chunk has been lost.
     * The duration of lost chunks will be taken into account when detecting 
     * discontinuities in the segments that follow.
     * @param numChunks The number of chunks that have been lost.
     * @param estimatedChunkDurationMs The estimated chunk duration in milliseconds.
     */
    void notifyChunksLost(const int numChunks, const int estimatedChunkDurationMs);

    /**
     *
     */
    void reset();
private:
    /**
     * Record a sane difference in PCR values between two detected PCR's.
     * @param diff The difference in PCR ticks.
     */
    void recordPcrDifference(const legacy_iso13818_1::PCR &diff);

    /** The last pcr value received. */
    legacy_iso13818_1::PCR m_lastPcr;

    /** The offset to apply to the PCR value. */
    legacy_iso13818_1::PCR m_pcrOffset;

    /** The diff history in PCR ticks, containing 10 samples. */
    ValueHistory<legacy_iso13818_1::PCR::PCR_BASE_TYPE, 10> m_pcrDiffHistory;

    /** The total estimated duration of the chunks lost since the last PCR conversion. */
    int m_estimatedMissingChunkDurationMs;
};

} // namespace abr

#endif
