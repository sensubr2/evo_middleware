/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifndef BIT_SCATTER_CURSOR_H_
#define BIT_SCATTER_CURSOR_H_

#include "ScatterCursor.h"

#include "BitstreamCommon.h"
#include "TypeSelect.h"

namespace abr {

    namespace {
        /**
         * Template that provides different integer types based on the number of bits required
         * @tparm LEN number of bits required
         * Smallest uintX_t will be selected where X is >= LEN
         */
        template<unsigned int LEN>
        struct BitSizeSelector {
            typedef
                typename TypeSelect<(LEN <= 8),
                abr::porting::uint8_t,
                typename TypeSelect<(LEN <= 16),
                abr::porting::uint16_t,
                typename TypeSelect<(LEN <= 32),
                abr::porting::uint32_t,
                typename TypeSelect<(LEN <= 64),
                abr::porting::uint64_t,
                void
                >::Type
                >::Type
                >::Type
                >::Type Type;
        };
    }

    /**
     * Adaptor for ScatterCursor that gives bit-level access and big-endian integers
     * If cursor contains:
     * | 7 6 5 4 3 2 1 0 | 7 6 5 4 3 2 1 0 | 7 6 5 4 3 2 1 0 |
     * getNextBit() will return bit 7 of the first byte, then bit 6, etc
     * getNextNBits(3) will return bits 7, 6, 5 as an int
     */
    class BitScatterCursor
    {
    public:
        /**
         * Constructor
         * @param sc ScatterCursor that this object is based on
         */
        explicit BitScatterCursor(const ScatterCursor &sc) : m_sc(sc) {
            m_cachedEntryPos = 0;
            moveToNextByte();
        }

        /** @return the length of the cursor. */
        uint64_t getByteLength() const { return m_sc.getLength(); }


        /** @return bytes before current cursor position */
        uint64_t getProcessedBytes() const { return m_sc.getProcessedBytes() + m_cachedEntryPos - m_byteCached; }

        /** @Return remaining bytes in this cursor */
        uint64_t getRemainingBytes() const { return m_sc.getRemainingBytes() - m_cachedEntryPos + m_byteCached; }

        /**
         * Reads the value at the current bit counter and increments the counter
         * @returns 0 or 1
         */
        uint8_t getNextBit() {
            const uint8_t result = getBit();
            movePlusOneBit();
            return result;
        }

        /**
         * Interprets the value of the next N bits from the current position as a number, moves the position forward
         * @param lenBits Number of bits
         * @returns value
         */
        uint64_t getNextNBits(const unsigned int lenBits) {
            return getTemplatedNextNBits<uint64_t>(lenBits);
        }

        /**
         * Moves the bit counter forward the given number of bits
         * @param lenBits number of bits
         */
        void move(const uint64_t lenBits) {
            uint64_t remainingBits = lenBits;
            // first, move to next byte boundary
            if(remainingBits >= 1u + m_bitsRemainingInCache) {
                if(m_bitsRemainingInCache != 7) {
                    remainingBits -= 1u + m_bitsRemainingInCache;
                    moveToNextByte();
                }
            }
            // move over any whole bytes
            while(remainingBits > 7) {
                moveToNextByte();
                remainingBits -= 8;
            }
            // move over the remaining bits
            while(remainingBits > 0) {
                movePlusOneBit();
                --remainingBits;
            }
        }

        /**
         * Adjusts the position to point to the next bit on a byte boundary in the underlying ScatterCursor
         */
        void moveToByteBoundary() {
            if(m_bitsRemainingInCache != 7) {
                moveToNextByte();
            }
        }

        /**
         * @param offst number of bits
         * @returns a new cursor that has been moved the given number of bits
         */
        BitScatterCursor operator+(uint64_t offst) const {
            BitScatterCursor s(*this);
            s.move(offst);
            return s;
        }

        ScatterCursor getRemainingBytesAsCursor() const {
            ScatterCursor sc(m_sc);
            sc.move(m_cachedEntryPos);
            return sc;
        }

        template<unsigned int LEN>
        typename BitSizeSelector<LEN>::Type getTemplatedNextNBits() {
            return getTemplatedNextNBits<typename BitSizeSelector<LEN>::Type >(LEN);
        }
    private:

        template<typename T>
        T getTemplatedNextNBits(const unsigned int lenBits) {
            T result = 0;
            if((lenBits > 0) && (lenBits <= (sizeof(T) * 8))) {
                if(lenBits == 1) {
                    result = getNextBit();
                } else {
                    // ensure compiler knows that bitsInInitialByte is in range [1, 8]
                    const uint8_t bitsInInitialByte = porting::min(static_cast<uint8_t>(1u + m_bitsRemainingInCache), static_cast<uint8_t>(8u));
                    if (lenBits < bitsInInitialByte && lenBits <= 8)
                    {
                      // we can get all the bits we need from the cached byte
                        const uint8_t bitsRemaining = static_cast<uint8_t>(bitsInInitialByte - lenBits);
                        const uint8_t val = static_cast<uint8_t>(m_cachedByte >> bitsRemaining);
                        result = val & ::bitstream::BIT_MASK_RIGHT[lenBits];
                        m_bitsRemainingInCache = static_cast<uint8_t>(m_bitsRemainingInCache - lenBits);
                    } else {
                        // more than the current cache is needed, get bits from the cache
                        result = m_cachedByte & ::bitstream::BIT_MASK_RIGHT[bitsInInitialByte];
                        moveToNextByte();
                        // accumulate whole bytes
                        uint32_t remainingBits = lenBits - bitsInInitialByte;
                        while(remainingBits >= 8) {
                            result = static_cast<T>((result << 8) | m_cachedByte);
                            remainingBits -= 8;
                            moveToNextByte();
                        }
                        // if less than a whole byte still needed, finish accumulation
                        if(remainingBits > 0) {
                            const uint8_t val = static_cast<uint8_t>((m_cachedByte & ::bitstream::BIT_MASK_LEFT[remainingBits]) >> (8 - remainingBits));
                            result = static_cast<T>((result << remainingBits) | val);
                            m_bitsRemainingInCache = static_cast<uint8_t>(m_bitsRemainingInCache - remainingBits);
                        }
                    }
                }
            }
            return result;
        }

        /**
         * @returns the bit value pointed to by the bit counter
         */
        uint8_t getBit() const {
            const uint8_t val = m_cachedByte & ::bitstream::BIT_MASK[m_bitsRemainingInCache];
            return static_cast<uint8_t>(val >> m_bitsRemainingInCache);
        }

        /**
         * Moves the bit counter to the next bit,
         * if we reach the end of the current byte, move to the next byte
         */
        void movePlusOneBit() {
            if(m_bitsRemainingInCache == 0) {
                moveToNextByte();
            } else {
                --m_bitsRemainingInCache;
            }
        }

        /**
         * Reads the next byte from the ScatterCursor and initialises the bit counter
         */
        void moveToNextByte() {
            if(m_cachedEntryPos == m_cachedEntry.m_length) {
                m_sc.move(m_cachedEntry.m_length);
                m_cachedEntry = m_sc.getContiguousBlock();
                m_cachedEntryPos = 0;
            }
            if(m_cachedEntry.m_basePointer != NULL) {
                m_cachedByte = m_cachedEntry.m_basePointer[m_cachedEntryPos];
                m_byteCached = 1;
                ++m_cachedEntryPos;
            } else {
                m_cachedByte = 0;
                m_byteCached = 0;
            }
            m_bitsRemainingInCache = 7;
        }

        /// Underlying ScatterCursor
        ScatterCursor m_sc;
        /// Contiguous block of bytes from the scatter-cursor
        ScatterListEntry m_cachedEntry;
        /// Current position within the contiguous block
        uint64_t m_cachedEntryPos;
        /// A cached byte to simplify bit access, we always store the current byte here and the m_cachedEntryPos is pointing at the next byte
        uint8_t m_cachedByte;
        /// Tracks which bit we have read from the cached byte, 7 means whole byte is unread, 0 means we need to get the next byte.
        uint8_t m_bitsRemainingInCache;
        /// Set to 1 if there is a byte in m_cachedByte, or 0 once we have reached the end of the cursor
        uint8_t m_byteCached;

    };

    /**
     * Helper to make it easier to read a specific number of bits with different sized result types
     * Use like: uint16_t value = BitCursorReader<13>(bsc);
     */
    template<unsigned int LEN>
    struct BitCursorReader
    {
        typedef typename BitSizeSelector<LEN>::Type resultType;

        /**
         * Reads LEN bits from the BitScatterCursor
         * @param c Cursor to read from
         */
        explicit BitCursorReader(BitScatterCursor &c)
            : m_result(c.getTemplatedNextNBits<LEN>())
        {}

        operator resultType() const {
            return m_result;
        }
    private:
        const resultType m_result;
    };

    /**
     * Helper to make it easier to read one bit values as booleans
     * Use like: bool value = BitFlag(bsc);
     */
    struct BitFlag
    {
        /**
         * Reads one bit from the BitScatterCursor
         * @param c Cursor to read from
         */
        explicit BitFlag(BitScatterCursor &c)
            : m_flag(c.getNextBit() == 1)
        {}

        operator bool() const {
            return m_flag;
        }
    private:
        const bool m_flag;
    };


} // namespace abr

#endif // BIT_SCATTER_CURSOR_H_
