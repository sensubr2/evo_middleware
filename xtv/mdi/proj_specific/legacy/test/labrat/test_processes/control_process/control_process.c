/*****************************************************************************\
Copyright (C) 2006  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:  The main entry point to initilizie the
labrat services and the cominucation layer

\*****************************************************************************/
/**********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
**********************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include <stdio.h>
#include <pthread.h>
#include <sys/select.h>
#include <xtvtypes.h>
#include <tdate.h>
#include "xdebug.h"


#include "lrt_time.h"

/*****************************************************************************\
\ Definitions
\*****************************************************************************/
#define SLEEP_DURATION_IN_SECONDS	30



/*****************************************************************************\
\ Main
\*****************************************************************************/
void main(int argc, char *argv[])
{
/* to verify */
/*	
	printf("Init XDEBUG \n");
	XDEBUG_Init();
	printf("Start XDEBUG \n");
	XDEBUG_Start(); */
	printf("Calling LRT_TARGET_Init(%s).\n\n",argv[0]);
	LRT_TARGET_Init(argv[0]);


	while(1)
	{
		printf("...");
		sleep(SLEEP_DURATION_IN_SECONDS);
	}
}


XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
							   _out_ XTIME *pLocal_time)
{
	XSTATUS	status = XSTATUS_OK;
	XLONG	utc_offset;
		
	/* Get offset from UTC */
	status = TDATE_GetTimeZone(&utc_offset);
    
    /* Add offset to the given UTC time */
	if (!status)
        *pLocal_time = TDATE_Add (utc_time, utc_offset);

    return status;
}
