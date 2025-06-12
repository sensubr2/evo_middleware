/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef TSSEGMENTDISPATCHER_H
#define TSSEGMENTDISPATCHER_H

#include "AbrCommon.h"
#include "TsSegment.h"

namespace abr {
namespace deliverer {
namespace unpaced {

    class TsSegmentDispatcher
    {
    public:
        /// A typedef for the dispatch queue container.
        typedef porting::vector<TsSegment> DispatchQueueType;
        typedef DispatchQueueType::iterator iterator;

        /**
         * @param maxHandleDataDelivery Maximum size of a segment returned by getSegmentForDelivery
         */
        TsSegmentDispatcher(const unsigned long maxHandleDataDelivery);

        /**
         * @param s Adds a segment into the delivery queue, combining with existing segments if possible
         */
        void addSegment(const TsSegment &s);

        /**
         * @returns true if there are no segments in the queue
         */
        bool empty() const;

        /**
         * Empties the delivery queue
         */
        void clear();
        
        /**
         * @returns an iterator pointing to the start of the queue
         */
        iterator begin();
        /**
         * @returns an iterator pointing to the end of the queue
         */
        iterator end();

        /**
         * @param startPoint Starting point for iteration, modified to point to the next start point on return
         * @returns a segment from the queue, no bigger than the maxHandleDataDelivery value from the constructor
         */
        TsSegment getSegmentForDelivery(iterator& startPoint);
    private:
        ///Queue of segments awaiting delivery (this is to absorb bursts of data because of bad thread scheduling)
        DispatchQueueType m_dispatchQueue;
        ///Maximum size of data in bytes to be passed per handleData callback (ignored if zero) Note, this should have been rounded down to complete packets.
        const unsigned long m_maxSizePerCallback;
    };
    
} // namespace unpaced
} // namespace deliverer
} // namespace abr
#endif // TSSEGMENTDISPATCHER_H
