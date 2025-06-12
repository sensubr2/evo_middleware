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

#include "BrutalChannelChangeSequence.h"
#include "ChunkDownloadInteraction.h"
#include "PointerFileDownloadInteraction.h"
#include "StreamingReadyExpectation.h"
#include "TsGenerator.h"

namespace abr {
namespace test {

BrutalChannelChangeSequence m_singleton;

BrutalChannelChangeSequence::BrutalChannelChangeSequence() 
: Sequence("Brutal channel change") {
}

BrutalChannelChangeSequence::~BrutalChannelChangeSequence() {
}

void BrutalChannelChangeSequence::record(const std::string &baseURI) {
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

    for(unsigned long n = 1;n<=5;++n) {
        chain() << new ChunkDownloadInteraction(baseURI, "300", n, ABR_DOWNLOAD_COMPLETE, generator.generate(2000, 300), 1, n > 1 ? 3960 : 4000);//download chunk 1-5
    }
}

} //namespace test
} //namespace abr

