/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MHSI
*  Task/Module Name    :  Servmon
*  File Name           :  svmmhsi.c
*  Author              :  Sairam G
*  Originated          :  01/06/10
*
*  Description         : This file is having the interfaces used by DBMAN to
*                        post events to SVM when there is a language change.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   Sairam G  $$Date:   Jul 03 2010 14:48:56  $
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"

/*General Includes*/
#include "ucos.h"
#include "xtvtypes.h"
#include "xt_t048.h"

/*HDI Includes*/
#include "hditype.h"
#include "device.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdiaudio.h"

/*API Includes*/
#include "apitype.h"
#include "apisienq.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apigui.h"
#include "apicc.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apimhsi.h"
#include "apimhsi_search.h"
#include "apicontext.h"
#include "apirtc.h"

/*Intermodule Include*/
#include "coretask.h"
#include "svmevent.h"
#include "svmmhsi.h"
#include "coredbg.h"
#include "coretask.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svmevent.h"
#include "rtc.h"
#include "dvb.h"
#include "svmdiags.h"
#include "amsmgr.h"
#include "si_nq.h"
#include "svmevent.h"

#define MAX_LANG_BYTES (10)

/* We are not expecting stop/suspend failures, still to avoid waiting
 * indefinitely we can have a timeout as 5 seconds
 */

/* 5 seconds was not sufficient for SVM task on debug builds for
   MHSI task to respond,so increasing to 10 seconds which holds good
   for release build also */
#define MHSI_SEMWAIT_TIMEOUT ( 10 * 100)


typedef enum svm_mhsi_state
{
    SVM_MHSI_STATE_START              = 0x00000000,

    SVM_MHSI_STATE_IDLE               = 0x00000001,
    SVM_MHSI_STATE_STARTING           = 0x00000002,
    SVM_MHSI_STATE_RUNNING            = 0x00000003,
    SVM_MHSI_STATE_SUSPENDING         = 0x00000004,
    SVM_MHSI_STATE_SUSPENDED          = 0x00000005,
    SVM_MHSI_STATE_RESUMING           = 0x00000006,
    SVM_MHSI_STATE_STOPPING           = 0x00000007,
    SVM_MHSI_STATE_STOPPED            = 0x00000008,

    SVM_MHSI_STATE_END                = 0xFFFFFFFF
}SVM_MHSI_STATE;

extern OS_EVENT *mw_mhsi_semaphore;

static SVM_MHSI_STATE mw_mhsi_state       = SVM_MHSI_STATE_IDLE;
static XCONNECTION    mhsi_current_xconnection    = XCONNECTION_INVALID;


static void MHSIStateChangeCallback(MHSI_API_STATE mhsi_api_state);
static STATUS ConvertMHSIStatusToCORE (MHSI_API_STATUS mhsi_status);

/*******************************************************************************
 *  Function Name : SVM_MHSI_Initialize
 ******************************************************************************/
 /*!
 *  \brief          This function Initializes the MHSI Run Levels
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \pre            SVM is Initialised and MHC  is ruuning
 *
 *  \post           MHSI is initialised and once the aconnection is established,
 *                  MHSI can be started to acquire the SI
 *
 ******************************************************************************/
void SVM_MHSI_Initialize(void)
{
    MHSI_API_STATUS status;

    MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_INITIALISE, 0);
    MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_PREPARE, 0);
    MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_ACTIVE, 0);

    status = MHSI_API_Init(MHSIStateChangeCallback);

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SVM_MHSI_Initialize",
                "Status %u", status));
}

/*******************************************************************************
 *  Function Name : SVM_MHSI_Start
 ******************************************************************************/
 /*!
 *  \brief          This function Posts an event to Service Monitor Task to
 *                  start MHSI. This is called when there is a language change.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         Returns the status of the request as STATUS.
 *                  Possible values are:
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            App sets the new SI language. Application calls
 *                  APIFinishScheduleOrder to schedule EIT for all services
 *
 *  \post           Based on the language the SI is acquired
 *
 ******************************************************************************/
STATUS SVM_MHSI_Start(void)
{
    SVM_MHSI_ACTION_PL mhsi_payload;
    SVM_PL_SYNC_RETURN          ret_pl;
    ULONG                       ret_ev;
    OS_STATUS                   os_status;
    STATUS                      status = NOT_OK;
    /*
     *  Application will disable all services and then sets
     *  the new SI language and then calls for scheduling the services again
     */

    mhsi_payload.action = SVM_MHSI_ACTION_START_MHSI;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_MHSI_Start", "Starting MHSI"));

    os_status = OSQEasyPostSync(&mhsi_payload,
                                 sizeof(mhsi_payload),
                                 SVM_EV_QUEUE,
                                 APP_TASK,
                                 SVM_TASK,
                                 SVM_EV_START_MHSI,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl));

    status = ret_pl.status;

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "SVM_MHSI_Start",
                "Status %u Post status %u", status, os_status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_Stop
 ******************************************************************************/
 /*!
 *  \brief          This function posts an event to Service Monitor Task to stop
 *                  MHSI. This is called on Language change.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         Returns the status of the request as STATUS.
 *                  Possible values are:
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            Application calls APIDisableAllServiesEIT before changing
 *                  the language
 *
 *  \post           MHSI acquisition is stopped
 *
 ******************************************************************************/
STATUS SVM_MHSI_Stop(void)
{
    SVM_MHSI_ACTION_PL      mhsi_payload;
    SVM_PL_SYNC_RETURN      ret_pl;
    ULONG                   ret_ev;
    OS_STATUS               os_status;
    STATUS                  status = NOT_OK;

    mhsi_payload.action = SVM_MHSI_ACTION_STOP_MHSI;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_MHSI_Stop", "Stopping MHSI"));

    os_status = OSQEasyPostSync(&mhsi_payload,
                               sizeof(mhsi_payload),
                               SVM_EV_QUEUE,
                               APP_TASK,
                               SVM_TASK,
                               SVM_EV_STOP_MHSI,
                               &ret_ev,
                               &ret_pl,
                               sizeof(ret_pl));

    status = ret_pl.status;

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SVM_MHSI_Stop",
              "Status %u Post status %u", status, os_status));

    return (status);
}

/*******************************************************************************
 *  Function Name : SVM_MHSI_TakeAction
 ******************************************************************************/
 /*!
 *  \brief          This function takes action based on the inputs reason and
 *                  action given. And needs to pend on the semaphore to complete
 *                  the operation successfully.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         Returns the status of the request as STATUS.
 *                  Possible values are:
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            None
 *
 *  \post           Action will be taken based on the input provided
 *
 ******************************************************************************/
STATUS SVM_MHSI_TakeAction(void* payload)
{
    STATUS          status = ERROR;
    MHSI_API_STATUS mhsi_status;
    char            preferred_language[MAX_LANG_BYTES];
    SVM_MHSI_ACTION_PL *action_pl = (SVM_MHSI_ACTION_PL*)payload;
    UBYTE           err;

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SVM_MHSI_TakeAction",
                "Action %d mw_mhsi_state %d",
                action_pl->action,
                mw_mhsi_state));

    switch(action_pl->action)
    {
        case SVM_MHSI_ACTION_SUSPEND_MHSI:
        {
            if((mw_mhsi_state == SVM_MHSI_STATE_STARTING) ||
               (mw_mhsi_state == SVM_MHSI_STATE_RUNNING) ||
               (mw_mhsi_state == SVM_MHSI_STATE_RESUMING))
            {
                mhsi_status = MHSI_API_Suspend();
                status      = ConvertMHSIStatusToCORE(mhsi_status);
                if(status == OK)
                {
                    mw_mhsi_state = SVM_MHSI_STATE_SUSPENDING;

                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "Pending On Semaphore"));

                    OSSemPend(mw_mhsi_semaphore, MHSI_SEMWAIT_TIMEOUT, &err);

                    if(OS_NO_ERR == err)
                    {
                        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SVM_MHSI_TakeAction",
                                    "Pending On Semaphore Done"));
                    }
                    else
                    {
                        MHSI_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                    "SVM_MHSI_TakeAction",
                                    "Pending On Semaphore Timedout/Failed err %d",
                                    err));
                    }
                }
                else
                {
                    MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "Suspend failed mhsi_status %d",
                                mhsi_status));
                }
            }
            else
            {
                MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SVM_MHSI_TakeAction",
                            "Can not Suspend. mw_mhsi_state %d",
                            mw_mhsi_state));
            }
        }
        break;

        case SVM_MHSI_ACTION_RESUME_MHSI:
        {
            if(mw_mhsi_state == SVM_MHSI_STATE_SUSPENDED)
            {
                mhsi_status = MHSI_API_Resume();
                status      = ConvertMHSIStatusToCORE(mhsi_status);
                if(status == OK)
                {
                    mw_mhsi_state = SVM_MHSI_STATE_RESUMING;
                }
                else
                {
                    MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "Resume failed mhsi_status %d",
                                mhsi_status));
                }
            }
            else
            {
                MHSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "SVM_MHSI_TakeAction",
                            "Can not Resume. mw_mhsi_state %d",
                            mw_mhsi_state));
            }
        }
        break;

        case SVM_MHSI_ACTION_START_MHSI:
        {
            if((mw_mhsi_state == SVM_MHSI_STATE_IDLE) ||
               (mw_mhsi_state == SVM_MHSI_STATE_STOPPED))
            {
                MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SVM_MHSI_TakeAction",
                            "mhsi_current_xconnection 0x%X mw_mhsi_state %u",
                            mhsi_current_xconnection,
                            mw_mhsi_state));

                if(mhsi_current_xconnection != XCONNECTION_INVALID)
                {
                    GetLanguagesSetByApplication(preferred_language);
                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                              "SVM_MHSI_TakeAction",
                              "Lang %s", preferred_language));

                    mhsi_status = MHSI_API_Start(
                                                 preferred_language,
                                                 (uint32_t)mhsi_current_xconnection);

                    status      = ConvertMHSIStatusToCORE(mhsi_status);

                    if(status == OK)
                    {
                        mw_mhsi_state = SVM_MHSI_STATE_STARTING;
                    }
                    else
                    {
                        MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "SVM_MHSI_TakeAction",
                                    "Start failed mhsi_status %d",
                                    mhsi_status));
                    }
                }
                else
                {
                    MHSI_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "How come MHSI Start called with Invalid Xconn"));
                }
            }
        }
        break;

        case SVM_MHSI_ACTION_STOP_MHSI:
        {
            if((mw_mhsi_state != SVM_MHSI_STATE_IDLE) &&
               (mw_mhsi_state != SVM_MHSI_STATE_STOPPING) &&
               (mw_mhsi_state != SVM_MHSI_STATE_STOPPED))
            {
                mhsi_status = MHSI_API_Stop();
                status      = ConvertMHSIStatusToCORE(mhsi_status);

                if(status == OK)
                {
                    mw_mhsi_state = SVM_MHSI_STATE_STOPPING;

                    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "Pending On Semaphore"));

                    OSSemPend(mw_mhsi_semaphore, MHSI_SEMWAIT_TIMEOUT, &err);

                    if(OS_NO_ERR == err)
                    {
                        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SVM_MHSI_TakeAction",
                                    "Pending On Semaphore Done"));
                    }
                    else
                    {
                        MHSI_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                    "SVM_MHSI_TakeAction",
                                    "Pending On Semaphore Timedout/Failed err %d",
                                    err));
                    }
                }
                else
                {
                    MHSI_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "SVM_MHSI_TakeAction",
                                "SVM_MHSI_ACTION_STOP_MHSI stop failed mhsi_status %d",
                                mhsi_status));
                }
            }
        }
        break;

        default:
        {
            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SVM_MHSI_TakeAction",
                        "This case is not handled Action %d",
                        action_pl->action));
        }
        break;
    }

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_UpdateCommonXConnection
 ******************************************************************************/
 /*!
 *  \brief          This function uses the given Xconnection if it is valid,
 *                  then suspends and resumes MHSI.
 *
 *  \param[in]      Xconnection - Used to suspend and resume MHSI.
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre            MHSI should be in Running state.
 *
 *  \post           MHSI will be suspended and then resumed with the new
 *                  Xconnection.
 *
 ******************************************************************************/
void SVM_MHSI_UpdateCommonXConnection(XCONNECTION common_xconn)
{
    SVM_MHSI_ACTION_PL payload;
    MHSI_API_STATUS mhsi_status;
    STATUS status = PARAMETER_ERROR;

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_MHSI_UpdateCommonXConnection",
                "mhsi_current_xconnection %u common_xconn %d mw_mhsi_state %u",
                mhsi_current_xconnection,
                common_xconn,
                mw_mhsi_state));

    if(common_xconn != mhsi_current_xconnection)
    {
        mhsi_current_xconnection = common_xconn;

        payload.action = SVM_MHSI_ACTION_SUSPEND_MHSI;

        (void)SVM_MHSI_TakeAction(&payload);

        if((common_xconn != XCONNECTION_INVALID) &&
           (mw_mhsi_state == SVM_MHSI_STATE_SUSPENDED))
        {
            mhsi_status = MHSI_API_AssignConnection(common_xconn);
            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SVM_MHSI_UpdateCommonXConnection",
                        "Assign Status 0x%X", mhsi_status));

            if(mhsi_status == MHSI_API_STATUS_OK)
            {
                payload.action = SVM_MHSI_ACTION_RESUME_MHSI;
                status = SVM_MHSI_TakeAction(&payload);

                MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SVM_MHSI_UpdateCommonXConnection",
                            "Resume Status 0x%X", status));
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : SVM_MHSI_HandleSignalStatus
 ******************************************************************************/
 /*!
 *  \brief          This function informs MHSI about the signal status for the
 *                  particular xconnection
 *
 *  \param[in]      Xconnection - Xconnection value for which signal status is sent
 *  \param[in]      signal_status - signal locked or unlocked
 *
 *  \return         None
 *
 ******************************************************************************/
void SVM_MHSI_HandleSignalStatus(XCONNECTION xconn, SVM_MHSI_SIGNAL_STATUS signal_status)
{
    SVM_MHSI_ACTION_PL action_pl;

    MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_MHSI_HandleSignalStatus",
                "mhsi_current_xconnection %u xconn %d signal_status %u",
                mhsi_current_xconnection,
                xconn,
                signal_status));

    if(xconn == mhsi_current_xconnection)
    {
        switch(signal_status)
        {
            case SVM_MHSI_SIGNAL_STATUS_SIGNAL_LOCKED:
            {
                action_pl.action = SVM_MHSI_ACTION_RESUME_MHSI;
                SVM_MHSI_TakeAction(&action_pl);
            }
            break;

            case SVM_MHSI_SIGNAL_STATUS_SIGNAL_NOT_LOCKED:
            {
                action_pl.action = SVM_MHSI_ACTION_SUSPEND_MHSI;
                SVM_MHSI_TakeAction(&action_pl);
            }
            break;

            default:
            {
                MHSI_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "SVM_MHSI_HandleSignalStatus",
                            "Unexpected signal_status 0x%X", signal_status));
            }
            break;
        }
    }

}

/*******************************************************************************
 *  Function Name : MHSIStateChangeCallback
 ******************************************************************************/
 /*!
 *  \brief          This is a function pointer to be registered with MHSI to
 *                  update the state of MHSI to middleware. Based on the current
 *                  state action will be taken. and semaphore will be release
 *                  here for synchronization on successfull operation.
 *
 *  \param[in]      mhsi_api_state - This is MHSI_API_STATE, for the successfull
 *                  operations semaphore will be released.
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre          : None
 *
 *  \post         : MHSI Component state will be changed appropriately
 *
 ******************************************************************************/
static void MHSIStateChangeCallback(MHSI_API_STATE mhsi_api_state)
{
    switch(mhsi_api_state)
    {
        case MHSI_API_STATE_STOPPED:
        case MHSI_API_STATE_SUSPENDED:
        {
            if(mhsi_api_state == MHSI_API_STATE_SUSPENDED)
            {
                mw_mhsi_state = SVM_MHSI_STATE_SUSPENDED;
            }
            else
            {
                mw_mhsi_state = SVM_MHSI_STATE_STOPPED;
            }

            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "MHSIStateChangeCallback", "Posting mshi sem"));

            OSSemPost(mw_mhsi_semaphore);

            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "MHSIStateChangeCallback", "Posting mshi sem Done"));
        }
        break;

        case MHSI_API_STATE_RUNNING:
        {
            mw_mhsi_state = SVM_MHSI_STATE_RUNNING;
        }
        break;

        default:
        {
            MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "MHSIStateChangeCallback",
                        "This MHSI state is not handled %u", mhsi_api_state));
        }
        break;
    }
}


/*******************************************************************************
 *  Function Name : ConvertMHSIStatusToCORE
 ******************************************************************************/
 /*!
 *  \brief          This function converts the MHSI status to Middleware status.
 *
 *  \param[in]      mhsi_api_state - This is MHSI_API_STATE.
 *  \param[out]     None
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            None
 *
 *  \post           None
 *
 ******************************************************************************/
static STATUS ConvertMHSIStatusToCORE(MHSI_API_STATUS mhsi_status)
{
    STATUS status;

    switch(mhsi_status)
    {
        case MHSI_API_STATUS_OK:
        {
            status = OK;
        }
        break;

        case MHSI_API_STATUS_NOT_OK:
        {
            status = NOT_OK;
        }
        break;

        default:
        {
            status = NOT_OK;
        }
        break;
    }

    return (status);
}



/*******************************************************************************
 *  Function Name : SVM_MHSI_CommenceTranscation
 ******************************************************************************/
 /*!
 *  \brief          This function informs MHSI about adding the service list
 *                  provided by application from BAT.
 *                  Service list should be added only after calling this function
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            None
 *
 *  \post           None
 *
 ******************************************************************************/
STATUS SVM_MHSI_CommenceTranscation(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS status = NOT_OK;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_CommenceTranscation",
              "Start Adding Services"));
    mhsi_status = MHSI_API_ServiceLineUpTransaction(
                                MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                  "SVM_MHSI_CommenceTranscation",
                  "mhsi_status 0x%X", mhsi_status));
    }

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "SVM_MHSI_CommenceTranscation",
              "status 0x%X", status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_FinishTranscation
 ******************************************************************************/
 /*!
 *  \brief          This function informs MHSI about finishing of adding the
 *                  service list provided by application from BAT.
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            SVM_MHSI_CommenceTranscation() should be called
 *
 *  \post           None
 *
 ******************************************************************************/
STATUS SVM_MHSI_FinishTranscation(void)
{
    STATUS status = NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_FinishTranscation",
              "Added all Services"));

    mhsi_status = MHSI_API_ServiceLineUpTransaction(
                                MHSI_API_SERVICE_LINE_UP_ACTION_END);
    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        if(SVM_MHSI_Start() == OK)
        {
            status = OK;
        }
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SVM_MHSI_FinishTranscation",
                  "mhsi_status 0x%X", mhsi_status));
    }

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "SVM_MHSI_FinishTranscation",
              "status 0x%X", status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_AddService
 ******************************************************************************/
 /*!
 *  \brief          This function adds a service to MHSI requested by application
 *                  from BAT
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            SVM_MHSI_CommenceTranscation() should be called
 *
 *  \post           None
 *
 ******************************************************************************/
STATUS SVM_MHSI_AddService(const SERVICE_REF *service_ref)
{
    MHSI_API_SERVICE_PROPERTIES  service_properties;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS status = NOT_OK;

    service_properties.service_reference.service_id = service_ref->service_id;
    service_properties.service_reference.ts_id = service_ref->transport_stream_id;
    service_properties.service_reference.network_id = service_ref->original_network_id;
    service_properties.props.num_params = 0;
    service_properties.props.params = NULL;
    APIServiceRefToPseudoCh(service_ref, &service_properties.lcn, BAT);

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_AddService",
              "Adding Service serv_id %u ts_id %u netwrk_id %u lcn %u",
              service_ref->service_id,
              service_ref->transport_stream_id,
              service_ref->original_network_id,
              service_properties.lcn));
    mhsi_status = MHSI_API_AddToServiceLineUp(
                                1,
                                &service_properties);

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SVM_MHSI_AddService",
                  "mhsi_status 0x%X", mhsi_status));
    }

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "SVM_MHSI_AddService",
              "status 0x%X", status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_RemoveService
 ******************************************************************************/
 /*!
 *  \brief          This function removes a service from MHSI
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            SVM_MHSI_AddService() should be called to add service
 *
 *  \post           None
 *
 ******************************************************************************/
STATUS SVM_MHSI_RemoveService(const SERVICE_REF *service_ref)
{
    MHSI_API_SERVICE_REF service_reference;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    STATUS status = NOT_OK;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_RemoveService",
              "Removing Service serv_id %u ts_id %u netwrk_id %u",
              service_ref->service_id,
              service_ref->transport_stream_id,
              service_ref->original_network_id));

    service_reference.service_id = service_ref->service_id;
    service_reference.ts_id = service_ref->transport_stream_id;
    service_reference.network_id = service_ref->original_network_id;

    mhsi_status = MHSI_API_DeleteFromServiceLineUp(
                                1,
                                &service_reference);
    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = OK;
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "SVM_MHSI_RemoveService",
                  "mhsi_status 0x%X", mhsi_status));
    }

    MHSI_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
              "SVM_MHSI_RemoveService",
              "status 0x%X", status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_MHSI_RemoveAllServices
 ******************************************************************************/
 /*!
 *  \brief          This function removes all the services added to MHSI
 *
 *  \return         Middleware Status
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            SVM_MHSI_AddService() should be called to add service
 *
 *  \post           None
 *
 ******************************************************************************/
STATUS SVM_MHSI_RemoveAllServices(void)
{
    STATUS status = NOT_OK;
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_RemoveAllServices",
              "Removing Services"));

    mhsi_status = MHSI_API_ClearServiceLineUp();

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        if(SVM_MHSI_Stop() == OK)
        {
            status = OK;
        }
    }
    else
    {
        MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                  "SVM_MHSI_RemoveAllServices",
                  "mhsi_status 0x%X", mhsi_status));
    }
    MHSI_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
              "SVM_MHSI_RemoveAllServices",
              "status 0x%X", status));

    return (status);
}


