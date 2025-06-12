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
#ifndef __SEGMENT_DELIVERER_H__
#define __SEGMENT_DELIVERER_H__

#include "TSFlowController.h"
#include "PacedDeliverer.h"
#include "Segmenter.h"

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
bool markSegmentDiscontinuity(TsSegment& f);

/**
 * Specialisation of BufferDeliverer to enable paced delivery of content to the host application.
 * 
 * The SegmentDeliverer cuts each chunk into segments on PCR boundaries. A software clock (derived from 
 * the system clock but converted to PCR units) is used to decide when to deliver each segment out to the
 * host application.
 */
class SegmentDeliverer : public PacedDeliverer<SegmentDeliverer, TsSegment, TSFlowController> {
public:
    /// A typedef for the base type for this class.
    typedef PacedDeliverer<SegmentDeliverer, TsSegment, TSFlowController> BaseType;
#ifdef _MSC_VER
    //With MS compiler extensions disabled, the simple friend definition doesn't work
    template<typename InstanceType, typename SegmentType, typename StreamDecision> friend class PacedDeliverer;
#else
    friend class PacedDeliverer<SegmentDeliverer, TsSegment, TSFlowController>;
#endif
    /**
     * Constructor
     * @see PacedDeliverer::PacedDeliverer() for arguments.
     */
    SegmentDeliverer(BaseSystemCounter &systemCounter,
                     BaseBandwidthPolicy &bandwidthPolicy,
                     DeliveryClock &deliveryClock,
                     BaseDeliveryQueue &deliveryQueue, 
                     StreamStatistics &streamStatistics, 
                     DeliveryMode &deliveryMode,
                     DelivererCallback &callback,
                     const short ptsBurstAdaptationMs,
                     const legacy_iso13818_1::PCR delayStart,
                     const unsigned long maxHandleDataDelivery);
    /**
     * Destructor
     */
    virtual ~SegmentDeliverer();

    /**
     * @see PacedDeliverer::dispatchSegments()
     */
    void dispatchSegments();
    /**
     * Deliver the segment provided.
     * Called once the deliverer is ready to deliver the data associated with the segment.
     * @return The number of bytes delivered.
     */
    unsigned long deliverSegment(const TsSegment &s);

protected:

    /**
     * @see BufferDeliverer::discardEverything().
     */
    virtual void discardEverything();
    
private:
    /// A typedef for the dispatch queue container.
    typedef porting::vector<TsSegment> DispatchQueueType;
    /**
     * @see PacedDeliverer::deliverStreamingReady().
     */
    void deliverStreamingReady(const TsSegment::LIST &s, const TsSegment::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange);
    /**
     * Initialise the delivery clock according to the burst configuration.
     * @see PacedDeliverer::initialiseDeliveryClock() for parameter definition.
     */
	virtual void initialiseDeliveryClock(const TsSegment &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr);
    /// The number of milliseconds of burst that will be added to the pcr-pts gap.
	const short m_ptsBurstAdaptationMs;
    ///The amount of time ahead of chunks changing to provide the chunk info to the host app. An invalid value means delay start is not required.
    const legacy_iso13818_1::PCR m_delayStart;
    ///Queue of segments awaiting delivery (this is to absorb bursts of data because of bad thread scheduling)
    DispatchQueueType m_dispatchQueue;
    ///Maximum size of data in bytes to be passed per handleData callback (ignored if zero) Note, this should have been rounded down to complete packets.
    const unsigned long m_maxSizePerCallback;
};

} // namespace paced
} // namespace deliverer
} // namespace abr

#endif
