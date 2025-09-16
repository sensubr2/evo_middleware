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
*  Project Name         :   Sideloading
*  Task/Module Name     :   Media Session Provider (MSP)
*  File Name            :   ctransfersession.hpp
*  Author               :   Divya K.V.
*  Originated           :   28/06/2013
*
*  Description          :   Definition of class CTransfersession.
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

#ifndef CTRANSFERSESSION_HPP
#define CTRANSFERSESSION_HPP

#include "mspinc.h"
#include "cmediasession.hpp"

class CTransferSession : public CMediaSession {
    protected:

    SESSION_CONTEXT_HANDLE          m_contextHandle;
    PLAYER_SESSION_HANDLE           m_playerHandle;
    ULONG                           m_lastError;
    BOOL                            m_isToBeStarted;
    BOOL                            m_isStopping;
    USHORT                          m_contextId;
    PLAYER_ERROR_REASON             m_playerErrorReason;
    ULONG                           m_offset;
    ULONG                           m_listPosn;
    XPROGRAM_ID                     m_progId;
    TRANSFER_STATUS                 m_transferStatus;
    MEDIA_SESSION_SUSPEND_REASON    m_suspendReason;
    XPROGHANDLE                     m_progHandle;
    XTIME                           m_activeTransferStartTime;  /*ULive01926247*/
    XTIME                           m_activeTransferEndTime;    /*ULive01926247*/
    UBYTE                           m_clientDevIP[CLIENT_DEVICE_IP_MAX_LENGTH];
    BOOL                            m_isToBeDeleted;

    void InvalidateActiveHandles ();

    MSP_STATUS HandlePlayerEvents (MEDIA_SESSION_EVENT *pEvent,
                                   MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartedEvent (MEDIA_SESSION_EVENT *pEvent,
                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStoppedEvent (MEDIA_SESSION_EVENT *pEvent,
                                          MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPositionEvent (MEDIA_SESSION_EVENT *pEvent,
                                           MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionPlayErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                            MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    MSP_STATUS HandleSessionStartErrorEvent (MEDIA_SESSION_EVENT *pEvent,
                                             MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);

    ULONG GetErrorReason (PLAYER_ERROR_REASON playerErrorReason);

    PLAYER_ERROR_REASON GetPlayerErrorReason(void);

    REMOTE_ACTION_ERROR ConvertUplayerErrToCoreError(STATUS status);

    public:

    CTransferSession ();
    ~CTransferSession ();
    MSP_STATUS Init (PVOID initParams);
    MSP_STATUS Start ();
    MSP_STATUS Stop ();
    MSP_STATUS GetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS SetProperty (SESSION_PROPERTY propSession, PVOID value);
    MSP_STATUS ProcessEvent (MEDIA_SESSION_EVENT *pEvent,MEDIA_SESSION_PROCESS_EVENT_RESULT *pResult);
    void NotifyActiveTransferSummary(void);/*ULive01926247*/
    MSP_STATUS ReportErrorToClient (void);

};

#endif

