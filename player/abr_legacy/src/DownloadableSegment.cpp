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

#include "DownloadableSegment.h"
#include "ABRBridgeBase.h"
#include "Chunk.h"
#include "Pat.h"
#include "PatDecodingProfile.h"
#include "PidFinder.h"
#include "PMT.h"
#include "SegmentCount.h"

namespace legacy_abr {

// Zero initialization of member structures with = { 0 } is illegal it seems?
static const DEPRECATED_ABR_CHUNK_INFO zeroChunkInfo = { 0, 0, 0, 0, 0, 0, 0, 0, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, 0, { 0, 0, 0, 0, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, 0, 0, 0 } };
static const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };
static const DEPRECATED_ABR_PREPROCESS_INFO emptyPreprocessInfo = { 0, 0, 0, 0, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, 0, 0, 0 };

DownloadableSegment::DownloadableSegment(DEPRECATED_ABR_SESSION session,
                                         porting::shared_ptr<SegmentCount> segmentCounter) :
    m_session(session),
    m_downloadCallback(NULL),
    m_segmentCounter(segmentCounter),
    m_segmentInfo(zeroChunkInfo),
    m_segmentBuffer(emptyEntry),
    m_preprocessInfo(emptyPreprocessInfo),
    m_segmentBufferBeforeTrim(emptyEntry) {
}

DownloadableSegment::DownloadableSegment(DEPRECATED_ABR_SESSION session,
                                         porting::shared_ptr<SegmentCount> segmentCounter,
                                         const ByteRangeUri& uriDetails,
                                         const porting::string &manifestUri,
                                         const unsigned long segmentId,
                                         const porting::string &labelledBitrate,
                                         const BitsPerSecond bitrate,
                                         porting::shared_ptr<SegmentParserBase> segmentParser,
                                         porting::shared_ptr<crypt::DecryptionKey> decryptKey,
                                         abr_uint16_t PesID) :
    m_session(session),
    m_downloadCallback(NULL),
    m_segmentCounter(segmentCounter),
    m_absolutePath(uriDetails.getAbsoluteUri()),
    m_relativePath(uriDetails.getRelativeUri()),
    m_manifestUri(manifestUri),
    m_segmentId(segmentId),
    m_segmentInfo(zeroChunkInfo),
    m_segmentBuffer(emptyEntry),
    m_labelledBitrate(labelledBitrate),
    m_bitrate(bitrate),
    m_segmentAvailabilityBeforeDownload(segmentCounter->getSegmentAvailability()),
    m_preprocessInfo(emptyPreprocessInfo),
    m_decryptionKey(decryptKey),
    m_segmentBufferBeforeTrim(emptyEntry),
    m_labelledBitrateAsBitsPerSecond(bitrate),
    m_segmentParser(segmentParser),
    m_PesID(PesID),
    m_uriByteRange(uriDetails.getByteRange()){
    
    m_preprocessInfo.m_streamId = m_PesID;
    m_segmentInfo._info = m_preprocessInfo;
}

DownloadableSegment::~DownloadableSegment() {

    // Free the chunk info stuff
    if(m_segmentInfo._ecmCount > 0) {
        delete[] m_segmentInfo._ecmLengths;
        delete[] m_segmentInfo._ecms;
    }

    // If the download completed...
    if (m_downloadComplete) {
        // Increment the segment availability
        m_segmentCounter->incrementAvailability(m_segmentBufferBeforeTrim.buff_length + m_segmentBufferBeforeTrim.buff_aux_length);
    }

    if (m_downloadCallback) {
        LOG_LOW("Freeing Memory Allocated To: " + m_absolutePath);
        // Free the memory associated with the segment
        if (m_downloadComplete && m_segmentBufferBeforeTrim.p_buff) {
            m_downloadCallback->freeCyclicObjectData(const_cast<DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *>(&m_segmentBufferBeforeTrim));
        } else if (m_segmentBuffer.p_buff) {
            m_downloadCallback->freeCyclicObjectData(const_cast<DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *>(&m_segmentBuffer));
        } else {
            LOG_LOW("Segment had no data");
        }
    } else if (m_segmentBuffer.p_buff != 0) {
        LOG_ERROR("No download callback associated with " + m_absolutePath + " THIS MAY CAUSE A MEMORY LEAK!");
    } else {
        if (m_subtitleBuffer.size() > 0) {
            if (m_uriByteRange.isValid()) {
                LOG_LOW("Freeing automated Memory used for: " + m_absolutePath);
            } else {
                LOG_LOW("Freeing automated Memory used for: " + m_absolutePath +
                        "   range( length: " + porting::lexical_cast<porting::string>(m_uriByteRange.getLength()) +
                        "  offset: " + porting::lexical_cast<porting::string>(m_uriByteRange.getOffset()) + " )");
            }
        }
        // Keep misra happy (grudgingly)
    }
}

const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *DownloadableSegment::getBuffer() const {
    return &m_segmentBuffer;
}

void DownloadableSegment::setIsFirst() {
    m_segmentLocation = static_cast<SEGMENT_LOCATION>(static_cast<int>(m_segmentLocation) | FIRST);
}

bool DownloadableSegment::isFirst() const {
    return (m_segmentLocation & FIRST) != 0;
}

void DownloadableSegment::setIsLast() {
    m_segmentLocation = static_cast<SEGMENT_LOCATION>(static_cast<int>(m_segmentLocation) | LAST);
}

bool DownloadableSegment::isLast() const {
    return (m_segmentLocation & LAST) != 0;
}

const porting::string &DownloadableSegment::getAbsolutePath() const {
    return m_absolutePath;
}

const porting::string &DownloadableSegment::getRelativePath() const {
    return m_relativePath;
}

const porting::string &DownloadableSegment::getManifestUri() const {
    return m_manifestUri;
}

const DEPRECATED_ABR_CHUNK_INFO &DownloadableSegment::getSegmentInfo() const {
    return m_segmentInfo;
}

unsigned long DownloadableSegment::getSegmentId() const {
    return m_segmentId;
}

void DownloadableSegment::setProgressSinceStartMs(const DurationMs progressSinceStartMs) {
    m_segmentInfo._msFromStart = static_cast<unsigned long>(progressSinceStartMs);
}

bool DownloadableSegment::isValid() const {
    return m_isValid;
}

bool DownloadableSegment::isAvailable() const {
    return m_downloadComplete && m_isValid;
}

bool DownloadableSegment::isDownloaded() const {
    return m_downloadComplete;
}

bool DownloadableSegment::canDownloadSegment() const {
    return m_segmentCounter->isNextSegmentAvailable(porting::numeric_limits<unsigned long>::max(), true);
}

unsigned char DownloadableSegment::getEcmTableId() const {
    return m_segmentParser->getEcmTableId();
}

void DownloadableSegment::invalidate() {
    m_isValid = false;
    m_downloadComplete = false;
}

void DownloadableSegment::parse() {

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    if (m_segmentParser->getSegmentPayloadType() == SUBTITLE_TEXT || 
        m_segmentParser->getSegmentPayloadType() == AUDIO_PAYLOAD) { // audio data is treated like subtitle data for download and parsing
        m_segmentParser->parse(m_subtitleBuffer, m_segmentInfo, m_isValid);
        // ensure m_preprocessInfo and m_segmentInfo are synced
        if(m_preprocessInfo.m_referencePts == DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED) {
            m_preprocessInfo.m_referencePts = m_segmentInfo._info.referencePts;
        }
    } else 
#endif // Cunning non-HLS only code-path, if HLS support compiled in this is an else, otherwise always used
    {
        m_segmentParser->parse(m_segmentBuffer, m_segmentInfo, m_isValid);
    }
}

porting::shared_ptr<SegmentParserBase> DownloadableSegment::getSegmentParser() {
    return m_segmentParser;
}

void DownloadableSegment::setSegmentDurationMs(const DurationMs segmentDurationMs, const DurationAccuracy durationAccuracy) {
#ifdef ABR_ENABLE_LOGGING
    static const char *labels[] = {
        "Unknown",
        "Guesstimate",
        "Estimate",
        "Prescribed",
        "Observed"
    };
#endif

    LOG_MESSAGE("Setting segment duration from " + 
        porting::lexical_cast<porting::string>(m_segmentDurationMs) + " (" + labels[m_segmentDurationAccuracy] + ") to " + 
        porting::lexical_cast<porting::string>(segmentDurationMs) + " (" + labels[durationAccuracy] + ")");

    //Don't allow existing duration info to be downgraded if it is better than a guesstimate
    if(m_segmentDurationAccuracy <= GuesstimatedDuration || durationAccuracy >= m_segmentDurationAccuracy) {
        m_segmentDurationMs = segmentDurationMs;
        m_segmentDurationAccuracy = durationAccuracy;
    } else {
        LOG_WARNING("Not using " + labels[durationAccuracy] + " duration as " + labels[m_segmentDurationAccuracy] + " already provided");
    }
}

DownloadableSegment::DurationAccuracy DownloadableSegment::getSegmentDurationMs(DurationMs &segmentDurationMs) const {
    segmentDurationMs = m_segmentDurationMs;
    return m_segmentDurationAccuracy;
}

porting::string DownloadableSegment::getLabelledBitrate() const {
    return m_labelledBitrate;
}

BitsPerSecond DownloadableSegment::getBitrate() const {
    return m_bitrate;
}

void DownloadableSegment::calculateAccurateBitrate() {
    if (m_segmentDurationMs == 0) {
        LOG_ERROR("Unable to calculate accurate bitrate because segment duration is unknown");
        m_bitrate = 0;
    } else {
        m_bitrate = (getSize() * 8 / m_segmentDurationMs) * 1000;
    }
}

unsigned long DownloadableSegment::getSize() const {
    return m_segmentBuffer.buff_length + m_segmentBuffer.buff_aux_length;
}

void DownloadableSegment::updateDownloadStatus(const Chunk::ChunkType &chunkType, const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &entry) {

    // Update the actual content details
    m_segmentBuffer = entry;

    // Once we have downloaded the last chunk of the segment...
    if (chunkType == Chunk::SEGMENT_VIDEO_END) {

        // Set our download complete flag and decrement availability at the segment counter
        m_downloadComplete = true;
        m_segmentCounter->decrementAvailability(getSize());

        // Also keep a record of the buffer details before any trimming occurs (because of decryption)
        m_segmentBufferBeforeTrim = m_segmentBuffer;
    }
}

void DownloadableSegment::setDownloadTime(const DurationMs downloadTime) {
    m_segmentDownloadTime = downloadTime;
}
DurationMs DownloadableSegment::getDownloadTime() const {
    return m_segmentDownloadTime;
}

unsigned int DownloadableSegment::getSegmentAvailabilityBeforeDownload() const {
    return m_segmentAvailabilityBeforeDownload;
}

void DownloadableSegment::setIsAlreadyInBuffer(const DurationMs contentAddedToBuffer) {
    m_alreadyInBuffer = contentAddedToBuffer;
}

DurationMs DownloadableSegment::getAmountAlreadyInBuffer() const {
    return m_alreadyInBuffer;
}

void DownloadableSegment::updatePlaintext() {

    // Lock access to the index reading manager
    porting::mutex::scoped_lock lock(m_mutexIndexReadingManager);

    m_indexReadingManager.updatePlaintext(m_preprocessInfo);
}

void DownloadableSegment::readIndexes(bool skipIndexParsing, bool isDownloadFile) {

    // Lock access to the index reading manager
    porting::mutex::scoped_lock lock(m_mutexIndexReadingManager);

    if (m_segmentParser->getSegmentPayloadType() == TS_PAYLOAD) {
        // Re-initialize the index reader with the new buffer details
        ContiguousBuffer contigBuf(m_segmentBuffer);
        m_indexReadingManager.initialize(contigBuf, contigBuf.getSize());

    } else /* if (payloadType == ISO_BMFF_BOX_PAYLOAD) */ {
        m_indexReadingManager.initialize(ENCRYPTION_STATE_CLEAR);
        skipIndexParsing = true;
    }

    // Start or continue with the plaintext parsing
    m_indexReadingManager.autoParse(skipIndexParsing, isDownloadFile);
}

bool DownloadableSegment::canPreprocess() {

    // Initialise the return flag
    bool vCanPreprocess = m_decryptionKey.get() && !m_decryptionKey->m_initializationVector.empty();

    if (!vCanPreprocess) {
        // Get the current encryption state of this segment
        EncryptionState encryptionState = getEncryptionState(false);

        // If the segment is not encrypted then we can preprocess
        if (encryptionState == ENCRYPTION_STATE_CLEAR) {
            vCanPreprocess = true;
        } else if (encryptionState == ENCRYPTION_STATE_FILE) {

            // We can also preprocess an encrypted segment if we have the iv
            char polarity = 0;
            crypt::InitializationVector iv;
            getEncryptionData(polarity, iv);
            if (!iv.empty()) {
                vCanPreprocess = true;
            }
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }

    return vCanPreprocess;
}

void DownloadableSegment::getIndexData(porting::vector<IndexData::Index> &indexes) const {

    // Lock access to the index reading manager
    porting::mutex::scoped_lock lock(m_mutexIndexReadingManager);

    return m_indexReadingManager.getIndexData(indexes);
}

EncryptionState DownloadableSegment::getEncryptionData(char &polarity, porting::vector<unsigned char> &iv) {

    // Lock access to the index reading manager
    porting::mutex::scoped_lock lock(m_mutexIndexReadingManager);

    return m_indexReadingManager.getEncryptionData(polarity, iv);
}

EncryptionState DownloadableSegment::getEncryptionState(const bool reEvaluateState) {

    // Lock access to the index reading manager
    porting::mutex::scoped_lock lock(m_mutexIndexReadingManager);

    return m_indexReadingManager.getEncryptionState(reEvaluateState);
}

void DownloadableSegment::setPreprocessInfo(const PreprocessInfo &preprocessInfo) {
    m_preprocessInfo = preprocessInfo;
    m_segmentInfo._info = m_preprocessInfo;
}

const crypt::DecryptionKey &DownloadableSegment::getDecryptionKey() const {
    return *m_decryptionKey;
}

void DownloadableSegment::trimBufferLength(const unsigned long rhsTrimLen) {
    const unsigned long oldLength = getSize();
    const unsigned long trimAmount = porting::min(rhsTrimLen, oldLength);
    Chunk::trimBuffer(m_segmentBuffer, trimAmount);
}

bool DownloadableSegment::wrapsCircularBuffer() {
    return m_segmentBuffer.p_buff_aux && m_segmentBuffer.buff_aux_length;
}

BitsPerSecond DownloadableSegment::getLabelledBitrateAsBitsPerSecond() const {
    return m_labelledBitrateAsBitsPerSecond;
}

void DownloadableSegment::setDownloadCallbacks(HttpDownloadCallback *downloadCallback) {
    m_downloadCallback = downloadCallback;
}

void DownloadableSegment::updateLabelledBitrateAsBitsPerSecond(const BitsPerSecond bitrate) {
    m_labelledBitrateAsBitsPerSecond = bitrate;
}

abr_uint16_t DownloadableSegment::getPesID() const {
    return m_PesID;
}

const porting::vector<char> &DownloadableSegment::getSubtitleBuffer() const {
    return m_subtitleBuffer;
}

void DownloadableSegment::setSubtitleBuffer(const porting::vector<char> &buffer) {
    m_subtitleBuffer = buffer;
    m_downloadComplete = true;
}

void DownloadableSegment::trimSubtitleBuffer(const unsigned long length) {
    if(length < m_subtitleBuffer.size()) {
        m_subtitleBuffer.resize(length);
    }
}
ByteRange DownloadableSegment::getUriByteRange() const {
    return m_uriByteRange;
}

void DownloadableSegment::setIsIFrame(const bool isIFrame) {
    m_isIFrame = isIFrame;
}

bool DownloadableSegment::IsIFrame() {
    return m_isIFrame;
}

}   // namespace legacy_abr
