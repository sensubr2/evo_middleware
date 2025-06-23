/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  MHC Listner                                         *
*  File Name           :  dlmhc.h                                             *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  MHC                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_MHC_H_
#define _DL_MHC_H_

/* Dynamic Lite Includes */
#include "dynamiclite.h"

/* Core Incudes */
#include "apimhc.h"

/*----------------------- Defines --------------------------*/

#define DL_MHC_ILLIGAL_MEDIA_CONN (0)
#define DL_MHC_MAX_CLIENT (2)

/*----------------------- Enumerations --------------------------*/

/* MHC Session States */
typedef enum _DL_MHC_SESSION_STATE
{
    DL_MHC_SESSION_STATE_NOT_INIT = 0,
    DL_MHC_SESSION_STATE_STARTED,
    DL_MHC_SESSION_STATE_SUSPEND,
    DL_MHC_SESSION_STATE_RESUMING,
    DL_MHC_SESSION_STATE_RUNNING
} DL_MHC_SESSION_STATE;

/* Storage type for Acquiring Module */
typedef enum _DL_MHC_MODULE_STORAGE_TYPE
{
    DL_MHC_MODULE_STORAGE_TYPE_START = 0, /*!< Not be used by client, It's only
                                               to validate the user input. */
    DL_MHC_MODULE_STORAGE_TYPE_RAM = 1,   /*!< 1. Module stored in memory (RAM). */
    DL_MHC_MODULE_STORAGE_TYPE_HDD = 2,   /*!< 2. Module stored in hard disk drive */
    DL_MHC_MODULE_STORAGE_TYPE_BFS = 3,   /*!< 3. Module stored in BFS */
    DL_MHC_MODULE_STORAGE_TYPE_POSIX = 4,   /*!< 4. Module stored in poxix File system. */
    DL_MHC_MODULE_STORAGE_TYPE_CLIENT_MEMORY = 5,   /*!< 5. Module stored in RAM/
                                               byte array given by the client. */
    DL_MHC_MODULE_STORAGE_TYPE_END  = 0xffff   /*!< Not be used by client, It's only
                                               to validate the user input. */
} DL_MHC_MODULE_STORAGE_TYPE;

/*----------------------- Structures --------------------------*/
typedef struct _DL_MHC_CLIENT_MEMORY
{
    ULONG memory_size;
    UBYTE *memory;
} DL_MHC_CLIENT_MEMORY;

/* Module Info */
typedef struct _DL_MHC_MODULE_INFO
{
    UBYTE version;
    ULONG size;
    UBYTE module_name[255];
} DL_MHC_MODULE_INFO;

/* Client Info */
typedef struct _DL_MHC_CLIENT_INFO
{
    MHC_API_HANDLE client_handle;
    MHC_API_HANDLE session_handle;
    DL_MHC_SESSION_STATE session_state;
    MHC_API_APPLICATION_INFO app_info;
}DL_MHC_CLIENT_INFO;


typedef struct _DL_MHC_APP_INFO
{
    UBYTE app_name[DL_MAX_APP_NAME_LENGTH];
    UBYTE app_id;
    USHORT app_root_pid;
    UBYTE max_open_files;
}DL_MHC_APP_INFO;
/* Application client Info */
typedef struct _DL_AD_CLIENT_INFO
{
    ULONG client_id;
    DL_MHC_APP_INFO app_info;
}DL_AD_MHC_CLIENT_INFO;

typedef struct _DL_PAYLOAD_MHC_CLIENT
{
    ULONG client_id;
    BOOLEAN request_status;
}DL_PAYLOAD_MHC_CLIENT;

typedef struct _DL_PAYLOAD_MHC_SESSION
{
    ULONG client_id;
    BOOLEAN request_status;
}DL_PAYLOAD_MHC_SESSION;

/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DLMHC_Init                                              */
/*                                                                   */
/* Description:Initialize the DL MHC Module                          */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/* Returns:    void                                                  */
/*********************************************************************/
void DLMHC_Init(void);

/*********************************************************************/
/* Function: DLMHC_SetAdMHCAppInfo                                   */
/*                                                                   */
/* Description: Function to set MHC application information          */
/*                                                                   */
/* Parameters: IN - DL_MHC_APP_INFO                                  */
/*                                                                   */
/* Returns: VOID                                                     */
/*********************************************************************/
void DLMHC_SetAdMHCAppInfo(_in_ void *info);

/*********************************************************************/
/* Function: DLMHC_GetMaxOpenFile                                   */
/*                                                                   */
/* Description: Get max no. of files to be opened per request        */
/*                                                                   */
/* Parameters: IN - DL_MODULE_TYPE                                   */
/*                                                                   */
/* Returns: VOID                                                     */
/*********************************************************************/
UBYTE DLMHC_GetMaxOpenFile(_in_ DL_MODULE_TYPE module_type);

/*********************************************************************/
/* Function: DLMHC_CreateClient                                      */
/*                                                                   */
/* Description:Create client with MHC                                */
/*                                                                   */
/* Parameters: IN - Pointer to App Name                              */
/*             OUT - Client Handle                                   */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_CreateClient(DL_MODULE_TYPE module_type);

/*********************************************************************/
/* Function: DLMHC_AcquireControlModules                             */
/*                                                                   */
/* Description: Function to acquire control modules                  */
/*                                                                   */
/* Parameters: IN - DL_CONTROL_MODULE                                */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_AcquireControlModule(_in_ DL_CONTROL_MODULE *current_module);

/*********************************************************************/
/* Function: DLMHC_AcquireImageResources                             */
/*                                                                   */
/* Description: Function to acquire resource modules                           */
/*                                                                   */
/* Parameters: IN - DL_RESOURCE_MODULE, module_name                  */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_AcquireResourcesModule(_in_ DL_RESOURCE_MODULE *current_module, _in_ UBYTE *module_name);

/*********************************************************************/
/* Function: DLMHC_DeleteModule                                       */
/*                                                                   */
/* Description: Function to Delete modules                           */
/*                                                                   */
/* Parameters: IN - module_handle                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_DeleteModule(_in_ ULONG module_handle, _in_ DL_MODULE_TYPE module_type);

/*********************************************************************/
/* Function:DLMHC_DestroyClient                        */
/*                                                                   */
/* Description: Function to destroy client              */
/*                                                                   */
/* Parameters: IN  module_type                          */
/*                                                                   */
/*********************************************************************/
DL_STATUS DLMHC_DestroyClient(_in_ UBYTE module_type);

/*********************************************************************/
/* Function: DLMHC_HandleClientACFound                               */
/*                                                                   */
/* Description: Function to handle MHC Client AC found notification  */
/*                                                                   */
/* Parameters: IN - Event info                                       */
/*             IN - Payload                                          */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_HandleClientACFound(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: DLMHC_HandleSessionSuspend                              */
/*                                                                   */
/* Description:Xconnection changed informatin                        */
/*                                                                   */
/* Parameters: IN - Event info                                       */
/*             IN - Payload                                          */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_HandleSessionSuspend(_in_ ULONG event, _in_ void *payload);

/*********************************************************************/
/* Function: DLMHC_HandleMHCSessionACAcquire                         */
/*                                                                   */
/* Description:Session acquired notification                         */
/*                                                                   */
/* Parameters: IN - Event info                                       */
/*             IN - Payload                                          */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLMHC_HandleMHCSessionACAcquire(_in_ ULONG event, _in_ void *payload);

#endif

