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
*  File Name           :  EvoAMPInjectagle.h
*  Author              :  Saravanan KR
*
*  Description         :  Injects the JSPA related scripts & objects to webframe
*
******************************************************************************/
#ifndef __EVOAMPINJECTABLE_H__
#define __EVOAMPINJECTABLE_H__

#include <QObject>
#include <QString>

#include "EvoInjectable.h"

typedef enum _TRACK_TYPE 
{
    TEXT_TRACK = 0,
    AUDIO_TRACK
} TRACK_TYPE;

class EvoAMPTextTrack : public QObject
{
    Q_OBJECT

    public:
        EvoAMPTextTrack(int id, const QString& kind, const QString& label, 
            const QString& lang, QObject* textTrackParent = 0);
        virtual ~EvoAMPTextTrack();

        Q_PROPERTY(QString id READ getId)
        Q_PROPERTY(QString kind READ getKind)
        Q_PROPERTY(QString label READ getLabel)
        Q_PROPERTY(QString language READ getLanguage)
        Q_PROPERTY(QString mode READ getMode WRITE setMode)
        
    private:
        int m_id;
        QString m_kind, m_label, m_lang;  

        QString getId()  const { return QString::number(m_id); }
        QString getKind() const { return m_kind; }
        QString getLabel() const { return m_label; }
        QString getLanguage() const { return m_lang; }
        QString getMode() const;

        void setMode(const QString& mode);
};

class EvoAMPAudioTrack : public QObject
{
    Q_OBJECT

    public:
        EvoAMPAudioTrack(int id, const QString& kind, const QString& label, 
            const QString& lang, QObject* audioTrackParent = 0);
        virtual ~EvoAMPAudioTrack();

        Q_PROPERTY(QString id READ getId)
        Q_PROPERTY(QString kind  READ getKind)
        Q_PROPERTY(QString label READ getLabel)
        Q_PROPERTY(QString language  READ getLanguage)
        Q_PROPERTY(bool enabled  READ getEnabled WRITE setEnabled)
        
    private:
        int m_id;
        QString m_kind, m_label, m_lang;

        QString getId()  const { return QString::number(m_id); }
        QString getKind()  const { return m_kind; }
        QString getLabel() const { return m_label; }
        QString getLanguage()  const { return m_lang; }
        bool getEnabled() const;
        
        void setEnabled(bool isEnable);
};

class EvoAMPPlayerBase : public QObject
{
    Q_OBJECT
    
    public:
        EvoAMPPlayerBase(QObject* playerBaseParent = 0);
        virtual ~EvoAMPPlayerBase();

        Q_PROPERTY(QObjectList textTracks READ getTextTracks)
        Q_PROPERTY(QObjectList audioTracks READ getAudioTracks)
        Q_INVOKABLE void sourceChanged();

        void setActiveTrack(int index, TRACK_TYPE trackInfo);
        int getActiveTrack(TRACK_TYPE trackInfo);

    private:
        QObjectList m_textTracks;
        QObjectList m_audioTracks;
        int m_activeTextTrack, m_activeAudioTrack;

        QObjectList getTextTracks();
        void addTextTrack(int index, const QString& kind, const QString& label, 
                    const QString& language);
        void clearTextTracks();

        QObjectList getAudioTracks();
        void addAudioTrack(int index, const QString& kind, const QString& label, 
                    const QString& language);
        void clearAudioTracks();

        void updateTextTrackInfo();
        void updateAudioTrackInfo();
        bool resetTracksData();
};

class EvoAMPInjectable : public EvoInjectable
{
    Q_OBJECT

public:
    Q_INVOKABLE EvoAMPInjectable();
    Q_INVOKABLE EvoAMPInjectable(const EvoAMPInjectable& ampInjectable);
    virtual ~EvoAMPInjectable();

    Q_PROPERTY(QObject* main READ getMainPlayer)
    Q_PROPERTY(QObject* pip READ getPipPlayer)

private:
    EvoAMPPlayerBase* m_main;
    EvoAMPPlayerBase* m_pip;

    EvoAMPPlayerBase* getMainPlayer();
    EvoAMPPlayerBase* getPipPlayer();
};

#endif /* __EVOAMPINJECTABLE_H__ */

