/*****************************************************************************
*  Copyright (c) 2012  :  Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Media
*  File Name           :  EvoMediaPlayer.h
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef __EVOMEDIAPLAYER_H__
#define __EVOMEDIAPLAYER_H__

#include "EvoMediaGlue.h"

#include <QApplication>
#include <QDesktopWidget>
#include <QStringList>
#include <QUrl>
#include <QList>
#include <QPair>
#ifdef ENABLE_QT5
#include <QUrlQuery>
#endif /* ENABLE_QT5 */
#include "qtwebkitglue.h"

class EvoMediaPlayer : public MhapVideoTagPlayer {

    Q_OBJECT

public:

    EvoMediaPlayer();
    virtual ~EvoMediaPlayer();

    virtual void setVisible(bool visible);
    virtual void load(const QString& url);
    virtual void cancelLoad();
    virtual void prepareToPlay();
    virtual void play();
    virtual void pause();
    virtual void stop();
    virtual void seek(float position);
    virtual void setRate(float rate);
    virtual void setPreservesPitch(bool preserve);
    virtual void setVolume(float volume);
    virtual void setMuted(bool muted);
    virtual void setClosedCaptionsVisible(bool visible);
    virtual void setSize(const QSize &);
    virtual void setGraphicsConfiguration(const QRect & in, const QRect & out);
    virtual void prepareForRendering();
    virtual void setPrivateBrowsingMode(bool privatebrowsing);
    virtual void enterFullScreenVideo();
    virtual void exitFullScreenVideo();

    virtual bool supportsFullscreen();
    virtual bool supportsSave();
    virtual bool hasVideo() const;
    virtual bool hasAudio() const;
    virtual float duration() const;
    virtual float currentTime() const;
    virtual bool seeking() const;
    virtual float startTime();
    virtual bool paused() const;
    virtual bool supportsMuting();
    virtual bool hasClosedCaptions();
    virtual float maxTimeSeekable() const;
    virtual MhapTimeRange buffered() const;
    virtual unsigned int bytesLoaded() const;
    virtual bool canLoadPoster();
    virtual bool hasSingleSecurityOrigin();
    virtual float mediaTimeForTimeValue(float timeValue);
    virtual double maximumDurationToCacheMediaTime();
    virtual unsigned decodedFrameCount();
    virtual unsigned droppedFrameCount();
    virtual unsigned audioDecodedByteCount();
    virtual unsigned videoDecodedByteCount();
    virtual float getVolume();
    virtual NetworkState networkState() const;
    virtual ReadyState readyState() const;
    MovieLoadType movieLoadType() const;
    virtual QSize naturalSize() const;

    void handleVideoConfigChange(ULONG xConnection);
    void stopSession();

    void updateState(int, int);
    void updatePosition(int , int);
    void updateSpeed(int);
    void updateNetworkState(int);

    void handleStateChange(STATE_CHANGE_TRANSITION state, void* payload);

private:
    void handlePlayStateChange();

    void startSession();
    void pauseSession();
    void resumeSession();
    float updateDuration();
    QString sanitizeUrl();
    QString getCurrentDvbUrl();

    void setOutputVideoWindow(const QRect &rect);
    int getPlayerState(void *instance, int *plState) const;

    NetworkState mapNetworkState(int plState, int plError);
    ReadyState mapReadyState(int plState);


    bool m_isFullScreen;
    bool m_isSeeking;
    bool m_isPaused;
    bool m_isMain;
    bool m_isRepaintTriggered;
    bool m_isDvbUrl;

    QRect m_rect;
    QSize m_scrSize;
    QSize m_naturalSize;

    int  m_playerState;
    int  m_playerError;
    CONTEXT_ID m_contextId;
    MEDIAPLAYER_SESSION_HANDLE m_sessionId;
    NetworkState m_networkState;
    ReadyState m_readyState;

    QString m_url;
    unsigned int m_positionOffset;
    LONG m_position;
    LONG m_speed;
    float m_duration;
    unsigned int m_bytesLoaded;
};
#endif /* __EVOMEDIAPLAYER_H__ */
