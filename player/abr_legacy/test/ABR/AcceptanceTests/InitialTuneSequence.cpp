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

#include "CancelDownloadExpectation.h"
#include "ChunkDownloadInteraction.h"
#include "DownloadCyclicObjectExpectation.h"
#include "InitialTuneSequence.h"
#include "PointerFileDownloadInteraction.h"
#include "SetRequestTimeoutExpectation.h"
#include "StreamingReadyExpectation.h"
#include "TsGenerator.h"

namespace abr {
namespace test {

InitialTuneSequence m_singleton;

InitialTuneSequence::InitialTuneSequence() 
: Sequence("Initial tuning") {
}

InitialTuneSequence::~InitialTuneSequence() {
}

void InitialTuneSequence::record(const std::string &baseURI) {
    PointerFileDownloadInteraction *pf = new PointerFileDownloadInteraction(baseURI, ABR_DOWNLOAD_COMPLETE);

    pf->createLivePointer(0, 5, 2000);
    pf->addSubChannel(300, 480, 240);
    pf->finalisePointer();

    TsGenerator generator;

    //passing info is only safe whilst pointers are compared ... when more validation is added
    //this needs to become a member of something to ensure its lifetime is correct
    ABR_CHUNK_INFO info;

    chain() 
        << pf //pointer file download
        << new TrivialInteraction<true, StreamingReadyExpectation>(new StreamingReadyExpectation(&info)) //handle streaming start notification
        ;

    for(unsigned long n = 1;n<6;++n) {
        //download chunks 1 to 6 but only the first 3 are delivered (the last 3 are buffered and then
        //discarded when stop is called).
        chain() << new ChunkDownloadInteraction(baseURI, "300", n, ABR_DOWNLOAD_COMPLETE, 
            generator.generate(2000, 300), 4 - n, (n == 1) ? 4000 : 1960);
    }
    //instruct the sequence to call stop on the app thread just before the start of the 4th chunk
    //stop results in the download of the next chunk being cancelled
    chain() << new ChunkDownloadInteraction(baseURI, "300", 6, ABR_DOWNLOAD_CANCELLED, 0, 0, 4000);
}

} //namespace test
} //namespace abr

