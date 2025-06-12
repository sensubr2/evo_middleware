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

#include "M3u8ExtIFrameStreamInfRepresentation.h"
#include "M3u8Common.h"
#include "LabelStreams.h"

namespace legacy_abr {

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
    DEPRECATED_ABR_ASSET_TYPE assetType,
    unsigned long targetDuration
    ) 
    : M3u8ExtStreamInfRepresentation(uriDetails,
    programId, bandwidth, horizontalResolution, verticalResolution,
    name, tagMap, mediaSources, id,
    assetType, targetDuration)
{
}

M3u8ExtIFrameStreamInfRepresentation::TYPE M3u8ExtIFrameStreamInfRepresentation::getType() const 
{
    return EXT_I_FRAME_STREAM_INF;
}

porting::string M3u8ExtIFrameStreamInfRepresentation::toText() const {

    // ignore PROGRAM-ID for now.

    porting::string line = porting::string("#EXT-X-I-FRAME-STREAM-INF:BANDWIDTH=") +
                                           porting::lexical_cast<porting::string>(m_bandwidth * M3u8Common::getBitrateMultiplier());
    if (m_horizontalResolution> 0 && m_verticalResolution > 0) {
        line += porting::string(",RESOLUTION=") + porting::lexical_cast<porting::string>(m_horizontalResolution) + "x" +
                porting::lexical_cast<porting::string>(m_horizontalResolution);
    }
    if (!m_videoGroup.empty()) {
        line += porting::string(",VIDEO=\"") + m_videoGroup + "\"";
    }
    porting::string codecs;
    if (!m_audioCodec.empty()) {
        codecs=m_audioCodec;
    }
    if (!m_videoCodec.empty()) {
        codecs = porting::string(",") + m_videoCodec ;
    }
    if (!codecs.empty()) {
        line += porting::string(",CODECS=\"") + codecs + "\"";
    }
    line += porting::string(",URI=\"") + porting::string(m_uriDetails->getRelativeUri()) + "\"";

    return line;
}

} // namespace m3u8

} // namespace legacy_abr

#endif // ABR_ENABLE_HLS_M3U8_SUPPORT
