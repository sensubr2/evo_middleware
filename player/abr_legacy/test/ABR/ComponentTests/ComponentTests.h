/*
 * Copyright (c) 2013: Cisco Systems Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Systems Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with Cisco Systems Limited. Use of this material without an express
 * licence from Cisco Systems Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef COMPONENTTESTS_H
#define COMPONENTTESTS_H

// Needed before the include of Configs.h
#define NORMAL_HTTP_CONTENT                 0x0
#define SHORT_FILE_CONTENT                  0x1
#define LIVE_CONTENT                        0x2
#define SCRAMBLED_CONTENT                   0x4
#define MS_SMOOTH_STREAMING_CONTENT         0x8
#define MS_SMOOTH_STREAMING_LIVE_CONTENT   0x10
#define DASH_ISOBMFF_VOD_CONTENT           0x20
#define DOWNLOAD_CONTENT                   0x40
#define ONLY_FOR_HLS                       0x42
#define LIVE_M3U8                          0x80
#define LIVE_M3U8_REDIRECTED              0x100
#define LIVE_REDIRECTED                   0x200
#define VOD_DASH_REDIRECTED               0x400
#define NOT_EXISTING_MANIFEST             0x600
#define FOUR_INSTANCES                    0x800
#define VOD_WEBVTT                       0x1000
#define VOD_MULTI_AUDIO                  0x2000
#define VOD_SUBTITLES_MULTI_AUDIO        0x4000
#define LONG_BURST                       0x8000
#define ENCRYPT_FAKE_CONTENT            0x10000

#include "BandwidthPolicy.h"
#include "ABR.h"
#include "ABRBridgeBase.h"
#include "DeliveryClock.h"
#include "SystemCounter.h"
#include "Configs.h"
#include "Frameworks/CallbackChecker.h"
#include "Frameworks/CallbackProxySingleton.h"

#include "gtest/gtest.h"


namespace abr {
    // CallbackProxy types used in ComponentTests
    typedef CallbackProxy1<ABR_START_OF_CONTENT, ABR_SESSION> StartOfContentProxy;
    typedef CallbackProxy1<ABR_END_OF_CONTENT, ABR_SESSION> EndOfContentProxy;
    typedef CallbackProxy1<ABR_FLUSH_COMPLETE_NOTIFICATION, ABR_SESSION> FlushCompleteNotificationProxy;

    typedef CallbackProxy2<ABR_EXPOSE_STATS, ABR_SESSION, const ABR_FEEDBACK_DETAIL*> ExposeStatsProxy;
    typedef CallbackProxy2<ABR_STATUS_CATCHER, ABR_SESSION, const ABR_STATUS> StatusCatcherProxy;
    typedef CallbackProxy2<ABR_START_OF_ASSET_DOWNLOAD, ABR_SESSION, const ABR_ASSET_INFO *> StartOfAssetDownloadProxy;
    typedef CallbackProxy2<ABR_START_OF_CHUNK, ABR_SESSION, const ABR_CHUNK_INFO *const> StartOfChunkProxy;
    typedef CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> HandlePesProxy;
    typedef CallbackProxy2<ABR_RENDER_DATA, ABR_SESSION, const ABR_RENDER_TYPE> RenderDataProxy;

    typedef CallbackProxy3<ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION, ABR_SESSION, const ABR_DELIVERY_MODE, const ABR_DELIVERY_MODE> DeliveryModeChangeCompleteNotificationProxy;
    typedef CallbackProxy3<ABR_HANDLE_DATA, ABR_SESSION, const char* const, const unsigned long> HandleDataProxy;
    typedef CallbackProxy3<ABR_REFRESH_STREAMS, ABR_SESSION, ABR_STREAM_DETAIL *, const int> RefreshStreamsProxy;

    typedef CallbackProxy4<ABR_REFRESH_SUBCHANNELS, ABR_SESSION, ABR_SUBCHANNEL_DETAIL *, const int, const unsigned long> RefreshSubchannelsProxy;
    typedef CallbackProxy4<ABR_STREAMING_READY, ABR_SESSION, const ABR_CHUNK_INFO * const, const int, const int> StreamingReadyProxy;
    typedef CallbackProxy4<ABR_PERSIST_FULL_MANIFEST, ABR_SESSION, const char *, const int, const char *> PersistFullManifestProxy;
    typedef CallbackProxy4<ABR_HANDLE_DEMUX_READY, ABR_SESSION, const ABR_H264_NAL *const, const unsigned long, const ABR_AUDIO_SPECIFIC_CONFIG *const> HandleReadyProxy;

    typedef CallbackProxy6<ABR_PERSIST_FULL_SEGMENT, ABR_SESSION, const unsigned char *, const unsigned long, const ABR_CHUNK_INFO *, ABR_SEGMENT_INFO *, ABR_DOWNLOAD_PROGRESS *> PersistFullSegmentProxy;
    
    typedef CallbackProxy2<void (*)(ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY* ), ABR_SESSION, ABR_CIRCULAR_BUFFER_ENTRY*> FreeDownloadObjectProxy;
    typedef CallbackProxy2<ABR_REVIEW_BUFFER_EXPIRING, ABR_SESSION, const unsigned long> ReviewBufferExpiringProxy;
    typedef CallbackProxy2<ABR_HANDLE_PES, ABR_SESSION, const ABR_PES *const> HandleAllPESProxy;

class ComponentTests : public ::testing::TestWithParam<ConfigAndUri>,
                       public CallbackChecker {
public:
    ComponentTests();
    ~ComponentTests();

    void SetDefaultCallbacks();

    void addSetSourceCheckers();
    void addSetSourceExpectations();
    void addSetSourceExpectationsForNDSDownload();
    void addSetSourceExpectationsForSSDownload();
    void addPESSetSourceCheckers();
    void addPESSetSourceExpectations();
    void addSubtitlePESSetSourceCheckers();
    void addSubtitlePESSetSourceExpectations(bool pesDataIsSelected=true);
    void addDeliveryChangeCheckers();
    void addDeliveryChangeExpectations(const ABR_DELIVERY_MODE from, const ABR_DELIVERY_MODE to, int timeoutMs = 1000);
    void addStopSequenceCheckers();
    void addStopSequenceExpectations();
    void addDownloadCheckers();

    bool expectAbleToPlay(porting::string uriStr);

    void doCreateAndSetSourceInvalidManifest();

    void doNormalCreateAndSetSource();
    void doPESDeliveryCreateAndSetSource();
    void doNormalPlusSubtitlePESCreateAndSetSource();
    void doNormalStopAndDestroy();
    void doMSSSNormalStopAndDestroy();
    void doStandardMSSSStartup();

    ABR_CALLBACKS m_callbacks;

    // Callbacks that only take the ABR_SESSION as a parameter can't be proxied through templates because they all
    // look the same to the compiler, so we need to have an individual handler for each, to which we can add proxy
    // handlers.
    StartOfContentProxy m_startOfContentCatcher;
    EndOfContentProxy m_endOfContentCatcher;
    FlushCompleteNotificationProxy m_flushCompleteCatcher;

    ExposeStatsProxy m_statisticsCatcher;
    StatusCatcherProxy m_statusCatcher;
    StartOfAssetDownloadProxy m_startOfAssetCatcher;
    StartOfChunkProxy m_startOfChunkCatcher;
    HandlePesProxy m_handlePesCatcher;

    DeliveryModeChangeCompleteNotificationProxy m_deliveryModeChangeCatcher;
    HandleDataProxy m_handleDataCatcher;
    RefreshStreamsProxy m_refreshStreamsCatcher;

    RefreshSubchannelsProxy m_refreshSubChannelsCatcher;
    StreamingReadyProxy m_streamingReadyCatcher;

    // HTTP download proxies
    DownloadProxy m_contentDownloadCatcher;
    ContinueDownloadProxy m_contentContinueDownloadCatcher;
    FreeDownloadObjectProxy m_freeDownloadObjectCatcher;

    DownloadObjectProxy m_objectDownloadCatcher;

    AssetDetailChangeProxy m_assetDetailChangeCatcher;

#ifdef ABR_GET_RESPONSE_HEADER_SUPPORTED
    DownloadResponseHeaderProxy m_responseHeaderCatcher;
#endif

     // Download proxies
    PersistFullManifestProxy m_persistFullManifestCatcher;
    PersistFullSegmentProxy m_persistFullSegmentCatcher;
    
    // Smooth Streaming proxies
    RenderDataProxy m_renderDataCatcher;

    // Review Buffer Expiring proxies
    ReviewBufferExpiringProxy m_reviewBufferExpiringCatcher;

    // HandleReady proxy
    HandleReadyProxy m_handleReadyCatcher;

    // All PES proxy
    HandleAllPESProxy m_handleAllPESCatcher;

    Primitive<bool, false> m_SSPKPesBufferingDone;
    porting::list<ABR_PES> m_SSPKPesBuffer;

    Primitive<int> m_downloadCancelled;

protected:
    virtual void SetUp(); // Will be called at every test initialisation
    virtual void TearDown(); // Cleans up tests

    ABR_SESSION m_session;
    int m_setDefaultCallbacksCounter;
};

class ComponentTestsShortFileContent : public ComponentTests {
};

class ComponentTestsIsoBmffFileDelivery : public ComponentTests {
};

class ComponentTestsOnlyForHls : public ComponentTestsShortFileContent {
};

class ComponentTestsLiveContent : public ComponentTests {
};

class ComponentTestsLiveM3u8 : public ComponentTests {	
};

class ComponentTestsLiveRedirectedM3u8 : public ComponentTests {	
};

class ComponentTestsLiveRedirected : public ComponentTests {
};

class ComponentTestsVodDashRedirected : public ComponentTests {
};

class ComponentTestsScrambledContent : public ComponentTests {
};

class ComponentTestsMSSSContent : public ComponentTests {
};

class ComponentTestsMSSSLiveContent : public ComponentTests {
};

class ComponentTestsDownload : public ComponentTests {
};

class ComponentTestsFourInstances : public ComponentTests {
};

class ComponentTestsNotExistingManifest : public ComponentTests {
};

class ComponentTestsVodWebVTT : public ComponentTests {
};

class ComponentTestsVodESAudio : public ComponentTests {
};

class ComponentTestsVodSubtitlesAudio : public ComponentTests {
};

class ComponentTestsLongBurst : public ComponentTests {
};

class ComponentTestsEncryptFakeContent : public ComponentTests {
};

}

#endif

