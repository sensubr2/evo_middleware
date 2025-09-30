/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name    :  Clarissa Logging Proxy
*  File Name           :  STBPlayerEventReporter.h
*  Author              :  Vigneshwaran N
*  Originated          :  13/05/22
*
*  Description         :  This class is responsible for ffor providing token
*                         parameters
*
******************************************************************************/
#ifndef STB_PLAYER_EVENT_REPORTER_H_
#define STB_PLAYER_EVENT_REPORTER_H_

#include <QObject>
#include <QDebug>

#include "ccl/PlayerEventReporter.h"

class STBPlayerEventReporter : public QObject, public CCL::PlayerEventReporter {

    Q_OBJECT

public:
    STBPlayerEventReporter()
        : m_shouldReportEvents(false)
    {
    }

    /**
     * Invoked on successful session start from Clarissa startSession().
     * <p>
     * This is used by Clarissa library to notify derived class that it should start player events reporting.
     * The derived class should not try to report any player events until startEventReporting() gets called.
     */
    virtual void startEventReporting() override
    {
        qDebug() << Q_FUNC_INFO << "startEventReporting called from playerEventReporter";
        m_shouldReportEvents = true;
    }

    /**
     * Invoked on session stop from Clarissa stopSession().
     * <p>
     * This is used to by Clarissa library to notify derived class that it should stop player events reporting.
     * The derived class should not try to report any events after stopEventReporting() gets called.
     */
    virtual void stopEventReporting(std::function<void()>&& stopCompletionListener) override
    {
        qDebug() << Q_FUNC_INFO << "stopEventReporting called from playerEventReporter";
        m_shouldReportEvents = false;
        stopCompletionListener();
    }

    inline int shouldReportEvents() const
    {
        return m_shouldReportEvents;
    }


public slots:

private:
    bool m_shouldReportEvents;
};

#endif

