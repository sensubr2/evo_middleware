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

#include "M3u8MediaSource.h"

namespace abr {

namespace m3u8 {

    M3u8MediaSource::M3u8MediaSource(porting::shared_ptr<ByteRangeUri>& uri,
        porting::shared_ptr<ByteRangeUri>& mediaInitSectionUri,
        const unsigned long mediaSequenceNo,
        const DurationMs durationMs,
        const DurationNanos durationNanos,
        const UtcTimeInstant utcAsEpochMs,
        porting::shared_ptr<crypt::DecryptionKey> decryptionKey,
        const bool isFirstAfterDiscontinuity,
        const int discontinuitySequence,
        const int discontinuityOffset) :
        m_uriDetails(uri),
        m_mediaInitSectionUriDetails(mediaInitSectionUri),
        m_mediaSequenceNo(mediaSequenceNo),
        m_durationMs(durationMs),
        m_durationNanos(durationNanos),
        m_utcAsEpochMs(utcAsEpochMs),
        m_decryptionKey(decryptionKey),
        m_isFirstAfterDiscontinuity(isFirstAfterDiscontinuity),
        m_discontinuitySequence(discontinuitySequence),
        m_discontinuityOffsetFromPrevious(discontinuityOffset) {
        if (m_durationNanos == 0) {
            m_durationNanos = DurationHelpers::Ms(m_durationMs);
        } else {
            m_hasNanoGranularity = true;
        }
}

bool M3u8MediaSource::isFirstSegmentAfterDiscontinuity() const {
    return m_isFirstAfterDiscontinuity;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
