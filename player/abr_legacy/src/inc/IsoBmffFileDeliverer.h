/*
 * Copyright (c) 2013: NDS Limited 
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

#ifndef __ISOBMFF_FILE_DELIVERER_H__
#define __ISOBMFF_FILE_DELIVERER_H__

#include "PacedDeliverer.h"
#include "SimpleFlowController.h"
#include "IsoBmffFileChunk.h"
#include "IsoBmffFileSegmenter.h"

namespace legacy_abr { 

namespace deliverer { 

namespace paced {

/** 
 * Mark the segment specified with a discontinuity in the stream itself.
 * Used by base class when starting delivery.
 * Finds the first packet with a PCR and sets the discontinuity flag on it.
 * @param[in] f The segment to mark.
 * @return true if the discontinuity was set.
 */
bool markSegmentDiscontinuity(IsoBmffFileChunk& f);

/**
 * A deliverer for downloading complete/reconstituted IsoBmff Files.  Content
 *  delivery is paced only once it reaches the live point. It supports linear
 *  download of content only (no trick mode, etc).
 */
class IsoBmffFileDeliverer : public PacedDeliverer<IsoBmffFileDeliverer,
                                                   IsoBmffFileChunk,
                                                   SimpleFlowController<IsoBmffFileChunk> > {
#ifdef _MSC_VER
    //With MS compiler extensions disabled, the simple friend definition doesn't work
    template<typename InstanceType, typename SegmentType, typename StreamDecision> friend class PacedDeliverer;
#else
    friend class PacedDeliverer<IsoBmffFileDeliverer,
                                IsoBmffFileChunk,
                                SimpleFlowController<IsoBmffFileChunk> >;
#endif

public:
    /// A typedef for the base type for this class.
    typedef PacedDeliverer<IsoBmffFileDeliverer,
                           IsoBmffFileChunk,
                           SimpleFlowController<IsoBmffFileChunk> > BaseType;

    /**
     * @see {PacedDeliverer::PacedDeliverer} for parameters.
     */
    IsoBmffFileDeliverer(SystemCounter &systemCounter,
                         BandwidthPolicy &bandwidthPolicy,
                         DeliveryClock &deliveryClock,
                         DeliveryQueue &deliveryQueue,
                         StreamStatistics &streamStatistics,
                         DeliveryMode &deliveryMode,
                         DelivererCallback &callback);

    
    virtual ~IsoBmffFileDeliverer();

    /**
     * Not used in this implementation.
     */
    void dispatchSegments();

    /**
     * Make a single delivery to the application, consisting of a complete chunk.
     */
    unsigned long deliverSegment(const IsoBmffFileChunk &s);

    /**
     * Initialise the delivery clock.  We have arrived at the live point!
     * @see PacedDeliverer::initialiseDeliveryClock() for parameter definition.
     */
    void initialiseDeliveryClock(const IsoBmffFileChunk &s,
                                 const legacy_iso13818_1::PCR &flowTransitionPoint,
                                 const legacy_iso13818_1::PCR &totalFirstBurstPcr);

    /**
     * @see {PacedDeliverer::deliverStreamingReady}.
     */
    void deliverStreamingReady(const IsoBmffFileChunk::LIST &s,
                               const IsoBmffFileChunk::LIST::iterator &i,
                               const bool followingFlush,
                               const bool followingEcmPsiChange);

protected:

private:
    /**
     * A flag to indicate if we have delivered streaming ready or not.
     *  We can't rely on the delivery point acquirer any more.
     */
    Primitive<bool> m_streamingReadyRaised;
};
 
} // namespace paced

} // namespace deliverer

} // namespace abr

#endif
