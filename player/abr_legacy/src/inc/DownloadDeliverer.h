/*
 * Copyright (c) 2012: NDS Limited 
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
#ifndef DOWNLOADDELIVERER_H
#define DOWNLOADDELIVERER_H

#include "PacedDeliverer.h"
#include "SimpleFlowController.h"
#include "UnsegmentedChunk.h"
#include "UnsegmentedChunkSegmenter.h"
#include "DownloadProgress.h"
#include "DownloadDelivererRole.h"


namespace legacy_abr { 

// Forward declarations in the abr namesapce
class BufferReceiver;
class DownloadReceiver;


namespace deliverer { 

namespace paced {

/** 
 * Mark the segment specified with a discontinuity in the stream itself.
 * Used by base class when starting delivery.
 * Finds the first packet with a PCR and sets the discontinuity flag on it.
 * @param[in] f The segment to mark.
 * @return true if the discontinuity was set.
 */
bool markSegmentDiscontinuity(UnsegmentedChunk& f);

/**
 * A deliverer for downloading files only.  Content delivery is paced only once it reaches the live point.
 * It supports linear download of content only (no trick mode, etc).
 */
class DownloadDeliverer : public PacedDeliverer<DownloadDeliverer, UnsegmentedChunk, SimpleFlowController<UnsegmentedChunk> >,
                          public DownloadDelivererRole<DownloadDeliverer> {
public:
    /// A typedef for the base type for this class.
    typedef PacedDeliverer<DownloadDeliverer, UnsegmentedChunk, SimpleFlowController<UnsegmentedChunk> > BaseType;
    /// A typedef for the Rol
    typedef DownloadDelivererRole<DownloadDeliverer> DownloadImpl;
#ifdef _MSC_VER
    //With MS compiler extensions disabled, the simple friend definition doesn't work
    template<typename InstanceType, typename SegmentType, typename StreamDecision> friend class PacedDeliverer;
    template <typename DownloadDeliverer> friend class DownloadDelivererRole;
#else
    friend class  PacedDeliverer<DownloadDeliverer, UnsegmentedChunk, SimpleFlowController<UnsegmentedChunk> > ;
    friend class DownloadDelivererRole<DownloadDeliverer>;
#endif

    /**
     * @see {PacedDeliverer::PacedDeliverer} for parameters.
     */
    DownloadDeliverer(
        BaseSystemCounter &systemCounter,
        BaseBandwidthPolicy &bandwidthPolicy,
        DeliveryClock &deliveryClock,
        BaseDeliveryQueue &deliveryQueue,
        StreamStatistics &streamStatistics,
        DeliveryMode &deliveryMode,
        DelivererCallback &callback);

    /**
     * Not used in this implementation.
     */
    void dispatchSegments();

    /**
     * Make a single delivery to the application, consisting of a complete chunk.
     */
    unsigned long deliverSegment(const UnsegmentedChunk &s);

    /**
     * Initialise the delivery clock.  We have arrived at the live point!
     * @see PacedDeliverer::initialiseDeliveryClock() for parameter definition.
     */
    void initialiseDeliveryClock(const UnsegmentedChunk &s, const legacy_iso13818_1::PCR &flowTransitionPoint, const legacy_iso13818_1::PCR &totalFirstBurstPcr);

    /**
     * @see {PacedDeliverer::deliverStreamingReady}.
     */
    void deliverStreamingReady(const UnsegmentedChunk::LIST &s, const UnsegmentedChunk::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange);

    /**
     * @see {PacedDeliverer::isReadyToDeliverySegment}.
     */
    bool isReadyToDeliverSegment(const UnsegmentedChunk::LIST::iterator &s);

protected:

    /**
     * @see { BufferDeliverer::receiveOneChunk } for parameters
     */
    virtual void receiveOneChunk(porting::shared_ptr<Chunk> &chunk);

    /// The download progress structure
    porting::auto_ptr<m3u8::DownloadProgress> m_downloadProgress;

    /// A flag to indicate if we have delivered streaming ready or not.
    /// We can't rely on the delivery point acquirer any more.
    Primitive<bool,false> m_streamingReadyRaised;

    /// A boolean to record that the previous segment from persistFullSegment call was divided into parts.
    Primitive<bool,false> m_previousSegmentWasSplit;

    /// Segment index from the previous persistFullSegment call.
    Primitive<unsigned int,0> m_previousSegmentIndex;


    /**
     * hook to call the baseclass implementation
     * @see {PacedDeliverer::deliverStreamingReady}.
     */
    void doDeliverStreamingReady(const UnsegmentedChunk::LIST &s, const UnsegmentedChunk::LIST::iterator &i, const bool followingFlush, const bool followingEcmPsiChange);

    /**
     * hook to call the baseclass implementation
     * @see {PacedDeliverer::isReadyToDeliverSegmen}.
     */
    bool doIsReadyToDeliverSegment(const UnsegmentedChunk::LIST::iterator &s);

    /**
     * hook to call the baseclass implementation
     * @see {PacedDeliverer::receiveOneChunk}.
     */
    void doReceiveOneChunk(porting::shared_ptr<Chunk> &chunk);


};
 
} // namespace paced

} // namespace deliverer

} // namespace abr

#endif
