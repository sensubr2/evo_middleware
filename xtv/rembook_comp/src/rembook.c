/*****************************************************************************
*  Copyright  (c) 2004  : NDS - News Digital Systems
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
*  File Name           :  rembook.c
*  Author              :  Michal Kastner
*  Originated          :  22/06/04
*  Description         :  The Remote Booking Engine
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xporting.h"
#include "tdate.h"

/* project include files */
#include "bgtask.h"
#include "rembook_p.h"
#include "rembook_hist.h"
#include "rembook_ctlg.h"
#include "rembook_ntfy.h"
#include "rembook_version.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(REMB)
XDEBUG_DEFINE_FILE(__FILE__, REMB)

/* TODO - this definition should be in xporting.h */
/*#define SEMAPHORE_NOT_LOCKED    1*/

typedef struct _REMBOOK
{
    /*void*   semaphore_handle;*/
    XSTATUS xstatus;
} REMBOOK;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
#ifdef XTVSER_CONFIG_REMBOOK_ON
    static const char *REMB_VersionString = XTVSER_VERSION_STRING("RemBook", REMBOOK_VERSION);
#else
    static const char *REMB_VersionString = XTVSER_VERSION_STRING("RemBook", "Disabled");
#endif /* XTVSER_CONFIG_REMBOOK_ON */


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static REMBOOK TheRembookInst;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS REMBOOK_IsExpired(_in_ REMBOOK_CMD_EXPIRY_DATE cmd_exipry_date,
								  _out_ XBOOL *is_exipred);
#ifdef REMBOOK_CONFIG_DEBUG_ON
PRVFUNC void REMBOOK_PrintCmdHeaderPayload(_in_ REMBOOK_COMMAND* command);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_Init(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_Init)
    XSTATUS         xstatus;
  /*int             os_status   = X_NDS_OS_STATUS_OK;*/
    static XBOOL    initialized = XFALSE;

	xstatus = XDEBUG_REGISTER(REMB, XTRUE, NORMAL_DEBUG, REMB_VersionString, XDEBUG_UNIT_TEST_NONE);
	if (xstatus != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "REMBOOK_Init: XDEBUG_REGISTER failed (status = %d)", xstatus);
		xstatus = XSTATUS_OK;
	}

	XDEBUG_APIENTER_0(0u, "(void)");

    if ( !initialized )
    {
        initialized = XTRUE;

        TheRembookInst.xstatus = XSTATUS_NOT_AVAILABLE;

        xstatus = REMBOOK_CtlgInit();
        XERR_OK_GO(xstatus);

        xstatus = REMBOOK_CmdHistInit();
        XERR_OK_GO( xstatus);

        /* Init the notification after init the catalog and the history,
        * as after it is initiated, notifications may come */
        xstatus = REMBOOK_CmdNtfyInit();
        XERR_OK_GO( xstatus);

        /*
        os_status = X_NDS_OS_CreateSemaphore(&TheRembookInst.semaphore_handle, SEMAPHORE_NOT_LOCKED);
        XPORTING_XERR_OK_GO( os_status, xstatus);
        */
    }

	XDEBUG_EXIT_POINT;
    /* Don’t free resources even if initialization failed */
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown mechanism fix */
PUBFUNC XSTATUS REMBOOK_Term(void)
{
	XDEBUG_DEFINE_FUNC(REMBOOK_Term)
        /* Note that the returned statuses are not check
         * as we want to perform each call whatsoever.
         */
	XSTATUS xstatus = TheRembookInst.xstatus;

	XDEBUG_APIENTER_0(0u, "(void)");

	/* Set the TheRembookInst to NOT_AVAILABLE, as from now on we stop processing commands */
	TheRembookInst.xstatus = XSTATUS_NOT_AVAILABLE;

	/* Terminate all rembook modules' session */
	xstatus = REMBOOK_NtfyTerm();
	xstatus = REMBOOK_CmdHistTerm();
	xstatus = REMBOOK_CtlgTerm();

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
	return xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_Start(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_Start)

	XDEBUG_APIENTER_0(0u, "(void)");

    /* Init the notification after init the catalog and the history,
    * as after it is initiated, notifications may come */
    TheRembookInst.xstatus = REMBOOK_CmdNtfyStart();
    XERR_OK_GO( TheRembookInst.xstatus);

XDEBUG_EXIT_POINT;
    /* Don't free resources even if initialization failed */
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", TheRembookInst.xstatus);
    return TheRembookInst.xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdNtfyProcessCmd(REMBOOK_COMMAND* command)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdNtfyProcessCmd)

    XSTATUS xstatus = TheRembookInst.xstatus;
    XBOOL   is_found = XFALSE;
	XBOOL   is_expired = XFALSE;
#ifdef XDEBUG_MILESTONES
	REMBOOK_COMMAND_ID command_id = 0;
	XUSHORT cmd_expiry_year  = 0;
	XUCHAR  cmd_expiry_month = 0;
	XUCHAR  cmd_expiry_day   = 0;
#endif /*XDEBUG_MILESTONES*/

    /*XBOOL   is_semaphore_locked = XFALSE;*/
   /* int     os_status = X_NDS_OS_STATUS_OK;*/

    /* if the rembook's state is not OK, exit */
    XERR_OK_GO( TheRembookInst.xstatus);



    /*
    os_status = X_NDS_OS_RequestSemaphore(TheRembookInst.semaphore_handle);
    XPORTING_XERR_OK_GO( os_status, xstatus);
    is_semaphore_locked = XTRUE;
    */

#ifdef REMBOOK_CONFIG_DEBUG_ON
	REMBOOK_PrintCmdHeaderPayload(command);
#endif

#ifdef XDEBUG_MILESTONES
	command_id       =  CMD_GET_ID(*command);
	cmd_expiry_year  = EXPIRY_DATE_GET_DAY(CMD_GET_EXPIRY_DATE(*command));
	cmd_expiry_month = EXPIRY_DATE_GET_MONTH(CMD_GET_EXPIRY_DATE(*command));
	cmd_expiry_day   = EXPIRY_DATE_GET_YEAR(CMD_GET_EXPIRY_DATE(*command));
	MIL_LOG_4(xstatus,REMBOOK_COMMAND_ID_AND_EXPIRATION__CMD_ID_d_CMD_EXP_YEAR_d_CMD_EXP_MONTH_d_CMD_EXP_DAY_d,
					  command_id,cmd_expiry_year,cmd_expiry_month,cmd_expiry_day);
#endif /*XDEBUG_MILESTONES*/

    switch ( CMD_GET_SYNTAX(*command) )
    {
        case CMD_SYNTAX_XSI_LOCATOR:
			/* The command should be executed only in case it's expiration date is not due */
			xstatus = REMBOOK_IsExpired (CMD_GET_EXPIRY_DATE(*command),&is_expired);
			XERR_OK_GO(xstatus);
			if (!is_expired)
			{
				/* Event will be booked only if it is not found in the command history db */
				xstatus = REMBOOK_CmdHistFind(CMD_GET_ID(*command), CMD_GET_EXPIRY_DATE(*command), &is_found);
				XERR_OK_GO(xstatus);
				if ( !is_found )
				{
					xstatus = REMBOOK_CtlgBook(CMD_GET_PAYLOAD(*command));
					/* The command should be stored in the command history only if the event was booked.
					 * This is the reason why the XERR_OK_GO after REMBOOK_CtlgBook() */
					XERR_OK_GO(xstatus);
					REMBOOK_CmdHistAdd(CMD_GET_ID(*command), CMD_GET_EXPIRY_DATE(*command));
					/* The return value is not checked as nothing should be done
					* if it fails to add the command to the command history */
				}
			}
            break;
        default:
            break;
    }

XDEBUG_EXIT_POINT;
    /*
    if ( is_semaphore_locked)
    {
        os_status = X_NDS_OS_ReleaseSemaphore(TheRembookInst.semaphore_handle);
        XPORTING_EXIT_XERR_OK_GO( os_status, &TheRembookInst.xstatus);
    }
    */
    return xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_ProcessMsg(XMSG* msg)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_ProcessMsg)
    XSTATUS xstatus = TheRembookInst.xstatus;

	XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);
   
    /* if the rembook's state is not OK, exit */
    XERR_OK_GO( TheRembookInst.xstatus);

    /* Check that the received message is relevant */
    if ( msg->XCLASS != BGTASK_MSG_CLASS_REMBOOK)
    {
        XDEBUG_ERROR_1(0u, "Illegal message class [%d] \n", msg->XCLASS);
        XERR_RAISE(xstatus, XSTATUS_PARAM_ERROR);
    }

    switch ( msg->XTYPE )
    {
        case REMBOOK_MSG_TYPE_NOTIFY:
            xstatus = REMBOOK_CmdNtfyProcessMsg(msg);
            break;

        default:
            /* The xstatus remains OK, though nothing has been done */
            break;
    }

XDEBUG_EXIT_POINT;
	/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
	if (TheRembookInst.xstatus == XSTATUS_NOT_AVAILABLE)
	{
		XERR_RAISE(xstatus, XSTATUS_NOT_AVAILABLE);
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", xstatus);
    return xstatus;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS REMBOOK_IsExpired(_in_ REMBOOK_CMD_EXPIRY_DATE cmd_exipry_date, _out_ XBOOL *is_expired)
/*!<
\Description: Checks if the expiration date of the required event has expired
\Parameters:
\- cmd_exipry_date : the event to be checked
\- is_exipred: XTRUE if the command has expired, XFALSE otherwise
\Returns: XSTATUS_OK if succesful, an error value otherwise.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(REMBOOK_IsExpired)

	TDATE_GREGORIAN gregorian_expiration;
	XTIME           xtime_expiration;
	XTIME           xcurrent_time = XTIME_ZERO;
	int             xtime_cmp     = 0;
	XSTATUS         xstatus       = TheRembookInst.xstatus;

	*is_expired = XFALSE;
	/* convert a gregorian time to xtime */
	gregorian_expiration.year = EXPIRY_DATE_GET_YEAR(cmd_exipry_date);
	gregorian_expiration.month = EXPIRY_DATE_GET_MONTH(cmd_exipry_date);
	gregorian_expiration.day = EXPIRY_DATE_GET_DAY(cmd_exipry_date);
	/* Set the gregorian time to the latest possible for the same date */
	gregorian_expiration.hours = 23;
	gregorian_expiration.mins = 59;
	gregorian_expiration.secs = 59;
	gregorian_expiration.wkday = 0; /* irrelevant */
	gregorian_expiration.milli = 999;

	xstatus = TDATE_FromGregorian(&gregorian_expiration, &xtime_expiration);
	XERR_OK_GO( xstatus );

	/* get current xtime */
	xstatus = TDATE_GetCurrent(&xcurrent_time);
	XERR_OK_GO( xstatus );
	/* Check whether the expiration time is due */
	xtime_cmp = TDATE_Compare (xtime_expiration, xcurrent_time);
	if (xtime_cmp == (-1)) /* xtime_expiration < xcurrent_time */
	{
		*is_expired = XTRUE;
		/* Print debug information */
		XDEBUG_LOW_REPORT_0(0u, "Command Has Expired");
		XDEBUG_LOW_REPORT_1(0u, "Expiration date in XTIME: %d \n", xtime_expiration.time);
		XDEBUG_LOW_REPORT_1(0u, "Current date in XTIME:   %d \n", xcurrent_time.time);
	}

	XDEBUG_EXIT_POINT;
	return xstatus;
}

#ifdef REMBOOK_CONFIG_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC void REMBOOK_PrintCmdHeaderPayload(_in_ REMBOOK_COMMAND* command)
/*!<
\Description: Prints out an event header received in a remote booking command
\Parameters:
\- event : the command which its header is to be printed
\Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(REMBOOK_PrintCmdHeader)
   	XDEBUG_LOW_REPORT_0(0u, "---------------   REMOTE BOOKING HEADER START  --------------- \n");

	XDEBUG_LOW_REPORT_1(0u, "Command Syntax: = %d", CMD_GET_SYNTAX(*command));
	XDEBUG_LOW_REPORT_1(0u, "Command id: = %d", CMD_GET_ID(*command));
	XDEBUG_LOW_REPORT_3(0u, "Command's expiration date:   %02d/%02d/%04d \n",
						EXPIRY_DATE_GET_DAY(CMD_GET_EXPIRY_DATE(*command)),
						EXPIRY_DATE_GET_MONTH(CMD_GET_EXPIRY_DATE(*command)),
						EXPIRY_DATE_GET_YEAR(CMD_GET_EXPIRY_DATE(*command)));
	
	XDEBUG_LOW_REPORT_0(0u, "---------------   REMOTE BOOKING HEADER END   ---------------- \n");
	
}

#endif
									

