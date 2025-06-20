/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  LPS                                                 *
*  Task/Module Name    :  Remote Booking Module [EMM based]                   *
*  File Name           :  lpsapi_remotebook.h                                 *
*  Author              :  Aditya Agarwal                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Remote Booking module        *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _LPSAPI_REMOTEBOOK_H
#define _LPSAPI_REMOTEBOOK_H

#include "apicaprv.h"
#include "apidbm.h"

#include "service_common.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"

#include "remotebookhelper.h"

#define     _in_
#define     _out_
#define     _in_out_

/*Book schdeule event*/
#define REMOTE_BOOK_SI_LOCATOR         (0x03)
/*Book on demand event*/
#define REMOTE_BOOK_IP_LOCATOR         (0x04)

/*********************External enumarations*****************************/

/*********************External Structures*****************************/
/*
  * This structure defined based on the EMM payload for remote booking request, which could be
  * used as common payload structure for remote booking request from all sources EMM/CDs.
  *
  * If payload from SOURCE1 having additional data, then new field going to be added here.
  */
typedef struct _MSG_TYPE_SI_LOCATOR
{
    DVB_EVENT_REF   event_ref;
    BOOLEAN  keep           ;
    BOOLEAN recording       ;
    BOOLEAN is_operator_initiated; // 0 - User initiated, 1- Operator initiated.
    UBYTE   reserved        ;
    UBYTE   options         ;
    USHORT  start_day       ;
    ULONG   start_time      ;
    UBYTE   parental_rating ;
    ULONG   duration        ;
    UBYTE   title_length    ;
    UBYTE   *title          ;
    USHORT  series_id       ;
    ULONG   prog_id         ;
}MSG_TYPE_SI_LOCATOR;

/*Data2IRD command payload*/
typedef union _CMD_PAYLOAD
{
    MSG_TYPE_SI_LOCATOR si_locator;
    IP_EVENT_LOC        ip_locator;
}CMD_PAYLOAD;

/*Remote booking message*/
typedef struct _REMOTE_BOOKING_MESSAGE
{
    UBYTE       cmd_syntax;
    ULONG       cmd_id;
    USHORT      cmd_expiry_date;
    CMD_PAYLOAD cmd_payload;
}REMOTE_BOOKING_MESSAGE;

/*PDL booking informations*/
typedef struct _PDL_REMOTE_BOOKING_INFO
{
    BOOLEAN is_callback_req;
    USHORT  max_retry;
    ULONG   retry_delay;
}PDL_REMOTE_BOOKING_INFO;

/*Remote booking payload*/
typedef struct _REMOTE_BOOKING_PAYLOAD
{
    CMD_PAYLOAD             *cmd_payload;
    REMOTE_BOOKING_CONFIG_PARAMS *config_params;
}REMOTE_BOOKING_PAYLOAD;

/*********************External Functions exposed***********************/

/*************************************************************************/
/* Function:     LPS_API_REMOTEBOOK_ProcessRemoteBooking                 */
/*                                                                       */
/* Returns:      status                                                  */
/*                                                                       */
/* Parameters:   _in_    payload                                         */
/*                                                                       */
/*************************************************************************/
STATUS
    LPS_API_REMOTEBOOK_ProcessRemoteBooking(_in_ UBYTE *payload);

/*************************************************************************/
/* Function:     LPS_API_REMOTEBOOK_InitCmdId                            */
/*    Intilized command id from storage utill.                           */
/* Returns:      status                                                  */
/*                                                                       */
/*************************************************************************/
STATUS
    LPS_API_REMOTEBOOK_InitCmdId(void);

/*************************************************************************/
/* Function:     LPS_API_REMOTEBOOK_ResetCmdIdToDefault                  */
/*                                                                       */
/*     Intilized command id to default                                   */
/*************************************************************************/
void
    LPS_API_REMOTEBOOK_ResetCmdIdToDefault(void);

/**************************************************************************/
/* Function: LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache               */
/*                                                                        */
/* Description: Function To update the handled EMM id into the cache      */
/*                                                                        */
/* Returns: STATUS                                                        */
/*                                                                        */
/*Parameters: REMOTE_BOOKING_MESSAGE  - The data required to be persisted */
/*                                      in NVRAM for handled EMM's        */
/*                                                                        */
/**************************************************************************/
STATUS
    LPS_API_REMOTEBOOK_UpdateRemoteBookConfigCache(_in_ REMOTE_BOOKING_MESSAGE *remote_book_msg);

/**************************************************************************/
/* Function: LPS_API_REMOTEBOOK_BookEvent                                 */
/*                                                                        */
/* Description: Function To book the SI event remotely.                   */
/*                                                                        */
/* Returns: STATUS                                                        */
/*                                                                        */
/*Parameters: _in_ REMOTE_BOOKING_MESSAGE  - The data required to book    */
/*                                                                        */
/**************************************************************************/
STATUS
    LPS_API_REMOTEBOOK_BookEvent(_in_ REMOTE_BOOKING_MESSAGE *rem_book_msg);

/**************************************************************************/
/* Function: LPS_API_REMOTEBOOK_ParsePayload                              */
/*                                                                        */
/* Description: To Parse the EMM received for Remote Booking.             */
/*                                                                        */
/* Returns: STATUS                                                        */
/*                                                                        */
/*Parameters: _in_ payload                                                */
/*Parameters: _out_ REMOTE_BOOKING_MESSAGE *                              */
/*Parameters: _out_ BOOLEAN *                                             */
/*                                                                        */
/**************************************************************************/
STATUS
    LPS_API_REMOTEBOOK_ParsePayload(_in_ UBYTE *payload,
        _out_ REMOTE_BOOKING_MESSAGE *remote_book_msg, _out_ BOOLEAN *duplicate);

#endif  /* _LPSAPI_REMOTEBOOK_H */

