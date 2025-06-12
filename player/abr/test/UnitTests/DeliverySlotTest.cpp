/*
 * Copyright (c) 2019: Synamedia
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

#include "GtestHelper.h"
#include "gtest/gtest.h"

#include "SyncStoreSlot.h"
#include "AsyncCallbackHelper.h"
#include "IsoBmffSegmentSplitter.h"
#include "IsoBmffSegmentParser.h"
#include "SoftwarePCR.h"
namespace abr {

    struct deliveryStatus
    {
        Primitive<int> videoCount;
        Primitive<int> audioCount;
        Primitive<int> subtitleCount;

        Primitive<DurationMs> videoDuration;
        Primitive<DurationMs> audioDuration;
        Primitive<DurationMs> subtitleDuration;

        void reset() {
            videoCount.reset();
            audioCount.reset();
            subtitleCount.reset();
            videoDuration.reset();
            audioDuration.reset();
            subtitleDuration.reset();
        }

        void expectCount(int video, int audio, int subtitle) {
            EXPECT_EQ(video, videoCount.value());
            EXPECT_EQ(audio, audioCount.value());
            EXPECT_EQ(subtitle, subtitleCount.value());
        }
        void expectDuration(DurationMs video, DurationMs audio, DurationMs subtitle) {
            EXPECT_EQ(video, videoDuration.value());
            EXPECT_EQ(audio, audioDuration.value());
            EXPECT_EQ(subtitle, subtitleDuration.value());
        }
    };

    class DoNothing: public IPositioningCallbacks {
        virtual bool canGetNext(ABR_STREAM_TYPE streamType) { return true; }
        virtual bool canGetPrevious(ABR_STREAM_TYPE streamType) {return true;}
    };

    class DeliverySlotTest : public testing::Test
    {
    protected:
        AllocatingDummyAsyncDownloadClient m_httpDownloadClient;
        porting::map<ABR_STREAM_TYPE, HttpHandleWrapper::Ptr> m_httpHandles;
        NullChunkSegmenterProvider m_segmenter;
        NullDeliveryQueue m_deliveryQueue;
        DoNothing nothing;
        SyncStoreSlot m_slot;
        SoftwarePCR pcr;
        IsoBmffAudioSegmentSplitter splitter;
        porting::shared_ptr<IsoBmffSegmentParser> segParser;

    public:

        DeliverySlotTest():
            nothing(DoNothing())
            , m_slot(nothing)
            , splitter(pcr){

            m_httpHandles[ABR_STREAM_VIDEO] = HttpHandleWrapper::create(m_httpDownloadClient, VideoMemoryPool, 10000000, 0);
            m_httpHandles[ABR_STREAM_AUDIO] = HttpHandleWrapper::create(m_httpDownloadClient, AudioMemoryPool, 10000000, 0);
            m_httpHandles[ABR_STREAM_SUBTITLE] = HttpHandleWrapper::create(m_httpDownloadClient, SubtitleMemoryPool, 10000000, 0);
        }

        bool addVideo(DurationMs d, bool nextEntryPertainToDifferentPeriod = false) {
            porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0, 0, 0));
            ByteRangeUri uriDetails(make_pair(Uri("test"), Uri("")));
            //A TS parser is needed
            porting::shared_ptr<SegmentParserBase> parser(new TSSegmentParser(m_segmenter.getSplitter()));
            porting::shared_ptr<DownloadableSegment> seg(new DownloadableSegment(segCount, uriDetails, "", 0, "1000", 1000000, parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_VIDEO));

            Fragment fragment;
            fragment.push_back(m_httpDownloadClient.allocateDummyData(10000*188));
            return m_slot.addToSlot(VideoMemoryPool, d, seg, ABR_STREAM_VIDEO, m_httpHandles[ABR_STREAM_VIDEO], fragment, nextEntryPertainToDifferentPeriod);
        }

        bool addAudio(DurationMs d, bool nextEntryPertainToDifferentPeriod = false) {
            porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0, 0, 0));
            ByteRangeUri uriDetails(make_pair(Uri("test"), Uri("")));
            //A TS parser is needed
            porting::shared_ptr<SegmentParserBase> parser(new TSSegmentParser(m_segmenter.getSplitter()));
            porting::shared_ptr<DownloadableSegment> seg(new DownloadableSegment(segCount, uriDetails, "", 0, "1000", 1000000, parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_AUDIO));
            
            Fragment fragment;
            fragment.push_back(m_httpDownloadClient.allocateDummyData(1000*188));
            return m_slot.addToSlot(AudioMemoryPool, d, seg, ABR_STREAM_AUDIO, m_httpHandles[ABR_STREAM_AUDIO], fragment,nextEntryPertainToDifferentPeriod);
        }

        bool addMissingAudioSegment(DurationMs duration, bool nextEntryPertainToDifferentPeriod = false) {

            porting::shared_ptr<porting::vector<char> > initSeg(new porting::vector<char>);
            ByteRangeUri uriDetails(make_pair(Uri("test"), Uri("")));

            segParser.reset (new IsoBmffSegmentParser(initSeg, splitter));
            porting::shared_ptr<SegmentCount> count(new SegmentCount(0, 1, 1));
            porting::shared_ptr<DownloadableSegment> dls(new DownloadableSegment(count, uriDetails, "", 0, "1000", 1000000, segParser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_AUDIO));

            dls->setSegmentDurationMs(1000, DownloadableSegment::GuesstimatedDuration);
            return m_slot.addMissingSegmentToSlot(ABR_STREAM_AUDIO, duration, dls,nextEntryPertainToDifferentPeriod);
        }

        DurationMs getMissingSegDuration() {
            return segParser->getPersistData().m_softAudioPcr.m_estimatedMissingChunkDurationMs;
        }

        bool addLowGranularityAudio(DurationNanos d, bool nextEntryPertainToDifferentPeriod = false) {
            porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0, 0, 0));
            ByteRangeUri uriDetails(make_pair(Uri("test"), Uri("")));
            //A TS parser is needed
            porting::shared_ptr<SegmentParserBase> parser(new TSSegmentParser(m_segmenter.getSplitter()));
            porting::shared_ptr<DownloadableSegment> seg(new DownloadableSegment(segCount, uriDetails, "", 0, "1000", 1000000, parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_AUDIO));

            Fragment fragment;
            fragment.push_back(m_httpDownloadClient.allocateDummyData(1000 * 188));
            return m_slot.addAudioWithNanoSecPrecision(d, seg, m_httpHandles[ABR_STREAM_AUDIO], fragment, nextEntryPertainToDifferentPeriod);
        }

        bool addSubtitle(DurationMs d , bool nextEntryPertainToDifferentPeriod = false) {
            porting::shared_ptr<SegmentCount> segCount(new SegmentCount(0, 0, 0));
            ByteRangeUri uriDetails(make_pair(Uri("test"), Uri("")));
            //A TS parser is needed
            porting::shared_ptr<SegmentParserBase> parser(new TSSegmentParser(m_segmenter.getSplitter()));
            porting::shared_ptr<DownloadableSegment> seg(new DownloadableSegment(segCount, uriDetails, "", 0, "1000", 1000000, parser, porting::shared_ptr<crypt::DecryptionKey>(), ABR_STREAM_SUBTITLE));

            Fragment fragment;
            fragment.push_back(m_httpDownloadClient.allocateDummyData(1880));
            return m_slot.addToSlot(SubtitleMemoryPool, d, seg, ABR_STREAM_SUBTITLE, m_httpHandles[ABR_STREAM_SUBTITLE], fragment,nextEntryPertainToDifferentPeriod);
        }
        
        /// Helper that fills slot and then delivers, reports what happened back to caller
        void fillAndDeliverOneSlot(DurationMs videoMs, DurationMs audioMs, DurationMs subtitleMs, deliveryStatus &status);

    };

    void DeliverySlotTest::fillAndDeliverOneSlot(DurationMs videoMs, DurationMs audioMs, DurationMs subtitleMs, deliveryStatus &status) {
        status.reset();

        ASSERT_TRUE(m_slot.slotIsEmpty());
        ASSERT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(videoMs));
        status.videoCount += 1;
        status.videoDuration += videoMs;

        if (!m_slot.slotFull() && audioMs > 0) {
            // add some audio, until audio is full
            do {
                status.audioCount += 1;
                status.audioDuration += audioMs;
            } while (addAudio(audioMs));
        }
        if (!m_slot.slotFull() && subtitleMs > 0) {
            // add some subtitles, until subtitles is full
            do {
                status.subtitleCount += 1;
                status.subtitleDuration += subtitleMs;
            } while (addSubtitle(subtitleMs));
        }
        // deliver slot as it is full
        ASSERT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, videoMs);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
    }

// Helper for fillAndDeliverOneSlot() that captures the test position for reporting errors
#define FILL_AND_DELIVER_ONE_SLOT(videoMs, audioMs, subtitleMs, status) do {\
    SCOPED_TRACE(testing::Message() << "fillAndDeliverOneSlot");\
    fillAndDeliverOneSlot(videoMs, audioMs, subtitleMs, status); \
} while(0)

    TEST_F(DeliverySlotTest, fillSlotVideoOnly) {
        deliveryStatus status;
        // new 10s slot for video only
        m_slot.initialise(10000, false, 0, false, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);
        
        // first slot is special, try again
        m_slot.nextSlot(10000);
        EXPECT_FALSE(m_slot.isFirstSlot());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);
    }

    TEST_F(DeliverySlotTest, fillSlotVideoAudio) {
        deliveryStatus status;
        // new 10s slot for video and audio
        m_slot.initialise(10000, true, 0, false, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 5000, 0, status);
        status.expectCount(1, 2, 0);

        // first slot is special, try again
        m_slot.nextSlot(10000);
        EXPECT_FALSE(m_slot.isFirstSlot());
        FILL_AND_DELIVER_ONE_SLOT(10000, 5000, 0, status);
        status.expectCount(1, 2, 0);
    }

    TEST_F(DeliverySlotTest, fillSlotVideoAudioPlusHang) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000); 

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(8000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(2000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add more audio to fill slot + overflow
        EXPECT_FALSE(addAudio(8000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // need less audio now
        EXPECT_EQ(4000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(addAudio(8000));
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        m_slot.nextSlot(10000);
        EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
    }

    TEST_F(DeliverySlotTest, enableSubtitlesNothingDelivered) {
        deliveryStatus status;
        // new 10s slot for video only
        m_slot.initialise(10000, false, 0, false, 0);
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);

        // first slot is special, try again
        m_slot.nextSlot(10000);
        EXPECT_FALSE(m_slot.isFirstSlot());
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());

        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        m_slot.toggleSubtitlesSet(true, 20000);
        EXPECT_FALSE(m_slot.inSubtitlesCatchup());
        EXPECT_EQ(30000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
    }

    TEST_F(DeliverySlotTest, enableSubtitlesAfterDelivery) {
        deliveryStatus status;
        // new 10s slot for video only
        m_slot.initialise(10000, false, 0, false, 0);
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);

        // first slot is special, try again
        m_slot.nextSlot(10000);
        EXPECT_FALSE(m_slot.isFirstSlot());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);

        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 0));
        m_slot.toggleSubtitlesSet(true, 20000);
        // new slot made, in catch-up
        EXPECT_TRUE(m_slot.inSubtitlesCatchup());
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(30000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 0));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
    }


    TEST_F(DeliverySlotTest, toggleSubtitlesNothingDelivered) {
        // new 10s slot for video only
        m_slot.initialise(10000, false, 0, false, 0);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        m_slot.toggleSubtitlesSet(true, 20000);
        EXPECT_FALSE(m_slot.inSubtitlesCatchup());
        EXPECT_EQ(30000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
        EXPECT_TRUE(m_slot.slotFull());

        m_slot.toggleSubtitlesSet(false, 0);
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.toggleSubtitlesSet(true, 20000);
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_FALSE(m_slot.inSubtitlesCatchup());
        
        EXPECT_EQ(30000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
        EXPECT_TRUE(m_slot.slotFull());

        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
    }

    TEST_F(DeliverySlotTest, toggleSubtitlesAfterDelivery) {
        deliveryStatus status;
        // new 10s slot for video only
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, false, 0, false, 0);
        m_slot.nextSlot(10000);

        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 0, 0, status);
        status.expectCount(1, 0, 0);

        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 0));
        m_slot.toggleSubtitlesSet(true, 20000);
        // made a new slot, with zero video
        EXPECT_TRUE(m_slot.inSubtitlesCatchup());
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(30000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 0));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);

        m_slot.toggleSubtitlesSet(false, 0);
        // slot has no video and no subtitles,
        EXPECT_TRUE(m_slot.slotFull());
        // catchup left over from original subtitle enabled call to make video look full
        EXPECT_TRUE(m_slot.inSubtitlesCatchup());
        m_slot.toggleSubtitlesSet(true, 20000);
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_TRUE(m_slot.inSubtitlesCatchup());
        EXPECT_EQ(20000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 0));
        EXPECT_TRUE(addSubtitle(10000));
        EXPECT_FALSE(addSubtitle(10000));
        EXPECT_TRUE(m_slot.slotFull());
    }

    TEST_F(DeliverySlotTest, testLowAudioGranularity) {
        // new 10s slot for video only
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());

        //Add audio with an extra 0.3 ms
        EXPECT_FALSE(addLowGranularityAudio((10000LL * 1000000LL) + 300000LL));
        EXPECT_TRUE(m_slot.slotFull());

        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());

        // start next slot
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());

        // previously the 0.3 would have been lost, and the full.
        // Update Aug-2023: Rounding to ms appears to disregard the 0.3ms, but this is still tracked in the delivery slot
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // hence why adding 0.75ms now drops the required amount by a millisecond (1.05ms).
        EXPECT_TRUE(addLowGranularityAudio(750000));
        EXPECT_EQ(9999, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));


        EXPECT_FALSE(addLowGranularityAudio((10000LL * 1000000LL) - 50000LL));
        EXPECT_TRUE(m_slot.slotFull());

    }

    // I know, not really a delivery slot test, but testing code integral to delivery slot
    TEST_F(DeliverySlotTest, testRoundTrip) {
        EXPECT_EQ(1000, DurationHelpers::nanosToMillis(DurationHelpers::Ms(1000)));
    }


    TEST_F(DeliverySlotTest, handlingUndeliveredData) {
        deliveryStatus status;
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        FILL_AND_DELIVER_ONE_SLOT(10000, 6000, 0, status);
        status.expectCount(1, 2, 0);
        status.expectDuration(10000, 12000, 0);

        // first slot is special, try again
        m_slot.nextSlot(10000);
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 10000));
        // audio hangover of 2s as we had 2x 6s segments
        EXPECT_EQ(8000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        EXPECT_FALSE(m_slot.isFirstSlot());
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());

        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(6000));
        EXPECT_FALSE(m_slot.slotFull());
        // add more audio to fill slot
        EXPECT_FALSE(addAudio(6000));
        EXPECT_TRUE(m_slot.slotFull());

        // instead of delivering, we just start a new slot
        m_slot.nextSlot(10000);
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 10000));
        // audio hangover of 2s as we had 2x 6s segments before the undelivered slot was forgotten,
        // if we didn't undo the slot correctly it would be 4s of hangover
        EXPECT_EQ(8000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_FALSE(m_slot.slotFull());

        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(6000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(2000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));

        // instead of delivering, we just start a new slot (again)
        m_slot.nextSlot(10000);
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 10000));
        // audio hangover of 2s as we had 2x 6s segments before the undelivered slot was forgotten,
        // if we didn't undo the slot correctly it would be 4s of hangover
        EXPECT_EQ(8000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
    }

    /**
     If something goes wrong elsewhere in the library and we choose streams poorly, this
     is our chance to catch it.  Using expected hangover etc, make sure the segments
     we are choosing are continually near the PTS we expect to see.
    */
    TEST_F(DeliverySlotTest, unsyncedDataWhileStreaming) {
        deliveryStatus status;
        // new 10s slot for video and audio slot with no hangover
        m_slot.initialise(10000, true, 0, false, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        m_slot.addPts(ABR_STREAM_VIDEO, Pts90KHzValue(0, PTS_FROM_CONTENT), true, false);
        m_slot.addPts(ABR_STREAM_AUDIO, Pts90KHzValue(0, PTS_FROM_CONTENT), true, false);
        EXPECT_TRUE(m_slot.continueTransfer(ABR_STREAM_VIDEO));
        EXPECT_TRUE(m_slot.continueTransfer(ABR_STREAM_AUDIO));
        addVideo(10000);
        addAudio(10000);

        EXPECT_TRUE(m_slot.slotFull());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        m_slot.deliverSlot(m_deliveryQueue, 0);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        m_slot.nextSlot(10000);

        m_slot.addPts(ABR_STREAM_VIDEO, Pts90KHzValue(900000, PTS_FROM_CONTENT), false, false);
        m_slot.addPts(ABR_STREAM_AUDIO, Pts90KHzValue(2700000, PTS_FROM_CONTENT), false, false);

        EXPECT_TRUE(m_slot.continueTransfer(ABR_STREAM_VIDEO));
        EXPECT_FALSE(m_slot.continueTransfer(ABR_STREAM_AUDIO));
        m_slot.resetSlot(ABR_STREAM_AUDIO);

        m_slot.addPts(ABR_STREAM_AUDIO, Pts90KHzValue(900000, PTS_FROM_CONTENT), false, false);
        EXPECT_TRUE(m_slot.continueTransfer(ABR_STREAM_AUDIO));


    }

    TEST_F(DeliverySlotTest, slotInvariants_streamingDashVideoAudioSubtitlesLive) {
        deliveryStatus status;
        m_slot.setLive(true);
        // new 6s slot for video and audio and subtitle slot with no hangover
        m_slot.initialise(6000, true, 0, true, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        // add video and audio segment
        EXPECT_FALSE(addVideo(6000));
        EXPECT_FALSE(addAudio(6000));
        // add smaller subtitle segment, not enough to cover video data
        bool needMoreSubtitles = addSubtitle(2000);
        // Live stream needs more subtitles
        EXPECT_TRUE(needMoreSubtitles);
        // if waiting for subtitles, can't be full!
        EXPECT_EQ(!needMoreSubtitles, m_slot.slotFull());

        while (!m_slot.slotFull()) {
            addSubtitle(2000);
        }

        if (m_slot.slotFull()) {
            m_slot.deliverSlot(m_deliveryQueue, 0);
            EXPECT_TRUE(m_slot.haveDeliveredVideo());
            m_slot.nextSlot(6000);
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 6000));
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 6000));
            // need extra subtitles to catch up - but only fetch 3 x 2s segments, always 2 segments behind video
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 6000));
        }
    }

    TEST_F(DeliverySlotTest, slotInvariants_streamingHlsVideoAudioSubtitlesLiveWithPts) {
        deliveryStatus status;
        // unlike Dash protocol, HLS sets PTS values during positioning
        m_slot.setLive(true);
        // new 6s slot for video and audio and subtitle slot with no hangover
        m_slot.initialise(6000, true, 0, true, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        Pts90KHzValue pts(90000, PTS_FROM_CONTENT);
        // add video and audio segment
        m_slot.addPts(ABR_STREAM_VIDEO, pts, true, true);
        EXPECT_FALSE(addVideo(6000));
        m_slot.addPts(ABR_STREAM_AUDIO, pts, true, true);
        EXPECT_FALSE(addAudio(6000));
        // add smaller subtitle segment, not enough to cover video data
        m_slot.addPts(ABR_STREAM_SUBTITLE, pts, true, true);
        bool needMoreSubtitles = addSubtitle(2000);
        // Live stream immediately delivers first subtitles!
        EXPECT_FALSE(needMoreSubtitles);
        // if waiting for subtitles, can't be full!
        EXPECT_EQ(!needMoreSubtitles, m_slot.slotFull());

        while (!m_slot.slotFull()) {
            pts.pts += 90000 * 2;
            m_slot.addPts(ABR_STREAM_SUBTITLE, pts, false, true);
            addSubtitle(2000);
        }
        if (m_slot.slotFull()) {
            m_slot.deliverSlot(m_deliveryQueue, 0);
            EXPECT_TRUE(m_slot.haveDeliveredVideo());
            m_slot.nextSlot(6000);
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 6000));
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 6000));
            // need extra subtitles to catch up - used recorded pts during positioning to determine initial hangover
            EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 6000));
        }
    }


    TEST_F(DeliverySlotTest, slotInvariants_streamingDashVideoAudioSubtitlesVOD) {
        deliveryStatus status;
        m_slot.setLive(false);
        // new 6s slot for video and audio and subtitle slot with no hangover
        m_slot.initialise(6000, true, 0, true, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        // add video and audio segment
        EXPECT_FALSE(addVideo(6000));
        EXPECT_FALSE(addAudio(6000));
        // add smaller subtitle segment, not enough to cover video data
        bool needMoreSubtitles = addSubtitle(2000);
        // VOD stream waits for more subtitles!
        EXPECT_TRUE(needMoreSubtitles);
        // if waiting for subtitles, can't be full!
        EXPECT_EQ(!needMoreSubtitles, m_slot.slotFull());

        while (needMoreSubtitles) {
            needMoreSubtitles = addSubtitle(2000);
        }

        if (m_slot.slotFull()) {
            m_slot.deliverSlot(m_deliveryQueue, 0);
            EXPECT_TRUE(m_slot.haveDeliveredVideo());
            m_slot.nextSlot(6000);
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_VIDEO, 6000));
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 6000));
            EXPECT_EQ(6000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 6000));
        }
    }

    TEST_F(DeliverySlotTest, slotInvariants_streamingHlsVideoAudioWithPts) {
        // SECDEV-30280 check order of arrival does not affect slot
        // did see issue with audio arriving first and thinking slot was full 

        deliveryStatus status;
        // unlike Dash protocol, HLS sets PTS values during positioning
        m_slot.setLive(true);
        // new 10s slot for video and audio and subtitle slot with no hangover
        m_slot.initialise(10000, true, 0, true, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        Pts90KHzValue pts(90000, PTS_FROM_CONTENT);
        // get PTS for positioning to complete
        m_slot.addPts(ABR_STREAM_VIDEO, pts, true, true);
        m_slot.addPts(ABR_STREAM_AUDIO, pts, true, true);
        // add video and audio segment, in that order
        EXPECT_FALSE(addVideo(10000));
        // add smaller audio segment, not enough to cover video data
        EXPECT_TRUE(addAudio(8000));
        // if waiting for audio, can't be full!
        EXPECT_FALSE(m_slot.slotFull());

        // reset

        // new 10s slot for video and audio and subtitle slot with no hangover
        m_slot.initialise(10000, true, 0, true, 0);
        EXPECT_TRUE(m_slot.isFirstSlot());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        // get PTS for positioning to complete
        m_slot.addPts(ABR_STREAM_VIDEO, pts, true, true);
        m_slot.addPts(ABR_STREAM_AUDIO, pts, true, true);
        // add video and audio segment, in other order
        // add smaller audio segment, not enough to cover video data
        EXPECT_TRUE(addAudio(8000));
        // add video
        EXPECT_FALSE(addVideo(10000));
        // if waiting for audio, can't be full!
        EXPECT_FALSE(m_slot.slotFull());
    }
   
    TEST_F(DeliverySlotTest, deliveryOfSlotAtPeriodBoundary) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000, true));
        EXPECT_FALSE(m_slot.slotFull());
        // add less audio and pass true for "nextEntryPertainToDifferentPeriod"
        EXPECT_FALSE(addAudio(8000,true));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());

        // Start the next delivery slot
        m_slot.nextSlot(10000);
        // enable slot with subtitles
        m_slot.enableSlot(ABR_STREAM_SUBTITLE);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_FALSE(addAudio(10000));
        EXPECT_FALSE(m_slot.slotFull());

       // add some subtitle and pass true for "nextEntryPertainToDifferentPeriod
        EXPECT_FALSE(addSubtitle(8000,true));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
    }

    // simuulating the below case
    // period1 - v1(10), A1(8),A2(2)
    // period2 - v1(10), A1(8),A2(1),A3(1)
    TEST_F(DeliverySlotTest, singlevideomultiaudioAtPeriodBoundary) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000,true));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(8000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(2000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add more audio to fill slot + overflow
        EXPECT_FALSE(addAudio(2000,true));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000,true));
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(7000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(3000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add some audio
        EXPECT_TRUE(addAudio(2000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(1000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add some audio
        EXPECT_FALSE(addAudio(1000,true));
        EXPECT_TRUE(m_slot.slotFull());
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
    }
    
    // simuulating the below case
    // period1 - v1(10), A1(8),A2(2) S1(10)
    // period2 - v1(10), A1(10),S1(7),S2(2),S3(1)
    TEST_F(DeliverySlotTest, singlevideomultiaudiosubtitleAtPeriodBoundary) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, true, 0);
        m_slot.nextSlot(10000);

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000,true));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(8000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(2000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add more audio to fill slot
        EXPECT_FALSE(addAudio(2000,true));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_FALSE(addSubtitle(10000,true));
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        // deliver slot as it is full
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000,true));
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add audio
        EXPECT_FALSE(addAudio(10000,true));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add some subtitle
        EXPECT_TRUE(addSubtitle(7000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(3000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        // add some subtitle
        EXPECT_TRUE(addSubtitle(2000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(1000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        // add some subtitle
        EXPECT_FALSE(addSubtitle(1000,true));
        EXPECT_TRUE(m_slot.slotFull());
        EXPECT_EQ(0, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_SUBTITLE, 10000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
    }

    // simuulating the below case
    // period1 - v1(10),v2(10) A1(8),A2(8) A3(4)
    TEST_F(DeliverySlotTest, fillSlotVideoAudioPlusHangAtPeriodBoundary) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add some audio
        EXPECT_TRUE(addAudio(8000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_EQ(2000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        // add more audio to fill slot + overflow
        EXPECT_FALSE(addAudio(8000));
        EXPECT_TRUE(m_slot.slotFull());
        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
        EXPECT_TRUE(m_slot.slotFull());
        // deliver slot as it is full
        m_slot.nextSlot(10000);
        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.slotFull());
        // add video
        EXPECT_FALSE(addVideo(10000,true));
        EXPECT_EQ(4000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());
        EXPECT_FALSE(addAudio(4000,true));
        EXPECT_TRUE(m_slot.slotFull());

        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_TRUE(m_slot.haveDeliveredVideo());
    }


    TEST_F(DeliverySlotTest, missedaudiosegmnt) {
        // new 10s slot for video and audio
        // First slot is treated differently, so initialise a zero slot then move onto the next one for normal behaviour
        m_slot.initialise(0, true, 0, false, 0);
        m_slot.nextSlot(10000);

        EXPECT_TRUE(m_slot.slotIsEmpty());
        EXPECT_FALSE(m_slot.haveDeliveredVideo());
        EXPECT_EQ(10000, m_slot.howMuchDataNeededToFillSlot(ABR_STREAM_AUDIO, 10000));
        EXPECT_FALSE(m_slot.slotFull());

        // add video
        EXPECT_FALSE(addVideo(10000));
        EXPECT_FALSE(m_slot.slotFull());
        // add audio
        EXPECT_TRUE(addAudio(8000));
        EXPECT_FALSE(m_slot.slotFull());

        EXPECT_TRUE(addMissingAudioSegment(1000,false));
        EXPECT_TRUE(m_slot.missingSegmentExistsInSlot());
        EXPECT_EQ(0,getMissingSegDuration());

        m_slot.deliverSlot(m_deliveryQueue, 10000);
        EXPECT_EQ(1000,getMissingSegDuration());
        EXPECT_TRUE(m_slot.haveDeliveredVideo());

    }

} // namespace abr
