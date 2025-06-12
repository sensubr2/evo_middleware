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

namespace abr{

static const ABR_CIRCULAR_BUFFER_ENTRY emptyEntry = { 0, 0, 0, 0, 0 };

ContiguousBuffer::ContiguousBuffer(const ABR_CIRCULAR_BUFFER_ENTRY &buffer) : m_buffer(&buffer) {
}

char &ContiguousBuffer::operator[](const size_t i) {
    size_t seekPoint = i + m_offset;

    if (seekPoint >= (m_buffer->buff_length + m_buffer->buff_aux_length)) {
        LOG_WARNING("Out of bounds access at index " + porting::lexical_cast<porting::string>(i) +
                    " in buffer " + porting::lexical_cast<porting::string>(m_buffer) +
                    " limiting access to " + porting::lexical_cast<porting::string>(m_buffer->buff_length + m_buffer->buff_aux_length -1));
        seekPoint = static_cast<size_t>(m_buffer->buff_length + m_buffer->buff_aux_length - 1);
    }
    return (seekPoint >= m_buffer->buff_length && m_buffer->p_buff_aux) ?
        m_buffer->p_buff_aux[seekPoint - m_buffer->buff_length] :
        m_buffer->p_buff[seekPoint];
}

unsigned long ContiguousBuffer::getSize() const {
    return m_buffer->buff_length + m_buffer->buff_aux_length;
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

} // namespace abr // LCOV_EXCL_LINE
