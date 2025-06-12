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

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace legacy_abr {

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
        Primitive<unsigned long,0> m_durationMs;
        porting::shared_ptr<Uri> m_uri;
        legacy_abr::ByteRange          m_byteRange;
    };

    RemoteInfo m_remoteInfo;

    /// The URI and byte range details for the media source.
    porting::shared_ptr<ByteRangeUri> m_uriDetails;

    /// The sequence number of the media source.
    Primitive<unsigned long> m_mediaSequenceNo;

    /// The duration of the media source in milliseconds.
    Primitive<unsigned long> m_durationMs;

    /// the UTC time associated to the begining of this segment, represented as epoc time.
    UtcTimeInstant m_utcAsEpochMs;

    /// The decryption information associated with this media source.
    porting::shared_ptr<crypt::DecryptionKey> m_decryptionKey;

    /**
     * A constructor which initialises the values of all members.
     * @param uri The uri of the media source.
     * @param mediaSequenceNumber The sequence number of the media source.
     * @param durationMs The duration of the media source in milliseconds.
     * @param decryptionKey The decryption information associated with this media source.
     */
    M3u8MediaSource(porting::shared_ptr<ByteRangeUri>& uri, const unsigned long mediaSequenceNo,
                    const unsigned long durationMs,
                    const UtcTimeInstant utcAsEpochMs,
                    porting::shared_ptr<crypt::DecryptionKey> decryptionKey);

    /**
     * @brief toText return a m3u8 compliant reoresentation of this source.
     * @param seqNumber last segNumber locally downloaded
     * @param lastDone previous mediaSource (m_mediaSequenceNo -1 )
     * @param versionNumber m3u8 version that this media source comes from.
     * @return the m3u8 text representation
     */
    porting::string toText(unsigned long seqNumber, const M3u8MediaSource *lastDone, int versionNumber, porting::string &hostUrl) const;
    /**
     * @brief isRemoteInfo
     * @return true if the segment represented by m_mediaSequenceNo it not been downloaded yet.
     */
    bool isRemoteInfo() const;

    ///just temporary while the a proper solution for download byte-ranges url is done.
    ///right now we are persisting the segments with different urls and not telling anything to the host
    ///about the byte ranges, neither using them in the serialized playlist..
    ///A proper solution will be send the byte ranges along with the url and use these values in the persisted
    ///playlist (note that both, segment url and byte-ranges could be changed by the host.)
    ///this function is adding _seqNumber_ to the name of the file in the url.
    porting::string getAdjustedRelativeUrl() const;


private:
    /**
     * @brief durationMsToPlaylistDuration
     * @param value value in miliseconds
     * @param version versin of the m3u8
     * @return a string representation fo the duration depending on the version of the manifest is comes from
     *         a decimal-integer or decimal-floating-point
     */
    porting::string durationMsToPlaylistDuration(DurationMs  value, int version) const;

};

} // namespace m3u8

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
