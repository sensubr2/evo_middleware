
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
*  Project Name        		: Evolution
*  Task/Module Name    	    : VNC Server
*  File Name           		: vnc_debug.c
*  Author              		: Karthik S & Sivakumar A
*  Originated          		: 16/09/2011
*
*  Description         		: Provides the debugging mechanism for VNC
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

#include "vnc_if.h"
#include "vnc_debug.h"


static const char vnc_loglevels[VNC_MAX_LOG_LEVEL][10] = {"FATAL","ERROR","DBGH","DBGL","ENTRY","EXIT",">>","<<"};

void vnc_debug(VNC_SERVER_LOG_LEVEL level, const char *function, unsigned int line, char *msg,...)
{
    va_list argptr;
    char buf_line[512];
    unsigned int buf_len = 0;
    
    buf_len += sprintf(buf_line,"VNC %s : %s : %d",vnc_loglevels[level],function,line);
    
    buf_line[buf_len++]=' ';
    va_start(argptr,msg);
    vsprintf(buf_line+buf_len,msg,argptr);
    va_end(argptr);
    
    printf (buf_line);

    return;
}


static char vnc_error_map[][20] = {"Success","Bad param", "Bad State","Resource Error","Unknown Error"};

char *vnc_get_error_string(unsigned int error_value)
{
    error_value -= VNC_IF_STATUS_OK;
    
    if (error_value <= VNC_ERROR)
    {
        return vnc_error_map[error_value];
    }
    else
    {
        return vnc_error_map[VNC_ERROR];
    }
}

int32_t vnc_open (const char *filename,int flags, const char *func,uint32_t line)
{
    int32_t fd;
    
    do
    { 
        VNC_DBG_LOW_MSG("Opening file %s with flags %#x, from %s:%d\n",filename,flags,func,line);
        fd = open(filename,flags);
        
        if (fd >= 0)
        {
            VNC_DBG_LOW_MSG("Opened file %s with fd %d\n",filename,fd);
        }
        else
        {
            VNC_ERROR_MSG("Failed to open file %s, errno : %d:%s\n",filename,errno,strerror(errno));
        }
    }while(0);
    
    return fd;
}
  
int32_t vnc_close (int32_t fd,const char *func,uint32_t line)
{
    int32_t rv;
    
    do
    { 
        VNC_DBG_LOW_MSG("Closing file with fd %d, from %s:%d\n",fd,func,line);
        rv = close(fd);
        
        if (rv == 0)
        {
            VNC_DBG_LOW_MSG("Closed file with fd %d\n",fd);
        }
        else
        {
            VNC_ERROR_MSG("Failed to close file fd %d, errno : %d : %s\n",fd,errno,strerror(errno));
        }
    }while(0);
    
    return rv;
}


