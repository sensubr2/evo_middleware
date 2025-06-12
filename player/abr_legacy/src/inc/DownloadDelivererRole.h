/*
 * Copyright (c) 2014: Cisco Systems Limited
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
#ifndef DOWNLOADDELIVERROL_H
#define DOWNLOADDELIVERROL_H

#include "UnsegmentedChunk.h"

namespace legacy_abr {

namespace deliverer {

namespace paced {

/**
 * DownloadDelivererRole This template will add the download deliverer capabilities to anoter class.
 *
 */

template <typename DownloadDelivererType>
class DownloadDelivererRole {
public:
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

    /**
     * @see { BufferDeliverer::receiveOneChunk } for parameters
    */
    virtual void receiveOneChunk(porting::shared_ptr<Chunk> &chunk);

    DownloadDelivererType* self();


#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
private:
    legacy_abr::m3u8::ProcessTextRepr::hostUrlMapping m_hostUrlMapping;
#endif 

};

}

}

}
#include "DownloadDelivererRoleInline.h"

#endif // DOWNLOADDELIVERROL_H
