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

#ifndef __SEGMENT_PARSER_BASE_H__
#define __SEGMENT_PARSER_BASE_H__

#include "AbrCommon.h"
#include "PortableObjects.h"
#include "Primitive.h"
#include "IsoBmffBoxDefs.h"
#include "PCR.h"
#include "TSPacket.h"
#include "TrickModeConfiguration.h"
#include "ContentCommonTypes.h"

namespace abr {

// Enumeration of content types of downloaded segments
enum SEGMENT_PAYLOAD_TYPE
{
    // Downloaded segments will contain TS packets
    TS_PAYLOAD,

    // Downloaded segments will contain IsoBmff boxes
    ISO_BMFF_BOX_PAYLOAD,

    // Downloaded segment will contain subtitle text
    SUBTITLE_TEXT,

    // Downloaded segment will contain AAC audio (or TS packet with audio data)
    AUDIO_PAYLOAD,

    // Invalid payload type
    MAX_PAYLOAD_TYPE
};

/**
 * Base class for Segment Parser persistent data
 */
class SegmentParserPersistBase : public abr::Allocatable, private porting::noncopyable {
public:
    /**
     * Constructor
     */
    SegmentParserPersistBase() {}

    /**
     * Virtual destructor
     */
    virtual ~SegmentParserPersistBase() {}

    /**
     * Return the type of segment assocaited with this class
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() = 0;

    /**
     * Parse the ABR_STREAM_DETAIL for a selected PID of type pidType
     */
    void getSelectedPid(const porting::vector<ABR_STREAM_DETAIL> &allStreams,
                        int pidType,
                        uint16_t &pid);

private:
};

class SegmentParserBase;
class ChunkSegmenter;

/**
 * Base container class which will hold persistent data on a per-parser basis.
 */
class SegmentParserPersistContainer : private porting::noncopyable {
public:
    /**
     * Simple constructor
     */
    SegmentParserPersistContainer();

    /**
     * Simple destructor
     */
    ~SegmentParserPersistContainer();

    /**
     * Purge any persistent data currently being maintained in state
     */
    void reset();

    /**
     * Return a shared_ptr to a SegmentParserPersistBase class object.  This
     * routine will search for a matching entry in m_persistRepo.  If a suitable
     * match can be found than the shared_ptr to that object will be returned
     * else find() will create a new m_persistRepo entry and return the
     * reference to that new object.
     * @param[in] reference to a segment parser.
     * @Returns a shared_ptr to a SegmentParserPersist object.
     */
    const porting::shared_ptr<SegmentParserPersistBase> &find(SegmentParserBase &segmentParser);

private:
    porting::vector<porting::shared_ptr<SegmentParserPersistBase> > m_persistRepo;
};

/**
 * Tedious abstraction to allow access to the underlying segmenter without having to expose the deliverer.
 * This is a short-term hack ... the right answer is to remove the template segmenter.
 */
struct ChunkSegmenterProvider {
    /**
     * Return the chunk segmenter to use for this delivery type.
     * @return The chunk segmenter to use for this delivery type.
     */
    virtual ChunkSegmenter &getSplitter() = 0;
};

/**
 * Base class of parsers to process all Segment types (TS, IsoBmff)
 */
class SegmentParserBase : public ChunkSegmenterProvider, private porting::noncopyable {
public:
    /** Simple Constructor */
    explicit SegmentParserBase(abr::ChunkSegmenter &associatedSegmenter);

    /** Virtual destructor */
    virtual ~SegmentParserBase();

    /** Factory method to return the appropriate type of parser depending on the
     * filename
     *
     * @param[in] pyldType type of payload for this segment
     * @param[in] initSeg shared_ptr for this seg's initSeg
     * @param[in] persistContainer reference to the container holding persistent data for
     *            SegmentParserBase class parser objects
     * @param[in] segmentNumber current segment number
     * @param[in] segmenter reference to the splitter used for delivery
     * @param[in] ID3HeaderStripped is true if the ID3 header in case
     *            of AudioSegmenter is going to be stripped.
     * @param[in] trickMode TrickMode configuration in use for this segment
     * @param[in] audioBatching  Multiple audio frames are batched into delivery
     *            segments when true (default)
     *
     * @return An shared_ptr to the generated object
     */
    static porting::shared_ptr<SegmentParserBase> factory(
        SEGMENT_PAYLOAD_TYPE  pyldType,
        porting::shared_ptr<porting::vector<char> > initSeg,
        SegmentParserPersistContainer &persistContainer,
        uint32_t  segmentNumber,
        abr::ChunkSegmenter &segmenter,
        bool ID3HeaderStripped,
        const trick_mode::TrickModeConfiguration& trickMode,
        bool audioBatching=true);

    /** Method to determine parser type
     *
     * @return The content type
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() = 0;

    /** Virtual method to return a shared_ptr to a per-segment-type persistent
     * data object
     *
     * @return shared_ptr to the persistent data block associated with this
     * SegmentPerserPersistBase class object
     * SegmentParserBase class object
     */
    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData() = 0;

    /**
     * Parse the segment identified by the circularBuffer.
     * @param circularBuffer describes the region in the circularBuffer containing this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    virtual void parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool isFirstSegment)
    {
        LOG_ERROR("parse(ABR_CIRCULAR_BUFFER_ENTRY) not implemented for this SegmentParser");
    }

    virtual void setManifestStreamType(ABR_STREAM_TYPE streamType)
    {
        LOG_ERROR("setManifestStreamType not implemented for this SegmentParser");
    }

    /**
     * Parses a segment in the ScatterCursor.
     * @param sc the data in a ScatterCursor contained in this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    virtual void parse(const ScatterCursor &cursor,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool isFirstSegment)
    {
        LOG_ERROR("parse(ScatterCursor) not implemented for this SegmentParser");
    }

    /**
     * Adds the new data to the already parsed data and updates parsing
     * @param piece the new data to add
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     */
    virtual void parseIncremental(const ABR_HTTP_TRANSFER_PIECE &piece,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid)
    {
        LOG_ERROR("parsePartial() not implemented for this SegmentParser");
    }
    virtual void finaliseIncremental() {
        LOG_ERROR("finaliseIncremental() not implemented for this SegmentParser");
    }
    virtual void resetIncremental() {
        LOG_ERROR("resetIncremental() not implemented for this SegmentParser");
    }

    /** DASH-specific method. Fetches all the samples that are currently available.
     * @param[out] entries The container to store all the available samples
     */
    virtual size_t getAvailableSamples(porting::vector<iso14496_12::SampleEntry>& entries) { return 0;}

    /** Relevant for SubtitleSegmentParser and AudioSegmentParser only.  Default
     * behaviour is to return an invalid PCR value
     *
     * @return the calulated Program Clock Reference of the first cue time
     */
    virtual iso13818_1::PCR getFirstPtsFromParsing() { return iso13818_1::PCR(); };

    /** @return the nominal alignment for this segment type. Pure virtual */
    virtual unsigned long getPayloadAlignmentLen() = 0;

    /** Relevant for TS only.  Default behavior is no-op.  Searches the local
     * streamCollection vector for video and audio entries and returns
     * references to the relevant ID's.
     *
     * @return references to relevant audio/video entry IDs in a
     * StreamCollection
     */
    virtual unsigned char getEcmTableId() const {
        return 0;
    };

    /**
     * Return the splitter needed for this type of segment.
     * This is currently a nod towards decoupling the splitter from the deliverer.
     * It's too much to decouple in one go as it's currently set at compile time
     * using a template :(
     * Override this method to specify different splitters from the default
     * behaviour provided by the deliverer.
     */
    virtual ChunkSegmenter &getSplitter() {
        return m_associatedSegmenter;
    }

    /**
     * Instance dependent support to copy/latch allStreams into persistent state
     * memory. This is useful for detecting change in SPS/PPS data in certain
     * stream types.
     */
    virtual void setDetails(porting::vector<ABR_STREAM_DETAIL>& allStreams) {};

    /** Instance dependent support to return persistent and/or parsed data.
     */
    virtual porting::vector<ABR_STREAM_DETAIL> getDetails() {
        return porting::vector<ABR_STREAM_DETAIL>();
    }

    /** Return bool if SPS/PPS state has changed and an update is needed */
    virtual bool availabilityHasChanged() { return false; }

    /**
     * Get the index of the next iframe we wish to deliver.
     * @param[in/out] iframeOffset. [in] the offset of the last iframe sent [out] the offset of the new iframe to be sent
     * @param[in] how much further through the segment to go to get the desired iframe
     * @param[in] forward Bool to indicate whether we are searching forward (true) or backward (false).
     * @param[out] durationUntilFrameMs is the duration in ms until the found iframe's index
     * @param[out] sampleOffset is the position of a given index picture from start of offset in terms of
     * @param[in] compensate if this variable is set to true and if progressMadeMs variable drives this function to derive
     *                       at same index picture that it has returned last time, it will go to next index picture based on
     *                       direction of trick play. If this variable is set to false, this function's behavior is not impacted.
     * @return the new iframe's index
     */
    virtual int getNextIframeNo(uint64_t &iFrameOffset, DurationMs progressMadeMs, bool forward, DurationMs& durationUntilFrameMs, uint32_t &sampleOffset, bool compensate = false) {
        return 0;
    }

    /* Function to be implemented if necessary by parser classes
     * Needed if classes outside of parsing need to notify of replacing downloaded data with missing data
     * @param[in] segDur duration of now missing data
     */
    virtual void notifyOfMissingChunk(DurationMs segDur) {}

protected:
    ///The splitter used in the deliverer
    abr::ChunkSegmenter &m_associatedSegmenter;
};

}

#endif  // __SEGMENT_PARSER_BASE_H__
