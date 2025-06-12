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
#ifndef BITSTREAMBUFFERINLINE_H
#define BITSTREAMBUFFERINLINE_H

#include "BitstreamBuffer.h"
#include "BitstreamCommon.h"

namespace bitstream {

template<typename T, typename ParentType>
BitstreamBufferBase<T, ParentType>::BitstreamBufferBase(T data) : m_data(data) {
}

template<typename T, typename ParentType>
template<typename DataType>
bool BitstreamBufferBase<T, ParentType>::read(size_t dataOffsetBits, DataType &dataType) const {

    // Is there enough content left in the buffer?
    const size_t availableBits = static_cast<const ParentType*>(this)->getSizeBits();
    bool ok = (availableBits > dataOffsetBits) ? (availableBits - dataOffsetBits >= DataType::SIZE_BITS) : false;

    if (ok) {
        // Get a pointer to the underlying data structure.
        char *pDataType = reinterpret_cast<char *>(&dataType.m_value);

        if (!(dataOffsetBits % BITS_IN_BYTE) && !(DataType::SIZE_BITS % BITS_IN_BYTE)) {
            //
            // Data is byte-multiple and data-offset is byte aligned.
            //

            // If storage is greater than data size then zero the leading
            // bytes and advance the pointer.
            for (int count = 0; pDataType != NULL && count < static_cast<int>(sizeof(dataType.m_value) - (DataType::SIZE_BITS / BITS_IN_BYTE)); ++count) {
                *pDataType = 0;
                ++pDataType;
            }

            // Copy the remaining bytes to the destination.
            for (int count = 0; pDataType != NULL && m_data != NULL && count < static_cast<int>(DataType::SIZE_BITS / BITS_IN_BYTE); ++count) {
                *pDataType = *(&m_data[0] + (dataOffsetBits / BITS_IN_BYTE));
                dataOffsetBits += BITS_IN_BYTE;
                ++pDataType;
            }
        } else {
            //
            // Either data is not byte-multiple or data-offet is not byte-aligned.
            //

            // Zero the destination buffer contents.
            dataType.m_value = 0;

            // Calculate how many bits we have to fill and skip unused bytes.
            int bufRemaining = DataType::SIZE_BITS;

            for (int count = 0; count < static_cast<int>(sizeof(dataType.m_value) - DataType::SIZE_BITS / BITS_IN_BYTE - (DataType::SIZE_BITS % BITS_IN_BYTE ? 1 : 0)); ++count) {
                ++pDataType;
            }

            size_t incrementCount = 0;
            while (m_data != NULL && bufRemaining) {
                // On each iteration we will read either the sub-byte length
                // fragment left in destination buffer or the sub-byte length
                // fragment left in the source buffer, which ever is less.
                const int readThisTimeDst = bufRemaining % BITS_IN_BYTE > 0 ? bufRemaining % BITS_IN_BYTE : BITS_IN_BYTE;
                const int readThisTimeSrc = BITS_IN_BYTE - ((dataOffsetBits % BITS_IN_BYTE) > 0) ? static_cast<int>(BITS_IN_BYTE - (dataOffsetBits % BITS_IN_BYTE)) : static_cast<int>(BITS_IN_BYTE);

                const int readThisTime = readThisTimeSrc < readThisTimeDst ? readThisTimeSrc : readThisTimeDst;

                if(pDataType != NULL) {
                    *pDataType = static_cast<char> (
                        *pDataType |
                        // Extract the correct number of bits from the source data.
                        (
                            // Get the correct byte
                            *(m_data + (dataOffsetBits / BITS_IN_BYTE)) &
                            // Get the correct bit mask and shift the bitmask the
                            // correct number of bits over the source data.
                            (BIT_MASK_LEFT[readThisTime] >> (dataOffsetBits % BITS_IN_BYTE))
                        )
                        // Now shift the data to the left bit so it is normalised.
                        << (dataOffsetBits % BITS_IN_BYTE)
                        // And finally shift right into position for the destination byte.
                        >> (BITS_IN_BYTE - readThisTimeDst)
                        );
                }
                // Advance the buffer.
                dataOffsetBits += readThisTime;

                // If we've reached the end of the current byte to write to then
                // advance to the next for the next write.
                if (readThisTime == readThisTimeDst && incrementCount < (DataType::SIZE_BITS / BITS_IN_BYTE + (DataType::SIZE_BITS % BITS_IN_BYTE ? 1 : 0))) {
                    ++pDataType;
                    ++incrementCount;
                }

                bufRemaining -= readThisTime;
            }
        }

        dataType.postRead(dataType.m_value);
    }

    return ok;
}

template<typename T, typename ParentType>
template<typename DataType>
bool BitstreamBufferBase<T, ParentType>::write(size_t dataOffsetBits, DataType dataType) {

    // Is there enough space left in the buffer?
    const size_t availableBits = static_cast<const ParentType*>(this)->getSizeBits();
    bool ok = (availableBits > dataOffsetBits) ? (availableBits - dataOffsetBits >= DataType::SIZE_BITS) : false;

    if (ok) {
        dataType.preCommit(dataType.m_value);
        // Get a pointer to the underlying data structure.
        const char *pDataType = reinterpret_cast<const char *>(&dataType.m_value);

        if (!(dataOffsetBits % BITS_IN_BYTE) && !(DataType::SIZE_BITS % BITS_IN_BYTE)) {
            //
            // Data is byte-multiple and data-offset is byte aligned.
            //

            // If storage is greater than data size then advance the pointer.
            for (int count = 0; count < static_cast<int>(sizeof(dataType.m_value) - (DataType::SIZE_BITS / BITS_IN_BYTE)); ++count) {
                ++pDataType;
            }

            // Copy the remaining bytes to the destination.
            for (int count = 0; pDataType != NULL && m_data != NULL && count < static_cast<int>(DataType::SIZE_BITS / BITS_IN_BYTE); ++count) {
                *(&m_data[0] + (dataOffsetBits / BITS_IN_BYTE)) = *pDataType;
                dataOffsetBits += BITS_IN_BYTE;
                ++pDataType;
            }
        } else {
            //
            // Either data is not byte-multiple or data-offet is not byte-aligned.
            //

            // Calculate how many bits we have to fill and skip unused bytes.
            int bufRemaining = DataType::SIZE_BITS;

            for (int count = 0; count < static_cast<int>(sizeof(dataType.m_value) - DataType::SIZE_BITS / BITS_IN_BYTE - ((DataType::SIZE_BITS % BITS_IN_BYTE) ? 1 : 0)); ++count) {
                ++pDataType;
            }

            size_t incrementCount = 0;
            while (m_data != NULL && bufRemaining) {

                // On each iteration we will write either the sub-byte length
                // fragment left in destination buffer or the sub-byte length
                // fragment left in the source buffer, which ever is less.
                const int writeThisTimeSrc = ((bufRemaining % BITS_IN_BYTE) > 0) ? (bufRemaining % BITS_IN_BYTE) : BITS_IN_BYTE;
                const int writeThisTimeDst = BITS_IN_BYTE - ((dataOffsetBits % BITS_IN_BYTE) > 0) ? static_cast<int>(BITS_IN_BYTE - (dataOffsetBits % BITS_IN_BYTE)) : static_cast<int>(BITS_IN_BYTE);
                const int writeThisTime = abr::porting::min(writeThisTimeSrc, writeThisTimeDst);

                // Writing to:
                //   Byte: m_data + (dataOffsetBits / BITS_IN_BYTE)
                //   Bit offset: dataOffsetBits % BITS_IN_BYTE
                //   Bit count: writeThisTime

                // Reading from:
                //   Byte: *pDataType
                //   Bit offset: BITS_IN_BYTE - bufRemaining % BITS_IN_BYTE
                //   Bit count: writeThisTime
                const int bitsToShiftSourceData =
                    BITS_IN_BYTE - ((bufRemaining % BITS_IN_BYTE) == 0 ? BITS_IN_BYTE : (bufRemaining % BITS_IN_BYTE));
                // Write to the destination byte.
                if(pDataType != NULL) {
                    *(m_data + (dataOffsetBits / BITS_IN_BYTE)) =
                        static_cast<unsigned char>(
                            // Use existing buffer contents for bits we aren't writing
                            (*(m_data + (dataOffsetBits / BITS_IN_BYTE)) & (~(BIT_MASK_LEFT[writeThisTime] >> (dataOffsetBits % BITS_IN_BYTE)) & 0xff)) |
                            // Add in data from source content
                            (
                                // Mask off the bits of the current byte that we are interested in.
                                (*pDataType & (BIT_MASK_LEFT[writeThisTime] >> bitsToShiftSourceData))
                                // Normalise to the left most bit.
                                << bitsToShiftSourceData
                                // Finally, place in destination bits.
                                >> (dataOffsetBits % BITS_IN_BYTE)
                            )
                        );
                }

                // Update bufRemaining...
                bufRemaining -= writeThisTime;

                // Update data offset bits.
                dataOffsetBits += writeThisTime;

                // If we've used all of the data from this bit, then next time read from the next byte.
                if ((bufRemaining % BITS_IN_BYTE) == 0 && incrementCount < (DataType::SIZE_BITS / BITS_IN_BYTE + ((DataType::SIZE_BITS % BITS_IN_BYTE) ? 1 : 0))) {
                    ++pDataType;
                    ++incrementCount;
                }
            }
        }
    }

    return ok;
}

template<typename T, typename ParentType>
const T &BitstreamBufferBase<T, ParentType>::getData() const {
    return m_data;
}

template<typename T, typename ParentType>
T &BitstreamBufferBase<T, ParentType>::getData() {
    return m_data;
}

template<typename T>
BitstreamBuffer<T>::BitstreamBuffer(T data, const size_t sizeBits) : BitstreamBufferBase<T, BitstreamBuffer<T> >(data), m_sizeBits(sizeBits) {
}

template<typename T>
size_t BitstreamBuffer<T>::getSizeBits() const {
    return m_sizeBits;
}

namespace detail {
    // complicated template that generates a true/false value depending on
    // the existance of the member function unsigned long remainingSize() const
    template<typename T>
    struct CheckForRemainingSize
    {
    private:
        typedef char yes;
        typedef struct { char array[2]; } no;
        template<typename U, U> struct type_check;
        template<typename C> static yes test(type_check<unsigned long (T::*)() const, &C::remainingSize>*);
        template<typename C> static no test(...);
    public:
        static const bool value = sizeof(test<T>(0)) == sizeof(yes);
    };

    // helper to call the container function size() or the function remainingSize() depending on a boolean compile-type flag
    template<typename T, bool>
    struct GetSizeHelper
    {
        static size_t get(const T& type) { return type.size(); }
    };
    template<typename T>
    struct GetSizeHelper<T, true>
    {
        static size_t get(const T& type) { return type.remainingSize(); }
    };

    // helper function to get remaining size in container if function remainingSize() exists otherwise uses function size()
    // ContiguousBuffer class has remainingSize() function with special meaning and must be used here
    template<typename T>
    size_t get_available_size(const T& type) {
        return GetSizeHelper<T, CheckForRemainingSize<T>::value >::get(type);
    }
};
/**
 * Create BitstreamBuffer no bigger than wrapped buffer, up to given length
 * Accessing BitstreamBuffer will not exceed bounds of wrapped buffer
 */
template<typename T>
BitstreamBuffer<const typename T::value_type *> make_buffer(const T& buffer, size_t maxLength) {
    const size_t availableSize = detail::get_available_size<T>(buffer);
    return (availableSize > 0)
        ? BitstreamBuffer<const typename T::value_type *>(&buffer[0], abr::porting::min<size_t>(maxLength, availableSize) * BITS_IN_BYTE)
        : BitstreamBuffer<const typename T::value_type *>(NULL, 0);

}
template<typename T>
BitstreamBuffer<typename T::value_type *> make_buffer(T& buffer, size_t maxLength) {
    const size_t availableSize = detail::get_available_size<T>(buffer);
    return (availableSize > 0)
        ? BitstreamBuffer<typename T::value_type *>(&buffer[0], abr::porting::min<size_t>(maxLength, availableSize) * BITS_IN_BYTE)
        : BitstreamBuffer<typename T::value_type *>(NULL, 0);
}
/**
 * Create BitstreamBuffer for whole of wrapped buffer
 * Accessing BitstreamBuffer will not exceed bounds of wrapped buffer
 */
template<typename T>
BitstreamBuffer<const typename T::value_type *> make_buffer(const T& buffer) {
    const size_t availableSize = detail::get_available_size<T>(buffer);
    return (availableSize > 0)
        ? BitstreamBuffer<const typename T::value_type *>(&buffer[0], availableSize * BITS_IN_BYTE)
        : BitstreamBuffer<const typename T::value_type *>(NULL, 0);
}
template<typename T>
BitstreamBuffer<typename T::value_type *> make_buffer(T& buffer) {
    const size_t availableSize = detail::get_available_size<T>(buffer);
    return (availableSize > 0)
        ? BitstreamBuffer<typename T::value_type *>(&buffer[0], availableSize * BITS_IN_BYTE)
        : BitstreamBuffer<typename T::value_type *>(NULL, 0);
}

} // namespace bitstream

#endif

