/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Fast Debug Traces
*  File Name           : fdtTask.c
*  Author              	 : Harish Agrawal
*  Originated          : 11 Dec 2013
*
*  Description         :  Process Instrumented log packets [FDT] and send to external device [USB] 
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#ifdef ENABLE_FAST_DEBUG_TRACES

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"



/*HDI includes*/
#include "hditype.h"
#include "hdievent.h"

#include "fdttask.h"
#include "coredbg.h"
#include "coretask.h"

extern pthread_mutex_t fdt_mutex;

void fdtTask(void *pdata);
extern HDI_STATUS ReadFDT_Config(void);

/******************************************************************************
 *
 *  Function Name : fdtTask
 *  Description   : Starting point for the ip based testing/debugging task. 
 *                  loops in a main control loop to perform ip tesing and 
 *                  debugging operations.
 *
 *  Parameters    : IN: pdata pointer to user data to pass to the task 
 *                  during task initialization. Can be NULL.
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void fdtTask(void *pdata)
{
    UBYTE err;

    BYTE loopCount = 0;
    InitUSBFile();
    ReadFDT_Config();
    InitIPDataBuffersEx();
    while(1)
    {
        OSTimeDly(1);
        loopCount++;
        if(loopCount == FDT_MAX_DATA_BLOCK_COUNT)
        {
            loopCount = 0;
        }
        OSMutexLock(&fdt_mutex);
        if(g_fdt_data[loopCount].buffer_full == 1)
        {
            
                LOGWriteFile ((USHORT) g_fdt_data[loopCount].offset,(UBYTE *)g_fdt_data[loopCount].fillBuf);
                g_fdt_data[loopCount].buffer_full = 0;
                g_fdt_data[loopCount].offset= 0;
            
        }
        OSMutexUnlock(&fdt_mutex); 
    }

}
#endif /*ENABLE_FAST_DEBUG_TRACES*/

