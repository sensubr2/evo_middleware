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
#include "Chunk.h"
#include "Pat.h"
#include "PatDecodingProfile.h"
#include "PidFinder.h"
#include "PMT.h"
#include "SegmentCount.h"

namespace abr {

// Zero initialization of member structures with = { 0 } is illegal it seems?
#ifdef ABR_INTERNAL_DRM_HANDLING
static const ABR_PREPROCESS_INFO emptyPreprocessInfo = { 0, 0, 0, 0, ABR_PTS_90_KHZ_UNDEFINED, 0, 0, 0};
#else
static const ABR_PREPROCESS_INFO emptyPreprocessInfo = { NULL, 0, 0, 0, 0, ABR_PTS_90_KHZ_UNDEFINED, 0, NULL, NULL };
#endif

static const ABR_CHUNK_INFO zeroChunkInfo = { 0, 0, 0, 0, 0, 0, 0, 0, ABR_PTS_90_KHZ_UNDEFINED, 0, emptyPreprocessInfo,
    0, 0, 0, 0, 0, 0,InvalidsegmentStartTime,
    ABR_STREAM_VIDEO, 0, 0, 0, 0, 0, 0 };
static const ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };

DownloadableSegment::DownloadableSegment(porting::shared_ptr<SegmentCount> segmentCounter) :
    m_downloadCallback(NULL),
    m_segmentCounter(segmentCounter),
    m_segmentInfo(zeroChunkInfo),
    m_segmentBuffer(emptyEntry),
    m_segmentBufferBeforeTrim(emptyEntry),
    m_identifier("{empty}") {
}

DownloadableSegment::DownloadableSegment(porting::shared_ptr<SegmentCount> segmentCounter,
                                         const ByteRangeUri& uriDetails,
                                         const porting::string &manifestUri,
                                         const unsigned long segmentId,
                                         const porting::string &labelledBitrate,
                                         const BitsPerSecond bitrate,
                                         porting::shared_ptr<SegmentParserBase> segmentParser,
                                         porting::shared_ptr<crypt::DecryptionKey> decryptKey,
                                         ABR_STREAM_TYPE streamType,
                                         bool isFirstAfterDiscontinuity,
                                         abr_uint16_t PesID,
                                         const bool isIFrame,
                                         int iFrameSkipCount):
    m_downloadCallback(NULL),
    m_segmentCounter(segmentCounter),
    m_absolutePath(uriDetails.getAbsoluteUri()),
    m_relativePath(uriDetails.getRelativeUri()),
    m_manifestUri(manifestUri),
    m_segmentId(segmentId),
    m_segmentInfo(zeroChunkInfo),
    m_segmentBuffer(emptyEntry),
    m_segmentBufferBeforeTrim(emptyEntry),
    m_labelledBitrate(labelledBitrate),
    m_bitrate(bitrate),
    m_decryptionKey(decryptKey),
    m_labelledBitrateAsBitsPerSecond(bitrate),
    m_segmentParser(segmentParser),
    m_PesID(PesID),
    m_uriByteRange(uriDetails.getByteRange()),
    m_isIFrame(isIFrame),
    m_isFirstAfterDiscontinuity(isFirstAfterDiscontinuity),
    m_identifier(makeIdentifierFromUri(uriDetails, isIFrame)) {

    m_preprocessInfo.setStreamID(m_PesID);
    m_segmentInfo._info = m_preprocessInfo;
    m_segmentInfo._token = InvalidChunkToken;
    m_segmentInfo._dateRangeInfo = NULL;
    m_segmentInfo._dateRangeCount = 0;
    m_segmentInfo._programDateTime = 0;
    m_segmentInfo._segmentDuration = 0;
    m_segmentInfo._bitrate = 0;
    m_segmentInfo._segmentStartTime = InvalidsegmentStartTime;
    m_segmentInfo._streamType = streamType;
    m_segmentInfo._horizontalRes = 0;
    m_segmentInfo._verticalRes = 0;
    m_iFrameSkipCount = iFrameSkipCount > 0 ? iFrameSkipCount : 1;
    m_segmentInfo.periodId = NULL;
    m_segmentInfo.periodIdLength = 0;
    m_segmentInfo._segmentPresentationTime = InvalidsegmentStartTime;
    m_segmentInfo._segmentIndex = segmentId;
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
        LOG_LOW("Freeing Memory Allocated To: " + m_identifier);
        // Free the memory associated with the segment
        if (m_downloadComplete && m_segmentBufferBeforeTrim.p_buff) {
            m_downloadCallback->freeCyclicObjectData(const_cast<ABR_CIRCULAR_BUFFER_ENTRY *>(&m_segmentBufferBeforeTrim));
        } else if (m_segmentBuffer.p_buff) {
            m_downloadCallback->freeCyclicObjectData(const_cast<ABR_CIRCULAR_BUFFER_ENTRY *>(&m_segmentBuffer));
        } else {
            LOG_LOW("Segment had no data");
        }
    } else if (m_segmentBuffer.p_buff != 0) {
        LOG_ERROR("No download callback associated with " + m_identifier + " THIS MAY CAUSE A MEMORY LEAK!");
    } else {
        if (!m_segmentData.empty()) {
            LOG_LOW("Freeing Pool Memory used for: " + m_identifier);
        }
    }
}

const ABR_CIRCULAR_BUFFER_ENTRY *DownloadableSegment::getBuffer() const {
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

const porting::string &DownloadableSegment::getLoggingId() const {
    return m_identifier;
}

const ABR_CHUNK_INFO &DownloadableSegment::getSegmentInfo() const {
    return m_segmentInfo;
}

unsigned long DownloadableSegment::getSegmentId() const {
    return m_segmentId;
}

void DownloadableSegment::setProgressSinceStartMs(const DurationMs progressSinceStartMs) {
    m_segmentInfo._msFromStart = static_cast<unsigned long>(progressSinceStartMs);
}

void DownloadableSegment::populateChunkInfo(const UtcTimeInstant& programDateTime,
                                            const DurationMs segmentDuration,
                                            const BitsPerSecond bitrate,
                                            int horizontalRes,
                                            int verticalRes ) {
    if (programDateTime.isValid()) {
        m_segmentInfo._programDateTime = static_cast<uint64_t>(programDateTime());
    } // otherwise will be 0 as set in the constructor of DownloadableSegment
    m_segmentInfo._segmentDuration = static_cast<unsigned long>(segmentDuration);
    m_segmentInfo._bitrate = static_cast<unsigned long>(bitrate);
    m_segmentInfo._horizontalRes = horizontalRes;
    m_segmentInfo._verticalRes = verticalRes;
}

void DownloadableSegment::setPeriodIdForThisSegment(porting::string& periodId) {
    m_periodId = periodId;
    m_segmentInfo.periodId = (unsigned char *)m_periodId.c_str();
    m_segmentInfo.periodIdLength = (unsigned int)m_periodId.length();
}

void DownloadableSegment::setSegmentStartTime(const uint64_t segmentStartTime) {
    m_segmentInfo._segmentStartTime = segmentStartTime;
}

void DownloadableSegment::setSegmentPresentationTimeline(const uint64_t segmentPresentationTime) {
    m_segmentInfo._segmentPresentationTime = segmentPresentationTime;
}

bool DownloadableSegment::isValid() const {
    return m_isValid;
}

int DownloadableSegment::getIframeSkipCountWhileTrickPlay() const {
    return m_iFrameSkipCount;
}

bool DownloadableSegment::isAvailable() const {
    return m_downloadComplete && m_isValid;
}

bool DownloadableSegment::isDownloaded() const {
    return m_downloadComplete;
}

bool DownloadableSegment::canDownloadSegment() const {
    return m_segmentCounter->isNextSegmentAvailable(porting::numeric_limits<unsigned long>::max());
}

unsigned char DownloadableSegment::getEcmTableId() const {
    return m_segmentParser->getEcmTableId();
}

void DownloadableSegment::invalidate() {
    m_isValid = false;
    m_downloadComplete = false;
}

void DownloadableSegment::parse() {
    bool isTimebaseResetRequired = isFirst();
    ABR_PTS_90_KHZ refPts = m_preprocessInfo.getReferencePts();

    if((m_segmentParser->getSegmentPayloadType() == SUBTITLE_TEXT ) &&
        isFirstSegmentAfterInternalDiscontinuity()){
        isTimebaseResetRequired = true;
    }

    if (m_segmentParser->getSegmentPayloadType() == ISO_BMFF_BOX_PAYLOAD) {
        if (m_segmentData.empty()) {
            m_segmentParser->parse(m_segmentBuffer, m_segmentInfo, m_isValid, isTimebaseResetRequired);
        } else {
            m_segmentParser->parse(m_segmentData.getCursor(), m_segmentInfo, m_isValid, isTimebaseResetRequired);
        }
        /* Ensure m_preprocessInfo and m_segmentInfo are synced */
        if(m_preprocessInfo.isReferencePtsUndefined()) {
            m_preprocessInfo.setReferencePts(m_segmentInfo._info.referencePts);
        }
    } else if(!m_bulkLocalised) {
        if (m_segmentParser->getSegmentPayloadType() == SUBTITLE_TEXT ||
            m_segmentParser->getSegmentPayloadType() == AUDIO_PAYLOAD) { // audio data is treated like subtitle data for download and parsing
                m_segmentParser->parse(m_segmentData.getCursor(), m_segmentInfo, m_isValid, isTimebaseResetRequired);
                // ensure m_preprocessInfo and m_segmentInfo are synced
                if(m_preprocessInfo.isReferencePtsUndefined()) {
                    m_preprocessInfo.setReferencePts(m_segmentInfo._info.referencePts);
                }
        } else {
            m_segmentParser->parse(m_segmentBuffer, m_segmentInfo, m_isValid, isTimebaseResetRequired);
        }
    } else {
        if(m_preprocessInfo.isReferencePtsUndefined()) {
            LOG_ERROR("Bulk localised chunk has no PTS: " + getLoggingId());
        }
    }

    if(refPts != ABR_PTS_90_KHZ_UNDEFINED) {
        // prefer PTS value we had before parsing, from CSM
        m_preprocessInfo.setReferencePts(refPts);
        m_segmentInfo._info.referencePts = refPts;
        m_segmentInfo._firstPTS = refPts;
    }

    if(m_segmentInfo._firstPTS == ABR_PTS_90_KHZ_UNDEFINED && (!m_preprocessInfo.isSubtitleMappingPtsUndefined() || !m_preprocessInfo.isReferencePtsUndefined())) {
        if(m_preprocessInfo.isSubtitleMappingPtsUndefined()) {
            m_segmentInfo._firstPTS = m_preprocessInfo.getReferencePts();
        } else {
            m_segmentInfo._firstPTS = m_preprocessInfo.getSubtitleMappingPts();
        }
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
        m_bitrate = calculateBitrate(getSize(), m_segmentDurationMs);
    }
}

unsigned long DownloadableSegment::getSize() const {
    return m_segmentBuffer.buff_length + m_segmentBuffer.buff_aux_length;
}

void DownloadableSegment::updateDownloadStatus(const Chunk::ChunkType &chunkType, const ABR_CIRCULAR_BUFFER_ENTRY &entry) {

    // Update the actual content details
    m_segmentBuffer = entry;

    // Once we have downloaded the last chunk of the segment...
    if (chunkType == Chunk::SEGMENT_VIDEO_END) {

        // Set our download complete flag and decrement availability at the segment counter
        m_downloadComplete = true;
        if (!m_sizeTracked) {
            m_segmentCounter->decrementAvailability(getSize());
        }
        m_sizeTracked = true;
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

void DownloadableSegment::setIsAlreadyInBuffer(const DurationMs contentAddedToBuffer) {
    m_alreadyInBuffer = contentAddedToBuffer;
}

DurationMs DownloadableSegment::getAmountAlreadyInBuffer() const {
    return m_alreadyInBuffer;
}

bool DownloadableSegment::isPreprocessInfoReady() {
    return m_preprocessInfo.isInitialised();
}

void DownloadableSegment::setPreprocessInfo(const PreprocessInfo &preprocessInfo) {
    m_preprocessInfo.clone(preprocessInfo);
    m_segmentInfo._info = m_preprocessInfo;
}

void DownloadableSegment::setPreprocessResult(const int preprocessResult) {
    m_preprocessResult = preprocessResult;
}

int DownloadableSegment::getPreprocessResult() const {
    return m_preprocessResult;
}

void DownloadableSegment::addCsmLicense(const porting::shared_ptr<CsmLicense>& license) {
    m_preprocessInfo.setCsmLicense(license);
}

void DownloadableSegment::setDateRangeInfo(ABR_DATE_RANGE_INFO *dateRangeInfo, unsigned long dateRangeCount, porting::shared_ptr<MetadataBase> metadata) {
    m_segmentInfo._dateRangeInfo = dateRangeInfo;
    m_segmentInfo._dateRangeCount = dateRangeCount;
    m_dateranges = metadata;
}

const crypt::DecryptionKey &DownloadableSegment::getDecryptionKey() const {
    return *m_decryptionKey;
}

void DownloadableSegment::trimBuffer(const Padding& paddingInfo) {
    // Trim left hand
    if(paddingInfo.getFront() > 0) {
        Chunk::trimBufferLeft(m_segmentBuffer, paddingInfo.getFront());
    }
    // Trim right hand
    if(paddingInfo.getRear() > 0) {
        Chunk::trimBufferRight(m_segmentBuffer, paddingInfo.getRear());
    }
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

void DownloadableSegment::setSegmentData(const Fragment& fragment, HttpHandleWrapper::Ptr handle) {
    m_segmentData.setSegmentData(fragment, handle);
    m_downloadComplete = true;
}

void DownloadableSegment::trimSegmentData(const unsigned int left, const unsigned int right) {
    m_segmentData.trimBuffer(left, right);
}

const ScatterCursor& DownloadableSegment::getSegmentCursor() const {
    return m_segmentData.getCursor();
}

ByteRange DownloadableSegment::getUriByteRange() const {
    return m_uriByteRange;
}

bool DownloadableSegment::IsIFrame() {
    return m_isIFrame;
}

void DownloadableSegment::setBulkLocalised(bool bulkLocalised) {
    m_bulkLocalised = bulkLocalised;
}

bool DownloadableSegment::isBulkLocalised() const {
    return m_bulkLocalised;
}

bool DownloadableSegment::isFirstSegmentAfterDiscontinuity() const {
    return m_isFirstAfterDiscontinuity;
}

void DownloadableSegment::setFirstSegmentAfterDiscontinuity() {
    m_isFirstAfterDiscontinuity = true;
}
bool DownloadableSegment::isFirstSegmentAfterInternalDiscontinuity() const {
    return m_isFirstAfterInternalDiscontinuity;
}

void DownloadableSegment::setFirstSegmentAfterInternalDiscontinuity() {
    m_isFirstAfterInternalDiscontinuity = true;
}

porting::shared_ptr<SegmentCount> DownloadableSegment::getSegmentCounter() const {
    return m_segmentCounter;
}

void DownloadableSegment::setChunkToken(ABR_CHUNK_TOKEN token) {
    m_segmentInfo._token = token;
}

ABR_CHUNK_TOKEN DownloadableSegment::getChunkToken() const {
    return m_segmentInfo._token;
}

ABR_PTS_90_KHZ DownloadableSegment::getSegmentReferencePts() const {
    return m_segmentInfo._info.referencePts;
}

iso13818_1::PCR DownloadableSegment::getSegmentReferencePtsAsPcr() const {
    return iso13818_1::PCR(m_segmentInfo._info.referencePts, 0);
}

bool DownloadableSegment::hasValidSegmentReferencePts() const {
    return (m_segmentInfo._info.referencePts != ABR_PTS_90_KHZ_UNDEFINED);
}

void DownloadableSegment::deliverStartOfChunk(DelivererCallback& callback) {
    if(m_preprocessInfo.addCsmLicenseToDrmMetadata()) {
        LOG_MILESTONE("Sending License from CSM in start-of-chunk callback");
    }
    m_segmentInfo._info = m_preprocessInfo;

    callback.handleStartOfChunk(&m_segmentInfo);
}

} // namespace abr // LCOV_EXCL_LINE
