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

#include "ABR_legacy.h"
#include "PortableObjects.h"
#include "IsoBmffSegmentParser.h"
#include "IsoBmffFileSegmenter.h"
#include "Segment.h"

namespace legacy_abr {

IsoBmffSegmentParser::IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg, 
                                           legacy_abr::ChunkSegmenter &segmenter) : 
    SegmentParserBase(segmenter),
    m_segData(), 
    m_initSeg(initSeg) {
    if (NULL != initSeg.get()) {
        m_segData.addBuffer(reinterpret_cast<uint8_t *>(&(*initSeg)[0]), (*initSeg).size());
    }
}

IsoBmffSegmentParser::IsoBmffSegmentParser(porting::shared_ptr<porting::vector<char> > initSeg,
                                           SegmentParserPersistContainer &persistContainer,
                                           legacy_abr::ChunkSegmenter &segmenter) :
    SegmentParserBase(segmenter),
    m_segData(), 
    m_initSeg(initSeg) {
    if (NULL != initSeg.get()) {
        m_segData.addBuffer(reinterpret_cast<uint8_t *>(&(*initSeg)[0]), (*initSeg).size());
    }
}

/* Currently not used - need the declaration to complete vtable entry for constructPersistData
 * and we'll probably need it some day.
 */
porting::shared_ptr<SegmentParserPersistBase> IsoBmffSegmentParser::constructPersistData() {
    return porting::shared_ptr<SegmentParserPersistBase> (new IsoBmffSegmentParserPersist());
}
    
void IsoBmffSegmentParser::parse(DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &circularBufferEntry,
                                 DEPRECATED_ABR_CHUNK_INFO &segmentInfo,
                                 bool &isValid)
{
    m_segData.addBuffer((uint8_t *)circularBufferEntry.p_buff,
                        circularBufferEntry.buff_length);

    if (circularBufferEntry.buff_aux_length > 0) {
        m_segData.addBuffer((uint8_t *)circularBufferEntry.p_buff_aux,
                            circularBufferEntry.buff_aux_length);
    }

    if(!m_segData.parseFragment()) {
        isValid = false;

    } else if (!m_segData.validateFragment()) {
        isValid = false;

    } else {
        isValid = true;
    }
}

bool IsoBmffSegmentParser::getBuffer(uint8_t *&data, uint64_t &len, uint32_t idx) {
    return m_segData.getBuffer(data, len, idx);
}

}
