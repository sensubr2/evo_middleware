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
*  File Name           :  power_mgr_internal.h
*  Author              :  Sushma
*  Originated          :  05 July 2012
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
*  $Revision:   1.00  $$Author:   Sushma  $$Date:   Jul 25 2007 10:56:56  $
*
******************************************************************************/

#ifndef _POWER_MGR_INTERNAL_H_
#define _POWER_MGR_INTERNAL_H_

/* Enum used to register all the clients internal to Core ONLY. */
typedef enum _POWER_MGR_CORE_INT_CLIENT_ID_
{
    POWER_MGR_INTERNAL_UTIL,
    POWER_MGR_INTERNAL_OQTP,
    POWER_MGR_INTERNAL_HTTP,
    POWER_MGR_INTERNAL_SVM,
    POWER_MGR_INTERNAL_SOCKET_CB,
    POWER_MGR_INTERNAL_IP,
    POWER_MGR_INTERNAL_VGSESSION,
    POWER_MGR_INTERNAL_VGDRM,
    POWER_MGR_INTERNAL_APPTASK,
    POWER_MGR_INTERNAL_INVALID
}POWER_MGR_CORE_INT_CLIENT_ID;

#if 0
#ifdef POWER_MGR_SUPPORT
STATUS HttpPowerMgrCB(OPERATING_MODES op_mode);
#endif

static void CloseSocketsDisconnectedState(HTTP_SESSION *HttpSession);
static void CloseSocketsDefaultAction(HTTP_SESSION *HttpSession);
static void CloseSocktesIdleState(HTTP_SESSION *HttpSession);
#endif


typedef STATUS (*POWER_MANAGER_CORE_INTERNAL_CALLBACK)(POWER_STATES power_state);
STATUS PowerManager_CoreInternalRegisterCallback(POWER_MGR_CORE_INT_CLIENT_ID core_int_client_id,
                                        POWER_MANAGER_CORE_INTERNAL_CALLBACK pwr_man_core_int_callback);

#endif /* #ifndef _POWER_MGR_INTERNAL_H_ */

