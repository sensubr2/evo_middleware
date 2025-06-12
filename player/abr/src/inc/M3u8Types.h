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
#ifndef M3U8TYPES_H
#define M3U8TYPES_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

namespace abr {

namespace m3u8 {

/// How often may a given tag appear
enum Scoping {
    /// Once only across entire file hierarchy.
    SCOPED_SINGLETON,
    /// Once only per m3u8 file.
    SCOPED_SINGLETON_PER_FILE,
    /// Once only per URL reference.
    SCOPED_SINGLETON_PER_URL,
    /// Multiple entries may occur per URL reference.
    SCOPED_MULTIPLE_PER_URL,
    /// Multiple times.
    SCOPED_MULTIPLE
};

/// Is this tag required within its scope.
enum Mandation {
    /// This tag is optional.
    NOT_MANDATORY,
    /// This tag is required in playlist files.
    MANDATORY_IN_PLAYLIST,
    /// This tag is required in stream in files.
    MANDATORY_IN_STREAM_INF_FILE,
    /// This tag is required always.
    MANDATORY_ALWAYS
};

/// An enumeration for each recognised M3u8 tag.
enum TagType {
    /// A special value for unrecognised tags.
    TAG_UNKNOWN,
    TAG_EXTM3U,
    TAG_EXTINF,
    TAG_EXT_X_BYTERANGE,
    TAG_EXT_X_TARGETDURATION,
    TAG_EXT_X_MEDIASEQUENCE,
    TAG_EXT_X_KEY,
    TAG_EXT_X_PROGRAM_DATE_TIME,
    TAG_EXT_X_DATERANGE,
    TAG_EXT_X_ALLOW_CACHE,
    TAG_EXT_X_PLAYLIST_TYPE,
    TAG_EXT_X_STREAM_INF,
    TAG_EXT_X_I_FRAME_STREAM_INF,
    TAG_EXT_X_I_FRAMES_ONLY,
    TAG_EXT_X_MEDIA,
    TAG_EXT_X_ENDLIST,
    TAG_EXT_X_DISCONTINUITY,
    TAG_EXT_X_DISCONTINUITY_SEQUENCE,
    TAG_EXT_X_VERSION,
    TAG_EXT_X_SOURCE,
    TAG_EXT_X_REMOTE,
    TAG_EXT_X_START,
    TAG_EXT_X_MAP
};

enum URL_TYPE {
    /// The type of the next URL is not currently identifiable.
    URL_TYPE_UNKNOWN,
    /// The type of the next URL is a media playlist resource.
    URL_TYPE_MEDIA_PLAYLIST,
    /// The type of the next URL is a master playlist.
    URL_TYPE_MASTER_PLAYLIST
};

} // namespace m3u8

/// A typedef for a media sequence number.\r
typedef int MediaSequenceType;

} // namespace abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT

#endif
