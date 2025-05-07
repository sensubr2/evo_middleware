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
*  Project Name        :    Sky Mexico
*  Task/Module Name    :    FTM
*  File Name           :    ftmevent.h
*  Author              :    Franklin Suvi Jesudhas
*  Originated          :
*
*  Description         :  FTM event definations.
*
*******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   fjesudha  $$Date:   May 20 2014 10:50:00  $
*
******************************************************************************/

#ifndef FTMEVENT_H
#define FTMEVENT_H

#define FTM_EV_OFFSET                       (0xC1000000U)

enum FTM_EVENT
{
    /* Internal events */
    FTM_EV_TUNE_REQUEST = (FTM_EV_OFFSET+0x0001U),
    FTM_EV_HDI_RESPONSE,
    FTM_EV_DELAY_TIMEOUT,
    FTM_EV_LOCAL_SET_OPTIONS,

    /* Translated network command responses from HDI */
    FTM_EV_REGISTRATION_RESPONSE,
    FTM_EV_EXT_TUNE_RESPONSE,
    FTM_EV_NO_MORE_ADDR,
    FTM_EV_RE_REGISTER,
    FTM_EV_NACK_UNSUPPORTED,
    FTM_EV_VERSION,

    /* Translated local command responses from HDI */
    FTM_EV_LOCAL_GET_OPTIONS,

    /* UI commands */
    FTM_EV_UI_ENABLE_FTM,
    FTM_EV_UI_DISABLE_FTM,

    /* This command is used by the state handlers to absorb an event */
    FTM_EV_RETRY_HANDLED,
    FTM_EV_NO_EVENT,

    /* These commands are produced by the system filter */
    FTM_EV_RETRY,
    FTM_EV_RESTART,
    FTM_EV_HARD_RESET,
    FTM_EV_REREGISTER,
    FTM_EV_SYSTEM_WAIT,

    /* These commands are absorbed by the system filter */
    FTM_EV_FTM_IS_UP,
    FTM_EV_LOCAL_FTM_NOT_AVAILABLE,
    FTM_EV_LOCAL_FTM_NEVER_DETECTED,
    FTM_EV_PEND_RESPONSE_TIMEOUT,
    FTM_EV_FAILURE,
    FTM_EV_NACK_HW_FAIL,
    FTM_EV_NACK_BUSY,
    FTM_EV_NACK_BAD_CRC,
    FTM_EV_LOCAL_BAD_PACKET_RECVD,
    FTM_EV_LOCAL_BAD_PACKET_SENT,
    FTM_EV_LOCAL_FTM_NOT_IN_POLL_LIST,
    FTM_EV_LOCAL_UC_BUSY,
    FTM_EV_REGISTRATION_TIMEOUT,
    FTM_EV_LOCAL_GET_RX_BIT,
    FTM_EV_RID_AVAILABLE,
    FTM_EV_TRANSITION_IDLE,

    /* CR345 events for guided setup */
    FTM_EV_CONNECT_FTM,
    FTM_EV_CANCEL_CONNECT_FTM,
    FTM_EV_REG_TUNER,

    /* Event from the detection timer once it has expired */
    FTM_EV_DETECT_TIMER_EXPIRED,

    FTM_EV_CHECK_PRESENCE,
    FTM_EV_STOP_PRESENCE_CHECK,
    FTM_EV_LOST_RECHECK_TIMER_EXPIRED,

    /* ATTENTION: IF YOU UPDATE THE EVENT LIST INCREMENT THE NUMBER BELOW */
    FTM_NUMBER_EVENTS = (FTM_EV_LOST_RECHECK_TIMER_EXPIRED - FTM_EV_OFFSET)
};

typedef ULONG FTM_EVENT_ID;

/* Event for HDI messages - FTM_EV_HDI_RESPONSE */
typedef struct ftm_pl_hdi_response
{
    LONG  buffer_diff;
} FTM_PL_HDI_RESPONSE;

typedef struct ftm_pl_rid_available
{
    ULONG   receivedId;
} FTM_PL_RID_AVAILABLE;

#endif /* FTMEVENT_H */

