/*****************************************************************************
    Copyright (c) Synamedia Limited 
 
    P R O P R I E T A R Y & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*
* Project Name             : FFV
* Task/Module Name         : FFV Process
* File Name                : Main.c
* Author                   : Suman
* Description              : Audio Helper Process Creation.
***********************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h> 


/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"
#include "process.h"

#include "ffvipc.h"
/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Static Variables
 ****************************************************************************/

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/

/*****************************************************************************
 Externals
 ****************************************************************************/


/*****************************************************************************
 Function definition
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the FFV process
 *
 *  Parameters    : command line arguments -
 *                      argc    - Number of argument list
 *                      argv[0] - have the executable name
 *                      argv[1] - have the process name
 *  Changes       :
 *  Returns       : Will run till the execution terminate by MW process
 ******************************************************************************/
int main(int argc, char **argv)
{
    SYSTEM_STATUS status;
#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    OSInit();
    status = IPCUtil_Init((uint8_t *)argv[1]);
    OSEnterCritical();
    FFVIPCServer_Init();
    OSExitCritical();
    for (;;)
    {
        sleep(5000);
    }
    return 0;
}
