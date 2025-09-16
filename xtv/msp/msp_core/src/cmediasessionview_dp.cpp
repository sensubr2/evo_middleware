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
*  File Name            :   cmediasessionview.cpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Implementation of class CMediaSessionView.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#include "cmediasession.hpp"
#include "cmediasessionview.hpp"
#include "cmsphelper.hpp"
#include "cmediasessionmgr.hpp"

CMediaSessionView::CMediaSessionView (MSP_VIEW_CREATE_PARAMS viewParams)
                 : CLoggedObject ("MSV")
{
    m_clientId = viewParams.client_id;
    m_sessFilter = viewParams.sess_filter;
    m_sessSort = viewParams.sess_sort_order;
    m_filterData = viewParams.data;
	m_sessionType = viewParams.session_type;
}

CMediaSessionView::~CMediaSessionView ()
{
    ;
}

SESSION_VIEW_FILTER_FUNC CMediaSessionView::GetFilterFunc ()
{
    SESSION_VIEW_FILTER_FUNC pFunc = NULL;

    switch (m_sessFilter) {

    case E_FILTER_NONE:
        pFunc = NULL;
        break;

    case E_FILTER_CLIENT_ALL_SESSIONS:
        pFunc = &(CMediaSessionView::FilterClient);
        break;

    case E_FILTER_CLIENT_ACTIVE_SESSIONS:
        pFunc = &(CMediaSessionView::FilterClientActive);
        break;

    case E_FILTER_CLIENT_SUSPENDED_SESSIONS:
        pFunc = &(CMediaSessionView::FilterClientSuspended);
        break;

    case E_FILTER_ACTIVE_SESSIONS:
        pFunc = &(CMediaSessionView::FilterActive);
        break;

    case E_FILTER_RECOVERABLE_SUSPENDED_SESSIONS:
        pFunc = &(CMediaSessionView::FilterRecoverableSuspended);
        break;

    case E_FILTER_QUEUED_SESSIONS:
        pFunc = &(CMediaSessionView::FilterQueued);
        break;

    case E_FILTER_DEFERRED_SESSIONS:
        pFunc = &(CMediaSessionView::FilterDeferred);
        break;

    case E_FILTER_SCHEDULED_SESSIONS:
        pFunc = &(CMediaSessionView::FilterScheduled);
        break;

    case E_FILTER_CLIENT_REGULAR_SESSIONS:
#ifndef EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS
        pFunc = &(CMediaSessionView::FilterClientRegular);
#endif /* EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS */
        break;

    }

    return pFunc;
}

SESSION_VIEW_SORT_FUNC CMediaSessionView::GetSortFunc ()
{
    SESSION_VIEW_SORT_FUNC pFunc = NULL;

    switch (m_sessSort) {

    case E_SORT_NONE:
        pFunc = NULL;
        break;

    case E_SORT_LIST_POSN:
        pFunc = &(CMediaSessionView::SortByListPosition);
        break;

    case E_SORT_REV_LIST_POSN:
        pFunc = &(CMediaSessionView::SortByRevListPosition);
        break;

    case E_SORT_ACTIVE_ON_TOP:
        pFunc = &(CMediaSessionView::SortActiveOnTop);
        break;

    case E_SORT_ACTIVE_QUEUED_PAUSED_SUSPENDED:
        pFunc = &(CMediaSessionView::SortByAQPS);
        break;

    case E_SORT_END_TIME:
        pFunc = &(CMediaSessionView::SortByEndTime);
        break;

    case E_SORT_TO_BE_STARTED:
        pFunc = &(CMediaSessionView::SortByToBeStarted);
        break;

    }

    return pFunc;
}

void CMediaSessionView::GetFilterData (MSP_FILTER_DATA *pFilterData)
{
    pFilterData->client_id = m_clientId;
    pFilterData->data = m_filterData;
}

void CMediaSessionView::SetFilterData(ULONG data)
{
	m_filterData = data;
}

void CMediaSessionView::SetSessionType(MEDIA_SESSION_TYPE sessionType)
{
	m_sessionType = sessionType;
}

void CMediaSessionView::GetSessionType(MEDIA_SESSION_TYPE *sessionType)
{
	*sessionType = m_sessionType;
}

BOOL CMediaSessionView::IsReOrderingAllowed ()
{
    BOOL bRetVal;

    switch (m_sessSort) {

        case E_SORT_LIST_POSN:
            bRetVal = TRUE;
            break;
        default:
            bRetVal = FALSE;
            break;
    }

    return bRetVal;
}

BOOL CMediaSessionView::FilterClient (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    XCLIENT_ID clientId;
    MSP_STATUS status;

    do {

        //CR-1920441..
        //when client_id is set at MSP_CLIENT_ID_ALL, MSP will return ALL sessions.
        // If not set to MSP_CLIENT_ID_ALL, we will return only
        //session that are owned by that client.
        if (MSP_CLIENT_ID_ALL == filterData.client_id) {

            bRetVal = TRUE;
            break;
        }

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle,
                                                                   E_XCATALOG_PROP_BOOKING_CLIENT_ID,
                                                                   &clientId);
        if (status != MSP_STATUS_OK)
            break;

        if (clientId != filterData.client_id)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterClientActive (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MSP_STATUS status;
    MEDIA_SESSION_STATE sessState;

    do {

        pSession = (CMediaSession *) sessHandle;

        if (!FilterClient (filterData, sessHandle))
            break;

        status = pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (status != MSP_STATUS_OK)
            break;

        if (sessState != E_SESSION_STATE_ACTIVE)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterClientSuspended (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MSP_STATUS status;
    MEDIA_SESSION_STATE sessState;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;

    do {

        pSession = (CMediaSession *) sessHandle;

        if (!FilterClient (filterData, sessHandle))
            break;

        status = pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (status != MSP_STATUS_OK)
            break;

        if (sessState != E_SESSION_STATE_SUSPENDED)
            break;

        /*CR962011-STB IPPV support for Tata Sky PDL.*/
        status = pSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

        if (status != MSP_STATUS_OK)
            break;

        if ((E_SUSPEND_REASON_UNKNOWN != filterData.data)  &&
            (suspendReason != filterData.data))
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterActive (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MSP_STATUS status;
    MEDIA_SESSION_STATE sessState;

    do {

        pSession = (CMediaSession *) sessHandle;

        status = pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (status != MSP_STATUS_OK)
            break;

        if (sessState != E_SESSION_STATE_ACTIVE)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterScheduled (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MSP_STATUS status;
    MEDIA_SESSION_STATE sessState;

    do {

        pSession = (CMediaSession *) sessHandle;

        status = pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (status != MSP_STATUS_OK)
            break;

        if (sessState != E_SESSION_STATE_SCHEDULED)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterRecoverableSuspended (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MSP_STATUS status;
    MEDIA_SESSION_STATE sessState;
    MEDIA_SESSION_SUSPEND_REASON suspendReason;
    BOOL includeRetryFailed;

    do {

        pSession = (CMediaSession *) sessHandle;

        status = pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (status != MSP_STATUS_OK)
            break;

        if (sessState != E_SESSION_STATE_SUSPENDED)
            break;

        status = pSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason);

        if (status != MSP_STATUS_OK)
            break;

        status = (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_INC_RETRY_FAILED, &includeRetryFailed);

        if (status != MSP_STATUS_OK)
            break;

        if ((suspendReason != E_SUSPEND_REASON_RECOVERABLE_ERROR) && (suspendReason != E_SUSPEND_REASON_STOPPED_RETRY_FAILED))
            break;

        if (!includeRetryFailed && (suspendReason == E_SUSPEND_REASON_STOPPED_RETRY_FAILED))
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterQueued (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MEDIA_SESSION_STATE sessState;

    do {

        pSession = (CMediaSession *) sessHandle;

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);

        if (sessState != E_SESSION_STATE_QUEUED)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

BOOL CMediaSessionView::FilterDeferred (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    BOOL bRetVal = FALSE;
    CMediaSession *pSession;
    MEDIA_SESSION_STATE sessState;
    MEDIA_SESSION_SUSPEND_REASON reason;

    do {

        pSession = (CMediaSession *) sessHandle;

        pSession->GetProperty (E_SESSION_PROP_STATE, &sessState);
        pSession->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &reason);

        if ((sessState != E_SESSION_STATE_QUEUED) || (reason != E_SUSPEND_REASON_DEFERRED))
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}

#ifndef EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS

/* Filters out Marketing Video, Help Video etc ...*/
BOOL CMediaSessionView::FilterClientRegular (MSP_FILTER_DATA filterData, MEDIA_SESSION_HANDLE sessHandle)
{
    CMediaSession *pSession;
    MSP_STATUS status;
    BOOL marketingVideo, helpVideo, trailer, bRetVal = FALSE;

    do {

        pSession = (CMediaSession *) sessHandle;

        if (!FilterClient (filterData, sessHandle))
            break;

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle, E_XCATALOG_PROP_IS_MARKETING_VIDEO,
                                      &marketingVideo);

        if (status != MSP_STATUS_OK)
            break;

        if (TRUE == marketingVideo)
            break;

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle, E_XCATALOG_PROP_IS_TRAILER,
                                      &helpVideo);

        if (status != MSP_STATUS_OK)
            break;

        if (TRUE == helpVideo)
            break;

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle, E_XCATALOG_PROP_HELP_VIDEO,
                                      &trailer);

        if (status != MSP_STATUS_OK)
            break;

        if (TRUE == trailer)
            break;

        bRetVal = TRUE;

    } while (FALSE);

    return bRetVal;
}
#endif /* EXCLUDE_SUPP_FOR_NON_REGULAR_SESSIONS */


int CMediaSessionView::SortByListPosition (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    int retVal = 0;
    MSP_STATUS status;
    CMediaSession *pSession1, *pSession2;
    ULONG position1, position2; /* to align with m_listPosn declaration of ULONG in ctranscodesession.hpp */

    do {

        pSession1 = (CMediaSession *) sessHandle1;
        pSession2 = (CMediaSession *) sessHandle2;

        status = pSession1->GetProperty (E_SESSION_PROP_LIST_POSN, &position1);

        if (status != MSP_STATUS_OK)
            break;

        status = pSession2->GetProperty (E_SESSION_PROP_LIST_POSN, &position2);

        if (status != MSP_STATUS_OK)
            break;

        if (position1 == position2)
            break;

        if (position1 > position2)
            retVal = 1;
        else
            retVal = -1;

    } while (FALSE);

    return retVal;
}

int CMediaSessionView::SortByRevListPosition (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    return (-1 * SortByListPosition (sessHandle1, sessHandle2));
}

int CMediaSessionView::SortActiveOnTop (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    int retVal = 0;
    MSP_STATUS status;
    BOOL isActive1, isActive2;
    BOOL isToBeStarted1, isToBeStarted2;
    ULONG resumeOrder1, resumeOrder2;
    MEDIA_SESSION_STATE state1, state2;
    CMediaSession *pSession1, *pSession2;

    do {

        pSession1 = (CMediaSession *) sessHandle1;
        pSession2 = (CMediaSession *) sessHandle2;

        pSession1->GetProperty (E_SESSION_PROP_STATE, &state1);
        pSession2->GetProperty (E_SESSION_PROP_STATE, &state2);

        isActive1 = (E_SESSION_STATE_ACTIVE == state1)? TRUE:FALSE;
        isActive2 = (E_SESSION_STATE_ACTIVE == state2)? TRUE:FALSE;

        if (isActive1 && !isActive2) {

            retVal = -1;
            break;
        }

        if (!isActive1 && isActive2) {

            retVal = 1;
            break;
        }

        pSession1->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted1);
        pSession2->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted2);

        if (isToBeStarted1 && !isToBeStarted2) {

            retVal = -1;
            break;
        }

        if (!isToBeStarted1 && isToBeStarted2) {

            retVal = 1;
            break;
        }

        status = pSession1->GetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder1);
        status = pSession2->GetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder2);

        if (resumeOrder1 && !resumeOrder2)
            retVal = -1;
        else if (!resumeOrder1 && resumeOrder2)
            retVal = 1;
        else if (resumeOrder1 > resumeOrder2)
            retVal = 1;
        else if (resumeOrder1 < resumeOrder2)
            retVal = -1;
        else
            retVal = SortByListPosition (sessHandle1, sessHandle2);

    } while (FALSE);

    return retVal;
}

/* sorting order as follows Active, queued, Paused, & Suspended */
int CMediaSessionView::SortByAQPS (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    int retVal = 0;
    MSP_STATUS status;
    BOOL isActive1, isActive2;
    BOOL isToBeStarted1, isToBeStarted2;
    BOOL isQueued1, isQueued2;
    BOOL isPaused1, isPaused2;
    ULONG resumeOrder1, resumeOrder2;
    MEDIA_SESSION_STATE state1, state2;
    CMediaSession *pSession1, *pSession2;
    MEDIA_SESSION_SUSPEND_REASON suspendReason1, suspendReason2;

    do {

        pSession1 = (CMediaSession *) sessHandle1;
        pSession2 = (CMediaSession *) sessHandle2;

        pSession1->GetProperty (E_SESSION_PROP_STATE, &state1);
        pSession2->GetProperty (E_SESSION_PROP_STATE, &state2);

        isActive1 = (E_SESSION_STATE_ACTIVE == state1)? TRUE:FALSE;
        isActive2 = (E_SESSION_STATE_ACTIVE == state2)? TRUE:FALSE;

        if (isActive1 && !isActive2) {

            retVal = -1;
            break;
        }

        if (!isActive1 && isActive2) {

            retVal = 1;
            break;
        }

        isQueued1 = (E_SESSION_STATE_QUEUED == state1)? TRUE:FALSE;
        isQueued2 = (E_SESSION_STATE_QUEUED == state2)? TRUE:FALSE;

        if (isQueued1 && !isQueued2) {

            retVal = -1;
            break;
        }

        if (!isQueued1 && isQueued2) {

            retVal = 1;
            break;
        }

        pSession1->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason1);
        pSession2->GetProperty (E_SESSION_PROP_SUSPEND_REASON, &suspendReason2);

        isPaused1 = (E_SUSPEND_REASON_STOPPED_BY_USER == suspendReason1)? TRUE:FALSE;
        isPaused2 = (E_SUSPEND_REASON_STOPPED_BY_USER == suspendReason2)? TRUE:FALSE;

        if (isPaused1 && !isPaused2)
        {
            retVal = -1;
            break;
        }

        if (!isPaused1 && isPaused2)
        {
            retVal = 1;
            break;
        }

        pSession1->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted1);
        pSession2->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted2);

        if (isToBeStarted1 && !isToBeStarted2) {

            retVal = -1;
            break;
        }

        if (!isToBeStarted1 && isToBeStarted2) {

            retVal = 1;
            break;
        }

        status = pSession1->GetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder1);
        status = pSession2->GetProperty (E_SESSION_PROP_RESUME_ORDER, &resumeOrder2);

        if (resumeOrder1 && !resumeOrder2)
            retVal = -1;
        else if (!resumeOrder1 && resumeOrder2)
            retVal = 1;
        else if (resumeOrder1 > resumeOrder2)
            retVal = 1;
        else if (resumeOrder1 < resumeOrder2)
            retVal = -1;
        else
            retVal = SortByListPosition (sessHandle1, sessHandle2);

    } while (FALSE);

    return retVal;
}

int CMediaSessionView::SortByEndTime (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    int retVal = 0;
    MSP_STATUS status;
    CMediaSession *pSession1, *pSession2;
    ULONG sessionEndTime1, sessionEndTime2;

    do {

        pSession1 = (CMediaSession *) sessHandle1;
        pSession2 = (CMediaSession *) sessHandle2;
		
		/* For emd on ,GetCatalogProperty will inturn call GetDPProperty */

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle1,
                                                                   E_XCATALOG_PROP_END_TIME,
                                                                   &sessionEndTime1);

        if (status != MSP_STATUS_OK)
            break;

        status = (CMSPHelper::GetInstance ())->GetCatalogProperty (sessHandle2,
                                                                   E_XCATALOG_PROP_END_TIME,
                                                                   &sessionEndTime2);

        if (status != MSP_STATUS_OK)
            break;

        /* For Evolution Projects, this is a bug which needs to be fixed in XTV
            i.e., XTV(IMPEXP) needs to set the session end time to allow sorting by end time
            in order to pick each retry failed item for retry . Once XTV fixes it,
            all evolution projects will have sorting by end time till then sort will be
            based on List Position */

        if (sessionEndTime1 == sessionEndTime2)
            retVal = SortByListPosition (sessHandle1, sessHandle2);
        else if (sessionEndTime1 > sessionEndTime2)
            retVal = 1;
        else
            retVal = -1;

    } while (FALSE);

    return retVal;
}

/* sort by to be started first and  then move to sort by list position */
int CMediaSessionView::SortByToBeStarted (MEDIA_SESSION_HANDLE sessHandle1, MEDIA_SESSION_HANDLE sessHandle2)
{
    int retVal = 0;
    BOOL isToBeStarted1, isToBeStarted2;
    CMediaSession *pSession1, *pSession2;

    do {

        pSession1 = (CMediaSession *) sessHandle1;
        pSession2 = (CMediaSession *) sessHandle2;

        pSession1->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted1);
        pSession2->GetProperty (E_SESSION_PROP_TO_BE_STARTED, &isToBeStarted2);

        if (isToBeStarted1 && !isToBeStarted2)
            retVal = -1;
        else if (!isToBeStarted1 && isToBeStarted2)
            retVal = 1;
        else
            retVal = SortByListPosition (sessHandle1, sessHandle2);

    } while (FALSE);

    return retVal;
}

SESSION_FILTER CMediaSessionView::GetSessionFilter ()
{
    return m_sessFilter;
}

SESSION_SORT_ORDER CMediaSessionView::GetSessionSortOrder ()
{
    return m_sessSort;
}
