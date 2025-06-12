/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8ExtIFrameStreamInfRepresentation.h"
#include "LabelStreams.h"

namespace abr {

namespace m3u8 {


M3u8ExtIFrameStreamInfRepresentation::M3u8ExtIFrameStreamInfRepresentation(
    const porting::shared_ptr<ByteRangeUri>& uriDetails,
    const int programId,
    const int bandwidth,
    const int horizontalResolution,
    const int verticalResolution,
    const porting::string &name,
    M3u8Tag::TagMapType &tagMap,
    porting::shared_ptr<M3u8MediaSourceSet> mediaSources,
    int16_t id,
    ABR_ASSET_TYPE assetType,
    DurationMs targetDuration
    ) 
    : M3u8ExtStreamInfRepresentation(uriDetails,
    programId, bandwidth, horizontalResolution, verticalResolution,
    name, tagMap, mediaSources, id, assetType, targetDuration)
{
}

M3u8ExtIFrameStreamInfRepresentation::TYPE M3u8ExtIFrameStreamInfRepresentation::getType() const 
{
    return EXT_I_FRAME_STREAM_INF;
}

} // namespace m3u8

} // namespace abr // LCOV_EXCL_LINE

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
