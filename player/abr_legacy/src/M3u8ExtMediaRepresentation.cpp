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
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8ExtMediaRepresentation.h"

namespace legacy_abr {

namespace m3u8 {

M3u8ExtMediaRepresentation::M3u8ExtMediaRepresentation(
    porting::shared_ptr<ByteRangeUri>& uriDetails,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    const ExtMediaStreamData &extMediaData, 
    int16_t id,
    DEPRECATED_ABR_ASSET_TYPE assetType
        ): M3u8Representation(uriDetails,name,tagMap,mediaSources,id,assetType),
 		m_extMediaData(extMediaData)
{
    m_extMediaData.setId(id);
    m_label = m_extMediaData.getLabel();
}

M3u8ExtMediaRepresentation::TYPE M3u8ExtMediaRepresentation::getType() const {
    return EXT_MEDIA;
}
 
const ExtMediaStreamData &M3u8ExtMediaRepresentation::GetExtMediaData() const {
    return m_extMediaData;
}

void M3u8ExtMediaRepresentation::setCodec(const porting::string &codec) {
    m_extMediaData.setCodec(codec);
}

porting::string M3u8ExtMediaRepresentation::toText() const {
    static porting::map<DEPRECATED_ABR_STREAM_TYPE,porting::string> type2String = porting::map_list_of<DEPRECATED_ABR_STREAM_TYPE,porting::string>
            (DEPRECATED_ABR_STREAM_AUDIO,"AUDIO")
            (DEPRECATED_ABR_STREAM_VIDEO,"VIDEO")
            (DEPRECATED_ABR_STREAM_SUBTITLE,"SUBTITLES");

   //#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID="audio",NAME="eng",DEFAULT="YES",AUTOSELECT="YES",LANGUAGE="eng",URI="stream2/streamPlaylist.m3u8"

    porting::string line = porting::string("#EXT-X-MEDIA:TYPE=")+ type2String[m_extMediaData.getStreamType()];

    if (!m_extMediaData.getGroupId().empty()) {

        line+=porting::string(",GROUP-ID=\"") + m_extMediaData.getGroupId() + "\"";
    }
    if (!m_extMediaData.getName().empty()) {

        line+=porting::string(",NAME=\"") + m_extMediaData.getName() + "\"";
    }
    if (m_extMediaData.getMediaSelectionFlags() & DEPRECATED_ABR_MEDIA_SELECTION_DEFAULT) {

        line+=porting::string(",DEFAULT=YES");
    }
    if (m_extMediaData.getMediaSelectionFlags() & DEPRECATED_ABR_MEDIA_SELECTION_AUTOSELECT) {

        line+=porting::string(",AUTOSELECT=YES");
    }
    if (m_extMediaData.getMediaSelectionFlags() & DEPRECATED_ABR_MEDIA_SELECTION_FORCE) {

        line+=porting::string(",FORCE=YES");
    }
    if (!m_extMediaData.getLang().empty()) {

        line+=porting::string(",LANGUAGE=\"") + m_extMediaData.getLang() + "\"";
    }
    if (!m_extMediaData.getUri().relativeUri.empty()) {

        line+=porting::string(",URI=\"") + porting::string(m_extMediaData.getUri().relativeUri) + "\"";
    }


    return line;
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
