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
#include "TSPacket.h"
#include "IsoBmffSegmentParser.h"
#include "PMT.h"
#include "MpegNumbers.h"

namespace abr {

static const ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };

/// Static function to trim some data from the rhs of a circular buffer
void Chunk::trimBufferLeft(ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned long lhsTrimLen) {
    // Re-adjust size of trim len if trim len is bigger than the size
    lhsTrimLen = porting::min(lhsTrimLen, buf.buff_length + buf.buff_aux_length);
    // if lhsTrimLen is smaller than buff_length, just reduce the size and pointer
    if(lhsTrimLen < buf.buff_length) {
        buf.p_buff += lhsTrimLen;
        buf.buff_length -= lhsTrimLen;
    } else {
        // if lhsTrimLen is same to or bigger than buf.buff_length,
        // blow away the front buffer and make the aux buffer to be the front buffer
        // after additional reduce for the remained trim amount
        unsigned long trimAmount = lhsTrimLen - buf.buff_length;
        buf.p_buff = buf.p_buff_aux + trimAmount;
        buf.buff_length= buf.buff_aux_length - trimAmount;
        buf.p_buff_aux = 0;
        buf.buff_aux_length = 0;
    }
}

/// Static function to trim some data from the rhs of a circular buffer
void Chunk::trimBufferRight(ABR_CIRCULAR_BUFFER_ENTRY &buf, unsigned long rhsTrimLen) {
    // Re-adjust size of trim len if trim len is bigger than the size
    rhsTrimLen = porting::min(rhsTrimLen, buf.buff_length + buf.buff_aux_length);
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
    const trick_mode::TrickModeConfiguration trickModeConfiguration,
    const int entryNum,
    const DurationMs durationUntilFrameMs,
    const unsigned int streamInfo) :
    m_downloadableSegment(downloadableSegment),
    m_buf(emptyEntry),
    m_downloadCallback(NULL),
    m_chunkType(chunkType),
    m_deliveryStatus(deliveryStatus),
    m_entryNum(entryNum),
    m_durationUntilFrameMs(durationUntilFrameMs),
    m_streamInfo(streamInfo) {
}

Chunk::Chunk(porting::shared_ptr<DownloadableSegment> downloadableSegment,
             const ChunkType chunkType,
             const DeliveryStatus deliveryStatus,
             const ABR_CIRCULAR_BUFFER_ENTRY &buf,
             HttpDownloadCallback *downloadCallback,
             const unsigned int bufferOffset,
             const BitsPerSecond representationObservedBitrate,
             const int entryNum,
             const DurationMs durationUntilFrameMs,
             const unsigned int streamInfo) :
    m_downloadableSegment(downloadableSegment),
    m_buf(buf),
    m_downloadCallback(downloadCallback),
    m_bufferOffset(bufferOffset),
    m_chunkType(chunkType),
    m_deliveryStatus(deliveryStatus),
    m_representationObservedBitrate(representationObservedBitrate),
    m_entryNum(entryNum),
    m_durationUntilFrameMs(durationUntilFrameMs),
    m_streamInfo(streamInfo) {

    // This constructor should never be called for a zero-sized chunk - but if it is
    // we need to log the error and ensure it is processed safely
    if (!m_buf.p_buff) {
        LOG_ERROR("Attempt made to create a zero sized content chunk - publishing a MISSING_VIDEO chunk instead");
        m_chunkType = MISSING_VIDEO;
        m_downloadableSegment->invalidate();
    } else if (VIDEO_IFRAME != chunkType) {
        // This chunk represents actual TS data so we need to update the status of our DownloadableSegment
        // For video iframe chunk type, the downloadable segment is already fully updated.
        m_downloadableSegment->updateDownloadStatus(chunkType, m_buf);
    }
}

Chunk::Chunk(porting::shared_ptr<Chunk> chunk,
             const unsigned int bufferOffsetLeft,
             const unsigned int bufferOffsetRight,
             const ChunkType chunkType,
             const int entryNum,
             const DurationMs durationUntilFrameMs) :
    m_downloadableSegment(chunk->m_downloadableSegment),
    m_buf(chunk->m_buf),
    m_downloadCallback(NULL),
    m_bufferOffset(bufferOffsetLeft),
    m_chunkType(chunkType),
    m_deliveryStatus(chunk->m_deliveryStatus),
    m_representationObservedBitrate(chunk->m_representationObservedBitrate),
    m_entryNum(entryNum),
    m_durationUntilFrameMs(durationUntilFrameMs) {

    // Adjust the underlying buffer entry to take into account bufferOffsetRight...
    if (bufferOffsetRight > 0) {
        trimBufferRight(m_buf, bufferOffsetRight);
    }
}

Chunk::~Chunk() {
    if ((VIDEO_IFRAME == m_chunkType) && m_buf.p_buff && m_downloadCallback)
    {
        m_downloadCallback->freeCyclicObjectData(const_cast<ABR_CIRCULAR_BUFFER_ENTRY *>(&m_buf));
    }
}

Chunk::operator const ABR_CHUNK_INFO &() const {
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

int Chunk::getIframeSkipCountWhileTrickPlay() const {
    return m_downloadableSegment->getIframeSkipCountWhileTrickPlay();
}

const ABR_CIRCULAR_BUFFER_ENTRY *Chunk::getSegmentBuffer() const {
    return m_downloadableSegment->getBuffer();
}

const ABR_CIRCULAR_BUFFER_ENTRY Chunk::getChunkBuffer() const {

    ABR_CIRCULAR_BUFFER_ENTRY chunkBuffer = m_buf;

    if (m_buf.buff_length > m_bufferOffset) {
        chunkBuffer.p_buff = m_buf.p_buff + m_bufferOffset;
        chunkBuffer.buff_length = m_buf.buff_length - m_bufferOffset;
    } else {
        unsigned long auxOffset = m_bufferOffset - m_buf.buff_length;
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

bool Chunk::isCsmLicenseType() const {
    return false;
}

Chunk::ChunkType Chunk::getChunkType() const {
    return m_chunkType;
}

void Chunk::setChunkType(ChunkType chunkType) {
    m_chunkType = chunkType;
}

void Chunk::setFlags(unsigned int pflags) {
    m_streamInfo = (pflags & STREAM_FLAGS_SUBSET);
}

unsigned int Chunk::flags() const {
    return m_streamInfo;
}

unsigned long Chunk::getSegmentBufferUsage() const {
    return m_buf.buff_length + m_buf.buff_aux_length;
}

iso13818_1::PCR Chunk::getReferencePcr() const {
    return m_referencePcr;
}

void Chunk::setReferencePcr(const iso13818_1::PCR& ref) {
    m_referencePcr = ref;
}

bool Chunk::isPacketAligned() const {
    unsigned long alignmentLen =
            m_downloadableSegment->getSegmentParser()->getPayloadAlignmentLen();

    /* 0 is the same as saying "any alignment is OK" */
    if (alignmentLen == 0) {
        return true;
    }

    return (getSegmentBufferUsage() % alignmentLen) == 0;
}

void Chunk::invalidateSegment() {
    m_downloadableSegment->invalidate();
}

bool Chunk::containsSegmentData() const {
    return (m_chunkType == SEGMENT_VIDEO_START ||
            m_chunkType == SEGMENT_VIDEO_MIDDLE ||
            m_chunkType == SEGMENT_VIDEO_END);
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

porting::string Chunk::getLabelledBitrate() const {
    return m_downloadableSegment->getLabelledBitrate();
}

void Chunk::parseSegment() {
    m_downloadableSegment->parse();
}

void Chunk::split() {
    abr::porting::shared_ptr<SegmentParserBase> parser = getSegmentParser();
    if(parser.get() != NULL) {
        parser->getSplitter().generateSegments(*this);
    }
}
/*MultipleStreamContext *Chunk::getMultipleStreamContext() {
    abr::porting::shared_ptr<SegmentParserBase> parser = getSegmentParser();
    return parser.get() != NULL ? parser->getMultipleStreamContext() : NULL;
}*/

porting::shared_ptr<SegmentParserBase> Chunk::getSegmentParser() const {
    return m_downloadableSegment->getSegmentParser();
}

bool Chunk::isTsSegment() const {
    bool retVal = false;
    porting::shared_ptr<SegmentParserBase> segmentParser = getSegmentParser();
    if (segmentParser.get()) {
        retVal = (segmentParser->getSegmentPayloadType() == TS_PAYLOAD);
    }
    return retVal;
}

bool Chunk::isIsoBmffSegment() const {
    bool retVal = false;
    porting::shared_ptr<SegmentParserBase> segmentParser = getSegmentParser();
    if (segmentParser.get()) {
        retVal = (segmentParser->getSegmentPayloadType() == ISO_BMFF_BOX_PAYLOAD);
    }
    return retVal;
}

porting::string Chunk::getIdentifyingString() const {

    porting::string identifier(m_downloadableSegment->getLoggingId());
    identifier += getChunkTypeString() +
                  "at buffer offset " +
                  porting::lexical_cast<porting::string>(m_bufferOffset);
    ABR_PTS_90_KHZ pts(getDownloadableSegment()->getSegmentInfo()._firstPTS);
    if(pts != ABR_PTS_90_KHZ_UNDEFINED) {
        identifier += porting::string(" first PTS: ") + porting::lexical_cast<porting::string>(pts);
    }
    if (m_entryNum >= 0) {
        identifier += porting::string(", entryNum: ") + porting::lexical_cast<porting::string>(m_entryNum);
    }
    if (m_downloadableSegment->isFirst()) {
        identifier += porting::string(" [first]");
    }
    if (m_downloadableSegment->isFirstSegmentAfterInternalDiscontinuity()) {
        identifier += porting::string(" [IntDisc]");
    } else {
        if (m_downloadableSegment->isFirstSegmentAfterDiscontinuity()) {
            identifier += porting::string(" [Discon]");
        }
    }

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

porting::shared_ptr<DownloadableSegment> Chunk::getDownloadableSegment() const {
    return m_downloadableSegment;
}

void Chunk::trimBuffer(const Padding& paddingInfo) {
    #ifdef ABR_ENABLE_LOGGING
    const unsigned long oldLength = getSegmentBufferUsage();
    #endif
    // Trim left hand
    if(paddingInfo.getFront() > 0) {
        trimBufferLeft(m_buf, paddingInfo.getFront());
    }
    // Trim right hand
    if(paddingInfo.getRear() > 0) {
        trimBufferRight(m_buf, paddingInfo.getRear());
    }
    LOG_LOW("Updating buffer length from " + porting::lexical_cast<porting::string>(oldLength) + " to " + porting::lexical_cast<porting::string>(getSegmentBufferUsage()));
    m_downloadableSegment->trimBuffer(paddingInfo);
}

unsigned int Chunk::getCircularBufferWrapBytes() {
    unsigned int wrappedContent = 0;

    if (m_bufferOffset < m_buf.buff_length) {
        wrappedContent = static_cast<unsigned int>(m_buf.buff_aux_length);
    }

    return wrappedContent;
}

abr_uint16_t Chunk::getPesID() const {
    return m_downloadableSegment->getPesID();
}

const ScatterCursor& Chunk::getSegmentCursor() const {
    return m_downloadableSegment->getSegmentCursor();
}

iso13818_1::PCR Chunk::getFirstPts() const {
     return iso13818_1::PCR(getDownloadableSegment()->getSegmentInfo()._firstPTS, 0);
}

bool Chunk::isBulkLocalised() const {
    return m_downloadableSegment->isBulkLocalised();
}
bool Chunk::isSubOnlyFlush() const {
    return false;
}

void Chunk::setChunkToken(ABR_CHUNK_TOKEN token) {
    getDownloadableSegment()->setChunkToken(token);
}
ABR_CHUNK_TOKEN Chunk::getChunkToken() const {
    return getDownloadableSegment()->getChunkToken();
}

void Chunk::deliverStartOfChunk(DelivererCallback& callback) {
    return getDownloadableSegment()->deliverStartOfChunk(callback);
}

bool Chunk::isoDataIsEncrypted() {
    bool isEncrypted = false;

    porting::shared_ptr<SegmentParserBase> segmentParser = getSegmentParser();
    IsoBmffSegmentParser *isoFrag;
    isoFrag = static_cast<IsoBmffSegmentParser *>(segmentParser.get());
    if (isoFrag) {
        isEncrypted = isoFrag->isContentEncrypted();
    }

    return isEncrypted;
}

bool Chunk::tsDataContainsSyncByte(const ABR_CIRCULAR_BUFFER_ENTRY& entry) {
    ScatterCursor sc;
    if(entry.p_buff != NULL && entry.buff_length > 0) {
        sc.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff), entry.buff_length);
    }
    if(entry.p_buff_aux != NULL && entry.buff_aux_length > 0) {
        sc.addBuffer(reinterpret_cast<uint8_t*>(entry.p_buff_aux), entry.buff_aux_length);
    }
    return tsDataContainsSyncByte(sc);
}

bool Chunk::tsDataContainsSyncByte(const ScatterCursor& cursor) {
    bool containsSyncByte = false;
    if(cursor.getRemainingBytes() > 0) {
        // check first few sync bytes are present
        bool syncByteFound = false;
        int bytesFound = 0;
        ScatterCursor buffer(cursor);
        while(bytesFound < 5 && cursor.getRemainingBytes() > iso13818_1::TS_PACKET_SIZE) {
            const unsigned char syncByte = buffer.get8();
            buffer.move(iso13818_1::TS_PACKET_SIZE - 1);

            if(syncByte == iso13818_1::SYNC_BYTE) {
                syncByteFound = true;
                ++bytesFound;
            } else {
                syncByteFound = false;
                break;
            }
        }

        if(syncByteFound) {
            containsSyncByte = true;
        }
    }
    return containsSyncByte;
}

int Chunk::getEntryNum() {
    return m_entryNum;
}

DurationMs Chunk::getDurationUntilFrameMs() {
    return m_durationUntilFrameMs;
}

} // namespace abr // LCOV_EXCL_LINE

