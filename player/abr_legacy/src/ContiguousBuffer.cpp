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
#include "ContiguousBuffer.h"

namespace legacy_abr{

static const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };

ContiguousBuffer::ContiguousBuffer(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buffer) : m_buffer(&buffer) {
}
ContiguousBuffer::ContiguousBuffer(const ContiguousBuffer& c):m_buffer(c.m_buffer), m_offset(c.m_offset){
}

ContiguousBuffer::ContiguousBuffer() : m_buffer(&emptyEntry) {
}

const char &ContiguousBuffer::operator[](const unsigned int i) const {
    unsigned int seekPoint = i + m_offset;

    if (seekPoint >= (m_buffer->buff_length + m_buffer->buff_aux_length)) {
        LOG_WARNING("Out of bounds access at index " + porting::lexical_cast<porting::string>(i) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer) +
                    " limiting access to " + porting::lexical_cast<porting::string>(m_buffer->buff_length + m_buffer->buff_aux_length -1));
        seekPoint = m_buffer->buff_length + m_buffer->buff_aux_length - 1;
    } 
    return (seekPoint >= m_buffer->buff_length && m_buffer->p_buff_aux) ?
        m_buffer->p_buff_aux[seekPoint - m_buffer->buff_length] :
        m_buffer->p_buff[seekPoint];
}

char &ContiguousBuffer::operator[](const unsigned int i) {
    unsigned int seekPoint = i + m_offset;

    if (seekPoint >= (m_buffer->buff_length + m_buffer->buff_aux_length)) {
        LOG_WARNING("Out of bounds access at index " + porting::lexical_cast<porting::string>(i) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer) +
                    " limiting access to " + porting::lexical_cast<porting::string>(m_buffer->buff_length + m_buffer->buff_aux_length -1));
        seekPoint = m_buffer->buff_length + m_buffer->buff_aux_length - 1;
    } 
    return (seekPoint >= m_buffer->buff_length && m_buffer->p_buff_aux) ?
        m_buffer->p_buff_aux[seekPoint - m_buffer->buff_length] :
        m_buffer->p_buff[seekPoint];
}

ContiguousBuffer &ContiguousBuffer::operator+=(const unsigned int i) {
    if ((m_offset + i) >= (m_buffer->buff_length + m_buffer->buff_aux_length)) {
        LOG_WARNING("Increment "  + porting::lexical_cast<porting::string>(i) +
                    " would go out of bounds from offset " + porting::lexical_cast<porting::string>(m_offset) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer));
        // This will put the pointer at "eof" for the buffer
        m_offset = m_buffer->buff_length + m_buffer->buff_aux_length;
    } else {
        m_offset += i;
    }
    return *this;
}
ContiguousBuffer &ContiguousBuffer::operator+=(const ContiguousBuffer &c) {
    if ((m_offset + c.m_offset) >= (m_buffer->buff_length + m_buffer->buff_aux_length)) {
        LOG_WARNING("Increment "  + porting::lexical_cast<porting::string>(c.m_offset) +
                    " would go out of bounds from offset " + porting::lexical_cast<porting::string>(m_offset) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer));
        m_offset = m_buffer->buff_length + m_buffer->buff_aux_length;
    } else {
        m_offset += c.m_offset;
    }
    return *this;
}

ContiguousBuffer &ContiguousBuffer::operator-=(const unsigned int i) {
    if (m_offset < i) {
        LOG_WARNING("Decrement "  + porting::lexical_cast<porting::string>(i) +
                    " would go out of bounds from offset " + porting::lexical_cast<porting::string>(m_offset) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer));
        m_offset = 0;
    } else {
        m_offset -= i;
    }
    return *this;
}

DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY ContiguousBuffer::getBufferEntry(){
    return *m_buffer;
}

unsigned long ContiguousBuffer::getSize() const {
    return m_buffer->buff_length + m_buffer->buff_aux_length;
}

ContiguousBuffer& ContiguousBuffer::toStartOfPacket() {
    m_offset -= (m_offset % 188);
    return *this;
}

unsigned long ContiguousBuffer::getOffset() const {
    return m_offset;
}

void ContiguousBuffer::setOffset(const unsigned long offset) {
    m_offset = offset;
}

bool ContiguousBuffer::eof() const {
    return m_offset >= getSize();
}

unsigned long ContiguousBuffer::remainingSize() const {
    if(eof()) {
        return 0;
    }
    return getSize() - m_offset;
}

bool ContiguousBuffer::hasWrapPoint(const size_t startOffset, const size_t endOffset) const {
    const size_t requestedSize = endOffset - startOffset;
    bool hasWrap = false;
    if(requestedSize > 0) {
        hasWrap = getContiguousByteCountFromOffset(startOffset) < requestedSize;
    } else {
        //just check if there is a wrap in the buffer
        hasWrap = m_buffer->buff_aux_length > 0 && m_buffer->p_buff_aux;
    }
    return hasWrap;
}

bool ContiguousBuffer::isOffsetAfterWrap(const size_t offset) const {
    return m_offset + offset >= m_buffer->buff_length;
}

size_t ContiguousBuffer::getContiguousByteCountFromOffset(const size_t offset) const {
    return isOffsetAfterWrap(offset) ? 
        m_buffer->buff_aux_length + m_offset + offset - m_buffer->buff_length : 
        m_buffer->buff_length - (m_offset + offset);
}

ContiguousBuffer operator+(const ContiguousBuffer &c, const unsigned int i){
    ContiguousBuffer buffer(c);
    if ((buffer.m_offset + i) > (buffer.m_buffer->buff_length + buffer.m_buffer->buff_aux_length)) {
        LOG_WARNING("Increment "  + porting::lexical_cast<porting::string>(i) +
                    " would go out of bounds from offset " + porting::lexical_cast<porting::string>(buffer.m_offset) +
                    " in buffer " + porting::lexical_cast<porting::string>(buffer.m_buffer));
        buffer.m_offset = buffer.m_buffer->buff_length + buffer.m_buffer->buff_aux_length;
    } else {
        buffer.m_offset += i;
    }
    return buffer;
}

unsigned long operator-(const ContiguousBuffer &c1, const ContiguousBuffer &c2){
    return c1.m_offset - c2.m_offset;
}

ContiguousBuffer operator-(const ContiguousBuffer &c, const unsigned int i){
    ContiguousBuffer buffer(c);
    if (buffer.m_offset < i) {
        LOG_WARNING("Decrement "  + porting::lexical_cast<porting::string>(i) +
                    " would go out of bounds from offset " + porting::lexical_cast<porting::string>(buffer.m_offset) +
                    " in buffer " + porting::lexical_cast<porting::string>(buffer.m_buffer));
        buffer.m_offset = 0;
    } else {
        buffer.m_offset -= i;
    }
    return buffer;
}

bool operator<(const ContiguousBuffer& c1, const ContiguousBuffer& c2){
    return c1.m_offset < c2.m_offset;
}
bool operator<=(const ContiguousBuffer& c1, const unsigned long i){
    return c1.m_offset <= i;
}

bool operator==(const ContiguousBuffer &l, const char *const r) {
    return l.m_buffer->p_buff == r;
}

bool operator!=(const ContiguousBuffer &l, const char *const r) {
    return !(l == r);
}


} //abr
