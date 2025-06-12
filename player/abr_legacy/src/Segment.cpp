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

namespace legacy_abr {

namespace deliverer {

namespace paced {

Segment::Segment(const legacy_iso13818_1::PCR &thePcr, const TYPE theType, bool theGopBoundary)
    : type(theType)
    , pcr(thePcr)
    , originalPcr(thePcr)
    , gopBoundary(theGopBoundary)
    , m_needPreviousChunk(false) {
}

Segment::Segment(const Segment &s, const TYPE theType) 
    : type(theType)
    , pcr(s.pcr)
    , originalPcr(s.originalPcr)
    , gopBoundary(s.gopBoundary && type != END_OF_CHUNK && theType != END_OF_STREAM)
    , m_chunkPointers(s.m_chunkPointers)
    , m_needPreviousChunk(s.m_needPreviousChunk) {
}

Segment::~Segment() {
}

void Segment::setChunk(const porting::shared_ptr<Chunk> &chunk) {
    m_chunkPointers.push_back(chunk);
}

Chunk *Segment::getChunk() {
    return m_chunkPointers.front().get();
}

const Chunk *Segment::getChunk() const {
    return m_chunkPointers.front().get();
}
    
void Segment::clearChunkDependencies() {
    m_chunkPointers.clear();
}

Segment &Segment::operator=(const Segment &other) {
    type = other.type;
    pcr = other.pcr;
    originalPcr = other.originalPcr;
    gopBoundary = other.gopBoundary;
    m_chunkPointers = other.m_chunkPointers;
    m_needPreviousChunk = other.m_needPreviousChunk;
    return *this;
}

bool Segment::needPreviousChunk() const {
    return m_needPreviousChunk;
}

void Segment::setPreviousChunkRequirement(bool doesNeedPreviousChunk) {
    m_needPreviousChunk = doesNeedPreviousChunk;
}

} // namespace paced

} // namespace deliverer

} // namespace legacy_abr

