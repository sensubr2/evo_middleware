/*
 * Copyright (c) 2011: NDS Limited 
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
#ifndef CONTIGUOUSBUFFER_H
#define CONTIGUOUSBUFFER_H

#include "ABR_legacy.h"
#include "AbrCommon.h"
#include "Primitive.h"

namespace legacy_abr {

/**
 * Represents an DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY as a contiguous buffer, providing 
 * overloads for accessors and arithmetic which work regardless of the number 
 * of buffers that comprise the underlying buffer.
 */
class ContiguousBuffer : public Allocatable {
    friend ContiguousBuffer operator+(const ContiguousBuffer &c, const unsigned int i);
    friend unsigned long operator-(const ContiguousBuffer &c1, const ContiguousBuffer &c2);
    friend ContiguousBuffer operator-(const ContiguousBuffer &c, const unsigned int i);
    friend bool operator<(const ContiguousBuffer& c1, const ContiguousBuffer& c2);
    friend bool operator<=(const ContiguousBuffer& c1, const unsigned long i);
    friend bool operator==(const ContiguousBuffer &l, const char *const r);
    friend bool operator!=(const ContiguousBuffer &l, const char *const r);
public:
    /**
     * Construct a new contiguous buffer representing the contents of a 
     * circular buffer.
     * @param[in] buffer a circular buffer containing a chunk.
     */
    ContiguousBuffer(const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY &buffer);

    /**
     * Copy constructor.
     * @param c The instance to copy.
     */
    ContiguousBuffer(const ContiguousBuffer& c);

    /**
     * Creates a contiguous buffer representing an empty buffer.
     */
    ContiguousBuffer();

    /**
     * Const access operator.
     * @param[in] i the point in the contiguous buffer (FROM THE OFFSET) to return a refrence to.
     * return a refrence to the char found at i + offset.
     */
    const char &operator[](const unsigned int i) const;

    /**
     * Non-const access operator
     * @param[in] i the point in the contiguous buffer (FROM THE OFFSET) to return a refrence to.
     * @return a refrence to the char found at i + offset.
     */
    char &operator[](const unsigned int i);

    /**
     * Advance the start of the contiguous buffer by a given number of bytes.
     * @param i The number of bytes to advance by.
     * @return A reference to *this.
     */
    ContiguousBuffer &operator+=(const unsigned int i);

    /**
     * Advance the start of the contiguous buffer by the offset of a second contiguous buffer.
     * @param c The contiguous buffer to derive the offset from.
     * @return A reference to *this.
     */
    ContiguousBuffer &operator+=(const ContiguousBuffer &c);

    /**
     * Decrement the start of the contiguous buffer by a given number of bytes.
     * @param i The number of bytes to decrement by.
     * @return A reference to *this.
     */
    ContiguousBuffer &operator-=(const unsigned int i);

    /**
     * Return the circular buffer entry containing the chunk.
     * This function returns the original circular buffer, unmodified by any
     * buffer advances.
     * @return The underlying circular buffer entry.
     */
    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY getBufferEntry();
    
    /**
     * Get the total size.
     * @return the total size.
     */
    unsigned long getSize() const;
    /**
     * Jump to the start of the current packet.
     * @return a refrence to itself with the offset now pointing to the start of the current packet.
     */
    ContiguousBuffer& toStartOfPacket();

    /**
     * Get the current offset through the contiguous buffer.
     * @return the current offset.
     **/
    unsigned long getOffset() const;

    /**
     * Set the current offset in the contiguous buffer.
     * @param[in] offset The new offset.
     */
    void setOffset(const unsigned long offset);

    /**
     * Return if the offset is beyond the end of the buffer.
     * @return true if the offset is beyond the end of the buffer.
     */
    bool eof() const;

    /**
     * @return the number of bytes between the offset and the end of the buffer.
     */
    unsigned long remainingSize() const;

    /**
     * @param[in] startOffset start of region
     * @param[in] endOffset end of region
     * @returns true if the wrap point occurs within given region
     */
    bool hasWrapPoint(const size_t startOffset, const size_t endOffset) const;
    
    /**
     * @param[in] offset Offset to check
     * @returns true if the wrap point occurs before this offset
     */
    bool isOffsetAfterWrap(const size_t offset) const;

    /**
     * Measures the number of bytes after this offset until the wrap point, 
     * or until end of buffer if the offset is already after the wrap point
     * @param[in] offset Offset to check
     * @returns number of bytes 
     */
    size_t getContiguousByteCountFromOffset(const size_t offset) const;

    /**
     * @param[in] offset Offset to use
     * @returns value of buffer at given offset
     */
    char &at(const size_t offset) const {
        size_t seekPoint = offset + m_offset;
        return (seekPoint >= m_buffer->buff_length && m_buffer->p_buff_aux) ?
            m_buffer->p_buff_aux[seekPoint - m_buffer->buff_length] :
            m_buffer->p_buff[seekPoint];
    }

    /// typedef for bitstream make_buffer function, matches STL container typedef
    typedef char value_type;
private:
    /// the chunk stored in a circular buffer entry
    const DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *m_buffer;
    /// the current offset through the chunk.
    Primitive<unsigned int> m_offset;

};

/**
 * Add a given number of bytes to a contiguous buffer start point and return
 * a new contiguous buffer representing the new buffer.
 * @param c The contiguous buffer to add the byte offset to.
 * @param i The number of bytes to add.
 * @return A new buffer representing contiguous buffer c + i bytes.
 */
ContiguousBuffer operator+(const ContiguousBuffer &c, const unsigned int i);

/**
 * Return the distance between two contiguous buffers in bytes.
 * The left and operand *must* be less than or equal to the right hand operand.
 * @param c The left hand operand.
 * @param cb The right hand operand.
 * @return The distance in bytes.
 */
unsigned long operator-(const ContiguousBuffer &c, const ContiguousBuffer &cb);

/**
 * Subtract a given number of bytes to from a contiguous buffer start point and
 * return a new contiguous buffer representing the new buffer.
 * @param c The contiguous buffer to add the byte offset to.
 * @param i The number of bytes to subtract.
 * @return A new buffer representing contiguous buffer c - i bytes.
 */
ContiguousBuffer operator-(const ContiguousBuffer &c, const unsigned int i);

/**
 * Return true if the contiguous buffer position &c1[0] is pointing to a 
 * position before &c2[0].
 * @param c1 Left operand.
 * @param c2 Right operand.
 * @return True if c1 < c2.
 */
bool operator<(const ContiguousBuffer& c1, const ContiguousBuffer& c2);

/**
 * Return true if the contiguous buffer position &c1[0] is pointing to a 
 * position before or equal to &c2[0].
 * @param c1 Left operand.
 * @param i Right operand.
 * @return True if c1 <= c2.
 */
bool operator<=(const ContiguousBuffer& c1, const unsigned long i);

/**
 * Return true if the contiguous buffer position &c1[0] is pointing to a 
 * position equal to &c2[0].
 * @param l Left operand.
 * @param r Right operand.
 * @return True if c1 == c2.
 */
bool operator==(const ContiguousBuffer &l, const char *const r);

/**
 * Return true if the contiguous buffer position &c1[0] is not pointing to a 
 * position equal to &c2[0].
 * @param l Left operand.
 * @param r Right operand.
 * @return True if c1 != c2.
 */
bool operator!=(const ContiguousBuffer &l, const char *const r);

}

#endif

