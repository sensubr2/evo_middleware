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
    *  File Name            :   cmediasessionmgr.hpp
    *  Author               :   R.Vijay
    *  Originated           :   14/05/2007
    *
    *  Description          :   Definition of class CMediaSessionMgr.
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

#ifndef CMEDIASESSIONMGR_HPP
#define CMEDIASESSIONMGR_HPP

#include "msp.h"
#include "mspinc.h"
#include "cmsphelper.hpp"
#include "cmediasession.hpp"
#include "cmediasessionview.hpp"
#include "cmediasessionfactory.hpp"
#include "cmediasessionviewmgr.hpp"
#include "cmediasessioneventmgr.hpp"
#include "cmediasessioncahelper.hpp"
#include "cmediasessionalarmmgr.hpp"
#include "cmediasessionnwmonitor.hpp"
#include "cmediasessionscheduler.hpp"
#include "cmediasessioncontextmgr.hpp"
#include "cmediasessionnotificationmgr.hpp"

#ifdef ENABLE_EMD
#include"dp_xtvutil.h"
#include"pvrquery.h"
#endif

#define DEFAULT_MAX_ACTIVE_DLD_SESSIONS                     (1)
#define DEFAULT_RETRY_COUNT                                 (5)
#define DEFAULT_RETRY_TIME_INTERVAL                         (10 * MILLI_PER_SEC)
#define DEFAULT_DLD_PRG_BYTE_GRANULARITY                    (100 * KILO_BYTE)
#define DEFAULT_DLD_PRG_MIN_NOTIFY_TIME_INTERVAL            (2 * MILLI_PER_SEC)
#define DEFAULT_DLD_PRG_MAX_NOTIFY_TIME_INTERVAL            (10 * MILLI_PER_SEC)
#define DEFAULT_DLD_MULTIPLE_SERVERS                        (TRUE)
#define DEFAULT_DLD_INC_RESUME_ORDER                        (TRUE)
#define DEFAULT_DLD_INC_RETRY_FAILED                        (TRUE)
#define DEFAULT_DELAY_AFTER_MAX_RETRIES                     (0)     //CQ1118985
#ifdef MAX_NUMBER_OF_TRANSCODER_SESSIONS
#define DEFAULT_MAX_ACTIVE_TRANSCODE_SESSIONS               MAX_NUMBER_OF_TRANSCODER_SESSIONS
#else
#define DEFAULT_MAX_ACTIVE_TRANSCODE_SESSIONS               (1)
#endif

#ifdef MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#define DEFAULT_MAX_ACTIVE_TRANSFER_SESSIONS                MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#else
#define DEFAULT_MAX_ACTIVE_TRANSFER_SESSIONS                (1)
#endif

/*In booting scenario time available notification comes to MSP and then to XTV, so MSP starts transcode to disk by calling XTV,
XTV sets the alarm for 5 seconds to handle PMT timeout for trancode to disk, while setting the alarm xtv is not having time,
XTV receives the time available notification after the alarm srt, so the alarm set for 5 seconds expires in 30 to 40 milli seconds,
so XTV thinks it as a PMT timeout and transcode to disk is getting failed. XTV Alarm is based on the system time,so we are fixing
this by setting a minimum of 5 seconds timer in MSP to start the transocde to disk after time is available which gives enough time
for XTV to receive the time available notification.*/
#define TRANSCODE_RESUME_MINIMUM_DELAY                      5000

class CMediaSessionMgr : public CLoggedObject {

    MSP_STATUS                      m_initStatus;
    CList                           m_managedSessions[MAX_MEDIA_SESSION_TYPES];
    CMutex                          m_sessionMgrMutex;
    CMediaSessionScheduler          *m_pScheduler;
    MSP_VIEW_HANDLE                 m_deferredViewHandle;
    CList                           m_schedulerInstructionList[MAX_MEDIA_SESSION_TYPES];
    BOOL                            m_isBusy;
    MSP_VIEW_HANDLE                 m_activeSessionsViewHandle;

    // MSP Download Settings (to be made a part of INI file)
    // Add a configuration manager that can be used for both
    // internal & external global properties.

    ULONG                           m_maxActiveDldSessions;
    ULONG                           m_retryCount;
    ULONG                           m_retryTimeInterval;
    CDL_PROGRESS_PARAMS             m_dldProgressParams;
    MSP_MODE                        m_mspMode;
    BOOL                            m_dldSessionsAllowed;
    MSP_DISABLE_REASON              m_dldDisableReason;
    BOOL                            m_dldMultipleServers;
    UBYTE                           m_dldPasUrl[MAX_PAS_URL_LENGTH];
    UBYTE                           m_dldUrlSuffix[MAX_DLD_URL_SUFFIX_LEN];
    BOOL                            m_dldIncludeResumeOrder;
    MSP_RETRY_POLICY                m_retryPolicy;
    BOOL                            m_dldIncRetryFailed;
    ULONG                           m_dldDelayAfterMaxRetry; //CQ1118985 - used for Delay after max retry completed.
    BOOL                            m_isPDLBusy;
    BOOL                            m_isTranscodeBusy;
    BOOL                            m_isTransferBusy;
    BOOL                            m_isAbrVodDldBusy;
    BOOL                            m_updateListPositionsOnStart;
#if(defined ENABLE_TWO_STEP_INIT || defined ENABLE_HDD_EXTENDER_SUPPORT)
    XINIT_STOP_DEVICE_REASON        m_devStopReason;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE  m_deviceHandle;
#endif
#ifdef ENABLE_SYNC_AND_GO
    MSP_DISABLE_REASON              m_transcodeDisableReason;
    ULONG                           m_maxActiveTranscodeSessions;
    BOOL                            m_transcodeSessionsAllowed;
    BOOL                            m_transferSessionsAllowed;
    MSP_DISABLE_REASON              m_transferDisableReason;
    ULONG                           m_maxActiveTransferSessions;
    ULONG                           m_catalogUpdateTimerInterval;
    BOOL                            m_catalogUpdateTimerSet;
    BOOL                            m_IsTranscodeSessionsStartAlarmSet;
    BOOL                            m_enableAlarmForTranscodeSessionsStart;
    ULONG                           m_transcodeResumeDelay;
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
    BOOL                            m_AbrVoddldSessionsAllowed;
    MSP_DISABLE_REASON              m_AbrVoddldDisableReason;
#endif

    CMediaSessionMgr ();

    void InitDefaultConfigurationValues (void);

    MSP_STATUS CreateAndLoadSessions (void);
    MSP_STATUS UpdateSessionsState (MEDIA_SESSION_TYPE session_type);

    MSP_STATUS AddDownloadSession (MEDIA_SESSION_HANDLE sessionHandle,
                                   const SESSION_INIT_INFO *pInitParams,
                                   SESSION_INIT_TYPE initType);

    MSP_STATUS AddToManagedList (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS AddToDeferredList (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS RemoveFromDeferredList (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS UpdatePositionsInCatalog (MEDIA_SESSION_TYPE sessionType);

    void ClearDisabledSessionsStartInstructions (MEDIA_SESSION_TYPE sessionType);

    MSP_STATUS ExecuteSchedulerInstructions (MEDIA_SESSION_TYPE sessionType);

    void EnableSessions (MEDIA_SESSION_TYPE sessionType);

    void DisableSessions (MEDIA_SESSION_TYPE sessionType,
                          MSP_DISABLE_REASON reason);

    void ReconfigureSessions (MEDIA_SESSION_TYPE sessionType);

    MSP_STATUS HandleAsyncStarted (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS HandleAsyncStopped (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS HandleSessionError (MEDIA_SESSION_HANDLE sessionHandle,
                                   SESSION_ERROR_TYE errType,
                                   MSP_DISABLE_REASON reason);

    MSP_STATUS HandleSessionCompleted (MEDIA_SESSION_HANDLE sessionHandle,
                                       BOOL runScheduler);

    MSP_STATUS ProcessSessionMgrEvents (MEDIA_SESSION_EVENT *pEvent);

    void RunScheduler (void);

    MSP_STATUS AddTranscodeSession (MEDIA_SESSION_HANDLE sessionHandle,
                                    const SESSION_INIT_INFO *pInitParams,
                                    SESSION_INIT_TYPE initType);

    MSP_STATUS AddTransferSession (MEDIA_SESSION_HANDLE sessionHandle,
                                   const SESSION_INIT_INFO *pInitParams,
                                   SESSION_INIT_TYPE initType);

    ULONG FindListPosition (CMediaSession *pAddSession,const
                            SESSION_INIT_INFO *pInitParams);

    BOOL IsRecordEventReadyForTranscode (XPROGHANDLE srcProgHandle,
                                         XPROGHANDLE transformProgHandle);

    BOOL IsDownloadEventReadyForTranscode (XPROGHANDLE srcProgHandle,
                                           XPROGHANDLE transformProgHandle);

    BOOL IsEventPPV (XPROGHANDLE progHandle);

    BOOL IsContentReadyForTranscode (XPROGHANDLE srcProgHandle,
                                     XPROGHANDLE transformProgHandle);

    MEDIA_SESSION_TYPE GetSessionTypeFromSessionQueryType (MEDIA_SESSION_QUERY_TYPE session_query_type);

    void GetQueryTypeFromSessionType  (MEDIA_SESSION_TYPE sessionType,
                                       MEDIA_SESSION_QUERY_TYPE *queryType);

    void DisableDownloadSessions (MSP_DISABLE_REASON reason);

    void DisableAbrVodDownloadSessions (MSP_DISABLE_REASON reason);

    void DisableTranscodeSessions (MSP_DISABLE_REASON reason);

    void DisableTransferSessions (MSP_DISABLE_REASON reason);

    void DisableRelevantSessions (MSP_DISABLE_REASON reason);

    void EnableTranscodeSessions (void);

    void EnableDownloadSessions (void);

    void EnableTransferSessions (void);

    void EnableAllSessions (void);

    void EnableAbrVodDownloadSessions(void);

    void EnableRelevantSessions (MSP_ENABLE_REASON reason);

    MSP_STATUS CreateTranscodeSession (XPROGHANDLE progHandle);

    MSP_STATUS CreateDownloadSession (XPROGHANDLE progHandle);

#ifdef ENABLE_EMD
    MSP_STATUS CreateDownloadSession (XPROGRAM_ID programId);
#endif

    MSP_DISABLE_REASON GetCurrentDisableReason (void);

    void RunScheduler (MEDIA_SESSION_TYPE sessionType,
                       BOOL isSessionsAllowed);

    void HandleRemoveSessionInGroups(MEDIA_SESSION_EVENT *mspEvent);

    void SetIsBusyStatus (MEDIA_SESSION_TYPE sessionType, BOOL* isBusy);

    MSP_STATUS HandleTransformItemFailed (XPROGHANDLE progHandle,
                                          TRANSCODE_ERROR_REASON reason,
                                          BOOL runScheduler);

    void HandlePropertyUpdateForRecordEvent (XPROGHANDLE progHandle);

    void HandlePropertyUpdateForDownloadEvent (XPROGHANDLE progHandle);

    void HandleSessionAlarmEventForTranscode (XPROGHANDLE progHandle);


    MSP_STATUS CreateSession (XPROGHANDLE progHandle);

#ifdef ENABLE_EMD
    MSP_STATUS CreateSession (XPROGRAM_ID programId);

    MSP_STATUS CreateTranscodeSession (XPROGRAM_ID transId);

    MSP_STATUS HandleTransformItemFailed (MEDIA_SESSION_HANDLE sessionHandle,
                                      TRANSCODE_ERROR_REASON reason,
                                      BOOL runScheduler);

#ifdef ENABLE_SYNC_AND_GO
    void UpdateTranscodeBookingStatus(MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsEventPPV (XPROGRAM_ID srcPrgId);

    BOOL IsRecordEventReadyForTranscode (MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsDownloadEventReadyForTranscode(MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsContentReadyForTranscode(MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsEventSideloadable(MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsEventDurationEnded (MEDIA_SESSION_HANDLE sessionHandle);

    BOOL IsSourceMarkedFailed (MEDIA_SESSION_HANDLE sessionHandle);
#endif /*ENABLE_SYNC_AND_GO*/
#endif /* ENABLE_EMD */

#ifdef FEATURE_VOD_DLD_SUPPORT
    MSP_STATUS AddAbrVodDldSession (MEDIA_SESSION_HANDLE sessionHandle,
                                   const SESSION_INIT_INFO *pInitParams,
                                   SESSION_INIT_TYPE initType);
   MSP_STATUS CreateAbrDownloadSession (XPROGRAM_ID program_id);
#endif

    BOOL IsEventDurationEnded (XPROGHANDLE srcProgHandle,
                               XPROGHANDLE transformProgHandle);

    void UpdateTranscodeBookingStatus (XPROGHANDLE transformProgHandle);

    void CheckItemsAreReadyForTranscoding (void);

    void SetAlarm (CTime time, XPROGHANDLE transformProgHandle);

    BOOL IsSourceMarkedFailed (XPROGHANDLE srcProgHandle,
                               XPROGHANDLE transformProgHandle);

    void DestroyAllSessions (void);

    void GetActiveToTop (CMediaSession *currentSession,
                            MEDIA_SESSION_TYPE sessionType);
    BOOL IsEventSideloadable(XPROGHANDLE srcProgHandle,
                             XPROGHANDLE transformProgHandle);
#ifdef ENABLE_DRM_SUPPORT
    void ConvertSacStatusToDisableReason (SAC_STATUS status,
                                          MSP_DISABLE_REASON *reason);
#endif
    void SetCatalogUpdateTimer (void);

    void HandleCatalogUpdateTimerMsg (void);

    void SetAlarmToEnableTranscodeSessions (void);

    void HandleXSetupPropertyUpdate (void);

    void HandleSessionStartError (void);

    MSP_STATUS GetNumScheduledSessions (ULONG *numScheduledSessions,
                                        MEDIA_SESSION_TYPE sessionType);

    public:

    MSP_STATUS Init (void);

    static CMediaSessionMgr* GetInstance (void);

    MSP_DISABLE_REASON GetReasonToDisableDownloads (void);

    MSP_DISABLE_REASON GetReasonToDisableAbrVodDownloads (void);

    MSP_DISABLE_REASON GetReasonToDisableTranscode (void);

    MSP_DISABLE_REASON GetReasonToDisableTransfer (void);

    ULONG GetMaxActiveSessions (MEDIA_SESSION_TYPE sessionType);

    MSP_STATUS AddSession (MEDIA_SESSION_HANDLE sessionHandle,
                           SESSION_CONTEXT_HANDLE sessionContextHandle,
                           const SESSION_INIT_INFO *pInitParams);

    MSP_STATUS StartSession (MEDIA_SESSION_HANDLE sessionHandle,
                             MEDIA_SESSION_START_OPTION startOption);

    MSP_STATUS StopSession (MEDIA_SESSION_HANDLE sessionHandle,
                            MEDIA_SESSION_SUSPEND_REASON suspendReason);

    MSP_STATUS RemoveSession (MEDIA_SESSION_HANDLE sessionHandle,
                              MEDIA_SESSION_DESTROY_OPTION destroyOption);

    MSP_STATUS RemoveQueuedSession (MEDIA_SESSION_HANDLE sessionHandle);

    MSP_STATUS ReorderSession (MEDIA_SESSION_HANDLE sessionHandle,
                               REORDER_PARAMS *pReorderParams);

    MSP_STATUS FindSession (MEDIA_SESSION_QUERY_INFO *pQueryInfo,
                            MEDIA_SESSION_HANDLE *pSessionHandle);

    BOOL IsValidSession (MEDIA_SESSION_HANDLE);

    MSP_STATUS GetProperty (MSP_PROPERTY mspProperty, PVOID value);

    MSP_STATUS SetProperty (MSP_PROPERTY mspProperty, PVOID value);

    MSP_STATUS GetMediaSessionProperty (MEDIA_SESSION_HANDLE sessionHandle,
                                        SESSION_PROPERTY sessionProp,
                                        PVOID value);

    MSP_STATUS SetMediaSessionProperty (MEDIA_SESSION_HANDLE sessionHandle,
                                        SESSION_PROPERTY sessionProp,
                                        PVOID value);

    MSP_STATUS ProcessEvents (MEDIA_SESSION_EVENT *pEvent);

    MSP_STATUS GetSessionList (MSP_VIEW_HANDLE viewHandle,
                               List sessList);

    MSP_STATUS GetNumActiveSessions(ULONG *numActiveSessions);

    MSP_STATUS StartSuspendedSessions (MSP_CLIENT_ID client_id,
                                       MEDIA_SESSION_SUSPEND_REASON suspend_reason);

    BOOL GetIsBusyStatus (MEDIA_SESSION_TYPE sessionType);

    void FindReorderTypeAndSteps(int initialPosn, int newPosn,
                                 REORDER_PARAMS *reorderParams);

    void SetDiskFreeSpaceThreshold (CMediaSession *pSession);

    void PrintQueue(MEDIA_SESSION_TYPE type);

    void DestroySessionAndRemoveEntryFromQueue (MEDIA_SESSION_HANDLE sessionHandle);

    void HandleCatalogPropertyUpdate (MEDIA_SESSION_CATALOG_UPDATE_LIST *pUpdateInfo);

};

#endif

