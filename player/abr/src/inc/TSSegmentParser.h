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

#ifndef __TS_SEGMENT_PARSER_H__
#define __TS_SEGMENT_PARSER_H__

#include "StreamAnalysisData.h"
#include "SegmentParserBase.h"
#include "ContiguousBuffer.h"

namespace abr {

/**
 * This class contains persistent data needed by a TSSegmentParser instance.
 * Currently the basic issue being solved with this data is that of a PAT/PMT
 * cache whereby the parser can detect when PMT/PAT transitions occur.  When
 * either the PMT or PAT checksum changes from one segment to the next, the new
 * PID data needs to be extracted and the cache refreshed.
 */
class TSSegmentParserPersist : public SegmentParserPersistBase {
public:
    /**
     * Simple constructor
     */
    TSSegmentParserPersist() : streamCollection() {}

    /**
     * Simple destructor
     */
    virtual ~TSSegmentParserPersist() {};

    /**
     * Return correct type for this persist data block
     */
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() { return TS_PAYLOAD; }
    
    /// The checksum of the last PMT.
    Primitive <int, 0> lastPmtChecksum;

    /// The checksum of the last PAT.
    Primitive <int, 0> lastPatChecksum;

    /**
     * A structure to hold information about all TS's and whether it should be
     * used by the host app.  NOTE that this is really only useful and/or used
     * by the TsDemux Segmenter.
     */
    porting::vector<ABR_STREAM_DETAIL> streamCollection;

    Primitive<bool, false> m_selectedStreamsUpdated;

    Primitive<bool, false> m_availableStreamsUpdated;

    Primitive<uint16_t, iso13818_1::INVALID_PID> m_audioPid;

    Primitive<uint16_t, iso13818_1::INVALID_PID> m_videoPid;

private:
};


/**
 * Segment Parser instance for TS encapsulated media traffic.  This method
 * contains methods and definitions necessary to parse this data and to make the
 * extracted information available to the surrounding code in suitable ways.
 */
class TSSegmentParser : public SegmentParserBase {
private:
    enum EntryContainsInitSection {
        INIT_SEGMENT,
        MEDIA_SEGMENT_WITH_INIT_SECTION,
        MEDIA_SEGMENT_WITHOUT_INIT_SECTION
    };
public:
    /**
     * Simple Constructor (for test)
     */
    TSSegmentParser(abr::ChunkSegmenter &segmenter);

    /**
    * Constructor
    * @param[in] persistContainer reference to the container holding persistent data for
    *            SegmentParserBase class parser objects
    * @param[in] segmenter reference to the segmenter
    */
    TSSegmentParser(SegmentParserPersistContainer &persistContainer, abr::ChunkSegmenter &segmenter);

    /**
     * Constructor
     * @param[in] persistContainer reference to the container holding persistent data for
     *            SegmentParserBase class parser objects
     * @param[in] segmenter  to the segmenter
     * @param[in] initSeg the initialization section of the segment
     */
    TSSegmentParser(SegmentParserPersistContainer &persistContainer, abr::ChunkSegmenter &segmenter, porting::shared_ptr<porting::vector<char> > initSeg);

    /**
     * Simple destructor
     */
    virtual ~TSSegmentParser() {};

    /// @return this instances parser type.
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() {
        return TS_PAYLOAD;
    }

    /**
     * Virtual method to construct a per-segment-type persistent data object
     * @return shared_ptr to the persistent data block associated with the
     *         TSSegmentParser class objects
     */
    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData();

    /**
     * Parse the segment identified by the circularBufferEntry and the 
     * initialization segment if present.
     * @param circularBufferEntry describes the region in the circularBuffer
     * containing this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    virtual void parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool isFirstSegment);

    /**
     * Parse only one segment identified by the circularBufferEntry.
     * @param circularBufferEntry describes the region in the circularBuffer
     * containing this segment
     * @param[in] entryContainsInitSection Shows if this buffer contains the initialization section
     * @param[in] cb is the continuous buffer that contains the initialization section 
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    void parseSegment(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
        EntryContainsInitSection entryContainsInitSection,
        porting::shared_ptr<ContiguousBuffer>& cb,
        ABR_CHUNK_INFO &segmentInfo,
        bool &isValid,
        bool isFirstSegment);

    /**
     * @return returns the alignment requirement for this payload type - which
     * for TS Packets is the TS_PACKET_SIZE - or 188 bytes.
     */
    virtual unsigned long getPayloadAlignmentLen() {
        return iso13818_1::TS_PACKET_SIZE;
    }

    /**
     * @return searches the local streamCollection vector for video and audio
     * entries and returns references to the relevant ID's.
     */
    virtual unsigned char getEcmTableId() const {
        return m_ecmTableId;
    };

    /** See SegmentParserBase.h for details */
    virtual void setDetails(porting::vector<ABR_STREAM_DETAIL>& allStreams);

    /** See SegmentParserBase.h for details */
    virtual porting::vector<ABR_STREAM_DETAIL> getDetails();

    /** See SegmentParserBase.h for details */
    virtual bool availabilityHasChanged() {
        return getPersistData().m_availableStreamsUpdated;
    }

    /**
     * Return a pointer to the persistent data block associated with this
     * TS segmenter
     */
    TSSegmentParserPersist &getPersistData();

private:
    /**
     * Locates the program information in the current chunk.
     * The following information is extracted and stored:
     *  - Offset in bytes of PAT is placed in m_patByteOffset.
     *  - Offset in bytes of PMT is placed in m_pmtByteOffset.
     *  - PID of PMT is placed in m_pmtPid.
     * @param circularBufferEntry reference to the area inside the circular
     *        buffer containing this segment.
     * @return bool true if a Pat and Pmt is discovered.
     */
    bool discoverPatPmt(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry);

    /// The polarity of ECM in this segment
    Primitive<unsigned char> m_ecmTableId;
    
    /// Data derived from stream analysis.
    StreamAnalysisData m_streamAnalysisData;

    /**
     * Shared ptr to a persistent data block shared between all TS segment
     * instances
     */
    porting::shared_ptr<SegmentParserPersistBase> m_persistData;

    /**
     *  Trick to keep the initSeg lingering until this parser instance is torn
     * down
     */
    const porting::shared_ptr<porting::vector<char> > m_initSeg;

};

}

#endif // __TS_SEGMENT_PARSER_H__
