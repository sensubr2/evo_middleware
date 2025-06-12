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

#ifndef __CHUNK_DOWNLOAD_INTERACTION_H__
#define __CHUNK_DOWNLOAD_INTERACTION_H__

#include "HttpContentDownload.h"
#include "Interaction.h"
#include "TsGenerator.h"
#include <string>

namespace abr {
namespace test {

class ChunkDownloadInteraction : public Interaction{
public:
    ChunkDownloadInteraction(const std::string &baseURI, const std::string &subchannel, const unsigned long chunkNumber, const ABR_DOWNLOAD_STATUS downloadResult, const TsGenerator::Detail *const ts, const int isDataDelivered, const int requestTimeout);
    ~ChunkDownloadInteraction();

    virtual Expectation * addToSequence(Sequence *sequence);
private:
    const std::string m_requestURI;
    const TsGenerator::Detail *const m_ts;
    const ABR_DOWNLOAD_STATUS m_downloadResult;
    const int m_isDataDelivered;
    const int m_requestTimeout;
};

} //namespace test
} //namespace abr

#endif //__CHUNK_DOWNLOAD_INTERACTION_H__
