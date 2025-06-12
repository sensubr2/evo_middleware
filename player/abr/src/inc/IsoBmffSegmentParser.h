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

#include "AbrCommon.h"
#include "IsoBmffFragment.h"
#include "SegmentParserBase.h"
#include "IsoBmffSegmentSplitter.h"

#include "SoftwarePCR.h"

namespace abr {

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
    IsoBmffSegmentParserPersist() : streamCollection() {}

    /**
     * Simple destructor
     */
    ~IsoBmffSegmentParserPersist() {};

    /**
     * Return correct type for this persist data block
     */
    SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() { return ISO_BMFF_BOX_PAYLOAD; }

    /**
     * A structure to hold information about all TS's and whether it should be
     * used by the host app.
     *
     * NOTE that until/if-ever DASH has multipart segments this is more of a
     * placekeeper than anything else.
     */
    porting::vector<ABR_STREAM_DETAIL> streamCollection;

    Primitive<bool, false> m_selectedStreamsUpdated;

    /**
     * We need to correct for discontinuities in PTS values when parsing segments.
     * This SoftwarePCR is used to correct for jumps in the video stream.
     */
    SoftwarePCR m_softPcr;
    /**
     * We need to correct for discontinuities in PTS values when parsing segments.
     * This SoftwarePCR is used to correct for jumps in the audio stream.
     */
    SoftwarePCR m_softAudioPcr;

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
    enum {
        ISOBMFF_AUDIO_PID    = 1,
        ISOBMFF_VIDEO_PID    = 2,
        ISOBMFF_SUBTITLE_PID = 3,
    };

    /**
     * Constructor
     * @param[in] initSeg shared_ptr for this seg's initSeg
     */
    IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                         abr::ChunkSegmenter &segmenter);

    /**
     * Constructor
     * @param[in] initSeg shared_ptr for this seg's initSeg
     * @param[in] persistContainer reference to the container holding persistent
     *            data for SegmentParserBase class parser objects
     * @param[in] segmentNumber the segment number associated with this instance
     * @param[in] trickMode Trick mode configuration for this segment
     * @param[in] segmenter Segmenter to use
     * @param[in] audioBatching Multiple audio frames are batched into delivery
     *            segments when set true (default)
     */
    IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                         SegmentParserPersistContainer &persistContainer,
                         uint32_t segmentNumber,
                         const trick_mode::TrickModeConfiguration& trickMode,
                         abr::ChunkSegmenter &segmenter,
                         bool audioBatching=true);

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
     * Parse the segment identified by the circularBuffer.
     * @param[in] circularBuffer describes the region in the circularBuffer
     * containing this segment
     * @param[in] segmentInfo contains state data for this segment
     * @param[in/out] isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    virtual void parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBuffer,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid,
                       bool isFirstSegment);

    /**
     * Parse the segment identified by the ScatterCursor.
     * @param[in] cursor describes the region of memory containing this segment
     * @param[in] segmentInfo contains state data for this segment
     * @param[in/out] isValid reference to caller's isValid variable.
     * @param[in] isFirstSegment true if this is the first segment for delivery, eg after a seek.
     */
    virtual void parse(const ScatterCursor &cursor,
                   ABR_CHUNK_INFO &segmentInfo,
                   bool &isValid,
                   bool isFirstSegment);

    /**
     * Parses a segment that is still being downloaded
     * @param[in] piece latest part of segment, to be added to pieces provided in previous calls.
     * @param[in] segmentInfo contains state data for this segment
     * @param[in/out] isValid reference to caller's isValid variable.
     */
    virtual void parseIncremental(const ABR_HTTP_TRANSFER_PIECE &piece,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid);

    /**
     * results of parseIncremental() are made permanent, can not be reset by resetIncremental()
     */
    virtual void finaliseIncremental();
    /**
     * reverts all parsing since the first call to parseIncremental() (or first call since last finaliseIncremental() call)
     * Any buffers added to the parser are forgotten and can be freed, use for partially downloaded segments
     */
    virtual void resetIncremental();

    /**
     * Routine that actually processes/parses the segment.  It is assumed that
     * the user has run addBuffer or passed control through the other parse()
     * interface routines.
     *
     * @param[in] segmentInfo contains state data for this segment
     * @param[in/out] isValid reference to caller's isValid variable.
     */
    void parse(ABR_CHUNK_INFO &segmentInfo, bool &isValid);

    /**
     * See SegmentParserBase.h for full detaiuls
     */
    virtual iso13818_1::PCR getFirstPtsFromParsing();

    /**
     * Return the nominal alignment for this segment type.
     */
    virtual unsigned long getPayloadAlignmentLen() {
        return 1;
    }

    virtual ChunkSegmenter &getSplitter() {
        if (getFrag().getFragmentType() == ABR_STREAM_AUDIO) {
            return m_audioSplitter;
        } else if (getFrag().getFragmentType() == ABR_STREAM_SUBTITLE) {
            return m_subtitleSplitter;
        } else {
            return m_associatedSegmenter;
        }
    }

    /**
     * Return reference to the data parsed from this segment.
     */
    iso14496_12::IsoBmffFragment &getFrag() { return *m_segData; }

    /**
     * Return the size of stored initialisation segment
     */
    unsigned int getInitSegmentSize();

    // Return true if we have everyting right up to the start of the mdat payload
    bool hasAllMetadata() {
        return getFrag().getFragmentCursor().getLength() >= getInitSegmentSize() + getFrag().getMoofSize() + sizeof(iso14496_12::IsoBmffBox::IsoBoxHdr);
    }

    /**
     * Update the persistent streamCollection data to reflect any new or changed
     * streams.
     */
    bool updateStreamCollection();

    /** See SegmentParserBase.h for details */
    void setDetails(porting::vector<ABR_STREAM_DETAIL> &allStreams);

    /** See SegmentParserBase.h for details */
    bool availabilityHasChanged() { return false; }

    /**
     * Return a reference to the persistent data block associated with this
     * IsoBmff segmenter
     */
    IsoBmffSegmentParserPersist &getPersistData();

    /**
     * Reach into the fragment and return the content's encryption state
     *
     * @Return bool indicating the encrpyption status of this segment
     */
    bool isContentEncrypted() const { return m_segData->isContentEncrypted(); }

    //  See SegmentParserBase.h
    virtual size_t getAvailableSamples(porting::vector<iso14496_12::SampleEntry>& entries);

    /**
     * Get the index of the next iframe we wish to deliver.
     * @param[in/out] iframeOffset. [in] the offset of the last iframe sent [out] the offset of the new iframe to be sent
     * @param[in] how much further through the segment to go to get the desired iframe
     * @param[in] forward Bool to indicate whether we are searching forward (true) or backward (false).
     * @param[out] durationUntilFrameMs the duration in ms until the found iframe's index
     * @param[out] sampleOffset Position of this index picture within segment from start of segment.
     * @param[in] compensate if this variable is set to true and if progressMadeMs variable drives this function to derive
     *            at same index picture that it has returned last time, it will go to next index picture based on
     *            direction of trick play. If this variable is set to false, this function's behavior is not impacted.
     * @return the new iframe's index
     */
    int getNextIframeNo(uint64_t &iFrameOffset, DurationMs progressMadeMs, bool forward, DurationMs& durationUntilFrameMs, uint32_t& sampleOffset, bool compensate = false);

    //@see SegmentParserBase
    virtual void notifyOfMissingChunk(DurationMs segDur);

    virtual void setManifestStreamType(ABR_STREAM_TYPE streamType);

    /**
     * Gets a flag derived from ABR session config.
     * @return true: (default) multiple audio frames can be batched in each delivery segment
     *         false: only single audio frames should be delivered in each delivery segment
     */
    bool isAudioBatching() const { return m_audioBatching; }

private:
    /// The fragment data itself - in parsed form
    porting::shared_ptr<iso14496_12::IsoBmffFragment> m_segData;

    /**
     * Trick to keep the initSeg lingering until this parser instance is torn
     * down
     */
    const porting::shared_ptr<porting::vector<char> > m_initSeg;

    /**
     * Shared ptr to a persistent data block shared between all IsoBmff
     * segment parser instances
     */
    porting::shared_ptr<SegmentParserPersistBase> m_persistData;

    /**
     * Audio segment splitter - this overrides the base-class
     * m_associatedSegmenter reference class for audio segments.
     */
    IsoBmffAudioSegmentSplitter m_audioSplitter;
    IsoBmffSubtitleSegmentSplitter m_subtitleSplitter;

    Primitive<bool, false> m_alreadyParsed;

    /**
     * Stores the PTS value calculated when the segment is parsed
     */
    iso13818_1::PCR m_pts;

    /**
     * Trick mode configuration to use while parsing - do we want I-frames only?
     */
    trick_mode::TrickModeConfiguration m_trickMode;

    ScatterCursor m_fragCursorWithoutIncremental;
    Primitive<bool, false> m_incrementalParse;
    Primitive<bool, true> m_audioBatching;
};

}

#endif
