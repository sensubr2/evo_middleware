/*
 * Copyright (c) Synamedia. All rights reserved
 */
#ifndef COMPONENTTESTS_HLSV4_H
#define COMPONENTTESTS_HLSV4_H

#include "ComponentTests.h"
#include "ComponentTestProxies.h"

namespace abr {
    



class ComponentTestsHLSv4 : public ComponentTests {

protected:
    void doNormalPlusSubtitlePESCreateAndSetSource(ABR_POSITION_TYPE relativePoint = ABR_POSITION_START_POINT);
};

class ComponentTestsVodWebVTT : public ComponentTestsHLSv4 {
protected:
    virtual void SetUp(); // Will be called at every test initialisation
    void checkSomeSubtitlesSeen(int timeout = (30*1000));

    SubtitleCatcher * m_subtitleCatcher;
};

class ComponentTestsVodESAudio : public ComponentTestsHLSv4 {
protected:
    virtual void SetUp(); // Will be called at every test initialisation
    void checkAudioSeen(int AVSeenTimeout = (30 * 1000));

    PesCatcher * m_audioCatcher;
    selectFirstStreamCatcher * m_streamCatcher;
    StartOfChunkPtsTrack * m_ptsTrack;
};

class ComponentTestsVodSubtitlesAudio : public ComponentTestsHLSv4 {
protected:
    virtual void SetUp(); // Will be called at every test initialisation

    PesCatcher * m_audioCatcher;
    SubtitleCatcher * m_subtitleCatcher;
    selectFirstStreamCatcher * m_streamCatcher;
    StartOfChunkPtsTrack * m_ptsTrack;
};

class ComponentTestsAudioContentWithDiscontinuity : public ComponentTestsHLSv4 {
};

class ComponentTestsInAndOutOfBandAudio : public ComponentTestsHLSv4 {
protected:
    virtual void SetUp(); // Will be called at every test initialisation
    void checkAudioSeen(int AVSeenTimeout = (30 * 1000));

    PesCatcher * m_audioCatcher;
    selectFirstStreamCatcher * m_streamCatcher;
    StartOfChunkPtsTrack * m_ptsTrack;
};

} // namespace abr

#endif

