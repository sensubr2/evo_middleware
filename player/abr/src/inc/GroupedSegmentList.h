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
#ifndef GROUPEDSEGMENTLIST_H
#define GROUPEDSEGMENTLIST_H

#include "PCR.h"
#include "PortableObjects.h"

namespace abr {

/**
 * A concrete base class for any type of grouped segment list.
 * This can be associated with a chunk.
 */
class GroupedSegmentListBase {
public:
    /**
     * A virtual destructor.
     */
    virtual ~GroupedSegmentListBase() {}
};

/**
 * Provides a list of segments grouped by GOPs.
 */
template<typename SegmentType>
class GroupedSegmentList : public GroupedSegmentListBase, public Allocatable {
  friend class GroupedSegmentListTest;
public:
    /** A forward declaration of an iterator for this GOP list. */
    class iterator;
    /** They are magically the same! :). */
    typedef iterator const_iterator;
    /** A forward declaration of a reverse iterator for this GOP list. */
    class reverse_iterator;

    /** The container type used to store segments for a GOP. */
    typedef porting::list<SegmentType> SegmentListType;
    /** The container type used to store the list of GOPs. */
    typedef porting::vector<SegmentListType> GopListType;

    /**
     * Returns an iterator referencing the first segment of the GOP list.
     * @return An iterator referencing the first segment of the GOP list.
     */
    iterator begin();

    /**
     * Returns a const iterator referencing the first segment of the GOP list.
     * @return A const iterator referencing the first segment of the GOP list.
     */
    const_iterator begin() const;

    /**
     * Returns an iterator referencing the end of the GOP list.
     * @return An iterator referencing the end of the GOP list.
     */
    iterator end();

    /**
     * Returns a const iterator referencing the end of the GOP list.
     * @return A const iterator referencing the end of the GOP list.
     */
    const_iterator end() const;

    /**
     * Returns a reverse iterator referencing the reverse begin of the GOP list.
     * @return A reverse iterator referencing the reverse begin of the GOP list.
     */
    reverse_iterator rbegin();

    /**
     * Returns a reverse iterator referencing the reverse end of the GOP list.
     * @return A reverse iterator referencing the reverse end of the GOP list.
     */
    reverse_iterator rend();

    /**
     * Remove the segment at the head of the list.
     */
    void pop_front();

    /**
     * Push a segment onto the front group in the grouped segment list.
     * @param segment The segment to add to the front of the grouped segment list.
     */
    void push_front(const SegmentType &segment);

    /**
     * Push a new segment onto the back of the grouped segment list.
     * @param segment A segment to add to the back of the grouped segment list.
     */
    void push_back(const SegmentType &segment);

    /**
     * Return true if the grouped segment list is empty.
     * @return True if the segment list is empty.
     */
    bool empty() const;

    /**
     * Remove all segments from the list.
     */
    void clear();

    /**
     * Return the element at the front of the segment list.
     * @return A const reference to the first segment in the list.
     */
    const SegmentType &front() const;

    /**
     * Return the element at the front of the segment list.
     * @return A reference to the first segment in the list.
     */
    SegmentType &front();

    /**
     * Return the element at the back of the segment list.
     * @return A const reference to the last segment in the list.
     */
    const SegmentType &back() const;

    /**
     * Return the element at the back of the segment list.
     * @return A reference to the last segment in the list.
     */
    SegmentType &back();

    /**
     * Insert a segment at the given point in the list.
     * @param beforeThis An iterator to the element to insert the segment before.
     * @param segmentType The segment to insert before the iterator.
     */
    void insert(iterator beforeThis, const SegmentType &segmentType);

    /**
     * Move the elements in the provided list and append them to this list.
     * @param other The list to append to this segment list.
     */
    void moveAndAppend(GroupedSegmentList &other);

    /**
     * Return the segments that make up the first GOP.
     * @return The segments that make the first GOP
     */
    SegmentListType& frontGop();
    /** 
     * Discard the segments that make up the first GOP.
     * @param keepEndMarkers When true, discards everything from the first GOP
     *                       except the END_OF_CHUNK and END_OF_STREAM markers.
     * @return True if the list structure was modified.
     */
    bool discardGop(const bool keepEndMarkers);

    /**
     * Discard content up to a given PCR.
     * Only the content in a single GOP is discarded.  End markers
     * are not discarded. Discarding occurs in complete GOP's only.
     * @param discardPoint The PCR to discard up to.
     * @return True if some content was discarded.
     */
    bool discardExpiredContent(const iso13818_1::PCR &discardPoint);

    /**
     * label the first and last segments in the list by setting a bit the m_chunkPosition flag
     */
    void labelBoundingSegments();

    /**
     * label given segment setting a bits in the m_chunkPosition flag specified by positionFlags;
     */
    void labelSegment(SegmentType& segment, unsigned int positionFlags);

private:
    /** The list of GOPs contained in this list. */
    GopListType m_gopList;
};

/**
 * The iterator class for the grouped segment list.
 */
template<typename SegmentType>
class GroupedSegmentList<SegmentType>::iterator {
public:
    /**
     * A default constructor.
     */
    iterator();

    /**
     * Copy constructor.
     * @param i The iterator to copy.
     */
    iterator(const iterator &i);

    /**
     * Constructor taking the owning list, and the initial gop and segment point.
     * @param owner The list that this iterator belongs to.
     * @param gopIterator The gop that the iterator is pointing to.
     * @param segmentIterator The segment that the iterator is pointing to.
     */
    iterator(
        GroupedSegmentList<SegmentType> &owner,
        typename GroupedSegmentList<SegmentType>::GopListType::iterator gopIterator,
        typename GroupedSegmentList<SegmentType>::SegmentListType::iterator segmentIterator);

    /**
     * Allows navigating grouped segment list by individual segment.
     */
    struct TypeTraverseBySegment {
        /**
         * Constructor that takes an iterator to operate upon.
         * @param owner The owning iterator that will be modified.
         */
        explicit TypeTraverseBySegment(iterator &owner);
        /**
         * Move the iterator to the next segment.
         * @return The iterator.
         */
        iterator &operator++();
        /**
         * Move the iterator to the previous segment.
         * @return The iterator.
         */
        iterator &operator--();
        
        /**
         * Overwrite with another traversal.
         */
        TypeTraverseBySegment &operator=(const TypeTraverseBySegment &);
    private:
        /**
         * Private copy constructor.
         */
        TypeTraverseBySegment(const TypeTraverseBySegment &);

        /// The iterator that is being modified by this traversal.
        iterator &m_owner;

    } BySegment;

    /**
     * Allows navigating grouped segment list on GOP boundaries.
     */
    struct TypeTraverseByGop {
        /**
         * Constructor that takes an iterator to operate upon.
         * @param owner The owning iterator that will be modified.
         */
        explicit TypeTraverseByGop(iterator &owner);

        /**
         * Move the iterator to the next GOP.
         * @return The iterator.
         */
        iterator &operator++();
        
        /**
         * Overwrite with another traversal.
         */
        TypeTraverseByGop &operator=(const TypeTraverseByGop &);
    private:
        /**
         * Private copy constructor.
         */
        TypeTraverseByGop(const TypeTraverseByGop &);

        /// The iterator that is being modified by this traversal.
        iterator &m_owner;
    } ByGop;

    /**
     * Allows navigating grouped segment list on chunk boundaries.
     */
    struct TypeTraverseByChunk {
        /**
         * Constructor that takes an iterator to operate upon.
         * @param owner The owning iterator that will be modified.
         */
        explicit TypeTraverseByChunk(iterator &owner);

        /**
         * Move the iterator to the next chunk.
         * @return The iterator.
         */
        iterator &operator++();

        /**
         * Overwrite with another traversal.
         */
        TypeTraverseByChunk &operator=(const TypeTraverseByChunk &);
    private:
        /**
         * Private copy constructor.
         */
        TypeTraverseByChunk(const TypeTraverseByChunk &);

        /// The iterator that is being modified by this traversal.
        iterator &m_owner;
    } ByChunk;

    /**
     * Dereference the iterator.
     * @return A non-const reference to the segment being iterated over.
     */
    SegmentType &operator*();

    /**
     * Dereference the iterator.
     * @return A const reference to the segment being iterated over.
     */
    const SegmentType &operator*() const;

    /**
     * Dereference the iterator.
     * @return A pointer to the non-const segment being iterated over.
     */
    SegmentType *operator->();

    /**
     * Dereference the iterator.
     * @return A pointer to the const segment being iterated over.
     */
    const SegmentType *operator->() const;

    /**
     * A delegate implementation of the list insert method.
     * Behaves as std::list insert would, if operated on from the list (rather 
     * than the iterator).
     *
     * Calls to the list insert method are delegated to here, else we must
     * provide a template friend association between the iterator and its owner
     * list, in order for it to interrogate the underlying iterator position.
     *
     * @param segment The segment to insert before this iterator position.
     */
    void insertBefore(const SegmentType &segment);

    /**
     * Equality operator.
     * I know these shouldn't be members, but MSVC sucks.
     * @param other The iterator to compare this instance to.
     */
    bool operator==(const iterator &other) const;

    /**
     * Inequality operator.
     * I know these shouldn't be members, but MSVC sucks.
     * @param other The iterator to compare this instance to.
     */
    bool operator!=(const iterator &other) const;

    /**
     * Equivilent to BySegment++.
     * @return Reference to *this.
     */
    iterator &operator++();

    /**
     * Equivilent to BySegment--.
     * @return Reference to *this.
     */
    iterator &operator--();

private:
    /** The owning grouped segment list. */
    GroupedSegmentList<SegmentType> *m_owner;
    /** The iterator within the gop list. */
    typename GroupedSegmentList<SegmentType>::GopListType::iterator m_gopIterator;
    /** The iterator within the segment list of the current gop. */
    typename GroupedSegmentList<SegmentType>::SegmentListType::iterator m_segmentIterator;
};

/**
 * The iterator class for the grouped segment list.
 */
template<typename SegmentType>
class GroupedSegmentList<SegmentType>::reverse_iterator {
public:
    /**
     * Constructor taking the owning list, and the initial gop and segment point.
     * @param owner The list that this iterator belongs to.
     * @param gopIterator The gop that the iterator is pointing to.
     * @param segmentIterator The segment that the iterator is pointing to.
     */
    reverse_iterator(
        GroupedSegmentList<SegmentType> &owner,
        typename GroupedSegmentList<SegmentType>::GopListType::reverse_iterator gopIterator,
        typename GroupedSegmentList<SegmentType>::SegmentListType::reverse_iterator segmentIterator);

    /**
     * Copy constructor.
     * @param i The iterator to copy.
     */
    reverse_iterator(const iterator &i);

    /**
     * Dereference the iterator.
     * @return A non-const reference to the segment being iterated over.
     */
    SegmentType &operator*();

    /**
     * Dereference the iterator.
     * @return A const reference to the segment being iterated over.
     */
    const SegmentType &operator*() const;

    /**
     * Dereference the iterator.
     * @return A pointer to the non-const segment being iterated over.
     */
    SegmentType *operator->();

    /**
     * Dereference the iterator.
     * @return A pointer to the const segment being iterated over.
     */
    const SegmentType *operator->() const;

    /**
     * Equality operator.
     * I know these shouldn't be members, but MSVC sucks.
     * @param other The iterator to compare this instance to.
     * @return True if this is the same as other.
     */
    bool operator==(const reverse_iterator &other) const;

    /**
     * Inequality operator.
     * I know these shouldn't be members, but MSVC sucks.
     * @param other The iterator to compare this instance to.
     * @return True if this is not the same as other.
     */
    bool operator!=(const reverse_iterator &other) const;

    /**
     * You may go forward and forward only, but in reverse.
     * @return Reference to *this.
     */
    reverse_iterator &operator++();

private:
    /** The owning grouped segment list. */
    GroupedSegmentList<SegmentType> *m_owner;
    /** The iterator within the gop list. */
    typename GroupedSegmentList<SegmentType>::GopListType::reverse_iterator m_gopIterator;
    /** The iterator within the segment list of the current gop. */
    typename GroupedSegmentList<SegmentType>::SegmentListType::reverse_iterator m_segmentIterator;
};

} // namespace abr

#include "GroupedSegmentListInline.h"

#endif
