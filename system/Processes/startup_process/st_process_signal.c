/*****************************************************************************
 * Copyright (c) 2017  : Cisco Systems
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 * 
 * The copyright of this document is vested in System Systems without
 * whose prior written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 ********************************************************************************
 *
 * Project Name        :  NDS Startup Process
 * Task/Module Name    :  Handle Singals
 * File Name           :  st_process_signal.c
 * Author              :  Kotresh N
 * 
 * Description         :  This module is used to write the crash log file for Neflix
 *                        Since Neflix expects the monitoring process to give
 *                        some information when the process is terminated
 *                        via SIGKILL
 *******************************************************************************/
/******************************************************************************
 *
 * Last Modification  (Ref. PVCS for Modification History)
 * -------------------------------------------------------
 * $Revision:   1.0  $$Author: Kotresh N  $$Date:   Aug 23 2017 16:05:40  $
 * 
 *******************************************************************************/

#include <string.h>
#include <errno.h>
#include <unistd.h>

/* General includes */
#include "systemalarm.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "process.h"
#include "processhndl.h"
#include "st_process_signal.h"

#ifdef FEATURE_NETFLIX_APP
#define NETFLIX_PROCESS_NAME "NETFLIX"
#endif

#ifdef FEATURE_NETFLIX_APP
static void Startup_HandleSigKillForNetflix(uint8_t *crash_log_path);
#endif

/* Standard Template(s) provided by Netflix
 * Please refert to nrd document.
 * https://nrd.netflix.com/docs/development/nrdp43/platform-integration/crash-reporting-and-logging
 */

/**********************************************************************/
/* Below should be the contents of the crash log file as per nrd doc. */
/**********************************************************************
 * report["crashCode"] = SIGKILL;
 * report["reason"] = "other";
 * report["dump"] = "System device was unstable.  Power cycled.");
 **********************************************************************/

/* As per "FileSystem::getReport()" implementation in FileSystem.cpp
 * we are mentiong only two fields -- reason and dump.
 */
#ifdef FEATURE_NETFLIX_APP
const char *crash_report_string = "other\n" \
                                   "System device was unstable.  Power cycled.\n";
#endif 

/******************************************************************************
 * Function   : Startup_HandleSigKillForNetflix
 * Scope      : Global
 * Description: This function creates a new file specified as input argument
 *             and writes the crash log.
 * Input Parameter:
 *    crash_log_path -- Name of the crash log file
 * Output Parameter:
 *    None
 * Return Value:
 *    None
 ******************************************************************************/
#ifdef FEATURE_NETFLIX_APP
static void Startup_HandleSigKillForNetflix(uint8_t *crash_log_path)
{
    FILE *fp = NULL;

    do
    {
        if (NULL == crash_log_path || !strlen ((char*)crash_log_path))
        {
            STARTUP_DBG_ERROR(("Invalid Args"));
            break;
        }

        if (NULL == (fp = fopen ((char*)crash_log_path, "w")))
        {
            STARTUP_DBG_ERROR(("fopen: open/create failed [%s]", strerror(errno)));
            break;
        }

        if (1 != fwrite (crash_report_string, strlen(crash_report_string), 1, fp))
        {
            STARTUP_DBG_ERROR(("fwrite: writing failed [%s]", strerror(errno)));
            break;
        }

        fsync(fileno(fp));

        if (fclose(fp))
        {
            STARTUP_DBG_ERROR(("fclose: closing file failed [%s]", strerror(errno)));
            break;
        }

        STARTUP_DBG_INFO(("writing the crash log file is successful"));

    } while (0);

}
#endif /* FEATURE_NETFLIX_APP */

void StartUp_HandleSigKill(ST_SPAWNED_PROCESS_INFO *spawned_procinfo )
{
    if (NULL != spawned_procinfo)
    {
#ifdef FEATURE_NETFLIX_APP
        if (!strcmp((char*)spawned_procinfo->proc_info->proc_name, (char*)NETFLIX_PROCESS_NAME))
        {
            Startup_HandleSigKillForNetflix(spawned_procinfo->proc_info->crash_log_path);
        }
#endif
    }
}

