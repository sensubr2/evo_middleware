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
#ifndef BITSTREAMREAD_H
#define BITSTREAMREAD_H

namespace bitstream {

/**
 * Helper structure to read data from an overlaid bitstream and present it in appropriate local storage.
 * @param T The structure type containing the element to read.
 * @param i The index within T of the element to read.
 */
template<typename T, typename T::IndexType i>
struct Read {
    /// A typedef for the encapsulated type being read.
    typedef typename bitstream::detail::DataTypeOf<T, i>::Type::EncapsulatedType EncapsulatedType;
    /// A typedef for the local storage required to store the read value.
    typedef typename bitstream::LocalStorage<EncapsulatedType>::LocalStorageType LocalStorageType;

    enum {
        /// The number of bytes of storage required to storage the value, rounded up to the nearest byte.
        STORAGE_USED_BYTES = EncapsulatedType::SIZE_BITS / BITS_IN_BYTE + (EncapsulatedType::SIZE_BITS % BITS_IN_BYTE > 0 ? 1 :0),
        // The number of bits of storage in total required to store the value.
        STORAGE_USED_BITS = EncapsulatedType::SIZE_BITS,
        /// The amount of storage made available for storage of the read value in bytes, rounded up to the nearest byte.
        STORAGE_AVAILABLE_BYTES = sizeof(LocalStorageType),
        /// The total amount of bits made available for storage of the read value.
        STORAGE_AVAILABLE_BITS = sizeof(LocalStorageType) * BITS_IN_BYTE
    };

    /**
     * Construct a helper to read the value.
     * Reads the value from the source accessor and stores it in m_value.
     * @param src The bitstream accessor element to read the value from.
     */
    template<typename BT>
        explicit Read(BT &src) : m_value(src.template get<i>()) {

            // At this point m_value has already been read in, but it needs to be shifted if the underlying type
            // is larger than than the template type.
            //
            // For example: bslbf<24> is stored in a uint32_t and when the value was read in, the superfluous
            // leading byte was zeroed (see BitstreamBufferBase<T, ParentType>::read) so that the value of
            // the underlying type reflects the value encoded in the bits that were read in (in ABR_BIG_ENDIAN)
            //
            // But for BSLBF types we want the underlying type to reflect the actual bitpattern in the stream
            // Therefore we now have to further complicate this hideous code by un-doing the shift that was made
            // when the value was read in.

            // Work out how many bits to shift (always a multiple of 8)
            unsigned int bitsToShift = (STORAGE_AVAILABLE_BYTES - STORAGE_USED_BYTES) * BITS_IN_BYTE * IsDerivative<bitstream::BslbfType, EncapsulatedType>::VALUE;
            if (bitsToShift > 0) {
                // So,to maintain the bit pattern we have to rotate to the left in big endian and to the right
                // in little endian.
                #if ABR_ENDIAN_TYPE == ABR_IS_LITTLE_ENDIAN
                    m_value = static_cast<LocalStorageType>(m_value >> bitsToShift);
                #else
                    m_value = static_cast<LocalStorageType>(m_value << bitsToShift);
                #endif
            }
        }

    /**
     * Provides implicit conversion to the storage value.
     * @return A const reference to the storage containing the read value.
     */
    operator const LocalStorageType &() const {
        return m_value;
    }

    /**
     * A simple comparison operator.
     * @param rVal The rval to compare this value with.
     * @return True if the read value in local storage matches the provided value.
     */
    bool operator==(const char rVal[STORAGE_USED_BYTES]) const {
        bool match = true;
        for (int count = 0; match && count < STORAGE_USED_BYTES; ++count) {
            match &= (reinterpret_cast<const char *const>(&m_value)[count] == rVal[count]);
        }
        return match;
    }
private:
    /// Local storage for the read value.
    mutable LocalStorageType m_value;
};

} // namespace bitstream

#endif
