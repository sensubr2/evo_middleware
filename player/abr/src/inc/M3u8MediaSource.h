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
#ifndef M3U8MEDIASOURCE_H
#define M3U8MEDIASOURCE_H

#include "AbrCommon.h"
#include "DecryptionKey.h"
#include "Primitive.h"
#include "UtcTimeInstant.h"
#include "ByteRangeUri.h"
#include "DownloadableSegment.h"

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

/**
 * Represents a media source entry in an M3u8 file.
 */
struct M3u8MediaSource {

    /**
     * @brief The RemoteInfo struct holds the duration and the url of a remote segemt
     * not downloaded yet.
     */
    struct RemoteInfo {
        Primitive<DurationMs,0> m_durationMs;
        porting::shared_ptr<Uri> m_uri;
        abr::ByteRange          m_byteRange;
    };

    RemoteInfo m_remoteInfo;

    /// The URI and byte range details for the media source.
    porting::shared_ptr<ByteRangeUri> m_uriDetails;

    /// The URI and byte range details for the media initialization section.
    porting::shared_ptr<ByteRangeUri> m_mediaInitSectionUriDetails;

    /// The sequence number of the media source.
    Primitive<unsigned long> m_mediaSequenceNo;

    /// The duration of the media source in milliseconds.
    Primitive<DurationMs> m_durationMs;

    // some audio streams will contain nanosecond granularity. If it's present we should use it for our delivery slot logic
    Primitive<bool, false> m_hasNanoGranularity;
    Primitive<DurationNanos> m_durationNanos; // didnt want to just use Ns as thought it might be too subtle a difference from Ms

    /// the UTC time associated to the begining of this segment, represented as epoc time.
    UtcTimeInstant m_utcAsEpochMs;

    /// The decryption information associated with this media source.
    porting::shared_ptr<crypt::DecryptionKey> m_decryptionKey;

    /// A flag to indicate if this media source follows a discontinuity tag.
    Primitive<bool, false> m_isFirstAfterDiscontinuity;

    /// The sequence number of the discontinuity sequence this media source is part of
    Primitive<int> m_discontinuitySequence;

    /// The offest within the discontinuity sequence of this media source from the
    /// previous discontinuity tag.
    /// A value of 0 indicates no offset within the sequence.
    Primitive<int> m_discontinuityOffsetFromPrevious;

    /// The offest within the discontinuity sequence of this media source until the
    /// next discontinuity tag.
    /// A value of 0 indicates no offset within the sequence.
    Primitive<int> m_discontinuityOffsetFromNext;

    /**
     * A constructor which initialises the values of all members.
     * @param uri The uri of the media source.
     * @param mediaInitSectionUri The uri of the media initialization section.
     * @param mediaSequenceNumber The sequence number of the media source.
     * @param durationMs The duration of the media source in milliseconds.
     * @param decryptionKey The decryption information associated with this media source.
     * @param isFirstAfterDiscontinuity is true if this media source follows a doscontinuity tag.
     */
    M3u8MediaSource(porting::shared_ptr<ByteRangeUri>& uri, 
                    porting::shared_ptr<ByteRangeUri>& mediaInitSectionUri,
                    const unsigned long mediaSequenceNo,
                    const DurationMs durationMs,
                    const DurationNanos durationNanos,
                    const UtcTimeInstant utcAsEpochMs,
                    porting::shared_ptr<crypt::DecryptionKey> decryptionKey,
                    const bool isFirstAfterDiscontinuity = false,
                    const int discontinuitySequence = 0,
                    const int discontinuityOffset = 0);

    /**
     * @brief isFirstSegmentAfterDiscontinuity
     * @return true if this media source follows a discontinuity tag.
     */
    bool isFirstSegmentAfterDiscontinuity() const;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
