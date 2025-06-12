/*
 * Copyright (c) 2012: NDS Limited 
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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8MediaSourceUriTagData.h"

#include "M3u8ParserErrorHandler.h"

namespace legacy_abr {

namespace m3u8 {

M3u8MediaSourceUriTagData::M3u8MediaSourceUriTagData(porting::shared_ptr<M3u8MediaSourceSet> &mediaSourceSet, M3u8ParserErrorHandler &errorHandler) : 
    m_mediaSourceSet(mediaSourceSet),
    m_errorHandler(errorHandler) {
    resetTagData();
}

void M3u8MediaSourceUriTagData::setDurationMs(const unsigned long durationMs) {
    m_durationMs = durationMs;
}

void M3u8MediaSourceUriTagData::setUTCasEpochMs(UtcTimeInstant utcTimeAsEpocMs){
    m_utcAsEpochMs = utcTimeAsEpocMs;
}

void M3u8MediaSourceUriTagData::setByteRange(abr_uint64_t length, abr_uint64_t offset) {
    m_hasByteRange = true;
    m_byteRange = ByteRange(length, offset);
}

void M3u8MediaSourceUriTagData::setByteRange(abr_uint64_t length) {
    if(m_byteRangePreviousSegment.get() == NULL) {
        m_errorHandler.logM3u8Error("EXT-X-BYTERANGE with no offset can not be first BYTERANGE tag.");
    } else if(!m_byteRangePreviousSegment->hasByteRange()) {
        m_errorHandler.logM3u8Error("EXT-X-BYTERANGE with no offset but previous uri didn't have a BYTERANGE.");
    } else if(m_byteRangePreviousSegment->getAbsoluteUri().empty()) {
        m_errorHandler.logM3u8Error("EXT-X-BYTERANGE with no offset but previous uri is unknown.");
    } else {
        m_hasByteRange = true;
        m_byteRangeNeedsSameUri = true;
        m_byteRange = ByteRange(length, m_byteRangePreviousSegment->getByteRange().getNextStart());
    }
}

void M3u8MediaSourceUriTagData::commit(porting::shared_ptr<ByteRangeUri>& uriDetails, int &mediaSequence, porting::shared_ptr<crypt::DecryptionKey> decryptionKey, const DurationMs targetDurationMs, const int versionNumber, const bool iframesOnly) {
    if(m_byteRangeNeedsSameUri) {
        m_byteRangeNeedsSameUri = false;
        if(static_cast<const porting::string&>(m_byteRangePreviousSegment->getAbsoluteUri()) != static_cast<const porting::string&>(uriDetails->getAbsoluteUri())) {
            m_errorHandler.logM3u8Error("EXT-X-BYTERANGE with no offset must use same URI as previous segment.");
        }
    }
    
    if (!m_errorHandler.m_errorOccurred) {
        if (!m_mediaSourceSet.get()) {
            m_mediaSourceSet.reset(new M3u8MediaSourceSet(targetDurationMs,versionNumber, iframesOnly));
        }
        if(m_hasByteRange) {
            uriDetails->setByteRange(m_byteRange);
        }
        if(m_remoteInfo.m_durationMs != 0) {
            // having m_durationMs being 0 is bad, rest of system assumes segments have non-zero duration
            // copy duration from remote info
            m_durationMs = m_remoteInfo.m_durationMs;
        }
        m_mediaSourceSet->push_back(M3u8MediaSource(uriDetails, mediaSequence++, m_durationMs, m_utcAsEpochMs, decryptionKey));
        m_mediaSourceSet->back().m_remoteInfo = m_remoteInfo;
    }
    resetTagData();
    m_byteRangePreviousSegment = uriDetails;
}

void M3u8MediaSourceUriTagData::resetTagData() {
    m_durationMs = 0;
    m_utcAsEpochMs = UtcTimeInstant();
    m_remoteInfo = M3u8MediaSource::RemoteInfo();
    m_hasByteRange = false;
    m_byteRange = ByteRange();
}

bool M3u8MediaSourceUriTagData::empty() const {
    return m_mediaSourceSet.get() == 0;
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
