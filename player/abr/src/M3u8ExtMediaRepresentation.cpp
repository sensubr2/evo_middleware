/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8ExtMediaRepresentation.h"

namespace abr {

namespace m3u8 {

M3u8ExtMediaRepresentation::M3u8ExtMediaRepresentation(
    porting::shared_ptr<ByteRangeUri>& uriDetails,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    const ExtMediaStreamData &extMediaData, 
    int16_t id,
    ABR_ASSET_TYPE assetType): 
        M3u8Representation(uriDetails,name,tagMap,mediaSources,id,assetType),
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
    m_label = m_extMediaData.getLabel();
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
