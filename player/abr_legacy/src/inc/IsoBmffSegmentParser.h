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

#ifndef __ISO_BMFF_SEGMENT_PARSER_H__
#define __ISO_BMFF_SEGMENT_PARSER_H__

#include "IsoBmffFragment.h"
#include "SegmentParserBase.h"

namespace legacy_abr {

/**
 * Place-keeper for future needs.  At present the declaration of this class
 * satisfies the inheritance needs of SegmentParserBase and
 * SegmentParserPersistBase. Currently there's no need for IsoBmff to maintain
 * any persistent data.  If this changes than we'll need to add to this class.
 */
class IsoBmffSegmentParserPersist : public SegmentParserPersistBase {
public:
    /**
     * Simple constructor
     */
    IsoBmffSegmentParserPersist() {}

    /**
     * Simple destructor
     */
    ~IsoBmffSegmentParserPersist() {};

    /**
     * Return correct type for this persist data block
     */
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() { return ISO_BMFF_BOX_PAYLOAD; }

private:
};


/**
 * Segment Parser instance for DASH encapsulated IsoBmff media traffic.  This
 * method contains methods and definitions necessary to parse this data and to
 * make the extracted information available to the surrounding code in suitable
 * ways.
 */
class IsoBmffSegmentParser : public SegmentParserBase {
public:
    /**
     * Constructor
     * @param[in] initSeg shared_ptr for this seg's initSeg
     */
    IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg, legacy_abr::ChunkSegmenter &segmenter);

    /**
     * Constructor
     * @param[in] initSeg shared_ptr for this seg's initSeg
     * @param[in] persistContainer reference to the container holding persistent
     *            data for SegmentParserBase class parser objects
     */
    IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                         SegmentParserPersistContainer &persistContainer,
                         legacy_abr::ChunkSegmenter &segmenter);

    /**
     * Simple destructor
     */
    virtual ~IsoBmffSegmentParser() {};

    /// @return this instances parser type.
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() {
        return ISO_BMFF_BOX_PAYLOAD;
    }

    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData();

    /**
     * Parse the segment identified by the circularBufferEntry.
     * @param circularBufferEntry describes the region in the circularBuffer
     * containing this segment
     * @param[in] segmentInfo contains state data for this segment
     * @param[in] isValid reference to caller's isValid variable.
     * @returns bool true if a change of state has been detected.
     */
    virtual void parse(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid);

    /**
     * Return the nominal alignment for this segment type.
     */
    virtual unsigned long getPayloadAlignmentLen() {
        return 1;
    }

    /**
     * Return the underlying buffer information for this fragment
     * @param data reference to pointer into which to place the buffer address
     * @param len reference to int into which to place the buffer length
     * @param idx index of the requested buffer
     * @return bool TRUE if buffer at index #idx exists and is valid.
     */
    bool getBuffer(uint8_t *&data, uint64_t &len, uint32_t idx);

    /**
     * Return reference to the data parsed from this segment.
     */
    legacy_iso14496_12::IsoBmffFragment &parsedData() { return m_segData; }
    
private:
    legacy_iso14496_12::IsoBmffFragment m_segData;

    // Trick to keep the initSeg lingering until this parser instance is torn down
    const porting::shared_ptr<porting::vector<char> > m_initSeg;
};

}

#endif
