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
#ifndef ECMDETAILS_H
#define ECMDETAILS_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "AbrCommon.h"

namespace legacy_abr {

class Chunk;

/**
 * A structure to hold details of the last ECM delivered to the client.
 */
struct EcmDetails : private NotAllocatable {
    /**
     * Create a zero'd ecm detail structure.
     */
    EcmDetails();

    /**
     * Create a new ecm details structure with a time of
     * presentation, pointer to the chunk and table id.
     * @param presentationTime The time the ECM was presented to the client.
     * @param chunkPtr Pointer to the chunk that contained the ECM.
     * @param ecmTableId Table ID of the ECM.
     */
    EcmDetails(const AbsoluteTimeValue presentationTime, const Chunk *const chunkPtr, const unsigned char ecmTableId);

    /// The time at which the last ecm delay start presentation was made.
    Primitive<AbsoluteTimeValue> m_time;

    /// The chunk id the last ecm belongs to.
    const Chunk *m_chunkPtr;

    /// Table ID of the last table id.
    Primitive<unsigned char> m_tableId;
};

} // namespace abr

#endif

