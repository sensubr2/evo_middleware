/*
 * Copyright Synamedia, All rights reserved
 */
#ifndef FIAINFO_H
#define FIAINFO_H

static const QString FIA_STATE_INITIAL = "initial";
static const QString FIA_STATE_STARTED = "started";
static const QString FIA_STATE_SUCCESS = "success";

class FIAInfo
{
public:
    FIAInfo(QString id, bool isService, QString state, bool runAlways)
       : m_id(id), m_isService(isService), m_state(state), m_runAlways(runAlways)
    {
    }

    QString getId() const
    { return m_id; }

    QString getState() const
    { return m_state; }

    void setState(QString state)
    {  m_state = state; }

    bool shouldAlwaysRun() const
    { return m_runAlways; }

    bool isStateSuccess() const
    { return m_state == FIA_STATE_SUCCESS; }

    bool isService() const
    { return m_isService; }

private:
    // canonical id of FIA service or UI
    QString m_id;

    // true if this FIA is a service, false if it is a UI
    bool m_isService;

    // state of FIA, can be "initial", "started" or "success"
    QString m_state;

    // true if this FIA needs to be run on every bootup regardless of the state
    bool m_runAlways;
};

#endif // FIAINFO_H
