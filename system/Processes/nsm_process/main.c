/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cisco NSM(Notification server Helper) Process
*  Task/Module Name    :
*  File Name           : main.c
*  Author              : Abhay/Surendar
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendar/Abhay     $$Date:   Jul 07 2015 $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdint.h>

/* General includes */
#include "type.h"
#include "nsm_client.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the MW process. Currently not used as
 *                  we have main in core
 *
 *  Parameters    : command line arguments - Not used by startup process
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
int main(int argc, char *argv[])
{
    int i = 0;
    NSM_CopyConfigFiles();
    NSM_DBG(("main: Start:argc[%d]",argc));
    for(i = 0; i< argc;i++)
    {
        NSM_DBG(("argv[i]=%s ",argv[i]));
    }

#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */
    OSInit();
    IPCUtil_Init((uint8_t *)argv[1]);

    /* Starting client for StartUp Server (Process) */
    NSMC_StartUpClientCreate();
    /* NSM Process' main thread, should never return */
    for(;;)
    {
        sleep(5000);
    }

    return 0;
}
