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
*  File Name            :   cmediasessionscheduler.hpp
*  Author               :   R.Vijay
*  Originated           :   01/10/2007
*
*  Description          :   Definition of class CMediaSessionScheduler (s)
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

#ifndef CMEDIASESSIONSCHEDULER_HPP
#define CMEDIASESSIONSCHEDULER_HPP

#include "msp.h"
#include "mspinc.h"
#include "cmediasession.hpp"
#include "cmediasessionviewmgr.hpp"


class CMediaSessionScheduler : public CLoggedObject {

    public:

    CMediaSessionScheduler ();
    CMediaSessionScheduler (const char *modName);

    virtual SCHEDULER_INSTRUCTION* GenerateInstruction (SCHEDULER_INSTRUCTION_TYPE instructionType,
                                                        MEDIA_SESSION_HANDLE sessionHandle);

    virtual MSP_STATUS ProcessEvent (SCHEDULER_EVENT *pEvent,
                                     CList pManagedSessionsList[],
                                     CList pSchedulerInstructionList[]);

    virtual MSP_STATUS HandleDisableSession (SCHEDULER_EVENT *pEvent,
                                             CList *pManagedSessionsList,
                                             CList *pSchedulerInstructionList);
};

class CAutomaticScheduler :  public CMediaSessionScheduler {

    protected:

    MSP_VIEW_HANDLE     m_activeViewHandle;
    MSP_VIEW_HANDLE     m_queuedViewHandle;
    MSP_VIEW_HANDLE     m_retryFailedViewHandle;
    MSP_VIEW_HANDLE     m_listPosnQueuedViewHandle;
    MSP_VIEW_HANDLE     m_suspendedViewHandle;

    MSP_STATUS HandleAddSession (SCHEDULER_EVENT *pEvent,
                                 CList *pManagedSessionsList,
                                 CList *pSchedulerInstructionList);

    MSP_STATUS HandleSuspendSession (SCHEDULER_EVENT *pEvent,
                                     CList *pManagedSessionsList,
                                     CList *pSchedulerInstructionList);

    MSP_STATUS HandleCompleteSession (SCHEDULER_EVENT *pEvent,
                                      CList *pManagedSessionsList,
                                      CList *pSchedulerInstructionList);

    MSP_STATUS HandleUserStartSession (SCHEDULER_EVENT *pEvent,
                                       CList *pManagedSessionsList,
                                       CList *pSchedulerInstructionList);

    MSP_STATUS HandleReorderSession (SCHEDULER_EVENT *pEvent,
                                     CList *pManagedSessionsList,
                                     CList *pSchedulerInstructionList);

#ifdef ENABLE_SYNC_AND_GO
    MSP_STATUS HandleReorderTranscodeSession (SCHEDULER_EVENT *pEvent,
                                     CList *pManagedSessionsList,
                                     CList *pSchedulerInstructionList);
#endif

    MSP_STATUS HandleModeChange (SCHEDULER_EVENT *pEvent,
                                 CList *pManagedSessionsList,
                                 CList *pSchedulerInstructionList);

    public:

    CAutomaticScheduler ();

    MSP_STATUS Init (void);

    static CAutomaticScheduler* GetInstance (void);

    MSP_STATUS ProcessEvent (SCHEDULER_EVENT *pEvent,
                             CList pManagedSessionsList[],
                             CList pSchedulerInstructionList[]);
};


class CManualScheduler : public CMediaSessionScheduler {

    protected:

    MSP_STATUS HandleUserStartSession (SCHEDULER_EVENT *pEvent,
                                       CList *pManagedSessionsList,
                                       CList *pSchedulerInstructionList);

    public:

    CManualScheduler ();

    MSP_STATUS Init (void);

    static CManualScheduler* GetInstance (void);

    MSP_STATUS ProcessEvent (SCHEDULER_EVENT *pEvent,
                             CList pManagedSessionsList[],
                             CList pSchedulerInstructionList[]);
};


#endif
