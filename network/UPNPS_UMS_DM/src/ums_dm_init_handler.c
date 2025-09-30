/*****************************************************************************
 *  Copyright (c) 2001  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  UPNP
 *  Task/Module Name    :  UMS DM CLIENT
 *  File Name           :  ums_dm_init_handler.c
 *  Author              :  Madhusudhan Nagaraju
 *
 *  Description:        :
 ******************************************************************************/

/* Standard Header Files */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>


/* Inter Component Header Files */
#include "type.h"
#include "apitype.h"
#include "coredbg.h"
#include "apixdbg.h"

/* Intra Component Header files*/
#include "ums_dm_init_handler.h"

/** Initialise the submodules identified by the caller.
 *
 * If any initialisation call fails, all modules are terminated. This
 * ensures the system is always in a known state.
 *
 * @param[in] modules - Array of modules to initialise
 *
 * @param[in] n_modules - Number of modules in array
 *
 * @retval #OK - All submodules successfully initialised.
 *
 * @retval #NOT_OK - One submodule failed to initialise,
 * and everything has been reverted.
 */

STATUS UMS_DM_Init_Handler(const UMS_DM_SUB_MODULE *modules,
                           ULONG n_modules)
{
     STATUS status = NOT_OK;
     bool failed = false;
     int i;

     for (i = 0; i < (int)n_modules; i++)
     {
         if (modules[i].init != NULL)
         {
             STATUS st = modules[i].init();

             if (st != OK)
             {
                 UMS_DM_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "UMS_DM_Init_Handler", "Failed to init %s (%u)", modules[i].name, st));
                 failed = true;
                 break;
             }
         }
     }

     if (failed == true)
     {
         for (i--; i >= 0; i--)
         {
             if (modules[i].term != NULL)
             {
                 (void) modules[i].term();
             }
         }
     }
     else
     {
         status = OK;
     }

     return status;
}

/** Terminate the submodules identified by the caller.
 *
 * Modules are terminated in reverse order to initialisation. This
 * ensures that implicit dependencies between modules do not cause
 * issues on shutdown.
 *
 * @param[in] modules - Array of modules to terminate
 *
 * @param[in] n_modules - Number of modules in array
 *
 * @retval #OK - All submodules successfully terminated.
 *
 * @retval #NOT_OK - At least one submodule failed to
 * terminate cleanly.
 */

STATUS UMS_DM_Term_Handler(const UMS_DM_SUB_MODULE *modules,
                           ULONG n_modules)
{
     STATUS status = OK;
     int i;

     for (i = (int)(n_modules - 1); i >= 0; i--)
     {
         if (modules[i].term != NULL)
         {
             STATUS st = modules[i].term();

             if (st != OK)
             {
                 UMS_DM_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "Failed to terminate %s (%xu)",
                              modules[i].name, st));
                 status = NOT_OK;
             }
         }
     }

     return status;
}


