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

#include "ABR.h"
#include "PortableObjects.h"
#include "IsoBmffSegmentParser.h"
#include "IsoBmffFragment.h"

namespace abr {

IsoBmffSegmentParser::IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                                           abr::ChunkSegmenter &segmenter)
    : SegmentParserBase(segmenter)
    , m_initSeg(initSeg)
    , m_persistData(new IsoBmffSegmentParserPersist())
    , m_audioSplitter(getPersistData().m_softAudioPcr)
    , m_subtitleSplitter(getPersistData().m_softAudioPcr)
{
    m_segData = porting::shared_ptr<iso14496_12::IsoBmffFragment> (new iso14496_12::IsoBmffFragment());

    if (NULL != initSeg.get()) {
        m_segData->addBuffer(
            reinterpret_cast<uint8_t *>(&(*initSeg)[0]), (*initSeg).size());
    }
}


IsoBmffSegmentParser::IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                                           SegmentParserPersistContainer &persistContainer,
                                           uint32_t segmentNumber,
                                           const trick_mode::TrickModeConfiguration& trickMode,
                                           abr::ChunkSegmenter &segmenter,
                                           bool audioBatching)
    : SegmentParserBase(segmenter)
    , m_initSeg(initSeg)
    , m_persistData(persistContainer.find(*this))
    , m_audioSplitter(getPersistData().m_softAudioPcr)
    , m_subtitleSplitter(getPersistData().m_softAudioPcr)
    , m_trickMode(trickMode)
    , m_audioBatching(audioBatching)
{
    m_segData = porting::shared_ptr<iso14496_12::IsoBmffFragment> (new iso14496_12::IsoBmffFragment(segmentNumber));

    if (initSeg && !initSeg->empty()) {
        m_segData->addBuffer(
            reinterpret_cast<uint8_t *>(&(*initSeg)[0]), (*initSeg).size());
    }
}


/* Currently not used - need the declaration to complete vtable entry for constructPersistData
 * and we'll probably need it some day.
 */
porting::shared_ptr<SegmentParserPersistBase> IsoBmffSegmentParser::constructPersistData()
{
    return porting::shared_ptr<SegmentParserPersistBase> (new IsoBmffSegmentParserPersist());
}


void IsoBmffSegmentParser::parse(ABR_CIRCULAR_BUFFER_ENTRY &circularBuffer,
                                 ABR_CHUNK_INFO &segmentInfo,
                                 bool &isValid,
                                 bool isFirstSegment)
{
    /* Setup call to parse by adding any buffers from circularBuffer */
    uint8_t *pBuff   = reinterpret_cast<uint8_t *>(circularBuffer.p_buff);
    uint8_t *pAuxBuf = reinterpret_cast<uint8_t *>(circularBuffer.p_buff_aux);

    m_segData->addBuffer(pBuff, circularBuffer.buff_length);
    m_segData->addBuffer(pAuxBuf, circularBuffer.buff_aux_length);

    if (isFirstSegment) {
        getPersistData().m_softPcr.reset();
    }
    parse(segmentInfo, isValid);

    if (isValid) {
        if (getFrag().getFragmentType() != segmentInfo._streamType) {
            LOG_WARNING("Target segment type: " + to_string(segmentInfo._streamType) + " does not match content type " + to_string(getFrag().getFragmentType()));
            isValid = false;
        }
    }
}

void IsoBmffSegmentParser::parse(const ScatterCursor &cursor,
                   ABR_CHUNK_INFO &segmentInfo,
                   bool &isValid,
                   bool isFirstSegment)
{
    m_segData->addBuffers(cursor);

    if (isFirstSegment) {
        getPersistData().m_softPcr.reset();
    }
    parse(segmentInfo, isValid);

    if (isValid) {
        if (getFrag().getFragmentType() != segmentInfo._streamType) {
            LOG_WARNING("Target segment type: " + to_string(segmentInfo._streamType) + " does not match content type " + to_string(getFrag().getFragmentType()));
            isValid = false;
        }
    }
}

void IsoBmffSegmentParser::parseIncremental(const ABR_HTTP_TRANSFER_PIECE &piece,
                       ABR_CHUNK_INFO &segmentInfo,
                       bool &isValid)
{
    if (!m_incrementalParse) {
        // store state before first parseIncremental() call so we can rewind in resetIncremental()
        m_incrementalParse = true;
        m_fragCursorWithoutIncremental.addBuffers(m_segData->getFragmentCursor(), m_segData->getFragmentCursor().getLength());
        m_fragCursorWithoutIncremental.activate();
    }
    m_segData->addBuffer(piece.data, piece.dataByteCount);

    parse(segmentInfo, isValid);
}

void IsoBmffSegmentParser::finaliseIncremental() {
    if (m_incrementalParse) {
        // incremental parsing can not be reset after this call
        m_fragCursorWithoutIncremental.clear();
        m_incrementalParse = false;
    }
}

void IsoBmffSegmentParser::resetIncremental() {
    if (m_incrementalParse) {
        // parseIncremental() was called, but we want to reset to the state before the first call
        // we want to forget the buffers we added and act as if they were never received
        // also undoes parsing so that no reference to removed buffers exists in parsing state
        LOG_LOW("Reseting incremental parse after processing " + porting::lexical_cast<porting::string>(m_segData->getFragmentCursor().getLength() - m_fragCursorWithoutIncremental.getLength()) + " bytes");
        m_segData->getFragmentCursor().clear();
        m_segData->getFragmentCursor().addBuffers(m_fragCursorWithoutIncremental, m_fragCursorWithoutIncremental.getLength());
        m_segData->getFragmentCursor().activate();
        m_segData->resetParsing();
        m_incrementalParse = false;
    } else {
        LOG_LOW("No incremental data to discard");
    }
}

void IsoBmffSegmentParser::parse(ABR_CHUNK_INFO &segmentInfo, bool &isValid)
{
    const bool isIframeOnly = (m_trickMode.m_trickModeType == ABR_TRICK_MODE_TYPE_IFRAME);
    if (!m_segData->parseFragment(isIframeOnly)) {
        isValid = false;
    } else if (!m_segData->validateFragment()) {
        isValid = false;
    } else {
        isValid = true;
        updateStreamCollection();
        if (isIframeOnly) {
            m_segData->prepareIDRSamples( (m_initSeg.get() == NULL)? 0 : static_cast<uint32_t>(m_initSeg->size()));
        }
        m_segData->prepareAvailableSamples(isIframeOnly);

        int64_t baseDecodeTime =
            static_cast<int64_t>(m_segData->getBaseDecodeTime(MicroSecond));
#ifdef ABR_DISABLE_NON_TS_PTS_RESTAMPING
        m_pts = iso13818_1::PCR().fromMicroseconds(baseDecodeTime);
#else
        m_pts = getPersistData().m_softPcr.convertPCR(
            iso13818_1::PCR().fromMicroseconds(baseDecodeTime), iso13818_1::PCR().fromMilliseconds(500));
        getPersistData().m_softPcr.notifyChunksLost(1, static_cast<DurationMs>(m_segData->getFragmentDuration(MILLISECONDS_IN_SECOND)));
#endif
        segmentInfo._firstPTS = m_pts.getBase();
    }
}

void IsoBmffSegmentParser::notifyOfMissingChunk(DurationMs segDur) {
    getPersistData().m_softPcr.notifyChunksLost(1, segDur);
}

void IsoBmffSegmentParser::setManifestStreamType(ABR_STREAM_TYPE streamType)
{
    m_segData->setStreamType(streamType);
}

iso13818_1::PCR IsoBmffSegmentParser::getFirstPtsFromParsing() {
    return m_pts;
}

unsigned int IsoBmffSegmentParser::getInitSegmentSize() {
    unsigned int size = 0;
    if (m_initSeg) {
        size = static_cast<unsigned int>(m_initSeg->size());
    }
    return size;
}


bool IsoBmffSegmentParser::updateStreamCollection() {
#ifndef MIGHT_BE_USEFUL_FOR_MULTIPART_SEGMENTS
    bool updateRequired = false;
    /* Currently DASH is setup to rely 100% upon the earlyRefresh process that's
     * been setup in bufferReceiver.  In this method, the full suite of
     * available streams is extracted from the manifest prior to content
     * download.  This stream information is pushed to ChunkPreprocessor through
     * refreshStreams(), which in turn formats the data and issues the
     * refreshStreamsCallback() to the HOST.  The selected streams are then
     * distributed through BufferReceiver and ChunkPreprocessor. This works
     * fine, except on the off-chance that the downloaded segments contain both
     * audio and video mdat's.  I believe that even this multi-part code will be
     * handled in the earlyRefresh sequence, but just in case this plan doesn't
     * work out I'm leaving in the following code.  The issue, with this code,
     * is in coordinating the stream data extracted from the downloaded segments
     * and the stream data pulled from the manifest. In particular, there is no
     * way of coordinating the ID field between the manifest and segment.
     *
     * For now, DASH-ISO will always have an empty streamDetail vector.
     */
#else
    bool updateRequired = true;
    ABR_STREAM_DETAIL fragStream = {};
    ABR_STREAM_TYPE fragType     = m_segData->getFragmentType();
    uint32_t fragCodec           = m_segData->getFragmentFourCC();
    porting::string fragLangCode = m_segData->getFragmentLangCode();

    fragStream._type = fragType;
    if (fragType == ABR_STREAM_VIDEO) {
        fragStream._id = ISOBMFF_VIDEO_PID;
        fragStream._videoCodec[0] = (uint8_t)(fragCodec>> 24);
        fragStream._videoCodec[1] = (uint8_t)(fragCodec>> 16);
        fragStream._videoCodec[2] = (uint8_t)(fragCodec>>  8);
        fragStream._videoCodec[3] = (uint8_t)(fragCodec>>  0);

    } else if (fragType == ABR_STREAM_AUDIO) {
        fragStream._id = ISOBMFF_AUDIO_PID;
        fragStream._audioCodec = fragCodec;

    } else /* (fragType == ABR_STREAM_SUBTITLE) */ {
        fragStream._id = ISOBMFF_SUBTITLE_PID;

    }

    enum {langArrayLen = 3};
    strncpy(&fragStream._lang[0], &fragLangCode[0], langArrayLen);

    porting::vector<ABR_STREAM_DETAIL> &streamCollection = getStreamCollection();
    porting::vector<ABR_STREAM_DETAIL>::iterator sci = streamCollection.begin();

    for (; sci!=streamCollection.end(); ++sci) {
        if (fragType == sci->_type) {
            uint32_t cSum = 0;
            cSum = (fragStream._id ^ sci->_id);
            cSum |= ((fragStream._videoCodec[0] ^ sci->_videoCodec[0]) |
                     (fragStream._videoCodec[1] ^ sci->_videoCodec[1]) |
                     (fragStream._videoCodec[2] ^ sci->_videoCodec[2]) |
                     (fragStream._videoCodec[3] ^ sci->_videoCodec[3]));
            cSum |= (fragStream._audioCodec ^ sci->_audioCodec);
            cSum |= ((fragStream._lang[0] ^ sci->_lang[0]) |
                     (fragStream._lang[1] ^ sci->_lang[1]) |
                     (fragStream._lang[2] ^ sci->_lang[2]) |
                     (fragStream._lang[3] ^ sci->_lang[3]));

            if (!cSum) {
                updateRequired = false;
            }
            break;
        }
    }

    if (true == updateRequired) {
        /* If an update is required than we'll check to see if an entry mathing
         *  this frag was found.  If so, than we'll just copy this frag's data
         *  to the found entry.  If not, than we'll create one.
         */
        if (sci == streamCollection.end()) {
            streamCollection.push_back(fragStream);
        } else {
            memcpy(&(*sci), &fragStream, sizeof(fragStream));
        }
    }

#ifdef NO_ISOBMFF_AUDIO_INPUT
    {
        ABR_STREAM_DETAIL audioStream = {};
        audioStream._id = ISOBMFF_AUDIO_PID;
        audioStream._lang[0] = fragStream._lang[0];
        audioStream._lang[1] = fragStream._lang[1];
        audioStream._lang[2] = fragStream._lang[2];
        audioStream._lang[3] = fragStream._lang[3];
        audioStream._audioCodec = 0x6D703461; // 'mp4a'
        streamCollection.push_back(audioStream);
    }
#endif
#endif  // ifndef WOULD_ONLY_BE_USEFUL_FOR_MULTIPART_SEGMENTS

    return updateRequired;
}


void IsoBmffSegmentParser::setDetails(porting::vector<ABR_STREAM_DETAIL> &allStreams) {
    uint16_t audioPid;
    uint16_t videoPid;

    getPersistData().getSelectedPid(allStreams, ABR_STREAM_AUDIO, audioPid);
    getPersistData().getSelectedPid(allStreams, ABR_STREAM_VIDEO, videoPid);

    getSplitter().setPids(videoPid, audioPid);

    /* Set the flag indicating that the selection has been modified */
    getPersistData().m_selectedStreamsUpdated = true;
}


IsoBmffSegmentParserPersist &IsoBmffSegmentParser::getPersistData() {
    /* Keep klocwork happy by declaring a static/default return in the
     * infinitely improbable case that m_persistData is empty
     */
    static IsoBmffSegmentParserPersist dummyPersist;
    IsoBmffSegmentParserPersist *persistData(NULL);
    persistData = static_cast<IsoBmffSegmentParserPersist *>(m_persistData.get());

    if (persistData == NULL) {
        persistData = &dummyPersist;
    }

    return *persistData;
}

size_t IsoBmffSegmentParser::getAvailableSamples(porting::vector<iso14496_12::SampleEntry>& entries) {
    return m_segData->getAvailableSamples(entries);
}

int IsoBmffSegmentParser::getNextIframeNo(uint64_t &iFrameOffset, DurationMs progressMadeMs, bool forward, DurationMs& durationUntilFrameMs, uint32_t& sampleOffset, bool compensate) {
    return m_segData->getNextIframeNo(iFrameOffset, progressMadeMs, forward, durationUntilFrameMs, sampleOffset, compensate);
}

} // namespace abr // LCOV_EXCL_LINE
