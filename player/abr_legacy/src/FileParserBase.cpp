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
#include "PointerFileParser.h"
#include "Uri.h"

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT

#include "DashFileParser.h"

#endif

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "M3u8FileParser.h"

#endif

namespace legacy_abr {

const int FileParserBase::m_defaultSegmentLengthMs = 2000;

FileParserBase::FileParserBase(unsigned long livePointGuardMs) :
    m_livePointGuardMs(livePointGuardMs) {
}

FileParserBase::~FileParserBase() {
}

SEGMENT_PAYLOAD_TYPE FileParserBase::getSegmentPayloadType() const {
    return TS_PAYLOAD;
}

DurationMs FileParserBase::getLivePointGuardMs() const {
    return m_livePointGuardMs;
}

porting::auto_ptr<FileParserBase> FileParserBase::factory(const porting::string &fileLocation, const porting::string &fileName, const Primitive<unsigned long> livePointGuardMs, const short ptsBurstAdaptationMs) {
    return
        ParserRegister::instance().createParser(
            porting::to_lower_copy(Uri(fileName).getExtension()),
            "" /* content-type */,
            fileLocation,
            fileName,
            livePointGuardMs,
            ptsBurstAdaptationMs);
}

#ifdef ABR_ENABLE_DASH_MPD_SUPPORT
porting::string FileParserBase::generateInitURI(const porting::string &baseURL,
                                                const porting::string &bandwidth,
                                                const unsigned long chunkNumber) const {
    return porting::string();
}
#endif

bool FileParserBase::updateTimeline(const porting::string& labelledBitrate, AssetTimeline& timeline) const { 
    return false;
}

bool FileParserBase::getTimeUntilSegment(const porting::string& labelledBitrate, unsigned long segmentNo, DurationMs& timeUntilSegment) const {
    return false;
}

bool FileParserBase::getSegmentByTime(const porting::string& labelledBitrate, DurationMs timeUntilSegment, unsigned long& segmentNo) const {
    return false;
}

} // namespace legacy_abr

