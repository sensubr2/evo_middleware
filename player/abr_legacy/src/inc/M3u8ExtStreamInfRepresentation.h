/*
 * Copyright (c) 2014: Cisco Limited 
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any 
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Limited. Use of this material without an express
 * licence from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

#ifndef M3U8EXTSTREAMINFREPRESENTATION_H
#define M3U8EXTSTREAMINFREPRESENTATION_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "PortableObjects.h"
#include "M3u8Representation.h"

namespace legacy_abr {

namespace m3u8 {

/**
 * Expends M3u8Representation to store the data parsed from EXT-X-STREAM-INF m3u8 tag in addition to the general data and the playlist data.
 * Used to represent TS channel data. 
 */    
class M3u8ExtStreamInfRepresentation : public M3u8Representation, public Allocatable {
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
    M3u8ExtStreamInfRepresentation(
        const porting::shared_ptr<ByteRangeUri>& uriDetails,
        const int programId,
        const int bandwidth,
        const int horizontalResolution,
        const int verticalResolution,
        const porting::string &name,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
        int16_t id,
        DEPRECATED_ABR_ASSET_TYPE assetType = DEPRECATED_ABR_ASSET_TYPE_LIVE,
        unsigned long targetDuration = 0);
    /**
     * Returns the type.
     * @returns the type of the sub class representation .
     */	
     virtual TYPE getType() const ;
 
    /**
     * Returns the specified bandwidth of this representation.
     * @return The specified bandwidth of this representation.
     */
    int getBandwidth() const;

    /**
     * Returns the specified horizontal resolution of this representation.
     * @return The specified horizontal resolution of this representation.
     */
    int getHorizontalResolution() const;

    /**
     * Returns the specified vertical resolution of this representation.
     * @return The specified vertical resolution of this representation.
     */
    int getVerticalResolution() const;

    /**
     * Returns the audio group for this representation.
     * @return The audio group
     */
    const porting::string & getAudioGroup() const;
    /**
     * Returns the video group for this representation.
     * @return The video group
     */
    const porting::string & getVideoGroup() const;
    /**
     * Returns the subtitle group for this representation.
     * @return The subtitle group
     */
    const porting::string & getSubtitleGroup() const;
    /**
     * Returns the audio codec for this representation.
     * @return The codec string
     */
    const porting::string & getAudioCodec() const;
    /**
     * Returns the video codec for this representation.
     * @return The codec string
     */
    const porting::string & getVideoCodec() const;
    /**
     * Parse a list of supported codecs seperated by a comma.
     */
    void parseCodecsString(const porting::string &codecs);
    /**
     * sets the name of the audio group for this representation.
     * @param The codec group
     */
    void setAudioGroup(const porting::string & group);
    /**
     * sets the name of the video group for this representation.
     * @param The codec group
     */
    void setVideoGroup(const porting::string & group);
    /**
     * sets the name of the subtitle group for this representation.
     * @param The codec group
     */
    void setSubtitleGroup(const porting::string & group);
    /**
     * @brief toText
     * @return return a text representation
     */
    virtual porting::string toText() const;

protected:

    /// The program ID of this representation.
    Primitive<int> m_programId;
    /// The bandwidth of this representation.
    Primitive<int> m_bandwidth;
    /// The horizontal resolution of this representation.
    Primitive<int> m_horizontalResolution;
    /// The vertical resolution of this representation.
    Primitive<int> m_verticalResolution;
    /// audio codec (if defined)
    porting::string m_audioCodec;
    /// video codec (if defined)
    porting::string m_videoCodec;
    /// the name of the audio group
    porting::string m_audioGroup;
    /// the name of the video group
    porting::string m_videoGroup;
    /// the name of the subtitle group
    porting::string m_subtitleGroup;


};



} // namespace m3u8

} // namespace abr



#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
#endif // M3U8EXTSTREAMINFREPRESENTATION_H
