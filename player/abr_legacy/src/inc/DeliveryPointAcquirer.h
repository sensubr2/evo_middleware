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
#ifndef PACEDDELIVERERSTATEMACHINE_H
#define PACEDDELIVERERSTATEMACHINE_H

#include "DeliveryMode.h"
#include "PCR.h"
#include "Segment.h"
#include "TrickModeConfiguration.h"
#include "TSFlowController.h"

namespace legacy_abr {

namespace deliverer {

/**
 * A state machine for acquiring the delivery point and deciding when the
 * deliverer has enough data to proceed delivery.
 * The delivery point is acquired as follows:
 *  - The first pcr in the stream will be noted, state will be initialized to DISCARDING_SEEK.
 *  - The sub-chunk seek section will be discarded, state will move to ACQUIRING_PCR_PTS_GAP.
       - If a missing chunk arrived whilst discarding seek then we continue to discard anyway.
 *  - The PCR-PTS gap will be acquired and the configured burst will be added, state will move to ACQUIRING_BURST.
 *     - The delivery clock initialisation point will be noted.
 *     - If a missing chunk arrives before the burst is acquired, then the flow
 *       controller is reset and we move back to state ACQUIRING_PCR_PTS_GAP.
 *  - A segment on or later than the delivery clock initialisation point will be found, state will move to DELIVERING.
 */
template<typename FlowControllerType, typename SegmentType>
class DeliveryPointAcquirer {
    friend class DeliveryPointAcquirerTest;
public:
    /** Result enumeration for handleSegment to indicate to the caller what to do next. */
    enum HandleSegmentResult {
        /** Present the next segment in the list. */
        PROVIDE_NEXT_SEGMENT,
        /** Wait until more segments are available. */
        NEED_MORE_SEGMENTS,
        /** Delivery point has been acquired. */ 
        READY_FOR_DELIVERY
    };

    /**
     * Construct the state machine with the given amount of data to discard and the amount
     * to burst.  If the amount to burst is set to ABR_DISABLE_BURST, then the delivery 
     * point acquirer will obtain neither the PCR-PTS gap nor provide additional burst.
     * @param amountOfSeekToDiscard The amount of seek to discard in PCR ticks.
     * @param additionalBurstMs The amount of additional burst to deliver in milliseconds.
     */
    DeliveryPointAcquirer(const legacy_iso13818_1::PCR &amountOfSeekToDiscard, const int additionalBurstMs);

    /**
     * Handle a segment and use it to acquire enough data to move to delivery state.
     * @param nextSegment The segment to handle.
     * @param lastSegment The last segment available.
     * @param approximateChunkDurationMs The estimated chunk duration in milliseconds.
     * @param segmentIsDeliverable Set to false if no PTS can be found in the presented content.
     * @param segmentsContainEndOfStream Indicates that current segment queue contains an end of stream segment, so if PCR-PTS gap or burst cannot be satisfied with this queue, there is no point to wait.
     * @return Indication of what to do next.
     */
    HandleSegmentResult handleSegment(const SegmentType &nextSegment, const SegmentType &lastSegment, const int approximateChunkDurationMs, bool &segmentIsDeliverable, bool segmentsContainEndOfStream = false);

    /**
     * Handle a missing chunk arriving in the stream.
     */
    void handleMissingChunk();

    /**
     * Handle notification that no more data will be made available to satisfy
     * delivery point acquisition.
     * If we are waiting for first burst, then move to delivering.
     * For other states, move to acquiring PCR->PTS gap.
     * @return true if the current buffer set is undeliverable.
     */
    bool handleNoMoreData();

    /**
     * Reset the delivery point acquirer.
     */
    void reset();

    /**
     * Returns the clock value to initialize the delivery clock with, 
     * calculated from the stream clock, pcr-pts gap and burst.
     */
    legacy_iso13818_1::PCR getDeliveryClockInitializationPoint() const;

    /**
     * Return true if we are ready to deliver.
     * @return True if the current state is delivering.
     */
    bool readyForDelivery() const;

    /**
     * Returns the total first burst as a PCR value.
     * @return The total first burst as a PCR value.
     */
    const legacy_iso13818_1::PCR getTotalFirstBurstPcr() const;

    /**
     * Set the trick mode configuration being used.
     */
    void setTrickModeConfiguration(const trick_mode::TrickModeConfiguration &trickModeConfiguration);

    /**
     * Return the PCR to PTS gap.
     * @return The gap between the PCR and the PTS.
     */
    const legacy_iso13818_1::PCR getPcrToPtsGap();

    /** 
     * Calculate a burst duration cap given an approximate chunk duration in milliseconds.
     * @param[in] approximateChunkDurationMs The approximate chunk duration.
     * @return the capped burst duration.
     */
    legacy_iso13818_1::PCR calculateCappedBurstPosition(const legacy_iso13818_1::PCR &referencePoint, const legacy_iso13818_1::PCR &calculatedBurstPoint, const DurationMs approximateChunkDurationMs);

private:
    /** An enumeration for the various delivery states. */
    enum InitializationState {
        /** Discarding any seek at the beginning of the chunk. */
        DISCARDING_SEEK,
        /** Looking for the PCR-PTS gap in the stream. */
        ACQUIRING_PCR_PTS_GAP,
        /** Waiting for enough data to fill the buffer to satisfy first burst. */
        ACQUIRING_BURST,
        /** Beginning delivery. */
        DELIVERING
    };

    /**
     * Cap the burst period given at 1.5 chunks.
     * @param calculatedBurstPoint The PCR point that we want to burst to.
     * @param approximateChunkDurationMs The approximate chunk duration in milliseconds.
     * @return The provided burst point, capped at 1.5 chunks from the first seen pcr.
     */
    legacy_iso13818_1::PCR capBurst(const legacy_iso13818_1::PCR &calculatedBurstPoint,const DurationMs approximateChunkDurationMs);

    /** The current state of the paced deliverer. */
    Primitive<InitializationState, DISCARDING_SEEK> m_initializationState;

    /** The amount of seek PCR time to discard from the first segment presented. */
    legacy_iso13818_1::PCR m_timeToDiscard;

    /** The first seen PCR in the stream. */
    legacy_iso13818_1::PCR m_firstSeenPcr;

    /** A flow controller for acquiring the PCR-PTS delivery point. */
    FlowControllerType m_flowController;

    /** The length of the configured additional burst in milliseconds. */
    legacy_iso13818_1::PCR m_additionalBurstLength;
    
    /** The PCR value of the point which the delivery clock should start at. */
    legacy_iso13818_1::PCR m_deliveryClockInitPoint;

    /** The PCR gap between the first seen pcr and the clock intialization point. */
    legacy_iso13818_1::PCR m_totalCalculatedBurstPcr;

    /** The trick mode configuration. */
    trick_mode::TrickModeConfiguration m_trickModeConfiguration;

    /** the gap between the Pcr and Pts. */
    legacy_iso13818_1::PCR m_pcrToPtsGap;

};

} // namespace deliverer

} // namespace abr

#include "DeliveryPointAcquirerInline.h"

#endif
