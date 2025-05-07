/*****************************************************************************
*  Copyright 2019 Synamedia, All rights reserved
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : OFS
*  File Name           : ofslinuxfsutil.c
*  Author              : Basavantakumar
*  Originated          :
*
*  Description         : Utilitiy file for handliong linux file system operations.
*
******************************************************************************/

/* Please do not include api_ffs.h file as the flag values are picked from fcntl.h based on the values
   from the api_ffs.h file   */
#include <string.h>

#include "fcntl.h"
#include "type.h"
#include "apitype.h"
#include "ofslinuxfsutil.h"

STATUS OFSConvertOFSModeToLinuxfsMode(UBYTE *app_mode, ULONG *flag, ULONG *mode)
{
    STATUS status = OK;

/**
    Strong Note: Linux standard expects O_TRUNC for "w" and "w+" mode,  
    but to keep legacy behaviour O_TRUNC flag is not added in both the cases.
**/
    if (*app_mode == 'r')
    {
        *flag = O_RDONLY;
        *mode = S_IRUSR;
    }
    else if(OK == strcmp((const char*)app_mode,"r+"))
    {
        *flag = O_RDWR;
        *mode = (ULONG)S_IRUSR | (ULONG)S_IWUSR;
    }
    else if (*app_mode == 'w')
    {
        *flag = (ULONG)O_WRONLY|(ULONG)O_CREAT;
        *mode = S_IWUSR;
    }
    else if(OK == strcmp((const char*)app_mode,"w+"))
    {
        *flag = (ULONG)O_RDWR | (ULONG)O_CREAT;
        *mode = (ULONG)S_IRUSR | (ULONG)S_IWUSR;
    }
    else if (app_mode == "a")
    {
        *flag = (ULONG)O_WRONLY | (ULONG)O_APPEND;
        *mode = S_IWUSR;
    }
    else if (OK == strcmp((const char*)app_mode,"a+"))
    {
        *flag = (ULONG)O_RDWR | (ULONG)O_APPEND;
        *mode = (ULONG)S_IRUSR | (ULONG)S_IWUSR;
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

