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
 * used to describe and access a series of discontiguous memory regiouns.  This
 * class overlaps what's available in the BitFields class, but it offers a
 * simplification which is desireable for engines that have no need beyond
 * byte-aligned accesses.
 *
 * @file ScatterCursor.h
 * @date February 10, 2013
 * @author Eric Cunningham (ercunnin@cisco.com)
 *
 * $Id: $
 *
********************************************************************************
 */

#ifndef SCATTER_CURSOR_H_
#define SCATTER_CURSOR_H_

#include "PortableObjects.h"
#include "VectorMap.h"


namespace legacy_iso14496_12 {

using namespace legacy_abr;

class IsoBmffBox;

struct ScatterListEntry {
    /**
     * Empty constructor
     */
    ScatterListEntry() : m_basePointer(NULL), m_length(0) {}

    /**
     * Constructor to populate member variables.
     */
    ScatterListEntry(uint8_t* buffer, uint64_t length)
        : m_basePointer(buffer)
        , m_length(length) {}

    uint8_t*  m_basePointer;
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
     * Constructor to create a cursor that describes the entire memory space
     * described by spScatterList
     * @param shared_ptr to a ScatterList.
     */
    ScatterCursor(ScatterList &scatterList);

    /**
     * Constructor to create a cursor that describes a subset of the memory
     * space described by scatterlist
     * @param original
     */
    ScatterCursor(const ScatterCursor &original, uint64_t length);

    /**
     * Vanilla copy constructor
     * @param original
     */
    ScatterCursor(const ScatterCursor &original);

    /*** @return true if this cursor is initialized. */
    bool isSetup() const { return (m_length == 0)? false:true; }


    /*** @return true if this cursor is at the end. */
    bool atEnd() const { return (m_offsetIdx >= m_length); }


    /*** @return the current entry iterator of the cursor. */
    ScatterList::iterator getCurrentEntry() const {
        return (const ScatterList::iterator) m_currentSLEntry;
    }

    /*** @return the current byte-index of the cursor. */
    uint64_t getIndex() const { return m_offsetIdx; }

    /*** @return the length of the cursor. */
    uint64_t getLength() const { return m_length; }

    /*** @Return remaining bytes in this cursor */
    uint64_t getRemainingBytes() { return m_length - m_offsetIdx; }

    /**
     * Move the cursor a specified number of bytes - forward or backwards
     * @param numBytes number of bytes to move through the bufferAccessor
     * @return bool indicating whether move was sucessful.  False if we try
     * to move out of bounds
     */
    bool move(int64_t bytes);

    /**
     * Explicit specialization of standard integer types.  This eliminates the
     * need for checking for valid types inside the template.
     */
    uint8_t  get8(int  len=sizeof(int8_t))  { uint8_t  val = 0; getIntType(val, len); return val; }
    uint16_t get16(int len=sizeof(int16_t)) { uint16_t val = 0; getIntType(val, len); return val; }
    uint32_t get32(int len=sizeof(int32_t)) { uint32_t val = 0; getIntType(val, len); return val; }
    uint64_t get64(int len=sizeof(int64_t)) { uint64_t val = 0; getIntType(val, len); return val; }

    /**
     * Pointer arithmetic.  Add a specified offset to a cursor
     * @param offset
     * @return
     */
    ScatterCursor operator+(uint64_t offst) const {
        ScatterCursor s(*this);
        s.move(offst);
        return s;
    }

    /**
     * Pointer arithmetic.  subtract a specified offset to a cursor
     * @param offset
     * @return
     */
    ScatterCursor operator-(std::ptrdiff_t offst) const {
        ScatterCursor s(*this);
        s.move(-offst);
        return s;
    }

    /**
     * Assignment operator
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

protected:

    /**
     * putIntType - returns data from the scatter-list buffers and populates a
     * standard int-type reference variable/register.
     * @return
     */
    template <typename T>
    void putIntType(T val, int len=sizeof(T)) {
        /* Defensive code - protect entry against bogus underlying conditions.
         * In an ideal world these aren't required...
         */
        if ((m_offsetIdx < m_length) &&
            (m_currentSLEntry != m_scatterList.end()) &&
            (m_entryIdx < m_currentSLEntry->m_length)) {
            int64_t bytesToCopy    = sizeof(T);
            int64_t bytesRemaining = (m_length - m_offsetIdx);

            if (bytesRemaining < bytesToCopy) {
                bytesToCopy = bytesRemaining;
            }

            ScatterList::iterator currSLEntry(m_currentSLEntry);
            uint8_t *currSLAddr = currSLEntry->m_basePointer;
            uint8_t *endSLAddr = (currSLAddr + currSLEntry->m_length);
            currSLAddr += m_entryIdx;

            do {
                --bytesToCopy;
                *currSLAddr = static_cast<uint8_t>((val>>(8*bytesToCopy)) & 0xFF);
                ++currSLAddr;
                if (currSLAddr == endSLAddr) {
                    ++currSLEntry;
                    if (currSLEntry == m_scatterList.end()) {
                        /* Defensive code - after writing to the last byte in
                         * the last ScatterListEntry we will trip over to
                         * m_segmentList->end().  To make sure we don't try to
                         * reference end() we'll just break from the loop.
                         */
                        break;
                    }

                    currSLAddr = currSLEntry->m_basePointer;
                    endSLAddr = (currSLAddr + currSLEntry->m_length);
                }
            } while (bytesToCopy > 0);

            move(len);
        }
    }

private:
    /**
     * Length of the block being described by this cursor - NOTE that this
     * could (will likely be) a subset of the entire data space available in the
     * totality of the m_scatterList space
     */
    uint64_t      m_length;

    /**
     * Offset into this cursor's space.  NOTE that this roots the cursor to
     * floating window inside the totality of the m_scatterList space.
     */
    uint64_t      m_offsetIdx;

    /**
     * vector index for the current "cursor" entry.  This index is rooted in the
     * currently selected ScatterListEntry such that
     * m_currentSLEntry->m_basePointer[m_entryIdx] is the *next* byte to be read.
     */
    uint32_t      m_entryIdx;

    /**
     * A reference to the root ScatterList that describes the totality of the
     * meta-contiguous data space.
     */
    ScatterList &m_scatterList;

    /**
     * ScatterList iterator used by this cursor.  We will iterate
     * forward/backward through the ScatterListEntries as needed.  This class
     * takes advantage of the fact that each cursor describes a subset of the
     * totality of the m_scatterList space.
     */
    ScatterList::iterator  m_currentSLEntry;


    /**
     * getIntType - returns data from the scatter-list buffers and populates a
     * standard int-type reference variable/register.
     * @return
     */
    template <typename T>
    void getIntType(T &val, int len) {
        /* Defensive code - protect entry against bogus entry conditions.  In an
         * ideal world these aren't required...
         */
        if ((m_offsetIdx < m_length) &&
            (m_currentSLEntry != m_scatterList.end()) &&
            (m_entryIdx < m_currentSLEntry->m_length)) {
            int64_t bytesToCopy    = sizeof(T);
            int64_t bytesRemaining = (m_length - m_offsetIdx);

            if (bytesRemaining < bytesToCopy) {
                bytesToCopy = bytesRemaining;
            }

            ScatterList::iterator currSLEntry(m_currentSLEntry);
            uint8_t *currSLAddr = currSLEntry->m_basePointer;
            uint8_t *endSLAddr = (currSLAddr + currSLEntry->m_length);
            currSLAddr += m_entryIdx;

            val = 0;
            do {
                --bytesToCopy;
                val <<= 8;
                val |= *currSLAddr;
                ++currSLAddr;
                if (currSLAddr == endSLAddr) {
                    ++currSLEntry;
                    if (currSLEntry == m_scatterList.end()) {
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

            move(len);
        }
    }
};


inline bool operator== (const ScatterCursor &lhs,
                        const ScatterCursor &rhs)
{
    if((lhs.getCurrentEntry() == rhs.getCurrentEntry()) &&
       (lhs.getIndex() == rhs.getIndex()) &&
       (lhs.getLength() == rhs.getLength())) {
        return true;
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

    WrScatterCursor(ScatterList &scatterList)
        : ScatterCursor(scatterList) {}

    WrScatterCursor(const ScatterCursor &original)
        : ScatterCursor(original) {}

    WrScatterCursor(const ScatterCursor &original, uint64_t length)
        : ScatterCursor(original, length) {}

    /**
     * Explicit specialization of the specific types we need.
     *
     * NOTE - add different data-types if needed...
     */
    void put8(uint8_t val, int len=sizeof(int8_t)) { putIntType(val, len); }
    void put16(uint16_t val, int len=sizeof(int16_t)) { putIntType(val, len); }
    void put32(uint32_t val, int len=sizeof(int32_t)) { putIntType(val, len); }
    void put64(uint64_t val, int len=sizeof(int64_t)) { putIntType(val, len); }

    /**
     * Pointer arithmetic.  Add a specified offset to a cursor
     * @param offset
     * @return
     */
    WrScatterCursor operator+(uint64_t offst) const {
        WrScatterCursor s(*this);
        s.move(offst);
        return s;
    }

    /**
     * Pointer arithmetic.  subtract a specified offset to a cursor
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

}  // namespace iso14496_12 



/* SCATTER_CURSOR_H_ */
#endif

