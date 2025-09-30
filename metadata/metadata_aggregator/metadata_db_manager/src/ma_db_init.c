/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include <stdio.h>

#include "time.h"
#include "string.h"
#include "stdlib.h"

 /* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "memman.h"
#include "dbengine_api.h"

 /*DB Helper includes */
#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_diag.h"
#include "ma_db_task.h"
#include "ma_db.h"
#include "ma_db_init.h"
#include "ma_db_port.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/* DB Memory pool name */
#define MA_DB_MEMORY_POOL_NAME    "MA_DB_MEMORY_POOL"

/* DB Memory pool size */
#define MA_DB_MEMORY_POOL_SIZE    (1024 * 1024)

/* Memman Pool handle */
MEMMAN_API_MemoryPoolHandle * f_ma_db_mempool_handle = NULL;

DIAG_LOG_uiSegmentId_t g_ma_db_seg_id = 0;

#define MA_DB_DIAG_NAME  "MA_DB_MGR"

SYSTEMUTIL_THR_Mutex_t g_ma_db_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t f_ma_db_init_counter = 0;

#if !defined (MRDVR_ZAPPER_CLIENT)
extern MA_DB_STATUS Ma_Db_Create_Db_Dir(void);
#endif /* MRDVR_ZAPPER_CLIENT */

/** Initialises the diagnostics
 *
 *
 *  @retval #MA_DB_STATUS_OK
 *  @retval #MA_DB_STATUS_FAILED
 */
static MA_DB_STATUS Ma_Db_Diag_Init()
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    /* Ensure the DIAG client library is initialised */
    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
    {
        status = MA_DB_STATUS_FAILED;
    }
    else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(
                                                   MA_DB_DIAG_NAME,
                                                   strlen(MA_DB_DIAG_NAME),
                                                   NULL,
                                                   &g_ma_db_seg_id)))
    {
        status = MA_DB_STATUS_FAILED;
        (void) DIAG_LOG_Term();
    }
    else
    {

    }
    return status;
}

/** Terminates the diagnostics
 *
 *
 *  @retval #MA_DB_STATUS_OK
 *  @retval #MA_DB_STATUS_FAILED
 */
static MA_DB_STATUS Ma_Db_Diag_Term()
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    if(g_ma_db_seg_id)
    {
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_UnregisterTraceSegment(g_ma_db_seg_id)))
        {
            status = MA_DB_STATUS_FAILED;
        }
        (void) DIAG_LOG_Term();
        g_ma_db_seg_id = 0;
    }

    return status;
}

static MA_DB_STATUS Ma_Db_CMCF_Init()
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    do
    {
        if(!(SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Init())))
        {
            MA_DB_LOG_ERROR(("SYSTEMSTRING_Init failed in Ma_Db_CMCF_Init"));
            status = MA_DB_STATUS_FAILED;
            break;
        }

        if(!(SYSTEM_STATUS_IS_OK(DBENGINE_API_Init())))
        {
            MA_DB_LOG_ERROR(("DBENGINE_API_Init failed in Ma_Db_CMCF_Init"));
            status = MA_DB_STATUS_FAILED;
            SYSTEMSTRING_Term();
            break;
        }

        /* Initialize the memman */
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Init())
        {
            MA_DB_LOG_ERROR(("MEMMAN_API_Init failed in Ma_Db_CMCF_Init"));
            status = MA_DB_STATUS_FAILED;
            DBENGINE_API_Terminate();
            SYSTEMSTRING_Term();
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Init()))
        {
            MA_DB_LOG_ERROR(("MEMMAN_API_Init failed in Ma_Db_CMCF_Init"));
            status = MA_DB_STATUS_FAILED;
            MEMMAN_API_Term();
            DBENGINE_API_Terminate();
            SYSTEMSTRING_Term();
            break;
        }
    }while(0);

    return status;
}


static MA_DB_STATUS Ma_Db_CMCF_Term()
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    if(!(SYSTEM_STATUS_IS_OK(SYSTEMSTRING_Term())))
    {
        MA_DB_LOG_ERROR(("SYSTEMSTRING_Term failed in Ma_Db_CMCF_Term"));
        status = MA_DB_STATUS_FAILED;
    }

    if(!(SYSTEM_STATUS_IS_OK(DBENGINE_API_Terminate())))
    {
        MA_DB_LOG_ERROR(("DBENGINE_API_Terminate failed in Ma_Db_CMCF_Term"));
        status = MA_DB_STATUS_FAILED;
    }

    if (MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
    {
        MA_DB_LOG_ERROR(("MEMMAN_API_Term failed in Ma_Db_CMCF_Term"));
        status = MA_DB_STATUS_FAILED;
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_Term()))
    {
        MA_DB_LOG_ERROR(("SYSTEMITC_API_Term failed in Ma_Db_CMCF_Term"));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

/* Summary: Initializes the memory resources
 * Precondition: None
 * Arguments: None
 * Return Values:
    MA_DB_STATUS_OK: Success
    MA_DB_STATUS_DB_NOT_INITIALIZED: DB not initialized
    MA_DB_DELETE_FAILURE: Failure to delete all the tables
 */

static MA_DB_STATUS Ma_Db_Init_Memory(void)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    /* Create the memman pool with the configured size */
    if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolCreateP(&f_ma_db_mempool_handle,
                                                            MA_DB_MEMORY_POOL_NAME,
                                                            0,
                                                            NULL,
                                                            MA_DB_MEMORY_POOL_SIZE,
                                                            MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                            0U))
    {
        MA_DB_LOG_ERROR(("Ma_Db_Init_Memory() - Memory pool creation failed"));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

static MA_DB_STATUS Ma_Db_Term_Memory(void)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    if(NULL != f_ma_db_mempool_handle)
    {
        /* Create the memman pool with the configured size */
        if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(f_ma_db_mempool_handle))
        {
            MA_DB_LOG_ERROR(("Ma_Db_Term_Memory() - Memory pool destruction failed"));
            status = MA_DB_STATUS_FAILED;
        }
    }

    return status;

}

/** Initialises the DB Manager component
 *  - Initialise The Diag related configuration
 *  - Initialise all CMC-F modules used by DB Manager
 *  - Initialise the memory pool used by MA DB Manager
 *  - Initialise the MA DB Task
 *  - Initialise the Database
 *
 *  @retval #MA_DB_STATUS_OK
 *  @retval #MA_DB_STATUS_FAILED
 */

MA_DB_STATUS Ma_Db_Init()
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    MA_DB_FN_ENTRY();

    if(SYSTEMUTIL_THR_MutexLock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to lock on mutex"));
    }
    else
    {
        if(f_ma_db_init_counter > 0)
        {
            f_ma_db_init_counter++;
            status = MA_DB_STATUS_OK;
        }
        else
        {
            if(MA_DB_STATUS_OK != Ma_Db_Diag_Init())
            {
                MA_DB_LOG_WARN(("Diag Init Failed , may not get logs "));
            }

            do
            {
                /* Initialse all the cmc-f modules used */
                if(MA_DB_STATUS_OK != (status = Ma_Db_CMCF_Init()))
                {
                    MA_DB_LOG_ERROR(("Ma_Db_CMCF_Init failed !!!  status: 0x%x",status));
                    status = MA_DB_STATUS_FAILED;
                    break;
                }

                /* Initialize the memory resources */
                if(MA_DB_STATUS_OK != (status = Ma_Db_Init_Memory()))
                {
                    MA_DB_LOG_ERROR(("MA_DB_Init_Resources failed !!! status: 0x%x",status));
                    status = MA_DB_STATUS_FAILED;
                    break;
                }

                if(MA_DB_STATUS_OK != (status = Ma_Db_Task_Init()))
                {
                    MA_DB_LOG_ERROR(("Ma_Db_Task_Init failed !!! status: 0x%x",status));
                    status = MA_DB_STATUS_FAILED;
                    break;
                }

#if !defined (MRDVR_ZAPPER_CLIENT)
                if(MA_DB_STATUS_OK != (status = Ma_Db_Create_Db_Dir()))
                {
                    MA_DB_LOG_ERROR(("Ma_Db_Create_Db_Dir failed !!! status: 0x%x",status));
                    status = MA_DB_STATUS_FAILED;
                    break;
                }
#endif /* MRDVR_ZAPPER_CLIENT */
                if(MA_DB_STATUS_OK != (status = Ma_Db_Database_Init()))
                {
                    MA_DB_LOG_ERROR(("MA_DB_DatabaseInit failed !!! status: 0x%x",status));
                    status = MA_DB_STATUS_FAILED;
                    break;
                }

                f_ma_db_init_counter++;
                status = MA_DB_STATUS_OK;
            }while(0);
        }


        if(SYSTEMUTIL_THR_MutexUnlock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to unlock on mutex"));
        }
    }

    MA_DB_FN_EXIT(status);
    return status;
}



/** Terminates the DB Manager component
 *  - Releases the memory pool used by MA DB Manager
 *  - Terminates the MA DB Task
 *  - Closes the Database
 *  - Terminates all CMC-F modules used by DB Manager
 *  - Terminates The Diag related configuration
 *
 *  @retval #MA_DB_STATUS_OK
 *  @retval #MA_DB_STATUS_FAILED
 */

MA_DB_STATUS Ma_Db_Term(void)
{
    MA_DB_STATUS ret_status = MA_DB_STATUS_OK;

    MA_DB_FN_ENTRY();

    if(SYSTEMUTIL_THR_MutexLock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("Failed to lock on mutex"));
    }
    else
    {
        f_ma_db_init_counter--;
        if(f_ma_db_init_counter == 0)
        {
            ret_status |= Ma_Db_Database_Term();
            ret_status |= Ma_Db_Task_Term();
            ret_status |= Ma_Db_Term_Memory();
            ret_status |= Ma_Db_CMCF_Term();
            ret_status |= Ma_Db_Diag_Term();
        }

        if(SYSTEMUTIL_THR_MutexUnlock(&g_ma_db_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("Failed to unlock on mutex"));
        }
    }

    MA_DB_FN_EXIT(ret_status);
    return ret_status;
}


