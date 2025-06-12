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
#ifndef BITSTREAMBUFFER_H
#define BITSTREAMBUFFER_H

#include "PortableObjects.h"

namespace bitstream {

/**
 * A base class for providing bitwise manipulation of data in a buffer.
 */
template<typename T, typename ParentType>
class BitstreamBufferBase {
public:
    /**
     * Read some data from a given offset in the buffer into storage for a data type.
     * @param dataOffsetBits The offset in the buffer to start the read from in bits.
     * @param dataType A reference to the data type which to store the read value in.
     * @return Returns true if the buffer read was successful.
     */
    template<typename DataType>
    bool read(size_t dataOffsetBits, DataType &dataType) const;

    /**
     * Writes some data from a given data type to the underlying buffer, at a specified
     * offset.
     * @param dataOffsetBits The offset in the buffer to start the write at.
     * @param dataType The data type containing the value to write.
     * @return Returns true if the buffer write was successful.
     */
    template<typename DataType>
    bool write(size_t dataOffsetBits, DataType dataType);

    /**
     * Return a read-only reference to the underlying buffer.
     * @return A const reference to the underlying buffer.
     */
    const T &getData() const;

    /**
     * Returns a non-const reference to the underlying buffer.
     * @return A non-const reference to the underlying buffer.
     */
    T &getData();
protected:
    /**
     * Instantiation must be performed from a implementing class.
     * @param data The buffer being encapsulated.
     */
    explicit BitstreamBufferBase(T data);

private:
    /// The bitstream container with the data to parse.
    T m_data;
};

/**
 * Provides a basic bitstream buffer implementation of a fixed size that can be
 * queried for its size.
 */
template<typename T>
class BitstreamBuffer : public BitstreamBufferBase<T, BitstreamBuffer<T> > {
public:
    /**
     * Constructor.
     * @param data The data being referenced.
     * @param sizeBits The size of data in bits.
     */
    BitstreamBuffer(T data, const size_t sizeBits);

    /**
     * Returns the configured size of the underlying buffer.
     * @return The size of the underlying buffer in bits.
     */
    size_t getSizeBits() const;

private:
    /// A constant to store the underlying configured buffer size.
    const size_t m_sizeBits;
};

} // namespace bitstream

#include "BitstreamBufferInline.h"

#endif

