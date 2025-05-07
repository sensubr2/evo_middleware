/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           :
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/
#include <string.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemconfig.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiofs.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "dbengine_api.h"


#include "cdbconfig.h"
#include "cdb.h"
#include "cdbevent.h"


#include "cdbcomn.h"

#ifdef CDB_ENABLE_TMPFS_MOUNT
/* Defines for system config */
#define COMPONENT_CONFIG_FILE_NAME      "cdb.cfg"
#define CDB_STORAGE_INFO                            "STORAGE_INFO"
#define CDB_MOUNT_PATH                              "MOUNT_PATH"
#define CDB_MEM_SIZE                                    "MEM_SIZE"

#define CDB_DEFAULT_TMPFS_PATH              "/mnt/tmpfs/cdb"
#define CDB_DEFAULT_MEM_SIZE                  "size=6m"
#define MAX_FS_MEM_VALUE_LENGTH         10 /* Assuming g_cdb_storage_info.mem_size value will not cross (999 * 1024 *1024)*/

#define CDB_EIT_INFO						"EIT_INFO"
#define CDB_MAX_NUM_OF_EVENTS_TO_COMMIT   "MAX_NUM_OF_EVENTS_TO_COMMIT"
#define CDB_PAGE_CACHE_SIZE                "DB_PAGE_CACHE_SIZE"

CDB_STORAGE_INFO_CONFIG g_cdb_storage_info;
CDB_EIT_INFO_CONFIG g_cdb_eit_info;

/*To Read the config file */
static STATUS CDBReadConfigFile(void);
static ULONG ExtractIntValue(UBYTE *ptrStr);

#endif /* CDB_ENABLE_TMPFS_MOUNT */


/*Init function */
static void CDB_Init(void);


STATUS CDBTaskSemPend(void);


/* --Task Related-- */
extern OS_EVENT *cdb_sync_sem;
extern OS_EVENT *cdb_task_sync_sem;
OS_EVENT *CDB_EV_QUEUE;

#if !defined(STORE_EITSC_ONLY_IN_CDB)
void CDBTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;

    OSSemPend(task_sync_sem, 0, &err);
    CDB_Init();
    OSSemPost(task_sync_sem);

    for (;;)
    {
        CDBTaskSemPend();
        msg = OSQPend(CDB_EV_QUEUE, 1, &err);
        if (msg)
        {
            /* handle events if any */
            switch (msg->msg_ev)
            {
                case CDB_EV_START_SEARCH:
                    ActionCDBEventSearch(msg->msg_pl);
                    break;

                case CDB_EV_SUB_TABLE_COMPLETE:
                    ActionEitScSubtableComplete(msg->msg_pl);
                    break;

            }

            OSFreeMsgBuffer(msg);
        }

        CDB_EI_ExtractEventsFromCMM();
    }
}
#else

void CDBTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;

    CDB_PL_SYNC_RETURN  sync_return;

    OSSemPend(task_sync_sem, 0, &err);
    CDB_Init();
    OSSemPost(task_sync_sem);

    for (;;)
    {
        msg = OSQPend(CDB_EV_QUEUE, 0, &err);

        switch(msg->msg_ev)
        {
            case CDB_EV_START_SEARCH:
                ActionCDBEventSearch(msg->msg_pl);
                break;

#ifdef EITSC_FLASH_STORAGE
            case CDB_EV_EITSC_STORE_DATA:
                (void)CDBSendEitscAcqStopRequest(msg->msg_pl);
                break;

            case CDB_EV_EITSC_RETRIEVE_DATA:
                ActionCDBRetrieveEventInfoFromFlash(msg->msg_pl);
                break;

            case CDB_EV_EITSC_DELETE_DATA:
                sync_return.status = CDB_FC_RemoveEitDataFromFlash();
                break;
#endif /* EITSC_FLASH_STORAGE */

            case CDB_EV_EITSC_AQUISITION_STOPPED:
                ActionCDBEitScAcquisitionStopped(msg->msg_pl);
                break;
        }

        if (msg->mailbox)
        {
            OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, CDB_TASK, 0, CDB_EV_SYNC_RETURN, msg->mb_count);
        }

        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }
}
#endif

#ifndef ENABLE_EMD_SUPPORT

/*******************************************************************************
 *
 *  Function Name : CDB_Lock
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_Lock(void)
{
    STATUS status = OK;
    UBYTE err;

    OSSemPend(cdb_sync_sem, 0, &err);

    if (err)
    {
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_Lock", "Returned %d", err));
    }

    status = (STATUS)err;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_Unlock
 *  Description   : Release the pending
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_Unlock(void)
{
    STATUS status = OK;

    status = OSSemPost(cdb_sync_sem);

    if (status)
    {
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_Unlock", "Returned %d", status));
    }

    return status;
}
#else
STATUS CDB_Lock(void)
{
	//added stub to satisfy link error.
	return ERROR;
}

STATUS CDB_Unlock(void)
{
	//added stub to satisfy link error.
	return ERROR;
}	
#endif /* ENABLE_EMD_SUPPORT */
/*******************************************************************************
 *
 *  Function Name : CDBTaskSemPost
 *  Description   : Release the pending
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDBTaskSemPost(void)
{
    STATUS status = OK;

#ifndef STORE_EITSC_ONLY_IN_CDB
    status = OSSemPost(cdb_task_sync_sem);

    if (status)
    {
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBTaskSemPost", "Returned %d", status));
    }
#endif /* !STORE_EITSC_ONLY_IN_CDB */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDBTaskSemPend
 *  Description   : To pend the calling function
 *
 *  Parameters    : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDBTaskSemPend(void)
{
    STATUS status = OK;

#ifndef STORE_EITSC_ONLY_IN_CDB
    UBYTE err;

    OSSemPend(cdb_task_sync_sem, 0, &err);

    if (err)
    {
        CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDBTaskSemPend", "Returned %d", err));
    }

    status = (STATUS)err;
#endif /* !STORE_EITSC_ONLY_IN_CDB */
    return status;
}

/*------------------------ Static Function ----------------------*/
#ifdef CDB_ENABLE_TMPFS_MOUNT
/* Done as part of read tmpfs configs */
static STATUS CDBReadConfigFile(void)
{
    STATUS                          status = NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = 0;
    ULONG                           storage_type_len = CDB_DB_FILE_SYSTEM_PATH_LENGTH;
    ULONG                           mem_size_len = CDB_MAX_MOUNT_OPTION_LENGTH;


    if (SYSTEMCONFIG_OpenFile(COMPONENT_CONFIG_FILE_NAME, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "SYSTEMCONFIG_OpenFile failed"));
        strcpy((char*)g_cdb_storage_info.path_name, (char*)CDB_DEFAULT_TMPFS_PATH);
        strcpy((char*)g_cdb_storage_info.mem_size, (char*)CDB_DEFAULT_MEM_SIZE); /* Default value set is 6MB*/
        g_cdb_storage_info.max_mem_size = ExtractIntValue(g_cdb_storage_info.mem_size);
		g_cdb_eit_info.max_cache_events_to_commit = CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT;
		g_cdb_eit_info.db_page_cache_size= -1;
    }
    else
    {
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)CDB_STORAGE_INFO,
                                                            (const char *)CDB_MOUNT_PATH,
                                                            (uint32_t *)&storage_type_len,
                                                            (char *)g_cdb_storage_info.path_name))
        {
	     CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "Failed to get storage path"));
            strcpy((char *)g_cdb_storage_info.path_name, (char*)CDB_DEFAULT_TMPFS_PATH);
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(config_handle,
                                                            (const char *)CDB_STORAGE_INFO,
                                                            (const char *)CDB_MEM_SIZE,
                                                            (uint32_t *)&mem_size_len,
                                                            (char *)g_cdb_storage_info.mem_size))
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "SYSTEMCONFIG_GetStringValue failed while reading max size"));
            strcpy((char *)g_cdb_storage_info.mem_size, (char *)CDB_DEFAULT_MEM_SIZE); /* Default value set is 6MB*/
        }

        g_cdb_storage_info.max_mem_size = ExtractIntValue(g_cdb_storage_info.mem_size);

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
															(const char *)CDB_EIT_INFO,
															(const char *)CDB_MAX_NUM_OF_EVENTS_TO_COMMIT,
															(uint32_t *)&g_cdb_eit_info.max_cache_events_to_commit))
        {
             CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "SYSTEMCONFIG_GetIntegerValue failed while reading max_cache_events_to_commit"));
             g_cdb_eit_info.max_cache_events_to_commit= CDB_DEFAULT_MAX_NUM_OF_EVENTS_TO_COMMIT;
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
															(const char *)CDB_EIT_INFO,
															(const char *)CDB_PAGE_CACHE_SIZE,
															(uint32_t *)&g_cdb_eit_info.db_page_cache_size))
        {
              CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "SYSTEMCONFIG_GetIntegerValue failed while reading db_page_cache_size"));
              g_cdb_eit_info.db_page_cache_size= -1;
        }
            /* --- Close up... --- */
            /* We're done here - Close up the file */
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBReadConfigFile", "Inside SYSTEMCONFIG_CloseFile"));
            status = NOT_OK;
        }
    }
    return(status);
}

static ULONG ExtractIntValue(UBYTE *ptrStr)
{
    UBYTE tempStr[MAX_FS_MEM_VALUE_LENGTH] = {0}; /* Assuming g_cdb_storage_info.mem_size value will not cross (999 * 1024 *1024)*/
    ULONG value = 0;
    UBYTE lastchar = 0;
    UBYTE size = 0;

    ptrStr += 5; /* skip 5 chars to point to Integer value */
    size = strlen((char *)ptrStr);
    lastchar = ptrStr[size - 1];
    if(lastchar >= '0' && lastchar <= '9') {
        strncpy((char *)tempStr,(char *)ptrStr,size);
    } else {
        strncpy((char *)tempStr,(char *)ptrStr, size - 1);
    }
    value = atoi(tempStr);
    if(lastchar == 'm' || lastchar == 'M')
    {
        value = value * 1024 * 1024;
    } else if (lastchar == 'k' || lastchar == 'K') {
        value = value * 1024;
    }
    
    return value;
}
#endif

static void CDB_Init(void)
{
#ifdef CDB_ENABLE_TMPFS_MOUNT
    STATUS status = NOT_OK;
    STORAGE_PARTITIONS_INFO partition_info;
    FS_MOUNT_OPTIONS_INFO mount_data;
    ULONG mount_flag = FS_MOUNT_OPTION_NONE;

   (void)CDBReadConfigFile();

    /* Initialising all the local variables */
    memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
    memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
    /* Need to intialize the storage path, means to create the path and mount the storage */

    /* as of now only device type is sufficient, so other fields are not updated */
    /* partition_info.dev_name_info.device_name =
            partition_info.dev_name_info.dev_name_len =
            partition_info.features =
            partition_info.power_state =
            partition_info.sector_count =
            partition_info.sector_size = */

    partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
    mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */

    strcpy((char *)mount_data.size, (char *)g_cdb_storage_info.mem_size);   /* Setting the size to mount data */
    mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */

    status = (STATUS)APIMountStoragePartition(g_cdb_storage_info.path_name, &partition_info, mount_flag, &mount_data);
    CDB_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_Init", "InitializeGlobals, mount path = [%s] : memory size = [%s] status = [%d]", g_cdb_storage_info.path_name, g_cdb_storage_info.mem_size, status));
#endif
}

