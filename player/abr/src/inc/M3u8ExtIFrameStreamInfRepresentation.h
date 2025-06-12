/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef M3U8EXTIFRAMESTREAMREPRESENTATION_H
#define M3U8EXTIFRAMESTREAMREPRESENTATION_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PortableObjects.h"
#include "M3u8ExtStreamInfRepresentation.h"

namespace abr {

namespace m3u8 {

/**
 * Expends M3u8Representation to store the data parsed from EXT-X-I-FRAME-STREAM-INF m3u8 tag in addition to the general data and the playlist data.
 * Used to represent TS channel data. 
 */    
class M3u8ExtIFrameStreamInfRepresentation : public M3u8ExtStreamInfRepresentation {
public:

    /**
     * Construct a new representation for a sub channel, with a playlist referenced by URL.
     * The playlist will be downloaded and parsed when the representation is first used.
     * @param absoluteUri The full URI of the playlist describing the contents of this representation.
     * @param uri The relative URI of the playlist describing the contents of this representation.
     * @param programId The program ID of this representation.
     * @param bandwidth The bitrate of this representation in bits per second.
     * @param horizontalResolution The published horizontal resolution of this representation.
     * @param verticalResolution The published vertical resolution of this representation.
     * @param name The friendly name of this representation.
     * @param tagMap The map of tags and their tag details to use when parsing this representation.
     * @param mediaSources The media sources referenced in this file.
     * @param id A unique identifier for each stream.
     * @param assetType The asset type referenced in this file.
     * @param targetDuration The target duration referenced in this file.
     */
    M3u8ExtIFrameStreamInfRepresentation(
        const porting::shared_ptr<ByteRangeUri>& uriDetails,
        const int programId,
        const int bandwidth,
        const int horizontalResolution,
        const int verticalResolution,
        const porting::string &name,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
        int16_t id,
        ABR_ASSET_TYPE assetType = ABR_ASSET_TYPE_LIVE,
        DurationMs targetDuration = 0);
    /**
     * Returns the type.
     * @returns the type of the sub class representation .
     */	
     virtual TYPE getType() const;

private:
    // disable functions that don't apply to I-Frame playlists
    const porting::string & getAudioGroup() const;
    const porting::string & getSubtitleGroup() const;
    void setAudioGroup(const porting::string & group);
    void setSubtitleGroup(const porting::string & group);
};



} // namespace m3u8

} // namespace abr



#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
#endif // M3U8EXTIFRAMESTREAMREPRESENTATION_H
