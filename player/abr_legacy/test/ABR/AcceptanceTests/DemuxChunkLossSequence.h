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

#ifndef __DEMUX_CHUNK_LOSS_SEQUENCE_H__
#define __DEMUX_CHUNK_LOSS_SEQUENCE_H__

#include "Sequence.h"

namespace abr {
namespace test {

class DemuxChunkLossSequence : public Sequence {
public:
    DemuxChunkLossSequence();
    ~DemuxChunkLossSequence();

    virtual void record(const std::string &baseURI);
    virtual ABR_SESSION createSession();
private:
    //todo:
};

} //namespace test
} //namespace abr

#endif //__DEMUX_CHUNK_LOSS_SEQUENCE_H__
