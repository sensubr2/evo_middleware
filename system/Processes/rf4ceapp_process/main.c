/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Procesess
*  Task/Module Name    :  rf4ceapp process
*  File Name           :  main.c
*  Author              :  Vasundhara Kamat
*  Originated          :  8/8/2017
*  Description         :  rf4ceapp process main entry interface
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Aug 8 2017 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "process.h"
#include "apiipc.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "rf4ceapp_server.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Externals
 ****************************************************************************/


/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the Rf4ceApp process. Currently will
 *                  be used for actins like OTA to Rf4ce remote
 *
 *  Parameters    : command line arguments - Not used by startup process
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
int main(int argc, char *argv[])
{

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */

    Rf4ceAppSetCommandLineArguments(argc, (unsigned char**)argv);

    IPCUtil_Init((uint8_t *)argv[1]);

    OSInit();

    /* Starting rf4ceapp client for StartUp Server (Process) */
    APIRf4ceAppStartUpClientCreate();

    for(;;)
    {
        sleep(5000);
    }

    return 0;
}

