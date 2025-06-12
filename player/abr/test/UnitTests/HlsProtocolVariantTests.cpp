/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "HlsProtocolTest.h"
#include "HlsTestHelper.h"

#include <list>

namespace abr {

    static const ABR_PTS_90_KHZ Second = 90000;

    // Code for generating a sequence of operations for a HlsProtocol test
    namespace DownloadSequence
    {
        typedef unsigned int Flags;
        typedef unsigned int Value;
        typedef std::list<Value> Operations;
        typedef std::list<Operations> OperationVariants;

        // Operations you can do to HlsProtocol
        // Provide a playlist
        // Provide a Pts value
        // Finish a download
        // For Video, Audio or Subtitles

        static const Flags VideoPtsFlag = 0x1;
        static const Flags AudioPtsFlag = 0x2;
        static const Flags SubtitlePtsFlag = 0x4;
        static const Flags VideoDoneFlag = 0x8;
        static const Flags AudioDoneFlag = 0x10;
        static const Flags SubtitleDoneFlag = 0x20;
        static const Flags VideoPlaylistFlag = 0x40;
        static const Flags AudioPlaylistFlag = 0x80;
        static const Flags SubtitlePlaylistFlag = 0x100;
        // no flags set
        static const Value NullFlag = 0;
        // All combinations fit in this number of values
        static const Value FlagCombinations = 0x200;

        /// @returns true if flag is set in value
        static bool isFlagSet(Value value, Flags flag) {
            return (value & flag) == flag;
        }

        /// @returns true if value only has a single bit set
        static bool singleBitSet(Value value) {
            // taken from http://stackoverflow.com/a/3160684/2011226
            // assumes twos-complement arithmetic
            // must use "-" to get twos-compliment arithmetic
            return (value == (value & -value));
        }

        static bool isAnyVideoFlagSet(Value value) {
            return isFlagSet(value, VideoPlaylistFlag) || isFlagSet(value, VideoDoneFlag) || isFlagSet(value, VideoPtsFlag);
        }
        static bool isVideoOrderValid(Value value) {
            bool valid = true;
            if(isFlagSet(value, VideoPlaylistFlag)) {
                if(isFlagSet(value, VideoDoneFlag) && !isFlagSet(value, VideoPtsFlag)) {
                    // done without PTS
                    valid = false;
                }
            } else {
                // no playlist, can't have any other flags
                valid = !isAnyVideoFlagSet(value);
            }
            return valid;
        }

        static bool isAnyAudioFlagSet(Value value) {
            return isFlagSet(value, AudioPlaylistFlag) || isFlagSet(value, AudioDoneFlag) || isFlagSet(value, AudioPtsFlag);
        }
        static bool isAudioOrderValid(Value value) {
            bool valid = true;
            if(isFlagSet(value, AudioPlaylistFlag)) {
                if(isFlagSet(value, AudioDoneFlag) && !isFlagSet(value, AudioPtsFlag)) {
                    // done without PTS
                    valid = false;
                }
            } else {
                // no playlist, can't have any other flags
                valid = !isAnyAudioFlagSet(value);
            }
            return valid;
        }

        static bool isAnySubtitleFlagSet(Value value) {
            return isFlagSet(value, SubtitlePlaylistFlag) || isFlagSet(value, SubtitleDoneFlag) || isFlagSet(value, SubtitlePtsFlag);
        }
        static bool isSubtitleOrderValid(Value value) {
            bool valid = true;
            if(isFlagSet(value, SubtitlePlaylistFlag)) {
                if(isFlagSet(value, SubtitleDoneFlag) && !isFlagSet(value, SubtitlePtsFlag)) {
                    // done without PTS
                    valid = false;
                }
            } else {
                // no playlist, can't have any other flags
                valid = !isAnySubtitleFlagSet(value);
            }
            return valid;
        }

        static bool isSequenceLegal(const Operations& seq, Value nextStep, bool video, bool audio, bool subtitle) {
            bool legal = false;
            // check next step results in a single bit changing in the output
            // we accumulate bits in the sequence until all bits are set, never clearing bits
            if(nextStep > NullFlag && nextStep < FlagCombinations) {
                if(seq.empty()) {
                    legal = singleBitSet(nextStep);
                } else {
                    if(nextStep > seq.back()) {
                        const Value change = nextStep ^ seq.back();
                        legal = singleBitSet(change);
                    }
                }
            }

            // check that flags make sense
            if(legal) {
                if(!video) {
                    if(isAnyVideoFlagSet(nextStep)) {
                        legal = false;
                    }
                } else {
                    legal = isVideoOrderValid(nextStep);
                }
            }
            if(legal) {
                if(!audio) {
                    if(isAnyAudioFlagSet(nextStep)) {
                        legal = false;
                    }
                } else {
                    legal = isAudioOrderValid(nextStep);
                }
            }
            if(legal) {
                if(!subtitle) {
                    if(isAnySubtitleFlagSet(nextStep)) {
                        legal = false;
                    }
                } else {
                    legal = isSubtitleOrderValid(nextStep);
                }
            }
            if(legal) {
                const bool anyConfiguredFragmentsRequested =
                    (video ? (isFlagSet(nextStep, VideoDoneFlag) || isFlagSet(nextStep, VideoPtsFlag)) : false) ||
                    (audio ? (isFlagSet(nextStep, AudioDoneFlag) || isFlagSet(nextStep, AudioPtsFlag)) : false) ||
                    (subtitle ? (isFlagSet(nextStep, SubtitleDoneFlag) || isFlagSet(nextStep, SubtitlePtsFlag)) : false);
                if(anyConfiguredFragmentsRequested && !isFlagSet(nextStep, VideoPlaylistFlag)) {
                    // require video playlist to be delivered before and downloads occur
                    legal = false;
                }
            }
            return legal;
        }

        static OperationVariants generateLegalSequences(bool video, bool audio, bool subtitle) {
            OperationVariants sequences;

            // get all legal starting points
            // this will be all playlist download variants allowed
            for(Value i = NullFlag; i < FlagCombinations; ++i) {
                Operations sequence;
                if(isSequenceLegal(sequence, i, video, audio, subtitle)) {
                    sequence.push_back(i);
                    sequences.push_back(sequence);
                }
            }

            if(!sequences.empty()) {
                // try adding new flags to current sequences until we can't find any new flags to set
                // this always ends because we are only adding bits and eventually all bits are set
                bool changed = false;
                do
                {
                    changed = false;
                    OperationVariants newSequences;
                    for(OperationVariants::const_iterator sequence = sequences.begin(); sequence != sequences.end(); ++sequence) {
                        // get all legal next steps
                        for(Value i = NullFlag; i < FlagCombinations; ++i) {
                            if(isSequenceLegal(*sequence, i, video, audio, subtitle)) {
                                Operations newSequence = *sequence;
                                newSequence.push_back(i);
                                newSequences.push_back(newSequence);
                            }
                        }
                    }
                    if(newSequences.size() >= sequences.size()) {
                        changed = true;
                        sequences = newSequences;
                    }
                }
                while(changed);
            }

            // convert the accumulated sequence of bits into single bit changes
            // output sequences consist of a single bit being set in every element
            OperationVariants changesSequences;
            for(OperationVariants::const_iterator sequence = sequences.begin(); sequence != sequences.end(); ++sequence) {
                Operations sequenceOfChanges;
                Value previousValue = NullFlag;
                for(Operations::const_iterator value = sequence->begin(); value != sequence->end(); ++value) {
                    sequenceOfChanges.push_back(*value ^ previousValue);
                    previousValue = *value;
                }
                changesSequences.push_back(sequenceOfChanges);
            }

            return changesSequences;
        }

        static porting::string getFlagName(Value value) {
            if(isFlagSet(value, VideoPtsFlag)) {
                return "Video PTS";
            } else if(isFlagSet(value, AudioPtsFlag)) {
                return "Audio PTS";
            } else if(isFlagSet(value, SubtitlePtsFlag)) {
                return "Subtitle PTS";
            } else if(isFlagSet(value, VideoDoneFlag)) {
                return "Video Finished";
            } else if(isFlagSet(value, AudioDoneFlag)) {
                return "Audio Finished";
            } else if(isFlagSet(value, SubtitleDoneFlag)) {
                return "Subtitle Finished";
            } else if(isFlagSet(value, VideoPlaylistFlag)) {
                return "Video Playlist";
            } else if(isFlagSet(value, AudioPlaylistFlag)) {
                return "Audio Playlist";
            } else if(isFlagSet(value, SubtitlePlaylistFlag)) {
                return "Subtitle Playlist";
            } else {
                return "Unknown";
            }
        }
    };

    // Helper to make working with sequence easier
    class SequenceTask
    {
        const DownloadSequence::Value m_task;
    public:
        SequenceTask(DownloadSequence::Value task) : m_task(task) {}

        porting::string toString() const {
            return DownloadSequence::getFlagName(m_task);
        }

        bool isVideo() const {
            return DownloadSequence::isAnyVideoFlagSet(m_task);
        }
        bool isAudio() const {
            return DownloadSequence::isAnyAudioFlagSet(m_task);
        }
        bool isSubtitle() const {
            return DownloadSequence::isAnySubtitleFlagSet(m_task);
        }

        bool isPlaylist() const {
            using namespace DownloadSequence;
            return isFlagSet(m_task, VideoPlaylistFlag)
                || isFlagSet(m_task, AudioPlaylistFlag)
                || isFlagSet(m_task, SubtitlePlaylistFlag);
        }
        bool isPts() const {
            using namespace DownloadSequence;
            return isFlagSet(m_task, VideoPtsFlag)
                || isFlagSet(m_task, AudioPtsFlag)
                || isFlagSet(m_task, SubtitlePtsFlag);
        }
        bool isComplete() const {
            using namespace DownloadSequence;
            return isFlagSet(m_task, VideoDoneFlag)
                || isFlagSet(m_task, AudioDoneFlag)
                || isFlagSet(m_task, SubtitleDoneFlag);
        }

        ABR_STREAM_TYPE getStreamType() const {
            ABR_STREAM_TYPE type;
            if(isVideo()) {
                type = ABR_STREAM_VIDEO;
            } else if(isAudio()) {
                type = ABR_STREAM_AUDIO;
            } else {
                type = ABR_STREAM_SUBTITLE;
            }
            return type;
        }
    };

    // Wrapper around a sequence of tasks
    class Sequence
    {
        const DownloadSequence::Operations & m_sequence;
        DownloadSequence::Operations::const_iterator m_task;
    public:
        Sequence(const DownloadSequence::Operations & sequence)
            : m_sequence(sequence)
        {
            m_task = m_sequence.begin();
        }

        bool atEnd() const {
            return (m_task == m_sequence.end());
        }

        SequenceTask getTask() const {
            return SequenceTask(*m_task);
        }

        void next() {
            ++m_task;
        }

        porting::string toString() const {
            porting::string message = "Sequence: ";
            bool first = true;
            for(DownloadSequence::Operations::const_iterator it = m_sequence.begin(); it != m_sequence.end(); ++it) {
                if(!first) {
                    message += ", ";
                }
                first = false;

                message += SequenceTask(*it).toString();
            }
            message += "\n";
            return message;
        }

        bool hasVideo() const {
            bool seenVideo = false;
            for(DownloadSequence::Operations::const_iterator it = m_sequence.begin(); it != m_sequence.end(); ++it) {
                if(SequenceTask(*it).isVideo()) {
                    seenVideo = true;
                    break;
                }
            }
            return seenVideo;
        }
        bool hasAudio() const {
            bool seenAudio = false;
            for(DownloadSequence::Operations::const_iterator it = m_sequence.begin(); it != m_sequence.end(); ++it) {
                if(SequenceTask(*it).isAudio()) {
                    seenAudio = true;
                    break;
                }
            }
            return seenAudio;
        }
        bool hasSubtitle() const {
            bool seenSubtitle = false;
            for(DownloadSequence::Operations::const_iterator it = m_sequence.begin(); it != m_sequence.end(); ++it) {
                if(SequenceTask(*it).isSubtitle()) {
                    seenSubtitle = true;
                    break;
                }
            }
            return seenSubtitle;
        }
    };

    // Wrapper around the set of all sequences
    class SequenceGenerator : public porting::noncopyable
    {
        const DownloadSequence::OperationVariants m_sequenceTasks;
        DownloadSequence::OperationVariants::const_iterator m_sequence;
    public:
        SequenceGenerator(bool video, bool audio, bool subtitle) : m_sequenceTasks(DownloadSequence::generateLegalSequences(video, audio, subtitle)) {
            m_sequence = m_sequenceTasks.begin();
        }

        bool atEnd() const {
            return (m_sequence == m_sequenceTasks.end());
        }

        Sequence getSequence() const {
            return Sequence(*m_sequence);
        }

        void next() {
            ++m_sequence;
        }
    };

    /// Parameterized test fixture
    class HlsProtocolVariantTest : public HlsProtocolTest, public ::testing::WithParamInterface< DownloadSequence::Operations >
    {
    };

static ABR_STREAM_TYPE getStreamTypeFromChunkType(Chunk::ChunkType chunkType) {
    ABR_STREAM_TYPE type;
    switch(chunkType)
    {
    case Chunk::SEGMENT_AUDIO:
        type = ABR_STREAM_AUDIO;
        break;
    case Chunk::SEGMENT_SUBTITLE:
        type = ABR_STREAM_SUBTITLE;
        break;
    case Chunk::SEGMENT_VIDEO_END:
    default:
        type = ABR_STREAM_VIDEO;
        break;
    }
    return type;
}

/**
 * Basic VOD positioning test - Parameterized
 * 10 second chunk duration
 * Start playback at 10 seconds into content
 * Second segment PTS matches for all streams
 * Positioning competes once all streams have provided PTS values
 */
TEST_P(HlsProtocolVariantTest, testPositioning) {
    const ABR_ASSET_TYPE AssetType = ABR_ASSET_TYPE_VOD;
    const int NumberOfSegments = 5;
    const int SegmentDuration = 10;

    const DurationMs seekPosition = SegmentDuration * 1000; // one segment into playlist

    const DownloadSequence::Operations& param = GetParam();
    Sequence sequence(param);
    const bool videoEnabled = sequence.hasVideo();
    const bool audioEnabled = sequence.hasAudio();
    const bool subtitleEnabled = sequence.hasSubtitle();

    const unsigned int expectedChunkCount = (videoEnabled ? 1U : 0U) + (audioEnabled ? 1U : 0U) + (subtitleEnabled ? 1U : 0U);

    HlsPlaylistGenerator generator(AssetType, Uri("http://unittest"));
    const porting::vector<BitsPerSecond> bitrates = (videoEnabled) ?
        porting::list_of<BitsPerSecond>(3000000) :
        porting::vector<BitsPerSecond>();


    const porting::vector<porting::string> audioLanguages = (audioEnabled) ?
        porting::list_of<porting::string>("eng")("fra") :
        porting::vector<porting::string>();

    const porting::vector<porting::string> subtitleLanguages = (subtitleEnabled) ?
        porting::list_of<porting::string>("eng")("fra") :
        porting::vector<porting::string>();

 /*   const bool videoEnabled = !bitrates.empty();
    const bool audioEnabled = !audioLanguages.empty();
    const bool subtitleEnabled = !subtitleLanguages.empty();*/
   // SequenceGenerator sequenceVariants(videoEnabled, audioEnabled, subtitleEnabled);

    const porting::map<ABR_STREAM_TYPE, ByteRangeUri*> segmentUriLookup = porting::map_list_of<ABR_STREAM_TYPE, ByteRangeUri*>
        (ABR_STREAM_VIDEO, &m_videoSegmentUri)
        (ABR_STREAM_AUDIO, &m_audioSegmentUri)
        (ABR_STREAM_SUBTITLE, &m_subtitleSegmentUri);

    //while(!sequenceVariants.atEnd())
    {
        porting::map<ABR_STREAM_TYPE, int> playlistDeliveryCounter;
        playlistDeliveryCounter[ABR_STREAM_VIDEO] = 0;
        playlistDeliveryCounter[ABR_STREAM_AUDIO] = 0;
        playlistDeliveryCounter[ABR_STREAM_SUBTITLE] = 0;

        porting::map<ABR_STREAM_TYPE, bool> segmentPtsFlag;
        segmentPtsFlag[ABR_STREAM_VIDEO] = !videoEnabled;
        segmentPtsFlag[ABR_STREAM_AUDIO] = !audioEnabled;
        segmentPtsFlag[ABR_STREAM_SUBTITLE] = !subtitleEnabled;

        m_videoDocumentTransfers = 0;
        m_audioDocumentTransfers = 0;
        m_subtitleDocumentTransfers = 0;
        m_videoTransfers = 0;
        m_audioTransfers = 0;
        m_subtitleTransfers = 0;
        m_videoDocumentUri  = UriPair();
        m_audioDocumentUri  = UriPair();
        m_subtitleDocumentUri  = UriPair();
        m_videoSegmentUri = ByteRangeUri();
        m_audioSegmentUri = ByteRangeUri();
        m_subtitleSegmentUri = ByteRangeUri();
        m_seenStartOfAssetDownload = false;
        m_assetDuration = 0U;

        // start sequence of playlist and video downloads
        LOG_MESSAGE("Performing " + sequence.toString());

        // create and tune protocol
        const porting::string masterPlaylist = generator.makeMasterPlaylist(bitrates, audioLanguages, subtitleLanguages);
        porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune(generator.getMasterPlaylistUri().absoluteUri, masterPlaylist);
        porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

        EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
        UtcTimeBounds bounds;
        protocol->position(getCurrentTime(), SeekPosition(seekPosition, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

        if(videoEnabled) {
            EXPECT_EQ(1, m_videoDocumentTransfers);
            EXPECT_EQ(generator.getVideoPlaylistUri(bitrates[0]).relativeUri, m_videoDocumentUri.relativeUri);
        } else {
            EXPECT_EQ(0, m_videoDocumentTransfers);
        }
        if(audioEnabled) {
            EXPECT_EQ(1, m_audioDocumentTransfers);
            EXPECT_EQ(generator.getAudioPlaylistUri(audioLanguages[0], false).relativeUri, m_audioDocumentUri.relativeUri);
        } else {
            EXPECT_EQ(0, m_audioDocumentTransfers);
        }
        if(subtitleEnabled) {
            EXPECT_EQ(1, m_subtitleDocumentTransfers);
            EXPECT_EQ(generator.getSubtitlePlaylistUri(subtitleLanguages[0]).relativeUri, m_subtitleDocumentUri.relativeUri);
        } else {
            EXPECT_EQ(0, m_subtitleDocumentTransfers);
        }
        EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet


        while(!sequence.atEnd())
        {
            SequenceTask task = sequence.getTask();

            const ABR_STREAM_TYPE type = task.getStreamType();
            if(task.isPlaylist()) {
                const porting::string playlist = generator.makePlaylist(type, NumberOfSegments, SegmentDuration, bitrates[0], HlsPlaylistGenerator::UnencryptedAsset);
                deliverPlaylist(protocol, playlist, type, false, 10000, customPrivateHeaders);
                playlistDeliveryCounter[type] += 1;

                if(type == ABR_STREAM_VIDEO) {
                    if(videoEnabled && playlistDeliveryCounter[ABR_STREAM_VIDEO] > 0) {
                        EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_VIDEO, 2), segmentUriLookup.find(ABR_STREAM_VIDEO)->second->getUri().relativeUri);
                    }
                    if(audioEnabled && playlistDeliveryCounter[ABR_STREAM_AUDIO] > 0) {
                        EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_AUDIO, 2), segmentUriLookup.find(ABR_STREAM_AUDIO)->second->getUri().relativeUri);
                    }
                    if(subtitleEnabled && playlistDeliveryCounter[ABR_STREAM_SUBTITLE] > 0) {
                        EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_SUBTITLE, 2), segmentUriLookup.find(ABR_STREAM_SUBTITLE)->second->getUri().relativeUri);
                    }
                }
            } else {
                if(task.isPts()) {
                    EXPECT_TRUE(deliverSegment(protocol, SegmentDuration * Second, type));
                    segmentPtsFlag[type] = true;

                    if(segmentPtsFlag[ABR_STREAM_VIDEO] && segmentPtsFlag[ABR_STREAM_AUDIO] && segmentPtsFlag[ABR_STREAM_SUBTITLE]) {
                        EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

                        ABR_POSITION_TYPE seekMode;
                        ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
                        EXPECT_EQ(seekPosition, protocol->getAttainedSeekPosition(seekMode, seekClipping));
                        EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
                        EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

                        // now we can stop positioning and start streaming
                        protocol->stream(getCurrentTime());
                    } else {
                       EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
                    }
                } if(task.isComplete()) {
                    finishSegment(protocol, type);
                } else {
                }
            }

            sequence.next();
        }

        EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
        if(videoEnabled) {
            EXPECT_EQ(1, m_videoDocumentTransfers);
            EXPECT_EQ(2, m_videoTransfers);
            EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_VIDEO, 3), m_videoSegmentUri.getUri().relativeUri);
        } else {
            EXPECT_EQ(0, m_videoDocumentTransfers);
            EXPECT_EQ(0, m_videoTransfers);
        }
        if(audioEnabled) {
            EXPECT_EQ(1, m_audioDocumentTransfers);
            EXPECT_EQ(2, m_audioTransfers);
            EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_AUDIO, 3), m_audioSegmentUri.getUri().relativeUri);
        } else {
            EXPECT_EQ(0, m_audioDocumentTransfers);
            EXPECT_EQ(0, m_audioTransfers);
        }
        if(subtitleEnabled) {
            EXPECT_EQ(1, m_subtitleDocumentTransfers);
            EXPECT_EQ(2, m_subtitleTransfers);
            EXPECT_EQ(generator.getSegmentUri(ABR_STREAM_SUBTITLE, 3), m_subtitleSegmentUri.getUri().relativeUri);
        } else {
            EXPECT_EQ(0, m_subtitleDocumentTransfers);
            EXPECT_EQ(0, m_subtitleTransfers);
        }

        // check we got some chunks out, and they are marked as being the first chunk for that stream
        EXPECT_EQ(expectedChunkCount, m_chunks.size());
        while(!m_chunks.empty()) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
            m_chunks.pop_front();
        }

        EXPECT_TRUE(m_seenStartOfAssetDownload);
        EXPECT_EQ(AssetType, m_assetType);
        EXPECT_EQ(static_cast<DurationMs>(NumberOfSegments) * SegmentDuration * 1000, m_assetDuration);

    //    sequenceVariants.next();
    }
}

/// Singleton list of all Variants of Video-only downloads, playlist - PTS - finished
static const DownloadSequence::OperationVariants& VideoOnlyVariant() {
    static DownloadSequence::OperationVariants variants = DownloadSequence::generateLegalSequences(true, false, false);
    return variants;
}
INSTANTIATE_TEST_CASE_P(HlsProtocolVariantVideoOnly,
                        HlsProtocolVariantTest,
                        ::testing::ValuesIn(VideoOnlyVariant()));

/// Singleton list of all Variants of Video and Subtitles downloads
static const DownloadSequence::OperationVariants& VideoAndSubtitlesVariant() {
    static DownloadSequence::OperationVariants variants = DownloadSequence::generateLegalSequences(true, false, true);
    return variants;
}
INSTANTIATE_TEST_CASE_P(HlsProtocolVariantVideoAndSubtitles,
                        HlsProtocolVariantTest,
                        ::testing::ValuesIn(VideoAndSubtitlesVariant()));

/// Singleton list of all Variants of Video and Audio downloads
static const DownloadSequence::OperationVariants& VideoAndAudioVariant() {
    static DownloadSequence::OperationVariants variants = DownloadSequence::generateLegalSequences(true, true, false);
    return variants;
}
INSTANTIATE_TEST_CASE_P(HlsProtocolVariantVideoAndAudio,
                        HlsProtocolVariantTest,
                        ::testing::ValuesIn(VideoAndAudioVariant()));

/*
/// Singleton list of all Variants of Video and Audio and Subtitles downloads
static const DownloadSequence::OperationVariants& VideoAndAudioAndSubtitlesVariant() {
    static DownloadSequence::OperationVariants variants = DownloadSequence::generateLegalSequences(true, true, true);
    return variants;
}

// WARNING: This will creat 1160 variants of the test cases
INSTANTIATE_TEST_CASE_P(HlsProtocolVariantVideoAndAudioAndSubtitles,
                        HlsProtocolVariantTest,
                        ::testing::ValuesIn(VideoAndAudioAndSubtitlesVariant()));
*/

} // namespace abr

#endif
