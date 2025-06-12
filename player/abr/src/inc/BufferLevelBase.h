/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERLEVELBASE_H
#define BUFFERLEVELBASE_H

#include "AbrCommon.h"
#include "Primitive.h"
#include "ConsumerCallback.h"
#include "BufferRangeBase.h"
#include "BufferRangePts.h"
#include "BufferRangeDuration.h"

namespace abr {

    /**
     * Class to manage a list of ranges and update the ranges based on displayed PTS values
     */
    class BufferLevelBase
    {
    protected:
        typedef porting::vector<porting::shared_ptr<BufferRangeBase> > BufferRangeBaseList;
        BufferRangeBaseList m_bufferRanges;
        BufferRangeBaseList m_invalidatedBufferRanges;

        ABR_STREAM_TYPE m_streamType;
        AbsoluteTimeValue m_lastUpdate;
        Primitive<bool, true> m_firstUpdate;
        Primitive<DurationMs, 0> m_timeSinceFlush;
        Primitive<DurationMs, 0> m_timeSinceStartOfChunk;
        Primitive<ABR_CHUNK_TOKEN, InvalidChunkToken> m_latestToken;
        Primitive<unsigned long, (unsigned long)-1> m_latestSegmentId;
        porting::string m_latestLabel;
        DelivererCallback& m_callback;
    public:
        /**
         * Constructor
         * @param streamType Video, Audio or Subtitle
         */
        BufferLevelBase(const ABR_STREAM_TYPE streamType, DelivererCallback& delivererCallback)
            : m_streamType(streamType)
            , m_callback(delivererCallback) {}

        /**
         * Virtual destructor
         */
        virtual ~BufferLevelBase() {}
        /**
         * Inserts a range into the vector of ranges
         * @param entry is the range to add
         * @param discontinuity true if there is a discontinuity detected
         */
        virtual void insert(porting::shared_ptr<BufferRangeBase> entry, bool discontinuity) = 0;
        /**
         * Updates the range with the new PTS value, removing displayed data from the range
         * @param now Current time
         * @param displayedPts Latest value from getLastDisplayPts callback
         * @param[out] discardedTokens Tokens removed during the update
         * @returns true if the current range is a missing range
         */
        virtual bool update(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts) = 0;
        /**
         * Called when underflow reported, current range will be discarded unless it is a missing data range
         * @param now Current time
         * @param displayedPts is the last pts we've got
         */
        virtual bool enteringUnderflow(AbsoluteTimeValue now, ABR_PTS_90_KHZ displayedPts) = 0;
        /**
         * Updates the range after an underflow, removing missing data from the range
         * @param now Current time
         * @param displayedPts Latest value from getLastDisplayPts callback
         * @returns true if the current range is a missing range
         */
        virtual bool updateUnderflow(AbsoluteTimeValue now) = 0;

        /**
         * @returns the total buffer duration, by summing the buffer range durations
         */
        DurationMs getDuration() const;

        DurationMs remainingMissingData() const;

        DurationMs getTimeSinceFlush() const { return m_timeSinceFlush; }
        DurationMs getTimeSinceStartOfChunk() const { return m_timeSinceStartOfChunk; }
        void resetTimeSinceStartOfChunk(){ m_timeSinceStartOfChunk = 0;}
        ABR_CHUNK_TOKEN getLatestToken() const { return m_latestToken; }
        unsigned long getLatestSegmentId() const { return m_latestSegmentId; }
        void setLatestSegmentId(const unsigned long latestSegmentId, const porting::string& label) { 
            m_latestSegmentId = latestSegmentId;
            m_latestLabel = label;
        }
        void advancePosition(DurationMs duration) { m_timeSinceFlush += duration; }

        void advanceTimeSinceStartOfChunk(DurationMs duration){ m_timeSinceStartOfChunk +=duration; }

        void getLatestSegmentIdAndLabel(unsigned long &segmentId, porting::string& label) const {
            segmentId = m_latestSegmentId;
            label = m_latestLabel;
        }

        /**
         * @param[out] tokens List of tokens in the range
         */
        void getTokens(porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >& tokens);
        /**
         * Removes a given token from the range
         */
        virtual void removeToken(ABR_CHUNK_TOKEN token);

        /**
         * If we are tracking previously removed tokens, this is an opportunity to clean up
         * Otherwise number of removed tokens might grow without end
         */
        void cleanupAfterRemovingTokens();
        /**
         * Checks if the given token is in range
         */
        bool containsToken(ABR_CHUNK_TOKEN token);
        /**
        * Resets the class to default state, with an empty buffer
        */
        virtual void clear() = 0;
        /**
         * Creates a buffer range adding that into the buffer level ranges
         */
        virtual void insertBufferRange(ABR_PTS_90_KHZ firstPts, DurationMs duration, ABR_CHUNK_TOKEN token,
            abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, bool discontinuity) = 0;

        virtual void insertBufferRange(DurationMs duration, ABR_CHUNK_TOKEN token, abr_uint16_t streamId, bool discontinuity) = 0;
    
        virtual bool trackExpiredRanges() const = 0;
    };

} // namespace abr

#endif // BUFFERLEVELBASE_H
