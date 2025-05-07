/******************************************************************************
*  Copyright (c) 2005 - 2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  Sky Mexico
*  Task/Module Name    :  FTM
*  File Name           :  ftm_dbg.c
*  Author              :  Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  FTM debugging support functions.
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "apiftm.h"
#include "ftmevent.h"
#include "ftm.h"
#include "ftm_int.h"

#ifdef ENABLE_FTM_DBG

/******************************************************************************
                              Local Defines
******************************************************************************/
/* Byte length of the debug log buffer including terminator */
#define FTM_DEBUG_STATE_STRING_LEN      (38U)
#define FTM_DEBUG_EVENT_STRING_LEN      (35U)

/******************************************************************************
 *  Function Name : ftm_DebugLogState
 *  Description   : Logs the state information.
 *
 *  Arguments In  : msg     Message to print out, which should contains a %s to
 *                          insert the state string.
 *                  state   The state id to insert into msg
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_DebugLogState(const char *szFilename, ULONG nLine, const char *msg, FTM_STATES state)
{
    const char state_names[FTM_STATE_TABLE_END][FTM_DEBUG_STATE_STRING_LEN] =
    {
        "FTM_STATE_UNINITIALISED",
        "FTM_UNINITIALISED_ENTRY",
        "FTM_UNINITIALISED_SET_OPTIONS",

        "FTM_STATE_DETECTING",
        "FTM_DETECTING_ENTRY",
        "FTM_DETECTING_SET_OPTIONS",
        "FTM_DETECTING_WAIT_ACTIVITY",
        "FTM_DETECTING_CHECK_ACTIVITY",

        "FTM_STATE_REGISTERING_TUNER",
        "FTM_REGISTERING_ENTRY",
        "FTM_REGISTERING_GET_VERSION",

        "FTM_STATE_COMMAND",
        "FTM_COMMAND_ENTRY",
        "FTM_COMMAND_TUNE_RESPONSE",

        "FTM_STATE_SYSTEM_WAIT",
        "FTM_SYSTEM_WAIT_BUSY",

        "FTM_STATE_SYSTEM_IDLE",
        "FTM_SYSTEM_IDLE",

        "FTM_STATE_SYSTEM_LOST",
        "FTM_SYSTEM_LOST_ENTER",
        "FTM_SYSTEM_LOST_WAIT_ACTIVITY",

        "FTM_STATE_NOT_AVAILABLE",
        "FTM_NOT_AVAILABLE_ENTER",
        "FTM_NOT_AVAILABLE_SET_OPTIONS",
        "FTM_NOT_AVAILABLE_WAIT_ACTIVITY",
    };

    FTM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "STATE: ", msg, &state_names[state][0L]));
}


/******************************************************************************
 *  Function Name : ftm_DebugLogState
 *  Description   : Logs the event information.
 *
 *  Arguments In  : msg     Message to print out, which should contains a %s to
 *                          insert the event string.
 *                  event   The event id to insert into msg
 *
 *  Returns       : None
 *****************************************************************************/
void ftm_DebugLogEvent(const char *szFilename, ULONG nLine, const char *msg, FTM_EVENT_ID event)
{
    LONG temp_event = 0L;

    const char event_names[FTM_NUMBER_EVENTS][FTM_DEBUG_EVENT_STRING_LEN] =
    {

        "FTM_EV_TUNE_REQUEST",
        "FTM_EV_HDI_RESPONSE",
        "FTM_EV_DELAY_TIMEOUT",
        "FTM_EV_LOCAL_SET_OPTIONS",

        /* Translated network command responses from HDI */
        "FTM_EV_REGISTRATION_RESPONSE",
        "FTM_EV_EXT_TUNE_RESPONSE",
        "FTM_EV_NO_MORE_ADDR",
        "FTM_EV_RE_REGISTER",
        "FTM_EV_NACK_UNSUPPORTED",
        "FTM_EV_VERSION",
        /* Translated local command responses from HDI */
        "FTM_EV_LOCAL_GET_OPTIONS",

        /* UI commands */
        "FTM_EV_UI_ENABLE_FTM",
        "FTM_EV_UI_DISABLE_FTM",

        /* This command is used by the state handlers to absorb an event */
        "FTM_EV_RETRY_HANDLED",
        "FTM_EV_NO_EVENT",

        /* These commands are produced by the system filter */
        "FTM_EV_RETRY",
        "FTM_EV_RESTART",
        "FTM_EV_HARD_RESET",
        "FTM_EV_REREGISTER",
        "FTM_EV_SYSTEM_WAIT",

         /* These commands are absorbed by the system filter */
        "FTM_EV_FTM_IS_UP",
        "FTM_EV_LOCAL_FTM_NOT_AVAILABLE",
        "FTM_EV_LOCAL_FTM_NEVER_DETECTED",
        "FTM_EV_PEND_RESPONSE_TIMEOUT",
        "FTM_EV_FAILURE",
        "FTM_EV_NACK_HW_FAIL",
        "FTM_EV_NACK_BUSY",
        "FTM_EV_NACK_BAD_CRC",
        "FTM_EV_LOCAL_BAD_PACKET_RECVD",
        "FTM_EV_LOCAL_BAD_PACKET_SENT",
        "FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST",
        "FTM_EV_LOCAL_UC_BUSY",
        "FTM_EV_REGISTRATION_TIMEOUT",
        "FTM_EV_LOCAL_GET_RX_BIT",
        "FTM_EV_RID_AVAILABLE",
        "FTM_EV_TRANSITION_IDLE",

        /* CR345 events for guided setup */
        "FTM_EV_CONNECT_FTM",
        "FTM_EV_CANCEL_CONNECT_FTM",
        "FTM_EV_REG_TUNER",

        /* Event from the detection timer once it has expired */
        "FTM_EV_DETECT_TIMER_EXPIRED",

        "FTM_EV_CHECK_PRESENCE",
        "FTM_EV_STOP_PRESENCE_CHECK",
        "FTM_EV_LOST_RECHECK_TIMER_EXPIRED"

    };

    temp_event = (LONG)event - (LONG) FTM_EV_TUNE_REQUEST /* First event */;
    if( (temp_event > FTM_NUMBER_EVENTS) || (temp_event < 0L) )
    {
        FTM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "EVENT: ", msg, "Event out of range"));
    }
    else
    {
        FTM_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "EVENT: ", msg, &event_names[temp_event][0L]));
    }
}
#endif /* ENABLE_FTM_DBG */

