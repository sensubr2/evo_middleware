/*
 * Copyright (c) 2019 Synamedia. All rights reserved
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Synamedia and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Synamedia. Use of this material without an express
 * license from Synamedia shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#include "SyncStoreSlot.h"
#include "M3u8Timeline.h"
#include "AsyncToSyncChunkAdaptor.h"
#include "Segmenter.h"

#include "ChunkSendInfoHelper.h"

namespace abr {

    SyncStoreSlot::SyncStoreSlot(IPositioningCallbacks& callbacks) :
        m_callbacks(callbacks),
        m_delta(iso13818_1::PCR(0))
    {
    }

    SyncStoreSlot::~SyncStoreSlot() {
        flush();
    }

    DurationNanos SyncStoreSlot::slotDurationSlack(DurationNanos targetDuration) {
        static const DurationMs syncSlackMax = 500;
        static const DurationMs syncSlackMin = 200;

        // Instead of using a single value for slack duration, what we are trying to do here
        // is that to make it a function of video segment duration. Current setting it to
        // 2.5 percent of video segment duration, with having upper cap of 500ms. The reason for
        // choosing value of 500 ms is based on experience, where in almost case both video and audio rate
        // buffers (input buffers to decoders) are big enough to hold on to 500ms worth of bit rate.
        // Anything beyond, based on bit rate we may see bad behavior. So idea is to first find what is the 2.5% of video
        // segment duration is, if it is <500ms, good, else set it is 500ms, and then check
        // (slot audio_duration + cumulative_hangover + slack) > video segment duration.

        const DurationNanos lowMark = DurationHelpers::Ms(syncSlackMin);

        DurationNanos slack = ((targetDuration * 25)/1000);
        if( slack > DurationHelpers::Ms(syncSlackMax) ) {
            slack = DurationHelpers::Ms(syncSlackMax);
        } else if (slack < lowMark) {
            // Tolerate audio < video by lowMark level don't bother
            // filling it before delivery.
            slack = lowMark;
        }
        return slack;
    }

    bool SyncStoreSlot::slotDurationCloseEnough(DurationNanos duration, DurationNanos targetDuration) {
        return duration + slotDurationSlack(targetDuration) >= targetDuration;
    }

    void SyncStoreSlot::resetSlot(ABR_STREAM_TYPE streamType) {
        bool freedData = false;
        for (porting::list<SlotEntry>::iterator entry = slot->slots[streamType].entries.begin(); entry != slot->slots[streamType].entries.end(); ++entry) {
            if (entry->freeFragment()) {
                freedData = true;
            }
        }
        if (freedData) {
            LOG_LOW("Flushing undelivered slot and freed data for stream " + to_string(streamType));
        }
        slot->slots[streamType].entries.clear();
        slot->slots[streamType].startingPTS.reset();
        // not resetting estdNextPts so it can be used to validate the next PTS
        //slot->slots[streamType].estdNextPts.reset();
        slot->slots[streamType].cancelRequested = false;
        slot->slots[streamType].downloadComplete = false;
        slot->slots[streamType].pendingFragmentDuration = 0;


    }

    void SyncStoreSlot::reset() {
        flush();
        firstSegment = false;
        deliveredFirstVideoSegment = false;
        deliveredFirstAudioSegment = false;
        deliveredFirstSubtitleSegment = false;
    }


    void SyncStoreSlot::freeSlots() {
        if (slot.get() != NULL) {
            bool freedData = false;
            if (!slot->delivered) {
                for (SlotMap::iterator streamIter = slot->slots.begin(); streamIter != slot->slots.end(); ++streamIter) {
                    for (porting::list<SlotEntry>::iterator entry = streamIter->second.entries.begin(); entry != streamIter->second.entries.end(); ++entry) {
                        if (entry->freeFragment()) {
                            freedData = true;
                        }
                    }
                    streamIter->second.entries.clear();
                }
                if (freedData) {
                    LOG_LOW("Flushing undelivered slot and freed data");
                }
            }
        }
    }

    void SyncStoreSlot::flush() {
        freeSlots();
        subtitleCatchupOverride = false;
        subtitleCatchupNeedExtraHangoverAdded = false;
    }

    void SyncStoreSlot::initialise(DurationMs videoDuration,
                                bool audioEnabled,
                                DurationMs audioOffset,
                                bool subtitlesEnabled,
                                DurationMs subtitlesOffset) {
        /**
        initialise can continue to use millisecond granularity as (at time of writing) it's only used for:
        - Positioning - who cares about being 1/3 of an ms, if it wont accumulate
        - To deliver end of stream
        - By dash protocol (again, in positioning)
        */

        slot.reset(new LinkedSlots(videoDuration));
        // Video is always enabled
        slot->slots[ABR_STREAM_VIDEO].isEnabled = true;
        slot->slots[ABR_STREAM_AUDIO].isEnabled = audioEnabled;
        slot->slots[ABR_STREAM_SUBTITLE].isEnabled = subtitlesEnabled;

        slot->slots[ABR_STREAM_AUDIO].setHangoverMs(audioOffset);
        slot->slots[ABR_STREAM_SUBTITLE].setHangoverMs(subtitlesOffset);

        firstSegment = true;
        deliveredFirstVideoSegment = false;
        deliveredFirstAudioSegment = false;
        deliveredFirstSubtitleSegment = false;
        subtitleCatchupOverride = false;
        subtitleCatchupNeedExtraHangoverAdded = false;

        syncFinished = false;
        finishReported = false;
    }

    bool SyncStoreSlot::canCompareToVideoPts(ABR_STREAM_TYPE streamType) const {
        // can use PTS values if have valid values for both streams
        // and less than 30 minutes absolute delta
        static const DurationMs MaxValidComparison = 30 * 60 * MILLISECONDS_IN_SECOND;
        return slot->slots[streamType].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED &&
            slot->slots[ABR_STREAM_VIDEO].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED &&
            comparable(slot->slots[streamType].startingPTS, slot->slots[ABR_STREAM_VIDEO].startingPTS) &&
            llabs((slot->slots[streamType].startingPTS.asPCR() - slot->slots[ABR_STREAM_VIDEO].startingPTS.asPCR()).toMilliseconds()) < MaxValidComparison;
    }

    iso13818_1::PCR SyncStoreSlot::getEndPts(ABR_STREAM_TYPE streamType) const {
        const DurationNanos streamDuration = accumulateSlotDuration(slot->slots[streamType], false);
        iso13818_1::PCR slotPts = slot->slots[streamType].startingPTS.asPCR();
        return slotPts + iso13818_1::PCR().fromMilliseconds(DurationHelpers::nanosToMillis(streamDuration));
    }

    DurationNanos SyncStoreSlot::getNextHangover(ABR_STREAM_TYPE streamType) {
        DurationNanos nextHangover = 0;
        if (firstSegment && canCompareToVideoPts(streamType)) {
            // we should use PTS to work out exactly how much hangover should be set for the next delivery slot
            iso13818_1::PCR vidEndPts = getEndPts(ABR_STREAM_VIDEO);
            iso13818_1::PCR thisEndPts = getEndPts(streamType);
            // horrible conversion that will drop up to a millisecond but it shouldnt aggregate as we are making the decision independantly every time.
            nextHangover = DurationHelpers::Ms((thisEndPts - vidEndPts).toMilliseconds());
        }
        else {
            const DurationNanos duration = (NULL != slot.get()) ? accumulateSlotDuration(slot->slots[streamType]) : 0;
            nextHangover = duration - slot->getTargetDuration();
        }
        return nextHangover;
    }

    void SyncStoreSlot::nextSlot(DurationMs videoDuration, bool ignoreHangover, const porting::string& prospectiveVideoPeriodId) {

        const bool videoAtEnd = !slot->slots[ABR_STREAM_VIDEO].entries.empty() && slot->slots[ABR_STREAM_VIDEO].entries.back().atEnd;
        const bool audioAtEnd = !slot->slots[ABR_STREAM_AUDIO].entries.empty() && slot->slots[ABR_STREAM_AUDIO].entries.back().atEnd;
        const bool subtitlesAtEnd = !slot->slots[ABR_STREAM_SUBTITLE].entries.empty() && slot->slots[ABR_STREAM_SUBTITLE].entries.back().atEnd;

        const ABR_PTS_90_KHZ nextTargetVid = slot->slots[ABR_STREAM_VIDEO].estdNextPts;
        const ABR_PTS_90_KHZ nextTargetAud = slot->slots[ABR_STREAM_AUDIO].estdNextPts;
        const ABR_PTS_90_KHZ nextTargetSub = slot->slots[ABR_STREAM_SUBTITLE].estdNextPts;

        const DurationNanos totalDeliveredVid = slot->slots[ABR_STREAM_VIDEO].totalDelivered;
        const DurationNanos totalDeliveredaud = slot->slots[ABR_STREAM_AUDIO].totalDelivered;
        const DurationNanos totalDeliveredsub = slot->slots[ABR_STREAM_SUBTITLE].totalDelivered;


        bool audioEnabled = (NULL != slot.get() && slot->slots[ABR_STREAM_AUDIO].isEnabled);
        bool subtitlesEnabled = (NULL != slot.get() && slot->slots[ABR_STREAM_SUBTITLE].isEnabled);

        porting::string lastPeriodId;
        if (!slot->slots[ABR_STREAM_VIDEO].entries.empty()) {
            lastPeriodId = slot->slots[ABR_STREAM_VIDEO].entries.back().segmentPeriodId;
        }

        bool savedVideoPeriodDisparity = !slot->slots[ABR_STREAM_VIDEO].entries.empty()
            && slot->slots[ABR_STREAM_VIDEO].entries.back().nextEntryPertainsToDifferentPeriod();
        bool newSlotVideoPeriodDisparity = ((lastPeriodId != prospectiveVideoPeriodId) && (prospectiveVideoPeriodId != ""));
        bool resetAudioSubHangover = (savedVideoPeriodDisparity || newSlotVideoPeriodDisparity);

        if (slot.get() != NULL) {
            if (!slot->delivered) {
                freeSlots();
                if (audioEnabled) {
                    DurationNanos audioHangover = accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO]) + slot->getTargetDuration();
                    slot->slots[ABR_STREAM_AUDIO].setHangoverNanos(audioHangover);
                }

                if (subtitlesEnabled) {
                    DurationNanos subtitleHangover = accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE]) + slot->getTargetDuration();
                    slot->slots[ABR_STREAM_SUBTITLE].setHangoverNanos(subtitleHangover);
                }
            }
        }

        //We are resetting hangover in case a new slot startes with segments pertaining to new period.
        //Here we are treating each period as a separate content type, no relation with prior segment.
        //Assumption is that new period always starts with complete audio, video and subtitle sync. If this
        //is not the case, we need to reconsider this resetting hangover implementation. We only should reset
        //the hangover when we are confident that all video data along with audio (and same with subtitle) is added
        //to prior slot and then only we can reset hangover here.
        DurationNanos nextAudioHangover = ignoreHangover || !audioEnabled ? 0 : getNextHangover(ABR_STREAM_AUDIO);
        DurationNanos nextSubtitleHangover = ignoreHangover || !subtitlesEnabled ? 0 : getNextHangover(ABR_STREAM_SUBTITLE);

        if (resetAudioSubHangover) {
            LOG_MESSAGE("Resetting calculated hangover values to zero (0) for audio ("
                        + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(nextAudioHangover))
                        + " ms) and subtitle ("
                        + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(nextSubtitleHangover))
                        + " ms) as next video slot starts with another period ('" + lastPeriodId + "' -> '"
                        + prospectiveVideoPeriodId + "'), video disparity flags: saved = "
                        + porting::lexical_cast<porting::string>(savedVideoPeriodDisparity) + ", new = "
                        + porting::lexical_cast<porting::string>(newSlotVideoPeriodDisparity));
            nextAudioHangover = 0;
            nextSubtitleHangover = 0;
        }

        LOG_LOW("NextSlot: " + porting::lexical_cast<porting::string>(videoDuration) + "ms of video, audio Hang "
            + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(nextAudioHangover)) + "ms, sub Hang "
            + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(nextSubtitleHangover)) + "ms");

        slot.reset(new LinkedSlots(videoDuration));

        slot->slots[ABR_STREAM_VIDEO].isEnabled = true;
        slot->slots[ABR_STREAM_AUDIO].isEnabled = audioEnabled;
        slot->slots[ABR_STREAM_SUBTITLE].isEnabled = subtitlesEnabled;
        slot->slots[ABR_STREAM_AUDIO].setHangoverNanos(nextAudioHangover);
        slot->slots[ABR_STREAM_SUBTITLE].setHangoverNanos(nextSubtitleHangover);

        slot->slots[ABR_STREAM_VIDEO].estdNextPts = nextTargetVid;
        slot->slots[ABR_STREAM_AUDIO].estdNextPts = nextTargetAud;
        slot->slots[ABR_STREAM_SUBTITLE].estdNextPts = nextTargetSub;

        slot->slots[ABR_STREAM_VIDEO].totalDelivered = totalDeliveredVid;
        slot->slots[ABR_STREAM_AUDIO].totalDelivered = totalDeliveredaud;
        slot->slots[ABR_STREAM_SUBTITLE].totalDelivered = totalDeliveredsub;

        firstSegment = false;
        subtitleCatchupOverride = false;
        subtitleCatchupNeedExtraHangoverAdded = false;

        if(videoAtEnd) {
            reachedEnd(ABR_STREAM_VIDEO);
        }
        if(audioAtEnd) {
            reachedEnd(ABR_STREAM_AUDIO);
        }
        if(subtitlesAtEnd && !m_isLive ){
            reachedEnd(ABR_STREAM_SUBTITLE);
        }
    }

    DurationNanos SyncStoreSlot::accumulateSlotDuration(const StreamSlotState& slotState, bool includeHangover) {
        DurationNanos duration = includeHangover ? static_cast<DurationNanos>(slotState.hangover) : 0L;
        for(porting::list<SlotEntry>::const_iterator entry = slotState.entries.begin(); entry != slotState.entries.end(); ++entry) {
            duration += entry->getDurationInNanos();
        }
        return duration;
    }

    bool SyncStoreSlot::addMissingSegmentToSlot(const ABR_STREAM_TYPE streamType, DurationMs duration,
                                    const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
                                    bool doesNextSegmentPertainToNextPeriod) {
        bool moreRoomInSlot = false;
        if(slot.get() == NULL) {
            LOG_ERROR("Cannot add a missing segment to a slot: slot is NULL.");
        }
        else {
            SlotEntry newEntry;
            newEntry.setDurationMs(duration);
            newEntry.missingSegment = true;
            newEntry.downloadableSegment = downloadableSegment;
            newEntry.segmentPeriodId = downloadableSegment ? downloadableSegment->getPeriodId() : "";
            newEntry.downloadableSegment->invalidate();
            newEntry.setNextEntryPertainsToDifferentPeriod(doesNextSegmentPertainToNextPeriod);
            LOG_LOW("now adding " + porting::lexical_cast<porting::string>(duration) + "ms of missing " + to_string(streamType) + " to slot")

            slot->slots[streamType].entries.push_back(newEntry);
            const DurationNanos streamDuration = accumulateSlotDuration(slot->slots[streamType]);
            if (doesNextSegmentPertainToNextPeriod) {
                moreRoomInSlot = false;
                LOG_MESSAGE("Since the next fragment for "+ to_string(streamType) + " pertain to next period, indicate that no more room available on slot");
            } else if (!slotDurationCloseEnough(streamDuration, slot->getTargetDuration())) {
                moreRoomInSlot = true;
            } else {
                // it must be true that result of addToSlot matches the result of videoSlotFull/audioSlotFull/subtitleSlotFull
                // disagreements on the state of the slot confuse the rest of the system
                if (!canStartDownload(streamType)) {
                    moreRoomInSlot = false;
                    LOG_LOW("Can't start a new download, so slot must be full");
                }
            }
        }
        return moreRoomInSlot;
    }

    bool SyncStoreSlot::addAudioWithNanoSecPrecision(DurationNanos durationNanos,
                                        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
                                        const HttpHandleWrapper::Ptr& handle,
                                        const Fragment& fragment,
                                        bool doesNextSegmentPertainToNextPeriod) {
        bool moreRoomInSlot = true;
        if (slot.get() == NULL) {
            LOG_ERROR("Cannot add data to a slot: slot is NULL.");
            moreRoomInSlot = false;
        }
        else {
            SlotEntry newEntry;
            newEntry.setDurationNanos(durationNanos);
            newEntry.downloadableSegment = downloadableSegment;
            newEntry.fragment = fragment;
            newEntry.handle = handle;
            newEntry.padding = padding[ABR_STREAM_AUDIO];
            newEntry.setNextEntryPertainsToDifferentPeriod(doesNextSegmentPertainToNextPeriod);
            slot->slots[ABR_STREAM_AUDIO].entries.push_back(newEntry);
            LOG_LOW("Added slot with nano duration of " + porting::lexical_cast<porting::string>(durationNanos));

            const DurationNanos audioDuration = accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO]);
            if (doesNextSegmentPertainToNextPeriod) {
                moreRoomInSlot = false;
                LOG_MESSAGE("Since the next fragment for ABR_STREAM_AUDIO pertain to next period, indicate that no more room available on slot");
            } else if (!needMoreToMatchVideo(ABR_STREAM_AUDIO, audioDuration)) {
                moreRoomInSlot = false;
            }
            else {
                LOG_LOW("Slot still waiting for " + porting::lexical_cast<porting::string>(slot->getTargetDuration() - audioDuration) + "nanoS of audio");

                // it must be true that result of addToSlot matches the result of videoSlotFull/audioSlotFull/subtitleSlotFull
                // disagreements on the state of the slot confuse the rest of the system
                if (!canStartDownload(ABR_STREAM_AUDIO)) {
                    moreRoomInSlot = false;
                    LOG_LOW("Can't start a new download, so slot must be full");
                }

            }

        }
        return moreRoomInSlot;
    }

    bool SyncStoreSlot::needMoreToMatchVideo(ABR_STREAM_TYPE streamType, const DurationNanos streamDuration) const {
        bool needMore = true;
        //Check if the last entry for this streamtype slot says that next fragment pertains to another period
        if( !slot->slots[streamType].entries.empty()
            && slot->slots[streamType].entries.back().nextEntryPertainsToDifferentPeriod()
            && !needExtraSubtitlesHangover()) {
            needMore = false;
            LOG_MESSAGE("Since the newest entry suggests that next fragment for " + to_string(streamType) + " pertains to another period, indicate that no more room on slot");
        } else {
            if (canCompareToVideoPts(streamType)) {
                iso13818_1::PCR endOfSlotPts = getEndPts(streamType);
                iso13818_1::PCR endOfVidPts = slot->slots[ABR_STREAM_VIDEO].startingPTS.asPCR();
                endOfVidPts += iso13818_1::PCR().fromMilliseconds(DurationHelpers::nanosToMillis(slot->getTargetDuration()));
                if (endOfSlotPts >= (endOfVidPts - iso13818_1::PCR().fromMilliseconds(1000))) {
                    needMore = false;
                }
                LOG_LOW("needMoreToMatchVideo)(): " + to_string(streamType) + ", pts based, endOfSlotPts = "
                        + porting::lexical_cast<porting::string>(endOfSlotPts.toMilliseconds())
                        + ", endOfVideoPts = "
                        + porting::lexical_cast<porting::string>(endOfVidPts.toMilliseconds())
                        + " needMore = " + porting::lexical_cast<porting::string>(needMore)
                        );
            }
            else {
                if (slotDurationCloseEnough(streamDuration, slot->getTargetDuration())) {
                    needMore = false;
                }
                LOG_LOW("needMoreToMatchVideo(): " + to_string(streamType) + ", duration based (not PTS), duration = "
                        + porting::lexical_cast<porting::string>(streamDuration/NANOSECONDS_IN_MILLISECOND)
                        + " ms target duration = "
                        + porting::lexical_cast<porting::string>(slot->getTargetDuration()/NANOSECONDS_IN_MILLISECOND)
                        + " needMore = " + porting::lexical_cast<porting::string>(needMore)
                        );
            }
        }
        return needMore;
    }

    bool SyncStoreSlot::addToSlot(MemoryPoolType pool,
                                    DurationMs duration,
                                    const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
                                    const ABR_STREAM_TYPE streamType,
                                    const HttpHandleWrapper::Ptr& handle,
                                    const Fragment& fragment,
                                    bool doesNextSegmentPertainToNextPeriod) {

        if(slot.get() == NULL) {
            LOG_ERROR("Cannot add data to a slot: slot is NULL.");
            return false;
        }
        else {
            SlotEntry newEntry;
            newEntry.setDurationMs(duration);
            newEntry.downloadableSegment = downloadableSegment;
            newEntry.fragment = fragment;
            newEntry.handle = handle;
            newEntry.padding = padding[streamType];
            newEntry.setNextEntryPertainsToDifferentPeriod(doesNextSegmentPertainToNextPeriod);
            newEntry.segmentPeriodId = downloadableSegment ? downloadableSegment->getPeriodId() : "";
            LOG_LOW("now adding " + porting::lexical_cast<porting::string>(duration) + "ms of " + to_string(streamType) + " to slot");
            bool moreRoomInSlot = true;

            if (pool == VideoMemoryPool) {
                LOG_ASSERT(slot->slots[ABR_STREAM_VIDEO].entries.empty(), "Attempt to overwrite video slot before it is delivered");
            }

            slot->slots[streamType].entries.push_back(newEntry);
            const DurationNanos streamDuration = accumulateSlotDuration(slot->slots[streamType]);
            if (!needMoreToMatchVideo(streamType, streamDuration)) {
                moreRoomInSlot = false;
            }
            else {
                LOG_LOW("Slot still waiting for " + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(slot->getTargetDuration() - streamDuration))
                    + "ms in " + to_string(streamType) + " slot");
                // it must be true that result of addToSlot matches the result of videoSlotFull/audioSlotFull/subtitleSlotFull
                // disagreements on the state of the slot confuse the rest of the system
                if (!canStartDownload(streamType)) {
                    moreRoomInSlot = false;
                    LOG_LOW("Can't start a new download, so slot must be full");
                }
            }
            return moreRoomInSlot;
        }
    }

    bool SyncStoreSlot::canStartDownload(const ABR_STREAM_TYPE streamType) const {
        bool start = false;
        if(slot.get() == NULL) {
            // error
        } else {
            switch(streamType)
            {
            case ABR_STREAM_VIDEO:
                {
                    start = !videoSlotFull();
                }
                break;
            case ABR_STREAM_AUDIO:
                {
                    start = (slot->slots[ABR_STREAM_AUDIO].isEnabled ? !audioSlotFull() : false);
                }
                break;
            case ABR_STREAM_SUBTITLE:
                {
                    start = (slot->slots[ABR_STREAM_SUBTITLE].isEnabled ? !subtitleSlotFull() : false);
                }
                break;
            default:
                LOG_ERROR("Unsupported stream type");
                break;
            }
        }
        LOG_LOW("canStartDownload (" + to_string(streamType) + ") = " + porting::lexical_cast<porting::string>(start));
        return start;
    }

    bool SyncStoreSlot::isFirstSlot() const {
        return firstSegment;
    }

    bool SyncStoreSlot::videoSlotFull() const {
        // Check if the slot is full
        // a slot is full if the end has been reached, so that other streams can finish delivering any extra data if the ends don't line up perfectly
        // otherwise a slot is only full if it contains at least as much data as the video slot, taking into account any data that was delivered beyond the end of the previous video slot (hangover)
        // video slot is full by definition if the video download has been completed, video slot is always a single DownloadableSegment (checking duration is non-zero is a quick way to test if the download has completed)
        // note that the result of this function must always be consistant with the value returned by addToSlot(), otherwise we may try making more downloads to fill the slot while also delivering the slot
        std::list<SlotEntry>& entries = slot->slots[ABR_STREAM_VIDEO].entries;
        const bool videoAtEnd = !entries.empty() && entries.back().atEnd;
        const bool videoFull = videoAtEnd || !entries.empty(); // we only expect to ever have one video entry, so if it's not empty, it's full
        if (subtitleCatchupOverride) {
            LOG_LOW("Video slot not full due to subtitle catchup");
        }
        else {
            LOG_LOW("Video slot " + (videoFull ? "full" : "not full"));
        }
        return videoFull || subtitleCatchupOverride;
    }

    bool SyncStoreSlot::audioSlotFull() const {
        // Check if the slot is full
        // a slot is full if the end has been reached, so that other streams can finish delivering any extra data if the ends don't line up perfectly
        // otherwise a slot is only full if it contains at least as much data as the video slot, taking into account any data that was delivered beyond the end of the previous video slot (hangover)
        // video slot is full by definition if the video download has been completed, video slot is always a single DownloadableSegment (checking duration is non-zero is a quick way to test if the download has completed)
        // note that the result of this function must always be consistant with the value returned by addToSlot(), otherwise we may try making more downloads to fill the slot while also delivering the slot
        bool audioFull = false;
        std::list<SlotEntry>& entries = slot->slots[ABR_STREAM_AUDIO].entries;
        const bool audioAtEnd = !slot->slots[ABR_STREAM_AUDIO].isEnabled || (!entries.empty() && entries.back().atEnd);
        if(!audioAtEnd && firstSegment && entries.empty()) {
            // special case for first segment to ensure we always one entry for active slots for first segment
            // tracking of first segment flag in delivery chunks assumes the first slot delivery contains data for all active slots
            audioFull = false;
            LOG_LOW("No audio yet and first segment so marking not full");
        } else {
            const DurationNanos audioDuration = accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO]);
            const bool needMoreToMatch = needMoreToMatchVideo(ABR_STREAM_AUDIO, audioDuration);
            LOG_LOW("audioSlotFull(): audio slot duration = "
                    + porting::lexical_cast<porting::string>(audioDuration/NANOSECONDS_IN_MILLISECOND)
                    + " ms, at end = " + porting::lexical_cast<porting::string>(audioAtEnd)
                    + ", need more to match = " + porting::lexical_cast<porting::string>(needMoreToMatch));
            audioFull = audioAtEnd || !slot->slots[ABR_STREAM_AUDIO].isEnabled || !needMoreToMatch;
        }
        if (subtitleCatchupOverride) {
            LOG_LOW("Audio slot not full due to subtitle catchup");
        }
        else if (audioFull) {
            LOG_LOW("Audio slot full");
        }
        return audioFull || subtitleCatchupOverride;
    }

    bool SyncStoreSlot::subtitleSlotFull() const {
        // Check if the slot is full
        // a slot is full if the end has been reached, so that other streams can finish delivering any extra data if the ends don't line up perfectly
        // otherwise a slot is only full if it contains at least as much data as the video slot, taking into account any data that was delivered beyond the end of the previous video slot (hangover)
        // video slot is full by definition if the video download has been completed, video slot is always a single DownloadableSegment (checking duration is non-zero is a quick way to test if the download has completed)
        // note that the result of this function must always be consistant with the value returned by addToSlot(), otherwise we may try making more downloads to fill the slot while also delivering the slot
        bool subtitleFull = false;
        std::list<SlotEntry>& entries = slot->slots[ABR_STREAM_SUBTITLE].entries;
        const bool subtitleAtEnd = !slot->slots[ABR_STREAM_SUBTITLE].isEnabled || (!entries.empty() && entries.back().atEnd);
        if(!subtitleAtEnd && firstSegment && entries.empty()) {
            // special case for first segment to ensure we always one entry for active slots for first segment
            // tracking of first segment flag in delivery chunks assumes the first slot delivery contains data for all active slots
            subtitleFull = false;
        } else {
            DurationNanos subtitleDuration = accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE]);
            subtitleFull = subtitleAtEnd || !slot->slots[ABR_STREAM_SUBTITLE].isEnabled || !needMoreToMatchVideo(ABR_STREAM_SUBTITLE, subtitleDuration);
            // In HLS we try to deliver the first subtitle segment as soon as possible to prevent delays, especially any delays caused by reaching the end of the subtitle playlsit and needing to wait for a reload cycle
            // check here for canCompareToVideoPts() restricts the behaviour of delivering a single subtitle segment to HLS only (as DASH doesn't use addPts() during positioning)
            // if we have no PTS values then there is no correction for extra subtitle hangover based on the PTS
            // note that for DASH needMoreToMatchVideo() will just call !slotDurationCloseEnough()
            if (!subtitleFull && !deliveredFirstSubtitleSegment && m_isLive && canCompareToVideoPts(ABR_STREAM_SUBTITLE)) {
                // if we've got one, that will do, as they are waiting. we can correct this later
                subtitleDuration = accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE]);
                subtitleDuration -= slot->slots[ABR_STREAM_SUBTITLE].hangover;
                subtitleFull = subtitleAtEnd || !slot->slots[ABR_STREAM_SUBTITLE].isEnabled || !needMoreToMatchVideo(ABR_STREAM_SUBTITLE, subtitleDuration) || !deliveredFirstVideoSegment;
            }
        }
        LOG_LOW("Subtitle slot" + (subtitleFull ? " full" : " not full"));
        return subtitleFull;
    }

    bool SyncStoreSlot::slotFull() {
        bool full = false;
        if(slot.get() == NULL) {
            LOG_ERROR("DeliverySlot is not active, can not tell if slotFull");
        } else {
            full = videoSlotFull() && audioSlotFull() && subtitleSlotFull();
        }
        return full;
    }

    bool SyncStoreSlot::slotIsEmpty() {
        bool subsEnabled = slot->slots[ABR_STREAM_SUBTITLE].isEnabled;
        bool audEnabled = slot->slots[ABR_STREAM_AUDIO].isEnabled;
        bool noSubtitlesInSlot = !subsEnabled || (subsEnabled && slot->slots[ABR_STREAM_SUBTITLE].entries.empty());
        bool noVideoInSlot = slot->slots[ABR_STREAM_VIDEO].entries.empty();
        bool noAudioInSlot = !audEnabled || (audEnabled && slot->slots[ABR_STREAM_AUDIO].entries.empty());
        bool empty = noSubtitlesInSlot && noVideoInSlot && noAudioInSlot;
        LOG_MESSAGE("Slot is " + (empty ? "" : "not ") + "empty");
        return empty;
    }

    bool SyncStoreSlot::hasMissingData(ABR_STREAM_TYPE type) {
        bool missingDataFound = false;
        if (!slot->slots[type].entries.empty()) {
            for (porting::list<SlotEntry>::const_iterator iter = slot->slots[type].entries.begin(); iter != slot->slots[type].entries.end(); ++iter) {
                if (iter->missingSegment) {
                    missingDataFound = true;
                    break;
                }
            }
        }
        return missingDataFound;
    }

    void SyncStoreSlot::deliverSlot(BaseDeliveryQueue &deliveryQueue, const DurationMs msSinceDeliveryStarted) {
        DurationNanos sinceDeliveryStartedNanos = DurationHelpers::Ms(msSinceDeliveryStarted);
        if(slot.get() == NULL) {
            LOG_ERROR("DeliverySlot is not active, can not deliverSlot");
        } else {
            porting::shared_ptr<Chunk> videoChunk;
            LOG_ASSERT(!slot->delivered, "Already delivered once, can't deliver again");
            if (!subtitleCatchupOverride) {
                // Then there should be a video entry
                LOG_ASSERT(!slot->slots[ABR_STREAM_VIDEO].entries.empty(), "Trying to deliver a non catchup slot without video");
                for (porting::list<SlotEntry>::iterator entry = slot->slots[ABR_STREAM_VIDEO].entries.begin(); entry != slot->slots[ABR_STREAM_VIDEO].entries.end(); ++entry) {
                    if (!entry->atEnd) {
                        LOG_ASSERT(entry->downloadableSegment, "No video in slot");
                        videoChunk = entry->getChunk(ABR_STREAM_VIDEO, !deliveredFirstVideoSegment);
                        videoChunk->getDownloadableSegment()->setProgressSinceStartMs(msSinceDeliveryStarted);

                        if (!entry->missingSegment) {
                            deliveredFirstVideoSegment = true;
                            // Since the reference PCR value is always increasing until we get an asset change, we need to ensure the audio and subtitles get their PCR values
                            // adjusted to keep up, this delta gets subtracted from the audio PCR (= audio PTS) so that comparisions between audio and video PCR values in
                            // deliverer give the expected results
                            m_delta = videoChunk->getFirstPts() - videoChunk->getReferencePcr();
                        }
                    }
                    slot->slots[ABR_STREAM_VIDEO].totalDelivered += entry->getDurationInNanos();
                    slot->slots[ABR_STREAM_VIDEO].estdNextPts = getEstimatedNextPts(ABR_STREAM_VIDEO);

                }
            }

            porting::list< porting::shared_ptr<Chunk> > chunks;

            if (slot->slots[ABR_STREAM_SUBTITLE].isEnabled) {
                bool isFirst = !deliveredFirstSubtitleSegment;
                DurationNanos nsSinceSubtitleStarted = sinceDeliveryStartedNanos + slot->slots[ABR_STREAM_SUBTITLE].getHangoverNanos();
                for (porting::list<SlotEntry>::iterator entry = slot->slots[ABR_STREAM_SUBTITLE].entries.begin(); entry != slot->slots[ABR_STREAM_SUBTITLE].entries.end(); ++entry) {
                    if (!entry->atEnd) {
                        if (!entry->missingSegment) {
#ifdef ABR_DISCARD_SUBTITLES_ON_MISSING_VIDEO
                            if (hasMissingData(ABR_STREAM_VIDEO)) {
                                LOG_MESSAGE("Discarding subtitle data as video is missing! " + entry->downloadableSegment->getLoggingId());
                                (void)entry->getChunk(ABR_STREAM_SUBTITLE, isFirst);
                                entry->missingSegment = true;
                            } else
#endif
                            {
                                chunks.push_back(entry->getChunk(ABR_STREAM_SUBTITLE, isFirst));
                                chunks.back()->setReferencePcr(m_delta);
                                // clamp ms from start to positive value, even if this subtitle starts before the video
                                chunks.back()->getDownloadableSegment()->setProgressSinceStartMs((nsSinceSubtitleStarted > 0) ?
                                    DurationHelpers::nanosToMillis(nsSinceSubtitleStarted) : 0);
                            }
                        }
                        nsSinceSubtitleStarted += entry->getDurationInNanos();
                        if (!entry->missingSegment) {
                            deliveredFirstSubtitleSegment = true;
                            isFirst = false;
                        }
                    }
                    slot->slots[ABR_STREAM_SUBTITLE].totalDelivered += entry->getDurationInNanos();
                    slot->slots[ABR_STREAM_SUBTITLE].estdNextPts = getEstimatedNextPts(ABR_STREAM_SUBTITLE);
                }
            }
            if (slot->slots[ABR_STREAM_AUDIO].isEnabled) {
                bool isFirst = !deliveredFirstAudioSegment;
                DurationNanos nsSinceAudioStarted = sinceDeliveryStartedNanos + slot->slots[ABR_STREAM_AUDIO].getHangoverNanos();
                for (porting::list<SlotEntry>::iterator entry = slot->slots[ABR_STREAM_AUDIO].entries.begin(); entry != slot->slots[ABR_STREAM_AUDIO].entries.end(); ++entry) {
                    if (!entry->atEnd) {
                        if (!entry->missingSegment) {
#ifdef ABR_DISCARD_AUDIO_ON_MISSING_VIDEO
                            if (hasMissingData(ABR_STREAM_VIDEO)) {
                                LOG_MESSAGE("Discarding audio data as video is missing! " + entry->downloadableSegment->getLoggingId());
                                (void)entry->getChunk(ABR_STREAM_AUDIO, isFirst);
                                entry->missingSegment = true;
                            } else
#endif
                            {
                                chunks.push_back(entry->getChunk(ABR_STREAM_AUDIO, isFirst));
                                chunks.back()->setReferencePcr(m_delta);
                                // clamp ms from start to positive value, even if this audio starts before the video
                                chunks.back()->getDownloadableSegment()->setProgressSinceStartMs((nsSinceAudioStarted > 0) ?
                                    DurationHelpers::nanosToMillis(nsSinceAudioStarted) : 0);
                            }
                        }
                        else
                        {
                            (void)entry->getChunk(ABR_STREAM_AUDIO, isFirst);
                            entry->missingSegment = true;
                            LOG_MESSAGE("Adding missed  audio segment! " + entry->downloadableSegment->getLoggingId());
                        }

                        nsSinceAudioStarted += DurationHelpers::Ms(entry->getDurationInMs());
                        if (!entry->missingSegment) {
                            deliveredFirstAudioSegment = true;
                            isFirst = false;
                        }
                    }
                    slot->slots[ABR_STREAM_AUDIO].totalDelivered += entry->getDurationInNanos();
                    slot->slots[ABR_STREAM_AUDIO].estdNextPts = getEstimatedNextPts(ABR_STREAM_AUDIO);
                }
            }

            if(videoChunk) {
                chunks.push_back(videoChunk);

                if(!hasMissingData(ABR_STREAM_VIDEO)) {
                    porting::shared_ptr<Chunk> chunk = makeSegmentSizeUpdateChunk(videoChunk->getDownloadableSegment()->getSize());
                    deliveryQueue.publish(chunk);
                }
            }

            LOG_LOW("Delivering slot containing " + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO], false))) + "ms of video, "
                + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO], false))) +"ms of audio, and "
                + porting::lexical_cast<porting::string>(DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE], false))) +" of subs");

            for(porting::list< porting::shared_ptr<Chunk> >::iterator chunk = chunks.begin(); chunk != chunks.end(); ++chunk) {
                deliveryQueue.publish(*chunk);
            }
            // clear video downloadableSegment from the slot, so we can catch reachedEnd being called before the video is delivered
            if (!slot->slots[ABR_STREAM_VIDEO].entries.empty()) {
                slot->slots[ABR_STREAM_VIDEO].entries.front().downloadableSegment.reset();
            }
            slot->delivered = true;
        }
    }

    void SyncStoreSlot::reachedEnd(const ABR_STREAM_TYPE streamType) {
        if(slot.get() == NULL) {
            LOG_ERROR("DeliverySlot is not active, can not tell if reachedEnd");
        } else {
            SlotEntry newEntry;
            newEntry.atEnd = true;

            if (streamType == ABR_STREAM_VIDEO && !slot->slots[ABR_STREAM_VIDEO].entries.empty()) {
                if (slot->slots[ABR_STREAM_VIDEO].entries.back().downloadableSegment) {
                    LOG_ASSERT(false, "Attempt to overwrite video slot before it is delivered");
                }
                else {
                    slot->slots[ABR_STREAM_VIDEO].entries.pop_back();
                }
            }
            slot->slots[streamType].entries.push_back(newEntry);
        }
    }

    bool SyncStoreSlot::isStreamAtEnd(ABR_STREAM_TYPE streamType) {
        bool atEnd = false;
        if (NULL != slot.get()) {
            atEnd = !slot->slots[streamType].isEnabled || (!slot->slots[streamType].entries.empty() && slot->slots[streamType].entries.back().atEnd);
        }
        return atEnd;
    }

    bool SyncStoreSlot::isAtEnd() {
        bool end = false;
        if(slot.get() == NULL) {
            // haven't created a slot yet, can't be at end?
            LOG_ERROR("Slot is not active, can not tell if atEnd");
        } else {
            const bool videoAtEnd = isStreamAtEnd(ABR_STREAM_VIDEO);
            const bool audioAtEnd = isStreamAtEnd(ABR_STREAM_AUDIO);
            const bool subtitleAtEnd = isStreamAtEnd(ABR_STREAM_SUBTITLE);
            end = videoAtEnd && audioAtEnd && subtitleAtEnd;
        }
        return end;
    }

    void SyncStoreSlot::deliverEnd(BaseDeliveryQueue &deliveryQueue) {
        // we have noticed the end of the asset has been reached, let's tell the deliverer
        // create a dummy chunk with an END_OF_STREAM segment
        porting::shared_ptr<SegmentCount> segmentCount(new SegmentCount(0,0,0));
        porting::shared_ptr<DownloadableSegment> endSegment(new DownloadableSegment(segmentCount));
        porting::shared_ptr<Chunk> endChunk(new Chunk(endSegment, Chunk::SEGMENT_VIDEO_END, Chunk::REQUIRES_PACING));

        porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList(new abr::deliverer::unpaced::TsSegment::LIST);
        abr::deliverer::unpaced::TsSegment::LIST &segments = *static_cast<abr::deliverer::unpaced::TsSegment::LIST*>(anonymousTypedSegmentList.get());

        abr::deliverer::unpaced::TsSegment::Timestamp timestamp(false, iso13818_1::PCR());
        const abr::deliverer::unpaced::TsSegment endOfStreamChunk(static_cast<unsigned char*>(NULL), 0, timestamp, true, true, abr::deliverer::unpaced::Segment::END_OF_STREAM);
        segments.push_back(endOfStreamChunk);

        endChunk->associateSegmentList<abr::deliverer::unpaced::TsSegment::LIST>(anonymousTypedSegmentList);

        deliveryQueue.publish(endChunk);
        // reset the slot's state
        if (slot.get() != NULL) {
            //new slot still requires millseconds as main duration so scale down
            initialise(DurationHelpers::nanosToMillis(slot->getTargetDuration()), slot->slots[ABR_STREAM_AUDIO].isEnabled, 0, slot->slots[ABR_STREAM_SUBTITLE].isEnabled, 0);
        }
    }

    DurationMs SyncStoreSlot::getDuration() const {
        return (slot.get() == NULL) ? 0 : DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO]));
    }

    DurationMs SyncStoreSlot::getTargetDurationMs() const {
        return (slot.get() == NULL) ? 0 : DurationHelpers::nanosToMillis(slot->getTargetDuration());
    }

    DurationMs SyncStoreSlot::toggleSubtitlesSet(bool enabled, DurationMs subCatchup) {
        const DurationNanos oldHangover = slot->slots[ABR_STREAM_SUBTITLE].isEnabled ? slot->slots[ABR_STREAM_SUBTITLE].getHangoverNanos() : 0;
        slot->slots[ABR_STREAM_SUBTITLE].isEnabled = enabled;
        slot->slots[ABR_STREAM_SUBTITLE].setHangoverMs(-subCatchup);
        if (enabled && slot->delivered) {
            // If the slot has already been delivered, a new one is needed for the extra subtitles.
            nextSlot(0);
            subtitleCatchupOverride = true;
            subtitleCatchupNeedExtraHangoverAdded = true;
        } else if (!enabled) {
            if (!slot->delivered) {
                // If the slot is already delivered then it will have already been freed.
                // otherwise we need to free the data here.
                for (porting::list<SlotEntry>::iterator entry = slot->slots[ABR_STREAM_SUBTITLE].entries.begin(); entry != slot->slots[ABR_STREAM_SUBTITLE].entries.end(); ++entry) {
                    (void)entry->freeFragment();
                }
            }
            LOG_MESSAGE("Subtitles have been disabled. Throwing away any currently in the delivery slot");
            slot->slots[ABR_STREAM_SUBTITLE].entries.clear();
            slot->slots[ABR_STREAM_SUBTITLE].startingPTS.reset();
            // normally we would reset subtitleCatchupOverride here, but if the slot was created with
            // zero target duration then we need to keep subtitleCatchupOverride set to avoid confusing
            // the videoSlotFull() function it will be reset anyway when the next slot is created,
            // leaving it enabled will only affect very rapid switching of subtitles on and off
            subtitleCatchupNeedExtraHangoverAdded = false;
        } else {
            // enabled and !delivered yet
            // even if we are not starting a new slot, we want to update the subtitle hangover once we discover the segment duration
            subtitleCatchupNeedExtraHangoverAdded = true;
        }
        return DurationHelpers::nanosToMillis(oldHangover);
    }

    bool SyncStoreSlot::inSubtitlesCatchup() const {
        return subtitleCatchupOverride;
    }

    bool SyncStoreSlot::needExtraSubtitlesHangover() const {
        return subtitleCatchupNeedExtraHangoverAdded;
    }

    void SyncStoreSlot::addSubtitlesHangover(DurationMs extraHangover) {
        if (subtitleCatchupNeedExtraHangoverAdded) {
            slot->slots[ABR_STREAM_SUBTITLE].setHangoverNanos(slot->slots[ABR_STREAM_SUBTITLE].getHangoverNanos() + DurationHelpers::Ms(extraHangover));
            subtitleCatchupNeedExtraHangoverAdded = false;
        }
    }

    bool SyncStoreSlot::hasBeenDelivered() const {
        return slot->delivered;
    }

    DurationMs SyncStoreSlot::howMuchDataNeededToFillSlot(const ABR_STREAM_TYPE streamType, const  DurationMs estimatedSlotDuration) const {
        DurationNanos extraNeeded = 0;
        if(slot.get() == NULL) {
            LOG_ERROR("DeliverySlot is not active");
        } else {
            if (slot->slots[streamType].isEnabled) {
                if (streamType == ABR_STREAM_VIDEO) {
                    extraNeeded = slot->slots[ABR_STREAM_VIDEO].entries.empty() ? DurationHelpers::Ms(estimatedSlotDuration) : 0;
                }
                else {
                    extraNeeded = DurationHelpers::Ms(estimatedSlotDuration) - accumulateSlotDuration(slot->slots[streamType]);
                }
            }
        }
        if((extraNeeded < 0) ||
           (!slot->slots[streamType].entries.empty() && (slot->slots[streamType].entries.back().nextEntryPertainsToDifferentPeriod())))
        {
            extraNeeded = 0;
        }
        return DurationHelpers::nanosToMillis(extraNeeded);
    }

    bool SyncStoreSlot::haveDeliveredVideo() const {
        return deliveredFirstVideoSegment;
    }

    void SyncStoreSlot::notifyIframeDelivery() {
        deliveredFirstVideoSegment = true;
    }

    bool SyncStoreSlot::missingSegmentExistsInSlot() {
        bool missingSegmentExists = false;

        for (SlotMap::iterator streamIter = slot->slots.begin(); streamIter != slot->slots.end(); ++streamIter) {
            for (porting::list<SlotEntry>::iterator entry = streamIter->second.entries.begin(); entry != streamIter->second.entries.end(); ++entry) {
                missingSegmentExists |= entry->missingSegment;
            }
        }

        return missingSegmentExists;
    }

    unsigned long SyncStoreSlot::getVideoSegmentId() {
        porting::list<SlotEntry>& vidEntries = slot->slots[ABR_STREAM_VIDEO].entries;
        return (vidEntries.empty() || vidEntries.front().atEnd) ? 0 :
            vidEntries.front().downloadableSegment->getSegmentId();
    }

    void SyncStoreSlot::setLive(const bool isLive) {
        m_isLive = isLive;
    }

    void SyncStoreSlot::validateIncomingPts(ABR_STREAM_TYPE streamType, ABR_PTS_90_KHZ pts) {
        // We only want to perform validation for what will be the first entry in each stream's lot, and we have an estimated PTS
        if (slot->slots[streamType].entries.empty() && slot->slots[streamType].estdNextPts != ABR_PTS_90_KHZ_UNDEFINED) {
            // If the pts is within 1 second of expected, definitely a good match and can continue
            ABR_PTS_90_KHZ ptsGap = pts > slot->slots[streamType].estdNextPts ? pts - slot->slots[streamType].estdNextPts : slot->slots[streamType].estdNextPts - pts;
            if (ptsGap > iso13818_1::PCR().fromMilliseconds(1000).getBase()) {
                // gap is larger than 1 second.
                LOG_LOW("PTS out by more than a second of expected value");
                DurationMs durationToUse = DurationHelpers::nanosToMillis(slot->slots[streamType].pendingFragmentDuration);
                if (durationToUse == 0) {
                    // TODO double check this should be minus and not plus!
                    durationToUse = DurationHelpers::nanosToMillis(slot->getTargetDuration() - slot->slots[streamType].hangover);
                }
                if (ptsGap > iso13818_1::PCR().fromMilliseconds(durationToUse).getBase()) {
                    LOG_WARNING("PTS is out by more than deemed acceptable.  Expected PTS: "
                        + porting::lexical_cast<porting::string>(slot->slots[streamType].estdNextPts) + " Actual PTS: "
                        + porting::lexical_cast<porting::string>(pts));
                    // Cancel download, this will try the segment ahead then behind for a better fit
                    if (pts < slot->slots[streamType].estdNextPts && m_callbacks.canGetNext(streamType)) {
                        slot->slots[streamType].cancelRequested = true;
                    }
                    else if (slot->slots[streamType].estdNextPts < pts && m_callbacks.canGetPrevious(streamType)) {
                        slot->slots[streamType].cancelRequested = true;
                    }
                }
            }
        }
    }

    void SyncStoreSlot::addPts(ABR_STREAM_TYPE streamType, Pts90KHzValue pts, bool positioning, bool afterDiscontinuity) {
        if (pts.pts != ABR_PTS_90_KHZ_UNDEFINED) {
            if (positioning) {
                if (slot->slots[streamType].startingPTS.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                    slot->slots[streamType].startingPTS = pts;
                    afterAddPts();
                }
            }
            else if (!afterDiscontinuity) {
                // We are streaming. Validate as well as possible whether this is the correct segment
                validateIncomingPts(streamType, pts.pts);
            }
        }
    }

    void SyncStoreSlot::afterAddPts()
    {
        if (allSynced()) {
            syncFinished = true;
            LOG_LOW("Position: Completed!");
            // HlsProtocol will check finished flag and create delivery slot and move to streaming
        }
        else {
            if (allDownloadsProvidedPts()) {
                ifNotSynced();
            }
        }
    }

    bool SyncStoreSlot::afterCompletedDownload()
    {
        bool newDownloadsNeeded = false;
        if (allSynced()) {
            // waiting for streaming to start, do nothing
        }
        else {
            if (allDownloadsCompleted()) {
                ifNotSynced();
                newDownloadsNeeded = true;
            }
            else {
                // an active download hasn't provided PTS before this download completed, wait for it to do something
            }
        }
        return newDownloadsNeeded;
    }

    bool SyncStoreSlot::allDownloadsCompleted() {
        bool anyCompleted = false;
        bool allCompleted = true;
        for (SlotMap::iterator streamIter = slot->slots.begin(); streamIter != slot->slots.end(); ++streamIter) {
            if (streamIter->second.isEnabled) {
                if (!streamIter->second.downloadComplete) {
                    allCompleted = false;
                }
                else {
                    anyCompleted = true;
                }
            }
        }
        return anyCompleted && allCompleted;
    }

    bool SyncStoreSlot::allDownloadsProvidedPts() {
        bool anyPtsProvided = false;
        bool allPtsProvided = true;
        for (SlotMap::iterator streamIter = slot->slots.begin(); streamIter != slot->slots.end(); ++streamIter) {
            if (streamIter->second.isEnabled) {
                if (streamIter->second.startingPTS.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                    allPtsProvided = false;
                }
                else {
                    anyPtsProvided = true;
                }
            }
        }
        return anyPtsProvided && allPtsProvided;
    }

    SyncStoreSlot::SYNC_OPTIONS SyncStoreSlot::slotSyncedWithVideo(ABR_STREAM_TYPE streamType) {
        SYNC_OPTIONS syncOption = DISABLED;
        if (streamType != ABR_STREAM_VIDEO) {
            if (slot->slots[streamType].isEnabled) {
                iso13818_1::PCR slotPts = slot->slots[streamType].startingPTS.asPCR();
                DurationMs slotDuration = DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[streamType]));
                // if the slot has no entries use the duration of the pending segment
                if (slotDuration == 0) {
                    slotDuration = DurationHelpers::nanosToMillis(slot->slots[streamType].pendingFragmentDuration);
                }
                if (slotPts.isValid()) {
                    iso13818_1::PCR vidPts = slot->slots[ABR_STREAM_VIDEO].startingPTS.asPCR();

                    DurationMs vidDuration = DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO]));
                    // if the video's slot has no entries use the duration of the pending segment
                    if (vidDuration == 0) {
                        vidDuration = DurationHelpers::nanosToMillis(slot->slots[ABR_STREAM_VIDEO].pendingFragmentDuration);
                    }

                    m3u8::NEXT_FRAGMENT_DIRECTION nextFragmentToTry = m3u8::DIRECTION_NEXT;
                    if (m3u8::M3u8Timeline::isPtsSynchronizedWithVideo(vidPts, vidDuration,
                        slotPts, slotDuration,
                        nextFragmentToTry,
                        streamType,
                        true))
                    {
                        syncOption = SYNCED;
                    }
                    else {
                        if (nextFragmentToTry == m3u8::DIRECTION_NEXT) {
                            syncOption = TRY_NEXT;
                        }
                        else if (nextFragmentToTry == m3u8::DIRECTION_PREVIOUS) {
                            syncOption = TRY_PREVIOUS;
                        }
                        else {
                            // no idea which segment to aim for next
                            syncOption = NOT_SYNCED;
                        }
                    }
                }
                else {
                    syncOption = NEED_PTS;
                }
            }
            else {
                syncOption = DISABLED;
            }
        }
        else {
            if (slot->slots[ABR_STREAM_VIDEO].isEnabled) {
                // video is always synced with itself!
                syncOption = SYNCED;
            }
            else {
                // can we handle audio only channels?
                // probably not
                syncOption = DISABLED;
            }
        }
        return syncOption;
    }

    bool SyncStoreSlot::allSynced() {
        bool synced = false;
        iso13818_1::PCR refPts;

        if (slot->slots[ABR_STREAM_VIDEO].isEnabled) {
            if (slot->slots[ABR_STREAM_VIDEO].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                refPts = slot->slots[ABR_STREAM_VIDEO].startingPTS.asPCR();
            }
        }
        else {
            /// @TODO handle audio only channels?
        }

        if (refPts.isValid()) {
            bool anySynced = false;
            bool allEnabledAreSynced = true;
            for (SlotMap::iterator streamIter = slot->slots.begin(); streamIter != slot->slots.end(); ++streamIter) {

                switch (slotSyncedWithVideo(streamIter->first))
                {
                case DISABLED:
                    break;
                case SYNCED:
                    anySynced = true;
                    break;
                case NEED_PTS:
                    allEnabledAreSynced = false;
                    break;
                case TRY_NEXT:
                    if (slot->slots[streamIter->first].attemptNumber > 3) {
                        anySynced = true;
                    }
                    else {
                        // synced with previous means that this segment is synced with the segment before the current video segment
                        // we should try the next segment of the current type
                        if (m_callbacks.canGetNext(streamIter->first)) {
                            allEnabledAreSynced = false;
                            if (!slot->slots[streamIter->first].cancelRequested) {
                                slot->slots[streamIter->first].cancelRequested = true;
                                LOG_LOW("Position: Requesting cancel for " + to_string(streamIter->first) + " to try next");
                            }
                        }
                        else {
                            anySynced = true;
                            LOG_LOW("Position: Not cancelling, can't get any later than current segment for " + to_string(streamIter->first));
                        }
                    }
                    break;
                case TRY_PREVIOUS:
                    if (slot->slots[streamIter->first].attemptNumber > 3) {
                        anySynced = true;
                    }
                    else {
                        // synced with next means that this segment is synced with the segment after the current video segment
                        // we should try the previous segment of the current type
                        if (m_callbacks.canGetPrevious(streamIter->first)) {
                            allEnabledAreSynced = false;
                            if (!slot->slots[streamIter->first].cancelRequested) {
                                slot->slots[streamIter->first].cancelRequested = true;
                                LOG_LOW("Position: Requesting cancel for " + to_string(streamIter->first) + " to try previous");
                            }
                        }
                        else {
                            anySynced = true;
                            LOG_LOW("Position: Not cancelling, can't get any earlier than current segment for " + to_string(streamIter->first));
                        }
                    }
                    break;
                case NOT_SYNCED:
                default:
                    allEnabledAreSynced = false;
                    if (!slot->slots[streamIter->first].cancelRequested) {
                        slot->slots[streamIter->first].cancelRequested = true;
                        LOG_LOW("Position: Requesting cancel for " + to_string(streamIter->first) + ", not synced");
                    }
                    break;
                }
            }
            synced = anySynced && allEnabledAreSynced;
        }
        return synced;
    }

    void SyncStoreSlot::ifNotSynced() {
        // check if it is just a problem with subtitles
        if (slot->slots[ABR_STREAM_VIDEO].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED) {
            iso13818_1::PCR videoSlotPts = slot->slots[ABR_STREAM_VIDEO].startingPTS.asPCR();
            if (slot->slots[ABR_STREAM_SUBTITLE].isEnabled) {
                if (!slot->slots[ABR_STREAM_AUDIO].isEnabled) {
                    // just Video and Subtitles
                    if (slot->slots[ABR_STREAM_SUBTITLE].startingPTS.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                        // didn't get a good PTS for the subtitles
                        LOG_LOW("Position: Subtitles problem");
                        // try next and previous segments if possible
                        // if none of them have PTS then just use this one
                    }
                    else {
                        iso13818_1::PCR subtitleSlotPts = slot->slots[ABR_STREAM_SUBTITLE].startingPTS.asPCR();
                        // see if subtitles and video are synced
                        m3u8::NEXT_FRAGMENT_DIRECTION nextFragmentToTry = m3u8::DIRECTION_NEXT;
                        if (m3u8::M3u8Timeline::isPtsSynchronizedWithVideo(videoSlotPts,
                            DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO])),
                            subtitleSlotPts,
                            DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE])),
                            nextFragmentToTry,
                            ABR_STREAM_SUBTITLE,
                            false))
                        {
                            // subtitles and video are synced, must be a problem with algorithm
                            LOG_ERROR("SYNC ALGORITHM BROKEN");
                        }
                        else {
                            LOG_LOW("Position: Subtitles and Video not synced: delta=" +
                                porting::lexical_cast<porting::string>(static_cast<DurationMs>((videoSlotPts - subtitleSlotPts).toMilliseconds())) + "ms");
                        }
                    }
                }
                else {
                    if (slot->slots[ABR_STREAM_AUDIO].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                        iso13818_1::PCR audioSlotPts = slot->slots[ABR_STREAM_AUDIO].startingPTS.asPCR();
                        // see if audio and video are synced
                        m3u8::NEXT_FRAGMENT_DIRECTION nextFragmentToTry = m3u8::DIRECTION_NEXT;
                        if (m3u8::M3u8Timeline::isPtsSynchronizedWithVideo(videoSlotPts,
                            DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO])),
                            audioSlotPts,
                            DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO])),
                            nextFragmentToTry,
                            ABR_STREAM_AUDIO,
                            false))
                        {
                            // audio and video are synced, must be a problem with subtitles
                            if (slot->slots[ABR_STREAM_SUBTITLE].startingPTS.pts == ABR_PTS_90_KHZ_UNDEFINED) {
                                // didn't get a good PTS for the subtitles
                                LOG_LOW("Position: Subtitles problem");
                                // try next and previous segments if possible
                                // if none of them have PTS then just use this one
                            }
                            else {
                                // got a subtitle PTS
                                iso13818_1::PCR subtitleSlotPts = slot->slots[ABR_STREAM_SUBTITLE].startingPTS.asPCR();
                                LOG_LOW("Position: Audio and Video synced, Subtitles not synced: delta=" +
                                    porting::lexical_cast<porting::string>(static_cast<DurationMs>((videoSlotPts - subtitleSlotPts).toMilliseconds())) + "ms");
                                // find new subtitles to download?
                            }
                        }
                        else {
                            // must be a problem with audio and video sync
                            LOG_LOW("Position: Audio and Video are not synced: delta=" +
                                porting::lexical_cast<porting::string>(static_cast<DurationMs>((videoSlotPts - audioSlotPts).toMilliseconds())) + "ms");
                            // record this audio fragment attempt
                            // check if we have had three tries
                            // if had too many tries, pick best (or first if none are better) and get on with streaming
                            // otherwise pick a better fragment based on delta

                            // if new fragment has already been tried, use it

                            iso13818_1::PCR subtitleSlotPts = slot->slots[ABR_STREAM_SUBTITLE].startingPTS.asPCR();
                            // see if subtitles and video are synced
                            nextFragmentToTry = m3u8::DIRECTION_NEXT;
                            if (m3u8::M3u8Timeline::isPtsSynchronizedWithVideo(videoSlotPts,
                                DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO])),
                                subtitleSlotPts,
                                DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_SUBTITLE])),
                                nextFragmentToTry,
                                ABR_STREAM_SUBTITLE,
                                false))
                            {
                                // subtitles and video are synced, must be a problem with algorithm
                            }
                            else {
                                LOG_LOW("Position: Subtitles and Video not synced: delta=" +
                                    porting::lexical_cast<porting::string>(static_cast<DurationMs>((videoSlotPts - subtitleSlotPts).toMilliseconds())) + "ms");
                            }
                        }
                    }
                    else {
                        // must be a problem with audio and video sync
                        LOG_LOW("Position: Audio and Video are not synced");
                    }
                }
            }
            else {
                if (slot->slots[ABR_STREAM_AUDIO].startingPTS.pts != ABR_PTS_90_KHZ_UNDEFINED) {
                    iso13818_1::PCR audioSlotPts = slot->slots[ABR_STREAM_AUDIO].startingPTS.asPCR();
                    // see if audio and video are synced
                    m3u8::NEXT_FRAGMENT_DIRECTION nextFragmentToTry = m3u8::DIRECTION_NEXT;
                    if (m3u8::M3u8Timeline::isPtsSynchronizedWithVideo(videoSlotPts,
                        DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_VIDEO])),
                        audioSlotPts,
                        DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[ABR_STREAM_AUDIO])),
                        nextFragmentToTry,
                        ABR_STREAM_AUDIO,
                        false))
                    {
                        // audio and video are synced, must be a problem with algorithm
                        LOG_ERROR("SYNC ALGORITHM BROKEN");
                    }
                    else {
                        // must be a problem with audio and video sync
                        LOG_LOW("Position: Audio and Video are not synced: delta=" +
                            porting::lexical_cast<porting::string>(static_cast<DurationMs>((videoSlotPts - audioSlotPts).toMilliseconds())) + "ms");
                        // record this audio fragment attempt
                        // check if we have had three tries
                        // if had too many tries, pick best (or first if none are better) and get on with streaming
                        // otherwise pick a better fragment based on delta

                        // if new fragment has already been tried, use it
                    }
                }
                else {
                    // must be a problem with audio and video sync
                    LOG_LOW("Position: Audio and Video are not synced");
                }
            }
        }
        else {
            LOG_LOW("Position: Video PTS not known!");
        }

        // look at playlist durations to discover better targets based on PTS values
        // mark downloads to be cancelled if they have better matches
        // wait for each download to complete/cancel, trigger next download

        // how to handle subtitles with no PTS values (like missing chunks?)
        // test case of VOD asset with subtitles only at end, all other subtitles files have no cue values eg no PTS
        // do we download first video chunk, then download every subtitle chunk until we find one with a cue value, then extrapolate a PTS value for the first subtitle chunk and see if synced?
        // slow and error prone? won't work in live?
        // use same delivery slots as streaming but allow gaps?
        // allow one segment look ahead?

        // treat subtitles as less vital than audio!

        // how to handle missing chunks? - want to start delivery but stay in positioning mode?
    }

    void SyncStoreSlot::forceSync(ABR_STREAM_TYPE streamType) {
        if (slot->slots[streamType].isEnabled) {
            slot->slots[streamType].startingPTS = slot->slots[ABR_STREAM_VIDEO].startingPTS;
            if (!slot->slots[streamType].entries.empty() && !slot->slots[ABR_STREAM_VIDEO].entries.empty()) {
                // should always be true but better safe than sorry
                slot->slots[streamType].entries.front().setDurationMs(slot->slots[ABR_STREAM_VIDEO].entries.front().getDurationInMs());
            }
            LOG_LOW("Position: Forced " + to_string(streamType) + " to sync with video!");

            afterAddPts();

        }
    }

    int SyncStoreSlot::getAttemptCount(ABR_STREAM_TYPE streamType) {
         return slot->slots[streamType].isEnabled ? static_cast<int>(slot->slots[streamType].attemptNumber) : 0;
    }

    void SyncStoreSlot::disableSlot(ABR_STREAM_TYPE streamType) {
        slot->slots[streamType].isEnabled = false;
    }


    bool SyncStoreSlot::continueTransfer(ABR_STREAM_TYPE streamType) {
        return !slot->slots[streamType].cancelRequested;
    }

    bool SyncStoreSlot::completedDownload(ABR_STREAM_TYPE streamType,
        const porting::shared_ptr<DownloadableSegment>& downloadableSegment,
        const HttpHandleWrapper::Ptr& handle,
        const Fragment& fragment, bool doesNextSegmentPertainToNextPeriod) {

        SlotEntry theSlot;
        theSlot.handle = handle;
        theSlot.fragment = fragment;
        theSlot.downloadableSegment = downloadableSegment;
        theSlot.padding = padding[streamType];
        theSlot.setNextEntryPertainsToDifferentPeriod(doesNextSegmentPertainToNextPeriod);
        if (slot->slots[streamType].pendingFragmentDuration != 0) {
            theSlot.setDurationNanos(slot->slots[streamType].pendingFragmentDuration);
        }
        slot->slots[streamType].entries.push_back(theSlot);
        LOG_LOW("Position: " + to_string(streamType) + " completedDownload");

        slot->slots[streamType].downloadInProgress = false;
        slot->slots[streamType].downloadComplete = true;

        return afterCompletedDownload();
    }

    bool SyncStoreSlot::failedDownload(ABR_STREAM_TYPE streamType) {
        LOG_LOW("Position: " + to_string(streamType) + " failedDownload");

        slot->slots[streamType].downloadInProgress = false;

        if (slot->slots[streamType].cancelRequested) {
            // expected failure
        }
        else {
            LOG_WARNING("Unexpected failed download during positioning");
            // download failed, so forget we saw a PTS value for this slot
            // this will force the download to be retried
            slot->slots[streamType].startingPTS.reset();
        }

        //TODO? Do we need to pop_back in this function? Depends when things are added

        // claim the download completed, so we look for offsets based on PTS values
        slot->slots[streamType].downloadComplete = true;
        afterCompletedDownload();
        if (allDownloadsCompleted()) {
            // force a retry attempt, make sure we don't start delivery before retry completes download
            slot->slots[streamType].downloadComplete = false;
            return true;
        }
        else {
            return false;
        }
    }

    iso13818_1::PCR SyncStoreSlot::getPtsAndDuration(ABR_STREAM_TYPE streamType, DurationMs &duration) {
        const StreamSlotState& sss = slot->slots[streamType];
        duration = DurationHelpers::nanosToMillis(accumulateSlotDuration(sss));
        // todo pending duration helpful?
        return (sss.isEnabled ? sss.startingPTS.asPCR() : iso13818_1::PCR());
    }

    bool SyncStoreSlot::downloadInProgress(ABR_STREAM_TYPE streamType) {
        return (slot->slots[streamType].isEnabled ? static_cast<bool>(slot->slots[streamType].downloadInProgress) : false);
    }

    bool SyncStoreSlot::downloadNeeded(ABR_STREAM_TYPE streamType) {
        return slot->slots[streamType].isEnabled && slot->slots[streamType].entries.empty();
    }

    bool SyncStoreSlot::finishedPositioning() {
        bool retVal = syncFinished && !finishReported;
        finishReported = syncFinished;
        return retVal;
    }

    bool SyncStoreSlot::synchronised() const {
        return syncFinished;
    }

    void SyncStoreSlot::updateDuration(ABR_STREAM_TYPE streamType, DurationMs duration) {
        slot->slots[streamType].pendingFragmentDuration = DurationHelpers::Ms(duration);

        if (streamType == ABR_STREAM_VIDEO) {
            slot->setTargetDuration(DurationHelpers::Ms(duration));
        }
    }

    void SyncStoreSlot::incrementFailureCount(ABR_STREAM_TYPE streamType) {
        slot->slots[streamType].attemptNumber++;
    }

    int SyncStoreSlot::getFailureCount(ABR_STREAM_TYPE streamType) {
        return slot->slots[streamType].attemptNumber;
    }

    void SyncStoreSlot::resetFailureCount(ABR_STREAM_TYPE streamType) {
        slot->slots[streamType].attemptNumber = 1;
    }

    void SyncStoreSlot::enableSlot(ABR_STREAM_TYPE streamType) {
        slot->slots[streamType].isEnabled = true;
    }

    void SyncStoreSlot::setIsEnabled(ABR_STREAM_TYPE streamType, bool isStreamEnabled) {
        slot->slots[streamType].isEnabled = isStreamEnabled;
    }

    bool SyncStoreSlot::isEnabled(const ABR_STREAM_TYPE streamType) {
        return slot->slots[streamType].isEnabled;
    }

    DurationMs SyncStoreSlot::getTotalDelivered(ABR_STREAM_TYPE streamType) {
        return DurationHelpers::nanosToMillis(slot->slots[streamType].totalDelivered);
    }

    ABR_PTS_90_KHZ SyncStoreSlot::getEstimatedNextPts(ABR_STREAM_TYPE streamType) {
        ABR_PTS_90_KHZ pts = slot->slots[streamType].startingPTS.pts;
        if (pts != ABR_PTS_90_KHZ_UNDEFINED) {
            pts += (DurationHelpers::nanosToMillis(accumulateSlotDuration(slot->slots[streamType], false)) * 90);
        } else {
            // pts is ABR_PTS_90_KHZ_UNDEFINED, can't estimate next PTS
        }
        return pts;
    }

} // namespace abr // LCOV_EXCL_LINE
