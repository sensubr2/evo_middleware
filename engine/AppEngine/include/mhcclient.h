/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  App Engine                                          *
*  Task/Module Name    :  MHC Client                                          *
*  File Name           :  mhcclient.h                                            *
*  Author              :   Smitha B S                                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  MHC                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:             $$Date:   jul 18 2019 10:00:00  $ *
*                                                                             *
******************************************************************************/

#ifndef _MHC_CLIENT_H_
#define _MHC_CLIENT_H_

/* Core Incudes */
#include "apimhc.h"

/*----------------------- Defines --------------------------*/

#define APPENG_MHC_ILLIGAL_MEDIA_CONN (0)
#define APPENG_MHC_MAX_APP_NAME_LENGTH (32)

typedef void (* APPENG_MHC_CLIENT_LISTENER) (ULONG event, void *payload);
/*----------------------- Enumerations --------------------------*/

/* MHC Session States */
typedef enum _APPENG_MHC_CLIENT_ID
{
    APPENG_MHC_CLIENT_RECOMMENDATION,
    APPENG_MHC_CLIENT_CASERVICEMAP,
    APPENG_MHC_CLIENT_CS_PROFILE,
    APPENG_MHC_CLIENT_CS_CAMPAIGN,
    APPENG_MHC_MAX_CLIENT
}APPENG_MHC_CLIENT_ID;

/* MHC Session States */
typedef enum _APPENG_MHC_SESSION_STATE
{
    APPENG_MHC_SESSION_STATE_NOT_INIT = 0,
    APPENG_MHC_SESSION_STATE_STARTED,
    APPENG_MHC_SESSION_STATE_SUSPEND,
    APPENG_MHC_SESSION_STATE_RESUMING,
    APPENG_MHC_SESSION_STATE_RUNNING
}APPENG_MHC_SESSION_STATE;

/* Storage type for Acquiring Module */
typedef enum _APPENG_MHC_MODULE_STORAGE_TYPE
{
    APPENG_MHC_MODULE_STORAGE_TYPE_START = 0, /*!< Not be used by client, It's only
                                               to validate the user input. */
    APPENG_MHC_MODULE_STORAGE_TYPE_RAM = 1,   /*!< 1. Module stored in memory (RAM). */
    APPENG_MHC_MODULE_STORAGE_TYPE_HDD = 2,   /*!< 2. Module stored in hard disk drive */
    APPENG_MHC_MODULE_STORAGE_TYPE_BFS = 3,   /*!< 3. Module stored in BFS */
    APPENG_MHC_MODULE_STORAGE_TYPE_POSIX = 4,   /*!< 4. Module stored in poxix File system. */
    APPENG_MHC_MODULE_STORAGE_TYPE_CLIENT_MEMORY = 5,   /*!< 5. Module stored in RAM/
                                               byte array given by the client. */
    APPENG_MHC_MODULE_STORAGE_TYPE_END  = 0xffff   /*!< Not be used by client, It's only
                                               to validate the user input. */
}APPENG_MHC_MODULE_STORAGE_TYPE;


typedef struct _APPENG_MHC_CLIENT_MEMORY
{
    ULONG memory_size;
    UBYTE *memory;
} APPENG_MHC_CLIENT_MEMORY;

#ifdef FEATURE_TMPFS_SUPPORT
/* All the files stored in TMPFS are prefixed with TMPFS path*/
#define APPENG_MHC_TMPFS_SCHEMA     "linuxfs:"
#ifndef APPENG_MHC_DEFAULT_TMPFS_PATH
#define APPENG_MHC_DEFAULT_TMPFS_PATH           "/tmp/ram/owr/"
#endif
#define APPENG_MHC_DEFAULT_MEM_SIZE             "size=1m"
#else
/* All the files stored in BFS are prefixed with DL_BFS_SCHEMA&DL_BFS_PARTITION.. to identify they belong to Dynamiclite*/
#define APPENG_MHC_BFS_SCHEMA "bfs://"
#ifndef APPENG_MHC_BFS_PARTITION
#define APPENG_MHC_BFS_PARTITION "c://"
#endif
#endif /* FEATURE_TMPFS_SUPPORT */
/*----------------------- Structures --------------------------*/

/* Module Info */
typedef struct _APPENG_MHC_MODULE_INFO
{
    UBYTE version;
    ULONG size;
    UBYTE module_name[255];
}APPENG_MHC_MODULE_INFO;

/* Client Info */
typedef struct _APPENG_MHC_CLIENT_INFO
{
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    APPENG_MHC_SESSION_STATE session_state;
    MHC_API_APPLICATION_INFO app_info;
}APPENG_MHC_CLIENT_INFO;

typedef struct _APPENG_MHC_APP_INFO
{
    UBYTE app_name[APPENG_MHC_MAX_APP_NAME_LENGTH];
    UBYTE app_id;
    USHORT app_root_pid;
    UBYTE max_open_files;
    APPENG_MHC_CLIENT_LISTENER listener;
}APPENG_MHC_APP_INFO;

typedef struct _APPENG_MHC_CLIENT_PAYLOAD
{
    ULONG client_id;
    BOOLEAN request_status;
}APPENG_MHC_CLIENT_PAYLOAD;

typedef struct _APPENG_MHC_SESSION_PAYLOAD
{
    ULONG client_id;
    BOOLEAN request_status;
}APPENG_MHC_SESSION_PAYLOAD;

typedef struct _APPENG_MHC_MODULE_PAYLOAD
{
    ULONG client_id;
    ULONG handle;
    BOOLEAN request_status;
    UBYTE version;
    ULONG size;
    UBYTE *data;
}APPENG_MHC_MODULE_PAYLOAD;

typedef struct _APPENG_MHC_TPLIST_VERSION_PAYLOAD
{
    UBYTE pait_version;
    UBYTE app_major_version;
    UBYTE app_minor_version;
} APPENG_MHC_TPLIST_VERSION_PAYLOAD;

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: MHCCLIENT_Init                                          */
/*                                                                   */
/* Description:Initialize the MHC App Module                         */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/* Returns:    void                                                  */
/*********************************************************************/
void MHCCLIENT_Init(void);

/*********************************************************************/
/* Function: MHCCLIENT_SetMHCAppInfo                                 */
/*                                                                   */
/* Description: Function to set MHC application information          */
/*                                                                   */
/* Parameters: IN - APPENG_MHC_INFO                                  */
/*                                                                   */
/* Returns: STATUS                                                   */
/*********************************************************************/
STATUS MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *mhc_info);

/*********************************************************************/
/* Function: MHCCLIENT_GetMaxOpenFile                                */
/*                                                                   */
/* Description: Get max no. of files to be opened per request        */
/*                                                                   */
/* Parameters: IN - APPENG_MHC_CLIENT_ID                             */
/*                                                                   */
/* Returns: VOID                                                     */
/*********************************************************************/
UBYTE MHCCLIENT_GetMaxOpenFile(_in_ APPENG_MHC_CLIENT_ID client_id);

/*********************************************************************/
/* Function: MHCCLIENT_CreateClient                                     */
/*                                                                   */
/* Description:Create client with MHC                                */
/*                                                                   */
/* Parameters: IN - APPENG_MHC_CLIENT_ID                                */
/*                                                                   */
/* Returns: OK - Sucess                                              */
/*          ERROR - Failure                                          */
/*********************************************************************/
STATUS MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_ID client_id);

/*********************************************************************/
/* Function: MHCCLIENT_AcquireModule                                 */
/*                                                                   */
/* Description: Function to acquire resource modules                 */
/*                                                                   */
/* Parameters: IN - DL_RESOURCE_MODULE, module_name                  */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
STATUS MHCCLIENT_AcquireModule(ULONG client_id, UBYTE *module_name,ULONG *module_handle);
//STATUS MHCCLIENT_AcquireModule(ULONG client_id, UBYTE *module_name,ULONG *module_handle,APPENG_MHC_CLIENT_MEMORY *storage_path);

/*********************************************************************/
/* Function: MHCCLIENT_DeleteModule                                  */
/*                                                                   */
/* Description: Function to Delete modules                           */
/*                                                                   */
/* Parameters: IN - module_handle                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
STATUS MHCCLIENT_DeleteModule(ULONG client_id,ULONG module_handle);

/* Completes module-resource release in the caller's context; no completion event.
 * File removal remains the caller's responsibility. */
STATUS MHCCLIENT_DeleteModuleSync(ULONG client_id, ULONG module_handle);

/*********************************************************************/
/* Function:MHCCLIENT_DestroyClient                                  */
/*                                                                   */
/* Description: Function to destroy client                           */
/*                                                                   */
/* Parameters: IN  APPENG_MHC_CLIENT_ID                              */
/*                                                                   */
/*********************************************************************/
STATUS MHCCLIENT_DestroyClient(APPENG_MHC_CLIENT_ID client_id);

STATUS MHCCLIENT_GetModuleCount(_in_ ULONG client_id, _out_ USHORT *module_count);

STATUS MHCCLIENT_GetModuleInfo(_in_ ULONG client_id,
                            _in_ USHORT module_start_index,
                            _in_ USHORT module_info_count,
                            _out_ USHORT *total_module_info_count,
                            _out_ APPENG_MHC_MODULE_INFO *mhc_module_info);

STATUS MHCCLIENT_EventHandler( _in_ ULONG  event, _in_ void *payload);
#endif

