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
 * $Id: PuyblicationInterface.h 4700 2012-06-28 14:26:25Z mcardleo $
 */
#ifndef PUBLICATIONINTERFACE_H
#define PUBLICATIONINTERFACE_H

namespace legacy_abr {

// Forward declaration
class Chunk;

/**
 * Callback interface for the publication of downloaded content.
 */
struct PublicationInterface {

    /**
     * Handle the download of a chunk (event is fired from the ContentDownloader)
     * @param chunk A pointer to the chunk that has been downloaded
     */
    virtual void handlePublicationOfChunk(porting::shared_ptr<Chunk> chunk) = 0;

protected:

    /** 
     * Virtual destructor
     */
    virtual ~PublicationInterface() {};
};


} // namespace abr

#endif /* PUBLICATIONINTERFACE_H */

