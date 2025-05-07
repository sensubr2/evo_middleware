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
*  Project Name        :  SDLM
*  Task/Module Name    :  Servmon
*  File Name           :  svmsdlm.c
*  Author              :  SHIV KEDIA
*  Originated          :  16/09/16
*
*  Description         : This file is having the interfaces used by SDLM to
*                        post events to SDLM Task .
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

/*API Includes*/
#include "apitype.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apisdlm.h"
#include "sdlmtypes.h"
#include "sdlm_internal.h"
#include "sdlm_cc_internal.h"

/*Intermodule Include*/

#include "svmevent.h"
#include "svmsdlm.h"
#include "coredbg.h"

/* We are not expecting stop/suspend failures, still to avoid waiting
 * indefinitely we can have a timeout as 5 seconds
 */

/* 5 seconds was not sufficient for SVM task on debug builds for
   SDLM task to respond,so increasing to 10 seconds which holds good
   for release build also */
#define SDLM_SEMWAIT_TIMEOUT ( 10 * 100)


typedef enum svm_sdlm_state
{
    SVM_SDLM_STATE_DISABLED           = 0x00000000,

    SVM_SDLM_STATE_IDLE               = 0x00000001,
    SVM_SDLM_STATE_STARTING           = 0x00000002,
    SVM_SDLM_STATE_RUNNING            = 0x00000003,
    SVM_SDLM_STATE_SUSPENDING         = 0x00000004,
    SVM_SDLM_STATE_SUSPENDED          = 0x00000005,
    SVM_SDLM_STATE_RESUMING           = 0x00000006,
    SVM_SDLM_STATE_STOPPING           = 0x00000007,
    SVM_SDLM_STATE_STOPPED            = 0x00000008,

    SVM_SDLM_STATE_END                = 0xFFFFFFFF
}SVM_SDLM_STATE;

extern OS_EVENT *mw_sdlm_semaphore;

static SVM_SDLM_STATE mw_sdlm_state       = SVM_SDLM_STATE_DISABLED;
static XCONNECTION    sdlm_current_xconnection    = XCONNECTION_INVALID;


static void SDLMStateChangeCallback(SDLM_API_STATE  sdlm_state);

static STATUS ConvertSDLMStatusToCORE (SDLM_STATUS sdlm_status);

/*******************************************************************************
 *  Function Name : SVM_SDLM_Initialize
 ******************************************************************************/
 /*!
 *  \brief          This function Initializes the SDLM Run Levels
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \pre            SVM is Initialised and MHC  is ruuning
 *
 *  \post           SDLM is initialised and once the aconnection is established,
 *                  SDLM can be started to acquire the SI
 *
 ******************************************************************************/
void SVM_SDLM_Initialize(void)
{
    SDLM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_SDLM_Initialize", "Initialize SDLM"));


    SDLM_API_Set_StateChangeCb(SDLMStateChangeCallback);
    SDLM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "SVM_SDLM_Initialize",
                "Done"));
}
/*******************************************************************************
 *  Function Name : SVM_SDLM_Start
 ******************************************************************************/
 /*!
 *  \brief          This function Posts an event to SDLM Task to
 *                  start session with MHC.
 *
 *  \param[in]      None
 *  \param[out]     None
 *
 *  \return         Returns the status of the request as STATUS.
 *                  Possible values are:
 *                      OK      - Request executed successfully.
 *                      NOT_OK  - Unknown error occurred.
 *
 *  \pre            SDLM Init is completed.
 *
 *  \post           SDLM creates client session with MHC
 *
 ******************************************************************************/
STATUS SVM_SDLM_Start(void)
{
    STATUS                      status = NOT_OK;

    SDLM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_SDLM_Start", "Starting SDLM"));

    SVM_SDLM_ACTION_PL     sdlm_action_pl;
    sdlm_action_pl.action = SVM_SDLM_ACTION_START_SDLM;

    status = SVM_SDLM_TakeAction(&sdlm_action_pl);


    SDLM_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "SVM_SDLM_Start",
                "Status %u Post status %u", status, os_status));

    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_SDLM_TakeAction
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
STATUS SVM_SDLM_TakeAction(void* payload)
{
    STATUS          status = ERROR;
    SDLM_STATUS sdlm_status;
    SVM_SDLM_ACTION_PL *action_pl = (SVM_SDLM_ACTION_PL*)payload;
    UBYTE           err;

    SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "SVM_SDLM_TakeAction Action %d mw_sdlm_state %d",
                action_pl->action,
                mw_sdlm_state));

    if ( mw_sdlm_state != SVM_SDLM_STATE_DISABLED)
    {
        switch(action_pl->action)
        {
            case SVM_SDLM_ACTION_SUSPEND_SDLM:
            {
                if((mw_sdlm_state == SVM_SDLM_STATE_STARTING) ||
                   (mw_sdlm_state == SVM_SDLM_STATE_RUNNING) ||
                   (mw_sdlm_state == SVM_SDLM_STATE_RESUMING))
                {

                /* Post the Start event to SDLM Task */
                sdlm_status = SDLM_PostEventToSDLMTask(
                                        SDLM_CC_EV_SUSPEND_SDLM,
                                        NULL,
                                       0U);

                    status      = ConvertSDLMStatusToCORE(sdlm_status);
                    if(status == OK)
                    {
                        mw_sdlm_state = SVM_SDLM_STATE_SUSPENDING;

                        SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "Pending On Semaphore"));



                        OSSemPend(mw_sdlm_semaphore, SDLM_SEMWAIT_TIMEOUT, &err);


                        if(OS_NO_ERR == err)
                        {
                            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "SVM_SDLM_TakeAction",
                                        "Pending On Semaphore Done"));
                        }
                        else
                        {
                            SDLM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                        "SVM_SDLM_TakeAction",
                                        "Pending On Semaphore Timedout/Failed err %d",
                                        err));
                        }
                    }
                    else
                    {
                        SDLM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "Suspend failed sdlm_status %d",
                                    sdlm_status));
                    }
                }
                else
                {
                    SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "SVM_SDLM_TakeAction",
                                "Can not Suspend. mw_sdlm_state %d",
                                mw_sdlm_state));
                }
            }
            break;

            case SVM_SDLM_ACTION_RESUME_SDLM:
            {
                if(mw_sdlm_state == SVM_SDLM_STATE_SUSPENDED)
                {
                    sdlm_status = SDLM_PostEventToSDLMTask(
                                        SDLM_CC_EV_RESUME_SDLM,
                                        NULL,
                                        0U);

                    status      = ConvertSDLMStatusToCORE(sdlm_status);
                    if(status == OK)
                    {
                        mw_sdlm_state = SVM_SDLM_STATE_RESUMING;
                    }
                    else
                    {
                        SDLM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "Resume failed sdlm_status %d",
                                    sdlm_status));
                    }
                }
                else
                {
                    SDLM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "SVM_SDLM_TakeAction",
                                "Can not Resume. mw_sdlm_state %d",
                                mw_sdlm_state));
                }
            }
            break;

            case SVM_SDLM_ACTION_START_SDLM:
            {
                if((mw_sdlm_state == SVM_SDLM_STATE_IDLE) ||
                   (mw_sdlm_state == SVM_SDLM_STATE_STOPPED))
                {
                    SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "SVM_SDLM_TakeAction",
                                "sdlm_current_xconnection 0x%X mw_sdlm_state %u",
                                sdlm_current_xconnection,
                                mw_sdlm_state));

                    if(sdlm_current_xconnection != XCONNECTION_INVALID)
                    {
                        /* Post the Start event to SDLM Task */
                        sdlm_status = SDLM_PostEventToSDLMTask(
                                         SDLM_CC_EV_REQUEST_START,
                                         &sdlm_current_xconnection,
                                         sizeof(XCONNECTION));

                        status      = ConvertSDLMStatusToCORE(sdlm_status);

                        if(status == OK)
                        {
                            mw_sdlm_state = SVM_SDLM_STATE_STARTING;
                        }
                        else
                        {
                            SDLM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                        "SVM_SDLM_TakeAction",
                                        "Start failed sdlm_status %d",
                                        sdlm_status));
                        }
                    }
                    else
                    {
                        SDLM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "How come SDLM Start called with Invalid Xconn"));
                    }
                }
            }
            break;

            case SVM_SDLM_ACTION_STOP_SDLM:
            {
                if((mw_sdlm_state != SVM_SDLM_STATE_IDLE) &&
                   (mw_sdlm_state != SVM_SDLM_STATE_STOPPING) &&
                   (mw_sdlm_state != SVM_SDLM_STATE_STOPPED))
                {
                            sdlm_status = SDLM_PostEventToSDLMTask(
                                        SDLM_CC_EV_REQUEST_STOP,
                                        NULL,
                                        0U);

                    status      = ConvertSDLMStatusToCORE(sdlm_status);

                    if(status == OK)
                    {
                        mw_sdlm_state = SVM_SDLM_STATE_STOPPING;

                        SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "Pending On Semaphore"));

                        OSSemPend(mw_sdlm_semaphore, SDLM_SEMWAIT_TIMEOUT, &err);

                        if(OS_NO_ERR == err)
                        {
                            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        "SVM_SDLM_TakeAction",
                                        "Pending On Semaphore Done"));
                        }
                        else
                        {
                            SDLM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                        "SVM_SDLM_TakeAction",
                                        "Pending On Semaphore Timedout/Failed err %d",
                                        err));
                        }
                    }
                    else
                    {
                        SDLM_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "SVM_SDLM_TakeAction",
                                    "SVM_SDLM_ACTION_STOP_SDLM stop failed sdlm_status %d",
                                    sdlm_status));
                    }
                }
            }
            break;

            default:
            {
                SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SVM_SDLM_TakeAction",
                            "This case is not handled Action %d",
                            action_pl->action));
            }
            break;
        }
    }
    else
    {
        SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "SVM_SDLM_TakeAction",
                    "Ignoring the event as SDLM MHC config state disabled"));
    }
    return (status);
}


/*******************************************************************************
 *  Function Name : SVM_SDLM_UpdateCommonXConnection
 ******************************************************************************/
 /*!
 *  \brief          This function uses the given Xconnection if it is valid,
 *                  then suspends and resumes SDLM.
 *
 *  \param[in]      Xconnection - Used to suspend and resume SDLM.
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre            SDLM should be in Running state.
 *
 *  \post           SDLM will be suspended and then resumed with the new
 *                  Xconnection.
 *
 ******************************************************************************/
void SVM_SDLM_UpdateCommonXConnection(XCONNECTION common_xconn)
{
    SVM_SDLM_ACTION_PL payload;
    SDLM_STATUS sdlm_status;
    STATUS status;

    SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SDLM_UpdateCommonXConnection",
                "sdlm_current_xconnection %u common_xconn %d mw_sdlm_state %u",
                sdlm_current_xconnection,
                common_xconn,
                mw_sdlm_state));

    if (common_xconn != sdlm_current_xconnection)
    {
        sdlm_current_xconnection = common_xconn;

        payload.action = SVM_SDLM_ACTION_SUSPEND_SDLM;

        (void)SVM_SDLM_TakeAction(&payload);

        if ((common_xconn != XCONNECTION_INVALID) &&
           (mw_sdlm_state == SVM_SDLM_STATE_SUSPENDED))
        {
            /* Post the Start event to SDLM Task */
            sdlm_status = SDLM_PostEventToSDLMTask(
                                     SDLM_CC_EV_ASSIGN_CONNECTION,
                                     &sdlm_current_xconnection,
                                     sizeof(XCONNECTION));
            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SVM_SDLM_UpdateCommonXConnection",
                        "Assign Status 0x%X", sdlm_status));

            if (sdlm_status == SDLM_OK)
            {
                payload.action = SVM_SDLM_ACTION_RESUME_SDLM;
                status = SVM_SDLM_TakeAction(&payload);

                SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "SVM_SDLM_UpdateCommonXConnection",
                            "Resume Status 0x%X", status));
            }
        }
    }
}

/*******************************************************************************
 *  Function Name : SVM_SDLM_HandleSignalStatus
 ******************************************************************************/
 /*!
 *  \brief          This function informs SDLM about the signal status for the
 *                  particular xconnection
 *
 *  \param[in]      Xconnection - Xconnection value for which signal status is sent
 *  \param[in]      signal_status - signal locked or unlocked
 *
 *  \return         None
 *
 ******************************************************************************/
void SVM_SDLM_HandleSignalStatus(XCONNECTION xconn, SVM_SDLM_SIGNAL_STATUS signal_status)
{
    SVM_SDLM_ACTION_PL action_pl;

    SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SDLM_HandleSignalStatus",
                "sdlm_current_xconnection %u xconn %d signal_status %u",
                sdlm_current_xconnection,
                xconn,
                signal_status));

    if(xconn == sdlm_current_xconnection)
    {
        switch(signal_status)
        {
            case SVM_SDLM_SIGNAL_STATUS_SIGNAL_LOCKED:
            {
                action_pl.action = SVM_SDLM_ACTION_RESUME_SDLM;
                SVM_SDLM_TakeAction(&action_pl);
            }
            break;

            case SVM_SDLM_SIGNAL_STATUS_SIGNAL_NOT_LOCKED:
            {
                action_pl.action = SVM_SDLM_ACTION_SUSPEND_SDLM;
                SVM_SDLM_TakeAction(&action_pl);
            }
            break;

            default:
            {
                SDLM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "SVM_SDLM_HandleSignalStatus",
                            "Unexpected signal_status 0x%X", signal_status));
            }
            break;
        }
    }

}

/*******************************************************************************
 *  Function Name : SDLMStateChangeCallback
 ******************************************************************************/
 /*!
 *  \brief          This is a function pointer to be registered with SDLM to
 *                  update the state of SDLM to middleware. Based on the current
 *                  state action will be taken. and semaphore will be release
 *                  here for synchronization on successfull operation.
 *
 *  \param[in]      sdlm_api_state - This is SDLM_API_STATE, for the successfull
 *                  operations semaphore will be released.
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre          : None
 *
 *  \post         : SDLM Component state will be changed appropriately
 *
 ******************************************************************************/
static void SDLMStateChangeCallback(SDLM_API_STATE sdlm_state)
{

    switch (sdlm_state)
    {
        case SDLM_API_STATE_STOPPED:
        case SDLM_API_STATE_SUSPENDED:
        {
            if(sdlm_state == SDLM_API_STATE_SUSPENDED)
            {
                mw_sdlm_state = SVM_SDLM_STATE_SUSPENDED;
            }
            else
            {
                mw_sdlm_state = SVM_SDLM_STATE_STOPPED;
            }

            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "SDLMStateChangeCallback", "Posting mshi sem"));

            OSSemPost(mw_sdlm_semaphore);

            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "SDLMStateChangeCallback", "Posting mshi sem Done"));
        }
        break;

        case SDLM_API_STATE_RUNNING:
        {
            mw_sdlm_state = SVM_SDLM_STATE_RUNNING;
        }
        break;

        case SDLM_API_STATE_IDLE:
        {
            mw_sdlm_state = SVM_SDLM_STATE_IDLE;
        }
        break;

        default:
        {
            SDLM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "SDLMStateChangeCallback",
                        "This SDLM state is not handled %u", sdlm_state));
        }
        break;
    }
}


/*******************************************************************************
 *  Function Name : ConvertSDLMStatusToCORE
 ******************************************************************************/
 /*!
 *  \brief          This function converts the SDLM status to Middleware status.
 *
 *  \param[in]      sdlm_api_state - This is SDLM_API_STATE.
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
static STATUS ConvertSDLMStatusToCORE(SDLM_STATUS sdlm_status)
{
    STATUS status;

    switch(sdlm_status)
    {
        case SDLM_OK:
        {
            status = OK;
        }
        break;

        case SDLM_ERROR:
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


