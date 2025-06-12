/*
 * Copyright (c) 2013: NDS Limited 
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

/**
*******************************************************************************
 * Header associated with the ISO-BMFF Chunk class.  This class is used as an
 * anonymous container element when the IsoBmffFileDownloader is being used.
 * The IsoBmffFileSegmenter will add IsoBmffFileChunk's to the
 * AnonymousSegmentList that's pushed through the DeliveryQueue.  These
 * IsoBmffFileChunk's are then extracted by the BufferDeliverer and are pushed
 * to the host via the host API.
 *
 * @file IsoBmffFileChunk.h
 * @date February 8, 2013
 * @author Bruce Osler (brosler@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef __ISOBMFF_FILE_CHUNK_H__
#define __ISOBMFF_FILE_CHUNK_H__

#include "GroupedSegmentList.h"

namespace legacy_abr {
namespace deliverer {
namespace paced {

// Forward declaration(s)
class IsoBmffFileSegmenter;


/**
 * Class of object that allows us to push elements thorugh an
 * AnonymousSegmentList that together make up a complete IsoBmffFile.  This
 * class is only used in the IsoBmffFileDeliverer scheme.
 */
class IsoBmffFileChunk : public Segment {
public:
    /**
     * Constructure used in the creation of the elements that directly
     *  construct the final IsoBmff file.  The primary different between this
     *  constructor and the subsequent one is the fact that this type can
     *  describe an actual data buffer.
     */
    explicit IsoBmffFileChunk(unsigned char * const src,
                              const unsigned long long len,
                              const legacy_iso13818_1::PCR &now,
                              const bool newFile)
        : Segment(now, NORMAL, newFile),
          m_data(src),
          m_length(len) {}

    /**
     * Constructure used in the addition of chunk-type entries that bracket the
     *  data-carrying IsoBmffFileChunk's.  In this case, these entries will be
     *  START_CHUNK, END_CHUNK, STREAM_RETUNE, START_OF_CHUNK, etc.
     */
    explicit IsoBmffFileChunk(const TYPE t, const Segment &s)
        : Segment(s, t),
          m_data(NULL),
          m_length(0) {}

    /**
     * typedef used to export the relevant LIST type to PacedDeliverer.h
     *
     * See the routines generateSegments() and ingestSegments() for usage.
     */
    typedef GroupedSegmentList<IsoBmffFileChunk> LIST;

    /**
     * typedef used to export the relevant GENERATOR type to PacedDeliverer.h
     *
     * See the routines generateSegments() and ingestSegments() for usage.
     */
    typedef IsoBmffFileSegmenter GENERATOR;

    /**
     * simple getters
     */
    unsigned char *getData()   const { return m_data;   }
    unsigned long long getLength() const { return m_length; }

private:
    /**
     * Private variables - allows an IsoBmffFileChunk to describe a single
     *  contiguous memory buffer.
     */
    unsigned char *m_data;
    unsigned long long  m_length;
};

}   // paced
}   // deliverer
}   // abr

#endif
