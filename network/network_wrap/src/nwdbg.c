/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  
*  Task/Module Name    :  Network Wrapper
*  File Name           :  nwdbg.c
*  Author              :  Susant R
*
*  Description         : Debug function for network wrapper                       
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"

void NetWrapDebug(const char *msg_str, ...);
static int NWGetCurrentLocalTimeString(char *d);

extern	void SendRs232Info(char *debug_str);
void NetWrapDebug(const char *msg_str, ...)
{
    char error_buffer[256];
    va_list argptr;

    /* Time stamp */
	memset(error_buffer,'\0',sizeof(error_buffer));
    strcpy(error_buffer, "NETW: ");
    NWGetCurrentLocalTimeString(error_buffer + 6);

    /* Error message */
    va_start(argptr, msg_str);
    vsprintf(error_buffer + 21, msg_str, argptr);
    va_end(argptr);

    /* RS232 TX */
#ifdef PRINTF_SUPPORTED
    printf(error_buffer);
    printf("\n");
#else

#endif
}

static int NWGetCurrentLocalTimeString(char *d)
{
    NDS_TIME CurrentTime;
    unsigned int hours, mins, secs;
    /* Counter to allow us to detect problems in the drivers related
    to missing and duplicated telegrams */
    static USHORT counter = 0;

    if (APIGetLocalNdsCurrentTime(&CurrentTime) == OK)
    {
        secs = CurrentTime.mutc % 60;
        CurrentTime.mutc /= 60;
        mins = CurrentTime.mutc % 60;
        hours = CurrentTime.mutc / 60;
    }
    else
    {
        hours = mins = secs = 0;
    }

    counter++;
    return sprintf(d, "%02u:%02u:%02u-%05u ", hours, mins, secs, counter);
}


