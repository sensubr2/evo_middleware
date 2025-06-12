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
#ifndef DELIVERYPOINTACQUIRERINLINE_H
#define DELIVERYPOINTACQUIRERINLINE_H

#include "DeliveryPointAcquirer.h"

#include "AbrCommon.h"

namespace legacy_abr {

namespace deliverer {

template<typename FlowControllerType, typename SegmentType>
DeliveryPointAcquirer<FlowControllerType, SegmentType>::DeliveryPointAcquirer(const legacy_iso13818_1::PCR &amountOfSeekToDiscard, const int additionalBurstMs) :
    m_timeToDiscard(amountOfSeekToDiscard),
    m_additionalBurstLength(additionalBurstMs == DEPRECATED_ABR_DISABLE_BURST ? legacy_iso13818_1::PCR() : legacy_iso13818_1::PCR().fromMilliseconds(additionalBurstMs)) {
    m_deliveryClockInitPoint.invalidate();
}

template<typename FlowControllerType, typename SegmentType>
typename DeliveryPointAcquirer<FlowControllerType, SegmentType>::HandleSegmentResult DeliveryPointAcquirer<FlowControllerType, SegmentType>::handleSegment(
    const SegmentType &nextSegment,
    const SegmentType &lastSegment,
    const int approximateChunkDurationMs,
    bool &segmentIsDeliverable,
    bool segmentsContainEndOfStream) {

    HandleSegmentResult result = READY_FOR_DELIVERY;

    segmentIsDeliverable = true;

    if (m_initializationState != DELIVERING) {

        result = PROVIDE_NEXT_SEGMENT;

        if (!m_firstSeenPcr.isValid()) {
            m_firstSeenPcr = nextSegment.pcr;
            LOG_LOW("First segment PCR is " + m_firstSeenPcr.toHexString());
        }

        InitializationState stateBeforeProcessingSegment;
        do {
            stateBeforeProcessingSegment = m_initializationState;

            switch (static_cast<const InitializationState &>(m_initializationState)) {
                case DISCARDING_SEEK:
                    if (m_firstSeenPcr.isValid() && nextSegment.pcr >= m_firstSeenPcr + m_timeToDiscard) {
                        if (m_firstSeenPcr == nextSegment.pcr) {
                            LOG_LOW("No seek data to discard.");
                        } else {
                            LOG_LOW(
                                "Discarded " + m_timeToDiscard.toHexString() +
                                " PCR ticks for seek.  First deliverable segments PCR is " + nextSegment.pcr.toHexString() + ".");
                        }

                        if (m_trickModeConfiguration.m_trickModeType == DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME) {
                            LOG_LOW("I-frame trick mode. Moving from DISCARDING_SEEK to DELIVERING.");
                            m_deliveryClockInitPoint = nextSegment.pcr;
                            LOG_LOW("Delivery point starts at PCR value " + porting::lexical_cast<porting::string>(m_deliveryClockInitPoint.getValue()) + ".");
                            m_initializationState = DELIVERING;
                        } else if (m_additionalBurstLength.isValid()) {
                            m_initializationState = ACQUIRING_PCR_PTS_GAP;
                            LOG_MILESTONE("Moving from DISCARDING_SEEK to ACQUIRING_PCR_PTS_GAP.");
                        } else {
                            LOG_LOW("ABR_DISABLE_BURST is specified.  Not waiting for PCR-PTS gap.");
                            m_deliveryClockInitPoint = nextSegment.pcr;
                            LOG_LOW("Delivery point starts at PCR value " + m_deliveryClockInitPoint.toHexString() + ".");
                            LOG_MILESTONE("Moving from DISCARDING_SEEK to DELIVERING.");
                            m_initializationState = DELIVERING;
                        }
                    }
                    break;

                case ACQUIRING_PCR_PTS_GAP:
                    if (!m_flowController.getFlowTransitionPoint().isValid()) {
                        if (m_flowController.findFlowTransitionPoint(nextSegment)) {
                            m_pcrToPtsGap = m_flowController.getFlowTransitionPoint() - nextSegment.pcr;
                            LOG_LOW("PCR-PTS gap is " + porting::lexical_cast<porting::string>((m_pcrToPtsGap).toMilliseconds()) + "ms.  Waiting for transition segment.");
                        }
                    }

                    if (m_flowController.getFlowTransitionPoint().isValid()) {
                        if (m_flowController.canFlow(lastSegment.pcr, nextSegment) || segmentsContainEndOfStream) {
                            m_initializationState = ACQUIRING_BURST;
                            LOG_MILESTONE("Moving from ACQUIRING_PCR_PTS_GAP to ACQUIRING_BURST.");
                        } else {
                            result = NEED_MORE_SEGMENTS;
                            LOG_MESSAGE("PCR-PTS gap is not satisfiable in the currently segmented chunks.  Awaiting more data.  Last PCR is " + porting::lexical_cast<porting::string>(lastSegment.pcr.getValue()) + ", transition point is " + porting::lexical_cast<porting::string>(m_pcrToPtsGap.getValue()) + ".");
                        }
                    } else {
                        // No PTS in content found.  Need caller to provide next segment.
                        LOG_LOW("Presented segment is not deliverable since we could not discover video presentation time.");
                        segmentIsDeliverable = false;
                    }
                    break;

                case ACQUIRING_BURST:
                    {
                        if (!m_deliveryClockInitPoint.isValid()) {
                            m_deliveryClockInitPoint = capBurst(m_flowController.getFlowTransitionPoint() + m_additionalBurstLength, approximateChunkDurationMs);
                            if (!m_deliveryClockInitPoint.isValid()) {
                                LOG_ERROR("Delivery clock init point is invalid.");
                            }
                        }
                        if ((lastSegment.pcr >= m_deliveryClockInitPoint) || segmentsContainEndOfStream) {
                            if (m_additionalBurstLength.getValue() == 0) {
                                LOG_LOW("No additional burst configured.");
                            } else if (m_deliveryClockInitPoint < m_flowController.getFlowTransitionPoint() + m_additionalBurstLength) {
                                LOG_WARNING(
                                    "PCR-PTS gap+additional burst of " + 
                                    porting::lexical_cast<porting::string>((m_flowController.getFlowTransitionPoint() + m_additionalBurstLength - m_firstSeenPcr).toMilliseconds()) +
                                    "ms exceeds 1.5x chunk duration.  Capping total burst at " +
                                    porting::lexical_cast<porting::string>(approximateChunkDurationMs + approximateChunkDurationMs / 2) +
                                    "ms");
                            } else {
                                LOG_LOW("Data acquired for additional burst of " + porting::lexical_cast<porting::string>(m_additionalBurstLength.toMilliseconds()) + "ms.");
                            }
                            LOG_LOW("Delivery point starts at PCR value " + porting::lexical_cast<porting::string>(m_deliveryClockInitPoint.getValue()) + ".");
                            LOG_MILESTONE("Moving from ACQUIRING_BURST to DELIVERING.");
                            m_initializationState = DELIVERING;
                        } else {
                            LOG_LOW("First burst is not satisfiable in the currently segmented chunks.  Awaiting more data.");
                            result = NEED_MORE_SEGMENTS;
                        }
                    }
                    break;

                case DELIVERING:
                    result = READY_FOR_DELIVERY;
                    m_totalCalculatedBurstPcr = m_deliveryClockInitPoint - m_firstSeenPcr;
                    break;

                default:
                    // default case required for MISRA compliance - if this is an error it needs to be handled as such
                    break;
            }

        } while (stateBeforeProcessingSegment != m_initializationState);

    }

    return result;
}

template<typename FlowControllerType, typename SegmentType>
void DeliveryPointAcquirer<FlowControllerType, SegmentType>::handleMissingChunk() {
    if (m_initializationState > DISCARDING_SEEK) {
        LOG_LOW("Invalidating delivery clock because of missing chunk arrival.");
        m_deliveryClockInitPoint.invalidate();
        // If we have ABR_DISABLE_BURST specified, then the initialization state
        // should stay in delivering since we have no PCR-PTS gap or burst to 
        // find.
        if (m_additionalBurstLength.isValid()) {
            m_initializationState = ACQUIRING_PCR_PTS_GAP;
        }
        m_flowController.reset();
    }
}

template<typename FlowControllerType, typename SegmentType>
bool DeliveryPointAcquirer<FlowControllerType, SegmentType>::handleNoMoreData() {
    bool discardData = false;
    if (m_initializationState == ACQUIRING_PCR_PTS_GAP) {
        LOG_MESSAGE("Invalidating delivery clock because of no more data notification.");
        m_deliveryClockInitPoint.invalidate();
        m_flowController.reset();
        discardData = true;
    } else if (m_initializationState == ACQUIRING_BURST) {
        LOG_MILESTONE("Moving from ACQUIRING_BURST to DELIVERING following no more data notification.");
        m_totalCalculatedBurstPcr = m_deliveryClockInitPoint - m_firstSeenPcr;
        m_initializationState = DELIVERING;
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }
    return discardData;
}

template<typename FlowControllerType, typename SegmentType>
void DeliveryPointAcquirer<FlowControllerType, SegmentType>::reset() {
    LOG_LOW("Invalidating the delivery clock init point because the acquirer is being reset.");
    m_deliveryClockInitPoint.invalidate();
    m_initializationState = DISCARDING_SEEK;
    m_flowController.reset();
    legacy_iso13818_1::PCR zeroPcr(0);
    const legacy_iso13818_1::PCR totalCalculatedBurstPcr = m_totalCalculatedBurstPcr;
    *this = DeliveryPointAcquirer(zeroPcr, m_additionalBurstLength.isValid() ? m_additionalBurstLength.toMilliseconds() : DEPRECATED_ABR_DISABLE_BURST);
    m_totalCalculatedBurstPcr = totalCalculatedBurstPcr;
}

template<typename FlowControllerType, typename SegmentType>
legacy_iso13818_1::PCR DeliveryPointAcquirer<FlowControllerType, SegmentType>::getDeliveryClockInitializationPoint() const {
    return m_deliveryClockInitPoint;
}

template<typename FlowControllerType, typename SegmentType>
bool DeliveryPointAcquirer<FlowControllerType, SegmentType>::readyForDelivery() const {
    return m_initializationState == DELIVERING;
}

template<typename FlowControllerType, typename SegmentType>
legacy_iso13818_1::PCR DeliveryPointAcquirer<FlowControllerType, SegmentType>::capBurst(const legacy_iso13818_1::PCR &calculatedBurstPoint,const DurationMs approximateChunkDurationMs) {
    return calculateCappedBurstPosition(m_firstSeenPcr, calculatedBurstPoint, approximateChunkDurationMs);
}

template<typename FlowControllerType, typename SegmentType>
legacy_iso13818_1::PCR DeliveryPointAcquirer<FlowControllerType, SegmentType>::calculateCappedBurstPosition(const legacy_iso13818_1::PCR &referencePoint, const legacy_iso13818_1::PCR &calculatedBurstPoint, const DurationMs approximateChunkDurationMs) {
    //Bursts shall be capped to 1.5x the chunk duration
    legacy_iso13818_1::PCR capPoint = referencePoint + legacy_iso13818_1::PCR().fromMilliseconds(approximateChunkDurationMs + approximateChunkDurationMs / 2);
    return calculatedBurstPoint > capPoint ? capPoint : calculatedBurstPoint;
}

template<typename FlowControllerType, typename SegmentType>
const legacy_iso13818_1::PCR DeliveryPointAcquirer<FlowControllerType, SegmentType>::getTotalFirstBurstPcr() const {
    return m_totalCalculatedBurstPcr;
}

template<typename FlowControllerType, typename SegmentType>
const legacy_iso13818_1::PCR DeliveryPointAcquirer<FlowControllerType, SegmentType>::getPcrToPtsGap() {
    return m_pcrToPtsGap;
}


template<typename FlowControllerType, typename SegmentType>
void DeliveryPointAcquirer<FlowControllerType, SegmentType>::setTrickModeConfiguration(const trick_mode::TrickModeConfiguration &trickModeConfiguration) {
    m_trickModeConfiguration = trickModeConfiguration;
}


} // namespace deliverer

} // namespace abr

#endif
