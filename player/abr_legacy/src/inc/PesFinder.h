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
#ifndef __PES_FINDER_H__
#define __PES_FINDER_H__

#include "AccessUnitFifo.h"
#include "Decoder.h"
#include "PortableObjects.h"

namespace legacy_iso13818_1 {

/**
 * Structure to hold audio data during demultiplexing.
 */
struct PES : public legacy_abr::Allocatable {
    ///The ES data
    legacy_iso13818_1::TS_PAYLOAD_PORTIONS m_data;
    ///The PTS of the ES data
    legacy_iso13818_1::PCR m_pts;
    ///The earliest PCR value associated with the data
    legacy_iso13818_1::PCR m_pcr;
    ///The expected length of the ES data (as read from the PES header).
    unsigned long m_expectedPesLength;
};

/**
 * This is used to extract ES data from PES (within TS).
 * For simply PES encapsulated access units (e.g. audio), it is sufficient to just pull
 * out the ES data for each PTS and use that without further processing.
 */
class PesFinder : public legacy_iso13818_1::Decoder, public AccessUnitFifo<PES> {
public:
    /**
     * @see legacy_iso13818_1::Decoder::handlePacket() for description.
     */
    virtual void handlePacket(const legacy_iso13818_1::TSPacket &pkt, const legacy_iso13818_1::PCR &pcr, const legacy_iso13818_1::PCR &pts);
    /**
     * @see legacy_iso13818_1::Decoder::flush() for description.
     */
    virtual void flush();
    /**
     * Called once this object has reached the end of the current PES packet.
     * Derived classes should override this method so that they can inspect the contents
     * of the PES packet with reference to the start of the next PES.
     *
     * @param[in] nextPTS The PTS value of the next PES header (marking the end of current() PES).
     */
    virtual void onCompletedPes(const legacy_iso13818_1::PCR *nextPTS);
};

} //namespace iso13818_1

#endif
