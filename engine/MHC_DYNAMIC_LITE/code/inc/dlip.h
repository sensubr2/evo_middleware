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
*  Task/Module Name    :  IP                                                  *
*  File Name           :  dlip.h                                              *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  IP                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_IP_H_
#define _DL_IP_H_

/* Dynamic Lite Includes */
#include "dynamiclite.h"

/*----------------------- Defines --------------------------*/
#define DL_IP_MAX_ARRAY_LENGTH   (256)

/*----------------------- Enumerations --------------------------*/


/*----------------------- Structures --------------------------*/
typedef struct _DL_IP_APP_INFO {
    UBYTE ip_address[DL_MAX_FILENAME_LENGTH];
    UBYTE max_open_files;
}DL_IP_APP_INFO;

typedef struct _DL_IP_AD_CLIENT_INFO
{
    ULONG client_id;
    DL_IP_APP_INFO app_info;
}DL_AD_IP_CLIENT_INFO;
/*----------------------- Function Declarations ----------------------*/

/*********************************************************************/
/* Function: DLIP_Init                                               */
/*                                                                   */
/* Description:Initialize the DL IP Module                           */
/*                                                                   */
/* Parameters: void                                                  */
/*                                                                   */
/* Returns:    void                                                  */
/*********************************************************************/
void DLIP_Init(void);

/*********************************************************************/
/* Function: DLIP_SetAdInfo                                          */
/*                                                                   */
/* Description: Function to set IP information                       */
/*                                                                   */
/* Parameters: IN - NULL                                             */
/*                                                                   */
/* Returns: VOID                                                     */
/*********************************************************************/
void DLIP_SetAdInfo(_in_ void *info);

/*********************************************************************/
/* Function: DLIP_GetMaxOpenFile                                     */
/*                                                                   */
/* Description: Get max no. of files to be opened per request        */
/*                                                                   */
/* Parameters: IN - DL_MODULE_TYPE                                   */
/*                                                                   */
/* Returns: VOID                                                     */
/*********************************************************************/
UBYTE DLIP_GetMaxOpenFile(_in_ DL_MODULE_TYPE module_type);

/*********************************************************************/
/* Function: DLIP_InitAdAcquisition                                 */
/*                                                                   */
/* Description:Get the Module info of modules in Application Cont.   */
/*                                                                   */
/* Parameters: IN - Applicaiton Info                                 */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_InitAdAcquisition(_in_ DL_MODULE_TYPE module_type);

/*********************************************************************/
/* Function: DLIP_AcquireControlModules                              */
/*                                                                   */
/* Description: Function to acquire control modules                  */
/*                                                                   */
/* Parameters: IN - DL_CONTROL_MODULE                                */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_AcquireControlModules(_in_ DL_CONTROL_MODULE *current_module);

/*********************************************************************/
/* Function: DLIP_AcquireImageResources                              */
/*                                                                   */
/* Description: Function to Delete modules                           */
/*                                                                   */
/* Parameters: IN - DL_RESOURCE_MODULE, module_name                  */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_AcquireImageResources(_in_ DL_RESOURCE_MODULE *current_module, _in_ UBYTE *module_name);

/*********************************************************************/
/* Function: DLIP_CloseModule                                        */
/*                                                                   */
/* Description:Close module from IP                                  */
/*                                                                   */
/* Parameters: IN - Client Handle                                    */
/*             IN - Module handle                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_CloseModule(_in_ ULONG client_id, _in_ ULONG module_handle);

/*********************************************************************/
/* Function: DLIP_DestroyClient                                      */
/*                                                                   */
/* Description:Delete module from IP                                 */
/*                                                                   */
/* Parameters: IN - Client Handle                                    */
/*             IN - Module Handle                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_DestroyClient(_in_ UBYTE module_type);

/*********************************************************************/
/* Function: DLIP_ClearModule                                        */
/*                                                                   */
/* Description:Delete module from IP                                 */
/*                                                                   */
/* Parameters: IN - Client Handle                                    */
/*             IN - Module Handle                                    */
/*                                                                   */
/* Returns: DL_OK - Sucess                                           */
/*          DL_ERROR - Failure                                       */
/*********************************************************************/
DL_STATUS DLIP_ClearModule(ULONG module_handle, DL_MODULE_TYPE module_type);

#endif

