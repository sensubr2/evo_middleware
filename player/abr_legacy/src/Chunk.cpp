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
#include "Chunk.h"
#include "ChunkSegmenter.h"

#include "AbrCommon.h"
#include "ContiguousBuffer.h"
#include "DownloadableSegment.h"
#include "GroupedSegmentList.h"
#include "TrickModeFilter.h"
#include "TSPacket.h"
#include "PMT.h"
#include "MpegNumbers.h"

namespace legacy_abr {

static const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };

/// Static function to trim some data from the rhs of a circular buffer
void Chunk::trimBuffer(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned int rhsTrimLen) {
    
    // If there is no aux buffer used then the calculation is simple
    if (buf.buff_aux_length == 0) {
        buf.buff_length -= rhsTrimLen;
    } else {
        
        // Otherwise take the aux buffer into account
        if (buf.buff_aux_length > rhsTrimLen) {
            buf.buff_aux_length -= rhsTrimLen;
        } else {
            buf.buff_length -= rhsTrimLen - buf.buff_aux_length;
            buf.buff_aux_length = 0;
            buf.p_buff_aux = 0;
        }
    }
}


Chunk::Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
    const ChunkType chunkType, 
    const DeliveryStatus deliveryStatus,
    const trick_mode::TrickModeConfiguration trickModeConfiguration) :
    m_downloadableSegment(downloadableSegment),
    m_buf(emptyEntry),
    m_chunkType(chunkType),
    m_deliveryStatus(deliveryStatus) {
}

Chunk::Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
             const ChunkType chunkType,
             const DeliveryStatus deliveryStatus, 
             const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buf,
             const unsigned int bufferOffset, 
             const BitsPerSecond representationObservedBitrate) :
    m_downloadableSegment(downloadableSegment),
    m_buf(buf),
    m_bufferOffset(bufferOffset),
    m_chunkType(chunkType),
    m_deliveryStatus(deliveryStatus),
    m_representationObservedBitrate(representationObservedBitrate) {

    // This constructor should never be called for a zero-sized chunk - but if it is 
    // we need to log the error and ensure it is processed safely
    if (!m_buf.p_buff) {
        LOG_ERROR("Attempt made to create a zero sized content chunk - publishing a MISSING_VIDEO chunk instead");
        m_chunkType = MISSING_VIDEO; 
        m_downloadableSegment->invalidate();
    } else {
        // This chunk represents actual TS data so we need to update the status of our DownloadableSegment
        m_downloadableSegment->updateDownloadStatus(chunkType, m_buf);
    }
}

Chunk::Chunk(porting::shared_ptr<Chunk> chunk, 
             const unsigned int bufferOffsetLeft,
             const unsigned int bufferOffsetRight,
             const ChunkType chunkType) :
    m_downloadableSegment(chunk->m_downloadableSegment),
    m_buf(chunk->m_buf),
    m_bufferOffset(bufferOffsetLeft),
    m_chunkType(chunkType),
    m_deliveryStatus(chunk->m_deliveryStatus),
    m_representationObservedBitrate(chunk->m_representationObservedBitrate) {
    
    // Adjust the underlying buffer entry to take into account bufferOffsetRight...
    if (bufferOffsetRight > 0) {
        trimBuffer(m_buf, bufferOffsetRight);
    }
}

Chunk::~Chunk() {
}

Chunk::operator const DEPRECATED_ABR_CHUNK_INFO &() const {
    return m_downloadableSegment->getSegmentInfo();
}

bool Chunk::isSegmentAvailable() const {
    return m_downloadableSegment->isAvailable();
}

bool Chunk::isSegmentDownloaded() const {
    return m_downloadableSegment->isDownloaded();
}

bool Chunk::canDownloadSegment() const {
    return m_downloadableSegment->canDownloadSegment();
}

const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *Chunk::getSegmentBuffer() const {
    return m_downloadableSegment->getBuffer();
}

const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY Chunk::getChunkBuffer() const {
    
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY chunkBuffer = m_buf;
    
    if (m_buf.buff_length > m_bufferOffset) {
        chunkBuffer.p_buff = m_buf.p_buff + m_bufferOffset;
        chunkBuffer.buff_length = m_buf.buff_length - m_bufferOffset;
    } else {
        unsigned int auxOffset = m_bufferOffset - m_buf.buff_length;
        chunkBuffer.p_buff = m_buf.p_buff_aux + auxOffset;
        chunkBuffer.buff_length = m_buf.buff_aux_length - auxOffset;
        chunkBuffer.p_buff_aux = 0;
        chunkBuffer.buff_aux_length = 0;
    }
    
    return chunkBuffer;
}

bool Chunk::isFlushTrigger() const {
    return false;
}

bool Chunk::isSendInfoType() const {
    return false;
}

bool Chunk::isSendStatsType() const {
    return false;
}

bool Chunk::isDownloadInitialiser() const {
    return false;
}

Chunk::ChunkType Chunk::getChunkType() const {
    return m_chunkType;
}

void Chunk::setChunkType(ChunkType chunkType) {
    m_chunkType = chunkType;
}

unsigned long Chunk::getSegmentBufferUsage() const {
    return m_buf.buff_length + m_buf.buff_aux_length;
}

legacy_iso13818_1::PCR Chunk::getReferencePcr() const {
    return m_referencePcr;
}

void Chunk::setReferencePcr(const legacy_iso13818_1::PCR& ref) {
    m_referencePcr = ref;
}

bool Chunk::isPacketAligned() const {
    unsigned int alignmentLen =
        m_downloadableSegment->getSegmentParser()->getPayloadAlignmentLen();
    /* 0 is the same as saying "any alignment is OK" */
    if (alignmentLen == 0) {
        return true;
    }

    return (getSegmentBufferUsage() % alignmentLen) == 0;
}

bool Chunk::isFullEncryptionAligned() const {
    const unsigned int encryptionBlockSize = 16;
    return (getSegmentBufferUsage() % encryptionBlockSize) == 0;
}

void Chunk::invalidateSegment() {
    m_downloadableSegment->invalidate();
}

Chunk::DeliveryStatus Chunk::getDeliveryStatus() const {
    return m_deliveryStatus;
}

bool Chunk::containsSegmentData() const {
    return (m_chunkType == SEGMENT_VIDEO_START ||
            m_chunkType == SEGMENT_VIDEO_MIDDLE ||
            m_chunkType == SEGMENT_VIDEO_END);
}

unsigned int Chunk::getBufferOffset() const {
    return m_bufferOffset;
}

bool Chunk::isFirstSegment() const {
    return m_downloadableSegment->isFirst();
}
    
bool Chunk::isLastSegment() const {
    return m_downloadableSegment->isLast();
}
    
const porting::string &Chunk::getSegmentPath() const {
    return m_downloadableSegment->getAbsolutePath();
}

unsigned char Chunk::getSegmentEcmTableId() const {
    return m_downloadableSegment->getEcmTableId();
}

unsigned long Chunk::getSegmentId() const {
    return m_downloadableSegment->getSegmentId();
}

void Chunk::parseSegment() {
    m_downloadableSegment->parse();
}

bool Chunk::requiresClearContentForSplit() const {
    ///@TODO: wire this up correctly if deliverer requires clear content (i.e. demux enabled).
    /// note that this todo is deferred until demux output with ext media is supported/required
    return false;
}

void Chunk::split() {
    legacy_abr::porting::shared_ptr<SegmentParserBase> parser = getSegmentParser();
    if(parser.get() != NULL) {
        parser->getSplitter().generateSegments(*this);
    }
}

MultipleStreamContext *Chunk::getMultipleStreamContext() {
    legacy_abr::porting::shared_ptr<SegmentParserBase> parser = getSegmentParser();
    return parser.get() != NULL ? parser->getMultipleStreamContext() : NULL;
}

porting::shared_ptr<SegmentParserBase> Chunk::getSegmentParser() {
    return m_downloadableSegment->getSegmentParser();
}

bool Chunk::isTsSegment() const {
    return (m_downloadableSegment->getSegmentParser()->getSegmentPayloadType() == TS_PAYLOAD);
}

bool Chunk::isIsoBmffSegment() const {
    return (m_downloadableSegment->getSegmentParser()->getSegmentPayloadType() == ISO_BMFF_BOX_PAYLOAD);
}

bool Chunk::isSubtitleSegment() const {
    return (m_downloadableSegment->getSegmentParser()->getSegmentPayloadType() == SUBTITLE_TEXT);
}

bool Chunk::isAudioSegment() const {
    return (m_downloadableSegment->getSegmentParser()->getSegmentPayloadType() == AUDIO_PAYLOAD);
}


porting::string Chunk::getIdentifyingString() const {
    
    porting::string identifier(m_downloadableSegment->getAbsolutePath());
    identifier += getChunkTypeString() +  
                  "at buffer offset " +
                  porting::lexical_cast<porting::string>(m_bufferOffset);
    identifier += porting::string(" first PTS: ") + porting::lexical_cast<porting::string>(getDownloadableSegment()->getSegmentInfo()._firstPTS);
    
    return identifier;
}

porting::string Chunk::getChunkTypeString() const {
    
    porting::string chunkType;
    switch (static_cast<Chunk::ChunkType>(m_chunkType)) {
        case SEGMENT_VIDEO_START :      chunkType = " SEGMENT_VIDEO_START ";      break;
        case SEGMENT_VIDEO_END :        chunkType = " SEGMENT_VIDEO_END ";        break;
        case SEGMENT_VIDEO_MIDDLE :     chunkType = " SEGMENT_VIDEO_MIDDLE ";     break;
        case SEGMENT_SUBTITLE :         chunkType = " SEGMENT_SUBTITLE ";         break;
        case SEGMENT_AUDIO :            chunkType = " SEGMENT_AUDIO ";            break;
        case MISSING_VIDEO :            chunkType = " MISSING_VIDEO ";            break;
        case MISSING_AUDIO :            chunkType = " MISSING_AUDIO ";            break;
        case BUFFER_RECEIVER_IS_STUCK : chunkType = " BUFFER_RECEIVER_IS_STUCK "; break;
        case FLUSH :                    chunkType = " FLUSH ";                    break;
        case ASSET_CHANGE :             chunkType = " ASSET_CHANGE ";             break;
        case DOWNLOAD_INITIALISER :     chunkType = " DOWNLOAD_INITIALISER ";     break;
        case ABANDON_CURRENT_SEGMENT :  chunkType = " ABANDON_CURRENT_SEGMENT ";  break;
        default:
            // default case required for MISRA compliance - if this is an error it needs to be handled as such
            break;
    }
    return chunkType;
}

void Chunk::updateSegmentPlaintext() {
    m_downloadableSegment->updatePlaintext();
}

bool Chunk::canPreprocess() {
    return m_downloadableSegment->canPreprocess();
}

void Chunk::getIndexData(porting::vector<IndexData::Index> &indexes) const {
    return m_downloadableSegment->getIndexData(indexes);
}

EncryptionState Chunk::getEncryptionData(char &polarity, porting::vector<unsigned char> &iv) const {
    return m_downloadableSegment->getEncryptionData(polarity, iv);
}

EncryptionState Chunk::getEncryptionState(const bool reEvaluateState) {
    return m_downloadableSegment->getEncryptionState(reEvaluateState);
}

void Chunk::setSegmentPreprocessInfo(const PreprocessInfo &preprocessInfo) {
    m_downloadableSegment->setPreprocessInfo(preprocessInfo);
}

porting::shared_ptr<DownloadableSegment> Chunk::getDownloadableSegment() const {
    return m_downloadableSegment;
}

void Chunk::trimBufferLength(const unsigned long rhsTrimLen) {
    const unsigned long oldLength = getSegmentBufferUsage();
    const unsigned long trimAmount = porting::min(rhsTrimLen, oldLength);
    LOG_LOW("Updating buffer length from " + porting::lexical_cast<porting::string>(oldLength) + " to " + porting::lexical_cast<porting::string>(oldLength - trimAmount));
    trimBuffer(m_buf, trimAmount);
    m_downloadableSegment->trimBufferLength(trimAmount);
}
  
unsigned int Chunk::getCircularBufferWrapBytes() {
    unsigned int wrappedContent = 0;
    
    if (m_bufferOffset < m_buf.buff_length) {
        wrappedContent = m_buf.buff_aux_length;
    }
    
    return wrappedContent;
}

bool Chunk::segmentWrapsCircularBuffer() {
    return m_downloadableSegment->wrapsCircularBuffer();
}

abr_uint16_t Chunk::getPesID() const {
    return m_downloadableSegment->getPesID();
}

const porting::vector<char> &Chunk::getSubtitleBuffer() const {
    return m_downloadableSegment->getSubtitleBuffer();
}

legacy_iso13818_1::PCR Chunk::getFirstPts() const {
     return legacy_iso13818_1::PCR(getDownloadableSegment()->getSegmentInfo()._firstPTS, 0);
}

} // namespace legacy_abr

