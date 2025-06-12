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
#ifndef M3U8MEDIASOURCEURITAGDATA_H
#define M3U8MEDIASOURCEURITAGDATA_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "AbrCommon.h"
#include "DecryptionKey.h"
#include "M3u8MediaSourceSet.h"
#include "Primitive.h"
#include "Uri.h"

namespace abr {

namespace m3u8 {

/// Forward declaration of referenced M3u8ParserErrorHandler.
struct M3u8ParserErrorHandler;

/**
 * Stores information to be associated with an M3u8 media source URI.
 */
class M3u8MediaSourceUriTagData : private porting::noncopyable {
public:
    /**
     * Create a new tag data instance.
     * @mediaSourceSet The set of media sources to add this URI to.
     * @param errorHandler The error handler to associate with this tag.
     */
    M3u8MediaSourceUriTagData(porting::shared_ptr<M3u8MediaSourceSet> &mediaSourceSet, M3u8ParserErrorHandler &errorHandler);

    /**
     * The duration of the media source URI in milliseconds.
     * @param durationMs The media source URI duration in ms.
     */
    void setDurationMs(const DurationMs durationMs);

    /** 
     * The duration of the media source URI in nanoseconds.
     * @param durationNanos the media source duration in nanoseconds.
     */
    void setDurationNanos(const DurationNanos durationNanos);

    /**
     * The UTC timestamp for the media source URI
     * @param utcTimeAsEpocMs UTC timestamp.
     */
    void setUTCasEpochMs(UtcTimeInstant utcTimeAsEpocMs);

    /**
     * The tag information from EXT-X-REMOTE tag.
     * @param remoteInfo The tag information from EXT-X-REMOTE tag.
     */
    void setRemoteInfo(M3u8MediaSource::RemoteInfo remoteInfo) {
        m_remoteInfo = remoteInfo;
    }

    /**
     * The byte-range information from EXT-X-BYTERANGE tag.
     * @param length The length of the byte-range.
     * @param offset The offset of the byte-range from start of uri.
     */
    void setByteRange(abr_uint64_t length, abr_uint64_t offset);
    /**
     * The byte-range information from EXT-X-BYTERANGE tag.
     * Offset is inferred from previous EXT-X-BYTERANGE tag and uri,
     * validates there was a previous tag for the same uri.
     * @param length The length of the byte-range.
     */
    void setByteRange(abr_uint64_t length);

    /**
     * Commit this media source URI.
     * @param[in] uriDetails The URI representing the media source.
     * @param[in] mediaInitSectionDetails The URI details of the initialization section.
     * @param mediaSequence The media sequence number of this media source.
     * @param decryptionKey The decryption information associated with this media source.
     * @param[in] targetDurationMs The target duration from the playlist.
     * @param[in] versionNumber The version number from the playlist.
     * @param[in] iframesOnly I-frame only state from the playlist.
     * @param[in] isFirstAfterDiscontinuity is true if this segment follows a discontinuity tag.
     */
    void commit(porting::shared_ptr<ByteRangeUri>& uriDetails, 
                porting::shared_ptr<ByteRangeUri>& mediaInitSectionDetails,
                int &mediaSequence, 
                porting::shared_ptr<crypt::DecryptionKey> decryptionKey,
                const DurationMs targetDurationMs, 
                const int versionNumber, 
                const bool iframesOnly, 
                const bool isFirstAfterDiscontinuity,
                int discontinuitySequence);

    /**
     * Returns true if the media source set is unused and empty.
     * @return true if the media source set is unused and empty.
     */
    bool empty() const;

    /**
     * @brief getByteRange
     * @return return the current byteRange.
     */
    const ByteRange& getByteRange() const {
        return m_byteRange;
    }

private:
    /// resets all the state used for the commit function
    void resetTagData();
    /// The duration of this media source in milliseconds.
    Primitive<DurationMs> m_durationMs;
    Primitive<DurationNanos> m_durationNanos;

    /// the UTC time associated to the begining of this segment, represented as epoc time.
    UtcTimeInstant m_utcAsEpochMs;

    /// Flag for byte-range information being provided
    Primitive<bool> m_hasByteRange;
    /// Byte-range information
    ByteRange m_byteRange;
    /// Byte-range information follows on from previous segment, needs to get same uri as before in commit call
    Primitive<bool> m_byteRangeNeedsSameUri;
    /// Byte-range information used for previous segment, needed for ranges without offsets
    porting::shared_ptr<ByteRangeUri> m_byteRangePreviousSegment;
    /// The media source set to add this media source entry to.
    porting::shared_ptr<M3u8MediaSourceSet> &m_mediaSourceSet;

    /// The error handler for parser error publication.
    M3u8ParserErrorHandler &m_errorHandler;
    
    /// Info from EXT-X-REMOTE tag
    M3u8MediaSource::RemoteInfo m_remoteInfo;

    /// Tracks the offset of an EXT-X-INF tag from the previous EXT-X-DISCONTINUITY tag
    Primitive<int> m_discontinuityOffset;
};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif

