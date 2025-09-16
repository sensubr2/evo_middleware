/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :   PDL
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   cmediasessionalarmmgr.cpp
*  Author               :   R.Vijay
*  Originated           :   04/04/2008
*
*  Description          :   Implementation of class CMediaSessionAlarmMgr.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Apr 04, 2008     1.00        vijayr          Initial version
*
******************************************************************************/

#include "cmediasessionalarmmgr.hpp"


CMediaSessionAlarmMgr::CMediaSessionAlarmMgr ()
                            : CLoggedObject ("MSAM"),
                              m_alarmListMutex ()
{
    m_alarmTag = INVALID_HANDLE_VALUE;
#ifdef MW_OTV
    pTimer.repeat = XFALSE;
    pTimer.timer_proc = (CMediaSessionAlarmMgr::MSPOtvAlarmCallback);
    pTimer.userdata = 0;
#endif /* MW_OTV */
}

CMediaSessionAlarmMgr* CMediaSessionAlarmMgr::GetInstance ()
{
    static CMediaSessionAlarmMgr alarmMgr;

    return &alarmMgr;
}

MSP_STATUS CMediaSessionAlarmMgr::RegisterAlarm (XDURATION offsetDuration,
                                                 MEDIA_SESSION_ALARM_EVENT *alarmEvent,
                                                 MSP_ALARM_HANDLE *handle)
{
    CTime alarmTime = ((CTime) CTime::GetCurrentTime () + offsetDuration);

    return RegisterAlarm (alarmTime, alarmEvent, handle);
}

MSP_ALARM_HANDLE CMediaSessionAlarmMgr::GetAlarmHandle (MSP_ALARM_TAG alarmTag)
{
    MSP_ALARM_HANDLE alarmHandle = INVALID_HANDLE_VALUE;
    CLock lock(m_alarmListMutex);

    do {

        if (INVALID_HANDLE_VALUE == alarmTag)
            break;

        alarmHandle = (MSP_ALARM_HANDLE) m_regAlarmList.GetFirst ();

    } while (FALSE);

    return alarmHandle;
}

MSP_STATUS CMediaSessionAlarmMgr::RemoveCurrentAlarmAndScheduleNext (void)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    CLock lock(m_alarmListMutex);
    MSP_ALARM_DATA *pAlarm = NULL;

    do {

        pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.GetFirst ();
        m_regAlarmList.Remove ((void *) pAlarm);
        free (pAlarm);

        m_alarmTag = INVALID_HANDLE_VALUE;

        if(0 == m_regAlarmList.Count ())
            break;

        pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.GetFirst ();

        RequestMWAlarm (CTime (pAlarm->start_time));

    } while (FALSE);

    return stat;
}

void CMediaSessionAlarmMgr::HandleAlarmCallback (MSP_ALARM_TAG alarmTag)
{
    MEDIA_SESSION_EVENT event = {0};
    MSP_ALARM_DATA *pAlarmData = NULL;
    CMediaSessionAlarmMgr *pAlarmMgr = CMediaSessionAlarmMgr::GetInstance ();

    do {

        pAlarmMgr->Log (E_LEVEL_INFO, "Alarm Rxed !!!");

        pAlarmData = (MSP_ALARM_DATA *)pAlarmMgr->GetAlarmHandle (alarmTag);

        event.event = E_MSP_EVENT_TIMER_MSG;
        event.sess_handle = pAlarmData->session_handle;
        event.payload = (void*) pAlarmData->alarm_event;
        event.payload_size = sizeof (MEDIA_SESSION_ALARM_EVENT);

        //CQ2368178: Second parameter is set to FALSE, so that memory should not
        //to be allocated again before posting an event in PostMSPEvent..
        (CMSPHelper::GetInstance ())->PostMSPEvent (&event, FALSE);

        (CMediaSessionAlarmMgr::GetInstance ())->RemoveCurrentAlarmAndScheduleNext ();

    } while (FALSE);

}

void CMediaSessionAlarmMgr::MSPAlarmCallback (MSP_ALARM_TAG alarmTag)
{
    CMediaSessionAlarmMgr *pAlarmMgr = CMediaSessionAlarmMgr::GetInstance ();

    (void) pAlarmMgr->HandleAlarmCallback (alarmTag);
}

#ifdef MW_CORE

void CMediaSessionAlarmMgr::SetMHCoreAlarm (XDURATION offsetDuration)
{
    m_alarmTag = (HANDLE) CORE_SetAlarm ((offsetDuration / MW_DELAY_REDUCTION_TICKS), &(CMediaSessionAlarmMgr::MSPAlarmCallback));
}

void CMediaSessionAlarmMgr::CancelMHCoreAlarm ()
{
    (void) CORE_CancelAlarm (m_alarmTag);
}
#endif /* MW_CORE */

#ifdef MW_OTV

XSTATUS CMediaSessionAlarmMgr::SetOtvAlarm (XDURATION offsetDuration)
{
    XSTATUS status = XSTATUS_OK;

    pTimer.milli = offsetDuration;

    /* Use XTV XUTIL Alarm APIs to set/cancel alarm */
    XUTIL_ALARM_ClearREL(&pTimer);

    status = XUTIL_ALARM_SetREL (&pTimer);

    if (XSTATUS_OK == status) {
        m_alarmTag = (void *)DEFAULT_ALARM_HANDLE;
    }

    return status;
}

XSTATUS CMediaSessionAlarmMgr::CancelOtvAlarm ()
{
    XSTATUS status = XSTATUS_OK;

    status = XUTIL_ALARM_ClearREL (&pTimer);

    return status;
}

XSTATUS CMediaSessionAlarmMgr::MSPOtvAlarmCallback (ALARM_REL *pTimer)
{
    CMediaSessionAlarmMgr *pAlarmMgr = CMediaSessionAlarmMgr::GetInstance ();
    MSP_ALARM_TAG alarmTag;
    XSTATUS status = XSTATUS_OK;

    alarmTag = (void *)DEFAULT_ALARM_HANDLE;

    (void) pAlarmMgr->HandleAlarmCallback (alarmTag);

    return status;
}
#endif /* MW_OTV */

MSP_STATUS CMediaSessionAlarmMgr::RequestMWAlarm (CTime alarmTime)
{
    MSP_STATUS status = MSP_STATUS_OK;
    XSTATUS stat = XSTATUS_OK;
    XDURATION offsetDuration;
    CTime currTime = (CTime) CTime::GetCurrentTime();

    do {

        Log (E_LEVEL_INFO, "Scheduling alarm @ %s", alarmTime.ToChar ());

        if (alarmTime > currTime)
            offsetDuration =  alarmTime - currTime;
        else
            offsetDuration = 0;

#ifdef MW_CORE
        (void) SetMHCoreAlarm (offsetDuration);
#else
        stat = SetOtvAlarm (offsetDuration);
#endif

        if ((stat != XSTATUS_OK) || (INVALID_HANDLE_VALUE == m_alarmTag)) {
            status = MSP_STATUS_ERR_INTERNAL;
            m_alarmTag = INVALID_HANDLE_VALUE;
            Abort (__FILE__, __LINE__, "Error %d on alarm creation !!!", stat);
            break;
        }

    } while (FALSE);

    return status;
}

MSP_STATUS CMediaSessionAlarmMgr::CancelMWAlarm ()
{
    MSP_STATUS status = MSP_STATUS_OK;
    XSTATUS stat = XSTATUS_OK;

    do {

        Log (E_LEVEL_INFO, "Cancelling alarm... ");

#ifdef MW_CORE
        CancelMHCoreAlarm ();
#else
        stat =  CancelOtvAlarm ();
#endif

        m_alarmTag = INVALID_HANDLE_VALUE;

        if (stat != XSTATUS_OK) {

            status = MSP_STATUS_ERR;
            Abort (__FILE__, __LINE__, "Error %d on alarm cancellation !!!", stat);
            break;
        }

    } while (FALSE);

    return status;
}

MSP_STATUS CMediaSessionAlarmMgr::RegisterAlarm (CTime alarmTime,
                                                 MEDIA_SESSION_ALARM_EVENT *alarmEvent,
                                                 MSP_ALARM_HANDLE *pAlarmHandle)
{
    int i = 0, nCount;
    MSP_STATUS stat = MSP_STATUS_OK;
    CLock lock(m_alarmListMutex);
    CTime oldTime, newTime;
    MSP_ALARM_DATA *pNewAlarm = NULL, *pExsAlarm;

    do {

        *pAlarmHandle = INVALID_HANDLE_VALUE;

        pNewAlarm = (MSP_ALARM_DATA *) malloc (sizeof (MSP_ALARM_DATA));

        if (NULL == pNewAlarm) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        newTime = CTime (alarmTime);

        pNewAlarm->start_time = (XTIME) alarmTime;
        pNewAlarm->session_handle = alarmEvent->session_handle;
        pNewAlarm->alarm_event = alarmEvent;
        pNewAlarm->data = alarmEvent->data;

        nCount = m_regAlarmList.Count ();

        for (i = 0; i < nCount; i++) {

            pExsAlarm = (MSP_ALARM_DATA *) m_regAlarmList.Get (i);
            oldTime = CTime (pExsAlarm->start_time);

            if (oldTime < newTime)
                continue;
            else
                break;
        }

        if (i == nCount)
            m_regAlarmList.Add ((void *) pNewAlarm);
        else
            m_regAlarmList.Insert ((void *) pNewAlarm);

        *pAlarmHandle = (MSP_ALARM_HANDLE) pNewAlarm;

        // Check if insert position is @ top of list
        if (i != 0)
            break;

        if (m_alarmTag != INVALID_HANDLE_VALUE)
            CancelMWAlarm ();

        RequestMWAlarm (alarmTime);

    } while (FALSE);

    return stat;
}

MSP_STATUS CMediaSessionAlarmMgr::CancelAlarm (MSP_ALARM_HANDLE alarmHandle)
{
    int index;
    MSP_STATUS stat = MSP_STATUS_OK;
    CLock lock(m_alarmListMutex);
    MSP_ALARM_DATA *pAlarm;

    do {

        index = m_regAlarmList.Find ((void *) alarmHandle);

        if (INVALID_INDEX == index) {

            stat = MSP_STATUS_INVALID_HANDLE;
            break;
        }

        if (0 == index)
            CancelMWAlarm ();

        pAlarm = (MSP_ALARM_DATA *) alarmHandle;

        free (pAlarm);
        m_regAlarmList.RemoveCurrent ();

        if ((index != 0) || (0 == m_regAlarmList.Count ()))
            break;

        pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.GetFirst ();

        RequestMWAlarm (CTime (pAlarm->start_time));

    } while (FALSE);

    return stat;
}

void CMediaSessionAlarmMgr::CancelAlarm (USHORT data)
{
    ULONG i = 0;
    CLock lock(m_alarmListMutex);
    MSP_ALARM_DATA *pAlarm;

    do {

        // Skip incrementing counter when deleting items
        for (i = 0; i < m_regAlarmList.Count (); ) {

            pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.Get (i);

            if (data != pAlarm->data) {

                ++i;
                continue;
            }

            free (pAlarm);
            m_regAlarmList.RemoveCurrent ();

            if (0 == i) {

                CancelMWAlarm ();

                pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.GetFirst ();

                if (NULL == pAlarm)
                    break;

                RequestMWAlarm (CTime (pAlarm->start_time));
            }

        }

    } while (FALSE);
}

void CMediaSessionAlarmMgr::CancelAlarm (MEDIA_SESSION_HANDLE sessHandle, BOOL bAllInstances)
{
    ULONG i = 0;
    CLock lock(m_alarmListMutex);
    MSP_ALARM_DATA *pAlarm;

    do {

        // Skip incrementing counter when deleting items
        for (i = 0; i < m_regAlarmList.Count (); ) {

            pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.Get (i);

            if (sessHandle != pAlarm->session_handle) {

                ++i;
                continue;
            }

            free (pAlarm);
            m_regAlarmList.RemoveCurrent ();

            if (0 == i) {

                CancelMWAlarm ();

                pAlarm = (MSP_ALARM_DATA *) m_regAlarmList.GetFirst ();

                if (NULL == pAlarm)
                    break;

                RequestMWAlarm (CTime (pAlarm->start_time));
            }

            if (FALSE == bAllInstances)
                break;
        }

    } while (FALSE);
}


