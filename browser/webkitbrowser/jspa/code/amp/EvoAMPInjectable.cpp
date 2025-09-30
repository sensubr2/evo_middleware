/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  QT Browser
*  Task/Module Name    :  JSPA
*  File Name           :  EvoAMPInjectable.cpp
*  Author              :  Saravanan KR
*
*  Description         :  Injects the JSPA related scripts & objects to webframe
*
******************************************************************************/
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apievent.h"
#include "apicaprv.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "memcfg.h"
#include "states.h"
#include "context.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "wkcommon.h"
#include "wkdebug.h"
}

#include <QString>
#include <QtCore/QMetaType>

#include "EvoAMPInjectable.h"

#define WK_DBG(x) WK_JSPA_AMP_DBG(x)

// this variable is used to modify the default settings(NVRAM) for subtitle,
// default settings will be restored once source changes/instance is destroyed
static BOOLEAN f_subtitleOverideState = static_cast<BOOLEAN>(FALSE);
static void setOverrideStateToCoreConfig(BOOLEAN state);

EvoAMPInjectable::EvoAMPInjectable(const EvoAMPInjectable& ampInjectable)
    : EvoInjectable(ampInjectable)
{
}

EvoAMPInjectable::EvoAMPInjectable()
    : EvoInjectable(QStringList() << QLatin1String("/NDS_EXT/amp.js"))
    , m_main(0)
    , m_pip(0)
{

    WK_ENTRY_DBG();

    qRegisterMetaType<QObjectList>("QObjectList");

    m_jsObjList.append(QPair<QString, QObject*>(QLatin1String("__cisco_AMP__"), this));

    WK_DBG(("EvoAMPInjectable object created"));

    WK_EXIT_DBG();
}

EvoAMPPlayerBase::EvoAMPPlayerBase(QObject* playerBaseParent)
    : QObject(playerBaseParent)
    , m_activeTextTrack(-1)
    , m_activeAudioTrack(-1)
{
}

EvoAMPTextTrack::EvoAMPTextTrack(int id, const QString& kind, const QString& label,
    const QString& lang, QObject* textTrackParent)
    : QObject(textTrackParent)
    , m_id(id)
    , m_kind(kind)
    , m_label(label)
    , m_lang(lang)
{
}

EvoAMPAudioTrack::EvoAMPAudioTrack(int id, const QString& kind, const QString& label,
    const QString& lang, QObject* audioTrackParent)
    : QObject(audioTrackParent)
    , m_id(id)
    , m_kind(kind)
    , m_label(label)
    , m_lang(lang)
{
}

EvoAMPInjectable::~EvoAMPInjectable()
{
    WK_ENTRY_DBG();

    if (m_main)
        delete m_main;
    if (m_pip)
        delete m_pip;

    WK_EXIT_DBG();
}

EvoAMPPlayerBase::~EvoAMPPlayerBase()
{
    WK_ENTRY_DBG();

    clearTextTracks();
    clearAudioTracks();
    setActiveTrack(-1, TEXT_TRACK);
    setActiveTrack(-1, AUDIO_TRACK);
    // Sets subtitle display display state to Default setting(if overriden)
    ENGAPISystemGetSubtitleDisplayState(&f_subtitleOverideState);
    setOverrideStateToCoreConfig(f_subtitleOverideState);

    WK_EXIT_DBG();
}

EvoAMPTextTrack::~EvoAMPTextTrack()
{
}

EvoAMPAudioTrack::~EvoAMPAudioTrack()
{
}

// Method to get the main player instance
EvoAMPPlayerBase* EvoAMPInjectable::getMainPlayer()
{
    WK_ENTRY_DBG();

    // check if already present don't create new instatnce
    if (!m_main) {
        WK_DBG(("creating EvoAMPPlayerBase instatnce for main"));
        m_main = new EvoAMPPlayerBase(this);
        if (!m_main) {
            WK_ERROR_DBG(("Unable to allocate memory for main"));
        }
    }

    WK_EXIT_DBG();
    return m_main;
}

// Method to get the pip player instance
EvoAMPPlayerBase* EvoAMPInjectable::getPipPlayer()
{
    WK_ENTRY_DBG();

    // check if already present don't create new instatnce
    if (!m_pip) {
        WK_DBG(("creating EvoAMPPlayerBase instatnce for pip"));
        m_pip = new EvoAMPPlayerBase(this);
        if (!m_pip) {
            WK_ERROR_DBG(("Unable to allocate memory for pip"));
        }
    }

    WK_EXIT_DBG();
    return m_pip;
}

void EvoAMPPlayerBase::clearTextTracks(void)
{
    WK_ENTRY_DBG();

    if (!m_textTracks.empty()) {
        qDeleteAll(m_textTracks.begin(), m_textTracks.end());
        m_textTracks.clear();
    }

    WK_EXIT_DBG();
}

void EvoAMPPlayerBase::clearAudioTracks(void)
{
    WK_ENTRY_DBG();

    if (!m_audioTracks.empty()) {
        qDeleteAll(m_audioTracks.begin(), m_audioTracks.end());
        m_audioTracks.clear();
    }

    WK_EXIT_DBG();
}

QObjectList EvoAMPPlayerBase::getTextTracks()
{
    WK_ENTRY_DBG();

    clearTextTracks();
    updateTextTrackInfo();

    WK_EXIT_DBG();
    return m_textTracks;
}

QObjectList EvoAMPPlayerBase::getAudioTracks()
{
    WK_ENTRY_DBG();

    clearAudioTracks();
    updateAudioTrackInfo();

    WK_EXIT_DBG();
    return m_audioTracks;
}

void EvoAMPPlayerBase::addTextTrack(int index, const QString& kind, const QString& label,
    const QString& language)
{
    WK_ENTRY_DBG();

    EvoAMPTextTrack* textTrack = new EvoAMPTextTrack(index, kind, label, language, this);
    if (textTrack) {
        // append each text track object to QObjectList
        m_textTracks << textTrack;
    } else {
        WK_ERROR_DBG(("Unable to allocate memory for adding new text_track"));
    }

    WK_EXIT_DBG();
}

void EvoAMPPlayerBase::addAudioTrack(int index, const QString& kind, const QString& label,
    const QString& language)
{
    WK_ENTRY_DBG();

    EvoAMPAudioTrack* audioTrack = new EvoAMPAudioTrack(index, kind, label, language, this);

    if (audioTrack) {
        // append each audio track object to QObjectList
        m_audioTracks << audioTrack;
    } else {
        WK_ERROR_DBG(("Unable to allocate memory for adding new audio_track"));
    }

    WK_EXIT_DBG();
}

// This will be called when source get changed, we will reset text_tracks and
// audio_tracks, freshly get value from MW
void EvoAMPPlayerBase::sourceChanged()
{
    WK_ENTRY_DBG();

    clearAudioTracks();
    clearTextTracks();
    setActiveTrack(-1, TEXT_TRACK);
    setActiveTrack(-1, AUDIO_TRACK);
    // Sets subtitle display display state to Default setting(if overriden)
    ENGAPISystemGetSubtitleDisplayState(&f_subtitleOverideState);
    setOverrideStateToCoreConfig(f_subtitleOverideState);

    WK_EXIT_DBG();
}

void EvoAMPPlayerBase::updateTextTrackInfo()
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    ENGINE_SUBTITLE_PROPERTIES subProp;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    USHORT numTextTracks = -1;
    USHORT activeTrack = 0;
    USHORT textIndex = 0;

    WK_ENTRY_DBG();

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    status = ENGAPIContextGetPrimaryContextID(&contextId);

    if (status == OK) {
        status = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconn, &streamType);

    if (status == OK) {
        status = ENGAPIStreamGetSubtitleTrackCount(&numTextTracks, xconn);
        WK_DBG(("Number of text_tracks : [%d]", numTextTracks));

        if (status == OK) {
            ENGAPIStreamGetActiveSubtitleTrack(&activeTrack, xconn);
            WK_DBG(("Active text_track index : [%d]", activeTrack));

            for (textIndex = 0; textIndex < numTextTracks; textIndex++) {
                status = ENGAPIStreamGetSubtitleTrackProperties(textIndex, xconn, &subProp);

                if (status == OK) {
                    if (activeTrack == textIndex && f_subtitleOverideState == TRUE) {
                        // store the active text track in member variable
                        setActiveTrack(activeTrack, TEXT_TRACK);
                    }
                    QString subLang(QLatin1String(reinterpret_cast<const char*>
                        (subProp.iso_lang.lang)));
                    // truncate the language for 3 char acc to ISO639
                    subLang.truncate(3);
                    addTextTrack(textIndex, QLatin1String("subtitles"),
                    QLatin1String(""), subLang);
                }
            }
        } else {
            WK_ERROR_DBG(("ENGAPIStreamGetSubtitleTrackCount status : [%d]", status));
        }
    } else {
            WK_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx status : [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("ENGAPIContextGetPrimaryContextID status : [%d]", status));
    }
#else
    WK_ERROR_DBG(("FEATURE_ALL_SUBTITLING_SERVICES not enabled"));
#endif

    WK_EXIT_DBG();
}

void EvoAMPPlayerBase::updateAudioTrackInfo()
{
    XCONNECTION xconn = XCONNECTION_INVALID;
    STATUS status = ERROR;
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    ENGINE_AUDIO_DESC audio_desc;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    USHORT numAudioTracks = -1;
    USHORT audioIndex = 0;
    USHORT activeTrack = 0;

    WK_ENTRY_DBG();

    status = ENGAPIContextGetPrimaryContextID(&contextId);
    
    if (status == OK) {
        status = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconn, &streamType);

    if (status == OK) {
        status = ENGAPIStreamGetAudioTrackCount(&numAudioTracks, xconn);
        WK_DBG(("Number of audio_tracks : [%d]", numAudioTracks));

        if (status == OK) {
            ENGAPIStreamGetActiveAudioTrack(&activeTrack, xconn);
            WK_DBG(("Active audio_track index : [%d]", activeTrack));

            for (audioIndex = 0; audioIndex < numAudioTracks; audioIndex++) {
                status = ENGAPIStreamGetAudioTrackDesc(audioIndex, &audio_desc, xconn);

                if (status == OK) {
                    if (activeTrack == audioIndex) {
                        // store the active audio track in the member variable
                        setActiveTrack(activeTrack, AUDIO_TRACK);
                    }
                    QString audioLang(QLatin1String(reinterpret_cast<const char*>
                        (audio_desc.lang.lang)));
                    // truncate the language for 3 char acc to ISO639
                    audioLang.truncate(3);
                    addAudioTrack(audioIndex, QLatin1String(""), QLatin1String(""),
                        audioLang);
                }
            }
        } else {
            WK_ERROR_DBG(("ENGAPIStreamGetAudioTrackCount status : [%d]", status));
        }
    } else {
            WK_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx status : [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("ENGAPIContextGetPrimaryContextID status : [%d]", status));
    }

    WK_EXIT_DBG();
}

void EvoAMPPlayerBase::setActiveTrack(int index, TRACK_TYPE trackInfo)
{
    WK_ENTRY_DBG();

    if (trackInfo == TEXT_TRACK)
        m_activeTextTrack = index;
    else
        m_activeAudioTrack = index;

    WK_EXIT_DBG();
}

int EvoAMPPlayerBase::getActiveTrack(TRACK_TYPE trackInfo)
{
    int index;

    WK_ENTRY_DBG();

    if (trackInfo == TEXT_TRACK)
        index = m_activeTextTrack;
    else
        index = m_activeAudioTrack;

    WK_EXIT_DBG();

    return index;
}

void EvoAMPTextTrack::setMode(const QString& mode)
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    USHORT textTrackIndex = 0;
    bool isEnable = false;
    bool isValidMode = false;
    EvoAMPPlayerBase* playerBase = qobject_cast<EvoAMPPlayerBase*>(parent());

    WK_ENTRY_DBG();

#ifdef FEATURE_ALL_SUBTITLING_SERVICES

    if (mode.toLower() == QLatin1String("showing")) {
        isEnable = true;
        isValidMode = true;
    } else if (mode.toLower() == QLatin1String("disabled") || mode.toLower() == QLatin1String("hidden")) {
        isEnable = false;
        isValidMode = true;
    } else {
        // incase if the application sets mode wrongly, we will simply ignore
        isValidMode = false;
    }

    if (isEnable && isValidMode) {
        ENGAPIContextGetPrimaryContextID(&contextId);
        ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconn, &streamType);

        textTrackIndex = m_id;
        WK_DBG(("index of text_track to enable : [%d]", textTrackIndex));

        status = ENGAPIStreamSetActiveSubtitleTrack(textTrackIndex, xconn);
        WK_DBG(("ENGAPIStreamSetActiveSubtitleTrack status : [%d]", status));

        if (status == OK) {
            // set the mode of given track to active text track
            playerBase->setActiveTrack(textTrackIndex, TEXT_TRACK);
        }

        if (FALSE == f_subtitleOverideState && status == OK) {
            // override the default(NVRAM) setting for subtitle
            f_subtitleOverideState =  static_cast<BOOLEAN>(TRUE);
            setOverrideStateToCoreConfig(f_subtitleOverideState);
            WK_DBG(("text_track enabled for index [%d]", textTrackIndex));
        }
    } else if (!isEnable && isValidMode) {
        // FIXME: Currently disabling subtitle display on OSD, whenever application
        // sets the mode of active text_track "disabled/"hidden", In future need
        // to implement in MW for disabling the text_track for particular index
        WK_DBG(("Disabling subtitle display"));
        playerBase->setActiveTrack(-1, TEXT_TRACK);
        if (f_subtitleOverideState == TRUE) {
            f_subtitleOverideState = static_cast<BOOLEAN>(FALSE);
            setOverrideStateToCoreConfig(f_subtitleOverideState);
        }
    } else {
        WK_ERROR_DBG(("invalide mode, plz specify(showing/disabled/hidden)"));
    }
#else
    WK_ERROR_DBG(("FEATURE_ALL_SUBTITLING_SERVICES not enabled"));
#endif

    WK_EXIT_DBG();
}

void EvoAMPAudioTrack::setEnabled(bool isEnable)
{
    STATUS status = ERROR;
    XCONNECTION xconn = XCONNECTION_INVALID;
    EvoAMPPlayerBase* playerBase = qobject_cast<EvoAMPPlayerBase*>(parent());
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    USHORT audioTrackIndex = 0;

    WK_ENTRY_DBG();

    if (isEnable) {
        ENGAPIContextGetPrimaryContextID(&contextId);
        ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconn, &streamType);

        audioTrackIndex = m_id;
        WK_DBG(("index of audio_track to enable : [%d]", audioTrackIndex));

        status = ENGAPIStreamSetActiveAudioTrack(audioTrackIndex, xconn);
        WK_DBG(("ENGAPIStreamSetActiveAudioTrack status : [%d]", status));

        if (status == OK) {
            //set the given track as active audio track
            playerBase->setActiveTrack(audioTrackIndex, AUDIO_TRACK);
        }
    } else {
        // FIXME: Currently MW does not support disabling audio_track.
        WK_ERROR_DBG(("Not Supported"));
    }

    WK_EXIT_DBG();
}

QString EvoAMPTextTrack::getMode() const
{
    QLatin1String mode("disabled");
    EvoAMPPlayerBase* playerBase = static_cast<EvoAMPPlayerBase*>(parent());

    if (m_id == playerBase->getActiveTrack(TEXT_TRACK)) {
        mode = QLatin1String("showing");
    }

    return mode;
}

bool EvoAMPAudioTrack::getEnabled() const
{
    bool isEnabled = false;
    EvoAMPPlayerBase* playerBase = static_cast<EvoAMPPlayerBase*>(parent());

    if (m_id == playerBase->getActiveTrack(AUDIO_TRACK)) {
        isEnabled = true;
    }

    return isEnabled;
}

static void setOverrideStateToCoreConfig(BOOLEAN state)
{
    ULONG configData = static_cast<ULONG>(state);

    ENGAPISystemSetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)configData);
}

#include "moc_EvoAMPInjectable.cpp"

