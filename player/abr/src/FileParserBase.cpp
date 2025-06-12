/*
 * Copyright (c) 2013: NDS Limited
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

#include "FileParserBase.h"
#include "Uri.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashFileParser.h"

#endif

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8FileParser.h"

#endif

namespace abr {

const DurationMs FileParserBase::m_defaultSegmentLengthMs = 2000;

FileParserBase::FileParserBase(DurationMs livePointGuardMs) :
    m_livePointGuardMs(livePointGuardMs)
{
}

FileParserBase::~FileParserBase() {
}

SEGMENT_PAYLOAD_TYPE FileParserBase::getSegmentPayloadType(const porting::string& labelledBitrate) const {
    return TS_PAYLOAD;
}

DurationMs FileParserBase::getLivePointGuardMs() const {
    return m_livePointGuardMs;
}

porting::auto_ptr<FileParserBase> FileParserBase::factory(const porting::string &fileLocation, const porting::string &fileName, const Primitive<unsigned long> livePointGuardMs, const short ptsBurstAdaptationMs, const ABR_SESSION_TYPE sessionType) {
    return
        ParserRegister::instance().createParser(
            porting::to_lower_copy(Uri(fileName).getExtension()),
            "" /* content-type */,
            fileLocation,
            fileName,
            static_cast<DurationMs>(livePointGuardMs),
            ptsBurstAdaptationMs,
            sessionType);
}

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
ByteRangeUri FileParserBase::generateInitURI(const porting::string &baseURL,
                                                const porting::string &bandwidth,
                                                const unsigned long chunkNumber, bool iframeSegment) const {
    return ByteRangeUri();
}
#endif

bool FileParserBase::getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment, bool iframeSegment) const {
    return false;
}

void FileParserBase::getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo, bool iframeSegment) const {
}

} // namespace abr // LCOV_EXCL_LINE

