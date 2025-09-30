/*****************************************************************************
*  Copyright (c) NDS Limited 2006
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*****************************************************************************
*
*  Project Name        :  MPF
*  Task/Module Name    : mw process
*  File Name           :  mwserver_verifier.h
*  Author              :  Sivakumar Arumugam
*  Originated          :  01/23/2014
*
*  Description         :  Header file for the API functions related to
*                      :  MW IPC Server .
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:
*
******************************************************************************/
#ifndef MWVERIFIER_COMMON_H
#define MWVERIFIER_COMMON_H

#define MW_MAX_IPC_CLIENT_ENTITIES     50 /* zviki 10*/

/*MAX_IPC_NAME_LENGTH from ipcutil.h is 32 and so using the same*/
#ifdef ENABLE_LP64_SUPPORT
#define MW_MAX_COMP_NAME_LENGTH   32
#define MW_MAX_IPC_NAME_LENGTH    32
#else
#define MW_MAX_COMP_NAME_LENGTH   60
#define MW_MAX_IPC_NAME_LENGTH    60
#endif /*ENABLE_LP64_SUPPORT*/


#define MW_MAX_IPC_CLIENT_CONNECTIONS 50 /* zviki 10*/

#define MW_CLIENT_REQUEST    0x01
#define MW_CLIENT_EXIT           0x02


#define MAX_IPC_NAME_LENGTH MW_MAX_IPC_NAME_LENGTH

#define MW_MAX_IPC_SERVER_SUPPORTED                    2

#ifndef MW_MAX_IPC_INTERFACE_SUPPORTED
#define MW_MAX_IPC_INTERFACE_SUPPORTED                 50 /* zviki 10*/
#endif /* MW_MAX_IPC_INTERFACE_SUPPORTED */

#define MW_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED     15 /* zviki 6*/
#define MW_MAX_IPC_CLIENTS                             (MW_MAX_IPC_SERVER_SUPPORTED * \
                                                    MW_MAX_IPC_INTERFACE_SUPPORTED * \
                                                    MW_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED)


typedef enum _tag_MW_COMM_IPC_COMPONENT_ID
{
    /*Can add MW_COMPONENT_ID 's here in furture*/
    MW_CASM_T002_COMPONENT = 0x1,
    MW_CASM_T008_COMPONENT,
    MW_CASM_T009_COMPONENT,
    MW_CASM_T044_COMPONENT,
    MW_CASM_T060_COMPONENT,
    MW_MDI_XT058_COMPONENT,
    MW_RECTL_COMPONENT,
    MW_IENGINE_T309_COMPONENT,
    MW_OFS_COMPONENT,
#ifdef FEATURE_MASTER_SLAVE
    MW_DRV_T582_COMPONENT,
#endif
    MW_AMS_COMPONENT
}MW_COMM_IPC_COMPONENT_ID;


#endif/*MWVERIFIER_COMMON_H*/

