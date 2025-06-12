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

/**
*******************************************************************************
 * This file contains the class declarations for a cursor class which can be
 * used to describe and access a series of discontiguous memory regions.  This
 * class overlaps what's available in the BitFields class, but it offers a
 * simplification which is desireable for engines that have no need beyond
 * byte-aligned accesses.
 *
 * @file ScatterCursor.h
 * @date February 10, 2013
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef SCATTER_CURSOR_H_
#define SCATTER_CURSOR_H_

#include "PortableObjects.h"
#include "ABR.h"

namespace abr {

struct ScatterListEntry {
    /**
     * Empty constructor
     */
    ScatterListEntry() : m_basePointer(NULL), m_length(0) {}

    /**
     * Constructor to populate member variables.
     */
    ScatterListEntry(const uint8_t* buffer, uint64_t length)
        : m_basePointer(buffer)
        , m_length(length) {}

    const uint8_t*  m_basePointer;
    uint64_t  m_length;
};


typedef porting::vector<ScatterListEntry> ScatterList;


inline bool operator== (const ScatterListEntry &lhs,
                        const ScatterListEntry &rhs)
{
    return ((lhs.m_basePointer == rhs.m_basePointer) &&
            (lhs.m_length == rhs.m_length));
}


/**
 * Cursor class used to iterate and traverse a block of [potentially]
 * non-contiguous data blocks (each described by base and length).
 */
class ScatterCursor {
public:

    /**
    * Creates a ScatterCursor from a Circular-buffer entry
    * @param entry Circular-buffer entry to base the cursor on
    * @returns ScatterCursor referencing memory in Circular-buffer
    */
    static ScatterCursor makeCursor(const ABR_CIRCULAR_BUFFER_ENTRY& entry);
    /**
    * Creates a ScatterCursor from an array
    * @param buffer Block of memory to access via a cursor
    * @param length Length of memory block
    * @returns ScatterCursor referencing memory in array
    */
    static ScatterCursor makeCursor(const char* const buffer, size_t length);
    /**
    * Creates a ScatterCursor from an array
    * @param buffer Block of memory to access via a cursor
    * @param length Length of memory block
    * @returns ScatterCursor referencing memory in array
    */
    static ScatterCursor makeCursor(const unsigned char* const buffer, size_t length);


    /** Constructor to create an empty cursor */
    ScatterCursor();

    /** Constructor to create a cursor that describes a subset of the memory
     * space described by scatterlist
     *
     * @param const reference to the original ScatterCursor
     * @param length of the new cursor (must be less than remaining bytes in
     *        original)
     */
    ScatterCursor(const ScatterCursor &original, uint64_t length);

    /** Vanilla copy constructor
     *
     * @param original
     */
    ScatterCursor(const ScatterCursor &original);

    /** Method to add a contiguous buffer block (not necessarily a continuum of
     * memory) to this fragment
     *
     * @param[in] a ScatterListEntry describing one contiguous block of memory
     */
    void addBuffer(ScatterListEntry scatterListEntry) {
        /* If m_length is not zero than this ScatterCursor has already been
         * activated.
         */
        if(!m_scatterList) {
            /* the default constructor does not initialise the scatter-list
             * this avoids allocating memory for empty cursors but we need
             * to initialise the scatter-list here before we can add the buffer
             */
            m_scatterList.reset(new ScatterList);
        }
        m_scatterList->push_back(scatterListEntry);
        m_currentSLEntry = 0;
        activate();

    }

    /** Method to add a contiguous buffer block to this fragment
     *
     * @param[in] const buffer pointer to a uint8_t buffer
     * @param[in] length length of buffer
     */
    void addBuffer(const uint8_t * buffer, uint64_t length) {
        addBuffer(ScatterListEntry(buffer, length));
    }

    /** Method copy the contiguous buffer block information from one
     * ScatterCursor to the end of another/blank ScatterCursor
     *
     * @warning Must call activate() before these buffers are usable!
     *
     * @param[in] source cursor
     * @param[in] length of cursor contents to add
     */
    void addBuffers(const ScatterCursor &srcCursor, uint64_t length);

    /** Enable this cursor for operation */
    void activate();

    /** @return true if this cursor is useable. */
    bool isActive() const { return (m_length == 0)? false:true; }

    /** Clear this cursor to an un-initialized/empty state */
    void clear();

    /** Reset this cursor to it's original initialized state */
    void reset();

    /** Strip bytes from the lsB of the data space described by the cursor
     *
     * @return reference to this cursor.
     */
    ScatterCursor &lstrip(uint64_t lStripLen=0) {
        /* Can't strip what isn't there - check requested strip against current
         * length
         */
        if (m_length >= lStripLen) {
            // If stripLen is 0 than we're resetting to the current m_offsetIdx
            if (0 == lStripLen) {
                lStripLen = m_offsetIdx;
            }

            /* If stripLen is greater than the current m_offsetIdx than we need
             * to move the current m_offsetIdx to the new position and *then*
             * strip the stuff that's below the m_offsetIdx
             */
            if (lStripLen > m_offsetIdx) {
                move(lStripLen - m_offsetIdx);
            }

            /* Shorten the box length to account for the stripped data */
            m_length -= lStripLen;
            /* Adjust the offsetIdx to account for the stripped data */
            m_offsetIdx -= lStripLen;
        }
        return *this;
    }

    /** Strip bytes from the msB of the data space described by the cursor
     *
     * @return reference to this cursor.
     */
    ScatterCursor &rstrip(uint64_t rStripLen=0) {
        /* Can't strip more data than what's described by this cursor - sanity
         * check this request
         */
        if (m_length >= rStripLen) {
            /* Check if we need to move the current offset backwards */
            uint64_t remBytes = (m_length - m_offsetIdx);
            if (rStripLen > remBytes) {
                move(-((int32_t)(rStripLen - remBytes)));
            }

            /* trim the length as per the request */
            m_length -= rStripLen;
        }
        return *this;
    }

    /** @return the current entry iterator of the cursor. */
    int getCurrentEntry() const {
        return m_currentSLEntry;
    }

    /** @return the current byte-index of the cursor. */
    uint64_t getIndex() const { return m_offsetIdx; }

    /** @return the length of the cursor. */
    uint64_t getLength() const { return m_length; }

    /** @return bytes before current cursor position */
    uint64_t getProcessedBytes() const { return m_offsetIdx; }

    /** @Return remaining bytes in this cursor */
    uint64_t getRemainingBytes() const { return (m_length - m_offsetIdx); }

    /**
     * Reads bytes into a vector
     * @param bytesRequested Number of bytes to read
     * @param buffer Vector to append bytes to
     * @returns true if all requested bytes were provided
     */
    bool getBytesAsVector(porting::vector<uint8_t>& buffer, uint64_t bytesRequested) {
        return getBytesAsVector<uint8_t, porting::vector<uint8_t> >(bytesRequested, buffer);
    }
    /**
     * Reads all remaining bytes into a vector
     * @param buffer Vector to append bytes to
     * @returns true if all requested bytes were provided
     */
    bool getBytesAsVector(porting::vector<uint8_t>& buffer) {
        return getBytesAsVector<uint8_t, porting::vector<uint8_t> >(getRemainingBytes(), buffer);
    }

    /**
     * Reads bytes into a vector
     * @param bytesRequested Number of bytes to read
     * @param buffer Vector to append bytes to
     * @returns true if all requested bytes were provided
     */
    bool getBytesAsVector(porting::vector<char>& buffer, uint64_t bytesRequested) {
        return getBytesAsVector<char, porting::vector<char> >(bytesRequested, buffer);
    }
    /**
     * Reads all remaining bytes into a vector
     * @param buffer Vector to append bytes to
     * @returns true if all requested bytes were provided
     */
    bool getBytesAsVector(porting::vector<char>& buffer) {
        return getBytesAsVector<char, porting::vector<char> >(getRemainingBytes(), buffer);
    }

    /**
     * Reads bytes into a string
     * @param bytesRequested Number of bytes to read
     * @returns string with as many of the requested bytes as possible
     */
    porting::string getBytesAsString(uint64_t bytesRequested) {
        porting::string str;
        getBytesAsVector<char, porting::string>(bytesRequested, str);
        return str;
    }
    /**
     * Reads all remaining bytes into a string
     * @returns string with as many of the requested bytes as possible
     */
    porting::string getBytesAsString() {
        return getBytesAsString(getRemainingBytes());
    }

    /** Move the cursor a specified number of bytes - forward or backwards
     *
     * @param numBytes number of bytes to move through the bufferAccessor
     * @return bool indicating whether cursor is at the beginning/end
     */
    bool move(int64_t bytes);

    /** Explicit specialization of standard integer types.  This eliminates the
     * need for checking for valid types inside the template.
     */
    uint8_t  get8(int  len=sizeof(int8_t))  { uint8_t  val = 0; getIntType(val, len); return val; }
    uint16_t get16(int len=sizeof(int16_t)) { uint16_t val = 0; getIntType(val, len); return val; }
    uint32_t get32(int len=sizeof(int32_t)) { uint32_t val = 0; getIntType(val, len); return val; }
    uint64_t get64(int len=sizeof(int64_t)) { uint64_t val = 0; getIntType(val, len); return val; }

    /** Construct a ScatterListEntry (data pointer and size) for the underlying
     * data in this cursor.  Caller requests n bytes, method returns a
     * ScatterListEntry for n bytes or the remaining bytes in the current
     * continuous memory region in the scatter list, whichever is smaller.
     * Caller needs to check that the number of bytes returned equals the number
     * of bytes requested, and call again if we hit a discontinuity
     *
     * @param bytesRequested
     * @return A const ScatterListEntry with the requested data
     */
    const ScatterListEntry getContiguousBlock(uint64_t bytesRequested=0) const;

    /** Increment a cursor by a specified offset
     *
     * @param offset
     * @return
     */
    ScatterCursor operator+(uint64_t offst) const {
        ScatterCursor s(*this);
        s.move(offst);
        return s;
    }

    /** Increment a cursor by a specified offset
     *
     * @param offset
     * @return
     */
    ScatterCursor &operator+=(uint64_t offst) {
        this->move(offst);
        return *this;
    }

    /** Pointer arithmetic.  subtract a specified offset to a cursor
     *
     * @param offset
     * @return
     */
    ScatterCursor operator-(std::ptrdiff_t offst) const {
        ScatterCursor s(*this);
        s.move(-offst);
        return s;
    }

    /** Assignment operator
     *
     * @param original
     * @return
     */
    ScatterCursor &operator= (const ScatterCursor &original) {
        if (this != &original) {
            m_length = original.m_length;
            m_offsetIdx = original.m_offsetIdx;
            m_entryIdx = original.m_entryIdx;
            m_scatterList = original.m_scatterList;
            m_currentSLEntry = original.m_currentSLEntry;
        }

        return *this;
    }

    /** Return the address in memory of the current ScatterCursor index */
    const uint8_t* const getCurrentAddress() const {
        const ScatterListEntry entry = getContiguousBlock();
        return entry.m_basePointer;
    }

    uint64_t getOffsetOf(ScatterCursor sc);

protected:

    /** putIntType - returns data from the scatter-list buffers and populates a
     * standard int-type reference variable/register.
     */
    template <typename T>
    void putIntType(T val, int len=sizeof(T)) {
        /* Defensive code - protect entry against bogus underlying conditions.
         * In an ideal world these aren't required...
         */
        if(m_scatterList) {
            const ScatterList::iterator slIter = toIter(m_currentSLEntry);
            if ((m_offsetIdx < m_length) &&
                (slIter != m_scatterList->end()) &&
                (m_entryIdx < slIter->m_length)) {
                    int64_t bytesToCopy    = sizeof(T);
                    int64_t bytesRemaining = (m_length - m_offsetIdx);

                    if (bytesRemaining < bytesToCopy) {
                        bytesToCopy = bytesRemaining;
                    }

                    ScatterList::iterator currSLEntry = slIter;
                    uint8_t *currSLAddr = const_cast<uint8_t *>(currSLEntry->m_basePointer);
                    uint8_t *endSLAddr = (currSLAddr + currSLEntry->m_length);
                    currSLAddr += m_entryIdx;

                    do {
                        --bytesToCopy;
                        *currSLAddr = static_cast<uint8_t>((val>>(8*bytesToCopy)) & 0xFF);
                        ++currSLAddr;
                        if (currSLAddr == endSLAddr) {
                            ++currSLEntry;
                            if (currSLEntry == m_scatterList->end()) {
                                /* Defensive code - after writing to the last byte in
                                 * the last ScatterListEntry we will trip over to
                                 * m_segmentList->end().  To make sure we don't try to
                                 * reference end() we'll just break from the loop.
                                 */
                                break;
                            }

                            currSLAddr = const_cast<uint8_t *>(currSLEntry->m_basePointer);
                            endSLAddr = (currSLAddr + currSLEntry->m_length);
                        }
                    } while (bytesToCopy > 0);

                    move(len);
            }
        }
    }

private:

    // Horrible helper, as iterators cant be trusted when parsing progressively
    ScatterList::iterator toIter(const int offset) const;

    /** Length of the block being described by this cursor - NOTE that this
     * could (will likely be) a subset of the entire data space available in the
     * totality of the m_scatterList space
     */
    uint64_t      m_length;

    /** Offset into this cursor's space.  NOTE that this roots the cursor to
     * floating window inside the totality of the m_scatterList space.
     */
    uint64_t      m_offsetIdx;

    /** vector index for the current "cursor" entry.  This index is rooted in
     * the currently selected ScatterListEntry such that
     * m_currentSLEntry->m_basePointer[m_entryIdx] is the *next* byte to be
     * read.
     */
    uint32_t      m_entryIdx;

    /** A shared_ptr to the ScatterList containing ptr+length describing all
     * contiguous memory blocks associated with this cursor.
     */
    porting::shared_ptr<ScatterList> m_scatterList;

    /** ScatterList iterator used by this cursor.  We will iterate
     * forward/backward through the ScatterListEntries as needed.  This class
     * takes advantage of the fact that each cursor describes a subset of the
     * totality of the m_scatterList space.
     */
    int m_currentSLEntry;

    /** getIntType - returns data from the scatter-list buffers and populates a
     * standard int-type reference variable/register.
     */
    template <typename T>
    void getIntType(T &val, int len) {
        /* Defensive code - protect entry against bogus entry conditions.  In an
         * ideal world these aren't required...
         */
        if(m_scatterList) {
            const ScatterList::iterator slIter = toIter(m_currentSLEntry);
            if ((m_offsetIdx < m_length) &&
                (slIter != m_scatterList->end()) &&
                (m_entryIdx < slIter->m_length)) {
                    int64_t bytesToCopy    = sizeof(T);
                    int64_t bytesRemaining = (m_length - m_offsetIdx);
                    int32_t overBytes = 0;

                    if (bytesRemaining < bytesToCopy) {
                        overBytes = static_cast<uint32_t>(bytesToCopy - bytesRemaining);
                        bytesToCopy = bytesRemaining;
                    }

                    ScatterList::iterator currSLEntry = slIter;
                    const uint8_t *currSLAddr = currSLEntry->m_basePointer;
                    const uint8_t *endSLAddr = (currSLAddr + currSLEntry->m_length);
                    currSLAddr += m_entryIdx;

                    val = static_cast<T>(0);
                    do {
                        --bytesToCopy;
                        val = static_cast<T>(val << 8);
                        val = static_cast<T>(val | *currSLAddr);
                        ++currSLAddr;
                        if (currSLAddr == endSLAddr) {
                            ++currSLEntry;
                            if (currSLEntry == m_scatterList->end()) {
                                /* Defensive code - after reading from the last byte in
                                 * the last ScatterListEntry we will trip over to
                                 * m_segmentList->end().  To make sure we don't try to
                                 * reference end() we'll just break from the loop.
                                 */
                                break;

                            }

                            currSLAddr = currSLEntry->m_basePointer;
                            endSLAddr  = currSLAddr + currSLEntry->m_length;
                        }
                    } while (bytesToCopy > 0);

                    /* Justify requested bytes in expected/correct - pad with 0 */
                    val = static_cast<T>(val << (8 * overBytes));

                    move(len);
            }
        }
    }

    /**
     * Reads bytes into a Container
     * @param bytesRequested Number of bytes to read
     * @param buffer Container to append bytes to
     * @returns true if all requested bytes were provided
     */
    template<typename T, typename Container>
    bool getBytesAsVector(uint64_t bytesRequested, Container& buffer) {
        uint64_t bytesNeeded = bytesRequested;
        while(bytesNeeded > 0) {
            const ScatterListEntry entry = getContiguousBlock(bytesNeeded);
            if(entry.m_length == 0) {
                break;
            }
            buffer.insert(buffer.end(), reinterpret_cast<const T*>(entry.m_basePointer), reinterpret_cast<const T*>(entry.m_basePointer + entry.m_length));
            bytesNeeded -= entry.m_length;
            move(entry.m_length);
        }
        return (bytesNeeded == 0);
    }
};


inline bool operator== (const ScatterCursor &lhs,
                        const ScatterCursor &rhs)
{
    /* First order check - are the length's the same */
    if (lhs.getLength() == rhs.getLength()) {
        /* if lengths are the same and they are 0, than they are both inActive */
        if ((lhs.getLength() == 0) ||
            /* else make sure the rest of the guts are equal. */
            ((lhs.getCurrentEntry() == rhs.getCurrentEntry()) &&
             (lhs.getIndex() == rhs.getIndex()))) {
            return true;
        }
    }

    return false;
}

inline bool operator!= (const ScatterCursor &lhs,
                        const ScatterCursor &rhs)
{ return !(lhs == rhs); }

inline int64_t operator- (const ScatterCursor &lhs,
                          const ScatterCursor &rhs)
{ return lhs.getIndex() - rhs.getIndex(); }


class WrScatterCursor : public ScatterCursor {
public:

    WrScatterCursor()
        : ScatterCursor() {}

    WrScatterCursor(const ScatterCursor &original)
        : ScatterCursor(original) {}

    WrScatterCursor(const ScatterCursor &original, uint64_t length)
        : ScatterCursor(original, length) {}

    /** Explicit specialization of the specific types we need.
     *
     * NOTE - add different data-types if needed...
     */
    void put8(uint8_t val, int len=sizeof(int8_t)) { putIntType(val, len); }
    void put16(uint16_t val, int len=sizeof(int16_t)) { putIntType(val, len); }
    void put32(uint32_t val, int len=sizeof(int32_t)) { putIntType(val, len); }
    void put64(uint64_t val, int len=sizeof(int64_t)) { putIntType(val, len); }

    /** Pointer arithmetic.  Add a specified offset to a cursor
     *
     * @param offset
     * @return
     */
    WrScatterCursor operator+(uint64_t offst) const {
        WrScatterCursor s(*this);
        s.move(offst);
        return s;
    }

    /** Pointer arithmetic.  subtract a specified offset to a cursor
     *
     * @param offset
     * @return
     */
    WrScatterCursor operator-(std::ptrdiff_t offst) const {
        WrScatterCursor s(*this);
        s.move(-offst);
        return s;
    }

private:
};

}  // namespace abr

/* SCATTER_CURSOR_H_ */
#endif

