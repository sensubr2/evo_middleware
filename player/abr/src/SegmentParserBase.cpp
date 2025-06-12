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

#include "SegmentParserBase.h"
#include "TSSegmentParser.h"
#include "IsoBmffSegmentParser.h"
#include "SubtitleSegmentParser.h"
#include "AudioSegmentParser.h"
#include "FileParserBase.h"

namespace abr {

void SegmentParserPersistBase::getSelectedPid(
                                const porting::vector<ABR_STREAM_DETAIL> &allStreams,
                                int pidType,
                                uint16_t &pid)
{
#ifdef ABR_ENABLE_LOGGING
    const char *typeStr = "audio";

    if (pidType == ABR_STREAM_VIDEO) {
        typeStr = "video";
    }
#endif

    pid = iso13818_1::INVALID_PID;
    porting::vector<ABR_STREAM_DETAIL>::const_iterator iter;
    for(iter=allStreams.begin() ; iter!=allStreams.end(); ++iter){
        if ((iter->_isSelected == USE_STREAM) && (iter->_type == pidType)) {
            if (pid != iso13818_1::INVALID_PID) {
                LOG_WARNING("More than 1 " + typeStr + " TS selected - "
                            "skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));

            } else if (iter->_id >= iso13818_1::INVALID_PID) {
                LOG_WARNING("Can't select external " + typeStr + " stream - "
                            "skipping PID" +
                            porting::lexical_cast<porting::string>(iter->_id));
            } else {
                pid = iter->_id;
            }
        }
    }
}

SegmentParserPersistContainer::SegmentParserPersistContainer() {
}


SegmentParserPersistContainer::~SegmentParserPersistContainer() {
}


void SegmentParserPersistContainer::reset() {
    m_persistRepo.clear();
}


const porting::shared_ptr<SegmentParserPersistBase>
&SegmentParserPersistContainer::find(SegmentParserBase &segmentParser)
{
    porting::vector<porting::shared_ptr<SegmentParserPersistBase> >::iterator
        SPPIter = m_persistRepo.begin();

    while (SPPIter != m_persistRepo.end()) {
        SegmentParserPersistBase *segParserPersist = (*SPPIter).get();
        if (segParserPersist != NULL) {
            if (segParserPersist->getSegmentPayloadType() == segmentParser.getSegmentPayloadType()) {
                return *SPPIter;
            }
            ++SPPIter;
        }
    }

    m_persistRepo.push_back(segmentParser.constructPersistData());
    return m_persistRepo.back();
}


SegmentParserBase::SegmentParserBase(abr::ChunkSegmenter &segmenter)
    : m_associatedSegmenter(segmenter){
}


SegmentParserBase::~SegmentParserBase() {
}

porting::shared_ptr<SegmentParserBase> SegmentParserBase::factory(
           SEGMENT_PAYLOAD_TYPE pyldType,
           porting::shared_ptr<porting::vector<char> > initSeg,
           SegmentParserPersistContainer &persistContainer,
           uint32_t segmentNumber,
           abr::ChunkSegmenter &segmenter,
           bool ID3HeaderStripped,
           const trick_mode::TrickModeConfiguration& trickMode,
           bool audioBatching)
{
    switch (pyldType) {
    case ISO_BMFF_BOX_PAYLOAD:
        return porting::shared_ptr<SegmentParserBase> (
            new IsoBmffSegmentParser(initSeg, persistContainer, segmentNumber, trickMode, segmenter, audioBatching));
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    case SUBTITLE_TEXT:
        return porting::shared_ptr<SegmentParserBase> (
                          new SubtitleSegmentParser(segmenter, initSeg));
    case AUDIO_PAYLOAD:
        return porting::shared_ptr<SegmentParserBase> (
                          new AudioSegmentParser(segmenter, ID3HeaderStripped));
#endif
    case TS_PAYLOAD:
    default:
        return porting::shared_ptr<SegmentParserBase> (
                          new TSSegmentParser(persistContainer, segmenter, initSeg));
    }
}

} // namespace abr // LCOV_EXCL_LINE
