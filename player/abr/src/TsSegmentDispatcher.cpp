/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "TsSegmentDispatcher.h"
#include "Chunk.h"

namespace abr {
namespace deliverer {
namespace unpaced {

    TsSegmentDispatcher::TsSegmentDispatcher(const unsigned long maxHandleDataDelivery)
        : m_maxSizePerCallback(maxHandleDataDelivery)
    {}

    void TsSegmentDispatcher::addSegment(const TsSegment &s) {
        //if the queue is empty, simply put the new item inside
        if (m_dispatchQueue.empty()) {
            m_dispatchQueue.push_back(s);
        } else {
            TsSegment &previous = m_dispatchQueue.back();
            //if there is a previous item, see if the new segment is a continuation
            //in memory. If it is, adjust the previous item's length and "discard" this segment object
            //(its data will be delivered as part of the previous segment).
            if ((previous.type == s.type) && (previous.ts + previous.tsLength == s.ts)) {
                previous.tsLength += s.tsLength;
                // Combine the bit-flags in the current streamInfo with the previous streamInfo
                // combined segment has all flags set that were set in current and previous segment
                previous.m_streamInfo |= s.m_streamInfo;
            } else {
                //not a continuation, create new segment entry in dispatch queue.
                m_dispatchQueue.push_back(s);
            }
        }
    }

    bool TsSegmentDispatcher::empty() const {
        return m_dispatchQueue.empty();
    }
    
    void TsSegmentDispatcher::clear() {
        m_dispatchQueue.clear();
    }

    TsSegmentDispatcher::iterator TsSegmentDispatcher::begin() {
        return m_dispatchQueue.begin();
    }

    TsSegmentDispatcher::iterator TsSegmentDispatcher::end() {
        return m_dispatchQueue.end();
    }

    TsSegment TsSegmentDispatcher::getSegmentForDelivery(TsSegmentDispatcher::iterator &startPoint) {
        unsigned char * const NullTsSegment = NULL;
        TsSegment::Timestamp NullTimestamp(false, iso13818_1::PCR());
        TsSegment outputSegment(NullTsSegment, 0, NullTimestamp, false, false);

        DispatchQueueType::iterator segment = startPoint;
        if(segment != m_dispatchQueue.end()) {
            if (segment->type == TsSegment::NORMAL) {
                // normal segments can be split into multiple segments if they are larger than m_maxSizePerCallback
                if (segment->tsLength != 0 && segment->ts != NULL) {
                    // check segment length and merge
                    using abr::porting::min;
                    const unsigned long sizeToPass = m_maxSizePerCallback == 0 ? segment->tsLength : min<unsigned long>(m_maxSizePerCallback, segment->tsLength);
                    unsigned int nextStreamInfo = segment->m_streamInfo;
                    // If we are spliting the segments into separate callbacks we need to also adjust the streamInfo flags
                    // Most flags apply only to the first segment, end-of-chunk only applies to last segment
                    // The logic here continues to move the end-of-chunk flag into the next segment until we reach the final pass around this loop.
                    if (sizeToPass != segment->tsLength) {
                        // move end chunk from this part, leave it in next part
                        segment->m_streamInfo &= ~ABR_STREAM_INFO_AT_END_OF_CHUNK;
                        // remove start chunk and discontinuity from next part
                        nextStreamInfo &= ~ABR_STREAM_INFO_AT_START_OF_CHUNK;
                        nextStreamInfo &= ~ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY;
                        nextStreamInfo &= ~ABR_STREAM_INFO_INTERNAL_DISCONTINUITY;
                    }

                    // create segment for delivery
                    outputSegment = *segment;
                    outputSegment.tsLength = sizeToPass;
                    // update remaining segment
                    segment->tsLength -= sizeToPass;
                    segment->ts += sizeToPass;
                    segment->m_streamInfo = nextStreamInfo;
                }
                // if there is nothing left, move on to next segment
                if (segment->tsLength == 0 || segment->ts == NULL) {
                    ++segment;
                }
            } else {
                // Only normal segments can be split, so anything else must move on to the next segment
                outputSegment = *segment;
                ++segment;
            }
        }
        startPoint = segment;
        return outputSegment;
    }
    
} // namespace unpaced
} // namespace deliverer
} // namespace abr // LCOV_EXCL_LINE
