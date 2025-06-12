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

#ifndef __DECODER_H__
#define __DECODER_H__

#include "AbrCommon.h"
#include "Chunk.h"
#include "TSPacket.h"
#include "IsoBmffBoxDefs.h"

namespace iso13818_1 {

typedef abr::porting::vector<ABR_DATA_PARTICLE> TS_PAYLOAD_PORTIONS;

/**
 * @return the number of bytes contained within the portion collection.
 */
template<typename T>
T accumulatePayloadLength(const TS_PAYLOAD_PORTIONS &portions) {
    T sum = 0;
    for(TS_PAYLOAD_PORTIONS::const_iterator n=portions.begin();n!=portions.end();++n) {
        sum = static_cast<T>(sum + (n->_dataLength));
    }
    return sum;
}

/**
 * Interface for demultiplexed data to be processed.
 */
class Decoder {
public:
    /**
     * Convert the NAL's contained in the given IsoBmff AU into a format that
     * can be relayed through to the deliverer
     * @param[in] auSamp  An IsoBmff AccessUnitSample entry
     * @param[in] chunk   The chunk used in case of IFrames
     * @param[in] pcr     The PCR value for this AU
     * @param[in] pts     The PTS value for this AU
     * @param[in] cenc    Describes the decryption of auSamp
     */
    virtual void handleIsoAu(iso14496_12::AccessUnitSample& auSamp,
                             const abr::Chunk& chunk,
                             const iso13818_1::PCR &pcr,
                             const iso13818_1::PCR &pts,
                             abr::porting::shared_ptr<iso23001_7::CENC> cenc = abr::porting::shared_ptr<iso23001_7::CENC>()) = 0;
    /**
     * Based on demux configuration, packets of a given PID shall be delivered to this method.
     * @param[in] packet        The packet to handle.
     * @param[in] pcr           The most recent PCR value (i.e. from this or previous packet).
     * @param[in] pts           If present, the PTS value IN THIS PACKET (else invalid).
     */
    virtual void handleTSPacket(const iso13818_1::TSPacket &packet, const iso13818_1::PCR &pcr, const iso13818_1::PCR &pts) = 0;

    /**
     * Flush the current access unit out of the decoder.
     */
    virtual void flush() = 0;
protected:
    /**
     * Protected destructor ensures that object cannot be destroyed directly.
     */
    virtual ~Decoder() {
    }
};

} //namespace iso13818_1

#endif //__DECODER_H__
