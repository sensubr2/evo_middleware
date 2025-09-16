/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  rembook_ntfy.c
*  Author              :  Michal Kastner
*  Originated          :  25/07/04
*  Description         :  Implements the REMBOOK's Notify Interface
******************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "bgtask.h"

/* project include files */
#include "rembook_p.h"
#include "ivg_nl.h"
#include "rembook_ntfy.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, REMB)

#define NL_EVENT                info.l[0]
#define NL_HANDLE               info.l[1]
#define REMBOOK_NL_CLIENT_ID    1
#define REMBOOK_CP_ID           4095
#define MAX_MAIL_DATA_BUF_SIZE  200

/* A special XERR_OK_GO for NL APIs as they don't return XSTATUS but int */
#define NL_XERR_OK_GO(nds_status, xstatus) \
        { \
            if (nds_status != NL_OK) \
            { \
                xstatus = XSTATUS_ERROR; \
            } \
            else \
            { \
                xstatus = XSTATUS_OK; \
            } \
            XERR_OK_GO( xstatus ); \
        }

typedef struct _NTFY_CLIENT
{
    NL_NOTIFY_NATIVE_CLIENT *notify_native_client;
	XSTATUS                 xstatus;
} NTFY_CLIENT;



/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static NTFY_CLIENT TheNtfyClientInst;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


PRVFUNC void    CMDNTFY_Callback( _in_ int client_id, _in_ unsigned long event, _in_ unsigned long handle);
PRVFUNC XSTATUS CMDNTFY_ProcessNotificationArrived( _in_ unsigned long nl_handle);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyInit(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdNotifyInit)

    static XBOOL    initialized     = XFALSE;
    /*XBOOL           nl_registered   = XFALSE;*/
    XSTATUS         xstatus = XSTATUS_OK;

    if ( !initialized )
    {
        initialized = XTRUE;
        TheNtfyClientInst.notify_native_client = CMDNTFY_Callback;
		TheNtfyClientInst.xstatus = XSTATUS_NOT_AVAILABLE;
    }

	//XDEBUG_EXIT_POINT;
    /* Dont free resources even if initialization failed */
    return xstatus;
}
/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_NtfyTerm(void)
{
	XDEBUG_DEFINE_FUNC(REMBOOK_NtfyTerm)
        /* Note that the returned statuses are not check
         * as we want to perform each call whatsoever.
         */
	XSTATUS xstatus = TheNtfyClientInst.xstatus;

	/* Set the TheNtfyClientInst to NOT_AVAILABLE, as from now on we stop processing commands */
	TheNtfyClientInst.xstatus = XSTATUS_NOT_AVAILABLE;

	//XDEBUG_EXIT_POINT;

	return xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyStart(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdNtfyStart)

    int nl_status = NL_INVALID_HANDLE;
    /*
    static XBOOL    initialized     = XFALSE;
    XBOOL           nl_registered   = XFALSE;
    */
    if ( TheNtfyClientInst.xstatus == XSTATUS_NOT_AVAILABLE )
    {
        nl_status = NL_RegisterNativeClient(REMBOOK_NL_CLIENT_ID,
                                            TheNtfyClientInst.notify_native_client,
                                            REMBOOK_CP_ID);
        NL_XERR_OK_GO(nl_status, TheNtfyClientInst.xstatus);
        /*nl_registered = XTRUE;*/
    }

XDEBUG_EXIT_POINT;
    /* Dont free resources even if initialization failed */
    return TheNtfyClientInst.xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyProcessMsg( _in_ XMSG* nl_msg)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdNtfyProcessMsg)

    XSTATUS xstatus = TheNtfyClientInst.xstatus;

    /* If ntfy_client's state is not OK, exit */
    XERR_OK_GO(TheNtfyClientInst.xstatus);

    /* Check that the recieved message is relevant */
    if ( nl_msg->XTYPE != REMBOOK_MSG_TYPE_NOTIFY)
    {
        XDEBUG_ERROR_1(0u, "Illegal message type [%d] \n", nl_msg->XTYPE);
        XERR_RAISE(xstatus, XSTATUS_PARAM_ERROR);
    }

    /* Process according to message type */
    /* TODO - define a debug function that prints the message in text */
    XDEBUG_LOW_REPORT_1(0u, "Message event = %d \n", nl_msg->NL_EVENT);

#ifdef XDEBUG_MILESTONES
	MIL_LOG_1(xstatus,REMBOOK_BROADCAST_NOTIFICATION_ARRIVED__MESSAGE_EVENT_d,nl_msg->NL_EVENT);
#endif /* XDEBUG_MILESTONES */

    switch ( nl_msg->NL_EVENT )
    {
        case BROADCAST_NOTIFICATION_ARRIVED:
		    xstatus = CMDNTFY_ProcessNotificationArrived(nl_msg->NL_HANDLE);
            break;

        case BROADCAST_NOTIFICATION_UPDATE:
        case BROADCAST_NOTIFICATION_DELETED:
        default:
            /* The xstatus remains OK, though nothing has been done */
            break;
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void CMDNTFY_Callback( _in_ int client_id, _in_ unsigned long event, _in_ unsigned long handle)
/*!<
  \Description: The callback function given to the NL upon registration
  \Parameters:  TBD by NL interface
      \-
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDNTFY_Callback)

    XMSG  msg;

    /* send the bgbook task an appropriate message */
    msg.XCLASS        = BGTASK_MSG_CLASS_REMBOOK;
    msg.XTYPE         = REMBOOK_MSG_TYPE_NOTIFY;
    msg.NL_EVENT      = event;
    msg.NL_HANDLE     = handle;

    BGTASK_SendMessage(&msg);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CMDNTFY_ProcessNotificationArrived( _in_ unsigned long nl_handle)
/*!<
  \Description:  Processes a iVG_BROADCAST_NOTIFICATION_ARRIVED message
  \Parameters:
      \- nl_handle : a handle to the notification to be processed
  \Returns:  XSTATUS_OK
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDNTFY_ProcessNotificationArrived)

    int             i;
    int             data_length = 0;
    int             data_offset = 0;
    int             nl_status;
    char            data_buffer[MAX_MAIL_DATA_BUF_SIZE];
    unsigned long   content_provider_id;
    REMBOOK_COMMAND rembook_command;
    XSTATUS         xstatus = TheNtfyClientInst.xstatus;

    /* If ntfy_client's state is not OK, exit */
    XERR_OK_GO(TheNtfyClientInst.xstatus);

    nl_status = NL_INVALID_HANDLE; 
    /* Get the Notification payload from the NL */
    nl_status = NL_GetBroadcastNotificationPayload ( nl_handle,
													MAX_MAIL_DATA_BUF_SIZE,
													&data_length,
													data_buffer );
    XDEBUG_LOW_REPORT_2(0u, "iVG_NL_GetBroadcastNotificationPayload ret %d handle %d\n", nl_status, nl_handle);
    NL_XERR_OK_GO(nl_status, xstatus);

    /* Remove the notification from the NL database */
    nl_status = NL_MarkBroadcastNotification(nl_handle, SYSTEM_MARK, REMOVE_NOTIFICATION);
    XDEBUG_LOW_REPORT_2(0u, "iVG_NL_MarkBroadcastNotification ret %d handle %d\n", nl_status, nl_handle);
    NL_XERR_OK_GO(nl_status, xstatus);

    /* loop on descriptors to get the payload */
    while (data_offset < data_length)
    {
        i = 5;

        i++;
        switch ( (unsigned char)data_buffer[data_offset])
        {
            case NL_CONTENT_PROVIDER_DESCRIPTOR:
                content_provider_id =
                        ((unsigned char)data_buffer[data_offset+2]) *256*256*256 +
                        ((unsigned char)data_buffer[data_offset+3]) *256*256 +
                        ((unsigned char)data_buffer[data_offset+4]) *256 +
                        (unsigned char)data_buffer[data_offset+5];
                break;
            case NL_USER_DATA_DESCRIPTOR:
                o_memcpy (rembook_command, &(data_buffer[data_offset+2]), MAX_COMMAND_SIZE);
                break;
            default:
                break;
        }
        data_offset += (int)data_buffer[data_offset+1] + 2;
    }

    /* Process the NL according to the CP_ID */
    switch ( content_provider_id)
    {
        case REMBOOK_CP_ID:
            /* Pass the user_data to REMBOOK for proccessing */
            xstatus = REMBOOK_CmdNtfyProcessCmd(&rembook_command);
            XERR_OK_GO(xstatus);
            break;
        default:
            XERR_RAISE(xstatus, XSTATUS_PARAM_ERROR);
    }

XDEBUG_EXIT_POINT;
    return xstatus;
}

