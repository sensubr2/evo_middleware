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

#include "PointerFileDownloadInteraction.h"

#include "AbrCommon.h"
#include "DownloadObjectExpectation.h"
#include "FreeObjectDataExpectation.h"
#include "Sequence.h"
#include "SetRequestTimeoutExpectation.h"
#include "StatusCatcherExpectation.h"

namespace abr {
namespace test {

PointerFileDownloadInteraction::PointerFileDownloadInteraction(const std::string &pointerFileURI, const int downloadResult)
: m_downloadResult(downloadResult)
, m_pointerFileURI(pointerFileURI) {
    m_pointerFileContents[0] = 0;
}

PointerFileDownloadInteraction::~PointerFileDownloadInteraction() {
}

Expectation *PointerFileDownloadInteraction::addToSequence(Sequence *sequence) {
    DownloadObjectExpectation *pf = new DownloadObjectExpectation(m_pointerFileURI);
    pf->setReturnCode(m_downloadResult);
    const unsigned long length = ::strlen(m_pointerFileContents);
    if(length > 0) {
        pf->setData(m_pointerFileContents);
    }
    sequence->addNetworkFacingEvent(new SetRequestTimeoutExpectation(10000));
    sequence->addNetworkFacingEvent(pf);
    if(length > 0) {
        sequence->addNetworkFacingEvent(new FreeObjectDataExpectation(m_pointerFileContents));
    }
    return pf;
}

void PointerFileDownloadInteraction::createLivePointer(const unsigned long startChunk, const unsigned long lastChunk, const int chunkDuration) {
    m_pointerFileURI += "/latest.ptr";
    ::sprintf(m_pointerFileContents, 
        "1.1\r\n" \
        "AT/00/a0a\r\n" \
        "Live\r\n" \
        "%u-%u %d\r\n" \
        "0\r\n" \
        "Mon ...\r\n" \
        "\r\n", startChunk, lastChunk, chunkDuration);
}

void PointerFileDownloadInteraction::addSubChannel(const int rate, const int horizontalResolution, const int verticalResolution) {
    char tmp[64];
    ::sprintf(tmp, "%d %d %d %d\r\n", rate, rate, horizontalResolution, verticalResolution);
    ::strcat(m_pointerFileContents, tmp);
}

void PointerFileDownloadInteraction::finalisePointer() {
    ::strcat(m_pointerFileContents, "\r\n");
}

} //namespace test
} //namespace abr

