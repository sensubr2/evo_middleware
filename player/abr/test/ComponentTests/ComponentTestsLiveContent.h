/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMPONENTTESTS_LIVE_REDIRECTED_H
#define COMPONENTTESTS_LIVE_REDIRECTED_H

#include "ComponentTests.h"
#include "ComponentTestProxies.h"

namespace abr {

class ComponentTestsLiveContent : public ComponentTests {
protected:
    virtual void SetUp(); // Will be called at every test initialisation

    void createLiveManifest(int numSegments = 10);
    void firstChunkDownloadFailsSteps();
    void runPlaybackAndCheckPosition(int duration);

    ProxyTimer m_liveTimer;
    porting::shared_ptr<CallbackProxy> m_FilterChannel;
    porting::shared_ptr<CallbackProxy> m_downloadRecorder;

};

class ComponentTestsLiveM3u8 : public ComponentTests {
};

class ComponentTestsLiveM3u8MultipleAudio : public ComponentTestsLiveM3u8 {
protected:
    virtual void SetUp(); // Will be called at every test initialisation

    PesCatcher * m_audioCatcher;
    selectFirstStreamCatcher * m_streamCatcher;
    StartOfChunkPtsTrack * m_ptsTrack;
};

class ComponentTestsNRTM3u8 : public ComponentTests {
};

class ComponentTestsLiveM3U8AndDash : public ComponentTests {
};

} // namespace abr

#endif

