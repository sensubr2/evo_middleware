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

namespace legacy_abr {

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
        }
    }

    m_persistRepo.push_back(segmentParser.constructPersistData());
    return m_persistRepo.back();
}


SegmentParserBase::SegmentParserBase(legacy_abr::ChunkSegmenter &segmenter) : m_associatedSegmenter(segmenter) {
};

SegmentParserBase::~SegmentParserBase() {
}

porting::shared_ptr<SegmentParserBase> SegmentParserBase::factory(
           SEGMENT_PAYLOAD_TYPE pyldType,
           porting::shared_ptr<porting::vector<char> > initSeg,
           SegmentParserPersistContainer &persistContainer,
           legacy_abr::ChunkSegmenter &segmenter, 
           bool ID3HeaderStripped)
{
    switch (pyldType) {
    case ISO_BMFF_BOX_PAYLOAD:
        return porting::shared_ptr<SegmentParserBase> (
            new IsoBmffSegmentParser(initSeg, persistContainer, segmenter));
#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT
    case SUBTITLE_TEXT:
        return porting::shared_ptr<SegmentParserBase> (
                          new SubtitleSegmentParser(segmenter));
    case AUDIO_PAYLOAD:
        return porting::shared_ptr<SegmentParserBase> (
                          new AudioSegmentParser(segmenter, ID3HeaderStripped));
#endif
    case TS_PAYLOAD:
    default:
        return porting::shared_ptr<SegmentParserBase> (
                          new TSSegmentParser(persistContainer, segmenter));
    }
}

} // namespace legacy_abr
