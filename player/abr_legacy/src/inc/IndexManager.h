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


#ifndef INDEXMANAGER_H
#define INDEXMANAGER_H

#include "AbrCommon.h"
#include "IndexManagerStructures.h"

namespace legacy_abr {

class IndexManager : public Allocatable {
protected:
    static const unsigned int MAX_CHECKING_SYNCBYTE_NUM = 10;
    static const unsigned int AES128CBC_BLOCKSIZE = 16;
public:
      /**
       * Constructor
       */
    IndexManager();
    /**
     * Find an index space from PAT packet to be used to write or to read 
     * @param    [IN]    packet    A point of the target packet
     * @return    Size of the free space in PAT packet
     */
    template<typename StorageType>
    unsigned short findIndexSpaceFromPATPacket(StorageType& packet);
    /**
     * Find an index space from NULL packet to be used to write or to read 
     * @param    [IN]    packet    A point of the target packet
     * @return    size of the free space in Null packet
     */
    template<typename StorageType>
    unsigned short findIndexSpaceFromNullPacket(StorageType& packet);
    /**
     * Calculate plaintext fragment id using the first 32 bits of the given chunk
     * @param    [IN]    chunk    Pointer to chunk
     * @param    [OUT]    id        Buffer to conatin id value
     */
    template<typename StorageType>
    static void getPlaintextFragmentIdentifier(const StorageType chunk, PlaintextFragment::ID& id);
    /**
     * Calculate Checksum
     * @param    [IN]    data    Source data
     * @param    [IN]    length    Length of data
     * @return    Checksum value
     */
    template<typename StorageType>
    static short getPlaintextFragmentCheckSum(const StorageType data, const unsigned short length);

protected:
    /** an index private section object. */
    IndexPrivateSection        m_privHdr;
    /** an object containing the index's data. */
    IndexData                m_idxData;
    /* the first timestamp. */
    unsigned long            m_baseTimeStamp;
};

}// abr

#include "IndexManagerInline.h"

#endif

