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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Remote Booking Module					              *
*  File Name           :  remotebook.h		                                  *
*  Author              :  Aditya Agarwal                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Remote Booking module        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.00.0.0  $$Author:adityaa  $$Date:   Apr 28 2008 16:34:04  $ *
*                                                                             *
******************************************************************************/

#ifndef _REMOTEBOOK_H
#define _REMOTEBOOK_H



#define     _in_
#define     _out_
#define     _in_out_

#define REMOTE_BOOK_SI_LOCATOR         (0x03)
#define REMOTE_BOOK_IP_LOCATOR         (0x04)

/*********************External enumarations*****************************/
typedef enum _REMOTE_BOOKING_STATUS
{
    REMOTE_BOOKING_STATUS_OK    								        = 0,
    REMOTE_BOOKING_STATUS_EVENT_ALREADY_BOOKED				 = 1,
    REMOTE_BOOKING_STATUS_EXCEEDS_BOOKING_LIMIT			        = 2,
    REMOTE_BOOKING_STATUS_EXCEEDS_COLLECTION_BOOKING_LIMIT	 = 3,
    REMOTE_BOOKING_STATUS_XTV_NOT_SUPPORTED                                   = 4,
    REMOTE_BOOKING_STATUS_CARD_NOT_INSERTED                                   = 5,
    REMOTE_BOOKING_STATUS_CARD_NOT_PAIRED					        = 6,
    REMOTE_BOOKING_STATUS_EVENT_NOT_FOUND					        = 7,
    REMOTE_BOOKING_STATUS_INVALID_REQUEST				                = 8,
    REMOTE_BOOKING_STATUS_PPV_NOT_ALLOWED                                        = 9,
    REMOTE_BOOKING_STATUS_SERVICE_NOTINVIEW                                     = 10,
    REMOTE_BOOKING_STATUS_INVALID_SERIESID                                         = 11,
    REMOTE_BOOKING_STATUS_COMMIT_FAILED                         = 12,
    REMOTE_BOOKING_STATUS_UNKNOWN_ERROR                         = 13,
    REMOTE_BOOKING_STATUS_DEVICE_NOT_ALLOWED                    = 14, /* remote booking not allowed for the current device*/
    REMOTE_BOOKING_STATUS_PIN_ENTRY_REQUIRED                    = 15,
    REMOTE_BOOKING_STATUS_CONFLICT_EXIST                            = 16
} REMOTE_BOOKING_STATUS;

/*********************External Structures*****************************/
/*
  * This structure defined based on the EMM payload for remote booking request, which could be
  * used as common payload structure for remote booking request from all sources EMM/CDs.
  *
  * If payload from SOURCE1 having additional data, then new field going to be added here.
  */
typedef struct _MSG_TYPE_SI_LOCATOR
{
	DVB_EVENT_REF	event_ref;
	BOOLEAN  keep			;
	BOOLEAN recording		;
	UBYTE	reserved		;
	UBYTE 	options			;
	USHORT  start_day		;
	ULONG	start_time		;
	UBYTE 	parental_rating	;
	ULONG	duration		;
	UBYTE	title_length	;
	UBYTE	*title			;
	USHORT  series_id		;
	ULONG	prog_id			;
}MSG_TYPE_SI_LOCATOR;

typedef union _CMD_PAYLOAD
{
    MSG_TYPE_SI_LOCATOR si_locator;
    IP_EVENT_LOC        ip_locator;
}CMD_PAYLOAD;

typedef struct _REMOTE_BOOKING_MESSAGE
{
    UBYTE       cmd_syntax;
    ULONG       cmd_id;
    USHORT      cmd_expiry_date;
    CMD_PAYLOAD cmd_payload;
}REMOTE_BOOKING_MESSAGE;

typedef struct _PDL_REMOTE_BOOKING_INFO
{
    BOOLEAN is_callback_req;
    USHORT  max_retry;
    ULONG   retry_delay;
}PDL_REMOTE_BOOKING_INFO;

/*
  * Introduced to handle remote booking requests based on project specific requirements
  *
  * For Example, Booking of IPPV event may be required for SRS requests and may not be required
  * for EMM booking requests
  */
typedef struct _REMOTE_BOOKING_CONFIG_PARAMS
{
    USHORT    xtv_commit_option;
    UBYTE       ppv_event_allowed;
}REMOTE_BOOKING_CONFIG_PARAMS;

typedef struct _REMOTE_BOOKING_PAYLOAD
{
    CMD_PAYLOAD             *cmd_payload;
    REMOTE_BOOKING_CONFIG_PARAMS *config_params;
}REMOTE_BOOKING_PAYLOAD;


/*********************External Functions exposed*****************************/

/****************************************************************************************/
/* Function: REMOTEBOOK_InitGlobals															*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void REMOTEBOOK_InitGlobals(void);

/*************************************************************************/
/* Function:     ENGAPIXtvEimProcessRemoteBooking                   	 */
/*                                                                       */
/*                                                                       */
/* Parameters:   _in_    seconds                                         */
/*               _out_   ansi_time                                       */
/*************************************************************************/
STATUS
	REMOTEBOOK_ProcessRemoteBooking(UBYTE *payload);

/*************************************************************************/
/* Function:     RemoteBooking_InitCmdId                   	 			 */
/*                                                                       */
/*                                                                       */
/*************************************************************************/
STATUS
	REMOTEBOOK_InitCmdId(void);

/*************************************************************************/
/* Function:     RemoteBooking_ResetCmdIdToDefault                   	 */
/*                                                                       */
/*                                                                       */
/*************************************************************************/

void
    REMOTEBOOK_ResetCmdIdToDefault(void);

/*************************************************************************/
/* Function:     REMOTEBOOK_BookEvent                                    */
/*                                                                       */
/* Description: Function To Book the schedule events for recording (or)  */
/* reminder. Series booking also be processed if that given event locator*/
/* is DVB Event locator													 */
/*																		 */
/* In Params:				                                             */
/* REMOTE_BOOKING_PAYLOAD - has DVB event ref as mandatory				 */
/*											                             */
/* Out params:															 */
/* rem_book_status - can be any value, refer REMOTE_BOOKING_STATUS       */
/* booked_xtv_event_loc - temp xtv locator from XCATALOG if booking done */
/*                                                                       */
/* Return: STATUS														 */
/* If payload can be processed successfully STATUS is OK eventhough		 */
/* Booking status might have failure reasons                             */
/*																		  */
/*************************************************************************/
STATUS REMOTEBOOK_BookEvent(_in_ REMOTE_BOOKING_PAYLOAD *rem_book_payload,
                                                                   _out_ REMOTE_BOOKING_STATUS *rem_book_status,
                                                                   _out_ LOCATOR *booked_xtv_event_loc);

/****************************************************************************************/
/* Function: REMOTEBOOK_UpdateRemoteBookConfigCache                                     */
/*                                                                                      */
/* Description: Function To update the handled EMM id into the cache                    */
/*                                                                                      */
/* Returns: STATUS                                                                      */
/*                                                                                      */
/*Parameters: REMOTE_BOOKING_MESSAGE  - The data required to be persisted               */
/*                                      in NVRAM for handled EMM's                      */
/*                                                                                      */
/****************************************************************************************/
STATUS REMOTEBOOK_UpdateRemoteBookConfigCache(_in_ REMOTE_BOOKING_MESSAGE *remote_book_msg);

#endif  /* _REMOTEBOOK_H */

