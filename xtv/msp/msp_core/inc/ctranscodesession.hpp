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
*  Project Name         :   Transcoding
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   ctranscodesession.hpp
*  Author               :   Divya K.V.
*  Originated           :   28/06/2013
*
*  Description          :   Definition of class CTranscodeSession.
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date             Version     Author          Changes
*  ---------------------------------------------------------------------------
*  June 28, 2013        1.00        Divya K.V.          Initial version
*
******************************************************************************/

#ifndef CTRANSCODESESSION_HPP
#define CTRANSCODESESSION_HPP

#include "mspinc.h"
#include "cmediasession.hpp"

class CTranscodeSession : public CMediaSession {

    protected:

    SESSION_CONTEXT_HANDLE                 m_contextHandle;
    XPROGRAM_ID                            m_srcProgId;        // Source content prog_id
    XPROGRAM_ID                            m_transformProgId;  // Transcode content prog_id
    UBYTE                                  m_profileId;
    XPROGHANDLE                            m_srcProgHandle;
    XPROGHANDLE                            m_transformProgHandle;
    PLAYER_SESSION_HANDLE                  m_playerHandle;
    ULONG                                  m_listPosn;
    ULONG                                  m_resumeOrder;
    ULONG                                  m_lastError;
    MEDIA_SESSION_SUSPEND_REASON           m_suspendReason;
    XTIME                                  m_startTime;
    ULONG                                  m_sizeTranscoded;
    BOOL                                   m_isToBeStarted;
    BOOL                                   m_isToBeDeleted;
    BOOL                                   m_isStopping;
    MSP_ALARM_HANDLE                       m_alarmHandle;
    USHORT                                 m_contextId;
    TRANCODE_STATUS                        m_transcodeStatus;
    PLAYER_ERROR_REASON                    m_playerErrorReason;
    XTIME                                  m_activeTranscodeStartTime;  /*ULive01926247*/
    XTIME                                  m_activeTranscodeEndTime;    /*ULive01926247*/

    MSP_STATUS HandleSessionStartedEvent (MEDIA_SESSION_EVENT *pEvent,
                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStoppedEvent (MEDIA_SESSION_EVENT *pEvent,
                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartSuspendedEvent (MEDIA_SESSION_EVENT *pEvent,
                                                 MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartResumeEvent (MEDIA_SESSION_EVENT *pEvent,
                                              MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPlaySuspendedEvent  (MEDIA_SESSION_EVENT *pEvent,
                                                 MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPlayResumedEvent (MEDIA_SESSION_EVENT *pEvent,
                                              MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPlayErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                            MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStopErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                            MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPositionEvent (MEDIA_SESSION_EVENT *pEvent,
                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandlePlayerEvents (MEDIA_SESSION_EVENT *pEvent,
                                   MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);


    void InvalidateActiveHandles (void);

    MSP_STATUS CreateContextId (void);

    PLAYER_STOP_REASON GetPlayerStopReason (void);

    TRANSCODE_ERROR_REASON GetErrorReason (PLAYER_ERROR_REASON playerErrorReason);

    SESSION_ERROR_TYE GetErrorType (PLAYER_ERROR_REASON playerErrorReason);

    void HandleSessionError (MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    void ConvertPlayerErrorReasonToXstatus (PLAYER_ERROR_REASON reason,
                                            XSTATUS *xstatus);

    PLAYER_STOP_REASON GetStopReasonByPlayerErrReason (PLAYER_ERROR_REASON errReason);

    MSP_STATUS ConvertPlayerErrToMSPStatus (STATUS status);

    public:

    CTranscodeSession ();
    ~CTranscodeSession ();

    MSP_STATUS Init (PVOID initParams);

    MSP_STATUS Start ();
    MSP_STATUS Stop ();

    MSP_STATUS GetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS SetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS ProcessEvent (MEDIA_SESSION_EVENT *pEvent,
                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    void NotifyActiveTranscodeSummary(void);/*ULive01926247*/
};


#endif

