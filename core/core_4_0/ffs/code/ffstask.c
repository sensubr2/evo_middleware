/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  Flash Filing System (FFS)
*  File Name           :  ffstask.c
*  Author              :  Luc Kennedy-Lamb
*  Originated          :  31/08/2005
*
*  Description         :  FFS task
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   mohammedn  $$Date:   Jun 22 2007 16:17:00  $
*
*****************************************************************************/

#ifdef FFS_USED

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiboot.h"
#include "hdiflash.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_ffs.h"

/* Intermodule includes */
#include "ffs.h"
#include "coretask.h"

/* Intramodule includes */
#include "ffs_int.h"


/******************************************
 *
 * Constants
 *
 ******************************************/


/******************************************
 *
 * Typedefs
 *
 ******************************************/


/******************************************
 *
 * Static Local Variables
 *
 ******************************************/


/******************************************
 *
 * Global Variables
 *
 ******************************************/

OS_EVENT *FFS_EV_QUEUE;

/* core task synchronisation semaphore */
extern OS_EVENT *task_sync_sem;

extern ULONG file_data_read;

/******************************************
 *
 * Static local functions
 *
 ******************************************/


/******************************************
 *
 * API
 *
 ******************************************/



/****************************************************************************
 *
 *  Function Name : FFS_Task
 *  Description   : The FFS task implementation.
 *                  It listens to call events on its queue and then calls
 *                  the FFS internal API to execute them.
 *
 *  Arguments In  : pdata       Not used.
 *
 *  Modifies      :
 *
 *  Returns       : Never
 *
 ******************************************************************************/

void FFS_Task(void *pdata)
{
    OS_STATUS status;
    ULONG event;
    OS_PAYLOAD payload;
    USHORT payload_size;
    FFS_EVENT_STRUCT *event_struct;
    FFS_ERROR err;
    UBYTE os_err;

    OSSemPend(task_sync_sem, 0,  &os_err);

    OSSemPost(task_sync_sem);

    (void)pdata;    /* for LINT */

    FFS_LOG(("FFS_Task() started"));

    err = FFS_Init();
    if (err != FFS_ERR_OK)
    {
        /* Big trouble */
    }

    for (;;)
    {
        /* Wait for message */
        status = OSQPendPayload(FFS_EV_QUEUE,
                                &event,
                                &payload,
                                &payload_size,
                                0);
        if (status == OS_NO_ERR)
        {
            event_struct = (FFS_EVENT_STRUCT*)&payload.buffer[0];

            switch (event_struct->operation)
            {
            case eFFS_OPEN:
                if (event_struct->open.create == TRUE)
                {
                    *event_struct->open.ret = ffs_CreateFile(event_struct->open.filename,
                                                             event_struct->open.length,
                                                             event_struct->open.file_id);

                }
                else
                {
                    ULONG file_size;
                    *event_struct->open.ret = ffs_GetFileInfo(event_struct->open.filename, event_struct->open.file_id, &file_size);
                }
                (void)ffs_ReleaseReturnMutex(eFFS_OPEN);
                break;

            case eFFS_READ:
                *event_struct->read.ret = ffs_ReadFile(event_struct->read.file_id,
                                                       event_struct->read.offset,
                                                       event_struct->read.buffer,
                                                       *event_struct->read.length);
                *event_struct->read.length= file_data_read;
                (void)ffs_ReleaseReturnMutex(eFFS_READ);
                break;

            case eFFS_WRITE:
               /* nazeel: return value for write if write is synchronous. */
              *event_struct->write.ret =ffs_WriteFile(event_struct->write.file_id,
                                    event_struct->write.offset,
                                    event_struct->write.buffer,
                                    event_struct->write.length);

                ffs_AdvanceCacheReadPos(event_struct->write.length);
                (void)ffs_ReleaseReturnMutex(eFFS_WRITE);
                 break;

            case eFFS_DELETE_FILE:
                *event_struct->delete_file.ret = ffs_DeleteFile(event_struct->delete_file.filename);
                (void)ffs_ReleaseReturnMutex(eFFS_DELETE_FILE);
                break;

            case eFFS_DELETE_DIR:
                *event_struct->delete_dir.ret = ffs_DeleteDir(event_struct->delete_dir.dirname);
                (void)ffs_ReleaseReturnMutex(eFFS_DELETE_DIR);
                break;

            case eFFS_FORMAT:
                *event_struct->format.ret = ffs_Format();
                (void)ffs_ReleaseReturnMutex(eFFS_FORMAT);
                break;

            case eFFS_GET_FILE_INFO:
                /* Added for CQ83954 */
                *event_struct->get_file_info.ret = ffs_GetFileInfo(event_struct->get_file_info.filename,
                                                    event_struct->get_file_info.p_file_id,
                                                    event_struct->get_file_info.p_file_size);
                (void)ffs_ReleaseReturnMutex(eFFS_GET_FILE_INFO);
                break;

            case eFFS_GET_FILE_SIZE:
                /* Added for CQ84053 */
                *event_struct->get_file_size.ret = ffs_GetFileSize(event_struct->get_file_size.file_id,
                                                    event_struct->get_file_size.p_file_size);
                (void)ffs_ReleaseReturnMutex(eFFS_GET_FILE_SIZE);
                break;

            case eFFS_GET_ALL_ACTIVE_FILE_INFO:

                *event_struct->get_all_active_file_info.ret = ffs_GetAllActiveFileInfo(&event_struct->get_all_active_file_info);
                (void)ffs_ReleaseReturnMutex(eFFS_GET_ALL_ACTIVE_FILE_INFO);
                break;



            default:
                FFS_LOG(("FFS_Task(): Received unknown event 0x%08x", event));
                break;
            }
        }
    }
}


/****************************************************************************
 *
 *  Function Name : ffs_PostOperation
 *  Description   : Posts an operation event to the FFS task.
 *
 *  Arguments In  : ptr             Pointer to the event structure.
 *                  length          Byte length of the structure.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - Queue full for too long.
 *
 ******************************************************************************/
FFS_ERROR ffs_PostOperation(void *ptr, UBYTE length)
{
    FFS_ERROR ret = FFS_ERR_OK;
    OS_STATUS status;
    int i;

    for (i = 0; i < FFS_NUM_POST_RETRIES; i++)
    {
        status = OSQPostPayload(FFS_EV_QUEUE, 0, ptr, length);
        if (status == OS_NO_ERR)
        {
            break;
        }

        if ((i + 1) < FFS_NUM_POST_RETRIES)
        {
            OSTimeDly(FFS_POST_RETRY_DELAY);
        }
        else
        {
            ret = FFS_ERR_TIMEOUT;
            break;
        }
    }

    return ret;
}


/****************************************************************************
 *
 *  Function Name : ffs_SyncPostOperation
 *  Description   : Posts an operation event to the FFS task synchronously.
 *                  This function does not return until the FFS task has
 *                  processed the operation and provided a return value
 *                  in the operational structure.
 *
 *  Arguments In  : ptr             Pointer to the event structure.
 *                  length          Byte length of the structure.
 *
 *  Modifies      :
 *
 *  Returns       : FFS_ERR_OK
 *                  FFS_ERR_TIMEOUT - Queue full for too long.
 *
 ******************************************************************************/
FFS_ERROR ffs_SyncPostOperation(void *ptr, UBYTE length)
{
    FFS_ERROR ret;

    ret = ffs_PostOperation(ptr, length);
    if (ret == FFS_ERR_OK)
    {
        FFS_EVENT_STRUCT *event = (FFS_EVENT_STRUCT*)ptr;

        ret = ffs_WaitOnReturnMutex(event->operation);
    }

    return ret;
}

#endif /*FFS_USED*/

