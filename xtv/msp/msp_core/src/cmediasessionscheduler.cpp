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
*  File Name            :   cmediasessionscheduler.cpp
*  Author               :   R.Vijay
*  Originated           :   01/10/2007
*
*  Description          :   Implementation of class CMediaSessionScheduler(s)
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  Oct 01, 2007     1.00        vijayr          Initial version
*
******************************************************************************/

#include "cmediasessionscheduler.hpp"
#include "cmediasessionmgr.hpp"

CMediaSessionScheduler::CMediaSessionScheduler ()
                       : CLoggedObject ("SCH")
{
}

CMediaSessionScheduler::CMediaSessionScheduler (const char *modName)
                       : CLoggedObject (modName)
{
}

SCHEDULER_INSTRUCTION* CMediaSessionScheduler::GenerateInstruction (SCHEDULER_INSTRUCTION_TYPE instructionType,
                                                                    MEDIA_SESSION_HANDLE sessionHandle)
{
    SCHEDULER_INSTRUCTION *pInstruction = NULL;

    pInstruction = (SCHEDULER_INSTRUCTION *) malloc (sizeof (SCHEDULER_INSTRUCTION));

    if (pInstruction) {

        pInstruction->instruction_type = instructionType;
        pInstruction->instruction_status = E_SCHEDULER_INSTRUCTION_STATUS_TO_BE_EXECUTED;
        pInstruction->session_handle = sessionHandle;
        Log (E_LEVEL_INFO, "Instruction type %d for session 0x%x", instructionType, sessionHandle);
    }

    return pInstruction;
}

MSP_STATUS CMediaSessionScheduler::HandleDisableSession (SCHEDULER_EVENT *pEvent,
                                                         CList *pManagedSessionsList,
                                                         CList *pSchedulerInstructionList)
{
    MEDIA_SESSION_TYPE sessionType;
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession *pSession = NULL;
    MEDIA_SESSION_STATE sessionState;
    SCHEDULER_INSTRUCTION *pInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    CList *pSessionList = &pManagedSessionsList[pEvent->session_type];

    do {

        for (pSession = (CMediaSession *) pSessionList->GetFirst (); pSession;
             pSession = (CMediaSession *) pSessionList->GetNext ()) {

            pSession->GetProperty (E_SESSION_PROP_STATE, &sessionState);
            pSession->GetProperty (E_SESSION_PROP_TYPE, &sessionType);

            if ((sessionType != (MEDIA_SESSION_TYPE) pEvent->session_type) ||
                (sessionState != E_SESSION_STATE_ACTIVE))
                continue;

            pInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                (MEDIA_SESSION_HANDLE) pSession);

            if (!pInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add (pInstruction);
        }

    } while (FALSE);

    if (stat) {

        free (pInstruction);
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    return stat;
}

MSP_STATUS CMediaSessionScheduler::ProcessEvent (SCHEDULER_EVENT *pEvent,
                                                 CList *pManagedSessionsList,
                                                 CList *pSchedulerInstructionList)
{
    return MSP_STATUS_OK;
}


CManualScheduler::CManualScheduler () : CMediaSessionScheduler ("MSCH")
{
}

MSP_STATUS CManualScheduler::Init ()
{
    return MSP_STATUS_OK;
}

CManualScheduler* CManualScheduler::GetInstance ()
{
    static CManualScheduler manScheduler;

    return &manScheduler;
}

MSP_STATUS CManualScheduler::HandleUserStartSession (SCHEDULER_EVENT *pEvent,
                                                     CList *pManagedSessionsList,
                                                     CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    CMediaSession *pStartSession = NULL;
    SCHEDULER_INSTRUCTION *pStartInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];

    do {

        // Rules:
        // ------
        //
        // 1. Obey the user and start the session he has specified. :-)
        //

        pStartSession = (CMediaSession *) pEvent->session_handle;

        pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                 (MEDIA_SESSION_HANDLE) pStartSession);

        if (!pStartInstruction) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        pInstructionList->Add ((void *) pStartInstruction);

    } while (FALSE);

    if (stat) {

        free (pStartInstruction);
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    return stat;
}

MSP_STATUS CManualScheduler::ProcessEvent (SCHEDULER_EVENT *pEvent,
                                           CList *pManagedSessionsList,
                                           CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (pEvent->event_type) {

        // In manual mode, we don't do anything for any of these events.
        case E_SCH_EVT_TYPE_ADD_SESSION:
        case E_SCH_EVT_TYPE_SUSPEND_SESSION:
        case E_SCH_EVT_TYPE_COMPLETE_SESSION:
        case E_SCH_EVT_TYPE_REORDER_SESSION:
        case E_SCH_EVT_TYPE_MODE_CHANGE:
            break;

        case E_SCH_EVT_TYPE_USER_START_SESSION:
            stat = HandleUserStartSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;

        case E_SCH_EVT_TYPE_DISABLE_SESSION:
            stat = HandleDisableSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;

        default:
            Log (E_LEVEL_SEVERE, "Unexpected scheduler event %d !!!", pEvent->event_type);
            break;
        }

    } while (FALSE);

    return stat;
}


CAutomaticScheduler::CAutomaticScheduler () : CMediaSessionScheduler ("ASCH")
{
    m_activeViewHandle = INVALID_HANDLE_VALUE;
    m_queuedViewHandle = INVALID_HANDLE_VALUE;
    m_retryFailedViewHandle = INVALID_HANDLE_VALUE;
    m_listPosnQueuedViewHandle = INVALID_HANDLE_VALUE;
}

CAutomaticScheduler* CAutomaticScheduler::GetInstance ()
{
    static CAutomaticScheduler autoScheduler;

    return &autoScheduler;
}

MSP_STATUS CAutomaticScheduler::Init ()
{
    MSP_STATUS stat;
    BOOL reorderAllowed;
    MSP_VIEW_CREATE_PARAMS viewParams = {0};

    do {

        viewParams.client_id = XCLIENT_ILLEGAL_ID;
        viewParams.sess_filter = E_FILTER_ACTIVE_SESSIONS;
        viewParams.sess_sort_order = E_SORT_REV_LIST_POSN;
        viewParams.session_type = E_UNDEFINED_MEDIA_SESSION;
        viewParams.data = 0;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_activeViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        viewParams.sess_filter = E_FILTER_QUEUED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_ACTIVE_ON_TOP;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_queuedViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        viewParams.sess_filter = E_FILTER_QUEUED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_TO_BE_STARTED;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_listPosnQueuedViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        viewParams.sess_filter = E_FILTER_RECOVERABLE_SUSPENDED_SESSIONS;

        /* For Evolution Projects, this is a bug which needs to be fixed in XTV
            i.e., XTV(IMPEXP) needs to set the session end time to allow sorting by end time
            in order to pick each retry failed item for retry . Once XTV fixes it,
            all evolution projects will have sorting by end time till then sort will be
            based on List Position */

        viewParams.sess_sort_order = E_SORT_END_TIME;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_retryFailedViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;

        viewParams.sess_filter = E_FILTER_CLIENT_SUSPENDED_SESSIONS;
        viewParams.sess_sort_order = E_SORT_LIST_POSN;

        stat = (CMediaSessionViewMgr::GetInstance ())->CreateView (viewParams,
                                                                   &m_suspendedViewHandle,
                                                                   &reorderAllowed);
        if (stat != MSP_STATUS_OK)
            break;


    } while (FALSE);

    return stat;
}

MSP_STATUS CAutomaticScheduler::HandleAddSession (SCHEDULER_EVENT *pEvent,
                                                  CList *pManagedSessionsList,
                                                  CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    List activeList = NULL;
#ifdef ENABLE_SYNC_AND_GO
    List suspendedList = NULL;
#endif
    MEDIA_SESSION_STATE addState;
    ULONG addPosn, activePosn; /* to align with m_listPosn declaration of ULONG in ctranscodesession.hpp */
    ULONG numActiveSessions = 0;
    ULONG maxActiveSessions = 0;
    ULONG numSuspended = 0 ,numCurrentActiveSession = 0 ;
    CMediaSession *pAddSession = NULL, *pActiveSession = NULL;
    SCHEDULER_INSTRUCTION *pStopInstruction = NULL, *pStartInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    CMediaSessionView *pView;
    UBYTE deviceIP1[CLIENT_DEVICE_IP_MAX_LENGTH];
    UBYTE deviceIP2[CLIENT_DEVICE_IP_MAX_LENGTH];
    BOOL toBeDeleted = TRUE;

    do {

        // Rules:
        // ------
        // 1. If new session state is suspended / scheduled, we don't have to do anything.
        //    Follow the remaining steps for queued sessions (immediate start && (add to top / bottom ))
        // 2. Check if any download session(s) are active.
        // 3. If there are active sessions that are less than max permitted, start the added session.
        // 4. If there are active sessions equal to max permitted, choose the active session with the
        //    highest list posn.
        // 5. If the chosen active session's list posn is greater than added session's list posn,
        //    stop the active session & start the added session.

        pAddSession = (CMediaSession *) pEvent->session_handle;
        pAddSession->GetProperty (E_SESSION_PROP_STATE, &addState);
        pAddSession->GetProperty (E_SESSION_PROP_LIST_POSN, &addPosn);

        if (addState != E_SESSION_STATE_QUEUED)
            break;

        maxActiveSessions = (CMediaSessionMgr::GetInstance ())->GetMaxActiveSessions (pEvent->session_type);

        Log (E_LEVEL_INFO, "maxActiveSessions %d for session type %d !!!", maxActiveSessions, pEvent->session_type);

        activeList = List_New ();

        if (!activeList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type that we need
        pView = (CMediaSessionView *) m_activeViewHandle;
        pView->SetSessionType (pEvent->session_type);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_activeViewHandle,
                                                                        pManagedSessionsList,
                                                                        activeList);
        if (stat)
            break;

        numActiveSessions = List_GetNumberOfItems (activeList);

#ifdef ENABLE_SYNC_AND_GO
        suspendedList = List_New ();

        if (!suspendedList)
        {
            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_suspendedViewHandle;
        pView->SetSessionType (pEvent->session_type);
        pView->SetFilterData(E_SUSPEND_REASON_DECODER_UNAVAILABLE);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_suspendedViewHandle,
                                                                        pManagedSessionsList,
                                                                        suspendedList);
        if (stat)
        {
            break;
        }

        numSuspended = List_GetNumberOfItems (suspendedList);
#endif

        numCurrentActiveSession = numActiveSessions + numSuspended;

        Log (E_LEVEL_INFO, "numCurrentActiveSession %d for session type %d !!!", numActiveSessions, pEvent->session_type);

        if (numCurrentActiveSession < maxActiveSessions) {

            pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                     (MEDIA_SESSION_HANDLE) pAddSession);

            if (!pStartInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add ((void *) pStartInstruction);

            Log (E_LEVEL_INFO, "Schedule session %p of type %d for start ", pAddSession, pEvent->session_type);
        }
        else {

            // We don't expect numActiveSessions > maxActiveSessions here.
            // This is a case of both being equal.

            pActiveSession = (CMediaSession *) List_GetFirst (activeList);

            if (E_TRANSFER_MEDIA_SESSION == pEvent->session_type) {

                pActiveSession->GetProperty(E_SESSION_PROP_CLIENT_DEVICE_IP, &deviceIP1);

                pAddSession->GetProperty(E_SESSION_PROP_CLIENT_DEVICE_IP, &deviceIP2);

                //check the ip are same.. if yes,then stop the ongoing session
                // to start the requested one..
                if (strcmp((char *)deviceIP1,(char *)deviceIP2) == 0) {

                    Log (E_LEVEL_INFO, "Stop the current xfer session to serve the new request ");

                    pStopInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                            (MEDIA_SESSION_HANDLE) pActiveSession);

                    if (!pStopInstruction) {

                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }

                    pInstructionList->Add ((void *) pStopInstruction);
                }
                else {

                    Log (E_LEVEL_INFO, "Reject the  client request as the transfer is in progress");

                    // if the device ip is different then reject the request,
                    // as we support one transfer at a time..

                    pAddSession->SetProperty(E_SESSION_PROP_TO_BE_DELETED, &toBeDeleted);
                }
                break;
            }

            pActiveSession->GetProperty (E_SESSION_PROP_LIST_POSN, &activePosn);

            if (activePosn < addPosn)
                break;

            pStopInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                    (MEDIA_SESSION_HANDLE) pActiveSession);

            if (!pStopInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add ((void *) pStopInstruction);

            pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                     (MEDIA_SESSION_HANDLE) pAddSession);

            if (!pStartInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add ((void *) pStartInstruction);

            Log (E_LEVEL_INFO, "Defer currently active session %p and schedule new session %p for starts", pActiveSession, pAddSession);

        }

    } while (FALSE);

    if (stat) {

        free (pStartInstruction);
        free (pStopInstruction);
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (activeList)
        List_Delete (activeList);
#ifdef ENABLE_SYNC_AND_GO
    if (suspendedList)
    {
        List_Delete (suspendedList);
    }
#endif

    return stat;
}

MSP_STATUS CAutomaticScheduler::HandleSuspendSession (SCHEDULER_EVENT *pEvent,
                                                      CList *pManagedSessionsList,
                                                      CList *pSchedulerInstructionList)
{
    // As of now, suspended sessions are treated similar to session completion.
    // It may chnage in future owing to new business rules etc.

    return (HandleCompleteSession (pEvent, pManagedSessionsList, pSchedulerInstructionList));
}

MSP_STATUS CAutomaticScheduler::HandleCompleteSession (SCHEDULER_EVENT *pEvent,
                                                       CList *pManagedSessionsList,
                                                       CList *pSchedulerInstructionList)
{
    SCHEDULER_INSTRUCTION *pStartInstruction = NULL;
    MSP_STATUS stat = MSP_STATUS_OK;
    MEDIA_SESSION_HANDLE sessionHandle = 0;
    List queuedList = NULL;
    List activeList = NULL;
    List retryFailedList = NULL;
#ifdef ENABLE_SYNC_AND_GO
    SCHEDULER_INSTRUCTION *pStopInstruction = NULL;
    List suspendedList = NULL;
    int i,suspendedIndex = 0;
#endif
    int numQueued =0 , numActiveSessions = 0;
    int maxActiveSessions = 0 , numRetryFailed =0 , numSuspended =0 ,numCurrentActiveSession =0 ;
    BOOL dldIncludeResumeOrder;
    MSP_VIEW_HANDLE viewHandle;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    CMediaSessionView *pView;
    BOOL updateListPosnOnStartSet = FALSE;
    int retryIndex = 0, queuedIndex = 0;
    int activeListCount = 0;

    do {

        // Rules:
        // ------
        // 1. If the number of active sessions are lesser than max permitted, then
        //    the queued session with the lowest list position is the one to be started.
        // 2. If there are no queued sessions, the session (with the lowest list posn) that was suspended
        //    because retry failed must be started.
        //

        queuedList = List_New ();
        activeList = List_New ();
        retryFailedList = List_New ();

        if (!queuedList || !activeList || !retryFailedList ) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER ,
                                                         &dldIncludeResumeOrder);

        (CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_UPDATE_LIST_POSITION_ON_START,
                                                         &updateListPosnOnStartSet);

        if (dldIncludeResumeOrder && (updateListPosnOnStartSet == FALSE)) {
            /* queued view handle by active on TOP  */
            viewHandle = m_queuedViewHandle;
        }
        else {
            /* queued view handle by list position  */
            viewHandle = m_listPosnQueuedViewHandle;

        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) viewHandle;
        pView->SetSessionType (pEvent->session_type);
        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (viewHandle,
                                                                        pManagedSessionsList,
                                                                        queuedList);
        if (stat)
            break;

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_activeViewHandle;
        pView->SetSessionType (pEvent->session_type);
        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_activeViewHandle,
                                                                        pManagedSessionsList,
                                                                        activeList);
        if (stat)
            break;

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_retryFailedViewHandle;
        pView->SetSessionType (pEvent->session_type);
        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_retryFailedViewHandle,
                                                                        pManagedSessionsList,
                                                                        retryFailedList);
        if (stat)
            break;

#ifdef ENABLE_SYNC_AND_GO
        suspendedList = List_New ();

        if (!suspendedList)
        {
            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_suspendedViewHandle;
        pView->SetSessionType (pEvent->session_type);
        pView->SetFilterData(E_SUSPEND_REASON_DECODER_UNAVAILABLE);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_suspendedViewHandle,
                                                                        pManagedSessionsList,
                                                                        suspendedList);
        if (stat)
        {
            break;
        }

        numSuspended = List_GetNumberOfItems (suspendedList);
#endif

        maxActiveSessions = (CMediaSessionMgr::GetInstance ())->GetMaxActiveSessions (pEvent->session_type);

        numActiveSessions = List_GetNumberOfItems (activeList);
        numQueued = List_GetNumberOfItems (queuedList);
        numRetryFailed = List_GetNumberOfItems (retryFailedList);


        Log (E_LEVEL_INFO, "HandleCompleteSession => sessionType : %d numA : %d numQ: %d  numRF: %d numS: %d",
                  pEvent->session_type, numActiveSessions, numQueued, numRetryFailed, numSuspended);

        /*Nothing to add to the instrunction list if number of active sessions reached maximum active sessions allowed or
        number of queued and number of retry failed is zero*/
        numCurrentActiveSession = numActiveSessions + numSuspended;
        if((numCurrentActiveSession == maxActiveSessions) || ((0 == numQueued) && (0 == numRetryFailed)))
        {
            break;
        }


        /* The below algorithm give priority to the queued sessions than retry failed one.
           It adds max allowed active sessions to the instrunction list */
        for(activeListCount = numCurrentActiveSession; activeListCount < maxActiveSessions; activeListCount++)
        {
#ifdef ENABLE_SYNC_AND_GO

            /*Handling of Below Scenario
             [I1:A1,I2:S2,I3:Q3] here S2 is suspended because of streaming.
             In the above scenario
             Problem => number of transcoders present in the box is 2, p1, p2 are being transcoded, p3 is in queue waiting for
             transcoding,content streaming request comes and suspends p2,p1 transcoding is completed, as per the priority p2
             should resume but p3 is starting and p2 continues to be in suspended state.
             Why => When P1 transcoding completes, XTV is not starting the suspended P2, it waits for 10 seconds, but MSP gets
             notification as P1 transcoding completed, MSP starts p3 with XTV and XTV starts transcoding P3.
             Solution=> When MSP gets transcode completed notification, MSP stops the suspended items and restarts the suspended
             items.*/
            if((numSuspended > 0) && (numSuspended < maxActiveSessions))
            {
                for ( i = 0; i < numSuspended ; i++)
                {
                    sessionHandle = (MEDIA_SESSION_HANDLE) List_GetDataAtIndex (suspendedList, suspendedIndex);
                    pStopInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                              (MEDIA_SESSION_HANDLE) sessionHandle);

                    if (!pStopInstruction) {

                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }

                    pInstructionList->Add ((void *) pStopInstruction);


                    pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                   sessionHandle);
                    if (!pStartInstruction)
                    {
                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }
                    pInstructionList->Add (pStartInstruction);

                    suspendedIndex++;
                }
            }
#endif
            if(numQueued)
            {
                sessionHandle = (MEDIA_SESSION_HANDLE) List_GetDataAtIndex (queuedList, queuedIndex);
                numQueued --;
                queuedIndex++;
            }
            else if(numRetryFailed)
            {
                sessionHandle = (MEDIA_SESSION_HANDLE) List_GetDataAtIndex (retryFailedList, retryIndex);
                numRetryFailed --;
                retryIndex++;
            }
            else
            {
                break;
            }

            pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                         sessionHandle);
            if (!pStartInstruction)
            {
                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }
            pInstructionList->Add (pStartInstruction);

        }

    } while (FALSE);

    if (stat) {

        for (pStartInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetFirst (); pStartInstruction;
                     pStartInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetNext ())
        {
            free (pStartInstruction);
        }
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (queuedList)
        List_Delete (queuedList);
    if (activeList)
        List_Delete (activeList);
    if (retryFailedList)
        List_Delete (retryFailedList);
#ifdef ENABLE_SYNC_AND_GO
    if (suspendedList)
    {
        List_Delete (suspendedList);
    }
#endif
    return stat;
}

MSP_STATUS CAutomaticScheduler::HandleUserStartSession (SCHEDULER_EVENT *pEvent,
                                                        CList *pManagedSessionsList,
                                                        CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    List activeList = NULL;
#ifdef ENABLE_SYNC_AND_GO
    List suspendedList = NULL;
#endif
    int numActiveSessions = 0, maxActiveSessions = 0,numSuspended = 0 ,numCurrentActiveSession = 0;
    CMediaSession *pStartSession = NULL, *pActiveSession = NULL;
    SCHEDULER_INSTRUCTION *pStopInstruction = NULL, *pStartInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    CMediaSessionView *pView;

    do {

        // Rules:
        // ------
        //
        // 1. If active sessions is less than max permitted, simply start the user
        //    specified session.
        // 2. Otherwise, the active session with the highest list position to be stopped
        //    prior to starting user specifed session.
        //

        maxActiveSessions = (CMediaSessionMgr::GetInstance ())->GetMaxActiveSessions (pEvent->session_type);

        activeList = List_New ();

        if (!activeList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }


        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_activeViewHandle;
        pView->SetSessionType (pEvent->session_type);
        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_activeViewHandle,
                                                                        pManagedSessionsList,
                                                                        activeList);
        if (stat)
            break;

        numActiveSessions = List_GetNumberOfItems (activeList);
#ifdef ENABLE_SYNC_AND_GO
        suspendedList = List_New ();

        if (!suspendedList)
        {
            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_suspendedViewHandle;
        pView->SetSessionType (pEvent->session_type);
        pView->SetFilterData(E_SUSPEND_REASON_DECODER_UNAVAILABLE);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_suspendedViewHandle,
                                                                        pManagedSessionsList,
                                                                        suspendedList);
        if (stat)
        {
            break;
        }

        numSuspended = List_GetNumberOfItems (suspendedList);
#endif
        numCurrentActiveSession = numActiveSessions + numSuspended;
        if (numCurrentActiveSession == maxActiveSessions) {

            pActiveSession = (CMediaSession *) List_GetFirst (activeList);

            pStopInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                    (MEDIA_SESSION_HANDLE) pActiveSession);

            if (!pStopInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add ((void *) pStopInstruction);
        }

        pStartSession = (CMediaSession *) pEvent->session_handle;

        pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                 (MEDIA_SESSION_HANDLE) pStartSession);

        if (!pStartInstruction) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        pInstructionList->Add ((void *) pStartInstruction);

    } while (FALSE);

    if (stat) {

        free (pStartInstruction);
        free (pStopInstruction);
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (activeList)
        List_Delete (activeList);
#ifdef ENABLE_SYNC_AND_GO
    if (suspendedList)
    {
        List_Delete (suspendedList);
    }
#endif

    return stat;
}

MSP_STATUS CAutomaticScheduler::HandleModeChange (SCHEDULER_EVENT *pEvent,
                                                  CList *pManagedSessionsList,
                                                  CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;
    List activeList = NULL;
#ifdef ENABLE_SYNC_AND_GO
    List suspendedList = NULL;
#endif
    int i, numActiveSessions = 0, maxActiveSessions = 0,numSuspended = 0 ,numCurrentActiveSession = 0 ;
    CMediaSession *pSession = NULL;
    SCHEDULER_INSTRUCTION *pInstruction = NULL;
    BOOL currResumeOrder = FALSE, includeResumeOrder = TRUE;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    CMediaSessionView *pView;

    do {

        // Rules:
        // ------
        // 1. When put in automatic mode, we should pick and start the queued
        //    sessions if number of active sessions is less than maximum active sessions.
        // 2. If active sessions are present, we should ensure that they are below
        //    the max permitted active sessions limit.

        activeList = List_New ();

        if (!activeList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type that we need
        pView = (CMediaSessionView *) m_activeViewHandle;
        pView->SetSessionType (pEvent->session_type);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_activeViewHandle,
                                                                        pManagedSessionsList,
                                                                        activeList);
        if (stat)
            break;


        numActiveSessions = List_GetNumberOfItems (activeList);

        maxActiveSessions = (CMediaSessionMgr::GetInstance ())->GetMaxActiveSessions (pEvent->session_type);
#ifdef ENABLE_SYNC_AND_GO
        suspendedList = List_New ();

        if (!suspendedList)
        {
            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        // set view's filter data to session type we need
        pView = (CMediaSessionView *) m_suspendedViewHandle;
        pView->SetSessionType (pEvent->session_type);
        pView->SetFilterData(E_SUSPEND_REASON_DECODER_UNAVAILABLE);

        stat = (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (m_suspendedViewHandle,
                                                                        pManagedSessionsList,
                                                                        suspendedList);
        if (stat)
        {
            break;
        }

        numSuspended = List_GetNumberOfItems (suspendedList);
#endif
        numCurrentActiveSession = numActiveSessions + numSuspended;
        if (numCurrentActiveSession == maxActiveSessions)
            break;

        (CMediaSessionMgr::GetInstance ())->GetProperty (
                                                       E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER,
                                                       &currResumeOrder);

        if (numActiveSessions < maxActiveSessions) {

            // Follow the same logic as "Complete session" handler
            // to pick the next session to start.
            (CMediaSessionMgr::GetInstance ())->SetProperty (
                                                            E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER,
                                                            &includeResumeOrder);

            stat = HandleCompleteSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);

            (CMediaSessionMgr::GetInstance ())->SetProperty (
                                                            E_MSP_PROP_SCHED_POLICY_INCLUDE_RESUME_ORDER,
                                                            &currResumeOrder);
            break;
        }

        for (i = 0; i < (numActiveSessions - maxActiveSessions); i++) {

            pSession = (CMediaSession *) List_GetDataAtIndex (activeList, i);

            if (!pSession)
                break;

            pInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                 (MEDIA_SESSION_HANDLE) pSession);

            if (!pInstruction) {

                stat = MSP_STATUS_ALLOC_FAILED;
                break;
            }

            pInstructionList->Add (pInstruction);
        }


    } while (FALSE);

    if (stat) {

        for (pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetFirst (); pInstruction;
             pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetNext ())
            free (pInstruction);

        pInstructionList->Clear ();

        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (activeList)
        List_Delete (activeList);
#ifdef ENABLE_SYNC_AND_GO
    if (suspendedList)
    {
        List_Delete (suspendedList);
    }
#endif

    return stat;

}

MSP_STATUS CAutomaticScheduler::HandleReorderSession (SCHEDULER_EVENT *pEvent,
                                                      CList *pManagedSessionsList,
                                                      CList *pSchedulerInstructionList)
{
    int i;
    MSP_STATUS stat = MSP_STATUS_OK;
    List reorderList = NULL;
    REORDER_PARAMS *pReorderParams;
    int highlightPosn;
    BOOL isHighlightActive;
    BOOL isHighlightSuspended;
    MEDIA_SESSION_STATE state;
    CMediaSession *pSession, *pHighlightSession;
    SCHEDULER_INSTRUCTION *pStopInstruction = NULL, *pStartInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];

    do {

        // Rules:
        // ------
        // 1. When session is promoted over an active session(s), the active session with the
        //    higher list position is chosen to be deferred and the session being
        //    promoted is started.
        // 2. When an active session is demoted over a queued session(s), the session with
        //    the lowest list position is chosen to be started and the demoted session is
        //    deferred.
        //    (Not sure whether this is right when we have queued sessions ahead of the currently
        //    active session in the queue.)
        // 3. If session is not active and none of the sessions being promoted over / demoted
        //    under are active, do nothing.

        pReorderParams = (REORDER_PARAMS *) pEvent->data;
        pHighlightSession = (CMediaSession *) pEvent->session_handle;

        reorderList = List_New ();

        if (!reorderList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        stat =  (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (pReorderParams->view_handle,
                                                                         pManagedSessionsList,
                                                                         reorderList);
        if (stat)
            break;

        highlightPosn = List_Find (reorderList, (void *) pHighlightSession);

        stat = pHighlightSession->GetProperty (E_SESSION_PROP_STATE, &state);

        if (stat)
            break;

        isHighlightActive  = (E_SESSION_STATE_ACTIVE == state)? TRUE:FALSE;
        isHighlightSuspended = (E_SESSION_STATE_SUSPENDED == state)? TRUE:FALSE;

        switch (pReorderParams->type) {

            case E_REORDER_TYPE_PROMOTE:

                // We don't need to do anything if session is already active.

                if (isHighlightActive)
                    break;

                for (i = 1; i <= (int) pReorderParams->steps; i++) {

                    pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn - i));

                    pSession->GetProperty (E_SESSION_PROP_STATE, &state);

                    if (state != E_SESSION_STATE_ACTIVE)
                        continue;

                    pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                             (MEDIA_SESSION_HANDLE) pSession);

                    if (!pStopInstruction) {

                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }

                    if(!isHighlightSuspended)
                    {
                        pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                                 (MEDIA_SESSION_HANDLE) pHighlightSession);

                        if (!pStartInstruction) {

                            stat = MSP_STATUS_ALLOC_FAILED;
                            break;
                        }
                    }

                    break;
                }

                break;

            case E_REORDER_TYPE_DEMOTE:

                // We don't need to do anything if session is already inactive.

                if (!isHighlightActive)
                    break;

                for (i = 1; i <= (int) pReorderParams->steps; i++) {

                    pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn + i));

                    pSession->GetProperty (E_SESSION_PROP_STATE, &state);

                    if (state != E_SESSION_STATE_QUEUED)
                        continue;

                    pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                             (MEDIA_SESSION_HANDLE) pHighlightSession);

                    if (!pStopInstruction) {

                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }

                    pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                            (MEDIA_SESSION_HANDLE) pSession);

                    if (!pStartInstruction) {

                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }

                    break;
                }

                break;
        }

        if (stat)
            break;

        if (pStopInstruction)
            pInstructionList->Add ((void *) pStopInstruction);
        if (pStartInstruction)
            pInstructionList->Add ((void *) pStartInstruction);

    } while (FALSE);

    if (stat) {

        free (pStartInstruction);
        free (pStopInstruction);
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (reorderList)
        List_Delete (reorderList);

    return stat;
}

#ifdef ENABLE_SYNC_AND_GO
MSP_STATUS CAutomaticScheduler::HandleReorderTranscodeSession (SCHEDULER_EVENT *pEvent,
                                                      CList *pManagedSessionsList,
                                                      CList *pSchedulerInstructionList)
{
    int i;
    MSP_STATUS stat = MSP_STATUS_OK;
    List reorderList = NULL;
    REORDER_PARAMS *pReorderParams;
    int highlightPosn = 0;
    BOOL isActiveSessionAlreadyStop = FALSE;
    MEDIA_SESSION_STATE highlightPositionSessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_STATE desirePositionSessionState = E_SESSION_STATE_UNDEF;
    MEDIA_SESSION_STATE state = E_SESSION_STATE_UNDEF;
    CMediaSession *pSession = NULL, *pHighlightSession = NULL;
    SCHEDULER_INSTRUCTION *pStopInstruction = NULL, *pStartInstruction = NULL, *pInstruction = NULL;
    CList *pInstructionList = &pSchedulerInstructionList[pEvent->session_type];
    int numReorderSteps = 0;

    do {

        /*
        // Rules:
        // ------
        // 1. When session is promoted over an active session(s) or suspended session(s) the
        //    session with the higher list position is chosen to be deferred and the session being
        //    promoted is started.
        // 2. When an active session is demoted over a queued session(s)or suspended session(s)
        //    the session with the lowest list position is chosen to be started and the demoted session is
        //    deferred.
        //    (Not sure whether this is right when we have queued sessions ahead of the currently
        //    active session in the queue.)
        // 3. If session is not active and none of the sessions being promoted over / demoted
        //    under are active, do nothing.

        */

        pReorderParams = (REORDER_PARAMS *) pEvent->data;
        numReorderSteps = (int) pReorderParams->steps;
        pHighlightSession = (CMediaSession *) pEvent->session_handle;

        reorderList = List_New ();

        if (!reorderList) {

            stat = MSP_STATUS_ALLOC_FAILED;
            break;
        }

        stat =  (CMediaSessionViewMgr::GetInstance ())->GetSessionsList (pReorderParams->view_handle,
                                                                         pManagedSessionsList,
                                                                         reorderList);
        if (stat)
            break;

        highlightPosn = List_Find (reorderList, (void *) pHighlightSession);


        stat = pHighlightSession->GetProperty (E_SESSION_PROP_STATE, &highlightPositionSessionState);

        if (stat)
            break;


        switch (pReorderParams->type) {


            case E_REORDER_TYPE_PROMOTE:

                /*Do Nothing if desired position session state is same as highlight position session state
                For Ex: [I1:A1,I2:A2]--> move A2 to A1 , [I1:S1,I2:S2]--> move S2 to S1 or [I1:Q1,I2:Q2]--> move Q2 to Q1
                where I1 is desire position and I2 highlight position.
                And Do nothing if desired and highlihted position session state is Scheduled.
                */
                pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn - numReorderSteps));
                pSession->GetProperty (E_SESSION_PROP_STATE, &desirePositionSessionState);

                if((desirePositionSessionState == highlightPositionSessionState) ||
                    (desirePositionSessionState == E_SESSION_STATE_SCHEDULED) ||
                    (highlightPositionSessionState == E_SESSION_STATE_SCHEDULED))
                {
                    break;
                }

                /*Case 1: [I1:A1,I2:S2]--> move I2 to I1 --> In this case A1 will deffer and moves to position I2,
                  S2 will moves to I1 and S2 will starts at position I1.
                  Case 2: [I1:A1,I2:A2,I3:Q3]--> move I3 to I1 --> In this case A2 will deffer and moves to I3,
                  A1 will change position to I2,Q3 moves to A1 and Q3 starts at position I1
                  Case 3: [I1:S1,I2:S2,I3:Q3]--> move I3 to I1 --> In this case S2 will deffer and moves to position I3,
                  S1 will deffer and moves to position I2 and Q3 will moves to I1 and Q3 will starts at position I1
                  Case 4: [I1:A1,I2:S2,I3:Q3]--> move I3 to I1 --> In this case S2 will deffer and moves to position I3,
                  A1 will deffer and moves to position I2 ,Q3 moves to I1 and starts at position I1
                  and Q3 is started at position 0*/

                for (i = 1; i <= numReorderSteps; i++)
                {
                    pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn - i));

                    pSession->GetProperty (E_SESSION_PROP_STATE, &state);

                    if(state == E_SESSION_STATE_ACTIVE && !isActiveSessionAlreadyStop)
                    {
                        pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStopInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStopInstruction);
                            isActiveSessionAlreadyStop = TRUE;
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                            break;
                        }
                        break;
                    }
                    else  if (state == E_SESSION_STATE_SUSPENDED)
                    {
                        pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                         (MEDIA_SESSION_HANDLE) pSession);
                        if (pStopInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStopInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                            break;
                        }
                    }

                }

                if((stat == MSP_STATUS_OK) && (E_SESSION_STATE_SUSPENDED == highlightPositionSessionState))
                {
                    pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                                (MEDIA_SESSION_HANDLE) pHighlightSession);
                    if (pStopInstruction != NULL)
                    {
                        pInstructionList->Add ((void *) pStopInstruction);
                    }
                    else
                    {
                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }
                }

                /*Start highlighted session*/
                if((stat == MSP_STATUS_OK))
                {
                     pStartInstruction = GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                                 (MEDIA_SESSION_HANDLE) pHighlightSession);

                    if (pStartInstruction != NULL)
                    {
                        pInstructionList->Add ((void *) pStartInstruction);
                    }
                    else
                    {
                        stat = MSP_STATUS_ALLOC_FAILED;
                        break;
                    }
                }

                break;

            case E_REORDER_TYPE_DEMOTE:

                /*Do Nothing if desired position session state is same as highlight position session state
                For Ex: [I1:A1,I2:A2]--> move A1 to A2 , [I1:S1,I2:S2]--> move S1 to S2 or [I1:Q1,I2:Q2]--> move Q1 to Q2
                where I1 is highlight position and I2 is desire position.
                And Do nothing if desired and highlihted position session state is Scheduled.
                */
                pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn + numReorderSteps));
                pSession->GetProperty (E_SESSION_PROP_STATE, &desirePositionSessionState);
                if((desirePositionSessionState == highlightPositionSessionState) ||
                    (desirePositionSessionState == E_SESSION_STATE_SCHEDULED) ||
                    (highlightPositionSessionState == E_SESSION_STATE_SCHEDULED))
                {
                    break;
                }

                /*Case 1: [I1:A1,I2:S2]--> move I1 to I2 --> In this case A1 will deffer and moves to position I2,
                  S2 will starts at position I1.
                  Case 2: [I1:A1,I2:A2,I3:Q3]--> move I1 to I3 --> In this case A1 will deffer and moves to I3,
                  A2 will defer and start at position I1,Q3 moves to  position I2.
                  Case 3: [I1:S1,I2:S2,I3:Q3]--> move I1 to I3 --> In this case S1 will deffer and moves to position I3,
                  S2 will deffer and start at position I1 and Q3 will moves I2.
                  Case 4: [I1:A1,I2:S2,I3:Q3]--> move I1 to I3 --> In this case A1 will deffer and moves to I3,
                  S2 will deffer  and start at position I1 ,Q3 moves to I2.
                  and Q3 is started at position 0*/

                pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                         (MEDIA_SESSION_HANDLE) pHighlightSession);

                if (pStopInstruction != NULL)
                {
                    pInstructionList->Add ((void *) pStopInstruction);
                }
                else
                {
                    stat = MSP_STATUS_ALLOC_FAILED;
                    break;
                }

                if(E_SESSION_STATE_SUSPENDED == desirePositionSessionState)
                {
                        pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStopInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStopInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                        }
                        pStartInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStartInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStartInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                        }
                        break;
                }

                for (i = 1; i <= numReorderSteps; i++) {

                    pSession = (CMediaSession *) List_GetDataAtIndex (reorderList, (highlightPosn + i));

                    pSession->GetProperty (E_SESSION_PROP_STATE, &state);

                    if(state == E_SESSION_STATE_QUEUED)
                    {
                        pStartInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStartInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStartInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                            break;
                        }
                        break;
                    }
                    else if((state == E_SESSION_STATE_SUSPENDED) &&
                            ((E_SESSION_STATE_SUSPENDED != highlightPositionSessionState) ||
                            ((E_SESSION_STATE_ACTIVE != highlightPositionSessionState))))
                    {

                        pStopInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_DEFER_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStopInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStopInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                        }

                        pStartInstruction =  GenerateInstruction (E_SCHEDULER_INSTRUCTION_TYPE_START_SESSION,
                                                           (MEDIA_SESSION_HANDLE) pSession);
                        if (pStartInstruction != NULL)
                        {
                            pInstructionList->Add ((void *) pStartInstruction);
                        }
                        else
                        {
                            stat = MSP_STATUS_ALLOC_FAILED;
                        }
                    }
                }

                break;
        }

    } while (FALSE);

    if (stat)
    {
        for (pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetFirst (); pInstruction;
                     pInstruction = (SCHEDULER_INSTRUCTION *) pInstructionList->GetNext ())
        {
            free (pInstruction);
        }
        pInstructionList->Clear ();
        Log (E_LEVEL_SEVERE, "Error %d occured in scheduler while handling %d !!!",
             stat, pEvent->event_type);
    }

    if (reorderList)
        List_Delete (reorderList);

    return stat;
}
#endif /*ENABLE_SYNC_AND_GO*/

MSP_STATUS CAutomaticScheduler::ProcessEvent (SCHEDULER_EVENT *pEvent,
                                              CList *pManagedSessionsList,
                                              CList *pSchedulerInstructionList)
{
    MSP_STATUS stat = MSP_STATUS_OK;

    do {

        switch (pEvent->event_type) {

        case E_SCH_EVT_TYPE_ADD_SESSION:
            stat = HandleAddSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_SUSPEND_SESSION:
            stat = HandleSuspendSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_COMPLETE_SESSION:
            stat = HandleCompleteSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_USER_START_SESSION:
            stat = HandleUserStartSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_REORDER_SESSION:
#ifdef ENABLE_SYNC_AND_GO
            if(E_TRANSCODE_MEDIA_SESSION == pEvent->session_type)
            {
                stat = HandleReorderTranscodeSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            }
            else
#endif
                stat = HandleReorderSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_MODE_CHANGE:
            stat = HandleModeChange (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        case E_SCH_EVT_TYPE_DISABLE_SESSION:
            stat = HandleDisableSession (pEvent, pManagedSessionsList, pSchedulerInstructionList);
            break;
        default:
            break;
        }

    } while (FALSE);

    return stat;
}
