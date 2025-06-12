/*****************************************************************************
 *  Copyright (c) 2005  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  SHIM
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_debug.h
 *  Author              :  Sridhar Gaddam
 *  Originated          :  02/09/2008
 *
 *  Description         :  Header file for hdi2cdi debug macros
 *
 ******************************************************************************
 *
 *  Modification History  (Ref. CVS for Modification History)
 *  -------------------------------------------------------
 *  $Revision:   1.0  $$Author:   sridharg  $$Date:   Sep  2 2008 14:00:00  $
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

#include "parser_debug.h"

static const char * get_file_name(const char *path)
{
    int len = strlen(path) - 1;

    while((len > 0) && (path[len] != '/'))
        len--;
    if(0 != len)
        len++;
    return &(path[len]);
}

void ParserLogMsg(int loglevel, const char *function, const char *file, int line, char *msg,...)
{
    FILE *fp = stdout;
    char buffer[SHIM_LOG_BUFFER_LENGTH]="";
    va_list argptr;
    int bufferlen=0;

    if (loglevel & LOG_FUNCTION_ENTRY)
    {
        bufferlen=sprintf(buffer,"%s:%d:%s() ---> ", get_file_name(file), line, function);
    }
    else if (loglevel & LOG_FUNCTION_EXIT)
    {
        bufferlen=sprintf(buffer,"%s:%d:%s() <--- ", get_file_name(file), line, function);
    }
    else if (loglevel & LOG_DEBUG_MSG)
    {
        bufferlen=sprintf(buffer,"<INFO>%s:%d:%s() ", get_file_name(file), line, function);
    }
    else if (loglevel & LOG_WARNING)
    {
        bufferlen=sprintf(buffer,"<Warn>%s:%d:%s() ", get_file_name(file), line, function);
    }
    else if (loglevel & LOG_ERR)
    {
        fp = stderr;
        bufferlen=sprintf(buffer,"<Err> %s:%d:%s() ", get_file_name(file), line, function);
    }
    else
    {
        bufferlen=sprintf(buffer,"<Invalid>%s:%d:%s() ", get_file_name(file), line, function);
    }
    
    if(NULL != msg)
    {
        va_start(argptr, msg);
        vsprintf(buffer + bufferlen, msg, argptr);
        va_end(argptr);
    }
    fprintf(fp, "%s\n", buffer);

}

