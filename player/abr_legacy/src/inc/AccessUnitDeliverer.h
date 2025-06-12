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
#ifndef __ACCESS_UNIT_DELIVERER_H__
#define __ACCESS_UNIT_DELIVERER_H__

#include "PacedDeliverer.h"
#include "ChunkTsDemux.h"
#include "AccessUnitSegment.h"
#include "SimpleFlowController.h"

namespace legacy_abr { 
    class AccessUnitDelivererTest;
namespace deliverer { 
namespace demux {

/**
 * Mark the segment provided as discontinuous.
 * For this type of segment, no discontinuity is marked. This function is provided
 * to fulfil the template.
 * @return true always (indicates that discontinuity was marked so that iteration ends).
 */
bool markSegmentDiscontinuity(AccessUnitSegment &);


/**
 * Provides the specialisation of PacedDeliverer to allow the access units to be sent to the host application.
 */
class AccessUnitDeliverer : public legacy_abr::deliverer::PacedDeliverer<AccessUnitDeliverer, AccessUnitSegment, SimpleFlowController<AccessUnitSegment> > {
    friend class legacy_abr::deliverer::PacedDeliverer<AccessUnitDeliverer, AccessUnitSegment, SimpleFlowController<AccessUnitSegment> >;
    friend class AccessUnitDelivererTest;
public:
    /**
     * Constructor
     * @see PacedDeliverer::PacedDeliverer() for arguments.
     */
    AccessUnitDeliverer(BaseSystemCounter &systemCounter, 
        BaseBandwidthPolicy &bandwidthPolicy, 
        DeliveryClock &deliveryClock, 
        BaseDeliveryQueue &deliveryQueue, 
        StreamStatistics &streamStatistics, 
        DeliveryMode &deliveryMode, 
        bool useSimpleDemux,
        DelivererCallback &callback);
    /**
     * Destructor
     */
    virtual ~AccessUnitDeliverer();
    /**
     * This is called once a complete delivery period is over.
     * A derived class may choose to hold the segments arriving through deliverSegment()
     * in a queue and dispatch in larger groups (to lessen the number of callbacks).
     */
    void dispatchSegments();
    /**
     * Deliver the segment provided.
     * Called once the deliverer is ready to deliver the data associated with the segment.
     * @return The number of bytes delivered.
     */
    unsigned long deliverSegment(const AccessUnitSegment &s);
    /**
     * Initialize the delivery clock from the segment specified.
     * @param[in] s The segment to use for initialization.
     * @param[in] flowTransitionPoint The point in the stream at whcih the flow control decided streaming could begin.
	 * @param[in] totalFirstBurstPcr The amount of PCR ticks applied to the flow transition point to account for first burst.
     */
    void initialiseDeliveryClock(const AccessUnitSegment &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr);

private:
    /**
     * @see PacedDeliverer::deliverStreamingReady().
     */
    void deliverStreamingReady(const AccessUnitSegment::LIST &s, const AccessUnitSegment::LIST::iterator &, const bool followingFlush, const bool followingEcmPsiChange);
};

} //namespace demux
} //namespace deliverer
} //namespace legacy_abr


#endif
