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
#include "PCR.h"

namespace legacy_abr {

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
class SegmentParserPersistBase : public legacy_abr::Allocatable, private porting::noncopyable {
public:
    /**
     * Constructor
     */
    SegmentParserPersistBase() {}

    /**
     * Virtual destructor
     */
    ~SegmentParserPersistBase() {}

    /**
     * Return the type of segment assocaited with this class
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() = 0;
    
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

class MultipleStreamContext {
public:
    /**
     * Returns an empty stream container.  This is overloaded by TSSegmentParserPersistData, check its header file for the description of that implementation.
     * @param chunk The chunk we wish to know about.
     */
    virtual porting::vector<DEPRECATED_ABR_STREAM_DETAIL> getDetails() = 0;

    /**
     * Does nothing. This is overloaded by TSSegmentParserPersistData, check its header file for the description of that implementation.
     * @see {ChunkTsDemux::setDetails}
     */
    virtual void setDetails(porting::vector<DEPRECATED_ABR_STREAM_DETAIL>& allStreams) = 0;

    /**
     * @returns true if the stream details have changed and a refreshStreams callback is needed 
     */
    virtual bool availabilityHasChanged() const = 0;
    
    /**
     * @returns true if the selected streams have changed
     */
    virtual bool selectionHasChanged() const = 0;
};

/**
 * Base class of parsers to process all Segment types (TS, IsoBmff)
 */
class SegmentParserBase : public ChunkSegmenterProvider, private porting::noncopyable {
public:
    /**
     * Constructor.
     */
    explicit SegmentParserBase(legacy_abr::ChunkSegmenter &associatedSegmenter);

    /**
     * Virtual destructor
     */
    virtual ~SegmentParserBase();

    /**
     * Factory method to return the appropriate type of parser
     * depending on the filename
     * @param[in] pyldType type of payload for this segment
     * @param[in] initSeg shared_ptr for this seg's initSeg
     * @param[in] reference to the container holding persistent data for
     *            SegmentParserBase class parser objects 
     * @param[in] ID3HeaderStripped is true if the ID3 header in case
     *            of AudioSegmenter is going to be stripped.
     * @return An shared_ptr to the generated object
     */
    static porting::shared_ptr<SegmentParserBase> factory(
          SEGMENT_PAYLOAD_TYPE  pyldType,
          porting::shared_ptr<porting::vector<char> > initSeg,
          SegmentParserPersistContainer &persistContainer,
          legacy_abr::ChunkSegmenter &segmenter,
          bool ID3HeaderStripped);

    /**
     * Method to determine parser type
     * @return The content type
     */
    virtual SEGMENT_PAYLOAD_TYPE getSegmentPayloadType() = 0;

    /**
     * Virtual method to return a shared_ptr to a per-segment-type persistent
     * data object
     * @return shared_ptr to the persistent data block associated with this
     *         SegmentPerserPersistBase class object
     * SegmentParserBase class object
     */
    virtual porting::shared_ptr<SegmentParserPersistBase> constructPersistData() = 0;

    /**
     * Parse the segment identified by the circularBufferEntry.
     * @param circularBufferEntry describes the region in the circularBuffer
     * containing this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     * @return bool true if a change of state has been detected.
     */
    virtual void parse(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid) { };

    /**
     * Relevant for SubtitleSegmentParser only.  Default behaviour is no-op
     * Parses a segment in the subtitleBuffer.
     * @param subtitleBuffer the subtitles buffer contained in this segment
     * @param segmentInfo contains state data for this segment
     * @param isValid reference to caller's isValid variable.
     */
    virtual void parse(const porting::vector<char> &subtitleBuffer, 
                       DEPRECATED_ABR_CHUNK_INFO &segmentInfo, 
                       bool &isValid) {};

    /**
     * Relevant for SubtitleSegmentParser and AudioSegmentParser only.  Default behaviour is to return an invalid PCR value
     * @return the calulated Program Clock Reference of the first cue time
     */
    virtual legacy_iso13818_1::PCR getFirstPtsFromParsing() { return legacy_iso13818_1::PCR(); };

    /**
     * @return the nominal alignment for this segment type. Pure virtual
     */
    virtual unsigned long getPayloadAlignmentLen() = 0;

    /**
     * Relevant for TS only.  Default behavior is no-op.
     * searches the local streamCollection vector for video and audio
     * entries and returns references to the relevant ID's.
     * @return references to relevant audio/video entry IDs in
     * a StreamCollection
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

    virtual MultipleStreamContext *getMultipleStreamContext() {
        return NULL;
    }
protected:
    ///The splitter used in the deliverer
    legacy_abr::ChunkSegmenter &m_associatedSegmenter;
};

}

#endif  // __SEGMENT_PARSER_BASE_H__
