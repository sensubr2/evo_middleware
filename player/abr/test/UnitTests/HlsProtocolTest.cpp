/*
 * Copyright (c) Synamedia. All rights reserved
 */

#ifdef ABR_ENABLE_HLS_M3U8_SUPPORT

#include "HlsProtocolTest.h"
#include "TsSegment.h"
#include "GroupedSegmentList.h"
#include "TrickModeConfiguration.h"
#include "TestData_SampleEncryptedContent.h"

#include "UnitTestCommon.h"

namespace abr {

static const ABR_PTS_90_KHZ Second = 90000;

HlsProtocolTest::HlsProtocolTest(const int startBehaviour, const int tarTuneTime)
    : HlsTestDeliveryQueue(m_bandwidthPolicy)
    , m_config(startBehaviour, tarTuneTime)
    , m_refreshSubchannelsResultBlockDuration(0)
    , m_systemCounter(0)
    , m_deliveryClock(m_systemCounter)
    , m_bandwidthPolicy(m_systemCounter, m_deliveryClock, m_config, m_abrCallbacks)
    , m_liveClock(0)
{
    m_config.config._enableVirtualLivePoint = true;
    m_config.config._cappedIframeToDeliver = 2;
    m_config.config._didHostPassPreprocessAsyncCbfn = true;
    m_httpHandles[ABR_STREAM_VIDEO] = HttpHandleWrapper::create(m_httpDownloadClient, VideoMemoryPool, 10000000, 0);
    m_httpHandles[ABR_STREAM_AUDIO] = HttpHandleWrapper::create(m_httpDownloadClient, AudioMemoryPool, 10000000, 0);
    m_httpHandles[ABR_STREAM_SUBTITLE] = HttpHandleWrapper::create(m_httpDownloadClient, SubtitleMemoryPool, 10000000, 0);
    m_bandwidthPolicy.setIsUnpaced(true);
    setDeliveryPositionStorageInterface(getDeliveryPositionStorageInterface());
}

HlsProtocolTest::~HlsProtocolTest() {
    // free the chunk before any http handles get freed - since destroying the chunk will attempt to free memory through the handles
    m_chunks.clear();
    m_httpHandles.clear();

    EXPECT_EQ(0U, m_httpDownloadClient.getAllocatedData());
}

void HlsProtocolTest::refreshSubchannelsCallback(ABR_SUBCHANNEL_DETAIL *subchanCollection, const int subchanCollectionSize, const DurationMs chunkDurationMs) {
    m_refreshSubchannelsResult.clear();

    bool selected = false;
    for (int i = 0; i < subchanCollectionSize; i++) {
        m_refreshSubchannelsResult.push_back(subchanCollection[i]);
        if (subchanCollection[i]._name != NULL) {
            m_refreshSubchannelsResultNames.push_back(subchanCollection[i]._name);
        }

        if (subchanCollection[i]._canBeSelected == CURRENT_SUBCHANNEL) {
            m_currentlyUsedSubchannel = subchanCollection[i]._bitrate;
        }

        subchanCollection[i]._canBeSelected = IGNORE_STREAM;
        if(!selected) {
            selected = true;
            subchanCollection[i]._canBeSelected = USE_STREAM;
        }

        if(m_selectAllSubchannels) {
            // allow another subchannel to be selected
            selected = false;
        }
    }

    m_refreshSubchannelsResultBlockDuration = chunkDurationMs;
}

void HlsProtocolTest::refreshStreamsCallback(ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    m_refreshStreamsResult.clear();
    m_selectedStreamIds.clear();

    bool selected = false;
    porting::pair<abr_uint16_t, ABR_STREAM_TYPE> p;
    for (int i = 0; i < noOfStreams; i++) {
        p = porting::make_pair(streams[i]._id, streams[i]._type);
        m_refreshStreamsResult.push_back(p);
        streams[i]._isSelected = IGNORE_STREAM;

        if(!m_targetLanguage.empty()) {
            // find stream with language matching target language
            abr::porting::string language;
            if(streams[i]._lang[0] != '\0') {
                language = streams[i]._lang;
            }
            if(streams[i]._extendedLang != NULL && streams[i]._extendedLang[0] != '\0') {
                language = streams[i]._extendedLang;
            }

            if(language == m_targetLanguage) {
                selected = true;
                streams[i]._isSelected = USE_STREAM;
                m_selectedStreamIds[streams[i]._type] = streams[i]._id;
            }
        }
    }

    if(!selected && m_selectDefaultStreams) {
        // choose all default streams
        for (int i = 0; i < noOfStreams; i++) {
            if(((streams[i]._selectionProperties & ABR_MEDIA_SELECTION_DEFAULT) == ABR_MEDIA_SELECTION_DEFAULT)) {
                streams[i]._isSelected = USE_STREAM;
                m_selectedStreamIds[streams[i]._type] = streams[i]._id;
            }
        }
    }
}

RETRIEVAL_ERROR_ACTION HlsProtocolTest::handleContentRetrievalError(const ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION result = ABR_RETRY;
    if (ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE == abrStatus) {
        result = ABR_DONT_RETRY;
    }
    m_contentRetrievalError = abrStatus;
    return result;
}

RETRIEVAL_ERROR_ACTION HlsProtocolTest::handleIndexingRetrievalError(const ABR_STATUS abrStatus) {
    return ABR_RETRIEVAL_ERROR_CALLBACK_UNSET;
}

RETRIEVAL_ERROR_ACTION HlsProtocolTest::handleIndexingRetrievalErrorEx(const ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo) {
    RETRIEVAL_ERROR_ACTION result = ABR_RETRY;
    if(ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION == abrStatus) {
        result = ABR_DONT_RETRY;
    }
    m_indexingRetrievalError = abrStatus;
    m_indexingDownloadStatusInfo = *downloadStatusInfo;
    return result;
}

void HlsProtocolTest::handleStartOfAssetDownload(ABR_ASSET_INFO assetInfo) {
    EXPECT_FALSE(m_seenStartOfAssetDownload);
    m_seenStartOfAssetDownload = true;
    m_assetType = assetInfo._assetType;
    m_assetDuration = assetInfo._assetDurationMs;
    m_trickModeAvailable = assetInfo._trickModeAvailable;
}

void HlsProtocolTest::handleAssetDetailChange(ABR_ASSET_INFO assetInfo) {
    EXPECT_TRUE(m_seenStartOfAssetDownload);
    m_seenChangeOfAssetDetail = true;
    m_assetType = assetInfo._assetType;
    m_assetDuration = assetInfo._assetDurationMs;
    m_trickModeAvailable = assetInfo._trickModeAvailable;
}

void HlsProtocolTest::handleEndOfAssetDownload() {
    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_FALSE(m_seenEndOfAssetDownload);
    m_seenEndOfAssetDownload = true;
}

void HlsProtocolTest::handleReviewBufferExpiring(const DurationMs expiringInMs) {
    m_seenReviewBufferExpiry = true;
    m_lastReviewBufferExpiry = expiringInMs;
}

void HlsProtocolTest::goToIdleState(bool seekable, bool usePendingSeek) {
    m_goneToIdleState = true;
}

static porting::vector<char> fromString(const porting::string& str) {
    return porting::vector<char>(str.begin(), str.end());
}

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
porting::auto_ptr<HlsProtocol> HlsProtocolTest::initialiseAndTune(const porting::string& masterUrl, const porting::string& masterPlaylistDocument) {
    porting::vector<char> document = fromString(masterPlaylistDocument);

    porting::auto_ptr<HlsProtocol> protocol(new HlsProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, masterUrl, masterUrl, document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneComplete, protocol->completeTune(getCurrentTime()));

    return protocol;
}

void HlsProtocolTest::deliverPlaylist(porting::auto_ptr<HlsProtocol>& protocol, const porting::string& playlist,
                                      ABR_STREAM_TYPE streamType, bool expectedIsLive, DurationMs expectedSegmentDuration,
                                      porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders) {

    ASSERT_TRUE(documentTransfersRequested(streamType));

    protocol->documentTransferStarting(getCurrentTime(), streamType);

    porting::vector<char> playlistDocument = fromString(playlist);

    protocol->documentTransferComplete(getCurrentTime(), playlistDocument, streamType, "", customPrivateHeaders);
    EXPECT_EQ(expectedIsLive, protocol->getBandwidthPolicy().isLive());
    // Only the video playlist updates the estimated segment duration!
    // this means the estimated segment duration is inaccurate when we download audio or subtitle segments before the video playlist arrives
    // Should we enforce a barrier on starting any segment download until all playlists have arrived once?
    if(streamType == ABR_STREAM_VIDEO) {
        EXPECT_EQ(expectedSegmentDuration, protocol->getBandwidthPolicy().getEstimatedSegmentDuration());
    }
}

porting::auto_ptr<HlsProtocol> HlsProtocolTest::tuneAndDeliverPlaylist(const porting::string& masterPlaylist, porting::string& mediaPlaylist)
{
    m_selectAllSubchannels = true;
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    return protocol;
}

void HlsProtocolTest::missingPlaylist(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) {

    ASSERT_TRUE(documentTransfersRequested(streamType));
    protocol->documentTransferStarting(getCurrentTime(), streamType);
    protocol->documentTransferFailed(getCurrentTime(), ABR_ASYNC_RESULT_CANCELLED, 404, streamType);
}

bool HlsProtocolTest::deliverSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_PTS_90_KHZ referencePts, ABR_STREAM_TYPE streamType) {
    bool requested = fragmentTransfersRequested(streamType);
    EXPECT_TRUE(requested);

    if(requested) {
        const AbsoluteTimeValue arrivedTime = getCurrentTime();
        const PreprocessInfo preprocessInfo;
        return protocol->handleNextPiece(arrivedTime, preprocessInfo, Pts90KHzValue(referencePts, PTS_FROM_CONTENT), streamType, PREPROCESSING_SUCCESSFUL);
    } else {
        return false;
    }
}

static const size_t DUMMY_FRAGMENT_DATA_SIZE = 1000;
void HlsProtocolTest::finishSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType, const Padding& padding) {
    const AbsoluteTimeValue arrivedTime = getCurrentTime();
    HttpHandleWrapper::Ptr handle = m_httpHandles[streamType];
    Fragment fragment;
    fragment.push_back(m_httpDownloadClient.allocateDummyData(DUMMY_FRAGMENT_DATA_SIZE));
    protocol->fragmentTransferComplete(arrivedTime, handle, fragment, streamType, 7500, 1000, padding, crypt::InitializationVector());
}

void HlsProtocolTest::cancelSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType, bool fragmentSizeIssue) {
    const AbsoluteTimeValue arrivedTime = getCurrentTime();
    HttpHandleWrapper::Ptr handle = m_httpHandles[streamType];
    protocol->fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_CANCELLED, 200, streamType, fragmentSizeIssue);
}

void HlsProtocolTest::missingSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) {

    ASSERT_TRUE(fragmentTransfersRequested(streamType));

    const AbsoluteTimeValue arrivedTime = getCurrentTime();
    HttpHandleWrapper::Ptr handle = m_httpHandles[streamType];
    protocol->fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_CANCELLED, 404, streamType);
}

void HlsProtocolTest::unavailableSegment(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) {
    const AbsoluteTimeValue arrivedTime = getCurrentTime();
    HttpHandleWrapper::Ptr handle = m_httpHandles[streamType];
    protocol->fragmentTransferFailed(arrivedTime, handle, ABR_ASYNC_RESULT_NETWORK_UNAVAILABLE, 0, streamType);
}

void HlsProtocolTest::dispatchFrame(porting::auto_ptr<HlsProtocol>& protocol) {
    const AbsoluteTimeValue arrivedTime = getCurrentTime();
    HttpHandleWrapper::Ptr handle = m_httpHandles[ABR_STREAM_VIDEO];
    protocol->dispatchFrame(handle, arrivedTime);
}

void HlsProtocolTest::checkReloadRequired(porting::auto_ptr<HlsProtocol>& protocol,
                                       const AbsoluteTimeValue currentTime,
                                       const porting::string& label,
                                       const ABR_STREAM_TYPE streamType,
                                       const bool gotSameRangeAndRetrying,
                                       const bool expectedResult,
                                       const AbsoluteTimeValue &expectedNextReloadTime,
                                       const DurationMs& expectedTimeSinceLastReload,
                                       const AbsoluteTimeValue& expectedReloadTime,
                                       const int expectedPlaylistTransfers) {

    AbsoluteTimeValue nextReloadTime;
    DurationMs timeSinceLastReload;
    bool doReload = protocol->isPlaylistReloadNeeded(currentTime, streamType, gotSameRangeAndRetrying, true, nextReloadTime, timeSinceLastReload);
    EXPECT_EQ(expectedResult, doReload);
    EXPECT_EQ(expectedNextReloadTime, nextReloadTime);
    EXPECT_EQ(expectedTimeSinceLastReload, timeSinceLastReload);

    if(doReload) {
        protocol->reloadPlaylistIfNeeded(currentTime, label, streamType, expectedResult, false, nextReloadTime, timeSinceLastReload);
    }
    EXPECT_EQ(expectedReloadTime, m_reloadTime);
    EXPECT_EQ(expectedPlaylistTransfers, m_videoDocumentTransfers);
}

void HlsProtocolTest::checkDelayedReload(AbsoluteTimeValue expectedDelayedReloadTime) {

    EXPECT_EQ(expectedDelayedReloadTime, m_reloadTime);
    EXPECT_GT(m_reloadTime, m_liveClock);
    jumpLiveClock(m_reloadTime);
    m_reloadTime = 0;
}

void HlsProtocolTest::addEncryptedNal(porting::auto_ptr<HlsProtocol>& protocol, ENCRYPTED_NAL nal) {
    protocol->m_encryptedNals.push_back(nal);
}

void HlsProtocolTest::clearEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol) {
    protocol->m_encryptedNals.clear();
}

void HlsProtocolTest::extractEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol, const ABR_HTTP_TRANSFER_PIECE& piece) {
    protocol->extractEncryptedNals(piece);
}

porting::vector<ENCRYPTED_NAL>* HlsProtocolTest::getEncryptedNals(porting::auto_ptr<HlsProtocol>& protocol) {
    return &protocol->m_encryptedNals;
}

encryptedPortions* HlsProtocolTest::getEncryptedPortionsVideo(porting::auto_ptr<HlsProtocol>& protocol) {
    return &protocol->m_encryptedPortionsVideo;
}

void HlsProtocolTest::setDemuxPids(porting::auto_ptr<HlsProtocol>& protocol, const unsigned short videoPid, const unsigned short audioPid) {
    return protocol->m_demux->setPids(videoPid, audioPid);
}

void HlsProtocolTest::setVideoBuffer(porting::auto_ptr<HlsProtocol>& protocol, unsigned char* buffer) {
    protocol->m_videoDecryptBuffer = buffer;
}

SEGMENT_PAYLOAD_TYPE HlsProtocolTest::getSegmentParserPayloadType(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) {
    return protocol->m_streamState[streamType].getDownloadableSegment()->getSegmentParser()->getSegmentPayloadType();
}

const ABR_CHUNK_INFO& HlsProtocolTest::getSegmentInfo(porting::auto_ptr<HlsProtocol>& protocol, ABR_STREAM_TYPE streamType) const {
    return protocol->m_streamState[streamType].getDownloadableSegment()->getSegmentInfo();
}

const ABR_DELIVERY_MODE& HlsProtocolTest::getActiveDeliveryMode(porting::auto_ptr<HlsProtocol>& protocol) const {
    return protocol->m_activeDeliveryMode;
}

const RetuneType HlsProtocolTest::getRetuneType(porting::auto_ptr<HlsProtocol>& protocol) const {
    return protocol->m_retuneType;
}

void HlsProtocolTest::setRetryActionOnError(const RETRIEVAL_ERROR_ACTION retryActionOnError) {
    m_retryActionOnError = retryActionOnError;
}

const bool HlsProtocolTest::lastPlaylistGoesBackwards(porting::auto_ptr<HlsProtocol>& protocol, const ABR_STREAM_TYPE streamType) const {
    return protocol->m_streamState[streamType].lastPlaylistGoesBackwards();
}

const unsigned int HlsProtocolTest::getReloadRetryCountForNonNRT(porting::auto_ptr<HlsProtocol>& protocol, const ABR_STREAM_TYPE streamType) const {
    return protocol->m_streamState[streamType].getReloadRetryCountForNonNRT();
}

void HlsProtocolTest::flush(porting::auto_ptr<HlsProtocol>& protocol) {
    SyncContext context = newContext();
    const trick_mode::TrickModeConfiguration trickMode;
    protocol->flush(context, trickMode);
}

const DeliveryPosition HlsProtocolTest::getDeliveryPositionForLastSeek(porting::auto_ptr<HlsProtocol>& protocol) const {
    return protocol->m_deliveryPositionForLastSeek;
}

const DeliveryPosition HlsProtocolTest::getDeliveryPositionAtLastFlush(porting::auto_ptr<HlsProtocol>& protocol) const {
    return protocol->m_deliveryPositionAtLastFlush;
}

bool HlsProtocolTest::shouldTimeoutEarlyToAvoidStarvation(const DurationMs elapsedTransferTime, const DurationMs totalTimeout, const BitsPerSecond estimatedTransferRate, const DurationMs estimatedTimeRemainingMs) {
    return m_bandwidthPolicy.shouldTimeoutEarlyToAvoidStarvation(elapsedTransferTime, totalTimeout, estimatedTransferRate, estimatedTimeRemainingMs);
}

void HlsProtocolTest::updateCurrentPlaylist(porting::auto_ptr<HlsProtocol>& protocol, porting::string& bitrate) {
    protocol->m_currentPlaylists[ABR_STREAM_VIDEO] = bitrate;
}

TEST_F(HlsProtocolTest, threeSubchannelsNoStreams) {
    const porting::string s = "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
        "1000.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
        "2000.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", s);

    // Check what we were passed in refreshSubchannels callback
    EXPECT_EQ(3u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(1000u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(2000u, m_refreshSubchannelsResult[1]._bitrate);
    EXPECT_EQ(3000u, m_refreshSubchannelsResult[2]._bitrate);

    EXPECT_EQ(0u, m_refreshSubchannelsResultNames.size());
    EXPECT_EQ(1280, m_refreshSubchannelsResult[0]._horizontalRes);
    EXPECT_EQ(720, m_refreshSubchannelsResult[0]._verticalRes);
    EXPECT_EQ(1, m_refreshSubchannelsResult[0]._canBeSelected);
    EXPECT_EQ(DurationMs(2000), m_refreshSubchannelsResultBlockDuration);

    // Check what we were passed in refreshStreams callback
    // there should be one video stream in this manifest
    EXPECT_EQ(1u, m_refreshStreamsResult.size());
    EXPECT_EQ(ABR_STREAM_VIDEO, m_refreshStreamsResult[0].second);
}

TEST_F(HlsProtocolTest, oneSubchannelTwoStreams) {
    const porting::string s = "#EXTM3U\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
                              "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTITLES=\"subs\"\n"
                              "variant.m3u8\n";
    m_tuneBlockDuration = 2000;
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", s);

    // Check what we were passed in refreshSubchannels callback
    ASSERT_EQ(1u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(3000u, m_refreshSubchannelsResult[0]._bitrate);

    EXPECT_EQ(0u, m_refreshSubchannelsResultNames.size());
    EXPECT_EQ(1280, m_refreshSubchannelsResult[0]._horizontalRes);
    EXPECT_EQ(720, m_refreshSubchannelsResult[0]._verticalRes);
    EXPECT_EQ(1, m_refreshSubchannelsResult[0]._canBeSelected);
    EXPECT_EQ(m_tuneBlockDuration, m_refreshSubchannelsResultBlockDuration);

    // Check what we were passed in refreshStreams callback
    ASSERT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_EQ(16384, m_refreshStreamsResult[0].first);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[0].second);
    EXPECT_EQ(16385, m_refreshStreamsResult[1].first);
    EXPECT_EQ(ABR_STREAM_SUBTITLE, m_refreshStreamsResult[1].second);
    EXPECT_EQ(0, m_refreshStreamsResult[2].first);
    EXPECT_EQ(ABR_STREAM_VIDEO, m_refreshStreamsResult[2].second);
}

TEST_F(HlsProtocolTest, oneSubchannelTwoStreamsAudioInMainPlaylist) {
    const porting::string s = "#EXTM3U\n"
                              "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\"\n"
                              "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
                              "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
                              "variant.m3u8\n";
    m_tuneBlockDuration = 2000;
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", s);

    // Check what we were passed in refreshSubchannels callback
    ASSERT_EQ(1u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(3000u, m_refreshSubchannelsResult[0]._bitrate);

    EXPECT_EQ(0u, m_refreshSubchannelsResultNames.size());
    EXPECT_EQ(1280, m_refreshSubchannelsResult[0]._horizontalRes);
    EXPECT_EQ(720, m_refreshSubchannelsResult[0]._verticalRes);
    EXPECT_EQ(1, m_refreshSubchannelsResult[0]._canBeSelected);
    EXPECT_EQ(m_tuneBlockDuration, m_refreshSubchannelsResultBlockDuration);

    // Check what we were passed in refreshStreams callback
    ASSERT_EQ(3u, m_refreshStreamsResult.size());
    EXPECT_EQ(4096, m_refreshStreamsResult[0].first); // fake PID value to signal to host that this stream is within the main video stream
    EXPECT_EQ(ABR_STREAM_AUDIO, m_refreshStreamsResult[0].second);
    EXPECT_EQ(16385, m_refreshStreamsResult[1].first);
    EXPECT_EQ(ABR_STREAM_AUDIO, m_refreshStreamsResult[1].second);
    EXPECT_EQ(0, m_refreshStreamsResult[2].first);
    EXPECT_EQ(ABR_STREAM_VIDEO, m_refreshStreamsResult[2].second);
}

// If there are no subchannels in the playlist, tuning should fail.
TEST_F(HlsProtocolTest, NoSubchannelsTwoStreams) {
    const porting::string s = "#EXTM3U\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
                              "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n";

    porting::vector<char> document = fromString(s);

    porting::auto_ptr<HlsProtocol> protocol(new HlsProtocol(NULL, m_config, *this, *this, m_bandwidthPolicy, "http://unittest/master.m3u8", "http://unittest/master.m3u8", document, *this, *this, *this, *this, ""));

    EXPECT_EQ(TuneStage1Complete, protocol->beginTune(getCurrentTime()));
    EXPECT_EQ(TuneFailed, protocol->completeTune(getCurrentTime()));
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 10 seconds into content
 * Second segment PTS matches for both streams
 * Positioning competes once both streams have provided PTS values
 */
TEST_F(HlsProtocolTest, testPositioning) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    iso13818_1::PCR videoPts, videoRefPcr, subtitlePts, subtitleRefPcr;
    DurationMs videoMsFromStart, videoStartTime, videoDuration;
    DurationMs subtitleMsFromStart, subtitleStartTime, subtitleDuration;

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());

        const ABR_CHUNK_INFO& chunk_info = static_cast<const ABR_CHUNK_INFO&>(*m_chunks.front());
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_VIDEO) {
            videoPts = m_chunks.front()->getFirstPts();
            videoRefPcr = m_chunks.front()->getReferencePcr();
            videoMsFromStart = chunk_info._msFromStart;
            videoStartTime = chunk_info._segmentStartTime;
            videoDuration = chunk_info._segmentDuration;
        } else {
            subtitlePts = m_chunks.front()->getFirstPts();
            subtitleRefPcr = m_chunks.front()->getReferencePcr();
            subtitleMsFromStart = chunk_info._msFromStart;
            subtitleStartTime = chunk_info._segmentStartTime;
            subtitleDuration = chunk_info._segmentDuration;
        }

        m_chunks.pop_front();
    }

    EXPECT_EQ(videoPts, subtitlePts);
    EXPECT_EQ(videoRefPcr, subtitlePts - subtitleRefPcr);
    // first segment, we are at the start position
    EXPECT_EQ(0, subtitleMsFromStart);
    EXPECT_EQ(videoMsFromStart, subtitleMsFromStart);
    // original seek to 10s, absolute start time reflects that
    EXPECT_EQ(10000, subtitleStartTime);
    EXPECT_EQ(videoStartTime, subtitleStartTime);
    // using 10s segments
    EXPECT_EQ(10000, subtitleDuration);
    EXPECT_EQ(videoDuration, subtitleDuration);

    videoPts.invalidate();
    videoRefPcr.invalidate();
    subtitlePts.invalidate();
    subtitleRefPcr.invalidate();

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);

    // do a seek

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;
    protocol->position(getCurrentTime(), SeekPosition(30000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_EQ(3, m_subtitleTransfers);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());

    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());

        const ABR_CHUNK_INFO& chunk_info = static_cast<const ABR_CHUNK_INFO&>(*m_chunks.front());
        if (getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_VIDEO) {
            videoPts = m_chunks.front()->getFirstPts();
            videoRefPcr = m_chunks.front()->getReferencePcr();
            videoMsFromStart = chunk_info._msFromStart;
            videoStartTime = chunk_info._segmentStartTime;
            videoDuration = chunk_info._segmentDuration;
        } else {
            subtitlePts = m_chunks.front()->getFirstPts();
            subtitleRefPcr = m_chunks.front()->getReferencePcr();
            subtitleMsFromStart = chunk_info._msFromStart;
            subtitleStartTime = chunk_info._segmentStartTime;
            subtitleDuration = chunk_info._segmentDuration;
        }

        m_chunks.pop_front();
    }

    EXPECT_EQ(videoPts, subtitlePts);
    EXPECT_EQ(videoRefPcr, subtitlePts - subtitleRefPcr);
    // second segment, we have delivered 10s of data
    EXPECT_EQ(10000, subtitleMsFromStart);
    EXPECT_EQ(videoMsFromStart, subtitleMsFromStart);
    // seek to 30s reflected in absolute position
    EXPECT_EQ(30000, subtitleStartTime);
    EXPECT_EQ(videoStartTime, subtitleStartTime);
    // still 10s segments
    EXPECT_EQ(10000, subtitleDuration);
    EXPECT_EQ(videoDuration, subtitleDuration);
}
/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Cancel positioning after delivering segment from 1 stream
 */
TEST_F(HlsProtocolTest, testPositioningCancellation) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    // data allocated for video fragment is stored
    EXPECT_GT(m_httpDownloadClient.getAllocatedData(), 0U);
    EXPECT_TRUE(m_chunks.empty());
    // cancelling will free stored data
    protocol->cancel(m_dummyCtx);
    EXPECT_EQ(0U, m_httpDownloadClient.getAllocatedData());
}
/**
 * Basic VOD positioning test - audio in video stream also reported as ext media
 * 10 second chunk duration
 * Start playback at 10 seconds into content
 * Should work as if there is a single stream
 */
TEST_F(HlsProtocolTest, testExternalStreamIsInVideoStream) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced - since they are in the same stream really
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(1U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 10 seconds into content
 * Audio PTS is out of sync with video PTS, have to download earlier segment
 * Positioning competes once earlier audio segment is downloaded
 */
TEST_F(HlsProtocolTest, testPositioningWithSelectEarlierSegment) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do audio download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // PTS indicates we need to get earlier segment
    EXPECT_FALSE(deliverSegment(protocol, 16 * Second, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // cancel will trigger download of earlier segment
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("1.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 6 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete positioning, start streaming, trigger download of next segments

    // will get another audio segment so that delivery slot is full before video is delivered

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 16 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete delivery slot, trigger download of next segments

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(3U, getTotalIngestedCount());
    Chunk::ChunkType lastType = static_cast<Chunk::ChunkType>(-1);
    while(!m_chunks.empty()) {
        if(m_chunks.front()->getChunkType() != lastType) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            lastType = m_chunks.front()->getChunkType();
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * Audio PTS is out of sync with video PTS, have to download earlier segment
 * Positioning competes once earlier audio segment is downloaded
 */
TEST_F(HlsProtocolTest, testPositioningWithSelectEarlierSegment2) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do audio download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // PTS indicates we need to get earlier segment
    EXPECT_FALSE(deliverSegment(protocol, 26 * Second, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // cancel will trigger download of earlier segment
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 16 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete positioning, start streaming, trigger download of next segments

    // will get another audio segment so that delivery slot is full before video is delivered

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 26 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete delivery slot, trigger download of next segments

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    // since we get two audio chunks, then a video chunk, make sure the first audio chunk is marked as first
    EXPECT_EQ(3U, getTotalIngestedCount());
    Chunk::ChunkType lastType = static_cast<Chunk::ChunkType>(-1);
    while(!m_chunks.empty()) {
        if(m_chunks.front()->getChunkType() != lastType) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            lastType = m_chunks.front()->getChunkType();
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}


/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * Audio PTS is out of sync with video PTS, have to download more than 3 segments to get sync
 * Positioning competes once more than 3 attempts are made
 * @todo: positioning should jump more than one segment based on the PTS values and durations it knows!
 */
TEST_F(HlsProtocolTest, testPositioningWithBadAudioSync) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(60000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 50 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do audio download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("7.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // PTS indicates we need to get earlier segment
    EXPECT_FALSE(deliverSegment(protocol, 150 * Second, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // cancel will trigger download of earlier segment
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("6.ts"), m_audioSegmentUri.getUri().relativeUri);

    // PTS indicates we need to get later segment
    EXPECT_FALSE(deliverSegment(protocol, 140 * Second, ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("5.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_FALSE(deliverSegment(protocol, 80 * Second, ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO);

    // give up and force sync to original segment here

    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("7.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced
    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_TRUE(deliverSegment(protocol, 150 * Second, ABR_STREAM_AUDIO));

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(60000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(5, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    EXPECT_EQ(Uri("8.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("8.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    Chunk::ChunkType lastType = static_cast<Chunk::ChunkType>(-1);
    while(!m_chunks.empty()) {
        if(m_chunks.front()->getChunkType() != lastType) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            lastType = m_chunks.front()->getChunkType();
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(9 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * Subtitle segments provide no PTS values (no subtitle captions!)
 * After 3 attempts to find sync point, uses position only
 */
TEST_F(HlsProtocolTest, testPositioningWithNoPTS) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // not PTS so not synced yet
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // not PTS so not synced yet
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(3, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(Uri("2.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // not PTS so not synced yet

    // syncing should give up and use original position
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(4, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(Uri("3.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    // finish download of synced subtitle segment
    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    EXPECT_EQ(5, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    // subtitles with no PTS get dropped, so only video chunk here
    EXPECT_EQ(1U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * First Subtitle segment provides no PTS values (no subtitle captions!)
 * Second one does provide PTS but is offset from video, should be accepted
 */
TEST_F(HlsProtocolTest, testPositioningWithFirstSegmentNoPTS) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // not PTS so not synced yet
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 40 * Second, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // found PTS on second attempt, we should recognise that we can't go to the previous segment
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    // now we should not download another subtitle segment because we already have enough data (hangover)
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * No PTS values provided at all
 * Fall back to using position from start of playlist
 */
TEST_F(HlsProtocolTest, testPositioningWithNoVideoPTS) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        // horrible hack because we are using fake content!
        Chunk::ChunkType cType = m_chunks.front()->getChunkType();
        ABR_STREAM_TYPE sType = (cType == Chunk::SEGMENT_AUDIO || cType == Chunk::MISSING_AUDIO) ? ABR_STREAM_AUDIO : ABR_STREAM_VIDEO;
        EXPECT_EQ(m_selectedStreamIds[sType], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 2 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * No PTS values provided at all
 * Fall back to using position from start of playlist
 */
TEST_F(HlsProtocolTest, testPositioningWithNoVideoPTSAudioDownloadFirst) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do audio download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    // will not start download until video playlist is delivered
    EXPECT_TRUE(m_audioSegmentUri.getUri().relativeUri.empty());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        // horrible hack because we are using fake content!
        Chunk::ChunkType cType = m_chunks.front()->getChunkType();
        ABR_STREAM_TYPE sType = (cType == Chunk::SEGMENT_AUDIO || cType == Chunk::MISSING_AUDIO) ? ABR_STREAM_AUDIO : ABR_STREAM_VIDEO;
        EXPECT_EQ(m_selectedStreamIds[sType], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

/**
 * Basic VOD positioning test - 3 streams
 * 10 second chunk duration
 * Start playback at 20 seconds into content
 * First Subtitle segment provides no PTS values (no subtitle captions!)
 * Second one does provide PTS but is offset from video, should be accepted
 * First Audio segment provides unsynced PTS values
 */
TEST_F(HlsProtocolTest, testPositioningWithAudioAndSubtitleProblems) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"subtitles/fra/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"audio/eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("audio/eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, ABR_PTS_90_KHZ_UNDEFINED, ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // not PTS so not synced yet
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    // do audio download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_FALSE(deliverSegment(protocol, 36 * Second, ABR_STREAM_AUDIO)); // PTS doesn't match, will try earlier segment
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO); // PTS not synced yet
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

      // do audio download

    EXPECT_TRUE(deliverSegment(protocol, 26 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // PTS synced
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // waiting for subtitle
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    // do subtitle download

    EXPECT_TRUE(deliverSegment(protocol, 40 * Second, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // found PTS on second attempt, we should recognise that we can't go to the previous segment
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(0U, getTotalIngestedCount());

    // need another audio segment to finish the slot
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 36 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // enough data to complete slot and start streaming
    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    // now we should not download another subtitle segment because we already have enough data (hangover)
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(4U, getTotalIngestedCount()); // Video, 2 audio and subtitle chunk
    Chunk::ChunkType lastType = static_cast<Chunk::ChunkType>(-1);
    while(!m_chunks.empty()) {
        if(m_chunks.front()->getChunkType() != lastType) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            lastType = m_chunks.front()->getChunkType();
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
}

TEST_F(HlsProtocolTest, testPositioningWithAudioSyncIssues) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"audio/eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTILES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(70000, ABR_POSITION_REVIEW_BUFFER_START), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("audio/eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string videoPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:3\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:271618\n"
        "#EXTINF:10,\n" // 0
        "271618.ts\n"
        "#EXTINF:10,\n" // 10
        "271619.ts\n"
        "#EXTINF:10,\n" // 20
        "271620.ts\n"
        "#EXTINF:10,\n" // 30
        "271621.ts\n"
        "#EXTINF:10,\n" // 40
        "271622.ts\n"
        "#EXTINF:10,\n" // 50
        "271623.ts\n"
        "#EXTINF:10,\n" // 60
        "271624.ts\n"
        "#EXTINF:10,\n" // 70
        "271625.ts\n"
        "#EXTINF:10,\n"
        "271626.ts\n"
        "#EXTINF:10,\n"
        "271627.ts\n";
    const porting::string audioPlaylist271623 =
        "#EXTM3U\n"
        "#EXT-X-VERSION:3\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:271617\n"
        "#EXTINF:10.005,\n" // 0
        "271617.ts\n"
        "#EXTINF:10.005,\n" // 10.005
        "271618.ts\n"
        "#EXTINF:10.005,\n" // 20.010
        "271619.ts\n"
        "#EXTINF:9.985,\n"  // 30.015
        "271620.ts\n"
        "#EXTINF:10.005,\n" // 40
        "271621.ts\n"
        "#EXTINF:10.005,\n" // 50.005
        "271622.ts\n"
        "#EXTINF:10.005,\n" // 60.010
        "271623.ts\n"
        "#EXTINF:9.985,\n"  // 70.015
        "271624.ts\n"
        "#EXTINF:10.005,\n" // 80
        "271625.ts\n";

    const porting::string audioPlaylist271624 =
        "#EXTM3U\n"
        "#EXT-X-VERSION:3\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:271617\n"
        "#EXTINF:10.005,\n" // 0
        "271617.ts\n"
        "#EXTINF:10.005,\n" // 10.005
        "271618.ts\n"
        "#EXTINF:9.985,\n"  // 20.010
        "271619.ts\n"
        "#EXTINF:10.005,\n" // 29.995
        "271620.ts\n"
        "#EXTINF:10.005,\n" // 40
        "271621.ts\n"
        "#EXTINF:10.005,\n" // 50.005
        "271622.ts\n"
        "#EXTINF:9.985,\n"  // 59.990
        "271623.ts\n"
        "#EXTINF:10.005,\n" // 69.995
        "271624.ts\n"
        "#EXTINF:10.005,\n" // 80
        "271625.ts\n"
        "#EXTINF:10.005,\n"
        "271626.ts\n";

// do video download

    deliverPlaylist(protocol, videoPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("271625.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 271625 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("271625.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, audioPlaylist271623, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("271623.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_FALSE(deliverSegment(protocol, 271623 * 10 * Second, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(Uri("271624.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_FALSE(deliverSegment(protocol, 271624 * 10 * Second, ABR_STREAM_AUDIO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(Uri("271625.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 271625 * 10 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    finishSegment(protocol, ABR_STREAM_AUDIO);
/*

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(20000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    EXPECT_EQ(0U, getTotalIngestedCount());

    // need another audio segment to finish the slot
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 32 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // enough data to complete slot and start streaming
    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    // now we should not download another subtitle segment because we already have enough data (hangover)
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(4U, getTotalIngestedCount()); // Video, 2 audio and subtitle chunk
    Chunk::ChunkType lastType = static_cast<Chunk::ChunkType>(-1);
    while (!m_chunks.empty()) {
        if (m_chunks.front()->getChunkType() != lastType) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            lastType = m_chunks.front()->getChunkType();
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);
    */
}

TEST_F(HlsProtocolTest, createChunkPreprocessPaddingData) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string videoMediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXT-X-ENDLIST\n";

    const porting::string audioMediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"80\",IV=0x00112233445566778899AABBCCDDEEFF\n"
            "#EXTINF:10,\n"
            "audio1.aac\n"
            "#EXTINF:10,\n"
            "audio2.aac\n"
            "#EXTINF:10,\n"
            "audio3.aac\n"
            "#EXT-X-ENDLIST\n";

    // Transfer video playlist
    deliverPlaylist(protocol, videoMediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);

    // Transfer audio playlist
    deliverPlaylist(protocol, audioMediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("audio1.aac"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const unsigned long videoPaddingLength = 50;
    const unsigned long audioPaddingLength = 40;
    EXPECT_TRUE(deliverSegment(protocol, 1 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 1 * Second, ABR_STREAM_AUDIO));

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    protocol->stream(getCurrentTime());

    // Fill the fragments
    Fragment videoFragment;
    Fragment audioFragment;
    for(size_t i=0; i<10; ++i) {
        videoFragment.push_back(m_httpDownloadClient.allocateDummyData(50));
        audioFragment.push_back(m_httpDownloadClient.allocateDummyData(50));
    }

    // The actual length of the chunk buffer should take into account the padding length
    protocol->fragmentTransferComplete(0, m_httpHandles[ABR_STREAM_VIDEO], videoFragment, ABR_STREAM_VIDEO, 7500, 1000, Padding(0,videoPaddingLength), crypt::InitializationVector());

    // nothing delivered until first delivery slot is full
    EXPECT_TRUE(m_chunks.empty());

    protocol->fragmentTransferComplete(0, m_httpHandles[ABR_STREAM_AUDIO], audioFragment, ABR_STREAM_AUDIO, 7500, 1000, Padding(0,audioPaddingLength), crypt::InitializationVector());

    // both chunks delivered together
    EXPECT_EQ(2U, getTotalIngestedCount());

    if(getTotalIngestedCount() >= 2) {
        // first is audio chunk
        EXPECT_EQ(Chunk::SEGMENT_AUDIO, m_chunks.front()->getChunkType());
        EXPECT_EQ(460U, m_chunks.front()->getSegmentCursor().getRemainingBytes());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
        // then comes video chunk
        EXPECT_EQ(Chunk::SEGMENT_VIDEO_END, m_chunks.front()->getChunkType());
        EXPECT_EQ(450U, m_chunks.front()->getChunkBuffer().buff_length);
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }


    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(3 * 10 * 1000, m_assetDuration);
}

TEST_F(HlsProtocolTest, checkPreProcessInfo) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string videoMediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-KEY:METHOD=AES-128,URI=\"80\",IV=0x00112233445566778899AABBCCDDEEFF\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXT-X-ENDLIST\n";
    // Transfer video playlist
    deliverPlaylist(protocol, videoMediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);

    // Check the initialization vector
    const unsigned char iv[] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    EXPECT_EQ(0, memcmp((void*)&(m_preprocessInfo.getIV()[0]), (void*)&iv[0], 16));

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    AbsoluteTimeValue arrivedTime = getCurrentTime();
    ABR_PTS_90_KHZ referencePts = 1 * Second;
    unsigned long paddingLength = 0;
    EXPECT_TRUE(protocol->handleNextPiece(arrivedTime, m_preprocessInfo, Pts90KHzValue(referencePts, PTS_FROM_CONTENT), ABR_STREAM_VIDEO, PREPROCESSING_SUCCESSFUL));

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    protocol->stream(arrivedTime);

    // Fill the fragment
    Fragment fragment;
    for(size_t i=0; i<10; ++i) {
        fragment.push_back(m_httpDownloadClient.allocateDummyData(50));
    }

    // HandleNextPiece again without initialization vector.
    // The next chunk must have the same preprocess info with the previous one.
    PreprocessInfo preprocessInfo;
    EXPECT_TRUE(protocol->handleNextPiece(arrivedTime, preprocessInfo, Pts90KHzValue(referencePts, PTS_FROM_CONTENT), ABR_STREAM_VIDEO, PREPROCESSING_SUCCESSFUL));

    // FragmentTransferComplete again
    protocol->fragmentTransferComplete(arrivedTime, m_httpHandles[ABR_STREAM_VIDEO], fragment, ABR_STREAM_VIDEO, 7500, 1000, Padding(0,paddingLength), crypt::InitializationVector());

    EXPECT_EQ(1U, getTotalIngestedCount());

    if(getTotalIngestedCount() >= 1) {
        //  video chunk
        EXPECT_EQ(Chunk::SEGMENT_VIDEO_END, m_chunks.front()->getChunkType());
        // Check the initialization vector is included in the second delivered chunk
        EXPECT_EQ(500U, m_chunks.front()->getChunkBuffer().buff_length);
#ifdef ABR_INTERNAL_DRM_HANDLING
        EXPECT_EQ(16, m_chunks.front()->getDownloadableSegment()->getSegmentInfo()._info.initialisationVectorLength);
        EXPECT_EQ(0, memcmp(m_chunks.front()->getDownloadableSegment()->getSegmentInfo()._info.initialisationVector, iv, 16));
#else
        EXPECT_EQ(16, m_chunks.front()->getDownloadableSegment()->getSegmentInfo()._info.initialisationVectorOverrideLength);
        EXPECT_EQ(0, memcmp(m_chunks.front()->getDownloadableSegment()->getSegmentInfo()._info.initialisationVectorOverride, iv, 16));
#endif
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(3 * 10 * 1000, m_assetDuration);
}

void HlsProtocolTest::incrementLiveClock(DurationMs increase) {
    DurationMs newDuration = m_bandwidthPolicy.getBufferDuration() - increase;
    m_bandwidthPolicy.setBufferDurationMs(newDuration > 0 ? newDuration : 0);
    m_liveClock += increase;
}
void HlsProtocolTest::jumpLiveClock(AbsoluteTimeValue newTime) {
    DurationMs increase = newTime - m_liveClock;
    DurationMs newDuration = m_bandwidthPolicy.getBufferDuration() - increase;
    m_bandwidthPolicy.setBufferDurationMs(newDuration > 0 ? newDuration : 0);
    m_liveClock = newTime;
}
void HlsProtocolTest::ingestNextChunk()
{
    while(!m_chunks.empty()) {
        porting::shared_ptr<Chunk> chunk = m_chunks.front();
        m_chunks.pop_front();

        // act a bit like the deliverer, make pending data be no longer pending
        if(chunk->getChunkType() == Chunk::SEGMENT_VIDEO_END) {
            DurationMs pendingBuffer;
            chunk->getDownloadableSegment()->getSegmentDurationMs(pendingBuffer);
            m_bandwidthPolicy.setBufferDurationMs(m_bandwidthPolicy.getBufferDuration(), pendingBuffer);

            {
                porting::shared_ptr<Chunk> previousChunk;
                porting::shared_ptr<GroupedSegmentListBase> anonymousTypedSegmentList = chunk->releaseSegmentsList<abr::deliverer::unpaced::TsSegment::LIST>(chunk, previousChunk);
                if(anonymousTypedSegmentList) {
                    abr::deliverer::unpaced::TsSegment::LIST &segments = *static_cast<abr::deliverer::unpaced::TsSegment::LIST*>(anonymousTypedSegmentList.get());
                    if(!segments.empty()) {
                        if(segments.front().type == abr::deliverer::unpaced::TsSegment::END_OF_STREAM) {
                            //EXPECT_TRUE(m_seenLastSegment);
                            handleEndOfAssetDownload();
                            break;
                        }
                    }
                }
            }

            if(chunk->isFirstSegment()) {
                EXPECT_FALSE(m_seenFirstSegment);
                m_seenFirstSegment = true;
            }
            EXPECT_TRUE(m_seenFirstSegment);
            // HlsProtocol does not use the isLastSegment flag
            // Different mechanism is used to send end of stream once delivery slot is complete
            /*EXPECT_FALSE(m_seenLastSegment);
            if(chunk->isLastSegment()) {
                m_seenLastSegment = true;
            }*/
        }

        m_ingestedChunks.push_back(chunk);
    }
}

/**
 * Basic Live positioning test - 1 stream
 * 5 second chunk duration (avoids 30 second buffer limit?)
 */
TEST_F(HlsProtocolTest, testPositioningOnLive) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // at VLP

    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    EXPECT_EQ(2, m_videoDocumentTransfers);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // at VLP

    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    ASSERT_EQ(5U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();

    // no video to download
    EXPECT_EQ(5, m_videoTransfers);

    // delayed reload
    { SCOPED_TRACE("Reload 2"); checkDelayedReload(10000U); }

    EXPECT_EQ(3, m_videoDocumentTransfers);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // don't request another download, the playlist hasn't updated
    EXPECT_EQ(5, m_videoTransfers);
    // requested new playlist reload
    EXPECT_EQ(4, m_videoDocumentTransfers);

    // delayed reload
    { SCOPED_TRACE("Reload 3"); checkDelayedReload(12500U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // fell off back of playlist
    // don't request another download
    EXPECT_EQ(5, m_videoTransfers);
    // don't request new playlist reload
    EXPECT_EQ(4, m_videoDocumentTransfers);

    // Simulate expected seek, then download the first one
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(4, m_videoDocumentTransfers);
    EXPECT_EQ(6, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock();

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(4 * 5 * 1000, m_assetDuration);

    EXPECT_LT(protocol->getCurrentPosition(ABR_POSITION_END_POINT), 0); // not at VLP after seek

    // Seek back to VLP
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_END_POINT), trick_mode::TrickModeConfiguration(), bounds, true);
}

/**
 * Basic Live streaming test - 2 bitrates
 * 5 second chunk duration (avoids 30 second buffer limit?)
 */
TEST_F(HlsProtocolTest, testStreamingOnLive) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    // switch to higher bitrate
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point

    EXPECT_EQ(5000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    EXPECT_EQ(4, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point
    EXPECT_EQ(5, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);

    // delayed reload
    { SCOPED_TRACE("Reload 2"); checkDelayedReload(10000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(500000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(500000, 9950, NULL);
    incrementLiveClock(9950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(5U, getTotalIngestedCount());
    ingestNextChunk();

    // drop to lower bitrate
    EXPECT_EQ(0U, m_reloadTime);
    EXPECT_EQ(6, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);

     mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:6\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(6, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    // selects right URI based on sequence ID
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(2000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2000000, 2450, NULL);
    incrementLiveClock(2450);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(6U, getTotalIngestedCount());
    ingestNextChunk();
}

/**
 * 404 handling Live streaming test - 2 bitrates
 * 5 second chunk duration (avoids 30 second buffer limit?)
 * Chunk 4.ts will fail to download on the higher bitrate
 */
/// @todo lower than minimum transfer rates falling off back of playlist
TEST_F(HlsProtocolTest, testStreaming404HandlingOnLive) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    // will retry
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(100);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    // 3 attempts total, 1 above
    for (int i = 0; i < 2; ++i) {
        // no need to change BR, buffer is healthy. Backoff and retry
        incrementLiveClock(500);
        missingSegment(protocol, ABR_STREAM_VIDEO);
    }

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);

    // no video to download
    EXPECT_EQ(6, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(7, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    // Since we we have changed BR we will retry the same segment. We'll make this also 404, even though that's quite unlikely
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    incrementLiveClock(100);
    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_GT(m_bandwidthPolicy.getBufferDuration(), 5000);
    // need to reload playlist to get next segment
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    incrementLiveClock(50);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // Missing chunk is published, we go back up to the correct representation and move on to segment 5.ts
    EXPECT_EQ(8, m_videoTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_GT(m_bandwidthPolicy.getBufferDuration(), 5000);

    incrementLiveClock(500);
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
}

/**
 * 404 handling Live streaming test - 2 bitrates, separate audio stream
 * 5 second chunk duration (avoids 30 second buffer limit?)
 * Chunk 4.ts will fail to download
 */
TEST_F(HlsProtocolTest, testStreaming404HandlingSeparateAudioOnLive) {
    m_selectAllSubchannels = true;
    m_bandwidthPolicy.setIsUnpaced(true);
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360,AUDIO=\"audio\"\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(0U, getTotalIngestedCount());
    finishSegment(protocol, ABR_STREAM_AUDIO);
    // slot is delivered once both audio and video is delivered
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_AUDIO));
    missingSegment(protocol, ABR_STREAM_VIDEO);
    // will retry
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(100);
    missingSegment(protocol, ABR_STREAM_VIDEO);
    for (int i = 0; i < 2; ++i) {
        // no need to change BR, buffer is healthy. Backoff and retry
        incrementLiveClock(500);
        missingSegment(protocol, ABR_STREAM_VIDEO);
    }


    // give up, switch to lower bitrate
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);

    // no video to download
    EXPECT_EQ(6, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(7, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(500);
    //we've dropped to a lower BR, succeed on this download
    deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO);

    // delivering audio has no effect on stalled video transfer
    // since we haven't finished the slot we don't start another download
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_EQ(3, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_VIDEO);

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // moved on to 5 now that it is available in a playlist we have failed from
    incrementLiveClock(550);
    EXPECT_EQ(8, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_GT(m_bandwidthPolicy.getBufferDuration(), 5000);

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(Uri("5.ts"), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));

    incrementLiveClock(5000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ingestNextChunk();
}

/**
 * Playlist download failure during Live streaming test - 2 bitrates
 * 5 second chunk duration (avoids 30 second buffer limit?)
 */
TEST_F(HlsProtocolTest, testStreaming404PlaylistHandlingOnLive) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    // switch to higher bitrate
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point
    // reload
    EXPECT_EQ(5000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    // forced reload due to missing playlist
    // delayed to avoid spamming network
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    // forced reload due to missing playlist
    // delayed to avoid spamming network
    { SCOPED_TRACE("Reload 2"); checkDelayedReload(7500U); }

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(10000U, m_reloadTime);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    { SCOPED_TRACE("Reload 3"); checkDelayedReload(10000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:4\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

}

/**
 * Basic Live streaming test - 2 bitrates
 * 5 second chunk duration (avoids 30 second buffer limit?)
 * Pause delivery during download
 */
TEST_F(HlsProtocolTest, testStreamingOnLiveWithDeliveryPause) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    // pause delivery
    m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_PAUSED, false); // doesn't do anything to the protocol
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    EXPECT_EQ(1, m_videoTransfers);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);

    incrementLiveClock();
    finishSegment(protocol, ABR_STREAM_VIDEO);

    //Unpaced is less conservative, moves up at this point
    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";


    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_videoDocumentTransfers);


    EXPECT_EQ(3, m_videoTransfers);

    // resume delivery
    m_deliveryMode.setDeliveryMode(ABR_DELIVERY_MODE_DELIVERING, false); // doesn't do anything to the protocol
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // should break out of wait for playlist downloads
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
}

/**
 * Playlist download failure during positioning test - 2 bitrates
 */
TEST_F(HlsProtocolTest, testPositioning404PlaylistHandlingVideo) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(500U); }

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    missingPlaylist(protocol, ABR_STREAM_VIDEO);

    // delayed reload
    { SCOPED_TRACE("Reload 2"); checkDelayedReload(1000U); }

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
}

/**
 * Basic Live positioning test - 1 stream
 * 10 second chunk duration
 * Start playback at live point
 */
TEST_F(HlsProtocolTest, livePositioningBasicOneStream) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now
    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(1U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

/**
 * Basic Live positioning test - 2 streams (audio/video)
 * 10 second chunk duration
 * Start playback at live point
 * Streams are in sync
 */
TEST_F(HlsProtocolTest, livePositioningBasicTwoStreams) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

/**
 * Basic Live positioning test - 3 streams (audio/video/subtitles)
 * 10 second chunk duration
 * Start playback at live point
 * Streams are in sync
 */
TEST_F(HlsProtocolTest, livePositioningBasicThreeStreams) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(3U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        EXPECT_EQ(iso13818_1::PCR(1, 0), m_chunks.front()->getFirstPts());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

/**
 * Live positioning test - 2 streams (audio/video)
 * 10 second chunk duration
 * Start playback at live point
 * Playlists are offset (download before/after new segment added)
 */
TEST_F(HlsProtocolTest, livePositioningEncoderOffset) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string videoPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // playlist updated after video playlist download started
    const porting::string audioPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1001\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"
            "#EXTINF:10,\n"
            "1005.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1006.ts\n"
            "#EXTINF:10,\n"
            "1007.ts\n";

    // do video download

    deliverPlaylist(protocol, videoPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, audioPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    // ideal would be to start with matching sequence ids, and then refine
    // if we just use playlist lengths then we will pick 1005.ts ?
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1004 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1004 * 10 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isFirstSegment());
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);

}

/**
 * Live positioning test - 2 streams (audio/video)
 * 10 second chunk duration
 * Start playback at live point
 * Streams are not perfectly synced, audio segment needs to be earlier
 */
TEST_F(HlsProtocolTest, livePositioningNeedEarlierAudio) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1004 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // audio is 5 seconds later than video
    EXPECT_FALSE(deliverSegment(protocol, (1004 * 10 + 5) * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(Uri("1003.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, (1003 * 10 + 5) * Second, ABR_STREAM_AUDIO));

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1003.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    // Finish off download
    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, (1004 * 10 + 5) * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(3U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

/**
 * Live positioning test - 2 streams (audio/video)
 * 10 second chunk duration
 * Start playback at live point
 * Streams are not perfectly synced, audio segment needs to be later
 */
TEST_F(HlsProtocolTest, livePositioningNeedLaterAudio) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1004 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // audio is 12 seconds earlier than video
    EXPECT_FALSE(deliverSegment(protocol, (1004 * 10 - 12) * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, (1004 * 10 - 12 + 10) * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    // no new downloads requested
    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);
    // audio is twelve seconds earlier, so we fetch another segment to cover the last two seconds of video we don't have
    EXPECT_TRUE(deliverSegment(protocol, (1004 * 10 - 12 + 10 + 10) * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(3U, getTotalIngestedCount());
    bool seenFirst[ABR_STREAM_TYPE_MAX] = {false, false, false};
    while(!m_chunks.empty()) {
        const ABR_STREAM_TYPE type = getStreamTypeFromChunkType(m_chunks.front()->getChunkType());
        if (!seenFirst[type]) {
            EXPECT_TRUE(m_chunks.front()->isFirstSegment());
            seenFirst[type] = true;
        } else {
            EXPECT_FALSE(m_chunks.front()->isFirstSegment());
        }
        EXPECT_EQ(m_selectedStreamIds[type], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

/**
 * Live positioning test - 2 streams (audio/video)
 * 10 second chunk duration
 * Start playback at live point
 * Segment durations are inaccurate (HLSv2 integer durations)
 * PTS values are separated by 250ms more than durations indicate
 */
TEST_F(HlsProtocolTest, livePositioningIntegerSegmentDuration) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1004 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // audio is 5500ms later than video
    EXPECT_FALSE(deliverSegment(protocol, (1004 * 10 + 5) * Second + (Second/2), ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(Uri("1003.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_FALSE(deliverSegment(protocol, (1003 * 10 + 5) * Second - (Second / 2), ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);

    EXPECT_FALSE(deliverSegment(protocol, (1004 * 10 + 5) * Second + (Second / 2), ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);

    // download 1004 again to complete the slot
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, (1004 * 10 + 5) * Second + (Second/2), ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(5, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, (1005 * 10 + 5) * Second + (Second/2), ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);

    // check we got some chunks out, and they are marked as being the first chunk for that stream
    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_EQ(m_selectedStreamIds[getStreamTypeFromChunkType(m_chunks.front()->getChunkType())], m_chunks.front()->getPesID());
        m_chunks.pop_front();
    }
    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(70 * 1000, m_assetDuration);
}

TEST_F(HlsProtocolTest, isReloadRequired) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_TRUE(m_videoFragmentTransferRequested);
    EXPECT_TRUE(deliverSegment(protocol, 2 * 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 1000, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now
    protocol->stream(getCurrentTime());
    ingestNextChunk();

    EXPECT_TRUE(m_videoFragmentTransferRequested);
    EXPECT_TRUE(deliverSegment(protocol, 3 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_TRUE(m_videoFragmentTransferRequested);
    EXPECT_TRUE(deliverSegment(protocol, 4 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_FALSE(m_videoFragmentTransferRequested); // at live point


    porting::string label("Bitrate/3000000");
    ABR_STREAM_TYPE type = ABR_STREAM_VIDEO;

    // checkReloadRequired Arguments:
    // protocol, currentTime, label, type, parsePlaylist, expectedResult, expectedNextReloadTime
    // expectedTimeSinceLastReload, expectedReloadTime, expectedPlaylistTransfers

    // First tests don't actually deliver playlists when asked
    // expectedNextReloadTime is always start time (0) + target duration (10000)
    // expectedResult is true once the current time is >= expectedNextReloadTime
    checkReloadRequired(protocol, 0,     label, type, false, false, 10000,     0,     0, 1);
    checkReloadRequired(protocol, 5000,  label, type, false, false, 10000,  5000,     0, 1);
    checkReloadRequired(protocol, 10000, label, type, false,  true, 10000, 10000,     0, 2);
    checkReloadRequired(protocol, 10100, label, type, false,  true, 10000, 10100,     0, 3);
    checkReloadRequired(protocol, 20000, label, type, false,  true, 10000, 20000,     0, 4);
    checkReloadRequired(protocol, 20500, label, type, false,  true, 10000, 20500,     0, 5);
    checkReloadRequired(protocol, 40000, label, type, false,  true, 10000, 40000,     0, 6);
    // tell reload algorithm we are doing a retry, gets half cadence reload time
    checkReloadRequired(protocol, 40100, label, type,  true,  true,  5000, 40100,     0, 7);

    // try again, but delivering playlists when expected
    checkReloadRequired(protocol, 5000,  label, type, false, false, 10000,  5000,     0, 7);
    checkReloadRequired(protocol, 10000, label, type, false,  true, 10000, 10000,     0, 8);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"        // this is the default start point for live
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n";
    jumpLiveClock(10000);
    protocol->startPendingSlot(getCurrentTime());
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_TRUE(m_videoFragmentTransferRequested);
    EXPECT_TRUE(deliverSegment(protocol, 5 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_FALSE(m_videoFragmentTransferRequested); // at live point

    checkReloadRequired(protocol, 10100, label, type, false, false,  20000,   100,     0, 9);
    checkReloadRequired(protocol, 20000, label, type, false,  true,  20000, 10000,     0, 10);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"        // this is the default start point for live
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n";
    jumpLiveClock(20000);
    protocol->startPendingSlot(getCurrentTime());
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_TRUE(m_videoFragmentTransferRequested);
    EXPECT_TRUE(deliverSegment(protocol, 6 * 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_FALSE(m_videoFragmentTransferRequested); // at live point

    checkReloadRequired(protocol, 20500, label, type, false, false, 30000,   500,     0, 11);

    // now stalled server
    checkReloadRequired(protocol, 30000, label, type, false,  true, 30000, 10000,     0, 12);
    jumpLiveClock(30000);
    protocol->startPendingSlot(getCurrentTime());
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    checkReloadRequired(protocol, 30100, label, type,  true, false, 35000,   100, 35000, 14);
}

// Helper function to implement equivalent of stl::map::at() function which is C++11 only
template<typename T>
const T& getAt(const porting::map<int, T> &mapObj, int position) {
    typename porting::map<int, T>::const_iterator iter = mapObj.find(position);
    EXPECT_TRUE(iter != mapObj.end());
    if(iter != mapObj.end()) {
        return iter->second;
    } else {
        static const T defaultValue = T();
        return defaultValue;
    }
}

/**
 * Basic VOD seeking test - 2 streams
 * 10 second chunk duration
 * Start playback at 10 seconds into content
 * Second segment PTS matches for both streams
 * Positioning competes once both streams have provided PTS values
 * Then seek to original position, shouldn't get a playlist reload
 * Then relative to current position, shouldn't get a playlist reload
 * Then relative to current position with different language selection, need to load language playlist
 */
TEST_F(HlsProtocolTest, testSeeking) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 10 * Second)(3, 20 * Second)(4, 30 * Second)(5, 40 * Second);
    const porting::map<int, DurationMs> fragmentTimeFromStart = porting::map_list_of<int, DurationMs>(1, 0)(2, 10000)(3, 20000)(4, 30000)(5, 40000);
    const porting::map<int, DurationMs> fragmentTimeFromEnd = porting::map_list_of<int, DurationMs>(1, -40000)(2, -30000)(3, -20000)(4, -10000)(5, 0);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 2;
    int firstSegment = targetSegment;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(getAt(fragmentTimeFromStart, targetSegment), ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment), protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment), protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(getAt(fragmentTimeFromEnd, targetSegment), protocol->getCurrentPosition(ABR_POSITION_END_POINT));
    // move delivery on a bit
    DurationMs adjustCurrentPosition = 5000;
    setCurrentPosition(adjustCurrentPosition, adjustCurrentPosition, 0);
    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(getAt(fragmentTimeFromEnd, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_END_POINT));

    ++targetSegment;

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);
    EXPECT_EQ(5 * 10 * 1000, m_assetDuration);

    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    ++targetSegment;

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    int position = firstSegment;
    while(!m_chunks.empty()) {
        EXPECT_EQ(iso13818_1::PCR(getAt(fragmentPts, position), 0), m_chunks.front()->getFirstPts());
        EXPECT_EQ(getAt(fragmentPts, position), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_VIDEO) {
            ++position;
        }
        m_chunks.pop_front();
    }

    // do a seek

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    targetSegment = 2;

    protocol->position(getCurrentTime(), SeekPosition(getAt(fragmentTimeFromStart, targetSegment), ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment), protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment), protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE));
    EXPECT_EQ(getAt(fragmentTimeFromEnd, targetSegment), protocol->getCurrentPosition(ABR_POSITION_END_POINT));

    // move delivery on a bit
    adjustCurrentPosition = 5000;
    setCurrentPosition(adjustCurrentPosition, adjustCurrentPosition, 0);
    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(getAt(fragmentTimeFromEnd, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_END_POINT));

    ++targetSegment;

    position = firstSegment;
    while(!m_chunks.empty()) {
        EXPECT_EQ(iso13818_1::PCR(getAt(fragmentPts, position), 0), m_chunks.front()->getFirstPts());
        ABR_PTS_90_KHZ x = m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts();
        EXPECT_EQ(getAt(fragmentPts, position), x);
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_VIDEO) {
            ++position;
        }
        m_chunks.pop_front();
    }

    // do a relative seek
    // As a relative seek with 0 distance and no new trick mode option is basically saying change nothing, we ignore it.

    targetSegment = 2;

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles still synced as seek wont take place
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    EXPECT_EQ(-5000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_RELATIVE, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // move delivery on a bit
    adjustCurrentPosition = 10000;
    setCurrentPosition(adjustCurrentPosition, adjustCurrentPosition, 0);
    EXPECT_EQ(getAt(fragmentTimeFromStart, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE));
    EXPECT_EQ(getAt(fragmentTimeFromEnd, targetSegment) + adjustCurrentPosition, protocol->getCurrentPosition(ABR_POSITION_END_POINT));

    ++targetSegment;

    position = firstSegment;
    while(!m_chunks.empty()) {
        EXPECT_EQ(iso13818_1::PCR(getAt(fragmentPts, position), 0), m_chunks.front()->getFirstPts());
        EXPECT_EQ(getAt(fragmentPts, position), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_VIDEO) {
            ++position;
        }
        m_chunks.pop_front();
    }

    // do a seek with language change

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    targetSegment = 2;
    m_targetLanguage = "fra";

    protocol->refreshStreams();

    protocol->position(getCurrentTime(), SeekPosition(getAt(fragmentTimeFromStart, targetSegment), ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("fra/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // DE5582. Check that doing a seek to 0 relative straight after refreshing streams does not go to absolute 0, but stays on the same segment.
    protocol->refreshStreams();
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
}


/**
 * Basic Live seeking test - 2 streams
 * 5 second chunk duration
 * Positioning competes once both streams have provided PTS values
 * Then seek to review buffer start, get a playlist reload
 * Then seek to review buffer start, without flushing, shouldn't get a playlist reload?
 * Then relative to current position, get a playlist reload
 * Then relative to current position with different language selection, get a playlist reload
 */
TEST_F(HlsProtocolTest, testSeekingLive) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // live point?
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);
    const porting::map<int, DurationMs> fragmentTimeFromStartA = porting::map_list_of<int, DurationMs>(1, 0)(2, 5000)(3, 10000)(4, 15000)(5, 20000);
    const porting::map<int, DurationMs> fragmentTimeFromStartB = porting::map_list_of<int, DurationMs>(2, 0)(3, 5000)(4, 10000)(5, 15000)(6, 20000);
    const porting::map<int, DurationMs> fragmentTimeFromStartC = porting::map_list_of<int, DurationMs>(3, 0)(4, 5000)(5, 10000)(6, 15000)(7, 20000);
    const porting::map<int, DurationMs> fragmentTimeFromStartD = porting::map_list_of<int, DurationMs>(4, 0)(5, 5000)(6, 10000)(7, 15000)(8, 20000);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    // move delivery on a bit
    incrementLiveClock(1000);
    setCurrentPosition(1000, 1000, 1000);

    EXPECT_EQ(1000, protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT));

    ++targetSegment;

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_LIVE, m_assetType);
    EXPECT_EQ(5 * 5 * 1000, m_assetDuration);

    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));

    incrementLiveClock(1000);
    setCurrentPosition(2000, 2000, 2000);

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    targetSegment = 2;

    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);
    EXPECT_EQ(m_currentlyUsedSubchannel, 3000U);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(3, m_subtitleTransfers);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_REVIEW_BUFFER_START, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments
    finishSegment(protocol, ABR_STREAM_VIDEO); // should complete positioning, start streaming, trigger download of next segments

    incrementLiveClock(1000);
    setCurrentPosition(1000, 1000, 1000);
    setCurrentSegmentId(targetSegment);

    ++targetSegment;

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));

    incrementLiveClock(9000);
    setCurrentPosition(10000, 10000, 0);
    setCurrentSegmentId(targetSegment);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments
    finishSegment(protocol, ABR_STREAM_VIDEO); // should complete positioning, start streaming, trigger download of next segments

    ++targetSegment;

    // slot won't start until updated video playlist is loaded
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    // slot will start now
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_EQ(getAt(fragmentTimeFromStartC, targetSegment-1), protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // segment 3, is at start
    EXPECT_EQ(10000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // played for 10 seconds
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE));
    EXPECT_EQ(-10000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // segment 3, 10 seconds before live point of segment 5

    incrementLiveClock(1000);
    setCurrentPosition(11000, 11000, 1000);
    setCurrentSegmentId(targetSegment);

    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    targetSegment = 3;

    // seeking without flush
    // shouldn't reload playlist
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_REVIEW_BUFFER_START), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_EQ(getAt(fragmentTimeFromStartC, 4) + 1000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START));
    EXPECT_EQ(11000, protocol->getCurrentPosition(ABR_POSITION_START_POINT));
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE));
    EXPECT_EQ(-4000, protocol->getCurrentPosition(ABR_POSITION_END_POINT));
}


/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * Positioning competes once both streams have provided PTS values
 * Tests various positions reported by the protocol depending on the last playlist loaded and the deliverer state
 */
TEST_F(HlsProtocolTest, testLivePositioning) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // live point?
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    incrementLiveClock(10000);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // subtitle document not downloaded until video document is

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(3);
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(10000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // deliver some data
    setCurrentPosition(2000, 2000, 2000);
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(12000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // we don't reload subtitles playlist because we re-tune to the live point

    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-8000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // pretend we went to the next segment
    setCurrentPosition(5000, 5000, 0);
    setCurrentSegmentId(4);

    EXPECT_EQ(5000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-5000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(5000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * EXT-X-START:TIME-OFFSET is used to change the initial tune position
 * Positioning competes once both streams have provided PTS values
 * Tests various positions reported by the protocol depending on the last playlist loaded and the deliverer state
 */
TEST_F(HlsProtocolTest, testLivePositioningWithXStart) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXT-X-START:TIME-OFFSET=0\n"
            "#EXTINF:5,\n"
            "1.ts\n"        // start point
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // default live point
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXT-X-START:TIME-OFFSET=0\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXT-X-START:TIME-OFFSET=0\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXT-X-START:TIME-OFFSET=0\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 1;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    incrementLiveClock(5000);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // subtitle document not downloaded until video document is

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(1);
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at start point ?
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // deliver some data
    setCurrentPosition(2000, 2000, 2000);
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at start point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_subtitleDocumentTransfers);

    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-3000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // we are not at VLP as the segment is not in the playlist
    EXPECT_EQ(-3000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * EXT-X-START:TIME-OFFSET is used to change the initial tune position, but value is incorrect and gets ignored
 * Positioning competes once both streams have provided PTS values
 * Tests various positions reported by the protocol depending on the last playlist loaded and the deliverer state
 */
TEST_F(HlsProtocolTest, testLivePositioningWithXStartWithinLiveGuard) {
    // 2.5 seconds before the end is too close to the end point, TIME-OFFSET value will be ignored
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-START:TIME-OFFSET=-2.5\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";       // With 5 second segments, and a time offset of -2.5, we will tune to the third from end segment
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(-10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    incrementLiveClock(10000);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // subtitle document not downloaded until video document is

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(5);
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(20000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // deliver some data
    setCurrentPosition(2000, 2000, 2000);
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(22000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_subtitleDocumentTransfers); // we don't reload subtitles playlist because we re-tune to the live point

    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-8000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(12000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // pretend we went to the next segment
    setCurrentPosition(5000, 5000, 0);
    setCurrentSegmentId(6);

    EXPECT_EQ(5000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-5000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(15000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * EXT-X-START:TIME-OFFSET is used to change the initial tune position, but value is incorrect and gets capped
 * Positioning competes once both streams have provided PTS values
 * Tests various positions reported by the protocol depending on the last playlist loaded and the deliverer state
 */
TEST_F(HlsProtocolTest, testLivePositioningWithOversizedXStart) {
    // 100 seconds from start is off the end of the playlist, TIME-OFFSET value will be ignored
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-START:TIME-OFFSET=100\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";  // With a time offset that goes beyond the end, we will tune to the last segment
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(-15000, protocol->getAttainedSeekPosition(seekMode, seekClipping)); // the requested position was off the end of the asset, we have tuned at the start of the last segment
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    incrementLiveClock(10000);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // subtitle document not downloaded until video document is

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(5);
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(-5000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(20000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // deliver some data
    setCurrentPosition(2000, 2000, 2000);
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at live point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(22000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_subtitleDocumentTransfers);

    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-13000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(12000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // pretend we went to the next segment
    setCurrentPosition(5000, 5000, 0);
    setCurrentSegmentId(6);

    EXPECT_EQ(5000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-10000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // behind VLP
    EXPECT_EQ(15000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * EXT-X-START:TIME-OFFSET is used to change the initial tune position, but value is incorrect and gets clamped
 * Positioning competes once both streams have provided PTS values
 * Tests various positions reported by the protocol depending on the last playlist loaded and the deliverer state
 */
TEST_F(HlsProtocolTest, testLivePositioningWithXStartOutOfRange) {
    // 100 seconds from end is before the start of the playlist, TIME-OFFSET value will be clamped to 0
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-START:TIME-OFFSET=-100\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"subs\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"        // start point
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // default live point
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 1;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // do subtitle download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_SUBTITLE));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    incrementLiveClock(5000);

    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(1, m_subtitleDocumentTransfers); // subtitle document not downloaded until video document is

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(1);
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at start point ?
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // at the virtual end point configured by the manifest
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // deliver some data
    setCurrentPosition(2000, 2000, 2000);
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // at start point
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // virtual end point
    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_subtitleDocumentTransfers);

    EXPECT_EQ(2000, protocol->getCurrentPosition(ABR_POSITION_START_POINT)); // time since asset change
    EXPECT_EQ(-3000, protocol->getCurrentPosition(ABR_POSITION_END_POINT)); // we are not at VLP as the segment is not in the playlist
    EXPECT_EQ(-3000, protocol->getCurrentPosition(ABR_POSITION_REVIEW_BUFFER_START)); // from start of playlist
    EXPECT_EQ(0, protocol->getCurrentPosition(ABR_POSITION_RELATIVE)); // by definition
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * Fall off playlist and fail to resync
 */
TEST_F(HlsProtocolTest, testLivePositioningFailure) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"audio\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // live point?
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";
    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"        // live point?
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";
    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:5\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n"        // live point?
            "#EXTINF:5,\n"
            "8.ts\n"
            "#EXTINF:5,\n"
            "9.ts\n";
    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:7\n"
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n"
            "#EXTINF:5,\n"
            "9.ts\n"        // live point?
            "#EXTINF:5,\n"
            "10.ts\n"
            "#EXTINF:5,\n"
            "11.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts")(9, "9.ts")(10, "10.ts")(11, "11.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second)(9, 40 * Second)(10, 45 * Second)(11, 50 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do audio download

    // live and segment information is unavailable until video playlist arrives
    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_AUDIO, false, 2000, customPrivateHeaders);

    // no downloads yet, waiting for video playlist
    EXPECT_EQ(0, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for audio download
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    incrementLiveClock(10000);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers); // only video document being transferred before slot can start
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    setCurrentPosition(0, 0, 0);
    setCurrentSegmentId(3);

    // update playlist
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // fell off playlist
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    protocol->cancel(m_dummyCtx);
    // Will re-tune to the live point
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    targetSegment = 7;

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(2, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);

    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    incrementLiveClock(1000);

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(2, m_audioDocumentTransfers); // we don't reload audio playlist
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    incrementLiveClock(100);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    incrementLiveClock(100);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
}

/**
* Basic Live position reporting test - 2 streams
* 5 second chunk duration
* First two video segments 404
*/
TEST_F(HlsProtocolTest, testLivePositioning404Handling) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"audio\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"        // live point?
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";
    const porting::string mediaPlaylistB =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n";
    const porting::string mediaPlaylistC =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n";
    const porting::string mediaPlaylistD =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:7\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts")(9, "9.ts")(10, "10.ts")(11, "11.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second)(9, 40 * Second)(10, 45 * Second)(11, 50 * Second);

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    int targetSegment = 3;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

                                                   // do audio download

                                                   // live and segment information is unavailable until video playlist arrives
    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_AUDIO, false, 2000, customPrivateHeaders);

    // no downloads yet, waiting for video playlist
    EXPECT_EQ(0, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

                                                   // do video download

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
                                                   // retry same download requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    // try next segment
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment+1)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    missingSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
                                                   // retry same download requested
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment+1)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    // try next segment
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment + 2)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment+2), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment+1)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_FALSE(deliverSegment(protocol, getAt(fragmentPts, targetSegment+1), ABR_STREAM_AUDIO));
    cancelSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and audio synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment + 2)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment + 2), ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and audio synced

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);

    incrementLiveClock(10000);

    finishSegment(protocol, ABR_STREAM_AUDIO); // should complete positioning, start streaming, trigger download of next segments

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video and subtitles synced
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers); // only video document being transferred before slot can start
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
}

/**
 * Basic Live position reporting test - 2 streams
 * 5 second chunk duration
 * Enable second stream during playback
 * based on log from PCShow
 */
TEST_F(HlsProtocolTest, testLivePositioningSwitchingStreams) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTILES=\"audio\"\n"
        "variant.m3u8\n";

    const porting::string mediaPlaylistA =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:5,\n"
            "1.ts\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // live point?
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n";

    const porting::string mediaPlaylistB =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:2\n"
            "#EXTINF:5,\n"
            "2.ts\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // original live point
            "#EXTINF:5,\n"
            "4.ts\n"        // current live point
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n";

    const porting::string mediaPlaylistC =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:3\n"
            "#EXTINF:5,\n"
            "3.ts\n"        // original live point
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"        // current live point
            "#EXTINF:5,\n"
            "6.ts\n"
            "#EXTINF:5,\n"
            "7.ts\n";

    const porting::string mediaPlaylistD =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:4\n"
            "#EXTINF:5,\n"
            "4.ts\n"
            "#EXTINF:5,\n"
            "5.ts\n"
            "#EXTINF:5,\n"
            "6.ts\n"        // current live point
            "#EXTINF:5,\n"
            "7.ts\n"
            "#EXTINF:5,\n"
            "8.ts\n";

    const porting::map<int, porting::string> fragmentUri = porting::map_list_of<int, porting::string>(1, "1.ts")(2, "2.ts")(3, "3.ts")(4, "4.ts")(5, "5.ts")(6, "6.ts")(7, "7.ts")(8, "8.ts")(9, "9.ts")(10, "10.ts")(11, "11.ts");
    const porting::map<int, ABR_PTS_90_KHZ> fragmentPts = porting::map_list_of<int, ABR_PTS_90_KHZ>(1, 0)(2, 5 * Second)(3, 10 * Second)(4, 15 * Second)(5, 20 * Second)(6, 25 * Second)(7, 30 * Second)(8, 35 * Second)(9, 40 * Second)(10, 45 * Second)(11, 50 * Second);

    // start off with no streams selected
    m_selectDefaultStreams = false;
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    deliverPlaylist(protocol, mediaPlaylistA, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    int targetSegment = 3;
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced yet
    incrementLiveClock(500);
    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO); // start streaming

    ++targetSegment;
    EXPECT_EQ(2, m_videoTransfers);
    incrementLiveClock(500);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    incrementLiveClock(4000);

    m_selectDefaultStreams = true;
    protocol->refreshStreams();

    protocol->cancel(m_dummyCtx);
    incrementLiveClock(50);
    cancelSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(450);

    m_seenStartOfAssetDownload = false;

    targetSegment = 3;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));

    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylistB, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now
    incrementLiveClock(450);
    protocol->stream(getCurrentTime());
    incrementLiveClock(500);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(500);
    finishSegment(protocol, ABR_STREAM_AUDIO); // start streaming

    ingestNextChunk();
    incrementLiveClock(4000);

    ++targetSegment;
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    incrementLiveClock(450);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(500);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    ingestNextChunk();
    incrementLiveClock(4000);

    // slot will not begin until video playlist is transferred
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    // now slot begins and audio playlist is transferred
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    deliverPlaylist(protocol, mediaPlaylistC, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    ++targetSegment;
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    incrementLiveClock(450);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(500);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    ingestNextChunk();
    incrementLiveClock(4000);

    ++targetSegment;
    EXPECT_EQ(6, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_VIDEO));
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, getAt(fragmentPts, targetSegment), ABR_STREAM_AUDIO));
    incrementLiveClock(450);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(500);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    ingestNextChunk();
    incrementLiveClock(4000);

    // slot will not begin until video playlist is transferred
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    deliverPlaylist(protocol, mediaPlaylistD, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    // now slot begins and audio playlist is transferred
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    deliverPlaylist(protocol, mediaPlaylistD, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    // now choose different subtitles
    // carry on playback from same place
    m_selectDefaultStreams = true;
    m_targetLanguage = "fra";
    protocol->refreshStreams();

    protocol->cancel(m_dummyCtx);
    incrementLiveClock(50);
    cancelSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(450);

    m_seenStartOfAssetDownload = false;

    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));

    deliverPlaylist(protocol, mediaPlaylistD, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylistD, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri(getAt(fragmentUri, targetSegment)), m_audioSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, vodPositioningCalculations) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360,AUDIO=\"audio\"\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    PositioningCalculator calculator(*protocol);
    UtcTimeInstant playlistDateTime;
    UtcTimeBounds seekBounds;
    // request seek location for live point, from scratch
    calculator.requestSeek(SeekPosition(0, ABR_POSITION_START_POINT), 0, seekBounds);
    EXPECT_FALSE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());

    // got new playlist, with 15 segments of 5 seconds each
    const DurationMs playlistDuration = 15 * 5000;
    const DurationMs lastChunkDuration = 5000;
    calculator.setTotalDuration(playlistDuration, lastChunkDuration, playlistDateTime);

    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());
    EXPECT_EQ(0, calculator.getRequestedSeekFromPlaylistStart());

    calculator.attainedSeek(0);
    EXPECT_TRUE(calculator.hasAttainedPosition());

    EXPECT_EQ(0, calculator.calculateCurrentPosition(0, 0, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, calculator.calculateCurrentPosition(0, 0, ABR_POSITION_RELATIVE));
    EXPECT_EQ(-playlistDuration + lastChunkDuration, calculator.calculateCurrentPosition(0, 0, ABR_POSITION_END_POINT));

    // one chunk later, check position
    EXPECT_EQ(5000, calculator.calculateCurrentPosition(5000, 5000, ABR_POSITION_START_POINT));
    EXPECT_EQ(0, calculator.calculateCurrentPosition(5000, 5000, ABR_POSITION_RELATIVE));
    EXPECT_EQ(-playlistDuration + lastChunkDuration + 5000, calculator.calculateCurrentPosition(5000, 5000, ABR_POSITION_END_POINT));

    // one chunk later, we will do a relative seek
    calculator.requestSeek(SeekPosition(0, ABR_POSITION_RELATIVE), 5000, seekBounds);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());

    calculator.setTotalDuration(playlistDuration, lastChunkDuration, playlistDateTime);

    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_EQ(5000, calculator.getRequestedSeekFromPlaylistStart());

    /// @TODO add UTC seek tests. VOD asset doesn't have absolute time, so need to compare against bounds
}

TEST_F(HlsProtocolTest, livePositioningCalculations) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360,AUDIO=\"audio\"\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    PositioningCalculator calculator(*protocol);
    UtcTimeInstant playlistDateTime;
    UtcTimeBounds seekBounds;
    // request seek location for live point, from scratch
    calculator.requestSeek(SeekPosition(0, ABR_POSITION_START_POINT), 0, seekBounds);
    EXPECT_FALSE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());

    // got new playlist, with 15 segments of 5 seconds each
    const DurationMs playlistDuration = 15 * 5000;
    const DurationMs thirdChunkFromEndDuration = 5000;
    const DurationMs secondChunkFromEndDuration = 5000;
    const DurationMs lastChunkDuration = 5000;
    const DurationMs liveStartPoint = 12 * 5000; // 3 chunks before end
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);

    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());
    EXPECT_EQ(liveStartPoint, calculator.getRequestedSeekFromPlaylistStart());

    calculator.attainedSeek(liveStartPoint);
    EXPECT_TRUE(calculator.hasAttainedPosition());

    // check position calculations after attaining seek
    EXPECT_EQ(0, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_START_POINT));
    // PositioningCalculator doesn't support live current position calculations, so HlsProtocol handles it
    // these results are vaguely correct but don't handle the original tune point dropping out of the sliding window
    // the HlsProtocolTest.testLivePositioningSwitchingStreams test is more realistic
    // as the position used after changing stream selection depends on the reported position
    EXPECT_EQ(liveStartPoint, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_REVIEW_BUFFER_START));
    EXPECT_EQ(0, calculator.calculateCurrentPosition(0, liveStartPoint, ABR_POSITION_END_POINT));

    // one chunk later, we will do a relative seek
    calculator.requestSeek(SeekPosition(0, ABR_POSITION_RELATIVE), liveStartPoint + 5000, seekBounds);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_FALSE(calculator.hasAttainedPosition());

    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);

    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    EXPECT_EQ(liveStartPoint, calculator.getRequestedSeekFromPlaylistStart());

    // seek from review buffer start - not clipped
    calculator.requestSeek(SeekPosition(10000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    DurationMs requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(10000, requestedSeek);
    calculator.attainedSeek(requestedSeek);
    ABR_POSITION_TYPE mode = ABR_POSITION_RESTART;
    ABR_SEEK_BOUNDARY_CLIPPING clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(10000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

    // seek from review buffer start - clipped on end
    calculator.requestSeek(SeekPosition(90000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(60000, requestedSeek); // clipped to the VLP
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(60000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

    // seek from review buffer start - clipped on start
    calculator.requestSeek(SeekPosition(-1000, ABR_POSITION_REVIEW_BUFFER_START), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(0, requestedSeek); // clipped to the VLP
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

    // seek from position end point - not clipped
    calculator.requestSeek(SeekPosition(-20000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(40000, requestedSeek); // VLP is 60000, -20000 -> 40000
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(-20000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(ABR_POSITION_END_POINT, mode);
    EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

    // seek from position end point - clipped on end
    calculator.requestSeek(SeekPosition(90000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(60000, requestedSeek); // clipped to the VLP
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(ABR_POSITION_END_POINT, mode);
    EXPECT_EQ(ABR_SEEK_CLIPPED_END, clip);

    // seek from position end point - clipped on start
    calculator.requestSeek(SeekPosition(-100000, ABR_POSITION_END_POINT), liveStartPoint + 5000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(0, requestedSeek); // clipped to start
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(-60000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(ABR_POSITION_END_POINT, mode);
    EXPECT_EQ(ABR_SEEK_CLIPPED_START, clip);

    // set absolute time for playlist then do a UTC seek within the playlist
    playlistDateTime = UtcTimeInstant("2016-12-25T08:00:00Z");
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    calculator.requestSeek(SeekPosition("2016-12-25T08:00:44Z"), liveStartPoint + 1000, seekBounds);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(44000, requestedSeek);
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(44000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

    // UTC seek before the playlist
    calculator.requestSeek(SeekPosition("2016-12-25T07:59:30Z"), liveStartPoint + 1000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(0, requestedSeek);
    calculator.attainedSeek(requestedSeek);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

    // UTC seek after the playlist - clipped to the end of the playlist
    calculator.requestSeek(SeekPosition("2016-12-25T08:05:00Z"), liveStartPoint + 1000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(70000, requestedSeek); // end of review
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the end of the review, 1 segment from the end
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

    // Check conversion from uint64_t absolute times to int32_t relative time
    // UTC seek more than 2^31 milliseconds before playlist
    calculator.requestSeek(SeekPosition("1971-11-15T12:00:00Z"), liveStartPoint + 1000, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(0, requestedSeek);
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(0, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

    if (sizeof(time_t) > sizeof(porting::uint32_t)) {
        // UTC seek more than 2^31 milliseconds after playlist
        calculator.requestSeek(SeekPosition("2040-06-21T08:05:00Z"), liveStartPoint + 1000, seekBounds);
        calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
        EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
        requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
        EXPECT_EQ(70000, requestedSeek); // end of review
        calculator.attainedSeek(requestedSeek, true);
        mode = ABR_POSITION_RESTART;
        clip = ABR_SEEK_NOT_CLIPPED;
        EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the end of the playlist, 1 segment from the end
        EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
        EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);
    } else {
        LOG_MESSAGE("Skipping utc seek test for 2040 with 32-bit time_t - upgrade before 2038!");
    }

    // Set bounds within playlist
    seekBounds = UtcTimeBounds(UtcTimeInstant("2016-12-25T08:00:20Z"),UtcTimeInstant("2016-12-25T08:00:50"));
    // UTC seek close to start of playlist - should clip to start bound
    calculator.requestSeek(SeekPosition("2016-12-25T08:00:10Z"), liveStartPoint, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(20000, requestedSeek); // clipped to start bound
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(20000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

    // UTC seek close to end of playlist - should clip to end bound
    calculator.requestSeek(SeekPosition("2016-12-25T08:01:10Z"), liveStartPoint, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(50000, requestedSeek); // clipped to end bound
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(50000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_END);

    // Set only start bound
    seekBounds = UtcTimeBounds(UtcTimeInstant("2016-12-25T08:00:20Z"),UtcTimeInstant());
    // UTC seek close to start of playlist - should clip to start bound
    calculator.requestSeek(SeekPosition("2016-12-25T08:00:10Z"), liveStartPoint, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(20000, requestedSeek); // clipped to start bound
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(20000, calculator.getAttainedSeekPosition(mode, clip));
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_CLIPPED_START);

    // UTC seek to end of playlist and beyond the VLP. This is a UTC seek, so we do not clip to the VLP.
    calculator.requestSeek(SeekPosition("2016-12-25T08:01:10Z"), liveStartPoint, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(70000, requestedSeek); // end of review
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(70000, calculator.getAttainedSeekPosition(mode, clip)); // Seek is not clipped, we seek to the end of the playlist
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);

    // UTC seek close to end of playlist - should not clip
    calculator.requestSeek(SeekPosition("2016-12-25T08:01:00Z"), liveStartPoint, seekBounds);
    calculator.setReviewDuration(playlistDuration, (thirdChunkFromEndDuration + secondChunkFromEndDuration + lastChunkDuration), lastChunkDuration, liveStartPoint, playlistDateTime);
    EXPECT_TRUE(calculator.hasTargetPositionFromPlaylistStart());
    requestedSeek = calculator.getRequestedSeekFromPlaylistStart();
    EXPECT_EQ(60000, requestedSeek); // clipped to end bound
    calculator.attainedSeek(requestedSeek, true);
    mode = ABR_POSITION_RESTART;
    clip = ABR_SEEK_NOT_CLIPPED;
    EXPECT_EQ(60000, calculator.getAttainedSeekPosition(mode, clip)); // We clip the seek to the VLP, 3 segments from the end
    EXPECT_EQ(mode, ABR_POSITION_REVIEW_BUFFER_START);
    EXPECT_EQ(clip, ABR_SEEK_NOT_CLIPPED);
}

/**
 * Basic Live streaming test - 2 bitrates, separate audio
 * 5-6 second chunk duration (avoids 30 second buffer limit?)
 * larger chunk should not affect next download expectations
 */
TEST_F(HlsProtocolTest, testStreamingOnLiveWithVaryingChunkDuration) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360,AUDIO=\"audio\"\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:6\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"         // this is the default start point for live
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:6,\n"
        "3.ts\n"
        "#EXTINF:6,\n"
        "4.ts\n";

    { SCOPED_TRACE("Vid 1"); deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders); }
    { SCOPED_TRACE("Aud 1"); deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders); }
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("1.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // all synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    { SCOPED_TRACE("Vid 3"); deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 6000, customPrivateHeaders); }

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(6U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(8U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point
    // TODO, we're at live point, why wouldn't there be a reload time?!
    EXPECT_EQ(6000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(3, m_videoDocumentTransfers);

    // playlist 1 seg later
    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:6\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:6,\n"
        "3.ts\n"
        "#EXTINF:6,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    { SCOPED_TRACE("Vid 3"); deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders); }
    { SCOPED_TRACE("Aud 2"); deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders); }

    // at live point
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(6000U); }

}

TEST_F(HlsProtocolTest, SubToggleOnTest) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
    protocol->stream(getCurrentTime());

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);

    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);



    // REFRESH STREAMS HERE
    m_targetLanguage = "eng";   // this should mean english subtitles will now also be enabled.
    protocol->refreshStreams();
    ASSERT_TRUE(protocol->beginAddSubtitles(false));
    bool triggerSubtitleDownloads = protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration());
    EXPECT_FALSE(triggerSubtitleDownloads);
    EXPECT_TRUE(m_subtitleDocumentTransferRequested);

    // Subtitle playlist download
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);

    const porting::string subtitlePlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1001\n"
            "#EXTINF:10,\n"
            "1001.vtt\n"
            "#EXTINF:10,\n"
            "1002.vtt\n"
            "#EXTINF:10,\n"
            "1003.vtt\n"
            "#EXTINF:10,\n"
            "1004.vtt\n"         // this should be the delivery point - start of subtitle download
            "#EXTINF:10,\n"
            "1005.vtt\n"
            "#EXTINF:10,\n"
            "1006.vtt\n"
            "#EXTINF:10,\n"
            "1007.vtt\n";

    deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, true, 10000, customPrivateHeaders);
    EXPECT_TRUE(m_subtitleFragmentTransferRequested);
    //
    EXPECT_EQ(Uri("1006.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_EQ(Uri("1004.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    EXPECT_EQ(Uri("1005.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    EXPECT_EQ(Uri("1006.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_SUBTITLE));
    ASSERT_EQ(4U, getTotalIngestedCount());
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    ingestNextChunk();
    incrementLiveClock();
    ASSERT_EQ(9U, getTotalIngestedCount());

    EXPECT_TRUE(hasFirstSubtitleChunkReceived()); // slot with required subtitles segment is delivered
}

TEST_F(HlsProtocolTest, SubToggleOffTest) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:5,\n"
            "1000.ts\n"
            "#EXTINF:5,\n"
            "1001.ts\n"
            "#EXTINF:5,\n"
            "1002.ts\n"
            "#EXTINF:5,\n"
            "1003.ts\n"
            "#EXTINF:5,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:5,\n"
            "1005.ts\n"
            "#EXTINF:5,\n"
            "1006.ts\n";

    const porting::string subtitlePlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:5,\n"
            "1000.vtt\n"
            "#EXTINF:5,\n"
            "1001.vtt\n"
            "#EXTINF:5,\n"
            "1002.vtt\n"
            "#EXTINF:5,\n"
            "1003.vtt\n"
            "#EXTINF:5,\n"
            "1004.vtt\n"         // this should be the live point
            "#EXTINF:5,\n"
            "1005.vtt\n"
            "#EXTINF:5,\n"
            "1006.vtt\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    // do subtitle download
    deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, true, 5000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("1004.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);
    protocol->stream(getCurrentTime());

    m_targetLanguage.clear();
    protocol->refreshStreams();
    EXPECT_FALSE(protocol->beginAddSubtitles(false));
    // This would the occur from the ContentStateBase
    cancelSegment(protocol, ABR_STREAM_SUBTITLE);
    protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration());

    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_EQ(Uri("1006.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);

    porting::string mediaPlaylistReloaded =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:5\n"
            "#EXT-X-MEDIA-SEQUENCE:1002\n"
            "#EXTINF:5,\n"
            "1002.ts\n"
            "#EXTINF:5,\n"
            "1003.ts\n"
            "#EXTINF:5,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:5,\n"
            "1005.ts\n"
            "#EXTINF:5,\n"
            "1006.ts\n"
            "#EXTINF:5,\n"
            "1007.ts\n"
            "#EXTINF:5,\n"
            "1008.ts\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylistReloaded, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylistReloaded, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(2, m_audioDocumentTransfers);

    EXPECT_EQ(Uri("1007.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("1007.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);


    // There will be two requests as request 2 would happen straight after request 1, and before the refresh streams.
    // The second chunk would be cancelled/flushed.
    EXPECT_EQ(2, m_subtitleTransfers);

}

TEST_F(HlsProtocolTest, ToggleSubLanguageWithBuffer) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"subtitles/fra/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    //position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"         // this should be the live point
        "#EXTINF:10,\n"
        "6.ts\n"
        "#EXTINF:10,\n"
        "7.ts\n"
        "#EXT-X-ENDLIST\n";

    const porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.vtt\n"
        "#EXTINF:10,\n"
        "2.vtt\n"
        "#EXTINF:10,\n"
        "3.vtt\n"
        "#EXTINF:10,\n"
        "4.vtt\n"
        "#EXTINF:10,\n"
        "5.vtt\n"         // this should be the live point
        "#EXTINF:10,\n"
        "6.vtt\n"
        "#EXTINF:10,\n"
        "7.vtt\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //video and audio playlists are the same
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("1.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_audioTransfers);
   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
   finishSegment(protocol, ABR_STREAM_AUDIO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   protocol->stream(getCurrentTime());

   EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_audioTransfers);
   EXPECT_EQ(Uri("2.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
   finishSegment(protocol, ABR_STREAM_AUDIO);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);

   ABR_PTS_90_KHZ chunkPTSBeforeRefresh[2], chunkPTSAfterRefresh[2];
   int counter = 0;

   //Fetch and store the PTS of subtitle segnments
   while(!m_chunks.empty()) {
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_SUBTITLE) {
            chunkPTSBeforeRefresh[counter] =  m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts();
            counter++;
        }
        m_chunks.pop_front();
    }

   EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_videoTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);

   EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_audioTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));
   finishSegment(protocol, ABR_STREAM_AUDIO);

   EXPECT_EQ(Uri("3.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_subtitleTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_SUBTITLE));

   m_targetLanguage.clear();
   m_targetLanguage = "fra";
   protocol->refreshStreams();
   EXPECT_FALSE(protocol->beginAddSubtitles(false));
   cancelSegment(protocol, ABR_STREAM_SUBTITLE);
   bool triggerSubtitleDownloads = protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration());
   EXPECT_FALSE(triggerSubtitleDownloads);
   EXPECT_TRUE(m_subtitleDocumentTransferRequested);


   EXPECT_EQ(Uri("subtitles/fra/s.m3u8"), m_subtitleDocumentUri.relativeUri);
   const porting::string subtitlePlaylistReloaded =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.vtt\n"
        "#EXTINF:10,\n"
        "2.vtt\n"
        "#EXTINF:10,\n"
        "3.vtt\n"
        "#EXTINF:10,\n"
        "4.vtt\n"
        "#EXTINF:10,\n"
        "5.vtt\n"         // this should be the live point
        "#EXTINF:10,\n"
        "6.vtt\n"
        "#EXTINF:10,\n"
        "7.vtt\n"
        "#EXT-X-ENDLIST\n";

   deliverPlaylist(protocol, subtitlePlaylistReloaded, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);

   EXPECT_EQ(Uri("2.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);

   counter = 0;

   while(!m_chunks.empty()) {
        if(getStreamTypeFromChunkType(m_chunks.front()->getChunkType()) == ABR_STREAM_SUBTITLE) {
            chunkPTSAfterRefresh[counter] =  m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts();
            EXPECT_EQ(chunkPTSAfterRefresh[counter], chunkPTSBeforeRefresh[counter]);
            counter++;
        }
        m_chunks.pop_front();
   }
}

TEST_F(HlsProtocolTest, DisablingSubtitlesWhenDownloadsWereInProgress) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"subtitles/fra/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    //position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXT-X-ENDLIST\n";

    porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.vtt\n"
        "#EXTINF:10,\n"
        "2.vtt\n"
        "#EXTINF:10,\n"
        "3.vtt\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   protocol->stream(getCurrentTime());
   ingestNextChunk();

   EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_EQ(Uri("2.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   ingestNextChunk();

   EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_videoTransfers);
   EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   // keep transfer in progress

   // Disable subtitles
   m_targetLanguage = "";
   protocol->refreshStreams();
   EXPECT_FALSE(protocol->beginAddSubtitles(false));
   // slot is empty but there is video download in progress. Won't trigger a new slot
   EXPECT_FALSE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration()));
}

TEST_F(HlsProtocolTest, DisablingSubtitlesWhenDownloadsWereNotInProgress) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"subtitles/fra/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    //position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXT-X-ENDLIST\n";

    porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.vtt\n"
        "#EXTINF:10,\n"
        "2.vtt\n"
        "#EXTINF:10,\n"
        "3.vtt\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   protocol->stream(getCurrentTime());
   ingestNextChunk();

   EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_EQ(Uri("2.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   ingestNextChunk();

   EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_videoTransfers);
   EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);

   EXPECT_EQ(Uri("3.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_subtitleTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);

   // Disable subtitles
   m_targetLanguage = "";
   protocol->refreshStreams();
   EXPECT_TRUE(protocol->beginAddSubtitles(false));
   // We are turning subs off here, we definitely dont need to start a slot early
   EXPECT_FALSE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration()));
}

TEST_F(HlsProtocolTest, DisablingEnablingSubtitles) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"fra\",URI=\"subtitles/fra/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    //position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXT-X-ENDLIST\n";

    porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:30,\n"
        "1.vtt\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);
   protocol->stream(getCurrentTime());
   ingestNextChunk();

   EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   ingestNextChunk();

   EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_videoTransfers);
   EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);

   // Disable subtitles
   m_targetLanguage = "";
   EXPECT_EQ(abr::Subtitles_Changed, protocol->refreshStreams());
   EXPECT_TRUE(protocol->beginAddSubtitles(false));

   // Slot already delivered, dont create new one
   EXPECT_FALSE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration()));

   // Enable subtitles
   m_targetLanguage = "fra";
   EXPECT_EQ(abr::Subtitles_Changed, protocol->refreshStreams());
   protocol->beginAddSubtitles(false);
   EXPECT_FALSE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration())); // will trigger document beginDocumentTransfer

   // do playlist download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   // download and deliver a subtitle segment
   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_subtitleTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE); // before the change in HlsProtocol, a catchup slot was created at this point

   // Disable subtitles
   m_targetLanguage = "";
   EXPECT_EQ(abr::Subtitles_Changed, protocol->refreshStreams());
   protocol->beginAddSubtitles(false);
   EXPECT_TRUE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration())); // a new slot is triggered

   // Enable subtitles
   m_targetLanguage = "eng";
   EXPECT_EQ(abr::Subtitles_Changed, protocol->refreshStreams());
   protocol->beginAddSubtitles(false);
   EXPECT_FALSE(protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration())); // catchup slot created

   // do playlist download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("1.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(3, m_subtitleTransfers);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
   finishSegment(protocol, ABR_STREAM_SUBTITLE);

   // last subtitle segment has been delivered.
   // Before the change in HlsProtocol, the delivery was stuck because
   // of the earlier catchup slot which was making this slot not full.
   EXPECT_EQ(2U, getChunksCount()); // without the change, this would 1
}

TEST_F(HlsProtocolTest, testToggleOffWithFullBuffer) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // position to live tune point (3 segments from end)
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.ts\n"
            "#EXTINF:10,\n"
            "1001.ts\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n";

    const porting::string subtitlePlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1000\n"
            "#EXTINF:10,\n"
            "1000.vtt\n"
            "#EXTINF:10,\n"
            "1001.vtt\n"
            "#EXTINF:10,\n"
            "1002.vtt\n"
            "#EXTINF:10,\n"
            "1003.vtt\n"
            "#EXTINF:10,\n"
            "1004.vtt\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.vtt\n"
            "#EXTINF:10,\n"
            "1006.vtt\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
    // do subtitle download
    deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1004.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1004.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("1004.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);
    protocol->stream(getCurrentTime());

    ingestNextChunk();
    incrementLiveClock(3000);
    EXPECT_EQ(Uri("1005.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("1005.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(Uri("1005.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_subtitleTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE);

    ingestNextChunk();
    incrementLiveClock(3000);
    EXPECT_EQ(Uri("1006.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));

    EXPECT_EQ(Uri("1006.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));

    EXPECT_EQ(Uri("1006.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_SUBTITLE));


    m_targetLanguage.clear();
    protocol->refreshStreams();
    EXPECT_FALSE(protocol->beginAddSubtitles(false));
    // This would the occur from the ContentStateBase
    cancelSegment(protocol, ABR_STREAM_SUBTITLE);
    protocol->finishAddSubtitles(m_bandwidthPolicy.getBufferDuration());


    ingestNextChunk();
    incrementLiveClock(4000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    porting::string mediaPlaylistReloaded =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1002\n"
            "#EXTINF:10,\n"
            "1002.ts\n"
            "#EXTINF:10,\n"
            "1003.ts\n"
            "#EXTINF:10,\n"
            "1004.ts\n"         // this should be the live point
            "#EXTINF:10,\n"
            "1005.ts\n"
            "#EXTINF:10,\n"
            "1006.ts\n"
            "#EXTINF:10,\n"
            "1007.ts\n"
            "#EXTINF:10,\n"
            "1008.ts\n";


    // do video download
    deliverPlaylist(protocol, mediaPlaylistReloaded, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    // video and audio playlists are the same
    deliverPlaylist(protocol, mediaPlaylistReloaded, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(2, m_audioDocumentTransfers);

    EXPECT_EQ(Uri("1007.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("1007.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);


    // There will be Three requests But only 2 will complete.
    // The third chunk would be cancelled/flushed.
    EXPECT_EQ(3, m_subtitleTransfers);
}

/**
 * Basic Event / Growing VoD streaming test - 2 bitrates
 * Reaches end of event and becomes VoD
 */
TEST_F(HlsProtocolTest, testStreamingOnGrowingVod) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-PLAYLIST-TYPE:EVENT\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"        // event / vod start point
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_GROWING_VOD, m_assetType);

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    // switch to higher bitrate
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);


    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point

    EXPECT_EQ(5000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    // no video to download
    EXPECT_EQ(4, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-PLAYLIST-TYPE:VOD\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXT-X-ENDLIST\n";

    EXPECT_EQ(4, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(m_seenChangeOfAssetDetail);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(500000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(500000, 9950, NULL);
    incrementLiveClock(9950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(6U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_TRUE(m_seenEndOfAssetDownload);
}


/**
 * Growing VoD streaming test - 2 bitrates
 * Reaches end of event and becomes VoD, tag added after reload
 */
TEST_F(HlsProtocolTest, testStreamingOnGrowingVodWithDelayedTag) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-PLAYLIST-TYPE:EVENT\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"        // event / vod start point
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(m_seenStartOfAssetDownload);
    EXPECT_EQ(ABR_ASSET_TYPE_GROWING_VOD, m_assetType);

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(4U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(6U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(8U, getTotalIngestedCount());
    ingestNextChunk();

    // at live point

    EXPECT_EQ(5000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    // no video to download
    EXPECT_EQ(4, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-PLAYLIST-TYPE:EVENT\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(4, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_EQ(2, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("5.ts"), m_audioSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_AUDIO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(9950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);
    ASSERT_EQ(10U, getTotalIngestedCount());
    ingestNextChunk();

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-PLAYLIST-TYPE:EVENT\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXT-X-ENDLIST\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 5000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_EQ(3, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 5000, customPrivateHeaders);

    ingestNextChunk(); // the end chunk
    ASSERT_EQ(10U, getTotalIngestedCount()); // still five as EOS ones do not trigger an increase in count
    EXPECT_TRUE(m_seenChangeOfAssetDetail);
    EXPECT_EQ(ABR_ASSET_TYPE_VOD, m_assetType);



    EXPECT_TRUE(m_seenEndOfAssetDownload);
}



enum PlaylistType {
    PT_Segment,
    PT_IFrame
};

enum PlaylistEncryption {
    PE_Clear,
    PE_Encrypted
};


// Define the empty range to make comparison easier
static ByteRange gEmptyRange;

// Set up a list of ByteRange to be used in the test cases
static ByteRange gByterangeSample[5] = {
    ByteRange(20680,376),
    ByteRange(21620,160176),
    ByteRange(8272,199468),
    ByteRange(17296,334264),
    ByteRange(15040,502148)} ;

// Returns padding size of the byte range
static Padding getPadding(const abr::ByteRange& original) {
    PartialData partialData;
    (void)partialData.set(crypt::AES_128_CYPHER_BLOCK_LENGTH, original);
    return partialData.getPadding();
}

// returns readjusted byterange assuming it is of encrypted iframe
static ByteRange encryptedByteRangeDownloadSize(const ByteRange& original) {
    // calculate front margin and back margin.
    //    16 bytes boundary : |        |        |        |     ....       |        |
    // 1. Byte range        :               ###################################
    // 2. Front margin      :          #####
    // 3. Back margin       :                                                  ####
    // 4. IV                : #########
    // 5. Data to download  : #####################################################
    // 6. Data to decrypt   :          ############################################
    // 7. Data to deliver   :               ###################################
    PartialData partialData;
    return partialData.set(crypt::AES_128_CYPHER_BLOCK_LENGTH, original);
}

porting::string livePlaylistOfLength(int startSegment, int endSegment, PlaylistType type, PlaylistEncryption encryption) {
    porting::string playlist = "#EXTM3U\n";
    if (type == PT_IFrame) {
        playlist += "#EXT-X-I-FRAMES-ONLY\n";
    }
    playlist += "#EXT-X-TARGETDURATION:10\n#EXT-X-PLAYLIST-TYPE:EVENT\n#EXT-X-MEDIA-SEQUENCE:1\n";

    if(encryption == PE_Encrypted) {
        playlist += "#EXT-X-KEY:METHOD=AES-128,URI=\"test.key\"\n";
    }

    int counter = startSegment;
    while (counter <= endSegment) {
        porting::string url =porting::string(porting::lexical_cast<porting::string>(counter)) + (".ts\n");
        if (type == PT_IFrame) {
            int y = 0;
            while (y < 5) {
                playlist += ("#EXTINF:2,\n#EXT-X-BYTERANGE:");
                playlist += porting::lexical_cast<porting::string>(gByterangeSample[y].getLength());
                playlist += "@";
                playlist += porting::lexical_cast<porting::string>(gByterangeSample[y].getOffset());
                playlist += "\n";
                playlist+= url;
                ++y;
            }
        } else {
            playlist += ("#EXTINF:10,\n");
            playlist += url;
        }
        ++counter;

    }
    return playlist;
}

porting::string vodPlaylistOfLength(int x, PlaylistType type, PlaylistEncryption encryption) {
    porting::string playlist = livePlaylistOfLength(1, x, type, encryption);
    playlist += ("#EXT-X-ENDLIST\n");
    return playlist;
}

TEST_F(HlsProtocolTest, TrickModeEnableDisablePositionTest) {

    const porting::string masterPlaylist = "#EXTM3U\n"
            "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000*20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());

    // there will be multiple downloads per segment now. One per IFrame.
    int x = 0;
    while (x < 4) {
        EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
        EXPECT_EQ(5 + x, m_videoTransfers);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + (2*x)), ABR_STREAM_VIDEO));
        finishSegment(protocol, ABR_STREAM_VIDEO);
        ++x;
    }

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(9, m_videoTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 30, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // Start back at the beginning of segment 3 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

}

/// @todo This change in speed test can be extended to changing between IFrame playlists during the relevant user story
TEST_F(HlsProtocolTest, TrickModeEnableThenIncreaseSpeedThenDisable) {

    const porting::string masterPlaylist = "#EXTM3U\n"
            "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";
    int iframeSkipValue = 0;

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000*20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());

    // there will be multiple downloads per segment now. One per IFrame.
    int x = 0;
    while (x < 4) {
        EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
        EXPECT_EQ(5 + x, m_videoTransfers);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + (2*x)), ABR_STREAM_VIDEO));
        finishSegment(protocol, ABR_STREAM_VIDEO);
        ++x;
    }
    iframeSkipValue = protocol->getIframeSkipPositionWhileTrickPlay();
    EXPECT_EQ(1 , iframeSkipValue);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(9, m_videoTransfers);

    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    tmc.m_trickModeSpeedDirection = 16000;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);


    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(10, m_videoTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 30, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    iframeSkipValue = protocol->getIframeSkipPositionWhileTrickPlay();
    EXPECT_EQ(4 , iframeSkipValue);

    newTimePosition = 30000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Test with a speed that is not exactly divisible by the number segment duration to ensure that we round up the frames
    // to skip.

    tmc.m_trickModeSpeedDirection = 6000;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    iframeSkipValue = protocol->getIframeSkipPositionWhileTrickPlay();
    EXPECT_EQ(2 , iframeSkipValue);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // Start back at the beginning of segment 3 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

}


TEST_F(HlsProtocolTestWithUnpacedDelivery, TrickModeEndOfStreamNotSignalledUntilAllFramesDelivered) {

    const porting::string masterPlaylist = "#EXTM3U\n"
        "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    const porting::vector<porting::string> segmentNames = porting::list_of<porting::string>("0.ts")("1.ts")("2.ts")("3.ts")("4.ts")("5.ts")("6.ts")("7.ts")("8.ts")("9.ts")("10.ts")("11.ts")("12.ts")("13.ts")("14.ts")("15.ts")("16.ts")("17.ts")("18.ts")("19.ts")("20.ts");

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(500);

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    ingestNextChunk();

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 10, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000 * 20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    protocol->stream(getCurrentTime());

    ChunkList::iterator firstChunk = m_chunks.begin();
    EXPECT_TRUE((*firstChunk)->getDownloadableSegment()->isFirst());

    EXPECT_FALSE(m_seenEndOfAssetDownload);
    EXPECT_TRUE(m_seenFirstSegment);
    m_seenFirstSegment = false;
    // there will be multiple downloads per segment now. One per IFrame.
    int x = 1; // start at one because we delivered the first Iframe of 5 above, only have 4 left in this segment
    for (int seg = 2; seg <= 20; ++seg) {
        for (; x <= 4; ++x) {
            while (!m_videoFragmentTransferRequested) {
                incrementLiveClock(1000);
                // force buffer level to 0 to make protocol start the next slot
                m_bandwidthPolicy.resetBufferDurationMs();
                protocol->startPendingSlot(getCurrentTime());
            }
            EXPECT_EQ(Uri(segmentNames[seg]), m_videoSegmentUri.getUri().relativeUri);
            EXPECT_EQ(5 * (seg - 1) + x - 1, m_videoTransfers);

            EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + 8 * (seg - 2) + (2 * x)), ABR_STREAM_VIDEO));
            finishSegment(protocol, ABR_STREAM_VIDEO);
        }
        x = 0;

        dispatchFrame(protocol);
        ingestNextChunk();
    }
    // all the frames have been downloaded, but only a few have been delivered
    EXPECT_FALSE(m_seenEndOfAssetDownload);

    for (x = 0; x < 100; ++x) {
        incrementLiveClock(500);
        dispatchFrame(protocol);
        ingestNextChunk();
        if (m_seenEndOfAssetDownload) {
            break;
        }
    }
    // all the frames have been delivered
    EXPECT_TRUE(m_seenEndOfAssetDownload);
    EXPECT_EQ(0U, getChunksCount());
    EXPECT_GT(getTotalIngestedCount(), 90U);
}

TEST_F(HlsProtocolTestWithUnpacedDelivery, TrickModeLiveEndOfStreamNotSignalled) {

    const porting::string masterPlaylist = "#EXTM3U\n"
        "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    const porting::vector<porting::string> segmentNames = porting::list_of<porting::string>("0.ts")("1.ts")("2.ts")("3.ts")("4.ts")("5.ts")("6.ts")("7.ts")("8.ts")("9.ts")("10.ts")("11.ts")("12.ts")("13.ts")("14.ts")("15.ts")("16.ts")("17.ts")("18.ts")("19.ts")("20.ts");

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(500);

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    porting::string playlist =  livePlaylistOfLength(1, 20, PT_Segment, PE_Clear);
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    ingestNextChunk();

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 10, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    playlist =  livePlaylistOfLength(1, 13, PT_IFrame, PE_Clear);
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000 * 20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    protocol->stream(getCurrentTime());
    ChunkList::iterator firstChunk = m_chunks.begin();
    EXPECT_TRUE((*firstChunk)->getDownloadableSegment()->isFirst());

    EXPECT_FALSE(m_seenEndOfAssetDownload);
    EXPECT_TRUE(m_seenFirstSegment);
    m_seenFirstSegment = false;
    // there will be multiple downloads per segment now. One per IFrame.
    int x = 1; // start at one because we delivered the first Iframe of 5 above, only have 4 left in this segment
    for (int seg = 2; seg <= 13; ++seg) { // it will deliverEnd once it has reached the end of the first playlist
        for (; x <= 4; ++x) {
            while (!m_videoFragmentTransferRequested) {
                incrementLiveClock(1000);
                // force buffer level to 0 to make protocol start the next slot
                m_bandwidthPolicy.resetBufferDurationMs();
                protocol->startPendingSlot(getCurrentTime());
            }
            EXPECT_EQ(Uri(segmentNames[seg]), m_videoSegmentUri.getUri().relativeUri);
            EXPECT_EQ(5 * (seg - 1) + x - 1, m_videoTransfers);

            EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + 8 * (seg - 2) + (2 * x)), ABR_STREAM_VIDEO));
            finishSegment(protocol, ABR_STREAM_VIDEO);
        }
        x = 0;

        dispatchFrame(protocol);
        ingestNextChunk();
    }

    EXPECT_TRUE(hasSegmentVideoEndReceived());
    EXPECT_FALSE(m_seenEndOfAssetDownload);  // don't expect end of asset while there are still iFrames to be delivered
    EXPECT_EQ(0U, getChunksCount());
}

TEST_F(HlsProtocolTestWithUnpacedDelivery, TrickModeDispatchSelectsBestFitIFrame) {
    // Test that HlsProtocol::dispatchFrame will select the Iframe that is the
    // nearest match to current time in terms of when it should be delivered, and
    // should skip Iframes up to that point in order to maintain the capped maximum
    // Iframes to deliver in a second.

    // Generate a manifest for trick modes with one Iframe per fragment (so we can
    // determine by fragment PTS which Iframe has been dispatched).
    const porting::string masterPlaylist = "#EXTM3U\n"
        "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";

    porting::string playlist = "#EXTM3U\n";
    playlist += "#EXT-X-I-FRAMES-ONLY\n";
    playlist += "#EXT-X-TARGETDURATION:1\n#EXT-X-PLAYLIST-TYPE:EVENT\n#EXT-X-MEDIA-SEQUENCE:1\n";

    int counter = 0;
    while (counter <= 32) {
        porting::string url =porting::string(porting::lexical_cast<porting::string>(counter)) + (".ts\n");

        playlist += ("#EXTINF:1,\n#EXT-X-BYTERANGE:");
        playlist += porting::lexical_cast<porting::string>(gByterangeSample[0].getLength());
        playlist += "@";
        playlist += porting::lexical_cast<porting::string>(gByterangeSample[0].getOffset());
        playlist += "\n";
        playlist+= url;

        ++counter;
    }

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // Start in trick modes and download the relevant Iframes
    UtcTimeBounds bounds;
    // Turn on trick modes. With a display rate of 2 frames per second and a speed of 4000 we will
    // expect to skip every other frame download
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), tmc, bounds);

    // do video download
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 1000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("0.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 2, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 90000 * 4, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    // Download all the rest of the Iframes (but we're not dispatching any yet)
    for (int seg = 6; seg <= 30; seg+=2) {
        while (!m_videoFragmentTransferRequested) {
            // force buffer level to 0 to make protocol start the next slot
            m_bandwidthPolicy.resetBufferDurationMs();
            protocol->startPendingSlot(getCurrentTime());
        }

        porting::string segmentName(porting::lexical_cast<porting::string>(seg) + ".ts");
        EXPECT_EQ(seg/2 + 1, m_videoTransfers);
        EXPECT_EQ(Uri(segmentName), m_videoSegmentUri.getUri().relativeUri);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * seg, ABR_STREAM_VIDEO));
        finishSegment(protocol, ABR_STREAM_VIDEO);
    }

    // Dispatch an Iframe and check the PTS
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_TRUE(m_chunks.front()->getDownloadableSegment()->isFirst());
    EXPECT_EQ(ABR_PTS_90_KHZ(0), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Advance the clock by the nominal delivery amount (500ms) and dispatch the next
    // Iframe - PTS should advance to the next downloaded Iframe
    incrementLiveClock(500);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000U * 2), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Advance the clock by the maximum that would deliver the next Iframe (750ms)
    incrementLiveClock(750);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000 * 4), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Get back to the normal delivery point (250ms)
    incrementLiveClock(250);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000U * 6), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Advance the clock by the minimum that would skip one Iframe (751ms)
    // Skip over 8 to 10
    incrementLiveClock(751);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000U * 10), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Get back to the normal delivery point (749ms)
    incrementLiveClock(749);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000U * 12), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Advance the clock by the maximum that would skip one Iframe (1250ms)
    // Skip over 14 to 16
    incrementLiveClock(1250);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000 * 16), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Get back to the normal delivery point (250ms)
    incrementLiveClock(250);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000 * 18), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
    // Advance the clock by the minimum that would skip two Iframes (1251ms)
    // Skip 20, 22 to 24
    incrementLiveClock(1251);
    dispatchFrame(protocol);
    ASSERT_FALSE(m_chunks.empty());
    EXPECT_EQ(ABR_PTS_90_KHZ(90000 * 24), m_chunks.front()->getDownloadableSegment()->getSegmentReferencePts());
    ingestNextChunk();
 }

TEST_F(HlsProtocolTest, TrickModeMultipleStreamsTest) {

  const porting::string masterPlaylist = "#EXTM3U\n"
    "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
    "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/a.m3u8\"\n"
    "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
    "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
    "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/a.m3u8"), m_subtitleDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do playlist downloads
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("1.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(Uri("1.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO); // should be synced now
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_SUBTITLE));
    finishSegment(protocol, ABR_STREAM_SUBTITLE); // should be synced now
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced now

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(Uri("2.ts"), m_subtitleSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_AUDIO));
    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_SUBTITLE));


    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    finishSegment(protocol, ABR_STREAM_AUDIO);

    //Move to trick mode mid download
    protocol->cancel(m_dummyCtx);
    m_seenStartOfAssetDownload = false;

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(2, m_subtitleTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000*20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());

    // there will be multiple downloads per segment now. One per IFrame.
    int x = 0;
    while (x < 4) {
        EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
        EXPECT_EQ(4 + x, m_videoTransfers);

        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_subtitleTransfers);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + (2*x)), ABR_STREAM_VIDEO));
        finishSegment(protocol, ABR_STREAM_VIDEO);
        ++x;
    }
    x = 0;
    while (x < 5) {
        EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
        EXPECT_EQ(8 + x , m_videoTransfers);
        EXPECT_EQ(2, m_audioTransfers);
        EXPECT_EQ(2, m_subtitleTransfers);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * (30 + (2*x)), ABR_STREAM_VIDEO));
        finishSegment(protocol, ABR_STREAM_VIDEO);
        ++x;
    }


    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);

    EXPECT_EQ(2, m_audioDocumentTransfers);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(2, m_subtitleDocumentTransfers);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    // Start back at the beginning of segment 3 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(14, m_videoTransfers);
    EXPECT_EQ(Uri("4.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_subtitleSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_audioTransfers);
    EXPECT_EQ(3, m_subtitleTransfers);

}



TEST_F(HlsProtocolTest, TrickModeEnableThenIncreaseSpeedThenDisable_Encrypted) {
    // This test is extension of TrickModeEnableThenIncreaseSpeedThenDisable with encryption key tag.
    // If the contents are encrypted in iframe trick mode, HlsProtocol must readjust the offset
    // and the length of the content to download in ByteRange class. This test will check if the
    // byte range is updated correctly.

  const porting::string masterPlaylist = "#EXTM3U\n"
    "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
    "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
    "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Encrypted), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_FALSE( m_videoSegmentUri.hasByteRange());
    EXPECT_EQ(gEmptyRange, m_videoSegmentUri.getByteRange());
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    // Check transferred count
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());


    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_FALSE(m_videoSegmentUri.hasByteRange());
    EXPECT_EQ(gEmptyRange, m_videoSegmentUri.getByteRange());
    // Check transferred count
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000*10, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_FALSE( m_videoSegmentUri.hasByteRange());
    EXPECT_EQ(gEmptyRange, m_videoSegmentUri.getByteRange());

    // Check transferred count
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on trick modes.
    trick_mode::TrickModeConfiguration tmc(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Encrypted), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(true, m_videoSegmentUri.hasByteRange());
    EXPECT_EQ(encryptedByteRangeDownloadSize(gByterangeSample[0]), m_videoSegmentUri.getByteRange());

    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 90000*20, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO, getPadding(gByterangeSample[0]));
    protocol->stream(getCurrentTime());

    // there will be multiple downloads per segment now. One per IFrame.
    int x = 0;
    while (x < 4) {
        EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
        EXPECT_EQ(true, m_videoSegmentUri.hasByteRange());
        EXPECT_EQ(encryptedByteRangeDownloadSize(gByterangeSample[x+1]), m_videoSegmentUri.getByteRange());
        EXPECT_EQ(5 + x, m_videoTransfers);

        EXPECT_TRUE(deliverSegment(protocol, 90000 * (22 + (2*x)), ABR_STREAM_VIDEO));
        // Call the protocol to get PTS value for a buffer that contains a SYNC byte and
        // PTS offset by the padding amount for this transfer.
        // This is to verify that the protocol correctly compensates for padding added to encrypted Iframe
        // downloads when parsing the PTS value from the Iframe.
        {
            iso13818_1::PCR ptsSupplied(90000 * (22 + (2*x)));
            iso13818_1::PCR ptsRetrieved;
            iso13818_1::PCR subtitlePTS;
            porting::vector<ABR_STREAM_DETAIL> streamDetails;

            // Should only need a small buffer
            unsigned char buffer[iso13818_1::TS_PACKET_SIZE * 2];
            // Populate a sync byte and PTS into the buffer.
            abr::test::fakeTSPacket(reinterpret_cast<char *>(&buffer[getPadding(gByterangeSample[x+1]).getFront()]),
                    100,
                    ptsSupplied,
                    ptsSupplied);

            ptsRetrieved = protocol->getPtsValue(VideoMemoryPool, buffer, sizeof(buffer), subtitlePTS, streamDetails, false);

            EXPECT_TRUE(ptsRetrieved.isValid());
            EXPECT_EQ(ptsSupplied.getValue(), ptsRetrieved.getValue());
        }
        finishSegment(protocol, ABR_STREAM_VIDEO, getPadding(gByterangeSample[x+1]));
        ++x;
    }
    // Assert m_chunk.size() is 5
    ASSERT_EQ(5u, m_chunks.size());
    // Check the size after chunking (trimming the padding)
    // As Tester internally uses fixed amount of data, DUMMY_FRAGMENT_DATA_SIZE, the size will be different to
    // the real byte-range.
    x = 0;
    for(ChunkList::iterator itr = m_chunks.begin(); itr != m_chunks.end() ; ++itr, ++x) {
        Padding padding = getPadding(gByterangeSample[x]);
        porting::shared_ptr<DownloadableSegment> segment = (*itr)->getDownloadableSegment();
        unsigned long delta = DUMMY_FRAGMENT_DATA_SIZE - segment->getSize();
        unsigned long paddingSize = padding.getFront() + padding.getRear();
        EXPECT_EQ(paddingSize, delta);
    }

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(encryptedByteRangeDownloadSize(gByterangeSample[0]), m_videoSegmentUri.getByteRange());
    EXPECT_EQ(9, m_videoTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * 30, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(encryptedByteRangeDownloadSize(gByterangeSample[1]), m_videoSegmentUri.getByteRange());

    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Encrypted), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    // Start back at the beginning of segment 4 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(gEmptyRange, m_videoSegmentUri.getByteRange());
}


TEST_F(HlsProtocolTest, ReverseTrickModeEnableDisablePositionTest) {

    const porting::string masterPlaylist = "#EXTM3U\n"
      "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
      "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
      "variant.m3u8\n";
    int  iframeSkipValue = 0;
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    uint32_t deliveryPtsInSec = 10;
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(30000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(30000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on reverse trick modes.
    trick_mode::TrickModeConfiguration tmc(-4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20680u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(376u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_EQ(4, m_videoTransfers);
    deliveryPtsInSec += 10;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());

    // there will be multiple downloads per segment now. One per IFrame.
    // Check the values while reversing through 3 segments (15 iframes)
    // 4.ts, 3.ts, 2.ts will be checked.
    int videoTransfers = m_videoTransfers;
    for(int i = 0 ; i < 3 ; ++i) {
        int x = 0;
        while (x < 5) {
            std::stringstream ss;
            ss << (4-i) << ".ts";
            EXPECT_EQ(Uri(ss.str().c_str()), m_videoSegmentUri.getUri().relativeUri);
            EXPECT_EQ(gByterangeSample[4-x].getLength(), m_videoSegmentUri.getByteRange().getLength());
            EXPECT_EQ(gByterangeSample[4-x].getOffset(), m_videoSegmentUri.getByteRange().getOffset());
            EXPECT_TRUE(deliverSegment(protocol, 90000 * ++deliveryPtsInSec, ABR_STREAM_VIDEO));
            finishSegment(protocol, ABR_STREAM_VIDEO);
            ++x;
            incrementLiveClock(10000);
            ingestNextChunk();
            EXPECT_EQ(++videoTransfers, m_videoTransfers);
        }
    }

    iframeSkipValue = protocol->getIframeSkipPositionWhileTrickPlay();
    EXPECT_EQ(1 , iframeSkipValue);

    // 1.ts should be ready here.
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20, m_videoTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000 * ++deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // Start back at the beginning of segment 3 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);

}

TEST_F(HlsProtocolTest, LiveReverseTrickMode) {

    const porting::string masterPlaylist = "#EXTM3U\n"
      "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
      "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
      "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    uint32_t deliveryPtsInSec = 10;

     // go to the live point to make tune type RETUNE_TO_LIVE_POINT
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(170000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    // do video download
    porting::string playlist =  livePlaylistOfLength(1, 20, PT_Segment, PE_Encrypted);
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("18.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("19.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("20.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Move on a segment duration in time. This should mean after enabling trick modes that we restart the download 1 segment in.
    DurationMs newTimePosition = 10000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on reverse trick modes.
    trick_mode::TrickModeConfiguration tmc(-4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    playlist = livePlaylistOfLength(1, 13, PT_IFrame, PE_Encrypted);
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("11.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20704u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(352u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_EQ(4, m_videoTransfers);

    // deliver segment
    deliveryPtsInSec += 10;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());

    // check we can fetch the distance from start during encrypted trickmodes
    EXPECT_EQ(98000, protocol->getDownloadPositionFromStart(VideoMemoryPool));

    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(15072u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(502128u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_TRUE(deliverSegment(protocol, 90000 * ++deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(10000);
    ingestNextChunk();
    EXPECT_EQ(6, m_videoTransfers);

    // Distance from start will have changed as we are in a different segment
    EXPECT_EQ(96000,protocol->getDownloadPositionFromStart(VideoMemoryPool));

    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(17328u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(334240u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_TRUE(deliverSegment(protocol, 90000 * ++deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(10000);
    ingestNextChunk();
    EXPECT_EQ(6, m_videoTransfers);

    // Distance from start will not have changed as it is not measured within the
    // segment, but only to the start of the segment
    EXPECT_EQ(96000,protocol->getDownloadPositionFromStart(VideoMemoryPool));

    // reload playlist
    playlist = livePlaylistOfLength(2, 20, PT_IFrame, PE_Encrypted);
    deliverPlaylist(protocol, playlist, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);

    // We should re-tune to the live point as this is reverse trick speed
    EXPECT_EQ(Uri("11.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, FastForwardAndRewindingTrickModeTest) {

    const porting::string masterPlaylist = "#EXTM3U\n"
            "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    uint32_t deliveryPtsInSec = 0;
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    deliveryPtsInSec += 10;
    incrementLiveClock(10000);
    ingestNextChunk();
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    deliveryPtsInSec += 10;
    incrementLiveClock(10000);
    ingestNextChunk();
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Increase the timestamp by 10. so that the ffw will start from 4.ts
    deliveryPtsInSec += 10;
    incrementLiveClock(10000);
    ingestNextChunk();
    DurationMs newTimePosition = deliveryPtsInSec * 1000 ;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    //Turn on fast forward trick mode.
    trick_mode::TrickModeConfiguration tmc_ffw(4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc_ffw, bounds);
    m_seenFirstSegment = false;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);

    // run and track the results during FFW
    int videoTransfers = m_videoTransfers;
    for(int i = 0 ; i < 3 ; ++i) {
        int x = 0;
        while (x < 5) {
            std::stringstream ss;
            ss << (4+i) << ".ts";
            EXPECT_EQ(Uri(ss.str().c_str()), m_videoSegmentUri.getUri().relativeUri);
            EXPECT_EQ(gByterangeSample[x].getLength(), m_videoSegmentUri.getByteRange().getLength());
            EXPECT_EQ(gByterangeSample[x].getOffset(), m_videoSegmentUri.getByteRange().getOffset());
            deliveryPtsInSec += 2;  // increase 2 seconds
            EXPECT_TRUE(deliverSegment(protocol, 90000 * deliveryPtsInSec, ABR_STREAM_VIDEO));
            EXPECT_TRUE(protocol->isAllExtMediaSynced());
            finishSegment(protocol, ABR_STREAM_VIDEO);
            if (i == 0 && x == 0) {
                protocol->stream(getCurrentTime());
            }
            incrementLiveClock(4 * 2000);
            ingestNextChunk();
            EXPECT_EQ(++videoTransfers, m_videoTransfers);
            ++x;
        }
    }

    trick_mode::TrickModeConfiguration tmc_rev(-4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc_rev, bounds);
    m_seenFirstSegment = false;

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20680u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(376u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_EQ(20, m_videoTransfers);
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    incrementLiveClock(4 * 2000);
    ingestNextChunk();

    videoTransfers = m_videoTransfers;
    for(int i = 0 ; i < 2 ; ++i) {
        int x = 0;
        while (x < 5) {
            std::stringstream ss;
            ss << (3-i) << ".ts";
            EXPECT_EQ(Uri(ss.str().c_str()), m_videoSegmentUri.getUri().relativeUri);
            EXPECT_EQ(gByterangeSample[4-x].getLength(), m_videoSegmentUri.getByteRange().getLength());
            EXPECT_EQ(gByterangeSample[4-x].getOffset(), m_videoSegmentUri.getByteRange().getOffset());
            EXPECT_TRUE(deliverSegment(protocol, 90000 * ++deliveryPtsInSec, ABR_STREAM_VIDEO));
            finishSegment(protocol, ABR_STREAM_VIDEO);
            incrementLiveClock( 4 * 1000);
            ingestNextChunk();
            ++x;
            EXPECT_EQ(++videoTransfers, m_videoTransfers);
        }
    }

    // 1.ts should be ready here.
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(31, m_videoTransfers);
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000 * deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    incrementLiveClock(4 * 2000);
    ingestNextChunk();

    newTimePosition = 20000;
    setCurrentPosition(newTimePosition, newTimePosition, 0);

    // Pause/Resume is the method used for disabling trick modes.  In this case this will just be changing the delivery mode.
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    // This should have triggered a local seek which will reset the playback speed.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), trick_mode::TrickModeConfiguration(), bounds);
    m_seenFirstSegment = false;
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    // Start back at the beginning of segment 3 of the normal playback playlist.
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);

}

TEST_F(HlsProtocolTest, ReverseTrickModeEdgeHandlingTest) {

    const porting::string masterPlaylist = "#EXTM3U\n"
            "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2500000,URI=\"iframeVariant.m3u8\"\n"
            "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
            "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    uint32_t deliveryPtsInSec = 10;
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    // do video download
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_Segment, PE_Clear), ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    //Turn on reverse trick modes.
    trick_mode::TrickModeConfiguration tmc(-4000, ABR_TRICK_MODE_TYPE_IFRAME);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_RELATIVE), tmc, bounds);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video and subtitles not synced, after seek
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("iframeVariant.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, vodPlaylistOfLength(20, PT_IFrame, PE_Clear), ABR_STREAM_VIDEO, false, 2000, customPrivateHeaders);


    // Process the first iframe of 2.ts
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20680u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(376u, m_videoSegmentUri.getByteRange().getOffset());
    EXPECT_EQ(3, m_videoTransfers);
    deliveryPtsInSec += 10;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime()); // increases m_videoTransfers
    EXPECT_EQ(4, m_videoTransfers);

    // Process the last iframe of 1.ts
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(15040u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(502148u, m_videoSegmentUri.getByteRange().getOffset());
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    EXPECT_EQ(5, m_videoTransfers);

    // Process the 4th iframe of 1.ts
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(17296u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(334264u, m_videoSegmentUri.getByteRange().getOffset());
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    EXPECT_EQ(6, m_videoTransfers);

    // Process the 3rd iframe of 1.ts
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(8272u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(199468u, m_videoSegmentUri.getByteRange().getOffset());
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    EXPECT_EQ(7, m_videoTransfers);

    // Process the 2nd iframe of 1.ts
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(21620u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(160176u, m_videoSegmentUri.getByteRange().getOffset());
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    EXPECT_EQ(8, m_videoTransfers);

    // Process the 1st iframe of 1.ts
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20680u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(376u, m_videoSegmentUri.getByteRange().getOffset());
    deliveryPtsInSec += 2;
    EXPECT_TRUE(deliverSegment(protocol, 90000*deliveryPtsInSec, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    protocol->stream(getCurrentTime());
    // No more to download, therefore m_videoTransfers didn't increase
    EXPECT_EQ(8, m_videoTransfers);
    // No next segment to download, therefore segment name and byte range stay same
    EXPECT_EQ(Uri("1.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(20680u, m_videoSegmentUri.getByteRange().getLength());
    EXPECT_EQ(376u, m_videoSegmentUri.getByteRange().getOffset());
}

TEST_F(HlsProtocolTest, testPositionFromStartOfPlaylistVOD) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXTINF:10,\n"
            "6.ts\n"
            "#EXTINF:10,\n"
            "7.ts\n"
            "#EXTINF:10,\n"
            "8.ts\n"
            "#EXTINF:10,\n"
            "9.ts\n"
            "#EXTINF:10,\n"
            "10.ts\n"
            "#EXTINF:10,\n"
            "11.ts\n"
            "#EXTINF:10,\n"
            "12.ts\n"
            "#EXTINF:10,\n"
            "13.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    DurationMs distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(10000, distance);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);


    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(20000, distance);

    // check that after seek the position from start still makes sense
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(60000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(60000, distance);

}

TEST_F(HlsProtocolTest, testPositionFromStartOfPlaylistLIVE) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    DurationMs distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 20000);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    ingestNextChunk();

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 30000);

    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 40000);

    EXPECT_TRUE(deliverSegment(protocol, 40 * Second, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    // And now for the important bit... Will we get the right values after a playlist reload?

    const porting::string mediaPlaylist2 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 50000);

    EXPECT_TRUE(deliverSegment(protocol, 50 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
}

TEST_F(HlsProtocolTest, testPositionFromStartOfPlaylistGROWING) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    DurationMs distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 20000);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(0, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    ingestNextChunk();

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 30000);

    EXPECT_TRUE(deliverSegment(protocol, 30 * Second, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 40000);

    EXPECT_TRUE(deliverSegment(protocol, 40 * Second, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    // And now for the important bit... Will we get the right values after a playlist reload?

    const porting::string mediaPlaylist2 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 50000);

    EXPECT_TRUE(deliverSegment(protocol, 50 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
}


TEST_F(HlsProtocolTest, testPositionWithDownloadCancellationBeforeAudioPTS) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXT-X-ENDLIST\n";

// do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    DurationMs distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 10000);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    // failed download before positioning completes leads to download being retried
    cancelSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_AUDIO);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    // no new downloads requested
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // not synced yet

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);

    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 20000);
}


TEST_F(HlsProtocolTest, testPositionWithDownloadCancellationAfterAudioPTS) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXT-X-ENDLIST\n";

// do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    DurationMs distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(distance, 10000);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced yet

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);

    finishSegment(protocol, ABR_STREAM_AUDIO);
    // when this download fails, missing chunk will be created
    // segment will not be retried
    cancelSegment(protocol, ABR_STREAM_VIDEO);

    ABR_POSITION_TYPE seekMode;
    ABR_SEEK_BOUNDARY_CLIPPING seekClipping;
    EXPECT_EQ(10000, protocol->getAttainedSeekPosition(seekMode, seekClipping));
    EXPECT_EQ(ABR_POSITION_START_POINT, seekMode);
    EXPECT_EQ(ABR_SEEK_NOT_CLIPPED, seekClipping);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);


    distance = protocol->getDownloadPositionFromStart(VideoMemoryPool);
    EXPECT_EQ(20000, distance);
}

TEST_F(HlsProtocolTest, RemoveEmulationPreventionTest_oneDataPortion) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 1;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 56;
    unsigned char data[dataLength] = { 0x61, // nal type 1
                                       0x00, 0x00, 0x03, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x03, 0x01, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }; // unencrypted block, 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);

    unsigned char expectedData[dataLength] = { 0x61, // nal type 1
                                       0x00, 0x00, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0x00, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00 }; // unencrypted block, 8 bytes. Padding has been added at the end.

    unsigned char buf[dataLength];
    protocol->removeEmulationPreventionByte(&nal, buf, dataLength);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(expectedData[i], nal._data[0]._data[i]);
    }
}

TEST_F(HlsProtocolTest, RemoveEmulationPreventionTest_twoDataPortions) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 2;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 56;
    unsigned char data[dataLength] = { 0x61, // nal type 1
                                       0x00, 0x00, 0x03, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x03, 0x01, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }; // unencrypted block, 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 16;
    unsigned char data2[dataLength2] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00,
                                         0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }; // unencrypted block, 8 bytes
    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);

    unsigned char expectedData[dataLength] = { 0x61, // nal type 1
                                               0x00, 0x00, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0x00, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF }; // unencrypted block, 8 bytes

    unsigned char expectedData2[dataLength2] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00,
                                                 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00 };


    unsigned char buf[dataLength + dataLength2];
    protocol->removeEmulationPreventionByte(&nal, buf, dataLength + dataLength2);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(expectedData[i], nal._data[0]._data[i]);
    }
    for (unsigned int i = 0; i < dataLength2; i++) {
        EXPECT_EQ(expectedData2[i], nal._data[1]._data[i]);
    }
}

TEST_F(HlsProtocolTest, RemoveEmulationPreventionTest_threeDataPortions_emulationOnBoundary) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 3;
    ENCRYPTED_PORTION portions[size];

    const unsigned int dataLength = 56;
    unsigned char data[dataLength] = { 0x61, // nal type 1
                                       0x00, 0x00, 0x03, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x03, 0x01, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00 }; // unencrypted block, 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 16;
    unsigned char data2[dataLength2] = { 0x03, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                         0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    const unsigned int dataLength3 = 16;
    unsigned char data3[dataLength3] = { 0xFF, 0x00, 0x00, 0x03, 0x01, 0xFF, 0xFF, 0xFF,
                                         0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
    portions[2]._data = data3;
    portions[2]._dataLength = dataLength3;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);

    unsigned char expectedData[dataLength] = { 0x61, // nal type 1
                                               0x00, 0x00, 0x02, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0x00, 0x00, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // unencrypted leader, 31 bytes
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                               0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                               0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x01, 0xFF }; // unencrypted block, 8 bytes

    unsigned char expectedData2[dataLength2] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00 };

    unsigned char expectedData3[dataLength3] = { 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00 }; // Padding of four zeros was added


    unsigned char buf[dataLength + dataLength2 + dataLength3];
    protocol->removeEmulationPreventionByte(&nal, buf, dataLength + dataLength2 + dataLength3);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(expectedData[i], nal._data[0]._data[i]);
    }

    for (unsigned int i = 0; i < dataLength2; i++) {
        EXPECT_EQ(expectedData2[i], nal._data[1]._data[i]);
    }

    for (unsigned int i = 0; i < dataLength3; i++) {
        EXPECT_EQ(expectedData3[i], nal._data[2]._data[i]);
    }
}

// One nal, one particle, one encrypted block
TEST_F(HlsProtocolTest, AssembleAndReplaceBufferTest_1Nal1Particle1EncryptedBlock){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 1;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 55;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // encrypted block, 16 bytes
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[encryptedBlockSize] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                                         0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

    unsigned char buffer[encryptedBlockSize];
    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize, protocol->assembleEncryptedBuffer(buffer, encryptedBlockSize, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(1U, encryptedPortions->size());
    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], encryptedPortions->at(0)._data[i]);
    }

    // Simulate decryption - change some bytes in the buffer
    buffer[3] = 0xAA;
    setVideoBuffer(protocol, buffer);

    PreprocessContext ppc(VideoMemoryPool);
    protocol->replaceBuffer(ppc);
    EXPECT_EQ(0U, encryptedPortions->size());

    unsigned char dataAfterDecryption[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                                      0xFF, 0xFF, 0xFF, 0xAA, 0xFF, 0xFF, 0xFF, 0xFF,
                                                      0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, // decrypted block, 16 bytes
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes


    porting::vector<ENCRYPTED_NAL>* encryptedNals = getEncryptedNals(protocol);
    EXPECT_EQ(1U, encryptedNals->size());

    EXPECT_EQ(dataLength, encryptedNals->front()._data->_dataLength);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(dataAfterDecryption[i], encryptedNals->front()._data->_data[i]);
    }
    setVideoBuffer(protocol, NULL);
}

// One nal, one particle, two encrypted blocks
TEST_F(HlsProtocolTest, AssembleAndReplaceBufferTest_1Nal1Particle2EncryptedBlocks){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 1;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 208;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted block, 16 bytes
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, 144 bytes
                                       0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                       0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // encrypted block, 16 bytes
                                       0x00 }; // unencrypted block, 1 byte
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[encryptedBlockSize * 2] = { 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB };

    unsigned char buffer[encryptedBlockSize * 2];
    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize * 2, protocol->assembleEncryptedBuffer(buffer, encryptedBlockSize * 2, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize * 2; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(2U, encryptedPortions->size());

    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);
    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(1)._dataLength);

    for (unsigned int i = 0; i < 2; i++) {
        for (unsigned int j = 0; j < encryptedBlockSize; j++) {
            EXPECT_EQ(expectedBuffer[encryptedBlockSize * i + j], encryptedPortions->at(i)._data[j]);
        }
    }

    // Simulate decryption - change some bytes in the buffer
    buffer[0] = 0xDD;
    buffer[5] = 0xEE;
    buffer[20] = 0xFF;
    setVideoBuffer(protocol, buffer);

    PreprocessContext ppc(VideoMemoryPool);
    protocol->replaceBuffer(ppc);
    EXPECT_EQ(0U, encryptedPortions->size());

    unsigned char dataAfterDecryption[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                                      0xDD, 0xAA, 0xAA, 0xAA, 0xAA, 0xEE, 0xAA, 0xAA,
                                                      0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // decrypted block, 16 bytes
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, 144 bytes
                                                      0xBB, 0xBB, 0xBB, 0xBB, 0xFF, 0xBB, 0xBB, 0xBB,
                                                      0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // decrypted block, 16 bytes
                                                      0x00 }; // unencrypted block, 1 byte

    porting::vector<ENCRYPTED_NAL>* encryptedNals = getEncryptedNals(protocol);
    EXPECT_EQ(1U, encryptedNals->size());

    EXPECT_EQ(dataLength, encryptedNals->front()._data->_dataLength);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(dataAfterDecryption[i], encryptedNals->front()._data->_data[i]);
    }
    setVideoBuffer(protocol, NULL);
}

// One nal, two particles, divided in the middle of unencrypted block
TEST_F(HlsProtocolTest, AssembleAndReplaceBufferTest_1Nal2Particles_breakOnUnencryptedBlock){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 2;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 208;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted_block, 16 bytes
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, 144 bytes
                                       0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                       0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // encrypted block, 16 bytes
                                       0x00 }; // unencrypted block, first byte
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 167;
    unsigned char data2[dataLength2] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, last 143 bytes
                                         0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,
                                         0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, // encrypted block, 16 bytes
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes
    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[encryptedBlockSize * 3] = { 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                                             0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,
                                                             0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC };

    unsigned char buffer[encryptedBlockSize * 3] = { 0x00 };

    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize * 3, protocol->assembleEncryptedBuffer(buffer, encryptedBlockSize * 3, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize * 3; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    //encryptedPortions encryptedPortions = getEncryptedPortions(protocol);
    EXPECT_EQ(3U, encryptedPortions->size());

    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);
    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(1)._dataLength);
    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(2)._dataLength);

    for (unsigned int i = 0; i < 3; i++) {
        for (unsigned int j = 0; j < encryptedBlockSize; j++) {
            EXPECT_EQ(expectedBuffer[encryptedBlockSize * i + j], encryptedPortions->at(i)._data[j]);
        }
    }

    // Simulate decryption - change some bytes in the buffer
    buffer[10] = 0xDD;
    buffer[25] = 0xEE;
    buffer[40] = 0xFF;
    setVideoBuffer(protocol, buffer);

    PreprocessContext ppc(VideoMemoryPool);
    protocol->replaceBuffer(ppc);
    //encryptedPortions = getEncryptedPortions(protocol);
    EXPECT_EQ(0U, encryptedPortions->size());

    unsigned char dataAfterDecryption[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                                      0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                      0xAA, 0xAA, 0xDD, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted_block, 16 bytes
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, 144 bytes
                                                      0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                                      0xBB, 0xEE, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // decrypted block, 16 bytes
                                                      0x00 }; // unencrypted block, first byte

    unsigned char dataAfterDecryption2[dataLength2] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, last 143 bytes
                                                        0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC,
                                                        0xFF, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, // dencrypted block, 16 bytes
                                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes

    porting::vector<ENCRYPTED_NAL>* encryptedNals = getEncryptedNals(protocol);
    EXPECT_EQ(1U, encryptedNals->size());
    EXPECT_EQ(2U, encryptedNals->front()._dataCount);

    EXPECT_EQ(dataLength, encryptedNals->front()._data[0]._dataLength);
    for (unsigned int i = 0; i < dataLength; i++) {
        EXPECT_EQ(dataAfterDecryption[i], encryptedNals->front()._data[0]._data[i]);
    }

    EXPECT_EQ(dataLength2, encryptedNals->front()._data[1]._dataLength);
    for (unsigned int i = 0; i < dataLength2; i++) {
        EXPECT_EQ(dataAfterDecryption2[i], encryptedNals->front()._data[1]._data[i]);
    }
    setVideoBuffer(protocol, NULL);
}

// One nal, two particles, divided in the middle of encrypted block
TEST_F(HlsProtocolTest, AssembleEncryptedBufferTest_1Nal2Particles_breakOnEncryptedBlock){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 2;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 199;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted block, 16 bytes
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted block, 144 bytes
                                       0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB }; // encrypted block, first 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 18;
    unsigned char data2[dataLength2] = { 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // encrypted block, last 8 bytes
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00 }; // unencrypted block, 10 bytes

    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[encryptedBlockSize * 2] = { 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
                                                             0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB };

    unsigned char buffer[encryptedBlockSize * 2] = { 0x00 };
    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize * 2, protocol->assembleEncryptedBuffer(buffer, encryptedBlockSize * 2, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize * 2; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(3U, encryptedPortions->size());

    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);
    EXPECT_EQ(8U, encryptedPortions->at(1)._dataLength);
    EXPECT_EQ(8U, encryptedPortions->at(2)._dataLength);

    unsigned int counter = 0;
    for (unsigned int i = 0; i < 3; i++) {
        for (unsigned int j = 0; j < encryptedPortions->at(i)._dataLength; j++) {
            EXPECT_EQ(expectedBuffer[counter], encryptedPortions->at(i)._data[j]);
            counter++;
        }
    }
}

// One nal with two particles, divided in the middle of leader
TEST_F(HlsProtocolTest, AssembleEncryptedBufferTest_1Nal2Particles_breakOnLeader){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 2;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 10;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00 }; // unencrypted leader, first 10 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 38;
    unsigned char data2[dataLength2] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, last 21 bytes
                                         0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                         0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted block, 16 bytes
                                         0x00 }; // unencrypted block

    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[encryptedBlockSize] = { 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA,
                                                         0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA };

    unsigned char buffer[encryptedBlockSize] = { 0x00 };
    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize, protocol->assembleEncryptedBuffer(buffer, encryptedBlockSize, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(1U, encryptedPortions->size());
    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);

    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], encryptedPortions->at(0)._data[i]);
    }
}

// One nal with three particles, no encrypted block
TEST_F(HlsProtocolTest, AssembleEncryptedBufferTest_1Nal3ParticlesNoEncryptedBlock){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 3;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 10;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00 }; // unencrypted leader, first 10 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    const unsigned int dataLength2 = 29;
    unsigned char data2[dataLength2] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, last 21 bytes
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, first 8 bytes

    portions[1]._data = data2;
    portions[1]._dataLength = dataLength2;

    const unsigned int dataLength3 = 8;
    unsigned char data3[dataLength3] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, last 8 bytes

    portions[2]._data = data3;
    portions[2]._dataLength = dataLength3;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    unsigned char expectedBuffer[dataLength + dataLength2 + dataLength3] = { 0xFF };

    unsigned char buffer[dataLength + dataLength2 + dataLength3] = { 0xFF };

    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(0U, protocol->assembleEncryptedBuffer(buffer, dataLength + dataLength2 + dataLength3, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(0U, encryptedPortions->size());
}

// Two nals with one particle and one encrypted block. Also checks that emulation prevention removal was successful.
TEST_F(HlsProtocolTest, AssembleEncryptedBufferTest_TwoNalsWithEmulationPrevention){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);

    const unsigned int size = 1;
    ENCRYPTED_PORTION portions[size];
    const unsigned int dataLength = 55;
    unsigned char data[dataLength] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                       0xAA, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0xAA,
                                       0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, // encrypted block, 16 bytes
                                       0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes
    portions[0]._data = data;
    portions[0]._dataLength = dataLength;

    ENCRYPTED_NAL nal;
    nal.populateNal(portions, size);
    addEncryptedNal(protocol, nal);

    const unsigned int size2 = 1;
    ENCRYPTED_PORTION portions2[size2];
    const unsigned int dataLength2 = 55;
    unsigned char data2[dataLength2] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // unencrypted leader, 31 bytes
                                         0xBB, 0x00, 0x00, 0x03, 0x01, 0x00, 0x00, 0x03,
                                         0x00, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, // encrypted block, 16 bytes
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 }; // unencrypted block, 8 bytes
    portions2[0]._data = data2;
    portions2[0]._dataLength = dataLength2;

    ENCRYPTED_NAL nal2;
    nal2.populateNal(portions2, size2);
    addEncryptedNal(protocol, nal2);

    unsigned char expectedBuffer[encryptedBlockSize] = { 0xAA, 0x00, 0x00, 0x00, 0x03, 0x00, 0xAA, 0xAA,
                                                         0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0x00 };

    unsigned char expectedBuffer2[encryptedBlockSize] = { 0xBB, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0xBB,
                                                          0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0x00, 0x00 };

    unsigned char buffer[56] = { 0x00 };

    encryptedPortions* encryptedPortions = getEncryptedPortionsVideo(protocol);
    EXPECT_EQ(encryptedBlockSize, protocol->assembleEncryptedBuffer(buffer, dataLength, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], buffer[i]);
    }

    EXPECT_EQ(1U, encryptedPortions->size());

    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);

    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer[i], encryptedPortions->at(0)._data[i]);
    }

    EXPECT_EQ(encryptedBlockSize, protocol->assembleEncryptedBuffer(buffer, dataLength2, encryptedPortions));
    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer2[i], buffer[i]);
    }

    EXPECT_EQ(1U, encryptedPortions->size());

    EXPECT_EQ(encryptedBlockSize, encryptedPortions->at(0)._dataLength);

    for (unsigned int i = 0; i < encryptedBlockSize; i++) {
        EXPECT_EQ(expectedBuffer2[i], encryptedPortions->at(0)._data[i]);
    }
}

TEST_F(HlsProtocolTest, ExtractEncryptedNalsTest){
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"French\",DEFAULT=NO,AUTOSELECT=YES,LANGUAGE=\"fra\",URI=\"fra/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    ABR_HTTP_TRANSFER_PIECE piece = {rawData, strlen(reinterpret_cast<char*>(rawData))};
    piece.dataByteCount = 51888;

    const unsigned short videoPid = 0x245;
    const unsigned short audioPid = 0x246;

    setDemuxPids(protocol, videoPid, audioPid);

    extractEncryptedNals(protocol, piece);
    porting::vector<ENCRYPTED_NAL>* extractedNals = getEncryptedNals(protocol);
    EXPECT_GT(extractedNals->size(), 0U);
}


TEST_F(HlsProtocolTest, testReviewBufferExpiryAtLivePoint) {
    /**
     * When we switch to paused mode, segment downloads stop once the delivery buffer is full and
     * notifications are sent once segments get near to or  fall off the playlist
     * DE2364 fixes a problem where at the live point, the segment expected next doesn't yet
     * appear in the playlist and expiry notifications were immediately sent
     * This test first reloads a playlist at the live point, when the segment wanted does not appear
     * Then the test loads a playlist where the segment has falled off of the playlist and review buffer
     * expiry notifications are sent.
     */
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    /**
     * Behaviour while paused depends on the capped buffer level
     * If we have not got enough buffered data then we will continue
     * downloading while paused, but this test expects segment downloads
     * to stop once paused and just fetch playlist updates
     */
    m_config.config._cappedBufferLevelMs = 8000;
    m_config.config._selection._transitionPoints._maxBufferMs = 8000;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:2\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:2,\n"
        "1.ts\n"
        "#EXTINF:2,\n"
        "2.ts\n"
        "#EXTINF:2,\n"
        "3.ts\n"
        "#EXTINF:2,\n"
        "4.ts\n"
        "#EXTINF:2,\n"
        "5.ts\n";

    // do video download

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_TRUE(protocol->isAllExtMediaSynced());

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 4 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 5 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);
    // at live point

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(m_seenReviewBufferExpiry);
    protocol->deliveryModeChanged(0, ABR_DELIVERY_MODE_PAUSED);
    // show same playlist again, should not trigger review buffer expiry at live point
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);
    EXPECT_FALSE(m_seenReviewBufferExpiry);

    EXPECT_EQ(3, m_videoDocumentTransfers);
    const porting::string mediaPlaylist2 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:2\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXTINF:2,\n"
        "5.ts\n"
        "#EXTINF:2,\n"
        "6.ts\n"
        "#EXTINF:2,\n"
        "7.ts\n"
        "#EXTINF:2,\n"
        "8.ts\n"
        "#EXTINF:2,\n"
        "9.ts\n";
    // Move playlist on, but still have target segment within playlist,
    // outside of live point guard region, should not trigger review buffer expiry at live point
    // behaviour would change with a different _reviewBufferExpirationNoticeMs value
    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);
    EXPECT_FALSE(m_seenReviewBufferExpiry);

    EXPECT_EQ(4, m_videoDocumentTransfers);
    const porting::string mediaPlaylist3 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:2\n"
        "#EXT-X-MEDIA-SEQUENCE:7\n"
        "#EXTINF:2,\n"
        "7.ts\n"
        "#EXTINF:2,\n"
        "8.ts\n"
        "#EXTINF:2,\n"
        "9.ts\n"
        "#EXTINF:2,\n"
        "10.ts\n"
        "#EXTINF:2,\n"
        "11.ts\n";
    // Move playlist on, target segment no longer present, triggers review buffer expiry
    deliverPlaylist(protocol, mediaPlaylist3, ABR_STREAM_VIDEO, true, 2000, customPrivateHeaders);
    EXPECT_TRUE(m_seenReviewBufferExpiry);
}

/**
* Positioning test with EXT-X-MAP tag defining initialization segments.
*/
TEST_F(HlsProtocolTest, testPositioningWithInitSegment) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:6\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-MAP:URI=\"11.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXT-X-MAP:URI=\"12.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXT-X-MAP:URI=\"13.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXT-X-ENDLIST\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("12.ts"), m_videoSegmentUri.getUri().relativeUri); // download init segment first
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri); // then download the segment
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced
    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri); // download init segment first
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri); // then download the segment
    EXPECT_EQ(4, m_videoTransfers);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri); // continue downloading segments
    EXPECT_EQ(5, m_videoTransfers);

}

/**
* Testing Vod streaming test with an unavailable init segment.
*/
TEST_F(HlsProtocolTest, testVodWithUnavailableInitSegment) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:6\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-MAP:URI=\"11.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXT-X-MAP:URI=\"12.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXT-X-MAP:URI=\"13.ts\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXT-X-ENDLIST\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("12.ts"), m_videoSegmentUri.getUri().relativeUri); // download init segment first
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri); // then download the segment
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced
    protocol->stream(getCurrentTime());
    EXPECT_TRUE(protocol->isStreaming());
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri);
    unavailableSegment(protocol, ABR_STREAM_VIDEO);  // make next init segment unavailable
    EXPECT_TRUE(m_goneToIdleState);

}

 /**
  * Test playlist with fMP4 segments and EXT-X-MAP tag.
  */
TEST_F(HlsProtocolTest, testPlaylistWithfMP4SegmentsAndExtMapTag) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:6\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-MAP:URI=\"10s1_init.mp4\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "10s1.m4s\n"
        "#EXT-X-MAP:URI=\"10s2_init.mp4\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "10s2.m4s\n"
        "#EXT-X-MAP:URI=\"10s3_init.mp4\",BYTERANGE=18800@0\n"
        "#EXTINF:10,\n"
        "10s3.m4s\n"
        "#EXTINF:10,\n"
        "10s4.m4s\n"
        "#EXT-X-ENDLIST\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("10s2_init.mp4"), m_videoSegmentUri.getUri().relativeUri); // download init segment first
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, getSegmentParserPayloadType(protocol, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("10s2.m4s"), m_videoSegmentUri.getUri().relativeUri); // then download the segment
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced
    EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, getSegmentParserPayloadType(protocol, ABR_STREAM_VIDEO));
    protocol->stream(getCurrentTime());
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("10s3_init.mp4"), m_videoSegmentUri.getUri().relativeUri); // download init segment first
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 3 * (2 * Second), ABR_STREAM_VIDEO));
    EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, getSegmentParserPayloadType(protocol, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("10s3.m4s"), m_videoSegmentUri.getUri().relativeUri); // then download the segment
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, getSegmentParserPayloadType(protocol, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("10s4.m4s"), m_videoSegmentUri.getUri().relativeUri); // continue downloading segments
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(ISO_BMFF_BOX_PAYLOAD, getSegmentParserPayloadType(protocol, ABR_STREAM_VIDEO));
}

TEST_F(HlsProtocolTest, testPlaylistWithProgramDateTimeTag) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:3\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:36\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:10,\n"
        "index_Layer_00036.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00037.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00038.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00039.ts\n"
        "#EXTINF:8,\n"
        "index_Layer_00040.ts\n"
        "#EXT-X-ENDLIST";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("index_Layer_00037.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_EQ(1390953960000ULL, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._programDateTime);
    EXPECT_EQ(10000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentDuration);
    EXPECT_EQ(3000000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._bitrate);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("index_Layer_00037.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // synced
    protocol->stream(getCurrentTime());
    EXPECT_EQ(Uri("index_Layer_00038.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(1390953970000ULL, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._programDateTime);
    EXPECT_EQ(10000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentDuration);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("index_Layer_00039.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    EXPECT_EQ(1390953980000ULL, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._programDateTime);
    EXPECT_EQ(10000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._segmentDuration);
    finishSegment(protocol, ABR_STREAM_VIDEO);
}

TEST_F(HlsProtocolTest, testResyncOnLive) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    // switch to higher bitrate
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 15 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    // at live point
    EXPECT_EQ(5000U, m_reloadTime);

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    // no video to download
    EXPECT_EQ(3, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    EXPECT_EQ(4, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    // at live point
    EXPECT_EQ(5, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);

    // delayed reload
    { SCOPED_TRACE("Reload 2"); checkDelayedReload(10000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);
    m_bandwidthPolicy.setObservedTransferRate(500000, 50, NULL);
    EXPECT_TRUE(deliverSegment(protocol, 25 * Second, ABR_STREAM_VIDEO));

    m_bandwidthPolicy.setObservedTransferRate(500000, 9950, NULL);
    incrementLiveClock(9950);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    ingestNextChunk();

    // drop to lower bitrate
    EXPECT_EQ(0U, m_reloadTime);
    EXPECT_EQ(6, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:6\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoTransfers);
    // will re-tune to the live point
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("9.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, m_protocolDeliveryMode);
}

TEST_F(HlsProtocolTest, testResyncWithMissingSegment) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    // switch to higher bitrate
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    incrementLiveClock(50);

    missingSegment(protocol, ABR_STREAM_VIDEO);
    // will retry
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    for (int i = 0; i < 2; ++i) {
        incrementLiveClock(500); //backoff actually used in client
        missingSegment(protocol, ABR_STREAM_VIDEO);
    }

    // give up, switch to lower bitrate
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);

    // no video to download
    EXPECT_EQ(5, m_videoTransfers);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(6, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    // Since we we have changed BR we will retry the same segment. We'll make this also 404, even though that's quite unlikely
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    // not part of US scope, but it's strange here we dont make a new BR decision...
    incrementLiveClock(100);
    missingSegment(protocol, ABR_STREAM_VIDEO);
    // This missing segment should not be delivered as we are in re-sync mode.
    // So there should be nothing deliverered.
    EXPECT_EQ(m_chunks.size(), 0U);

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(5000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    //now BR decision happens, goes back to upper BR as there is plenty of time
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
}

TEST_F(HlsProtocolTest, testLiveFallingOffTheLivePointAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:4\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we were tuned to live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testLiveFallingOffTheStartOfReviewBufferAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n"
        "#EXTINF:5,\n"
        "14.ts\n"
        "#EXTINF:5,\n"
        "15.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we were tuned to live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testLiveResyncAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n"
        "#EXTINF:5,\n"
        "14.ts\n"
        "#EXTINF:5,\n"
        "15.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we were tuned to live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testSeekFallingOffLivePointAndContinue) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

                                                  // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek before the live point
    protocol->position(getCurrentTime(), SeekPosition(-5000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    m_seenFirstSegment = false;
    ingestNextChunk();
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = true;
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:6\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek before live. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);

    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testSeekFallingOffStartOfReviewBufferAndRetuneToStartOfReviewBuffer) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek before the live point
    protocol->position(getCurrentTime(), SeekPosition(-5000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    m_seenFirstSegment = false;
    ingestNextChunk();
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = true;
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek before live. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_REVIEW_BUFFER_START, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testSeekResyncAndRetuneToStartOfReviewBuffer) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek before the live point
    protocol->position(getCurrentTime(), SeekPosition(-5000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    m_seenFirstSegment = false;
    ingestNextChunk();
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = true;
    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ingestNextChunk();
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek before live. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_REVIEW_BUFFER_START, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));
}

TEST_F(HlsProtocolTest, testSeekFallingOffLivePointAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

                                                  // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek after the live point
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = false;
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:4\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek after live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testSeekFallingOffStartOfReviewBufferAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek after the live point
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = false;
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n"
        "#EXTINF:5,\n"
        "14.ts\n"
        "#EXTINF:5,\n"
        "15.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek after live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testSeekResyncAndRetuneToLivePoint) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

                                                  // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // seek after the live point
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds, true);

    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);

    m_seenFirstSegment = false;
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();
    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    { SCOPED_TRACE(""); checkDelayedReload(5000U); }

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n"
        "#EXTINF:5,\n"
        "14.ts\n"
        "#EXTINF:5,\n"
        "15.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we seek after live. We should re-tune to the live point
    EXPECT_EQ(retuneType, RETUNE_TO_LIVE_POINT);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("13.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));
}

TEST_F(HlsProtocolTest, testPauseFallingOffLivePointAndContinue) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

                                                  // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // pause
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    finishSegment(protocol, ABR_STREAM_VIDEO);

    // resume
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:6\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we paused. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);

    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testPauseFallingOffStartOfReviewBufferAndRetuneToStartOfReviewBuffer) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // pause
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    finishSegment(protocol, ABR_STREAM_VIDEO);

    // resume
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we paused. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_REVIEW_BUFFER_START, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
}

TEST_F(HlsProtocolTest, testPauseResyncAndRetuneToStartOfReviewBuffer) {

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"  // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(5000000, 50, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    // pause
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_PAUSED);

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    finishSegment(protocol, ABR_STREAM_VIDEO);

    // resume
    protocol->deliveryModeChanged(getCurrentTime(), ABR_DELIVERY_MODE_DELIVERING);

    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);

    ingestNextChunk();
    incrementLiveClock();

    EXPECT_FALSE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // discontinuity detected
    finishSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:10\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    RetuneType retuneType = getRetuneType(protocol);
    // we paused. We should re-tune to the start of the review buffer
    EXPECT_EQ(retuneType, RETUNE_TO_START_OF_REVIEW_BUFFER);
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_REVIEW_BUFFER_START, seekPosition.getRelativePositionType());

    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    EXPECT_EQ(Uri("10.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("11.ts"), m_videoSegmentUri.getUri().relativeUri);

    // Now we the mode changes in order for the deliverer to raise streaming ready callback
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING, m_protocolDeliveryMode);
}

TEST_F(HlsProtocolTest, testPlaylistWithCustomHeaders) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders(new porting::vector<porting::pair<porting::string, porting::string> >);

    customPrivateHeaders->push_back(porting::make_pair(porting::string("Private-Header-1"), porting::string("Header-Value-1")));
    customPrivateHeaders->push_back(porting::make_pair(porting::string("Private-Header-2"), porting::string("Header-Value-2")));

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-VERSION:3\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:36\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:10,\n"
        "index_Layer_00036.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00037.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00038.ts\n"
        "#EXTINF:10,\n"
        "index_Layer_00039.ts\n"
        "#EXTINF:8,\n"
        "index_Layer_00040.ts\n"
        "#EXT-X-ENDLIST";

    // do video download to trigger the header chunks to be created
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    unsigned int ctr = 0U;

    EXPECT_EQ(2U, getTotalIngestedCount());
    while(!m_chunks.empty()) {
        EXPECT_TRUE(m_chunks.front()->isSendInfoType());
        porting::shared_ptr<ChunkSendInfo>& infoChunk = reinterpret_cast<porting::shared_ptr<ChunkSendInfo>& >(m_chunks.front());
        EXPECT_TRUE(infoChunk->hasPrivateHeader());

        EXPECT_EQ((*customPrivateHeaders)[ctr].first, infoChunk->getPrivateHeader());
        EXPECT_EQ((*customPrivateHeaders)[ctr].second, infoChunk->getHeaderValue());

        m_chunks.pop_front();
        ctr++;
    }
}

// Seek to the point of video that doesn't have any subtitles.
// No subtitle segment should be picked up.
TEST_F(HlsProtocolTest, seekToThePointWithNoSubtitlesVod) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // seek to the point where there are no subtitles
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(50000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n"
        "#EXTINF:10,\n"
        "7.ts\n"
        "#EXT-X-ENDLIST\n";

    const porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1.vtt\n"
        "#EXTINF:20,\n"
        "2.vtt\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //video and audio playlists are the same
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("6.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_audioTransfers);
   EXPECT_EQ(Uri(""), m_subtitleSegmentUri.getUri().relativeUri); // at this position there is no subtitle segment
   EXPECT_EQ(0, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO)); // position finishes at this point
   EXPECT_TRUE(protocol->isAllExtMediaSynced()); // because video, audio synced and subtitles slot disabled
   finishSegment(protocol, ABR_STREAM_AUDIO);
   protocol->stream(getCurrentTime());

   EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_EQ(Uri("7.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_audioTransfers);
   EXPECT_EQ(Uri(""), m_subtitleSegmentUri.getUri().relativeUri); // still no subtitle segment available
   EXPECT_EQ(0, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
   finishSegment(protocol, ABR_STREAM_AUDIO);

   ASSERT_EQ(5U, getTotalIngestedCount());
   ingestNextChunk();

   EXPECT_TRUE(m_seenEndOfAssetDownload);
}

// Seek to the point of video that doesn't have any audio.
// No subtitle segment should be picked up.
TEST_F(HlsProtocolTest, seekToThePointWithNoAudioVod) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english audio will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // seek to the point where there is no audio
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(50000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n"
        "#EXTINF:10,\n"
        "7.ts\n"
        "#EXT-X-ENDLIST\n";

    const porting::string audioPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1000.ts\n"
        "#EXTINF:20,\n"
        "2000.ts\n"
        "#EXT-X-ENDLIST\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
   //do audio download
   deliverPlaylist(protocol, audioPlaylist, ABR_STREAM_AUDIO, false, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri(""), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(0, m_audioTransfers); // at this point there is no audio

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO)); // position finishes at this point
   EXPECT_TRUE(protocol->isAllExtMediaSynced()); // because video, audio synced and subtitles slot disabled
   finishSegment(protocol, ABR_STREAM_VIDEO);
   protocol->stream(getCurrentTime());

   EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(2, m_videoTransfers);
   EXPECT_EQ(Uri(""), m_audioSegmentUri.getUri().relativeUri); // still no audio available
   EXPECT_EQ(0, m_audioTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);

   ASSERT_EQ(3U, getTotalIngestedCount());
   ingestNextChunk();

   EXPECT_TRUE(m_seenEndOfAssetDownload);
}

TEST_F(HlsProtocolTest, seekToThePointWithNoSubtitlesLive) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-MEDIA:TYPE=SUBTITLES,GROUP-ID=\"subs\",NAME=\"English\",DEFAULT=NO,AUTOSELECT=NO,FORCED=NO,LANGUAGE=\"eng\",URI=\"subtitles/eng/s.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\",SUBTITLES=\"subs\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english subtitles will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // seek to the point where there are no subtitles
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(50000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(1, m_subtitleDocumentTransfers);
    EXPECT_EQ(Uri("subtitles/eng/s.m3u8"), m_subtitleDocumentUri.relativeUri);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n"
        "#EXTINF:10,\n"
        "7.ts\n";

    const porting::string subtitlePlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1.vtt\n"
        "#EXTINF:20,\n"
        "2.vtt\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
   //video and audio playlists are the same
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
   //do subtitle download
   deliverPlaylist(protocol, subtitlePlaylist, ABR_STREAM_SUBTITLE, true, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri("5.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_audioTransfers);
   EXPECT_EQ(Uri(""), m_subtitleSegmentUri.getUri().relativeUri); // at this position there is no subtitle segment
   EXPECT_EQ(0, m_subtitleTransfers);

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_AUDIO)); // position finishes at this point
   EXPECT_FALSE(protocol->isAllExtMediaSynced()); // in live they won't be synced
   // next action is NEXT_ACTION_PLAYLIST_RELOAD

    const porting::string subtitlePlaylistReload =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1.vtt\n"
        "#EXTINF:20,\n"
        "2.vtt\n"
        "#EXTINF:20,\n"
        "3.vtt\n"
        "#EXTINF:20,\n"
        "4.vtt\n";

   deliverPlaylist(protocol, subtitlePlaylistReload, ABR_STREAM_SUBTITLE, true, 10000, customPrivateHeaders);
   EXPECT_EQ(Uri("3.vtt"), m_subtitleSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_subtitleTransfers);
}

// Seek to the point of video that doesn't have any audio.
// No subtitle segment should be picked up.
TEST_F(HlsProtocolTest, seekToThePointWithNoAudioLive) {
   const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "variant.m3u8\n";
    m_targetLanguage = "eng";   // this should mean english audio will also be enabled.
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // seek to the point where there is no audio
    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(50000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);

    const porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:10\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:10,\n"
        "1.ts\n"
        "#EXTINF:10,\n"
        "2.ts\n"
        "#EXTINF:10,\n"
        "3.ts\n"
        "#EXTINF:10,\n"
        "4.ts\n"
        "#EXTINF:10,\n"
        "5.ts\n"
        "#EXTINF:10,\n"
        "6.ts\n"
        "#EXTINF:10,\n"
        "7.ts\n";

    const porting::string audioPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1000.ts\n"
        "#EXTINF:20,\n"
        "2000.ts\n";

   //do video download
   deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 10000, customPrivateHeaders);
   //do audio download
   deliverPlaylist(protocol, audioPlaylist, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);

   EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_videoTransfers);
   EXPECT_EQ(Uri(""), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(0, m_audioTransfers); // at this point there is no audio

   EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO));
   finishSegment(protocol, ABR_STREAM_VIDEO);
   EXPECT_FALSE(protocol->isAllExtMediaSynced()); // in live they won't be synced
   // next action is NEXT_ACTION_PLAYLIST_RELOAD

    const porting::string audioPlaylistReload =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:20\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:20,\n"
        "1000.ts\n"
        "#EXTINF:20,\n"
        "2000.ts\n"
        "#EXTINF:20,\n"
        "3000.ts\n"
        "#EXTINF:20,\n"
        "4000.ts\n";

   deliverPlaylist(protocol, audioPlaylistReload, ABR_STREAM_AUDIO, true, 10000, customPrivateHeaders);
   EXPECT_EQ(Uri("3000.ts"), m_audioSegmentUri.getUri().relativeUri);
   EXPECT_EQ(1, m_audioTransfers);
}

// US29565 - start at the first bitrate in the playlist, even if it is not the lowest.
TEST_F(HlsProtocolTest_startFromFirst, startFromFirstBitrateInPlaylist) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1, BANDWIDTH=512000\n"
        "512/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1, BANDWIDTH=128000\n"
        "128/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1, BANDWIDTH=256000\n"
        "256/test.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    // Check what we were passed in refreshSubchannels callback
    ASSERT_EQ(3u, m_refreshSubchannelsResult.size());
    EXPECT_EQ(512u, m_refreshSubchannelsResult[0]._bitrate);
    EXPECT_EQ(128u, m_refreshSubchannelsResult[1]._bitrate);
    EXPECT_EQ(256u, m_refreshSubchannelsResult[2]._bitrate);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(10000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("512/test.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    const porting::string mediaPlaylist =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1.ts\n"
            "#EXTINF:10,\n"
            "2.ts\n"
            "#EXTINF:10,\n"
            "3.ts\n"
            "#EXTINF:10,\n"
            "4.ts\n"
            "#EXTINF:10,\n"
            "5.ts\n"
            "#EXT-X-ENDLIST\n";

    // do video download
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);

    EXPECT_EQ(Uri("http://unittest/512/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_TRUE(deliverSegment(protocol, 1, ABR_STREAM_VIDEO)); // position finishes at this point
    EXPECT_TRUE(protocol->isAllExtMediaSynced());
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(1, m_videoTransfers);

    protocol->stream(getCurrentTime());

    EXPECT_EQ(Uri("http://unittest/512/3.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    // do a seek so we can go back into Pre flight mode.
    protocol->position(getCurrentTime(), SeekPosition(20000, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    //Deleting the below line as cannot be called in preflight.
    //EXPECT_FALSE(shouldTimeoutEarlyToAvoidStarvation(0, 5000, 5000, 100)); // DE6731

}

/**
 * US29565 - Start from the first representation in the playlist, even if it is not the lowest.
 * Start from the first representation, move up to the top representation, then seek.
 * afterChangeTuneTime is not set and behaviourWithoutObservedThroughput is 0, so we go back to the first representation.
 */
TEST_F(HlsProtocolTest_startFromFirst, afterChangeTuneTimeNotSet_returnToFirstRepresentationAfterSeek) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
        "2000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "1000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000/test.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("2000/test.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("http://unittest/2000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(20000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(20000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("3000/test.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("http://unittest/3000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(20000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // _afterChangeTuneTimeMs is not set. We chose the value from behaviourWithoutObservedThroughput,
    // which is ABR_CHOOSE_FIRST_BITRATE, so we go to bitrate 2000.
    EXPECT_EQ(Uri("http://unittest/2000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
}


/**
 * US29565 - Start from the first representation in the playlist, even if it is not the lowest.
 * Start from the first representation, move up to the top representation, then seek.
 * We have afterChangeTuneTime of 2000. We do not go back to the first representation.
 */
TEST_F(HlsProtocolTest_startFromFirstWithTuneTime, afterChangeTuneTimeSet_dontReturnToFirstRepresentationAfterSeek) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=2000000,RESOLUTION=1280x720\n"
        "2000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "1000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000/test.m3u8\n";

    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("2000/test.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_EQ(0, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleDocumentTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("http://unittest/2000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    m_bandwidthPolicy.setObservedTransferRate(20000000, 50, NULL);
    incrementLiveClock(950);
    m_bandwidthPolicy.setObservedTransferRate(20000000, 950, NULL);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();

    EXPECT_EQ(2, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("3000/test.m3u8"), m_videoDocumentUri.relativeUri);
    incrementLiveClock(100);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("http://unittest/3000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(20000000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();

    protocol->cancel(m_dummyCtx);
    m_bandwidthPolicy.setChannelChangeTime();
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);


    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // _afterChangeTuneTimeMs is 2000 and we have observed bitrate. We stay on the same bitrate.
    EXPECT_EQ(Uri("http://unittest/3000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
}

TEST_F(HlsProtocolTest_startFromFirst, chooseFirstBitrate_recoverAfterTimeout) {
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    UtcTimeBounds bounds;
    m_selectAllSubchannels = true;

    // Initialise and tune
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=5000000,RESOLUTION=1280x720\n"
        "5000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "1000/test.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000/test.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);

    // Deliver media playlist
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("5000/test.m3u8"), m_videoDocumentUri.relativeUri);
    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // First segment, first try - early timeout
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/5000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, -1, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2500000, 50, NULL);
    incrementLiveClock(5000);
    m_bandwidthPolicy.setObservedTransferRate(2500000, 5000, NULL);
    EXPECT_TRUE(shouldTimeoutEarlyToAvoidStarvation(1000,5000,5000,100));
    cancelSegment(protocol, ABR_STREAM_VIDEO);

    EXPECT_EQ(2, m_videoDocumentTransfers);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // First segment, second try on the lowest bitrate - early timeout
    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/2.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_TRUE(deliverSegment(protocol, -1, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2500000, 50, NULL);
    incrementLiveClock(5000);
    m_bandwidthPolicy.setObservedTransferRate(2500000, 5000, NULL);
    // We will no longer time out in live on the lowest representation
    EXPECT_FALSE(shouldTimeoutEarlyToAvoidStarvation(5000,5000,5000,100));
    cancelSegment(protocol, ABR_STREAM_VIDEO);

    // New playlist
    EXPECT_EQ(3, m_videoDocumentTransfers);
    porting::string mediaPlaylist2 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n";
    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // Reposition
    protocol->cancel(m_dummyCtx);
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_FALSE(shouldTimeoutEarlyToAvoidStarvation(0, 5000, 5000, 100)); // DE6731
    EXPECT_EQ(4, m_videoDocumentTransfers);
    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    // Second segment - success
    EXPECT_EQ(3, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    protocol->stream(getCurrentTime());
    incrementLiveClock(2000);
    finishSegment(protocol, ABR_STREAM_VIDEO);

    // Positioning. This will cause transfer to CHANNEL_CHANGE_1ST_CHUNK (needed for defect scenario)
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_FALSE(shouldTimeoutEarlyToAvoidStarvation(0, 5000, 5000, 100)); // DE6731
    EXPECT_EQ(5, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("1000/test.m3u8"), m_videoDocumentUri.relativeUri);
    deliverPlaylist(protocol, mediaPlaylist2, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    ingestNextChunk();
    incrementLiveClock(100);

    // Second segment, second try - timeout
    EXPECT_EQ(5, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, -1, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2500000, 950, NULL);
    incrementLiveClock(950);
    cancelSegment(protocol, ABR_STREAM_VIDEO); // Timeout

    // Second segment, third try - timeout
    EXPECT_EQ(6, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, -1, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2500000, 950, NULL);
    incrementLiveClock(950);
    cancelSegment(protocol, ABR_STREAM_VIDEO); // Timeout

    ingestNextChunk();
    incrementLiveClock(100);

    // Second segment, fourth try - success
    EXPECT_EQ(7, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/3.ts"), m_videoSegmentUri.getUri().absoluteUri);
    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, -1, ABR_STREAM_VIDEO));
    m_bandwidthPolicy.setObservedTransferRate(2500000, 950, NULL);
    incrementLiveClock(950);
    finishSegment(protocol, ABR_STREAM_VIDEO); // Success

    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_FALSE(shouldTimeoutEarlyToAvoidStarvation(0, 5000, 5000, 100)); // DE6731
    EXPECT_EQ(6, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("1000/test.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist3 =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:3\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n";
    deliverPlaylist(protocol, mediaPlaylist3, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);

    ingestNextChunk();
    incrementLiveClock(500);

    // Move on to the next segment
    EXPECT_EQ(8, m_videoTransfers);
    EXPECT_EQ(Uri("http://unittest/1000/4.ts"), m_videoSegmentUri.getUri().absoluteUri);
}

TEST_F(HlsProtocolTest, reloadNonNRTPlaylistWithEarlierProgramDateTime) {

    setRetryActionOnError(ABR_RETRY);

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:00Z\n" // last segment's time is earlier than previous last segment (00:06:05)
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);

    // 1st to 9th reloads
    for(size_t i = 0; i < 9; ++i) {
        deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
        EXPECT_EQ(static_cast<int>(i + 4), m_videoDocumentTransfers);
        EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
        EXPECT_EQ(i + 1, getReloadRetryCountForNonNRT(protocol, ABR_STREAM_VIDEO));
    }

    // 10th reload
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    EXPECT_EQ(10U, getReloadRetryCountForNonNRT(protocol, ABR_STREAM_VIDEO));

}

TEST_F(HlsProtocolTest, reloadNonNRTPlaylistWithEarlierProgramDateTimeWhileInResync) {

    setRetryActionOnError(ABR_RETRY);

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // Resynchronise
    const AbsoluteTimeValue now = getCurrentTime();
    protocol->deliveryModeChanged(now, ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC);
    EXPECT_EQ(ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC, getActiveDeliveryMode(protocol));

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:00Z\n" // last segment's time is earlier than previous last segment (00:06:05)
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);

    // 1st to 9th reloads
    for(size_t i = 0; i < 9; ++i) {
        deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
        EXPECT_EQ(static_cast<int>(i + 4), m_videoDocumentTransfers);
        EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
        EXPECT_EQ(i + 1, getReloadRetryCountForNonNRT(protocol, ABR_STREAM_VIDEO));
    }

    // 10th reload
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    EXPECT_EQ(10U, getReloadRetryCountForNonNRT(protocol, ABR_STREAM_VIDEO));

    // If another playlist now comes in, we run the risk of trying to deliver a slot with a
    // NULL downloadable segment and crashing (seen on HIP live) - If this testcase doesn't
    // segfault then we have avoided that risk...
    protocol->documentTransferStarting(getCurrentTime(), ABR_STREAM_VIDEO);
    porting::vector<char> playlistDocument = fromString(mediaPlaylist);
    protocol->documentTransferComplete(getCurrentTime(), playlistDocument, ABR_STREAM_VIDEO, "", customPrivateHeaders);

}



TEST_F(HlsProtocolTest, reloadNRTPlaylistWithEarlierProgramDateTime) {

    m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;

    setRetryActionOnError(ABR_RETRY);

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_EQ(Uri("4.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:4\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:00Z\n" // last segment's time is earlier than previous last segment (00:06:05)
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));

    EXPECT_EQ(ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION, m_indexingRetrievalError);
    EXPECT_EQ(ABR_DOCUMENT_TYPE_MEDIA, m_indexingDownloadStatusInfo._documentType);
    EXPECT_EQ(ABR_STREAM_VIDEO, m_indexingDownloadStatusInfo._streamType);
    EXPECT_EQ(200, m_indexingDownloadStatusInfo._statusCode);
    EXPECT_EQ(0, m_indexingDownloadStatusInfo._httpClientResponse);
    EXPECT_EQ(0U, m_indexingDownloadStatusInfo._countOfRetriesSoFar);
    UtcTimeInstant PDT;
    EXPECT_EQ(static_cast<uint64_t>(PDT.fromString("2014-01-29T00:06:05Z")()), m_indexingDownloadStatusInfo._lastDownloadedSegmentPDT);
    EXPECT_EQ(static_cast<uint64_t>(PDT.fromString("2014-01-29T00:05:00Z")()), m_indexingDownloadStatusInfo._currentPlaylistPDTRangeStart);
    EXPECT_EQ(static_cast<uint64_t>(PDT.fromString("2014-01-29T00:05:20Z")()), m_indexingDownloadStatusInfo._currentPlaylistPDTRangeEnd);
    EXPECT_EQ(-1U, m_indexingDownloadStatusInfo._lastSequenceNumberStart);
    EXPECT_EQ(-1U, m_indexingDownloadStatusInfo._lastSequenceNumberEnd);
    EXPECT_EQ(-1U, m_indexingDownloadStatusInfo._currentSequenceNumberStart);

    incrementLiveClock(5000);

    // 1st to 10th reloads
    for(int i = 0; i < 10; ++i) {
        deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
        EXPECT_EQ(i + 4, m_videoDocumentTransfers);
        EXPECT_TRUE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    }

    EXPECT_FALSE(m_goneToIdleState);  // it doesn't go to idle state. Just continue to reload.

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:06:10Z\n" // valid timestamp for next segment
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n"
        "#EXTINF:5,\n"
        "9.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_FALSE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));

    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_FALSE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO)); // decided that 8.ts is a better match based on the time passed
}

TEST_F(HlsProtocolTest, reloadNRTPlaylistWithWrongSequenceNumber) {

    m_config.config._sessionType = ABR_SESSION_TYPE_NRTRECORDING;

    setRetryActionOnError(ABR_RETRY);

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_EQ(Uri("8.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    // delayed reload
    { SCOPED_TRACE("Reload 1"); checkDelayedReload(5000U); }

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"  // sequence before the previous sequence tag
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:06:10Z\n" // valid timestamp for next segment
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(3, m_videoDocumentTransfers);
    EXPECT_FALSE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));

    // check the callback
    EXPECT_EQ(ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION, m_indexingRetrievalError);
    EXPECT_EQ(ABR_DOCUMENT_TYPE_MEDIA, m_indexingDownloadStatusInfo._documentType);
    EXPECT_EQ(ABR_STREAM_VIDEO, m_indexingDownloadStatusInfo._streamType);
    EXPECT_EQ(200, m_indexingDownloadStatusInfo._statusCode);
    EXPECT_EQ(0, m_indexingDownloadStatusInfo._httpClientResponse);
    EXPECT_EQ(0U, m_indexingDownloadStatusInfo._countOfRetriesSoFar);
    EXPECT_EQ(UtcTimeInstant(), m_indexingDownloadStatusInfo._lastDownloadedSegmentPDT);
    EXPECT_EQ(UtcTimeInstant(), m_indexingDownloadStatusInfo._currentPlaylistPDTRangeStart);
    EXPECT_EQ(UtcTimeInstant(), m_indexingDownloadStatusInfo._currentPlaylistPDTRangeEnd);
    EXPECT_EQ(5U, m_indexingDownloadStatusInfo._lastSequenceNumberStart);
    EXPECT_EQ(8U, m_indexingDownloadStatusInfo._lastSequenceNumberEnd);
    EXPECT_EQ(1U, m_indexingDownloadStatusInfo._currentSequenceNumberStart);

    incrementLiveClock(5000);

    EXPECT_EQ(3, m_videoTransfers); // no download happened. Playlist is invalid!

    // let's set this to something else, so we can check it again later
    m_indexingRetrievalError = ABR_STATUS_NOT_A_PROBLEM;

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:2\n"  // again sequence before the previous sequence tag
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:06:10Z\n" // valid timestamp for next segment
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(4, m_videoDocumentTransfers);
    EXPECT_FALSE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));

    // check the callback
    EXPECT_EQ(ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION, m_indexingRetrievalError);

    // playlist has not progressed yet and has lost a segment at the end (HIP scenario) - target segment is 9
    // before the change for NRT, this would result in re-tune to the start of the review buffer. Now it results
    // in reload. If the last segment was 8.ts like the last valid playlist, then reload would happen anyway.
    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"  // valid sequence
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:06:10Z\n" // valid timestamp for next segment
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoDocumentTransfers);
    EXPECT_FALSE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));
    incrementLiveClock(5000);

    // playlist has progressed - target segment is 9
    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:9\n"  // valid sequence number
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:06:10Z\n" // valid timestamp for next segment
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_FALSE(lastPlaylistGoesBackwards(protocol, ABR_STREAM_VIDEO));

    EXPECT_EQ(Uri("9.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(4, m_videoTransfers);
    EXPECT_FALSE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO)); // found that 12.ts is better than 9.ts

}

TEST_F(HlsProtocolTest, testPositionAtTrickSpeed) {

    setRetryActionOnError(ABR_RETRY);

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-I-FRAME-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,URI=\"iframeVariant.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "variant.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(Uri("variant.m3u8"), m_videoDocumentUri.relativeUri);

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:5\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n"
        "#EXTINF:5,\n"
        "8.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("6.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_TRUE(deliverSegment(protocol, 0, ABR_STREAM_VIDEO));

    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(2, m_videoTransfers);

    EXPECT_EQ(Uri("7.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(1U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(3, m_videoTransfers);

    EXPECT_EQ(Uri("8.ts"), m_videoSegmentUri.getUri().relativeUri);
    ASSERT_EQ(2U, getTotalIngestedCount());
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    ASSERT_EQ(3U, getTotalIngestedCount());
    ingestNextChunk();

    setCurrentPosition(5000, 100, 0);
    setCurrentSegmentId(9);
    flush(protocol);

    LOG_MESSAGE("Simulating AbrTriggerStreamRefresh");
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(100, getDeliveryPositionForLastSeek(protocol).timeSinceFlush); // timeSinceFlush is not reset as there is no seek before
    EXPECT_EQ(100, getDeliveryPositionAtLastFlush(protocol).timeSinceFlush);

    setCurrentPosition(5000, 200, 0);
    flush(protocol);

    LOG_MESSAGE("Simulating AbrSeek");
    protocol->position(0, SeekPosition(5 * 6000, ABR_POSITION_REVIEW_BUFFER_START), abr::trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_EQ(100, getDeliveryPositionAtLastFlush(protocol).timeSinceFlush);

    flush(protocol);

    LOG_MESSAGE("Simulating AbrSetTrickSpeed");
    // m_currentVideoSegmentId in DeliveryQueue has been reset.
    // We'll take the last position before flush, which is 7.
    protocol->position(0, SeekPosition(0, ABR_POSITION_RELATIVE), abr::trick_mode::TrickModeConfiguration(-2000, ABR_TRICK_MODE_TYPE_IFRAME), bounds);
    EXPECT_EQ(100, getDeliveryPositionAtLastFlush(protocol).timeSinceFlush);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:9\n"
        "#EXT-X-PROGRAM-DATE-TIME:2014-01-29T00:05:50Z\n"
        "#EXTINF:5,\n"
        "9.ts\n"
        "#EXTINF:5,\n"
        "10.ts\n"
        "#EXTINF:5,\n"
        "11.ts\n"
        "#EXTINF:5,\n"
        "12.ts\n"
        "#EXTINF:5,\n"
        "13.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(5, m_videoDocumentTransfers);

    EXPECT_EQ(Uri("11.ts"), m_videoSegmentUri.getUri().relativeUri);
    ingestNextChunk();
    incrementLiveClock();
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO)); // now timeSinceFlush is being reset
    EXPECT_EQ(0, getDeliveryPositionAtLastFlush(protocol).timeSinceFlush);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(4, m_videoTransfers);

}
/**
  Testing if we can get back into sync after becoming out of sync:
  2.ts of both streams downloads
  3.ts of audio downloads, but network drops before video completes
  network outage returns when 4.ts is the first stream in playlist.
    - This is fine for aud as it's the next number
    - Video will see it's next download is not there
  This was previously resulting in a big sync gap, we need to handle it
*/

TEST_F(HlsProtocolTest, testCorrectResyncReviewBufferEdge) {
    m_selectAllSubchannels = true;

    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-MEDIA:TYPE=AUDIO,GROUP-ID=\"audio\",NAME=\"English\",DEFAULT=YES,AUTOSELECT=YES,LANGUAGE=\"eng\",URI=\"eng/a.m3u8\"\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720,AUDIO=\"audio\"\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360,AUDIO=\"audio\"\n"
        "low.m3u8\n";
    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", masterPlaylist);
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_VIDEO));
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    EXPECT_TRUE(documentTransfersChanged(ABR_STREAM_AUDIO));
    EXPECT_EQ(Uri("eng/a.m3u8"), m_audioDocumentUri.relativeUri);
    EXPECT_FALSE(documentTransfersChanged(ABR_STREAM_SUBTITLE));
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"    // were tuning to the live point
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts\n";

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(0, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("2.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_EQ(1, m_audioTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    incrementLiveClock(50);
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 5 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced
    incrementLiveClock(2000);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);


    EXPECT_EQ(2, m_videoTransfers);
    EXPECT_EQ(2, m_audioTransfers);
    EXPECT_EQ(1, m_videoDocumentTransfers);
    EXPECT_EQ(1, m_audioDocumentTransfers);
    EXPECT_EQ(0, m_subtitleTransfers);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("3.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_AUDIO));
    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));

    incrementLiveClock(2000);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    incrementLiveClock(2000);
    unavailableSegment(protocol, ABR_STREAM_VIDEO);

    incrementLiveClock(8000);
    unavailableSegment(protocol, ABR_STREAM_VIDEO);

    mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:4\n"
        "#EXTINF:5,\n"
        "4.ts\n"
        "#EXTINF:5,\n"
        "5.ts\n"
        "#EXTINF:5,\n"
        "6.ts\n"
        "#EXTINF:5,\n"
        "7.ts\n";


    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);


    // The desired segment not being available will trigger an ExSeekRequest back to live.
    EXPECT_EQ("ExSeekRequest", lastQueuedEvent->getName());
    SeekPosition seekPosition = static_cast<ExSeekRequest*>(lastQueuedEvent.get())->getPosition();
    EXPECT_EQ(ABR_POSITION_START_POINT, seekPosition.getRelativePositionType());
    protocol->position(getCurrentTime(), SeekPosition(0, seekPosition.getRelativePositionType()), trick_mode::TrickModeConfiguration(), bounds, true);
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_AUDIO, true, 5000, customPrivateHeaders);

    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // video synced
    EXPECT_EQ(Uri("5.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(Uri("5.ts"), m_audioSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_AUDIO));
    finishSegment(protocol, ABR_STREAM_VIDEO);
    finishSegment(protocol, ABR_STREAM_AUDIO);

    EXPECT_TRUE(protocol->isAllExtMediaSynced()); // video synced

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    EXPECT_EQ(4UL, m_chunks.size());

    // NOTHING of 3.ts should have been delivered for either stream, so check received chunks
    for (ChunkList::const_iterator chunkIter = m_chunks.begin(); chunkIter != m_chunks.end(); ++chunkIter) {
        EXPECT_FALSE("3.ts" == chunkIter->get()->getDownloadableSegment()->getRelativePath());
    }
}

TEST_F(HlsProtocolTest, internalCancellationfragmentSizeIssue) {
    const porting::string s = "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=1280x720\n"
        "1000.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "3000.m3u8\n";

    const porting::string mediaPlaylist1000 =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "1000/1.ts\n"
            "#EXTINF:10,\n"
            "1000/2.ts\n"
            "#EXTINF:10,\n"
            "1000/3.ts\n"
            "#EXTINF:10,\n"
            "1000/4.ts\n"
            "#EXTINF:10,\n"
            "1000/5.ts\n"
            "#EXT-X-ENDLIST\n";

    const porting::string mediaPlaylist3000 =
            "#EXTM3U\n"
            "#EXT-X-TARGETDURATION:10\n"
            "#EXT-X-MEDIA-SEQUENCE:1\n"
            "#EXTINF:10,\n"
            "3000/1.ts\n"
            "#EXTINF:10,\n"
            "3000/2.ts\n"
            "#EXTINF:10,\n"
            "3000/3.ts\n"
            "#EXTINF:10,\n"
            "3000/4.ts\n"
            "#EXTINF:10,\n"
            "3000/5.ts\n"
            "#EXT-X-ENDLIST\n";


    porting::auto_ptr<HlsProtocol> protocol = initialiseAndTune("http://unittest/master.m3u8", s);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    UtcTimeBounds bounds;
    protocol->position(getCurrentTime(), SeekPosition(0, ABR_POSITION_START_POINT), trick_mode::TrickModeConfiguration(), bounds);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    deliverPlaylist(protocol, mediaPlaylist1000, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("1000/1.ts"), m_videoSegmentUri.getUri().relativeUri);
    LOG_MESSAGE(m_videoSegmentUri.getUri().absoluteUri.toString());
    EXPECT_EQ(1, m_videoTransfers);
    EXPECT_FALSE(protocol->isAllExtMediaSynced()); // not synced yet

    EXPECT_TRUE(deliverSegment(protocol, 10 * Second, ABR_STREAM_VIDEO));
    finishSegment(protocol, ABR_STREAM_VIDEO); // should be waiting for subtitle download
    porting::string bitrate("Bitrate/3000000");
    updateCurrentPlaylist(protocol, bitrate);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());
    deliverPlaylist(protocol, mediaPlaylist3000, ABR_STREAM_VIDEO, false, 10000, customPrivateHeaders);
    EXPECT_EQ(Uri("3000/2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_TRUE(deliverSegment(protocol, 20 * Second, ABR_STREAM_VIDEO));
    cancelSegment(protocol, ABR_STREAM_VIDEO, true);
    EXPECT_EQ(Uri("1000/2.ts"), m_videoSegmentUri.getUri().relativeUri);
}

/*
* Populate the value of resolution as zero if resolution attribute not
* present in masterplaylist
*/
TEST_F(HlsProtocolTest, testPopulateChunkInfoResolutionAttribUnknown) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000\n"
        "low.m3u8";

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts";

    porting::auto_ptr<HlsProtocol> protocol = tuneAndDeliverPlaylist(masterPlaylist, mediaPlaylist);

    //for missing attribute populating resolution zero similar to dash protocol
    //Get resolution info
    EXPECT_EQ(1000000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._bitrate);
    EXPECT_EQ(0, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._horizontalRes);
    EXPECT_EQ(0, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._verticalRes);
}

TEST_F(HlsProtocolTest, testPopulateChunkInfoResolutionAttribKnown) {
    const porting::string masterPlaylist =
        "#EXTM3U\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=3000000,RESOLUTION=1280x720\n"
        "high.m3u8\n"
        "#EXT-X-STREAM-INF:PROGRAM-ID=1,BANDWIDTH=1000000,RESOLUTION=640x360\n"
        "low.m3u8";

    porting::string mediaPlaylist =
        "#EXTM3U\n"
        "#EXT-X-TARGETDURATION:5\n"
        "#EXT-X-MEDIA-SEQUENCE:1\n"
        "#EXTINF:5,\n"
        "1.ts\n"
        "#EXTINF:5,\n"
        "2.ts\n"        // this is the default start point for live
        "#EXTINF:5,\n"
        "3.ts\n"
        "#EXTINF:5,\n"
        "4.ts";

    porting::auto_ptr<HlsProtocol> protocol = tuneAndDeliverPlaylist(masterPlaylist, mediaPlaylist);

    // now we can stop positioning and start streaming
    protocol->stream(getCurrentTime());

    // set transfer rate to switch bitrate for upcomming downloads
    m_bandwidthPolicy.setObservedTransferRate(7000000, 0, NULL);
    // get resolution info for chunk 2.ts
    EXPECT_EQ(Uri("low.m3u8"), m_videoDocumentUri.relativeUri);
    finishSegment(protocol, ABR_STREAM_VIDEO);
    EXPECT_EQ(Uri("2.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(1000000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._bitrate);
    EXPECT_EQ(640, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._horizontalRes);
    EXPECT_EQ(360, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._verticalRes);

    // switched to higher bitrate
    EXPECT_EQ(Uri("high.m3u8"), m_videoDocumentUri.relativeUri);
    // get resolution info for chunk 3.ts
    porting::shared_ptr<porting::vector<porting::pair<porting::string, porting::string> > > customPrivateHeaders;
    deliverPlaylist(protocol, mediaPlaylist, ABR_STREAM_VIDEO, true, 5000, customPrivateHeaders);
    EXPECT_EQ(Uri("3.ts"), m_videoSegmentUri.getUri().relativeUri);
    EXPECT_EQ(3000000U, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._bitrate);
    EXPECT_EQ(1280, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._horizontalRes);
    EXPECT_EQ(720, getSegmentInfo(protocol, ABR_STREAM_VIDEO)._verticalRes);
}

} // namespace abr

#endif

