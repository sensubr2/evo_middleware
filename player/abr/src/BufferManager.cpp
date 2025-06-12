/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "BufferManager.h"

namespace abr {

    BufferManager::BufferManager(const bool hasCallback_getLastDisplayPts,
                                 const bool hasCallback_flushChunkTokens,
                                 const ABR_SESSION_CONFIG::FlushCapability &capability,
                                 DelivererCallback& delivererCallback,
                                 ABR_SESSION_TYPE sessionType)
        : m_callback(delivererCallback)
    {
        createBufferLevels(hasCallback_getLastDisplayPts);

        m_canFlushEverything = hasCallback_flushChunkTokens;
        m_canFlushStream = false;
        m_canUseRealTokens = false;
        if(!m_canFlushEverything) {
            LOG_WARNING("FlushChunkTokens callback missing, expect problems");
        } else {
            switch(capability)
            {
            case ABR_SESSION_CONFIG::FlushPerMedia:
                m_canFlushStream = true;
                LOG_MESSAGE("Limited to flushing entire media stream");
                break;
            case ABR_SESSION_CONFIG::FlushPartialMedia:
                m_canFlushStream = true;
                m_canUseRealTokens = true;
                LOG_MESSAGE("Full flush capabilities enabled");
                break;
            case ABR_SESSION_CONFIG::FlushAllMedia:
            default:
                LOG_MESSAGE("Limited to flushing everything");
                break;
            }
        }
    }

    BufferManager::~BufferManager() {}

    void BufferManager::flushEverything() {
        LOG_ASSERT(m_canFlushEverything, "Flush API is not available, can't flush");
        if(m_canFlushEverything) {
            flushAll();
        }
    }
    bool BufferManager::flushStream(ABR_STREAM_TYPE streamType, unsigned int& segmentId) {
        bool flushedWholeStream = true;
        LOG_ASSERT(m_canFlushStream, "Flush Stream capability is not available, can't flush stream");
        if(m_canFlushStream) {
            if(m_canUseRealTokens) {
                flushedWholeStream = false;
                abr_uint16_t streamId = -1;
                porting::vector<ABR_CHUNK_TOKEN_ENTRY> tokens = getTokensForStream(streamType, streamId);
                if(!tokens.empty()) {
                    m_callback.handleFlushChunkTokens(&tokens[0], (static_cast<int>(tokens.size())));
                    // get segment id ?
                    BufferLevelBase *bufferLevel = getRangeForStream(streamType);
                    if(bufferLevel != NULL) {
                        for(porting::vector<ABR_CHUNK_TOKEN_ENTRY>::const_iterator token = tokens.begin(); token != tokens.end(); ++token) {
                            if(token->flushResult != ABR_CHUNK_TOKEN_ENTRY::CantFlush) {
                                bufferLevel->removeToken(token->value);
                            }
                        }
                        segmentId = static_cast<unsigned int>(bufferLevel->getLatestSegmentId());
                    }
                }
            } else {
                segmentId = flushStreamInternal(streamType);
            }
        } else {
            flushEverything();
        }
        return flushedWholeStream;
    }

    BufferLevelBase* BufferManager::getRangeForStream(ABR_STREAM_TYPE streamType) {
        BufferLevelBase *bufferLevel = NULL;
        switch(streamType) {
        case ABR_STREAM_VIDEO:
            bufferLevel = m_videoBufferLevel.get();
            break;
        case ABR_STREAM_AUDIO:
            bufferLevel = m_audioBufferLevel.get();
            break;
        case ABR_STREAM_SUBTITLE:
            bufferLevel = m_subtitleBufferLevel.get();
            break;
        case ABR_STREAM_TYPE_MAX:
            bufferLevel = NULL;
            break;
        }
        return bufferLevel;
    }

    porting::vector<ABR_CHUNK_TOKEN_ENTRY> BufferManager::getTokensForStream(ABR_STREAM_TYPE streamType, abr_uint16_t& streamId) {
        porting::vector<ABR_CHUNK_TOKEN_ENTRY> entries;
        BufferLevelBase *bufferLevel = getRangeForStream(streamType);
        if(bufferLevel != NULL) {
            porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> > tokens;
            bufferLevel->getTokens(tokens);
            entries.reserve(tokens.size());
            bool foundStreamId = false;
            for(porting::vector<porting::pair<ABR_CHUNK_TOKEN, abr_uint16_t> >::const_iterator token = tokens.begin(); token != tokens.end(); ++token) {
                ABR_CHUNK_TOKEN_ENTRY entry = {0};
                entry.value = token->first;
                entry.flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
                entries.push_back(entry);

                if(!foundStreamId) {
                    streamId = token->second;
                    foundStreamId = true;
                }
            }
        }
        return entries;
    }

    ABR_CHUNK_TOKEN BufferManager::getNewToken() {
        // Real token values should not be mistaken for stream Id values, ensure they are different
        static const ABR_CHUNK_TOKEN MinRealTokenValue = porting::numeric_limits<abr_uint16_t>::max();
        static ABR_CHUNK_TOKEN nextToken = MinRealTokenValue;
        ++nextToken;
        if(nextToken <= MinRealTokenValue) {
            nextToken = MinRealTokenValue + 1;
        }
        return nextToken;
    }

    DurationMs BufferManager::deliveredSegment(ABR_CHUNK_TOKEN token, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, unsigned long segmentId, const porting::string& label, ABR_PTS_90_KHZ firstPts, DurationMs duration, bool discontinuity) {
        DurationMs pendingDuration = duration;
        if(firstPts != ABR_PTS_90_KHZ_UNDEFINED) {
            BufferLevelBase *bufferLevel = getRangeForStream(streamType);
            if(bufferLevel != NULL) {
                if(!bufferLevel->containsToken(token)) {
                    bufferLevel->insertBufferRange(firstPts, duration, token, streamId, segmentId, label, discontinuity);
                } else {
                    pendingDuration = 0;
                }
            }
        }
        return pendingDuration;
    }
    DurationMs BufferManager::deliveredMissingSegment(ABR_CHUNK_TOKEN token, ABR_STREAM_TYPE streamType, abr_uint16_t streamId, DurationMs duration) {
        LOG_MESSAGE("Adding buffer range for stream type " + porting::lexical_cast<porting::string>(streamType) + " of duration " + porting::lexical_cast<porting::string>(duration))
        DurationMs pendingDuration = duration;
        BufferLevelBase *bufferLevel = getRangeForStream(streamType);
        if(bufferLevel != NULL) {
            bufferLevel->insertBufferRange(duration, token, streamId, true);
        }
        return pendingDuration;
    }

    void BufferManager::flushAll() {
        // flush everything and reset
        m_callback.handleFlushChunkTokens(NULL, 0);

        m_timeSinceAssetChangeAtLastFlush += m_videoBufferLevel->getTimeSinceFlush();
        m_videoBufferLevel->clear();
        m_audioBufferLevel->clear();
        m_subtitleBufferLevel->clear();
    }

    unsigned int BufferManager::flushStreamInternal(ABR_STREAM_TYPE streamType) {
        // get token list from buffer
        abr_uint16_t streamId = -1;
        porting::vector<ABR_CHUNK_TOKEN_ENTRY> tokens = getTokensForStream(streamType, streamId);

        // decide if downstream is using real tokens

        // tell downstream to flush chunks
        if(m_canUseRealTokens && !tokens.empty()) {
            m_callback.handleFlushChunkTokens(&tokens[0], (static_cast<int>(tokens.size())));
        } else {
            ABR_CHUNK_TOKEN_ENTRY streamIdEntry = {0};
            streamIdEntry.value = streamId;
            streamIdEntry.flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
            m_callback.handleFlushChunkTokens(&streamIdEntry, 1);
        }

        // filter each buffer, based on Flushed / CantFlush response
        unsigned int remainingSegement = -1;
        BufferLevelBase *bufferLevel = getRangeForStream(streamType);
        if(bufferLevel != NULL) {
            for(porting::vector<ABR_CHUNK_TOKEN_ENTRY>::const_iterator token = tokens.begin(); token != tokens.end(); ++token) {
                if(token->flushResult != ABR_CHUNK_TOKEN_ENTRY::CantFlush) {
                    bufferLevel->removeToken(token->value);
                }
            }

            remainingSegement = static_cast<unsigned int>(m_videoBufferLevel->getLatestSegmentId());
        }

        return remainingSegement;
    }

    void BufferManager::updateBufferLevelFromPts(AbsoluteTimeValue now, ABR_PTS_90_KHZ latestPts) {
        m_videoBufferLevel->update(now, latestPts);
        m_audioBufferLevel->update(now, latestPts);
        m_subtitleBufferLevel->update(now, latestPts);
    }

    bool BufferManager::underflowed(AbsoluteTimeValue now, ABR_PTS_90_KHZ latestPts) {
        bool missingDataRemains = false;
        missingDataRemains |= m_videoBufferLevel->enteringUnderflow(now, latestPts);
        missingDataRemains |= m_audioBufferLevel->enteringUnderflow(now, latestPts);
        missingDataRemains |= m_subtitleBufferLevel->enteringUnderflow(now, latestPts);
        return missingDataRemains;
    }

    bool BufferManager::updateMissingData(AbsoluteTimeValue now) {
        bool missingDataRemains = false;
        missingDataRemains |= m_videoBufferLevel->updateUnderflow(now);
        missingDataRemains |= m_audioBufferLevel->updateUnderflow(now);
        missingDataRemains |= m_subtitleBufferLevel->updateUnderflow(now);
        return missingDataRemains;
    }

    DurationMs BufferManager::getBufferDuration() const {
        return m_videoBufferLevel->getDuration();
    }

    DurationMs BufferManager::remainingMissingData() const {
        return m_videoBufferLevel->remainingMissingData();
    }

    void BufferManager::discardTokens(const ABR_CHUNK_TOKEN_ENTRY * const tokens, const int tokenCount) {
        // make sure the tokens are in ascending order of token value
        // remove tokens works better if we remove entries in order!
        porting::vector<ABR_CHUNK_TOKEN> tokenOrder;
        tokenOrder.reserve(tokenCount);
        for (int i = 0; i < tokenCount; ++i) {
            tokenOrder.push_back(tokens[i].value);
        }
        porting::sort(tokenOrder.begin(), tokenOrder.end());


        for(int i = 0; i < tokenCount; ++i) {
            m_videoBufferLevel->removeToken(tokenOrder[i]);
            m_audioBufferLevel->removeToken(tokenOrder[i]);
            m_subtitleBufferLevel->removeToken(tokenOrder[i]);
        }
        m_videoBufferLevel->cleanupAfterRemovingTokens();
        m_audioBufferLevel->cleanupAfterRemovingTokens();
        m_subtitleBufferLevel->cleanupAfterRemovingTokens();
    }

    DeliveryPosition BufferManager::getCurrentPosition() {
        DeliveryPosition position;
        m_videoBufferLevel->getLatestSegmentIdAndLabel(position.sequenceId, position.label);
        // start at 0, reset on flush (some flushes only)
        // increment based on m_videoBufferLevel.update calls
        position.timeSinceAssetChange = m_timeSinceAssetChangeAtLastFlush + m_videoBufferLevel->getTimeSinceFlush();
        // start at 0, reset on flush
        // increment based on m_videoBufferLevel.update calls
        position.timeSinceFlush = m_videoBufferLevel->getTimeSinceFlush();
        // start at 0, reset delivering chunk
        // increment based on m_videoBufferLevel.update calls
        position.timeSinceStartOfChunk = m_videoBufferLevel->getTimeSinceStartOfChunk();
        return position;
    }
    void BufferManager::assetChanged() {
        m_timeSinceAssetChangeAtLastFlush = 0;
    }

    void BufferManager::createBufferLevels(const bool hasCallback_getLastDisplayPts) {
        if (hasCallback_getLastDisplayPts) {
            m_videoBufferLevel.reset(new BufferLevelPts(ABR_STREAM_VIDEO, m_callback));
            m_audioBufferLevel.reset(new BufferLevelPts(ABR_STREAM_AUDIO, m_callback));
            m_subtitleBufferLevel.reset(new BufferLevelPts(ABR_STREAM_SUBTITLE, m_callback));
        }
        else {
            m_videoBufferLevel.reset(new BufferLevelDuration(ABR_STREAM_VIDEO, m_callback));
            m_audioBufferLevel.reset(new BufferLevelDuration(ABR_STREAM_AUDIO, m_callback));
            m_subtitleBufferLevel.reset(new BufferLevelDuration(ABR_STREAM_SUBTITLE, m_callback));
        }
    }

    void BufferManager::setLatestSegmentId(const unsigned long latestSegmentId, const porting::string& label) {
        m_videoBufferLevel->setLatestSegmentId(latestSegmentId, label);
    }

    void BufferManager::advancePosition(DurationMs duration) {
        m_videoBufferLevel->advancePosition(duration);
    }

    unsigned long BufferManager::getLatestSegmentId() {
        return m_videoBufferLevel->getLatestSegmentId();
    }

    void BufferManager::resetTimeSinceStartOfChunk() {
        m_videoBufferLevel->resetTimeSinceStartOfChunk();
    }

    void BufferManager::advanceTimeSinceStartOfChunk(DurationMs duration) {
        m_videoBufferLevel->advanceTimeSinceStartOfChunk(duration);
    }

} // namespace abr // LCOV_EXCL_LINE
