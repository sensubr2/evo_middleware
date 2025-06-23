/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include "rnc.h"
#include "rnc_main.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "rnc_soft_launch.h"
#include "ip_adptr.h"
/*****************************************************************************\
  Definitions
\*****************************************************************************/
static char * getStorageFilePath()
{
    /*TODO: This file path has to be get from Panorama cfg*/
    return RNC_OP_PORT_FILENAME;
}

static int isFileAvailable (char *filename)
{
    struct stat buffer;

    return (stat(filename, &buffer) == 0);
}

SYSTEM_STATUS RNC_UTILS_HandleSoftLaunch(RNC_UTIL_HANDLE_SOFT_LAUNCH op)
{
    char *file_name = NULL;
    int32_t file_fd = -1,
        file_status = -1;
    SYSTEM_STATUS sys_stat = SYSTEM_STATUS_OK;
    int32_t isFileAvail = -1;

    DIAG_DECLARE_FUNCTION("RNC_UTILS_HandleSoftLaunch");

    file_name = getStorageFilePath();
    if(file_name != NULL)
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("file_name[%s] op[%d]", file_name, op));

        isFileAvail = isFileAvailable(file_name);

        switch(op)
        {
            case RNC_UTIL_HANDLE_SOFT_LAUNCH_ENABLE:
            {
                /*Check whether the file already exists or not, If not available, create it*/
                if(isFileAvail != TRUE)
                {
                    if ((file_fd = open(file_name, O_CREAT,S_IRUSR|S_IWUSR)) < 0)
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Failed to open file. filePath=%s error[%s]", file_name, strerror(errno)));
                        sys_stat = SYSTEM_STATUS_NOT_OK;
                    }
                    else
                    {
                        sys_stat = SYSTEM_STATUS_OK;
                        close(file_fd);
                    }
                    RNC_HandleXmppPortChange();
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("TOGGLE: Notify Enable"));
                }
            }
            break;

            case RNC_UTIL_HANDLE_SOFT_LAUNCH_DISABLE:
            {
                /*Check whether the file already exists or not, If exists, delete it*/
                if(isFileAvail == TRUE)
                {
                    file_status = remove(file_name);

                    if (file_status != 0)
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Unable to delete the file %s file_status[0x%X] error[%s]", file_name, file_status, strerror(errno)));
                        sys_stat = SYSTEM_STATUS_NOT_OK;
                    }
                    else
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("%s file deleted successfully.", file_name));
                        sys_stat = SYSTEM_STATUS_OK;
                    }
                    RNC_HandleXmppPortChange();
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("TOGGLE: Notify Disable"));
                }
            }
            break;

            default:
            {
                sys_stat = SYSTEM_STATUS_NOT_OK;
            }
            break;
        }
    }

    DIAG_LOG_INFO(g_rnc_diag_handle, ("HandleSoftLaunch op[%d] file_name[%s] isFileAvail[%d] sys_stat[0x%X]", op, file_name, isFileAvail, sys_stat));

    return sys_stat;
}

