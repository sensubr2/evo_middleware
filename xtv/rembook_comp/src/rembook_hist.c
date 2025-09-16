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
*  File Name           :  rembook_hist.c
*  Author              :  Michal Kastner
*  Originated          :  21/07/04
*  Description         :  Implements the REMBOOK's History Interface
******************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "tdate.h"
/*#include "bgbook.h"*/

/* project include files */
#include "rembook_p.h"
#include "rembook_hist.h"
#include "cmdhist.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, REMB)

typedef struct _HIST_CLIENT
{
    XSTATUS     xstatus;
} HIST_CLIENT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static HIST_CLIENT TheHistClientInst = {XSTATUS_NOT_AVAILABLE};
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistInit(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdHistInit)

    static XBOOL    initialized     = XFALSE;

    if ( !initialized )
    {
        initialized = XTRUE;

        TheHistClientInst.xstatus = CMDHIST_Init();
        XERR_OK_GO(TheHistClientInst.xstatus);
    }

XDEBUG_EXIT_POINT;
    /* Dont free resources even if initialization failed */
    return TheHistClientInst.xstatus;
}


/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_CmdHistTerm(void) 
{
	XDEBUG_DEFINE_FUNC(REMBOOK_CmdHistTerm)
        /* Note that the returned statuses are not check
         * as we want to perform each call whatsoever.
         */	
        XSTATUS xstatus = TheHistClientInst.xstatus;

	/* Set the TheHistClientInst to NOT_AVAILABLE, as from now on we stop caching commands */
	TheHistClientInst.xstatus = XSTATUS_NOT_AVAILABLE;

	xstatus = CMDHIST_Term();
	XERR_OK_GO(xstatus);

XDEBUG_EXIT_POINT;

	return xstatus;
}


/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistFind( _in_ REMBOOK_COMMAND_ID command_id,
                                     _in_ REMBOOK_CMD_EXPIRY_DATE command_expiry_date,
                                     _out_ XBOOL *found)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdHistFind)

    XSTATUS             xstatus = TheHistClientInst.xstatus;
    TDATE_GREGORIAN gregorian_expiration;
    XTIME           xtime_expiration;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheHistClientInst.xstatus);

    /* Convert between REMBOOK_CMD_EXPIRY_DATE and CMDHIST_EXPIRATION */
    gregorian_expiration.year = EXPIRY_DATE_GET_YEAR(command_expiry_date);
    gregorian_expiration.month = EXPIRY_DATE_GET_MONTH(command_expiry_date);
    gregorian_expiration.day = EXPIRY_DATE_GET_DAY(command_expiry_date);
    gregorian_expiration.hours = 0;
    gregorian_expiration.mins = 0;
    gregorian_expiration.secs = 0;
    gregorian_expiration.wkday = 0;
    gregorian_expiration.milli = 0;
    TDATE_FromGregorian(&gregorian_expiration, &xtime_expiration);

    xstatus = CMDHIST_FindCommand((CMDHIST_COMMAND_ID)command_id, (CMDHIST_EXPIRATION)xtime_expiration.time, found);
    XERR_OK_GO(xstatus);

XDEBUG_EXIT_POINT;
    return xstatus;
}

/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CmdHistAdd( _in_ REMBOOK_COMMAND_ID command_id, _in_ REMBOOK_CMD_EXPIRY_DATE command_expiry_date)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CmdHistAdd)

    TDATE_GREGORIAN gregorian_expiration;
    XTIME           xtime_expiration;
    XSTATUS         xstatus = TheHistClientInst.xstatus;

    /* If hist_client's state is not OK, exit */
    XERR_OK_GO(TheHistClientInst.xstatus);

    /* Convert between REMBOOK_CMD_EXPIRY_DATE and CMDHIST_EXPIRATION */
    gregorian_expiration.year = EXPIRY_DATE_GET_YEAR(command_expiry_date);
    gregorian_expiration.month = EXPIRY_DATE_GET_MONTH(command_expiry_date);
    gregorian_expiration.day = EXPIRY_DATE_GET_DAY(command_expiry_date);
    gregorian_expiration.hours = 0;
    gregorian_expiration.mins = 0;
    gregorian_expiration.secs = 0;
    gregorian_expiration.wkday = 0;
    gregorian_expiration.milli = 0;
    TDATE_FromGregorian(&gregorian_expiration, &xtime_expiration);

    xstatus =  CMDHIST_AddCommand((CMDHIST_COMMAND_ID)command_id, (CMDHIST_EXPIRATION)xtime_expiration.time);
    XERR_OK_GO(xstatus);

XDEBUG_EXIT_POINT;
    return xstatus;
}


