
/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name                : Evolution
*  Task/Module Name            : RFB Server
*  File Name                   : rfb_debug.c
*  Author                      : Karthik S & Sivakumar A
*  Originated                  : 16/09/2011
*
*  Description                 : Provides the debugging mechanism for RFB
*
******************************************************************************/
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <fcntl.h>

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "memman.h"
#include "memman_api.h"
#include "semaphore.h"

#include "ucos.h"

#include "rfb_if.h"
#include "rfb_debug.h"


#define SHIM_MILLI_SECONDS_PER_SECOND  1000U
#define SHIM_NANO_SECONDS_PER_MILLI_SECOND 1000000U
static const char rfb_loglevels[RFB_MAX_LOG_LEVEL][10] = {"FATAL","ERROR","DBGH","DBGL","ENTRY","EXIT",">>","<<"};

long rfb_DbgOSGetClockTime(unsigned long *ulmillsec)
{
    ULONG ulSecs, ulNSecs;
    long retval;
 
    retval = OS_GetClockTime(&ulSecs, &ulNSecs);

    if (retval != -1)
    {
         *ulmillsec  = ulSecs* SHIM_MILLI_SECONDS_PER_SECOND;
         *ulmillsec += (ulNSecs/SHIM_NANO_SECONDS_PER_MILLI_SECOND);
    }
    else
    {
       printf("OS_GetClockTime() failed with errno = %d \n", errno);
    }

    return retval;
}


void rfb_debug(RFB_SERVER_LOG_LEVEL level, const char *function, unsigned int line, char *msg,...)
{
    va_list argptr;
    char buf_line[512];
    unsigned int buf_len = 0;

    unsigned long ulmillsec; 
    rfb_DbgOSGetClockTime(&ulmillsec);

    buf_len += sprintf(buf_line,"RFB [%lu] %s : %s : %d",ulmillsec,rfb_loglevels[level],function,line);
    
    buf_line[buf_len++]=' ';
    va_start(argptr,msg);
    vsprintf(buf_line+buf_len,msg,argptr);
    va_end(argptr);
    
    printf (buf_line);

    return;
}


static char rfb_error_map[][20] = {"Success","Bad param", "Bad State","Resource Error","Unknown Error"};

char *rfb_get_error_string(unsigned int error_value)
{
    error_value -= RFB_IF_STATUS_OK;
    
    if (error_value <= RFB_ERROR)
    {
        return rfb_error_map[error_value];
    }
    else
    {
        return rfb_error_map[RFB_ERROR];
    }
}

int32_t rfb_open (const char *filename,int flags, const char *func,uint32_t line)
{
    int32_t fd;
    
    do
    { 
        RFB_DBG_LOW_MSG("Opening file %s with flags %#x, from %s:%d\n",filename,flags,func,line);
        fd = open(filename,flags);
        
        if (fd >= 0)
        {
            RFB_DBG_LOW_MSG("Opened file %s with fd %d\n",filename,fd);
        }
        else
        {
            RFB_ERROR_MSG("Failed to open file %s, errno : %d:%s\n",filename,errno,strerror(errno));
        }
    }while(0);
    
    return fd;
}
  
int32_t rfb_close (int32_t fd,const char *func,uint32_t line)
{
    int32_t rv;
    
    do
    { 
        RFB_DBG_LOW_MSG("Closing file with fd %d, from %s:%d\n",fd,func,line);
        rv = close(fd);
        
        if (rv == 0)
        {
            RFB_DBG_LOW_MSG("Closed file with fd %d\n",fd);
        }
        else
        {
            RFB_ERROR_MSG("Failed to close file fd %d, errno : %d : %s\n",fd,errno,strerror(errno));
        }
    }while(0);
    
    return rv;
}


