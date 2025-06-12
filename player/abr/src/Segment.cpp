/*
 * Copyright (c) 2012: NDS Limited 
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
#include "Segment.h"

#include "Chunk.h"
#include "TSPacket.h"

namespace abr {

namespace deliverer {

namespace unpaced {

Segment::Segment(const iso13818_1::PCR &thePcr, const TYPE theType, bool theGopBoundary)
    : type(theType)
    , pcr(thePcr)
    , originalPcr(thePcr)
    , gopBoundary(theGopBoundary)
    , m_streamInfo(ABR_STREAM_INFO_CLEAR_FLAGS)
{
}

Segment::Segment(const Segment &s, const TYPE theType)
    : type(theType)
    , pcr(s.pcr)
    , originalPcr(s.originalPcr)
    , gopBoundary(s.gopBoundary && type != END_OF_CHUNK && theType != END_OF_STREAM)
    , m_streamInfo(s.m_streamInfo)
    , m_remainingVideoFramesStatus(s.m_remainingVideoFramesStatus)
    , m_videoOnly(s.m_videoOnly)
    , m_chunkPointers(s.m_chunkPointers)
    , m_chunkRequirements(s.m_chunkRequirements)
{
}

Segment::~Segment() {
}

void Segment::setChunk(const porting::shared_ptr<Chunk> &chunk) {
    m_chunkPointers.push_back(chunk);
}

Chunk *Segment::getChunk() {
    LOG_ASSERT(!m_chunkPointers.empty(), "Can't get a chunk with no chunk pointers");
    return (m_chunkPointers.empty() ? NULL : m_chunkPointers.front().get());
}

const Chunk *Segment::getChunk() const {
    LOG_ASSERT(!m_chunkPointers.empty(), "Can't get a chunk with no chunk pointers");
    return (m_chunkPointers.empty() ? NULL : m_chunkPointers.front().get());
}

Segment &Segment::operator=(const Segment &other) {
    type = other.type;
    pcr = other.pcr;
    originalPcr = other.originalPcr;
    gopBoundary = other.gopBoundary;
    m_streamInfo = other.m_streamInfo;
    m_remainingVideoFramesStatus = other.m_remainingVideoFramesStatus;
    m_videoOnly = other.m_videoOnly;
    m_chunkPointers = other.m_chunkPointers;
    m_chunkRequirements = other.m_chunkRequirements;
    return *this;
}

bool Segment::needPreviousChunk() const {
    return (m_chunkRequirements == NEED_PREVIOUS_CHUNK);
}
bool Segment::storeThisChunk() const {
    return (m_chunkRequirements != DISCARD_PREVIOUS_CHUNK);
}

void Segment::setThisSegmentRequiresPreviousChunk() {
    m_chunkRequirements = NEED_PREVIOUS_CHUNK;
}

void Segment::setChunkRequirements(CHUNK_REQUIREMENTS value) {
    m_chunkRequirements = value;
}

} // namespace unpaced

} // namespace deliverer

} // namespace abr // LCOV_EXCL_LINE

