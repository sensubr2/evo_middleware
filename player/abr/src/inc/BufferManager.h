/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef BUFFERMANAGER_H
#define BUFFERMANAGER_H

#include "AbrCommon.h"
#include "DeliveryPosition.h"
#include "StreamTypeMap.h"
#include "ConsumerCallback.h"
#include "SystemCounter.h"

#include "BufferLevelPts.h"
#include "BufferLevelDuration.h"

namespace abr {
    
    /*
     * protocol / delivery slot will add pending segments
     * -> bandwidth policy is updated with pending data
     * -> chunks are queued for delivery
     * -> deliverer thread will deliver as fast as possible and mark as delivered
     * -> this will update bandwidth policy and buffer calculations again
     * -> as soon as buffer level goes from 0 -> non-zero, queue getLastDisplayPts polling event
     * -> polling event calls getLastDisplayPts, updates buffer level, if level is non-zero, requeues polling event
     * -> on flush all, signal to deliverer that a flush is in progress, call flush callback, reset buffer level to 0
     * -> on flush stream, signal to deliverer that a flush is in progress, call flush callback, remove stream tokens from data, update buffer level
     * -> on flush tokens, signal to deliverer that a flush is in progress, call flush callback, remove tokens from data, update buffer level
     * @TODO decide how to handle flushing the deliverer - only required for blocked handleData callbacks 
     * - if there is data about to be delivered that we want to flush then we can just drop it in deliverer if we can bypass blocked calls
     * Maybe need deliverer implementation inside BufferManager control?
     */

    // add delivery events to ContentReceiver work thread - alternative event dispatch system for delivery
    // replace all delivery functionality with buffer manager and new events
    // internal delivery thread just protects against blocking calls
    // duplicates a lot of existing code?
    

    class SegmentEntry
    {
    public:
        ABR_CHUNK_TOKEN token;
        ABR_STREAM_TYPE type;
        abr_uint16_t streamId;
        unsigned int segmentId;
        ABR_PTS_90_KHZ firstPts;
        DurationMs duration;
        bool pending;
        bool missing;
        bool discontinuous;
    };

    /**
     * Interface class for unpaced delivery controlled by tokens
     */
    struct ITokenDeliverer
    {
        virtual ~ITokenDeliverer() {}
        
        /**
         * It is possible for hosts to configure ABR Client with no support for flushing
         * this is a bad idea and will not perform well, this function just tells the 
         * rest of ABR Client that things will be bad
         * @returns true if the host supports flushing everything, otherwise flushEverything() will have little effect
         */
        virtual bool canFlushEverything() const = 0;

        /**
         * Flushes everything, all buffers are empty after this returns
         */
        virtual void flushEverything() = 0;
        
        /**
         * If the host can not flush individual streams then audio language changes will cause glitches
         * as the video stream is also flushed and needs to be re-acquired
         * @returns true if the host supports flushing an individual stream, and flushStream() can be used
         */
        virtual bool canFlushStream() const = 0;

        /**
         * Flushes a particular stream
         * @param streamType Type of stream to flush
         * @param[out] segmentId Id of the most recently queued segment that remains in the decoder, 
         * if everything was flushed then this is the segment being played out when the flush occurred.
         * In both cases, new data should start with this segment
         * @returns true if everything was flushed, false if a particular segment remains in the decoder
         */
        virtual bool flushStream(ABR_STREAM_TYPE streamType, unsigned int& segmentId) = 0;

        /**
         * Gets the current playback position
         */
        virtual DeliveryPosition getCurrentPosition() = 0;
    };

    class BufferManager : public ITokenDeliverer
    {
    public:
        BufferManager(const bool hasCallback_getLastDisplayPts, const bool hasCallback_flushChunkTokens, const ABR_SESSION_CONFIG::FlushCapability &capability,
            DelivererCallback& delivererCallback, ABR_SESSION_TYPE sessionType);
        ~BufferManager();

        virtual bool canFlushEverything() const { return m_canFlushEverything; }
        virtual void flushEverything();
        
        virtual bool canFlushStream() const { return m_canFlushStream; }
        virtual bool flushStream(ABR_STREAM_TYPE streamType, unsigned int& segmentId);
        
        virtual bool canUseRealTokens() const { return m_canUseRealTokens; }

        virtual DeliveryPosition getCurrentPosition();
        void assetChanged();

        /**
         * Creates the video, audio and sutitle buffer levels
         * @param hasCallback_getLastDisplayPts true if the getLastDisplayPts callback is defined
         */
        void createBufferLevels(const bool hasCallback_getLastDisplayPts);

        // called every 100ms, pts from getLastDisplayPts, updates bandwidth policy and position
        void updateBufferLevelFromPts(AbsoluteTimeValue now, ABR_PTS_90_KHZ latestPts);
        bool updateMissingData(AbsoluteTimeValue now);

        // notification from host, instead of polling, updates position only, buffer level is zero
        void discardTokens(const ABR_CHUNK_TOKEN_ENTRY * const tokens, const int tokenCount);
        
        ABR_CHUNK_TOKEN getNewToken();

        // pending data has been delivered to host
        DurationMs deliveredSegment(ABR_CHUNK_TOKEN token, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, ABR_PTS_90_KHZ firstPts, DurationMs duration, bool discontinuity);
        DurationMs deliveredMissingSegment(ABR_CHUNK_TOKEN token, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, DurationMs duration);
    
        
        bool underflowed(AbsoluteTimeValue now, ABR_PTS_90_KHZ latestPts);
        
        DurationMs getBufferDuration() const;
        DurationMs remainingMissingData() const;

        /**
         * Explicitly sets last segment id when the last delivered iframe
         * is known in the deliverer
         * @param[in] latestSegmentId is the segment id of the last delivered iframe
         */
        void setLatestSegmentId(const unsigned long latestSegmentId, const porting::string& label);

        void advancePosition(DurationMs duration);
        void advanceTimeSinceStartOfChunk(DurationMs duration);
        unsigned long getLatestSegmentId() ;
        void resetTimeSinceStartOfChunk();
    private:

        // flush commands
        void flushAll();
        unsigned int flushStreamInternal(ABR_STREAM_TYPE streamType);

        porting::vector<ABR_CHUNK_TOKEN_ENTRY> getTokensForStream(ABR_STREAM_TYPE streamType, abr_uint16_t& streamId);

        Primitive<bool> m_canFlushEverything;
        Primitive<bool> m_canFlushStream;
        Primitive<bool> m_canUseRealTokens;

        DelivererCallback& m_callback;
        
        // buffer ranges
        porting::shared_ptr<BufferLevelBase> m_videoBufferLevel;
        porting::shared_ptr<BufferLevelBase> m_audioBufferLevel;
        porting::shared_ptr<BufferLevelBase> m_subtitleBufferLevel;

        Primitive<DurationMs, 0> m_timeSinceAssetChangeAtLastFlush;
        
        BufferLevelBase* getRangeForStream(ABR_STREAM_TYPE streamType);
    };

} // namespace abr

#endif // BUFFERMANAGER_H
