/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  netfrontconfig.h
*  Author              :
*
*  Description         :  Netfront Configurations
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef _NETFRONT_CONFIG_H
#define _NETFRONT_CONFIG_H

/*******************************************************************************
* Function Name :   NFCFG_GetPinList
* Description   :   Checks if the NetFront Engine is started in overlay mode or
*                   normal mode (individual application)
*
* Parameters    :   OUT: GENERIC_PIN_TYPE ** - Pin Type List
*                   OUT: USHORT * - List Count
*
* Returns       :   Void
*******************************************************************************/
void NFCFG_GetPinList(_out_ GENERIC_PIN_TYPE **pin_list, _out_ USHORT *pin_list_count);

/*******************************************************************************
* Function Name :   NFCFG_GetDefaultKeyMapList
* Description   :   Checks if the NetFront Engine is started in overlay mode or
*                   normal mode (individual application)
*
* Parameters    :   OUT: NF_KEY_EVENT_MAP ** - Default Key map list
*                   OUT: USHORT * - List Count
*
* Returns       :   Void
*******************************************************************************/
void NFCFG_GetDefaultKeyMapList(_out_ NF_KEY_EVENT_MAP **default_key_map,
    _out_ USHORT *count);

/*******************************************************************************
* Function Name :   NFCFG_GetNonDefaultKeyMapList
* Description   :   Checks if the NetFront Engine is started in overlay mode or
*                   normal mode (individual application)
*
* Parameters    :   OUT: NF_KEY_EVENT_MAP ** - Non Default Key map list
*                   OUT: USHORT * - List Count
*
* Returns       :   Void
*******************************************************************************/
void NFCFG_GetNonDefaultKeyMapList(_out_ NF_KEY_EVENT_MAP **non_default_key_map,
    _out_ USHORT *count);

/*****************************************************************************
*
* Function Name :   NFCFG_IsKeyboardEnabled
* Description   :   Returns the status of the UserKeyboard(false/true)
*
* Parameters    :
*
* Returns       :   TRUE  : UserKeyboard  is enabled
					FALSE : UserKeyboard  is disabled
*
*****************************************************************************/
BOOLEAN NFCFG_IsKeyboardEnabled(void);

/*****************************************************************************
*
* Function Name :   NFCFG_IsExitOnStandby
* Description   :   Returns the status of the Is_exit_on_standby(false/true)
*
* Parameters    :
*
* Returns       :   TRUE  : Is_exit_on_standby  is enabled
*                   FALSE : Is_exit_on_standby  is disabled
*
*****************************************************************************/
BOOLEAN NFCFG_IsExitOnStandby(void);

/*****************************************************************************
* Function Name : NFCFG_IsUserScriptEnabled
* Description   : Return the status of user script feature enabled or not
* Parameters    : 
* Changes       : 
* Returns       : TRUE  - If userscript is enabled
*                 FALSE - If userscript is disabled
*****************************************************************************/
BOOLEAN NFCFG_IsUserScriptEnabled(void);

/*****************************************************************************
*
* Function Name :   NETFRONTCONFIG_IsPersistantCookie
* Description   :   Returns the status of the persistant cookie(false/true)
*
* Parameters    :
*
* Returns       :   TRUE  : Persistant cookie is enabled
					FALSE : Persistant cookie is disabled
*
*****************************************************************************/
BOOLEAN NETFRONTCONFIG_IsPersistantCookie(void);

/*****************************************************************************
*
* Function Name :   NETFRONTCONFIG_EnableOutlineFocus
* Description   :   Enable/disable the focus ring.
*
* Parameters    : BOOLEAN is_focus_ring_enabled
*
* Returns       :   void
*
*****************************************************************************/
void NETFRONTCONFIG_EnableOutlineFocus(BOOLEAN is_focus_ring_enabled);

/*****************************************************************************
* Function Name : NETFRONTCONFIG_IsDrawAtOnceEnabled
* Description   : Return the status of draw at once feature
* Parameters    : 
* Changes       : 
* Returns       : TRUE  - If EBL_USE_DRAWATONCE and NETFRONT_PAGE_DRAW_AT_ONCE are enabled
*                 FALSE - If EBL_USE_DRAWATONCE and/or NETFRONT_PAGE_DRAW_AT_ONCE are disabled
*****************************************************************************/
BOOLEAN NETFRONTCONFIG_IsDrawAtOnceEnabled(void);

#endif /* NETFRONT_CONFIG_H */

