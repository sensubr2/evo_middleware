/*****************************************************************************
*  Copyright (c) 2014 : Cisco Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core version 4.0
*  Task/Module Name    :  System
*  File Name           :  ip_init.c
*  Author              :  Madhusudhan N
*  Originated          :
*
*  Description         :  Interfaces to Initialise IP infrastructe in Multi process environment
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "coretask.h"

/* Intramodule includes */
#include "diag_log.h"
#include "system_common.h"
#include "ssm_common.h"
#ifdef ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
#include "ncm.h"
#endif /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */


#ifdef ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT
void IP_Infra_Init(void)
{
    SYSTEM_STATUS status;

    CORE_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"IP_Infra_Init",
              "Entered at %u", OSTimeGet()));

    do
    {
        /* TODO - To move to the main function when we have two different processes */
        status = IPCUtil_Init((uint8_t *)"MW");
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"IP_Infra_Init",
                      "IPCUtil_Init failed !! status = 0x%x", status));
            break;
        }

        status = SSM_Server_Evo_Init();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"IP_Infra_Init",
                      "SSM_Server_Evo_Init failed !! status = 0x%x", status));
            break;
        }

        status = NCM_Server_Evo_Init();

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CORE_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"IP_Infra_Init",
                      "NCM_Server_Init failed !! status = 0x%x", status));

            SSM_Server_Evo_Term();
            break;
        }

        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"IP_Infra_Init",
                    "NCM Server Initialised successfully "));
    }
    while(0);

    CORE_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"IP_Infra_Init",
              "Exit status 0x%x", status));

}
#endif /* ENABLE_IP_MULTI_PROCESS_ENV_SUPPORT */

