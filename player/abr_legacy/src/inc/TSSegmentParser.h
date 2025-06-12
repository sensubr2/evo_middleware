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

namespace legacy_abr {

/**
 * This class contains persistent data needed by a TSSegmentParser instance.
 * Currently the basic issue being solved with this data is that of a PAT/PMT
 * cache whereby the parser can detect when PMT/PAT transitions occur.  When
 * either the PMT or PAT checksum changes from one segment to the next, the new
 * PID data needs to be extracted and the cache refreshed.
 */
class TSSegmentParserPersistData : public SegmentParserPersistBase, public MultipleStreamContext {
public:
    /**
     * Simple constructor
     */
    TSSegmentParserPersistData() : streamCollection() {}

    /**
     * Simple destructor
     */
    virtual ~TSSegmentParserPersistData() {};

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
    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> streamCollection;

    Primitive<bool> m_selectedStreamsUpdated;

    Primitive<bool> m_availableStreamsUpdated;

    void setDetails(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>& allStreams) {
        streamCollection.swap(allStreams);
        //Clear the flag indicating that availability is changed
        m_availableStreamsUpdated = false;
        //Set the flag indicating that the selection has been modified
        m_selectedStreamsUpdated = true;
    }

    porting::vector<DEPRECATED_ABR_STREAM_DETAIL> getDetails() {
        return streamCollection;
    }

    bool availabilityHasChanged() const {
        return m_availableStreamsUpdated;
    }

    bool selectionHasChanged() const {
        return m_selectedStreamsUpdated;
    }

private:
};


/**
 * Segment Parser instance for TS encapsulated media traffic.  This method
 * contains methods and definitions necessary to parse this data and to make the
 * extracted information available to the surrounding code in suitable ways.
 */
class TSSegmentParser : public SegmentParserBase {
public:
    /**
     * Simple Constructor (for test)
     */
    TSSegmentParser(legacy_abr::ChunkSegmenter &segmenter);

    /**
     * Constructor
     * @param[in] reference to the container holding persistent data for
     *            SegmentParserBase class parser objects
     */
    TSSegmentParser(SegmentParserPersistContainer &persistContainer, legacy_abr::ChunkSegmenter &segmenter);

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
     * Parse the segment identified by the circularBufferEntry.
     * @param circularBufferEntry describes the region in the circularBuffer
     * containing this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @returns bool true if a change of state has been detected.
     */
    virtual void parse(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid);

    /**
     * @return returns the alignment requirement for this payload type - which
     * for TS Packets is the TS_PACKET_SIZE - or 188 bytes.
     */
    virtual unsigned long getPayloadAlignmentLen() {
        return legacy_iso13818_1::TS_PACKET_SIZE;
    }

    /**
     * @return searches the local streamCollection vector for video and audio
     * entries and returns references to the relevant ID's.
     */
    virtual unsigned char getEcmTableId() const {
        return m_ecmTableId;
    };

    /**
     * @return searches the local streamCollection vector for video and audio
     * entries and returns references to the relevant ID's.
     */
    void getPids(unsigned short &videoPid, unsigned short &audioPid);

    /**
     * @return returns a pointer to the stream context
     */
    virtual MultipleStreamContext *getMultipleStreamContext();
    /**
     * Return a pointer to the persistent data block associated with this
     * TS segmenter
     */
    TSSegmentParserPersistData &getPersistData();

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
    bool discoverPatPmt(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry);

    ///The polarity of ECM in this segment
    Primitive<unsigned char> m_ecmTableId;
    
    /// Data derived from stream analysis.
    StreamAnalysisData m_streamAnalysisData;

    porting::shared_ptr<SegmentParserPersistBase> m_persistData;

    porting::auto_ptr<MultipleStreamContext> m_nastyHack;
};

}

#endif // __TS_SEGMENT_PARSER_H__
