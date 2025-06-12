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

#include "ChunkDownloadInteraction.h"
#include "DemuxChunkLossSequence.h"
#include "MockCallbacks.h"
#include "PointerFileDownloadInteraction.h"

namespace abr {
namespace test {

DemuxChunkLossSequence m_singleton;

DemuxChunkLossSequence::DemuxChunkLossSequence() : Sequence("Demux chunk loss") {
}

DemuxChunkLossSequence::~DemuxChunkLossSequence() {
}

ABR_SESSION DemuxChunkLossSequence::createSession() {
	ABR_SESSION_CONFIG conf;
	memset(&conf, 0, sizeof(conf));
	conf._userData = (ABR_USER_DATA)this;
    return ::AbrCreateSession(demuxCall, conf);
}

void DemuxChunkLossSequence::record(const std::string &baseURI) {
    TsGenerator generator;
    PointerFileDownloadInteraction *pf = new PointerFileDownloadInteraction(baseURI, ABR_DOWNLOAD_COMPLETE);
    pf->createLivePointer(0, 5, 2000);
    pf->addSubChannel(300, 0, 0);
    pf->finalisePointer();
    chain() 
        << pf
        << new ChunkDownloadInteraction(baseURI, "300", 1, ABR_DOWNLOAD_COMPLETE, generator.generate(2000, 300, 2, 0), 1, 4000);
}

} //namespace test
} //namespace abr

