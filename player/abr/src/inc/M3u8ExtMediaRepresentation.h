/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef M3U8EXTMEDIAREPRESENTATION_H
#define M3U8EXTMEDIAREPRESENTATION_H

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "ExtMediaStreamData.h"
#include "M3u8Representation.h"

namespace abr {
namespace m3u8 {

/**
 * Expends M3u8Representation to stores the data parsed from EXT-X-MEDIA m3u8 tag in addition to the general data and the playlist data (if exists).
 * Used to represent Subtitles or out of band audio/video elementry stream.
 */    
class M3u8ExtMediaRepresentation : public M3u8Representation
{
public:

      /**
     * Construct a new representation for a ext media data, with a playlist referenced by URL.
     * The playlist will be downloaded and parsed when the representation is first used.
     * @param absoluteUri The full URI of the playlist describing the contents of this representation.
     * @param uri The relative URI of the playlist describing the contents of this representation.
     * @param tagMap The map of tags and their tag details to use when parsing this representation.
     * @param mediaSources The media sources referenced in this file.
     * @param extMediaData all the extra information describing the ext media.
     * @param id A unique identifier for each stream.
     * @param assetType The asset type referenced in this file.
     */
    M3u8ExtMediaRepresentation(
        porting::shared_ptr<ByteRangeUri>& uriDetails,
        const porting::string &name,
        M3u8Tag::TagMapType &tagMap,
        porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
        const ExtMediaStreamData &extMediaData,
        int16_t id,
        ABR_ASSET_TYPE assetType = ABR_ASSET_TYPE_LIVE
    );

    /**
    * Returns the type.
    * @Returns the type of the sub class representation .
    */
    virtual TYPE getType() const ;

    /**
    * Returns the ext media data .
    * @Returns the ext media data structure.
    */
    const ExtMediaStreamData &GetExtMediaData() const ;

    /**
    * sets the codec value for the ext media data .
    * @param[i] codec the codec value to set.
    */
    void setCodec(const porting::string &codec); 

private:

    ExtMediaStreamData m_extMediaData;

};



} // namespace m3u8

} // namespace abr



#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
#endif // M3U8EXTMEDIAREPRESENTATION_H
