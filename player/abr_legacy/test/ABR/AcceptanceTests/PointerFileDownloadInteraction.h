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

#ifndef __POINTER_FILE_DOWNLOAD_INTERACTION_H__
#define __POINTER_FILE_DOWNLOAD_INTERACTION_H__

#include "Interaction.h"
#include <string>

namespace abr {
namespace test {

class PointerFileDownloadInteraction : public Interaction {
public:
    PointerFileDownloadInteraction(const std::string &pointerFileURI, const int downloadResult);
    ~PointerFileDownloadInteraction();

    virtual Expectation * addToSequence(Sequence *sequence);
    void createLivePointer(const unsigned long startChunk, const unsigned long lastChunk, const int chunkDuration);
    void addSubChannel(const int rate, const int horizontalResolution, const int verticalResolution);
    void finalisePointer();
private:
    int m_downloadResult;
    std::string m_pointerFileURI;
    static const int MAX_POINTER_FILE_LENGTH = 256;
    char m_pointerFileContents[MAX_POINTER_FILE_LENGTH];
};

} //namespace test
} //namespace abr

#endif //__POINTER_FILE_DOWNLOAD_INTERACTION_H__
