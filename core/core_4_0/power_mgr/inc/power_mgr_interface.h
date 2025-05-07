/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Power Management
*  Task/Module Name    :  Power Manager interface
*  File Name           :  power_mgr_interface.h
*  Author              :  Sushma
*  Originated          :  26 June 2012
*
*  Description         :  Prototypes and definitions for
*                         changes to Power manager interface.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.00  $$Author:   Sushma  $$Date:   Jul 26 2012 10:56:56  $
*
******************************************************************************/

#ifndef _POWER_MGR_INTERFACE_H_
#define _POWER_MGR_INTERFACE_H_

#define MAX_POWER_MANAGER_CB_COMPONENTS (5)/* This value should be changed in accordance POWER_MGR_CLIENT_ID enum */

typedef enum _POWER_MGR_CLIENT_ID_
{
     POWER_MGR_CLIENT_SHIM = 0,
     POWER_MGR_CLIENT_CORE = 1,
     POWER_MGR_CLIENT_CASM = 2,
     POWER_MGR_CLIENT_GRAPHICS = 3,
     POWER_MGR_CLIENT_XTV = 4
} POWER_MGR_CLIENT_ID;


typedef enum _POWER_MGR_RET_STATUS_
{
    POWER_MGR_STAT_OK,
    POWER_MGR_STAT_NOT_OK,
    POWER_MGR_STAT_INVALID_CLIENT,
    POWER_MGR_STAT_INVALID_PARAM
} POWER_MGR_RET_STATUS;

typedef enum _POWER_STATES_
{
    NORMAL_TO_STANDBY = 0,
    STANDBY_TO_NORMAL = 1,  
    STANDBY_TO_SHUTDOWN = 2, /* This is passive standby off */
    STANDBY_TO_SUSPEND = 3, /* This is passive standby suspend */
    SHUTDOWN_TO_STANDBY = 4, 
    SUSPEND_TO_STANDBY = 5, 
    SHUTDOWN_TO_NORMAL = 6, 
    SUSPEND_TO_NORMAL = 7 
} POWER_STATES;

typedef POWER_MGR_RET_STATUS (*POWER_MANAGER_CALLBACK)(POWER_STATES power_state, POWER_MGR_CLIENT_ID client_id);
POWER_MGR_RET_STATUS PowerManager_RegisterCallback(POWER_MGR_CLIENT_ID client_id, POWER_MANAGER_CALLBACK pwr_man_callback);

#endif /* #ifndef _POWER_MGR_INTERFACE_H_ */

