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
*  File Name            :   cdownloadsession.hpp
*  Author               :   R.Vijay
*  Originated           :   14/05/2007
*
*  Description          :   Definition of class CDownloadSession.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  May 14, 2007     1.00        Vijay           Initial version
*
******************************************************************************/

#ifndef CDOWNLOADSESSION_HPP
#define CDOWNLOADSESSION_HPP

#include "mspinc.h"
#include "cmediasession.hpp"

//TOC & metadata can be redirected individually as well,
//so increasing the redirect attempts from 5 to 10.
#define MAX_DOWNLOAD_REDIRECT_ATTEMPTS          (10)

// OECM file size will be max 64K..
// Heap size MSP_HEAP_SIZE defined in memhelper.c is increased
// to 164K from 100k to support this.
#define MAX_OECM_DATA_SIZE                      (65536)

class CDownloadSession : public CMediaSession {

    protected:

    SESSION_CONTEXT_HANDLE              m_contextHandle;
    XPROGRAM_ID                         m_progId;

#ifndef ENABLE_EMD
    XPROGHANDLE                         m_progHandle;
#endif
    IMPEXP_HANDLE                       m_importHandle;
    CDL_DOWNLOAD_STAGE                  m_downloadStage;
    XRCM_JOB_HANDLE                     m_rcmJobHandle;
    ULONG                               m_listPosn;
    ULONG                               m_resumeOrder;
    ULONG                               m_lastError;
    ULONG                               m_retryCount;
    MEDIA_SESSION_SUSPEND_REASON        m_suspendReason;
    XTIME                               m_startTime;
    ULONG                               m_sizeXferred;
    ULONG                               m_currXferRate;
    ULONG                               m_sessionResumeOrder;
    BOOL                                m_isToBeStarted;
    BOOL                                m_isToBeDeleted;
    BOOL                                m_isStopping;
    BOOL                                m_ctmXferInProgress;
    MSP_ALARM_HANDLE                    m_alarmHandle;
    CTM_SESSION_HANDLE                  m_ctmSessionHandle;
    CTM_SESSION_PARAMS_HANDLE           m_ctmSessionParamsHandle;
    CTM_TRANSFER_HANDLE                 m_ctmXferHandle;
    CTM_TRANSFER_PARAMS_HANDLE          m_ctmXferParamsHandle;
    CTM_LISTENER_REQUEST_PARAMS_HANDLE  m_ctmListenerParamsHandle;
    CTM_LISTENER_HANDLE                 m_ctmStateListenerHandle;
    CTM_LISTENER_HANDLE                 m_ctmProgressListenerHandle;
    char                                *m_redirectionURL;
    UBYTE                               m_redirectAttempts;
    ULONG                               m_contentSizeKB;
    FLM_CallbackVft                     m_flmVft;;
    ULONG                               m_flmHandle;
    FLM_CallbackObject                  m_flmCbObject;
    FLM_INFO_VALUE_LIST                 m_flmInfoList;
    FLM_OPTION_VALUE_LIST               m_flmOptList;
    FLM_OPTION_VALUE                    m_flmOptValue[MAX_FLM_OPT_SIZE];
    FLM_INFO_VALUE                      m_flmInfoValue[MAX_FLM_INFO_SIZE];
    BOOL                                m_isOecmDldComplete;
    char                                *m_oecmRedirectionURL;
    UBYTE                               *m_oecmData;
    ULONG                                m_oecmDataSize;
    BOOL                                m_isOecmFileXfered;
    XTIME                               m_activeDldStartTime;  /*ULive01926247*/
    XTIME                               m_activeDldEndTime;    /*ULive01926247*/
    ULONG                               m_activeDldRedirectCnt;/*ULive01926247*/
    ULONG                               m_activeDldRetryCnt;   /*ULive01926247*/
    /*Datatype is chosen to be XULONG w.r.t its source datatype form GetCatalogProperty() E_XCATALOG_PROP_PROGRAM_SIZE_KB*/
    XULONG                              m_activeDldContentXferStartSize;/*ULive01926247*/
    XULONG                              m_activeDldContentXferEndSize;/*ULive01926247*/
    void AddSuffixToURI(char *url);
    MSP_STATUS SelectStageToStart (void);
    MSP_STATUS HandleXferComplete (XRECORD_REASON completeReason);
    MSP_STATUS HandleInternalError (MSP_STATUS error, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);
    MSP_STATUS HandleError (ULONG error, MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);
    XRECORD_REASON GetErrorReason (XSTATUS error);
    SESSION_ERROR_TYE GetErrorType (XSTATUS error);

    void InvalidateActiveHandles ();
    MSP_STATUS CreateRCMJob ();
    MSP_STATUS ReserveDisk ();
    MSP_STATUS CreateCTMSession ();
    MSP_STATUS SetCTMListenerParams ();
    MSP_STATUS CreateImpExpSession ();
    MSP_STATUS PerformActiveCompletionCleanup (BOOL notify_summary_flag);/*ULive01926247*/
    MSP_STATUS FreeReservedDisk ();
    MSP_STATUS ReserveExtraDisk ();
    MSP_STATUS PopulateFLMOptList (void);
    void HandleDiskReservationFailure (void);
    MSP_STATUS SetOECMInfo (void);
    BOOL IsDelayedStartRequired (void);


    MSP_STATUS HandleInternalEvents (MEDIA_SESSION_EVENT *pEvent,
                                     MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleCTMProgressEvents (MEDIA_SESSION_EVENT *pEvent,
                                        MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);
    /* CR1490410 */
    void CheckAndResetPlaybackNotifedStatus(BOOL isReadyForPlayback,
                                            BOOL isReadyForPBNotified);

    void NotifyReadyForPBStatus(BOOL isReadyForPlayback, BOOL isReadyForPBNotified);

    void NotifyDownloadProgressEvent(void);
    void NotifyDownloadCompletionEvent(void);

    MSP_STATUS HandleCTMEvents (MEDIA_SESSION_EVENT *pEvent,
                                MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleIMPEXPEvents (MEDIA_SESSION_EVENT *pEvent,
                                   MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleFLMEvents (MEDIA_SESSION_EVENT *pEvent,
                                MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    public:

    CDownloadSession ();
    ~CDownloadSession ();

    void InitialiseFLMCBFunctions (void);

    MSP_STATUS Init (PVOID initParams);

    MSP_STATUS Start ();
    MSP_STATUS Stop ();

    MSP_STATUS ReloadConfigParams ();

    MSP_STATUS GetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS SetProperty (SESSION_PROPERTY propSession, PVOID value);

    MSP_STATUS ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS StartOecmFileTransfer (void);

    void ResetActiveDldParams(void);/*ULive01926247*/
    void NotifyActiveDownloadSummary(void);  /*ULive01926247*/
    ULONG GetActiveDldContentXferRate(void);/*ULive01926247*/
};

#endif

