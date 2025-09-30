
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
*  Task/Module Name    :  key configurator
*  File Name           :  nfp_keyconfigurator.h
*  Author              :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef NFP_KEYCONFIG_H_
#define NFP_KEYCONFIG_H_



/*****************************************************************************
*
* Function Name :   KeyConfigurator_SearchKeyFromList
* Description   :   Search the key from list to know if key needs to consume or not.
*
* Parameters    :   slim_ int:  key code.
* Changes       :
* Returns       :   BOOLEAN
*                    TRUE : if application has used video window
*                    FALSE: otherwise
*
*****************************************************************************/
 BOOLEAN KeyConfigurator_SearchKeyFromList(slim_int keycode, BOOLEAN is_non_default_key);

/*****************************************************************************
*
* Function Name :   KeyConfigurator_resetState
* Description   :   reset the state machine of key configurator plug-in to default i.e. use nf cfg config.
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void KeyConfigurator_ResetState(void);

#ifdef FEATURE_CMAF
/*****************************************************************************
*
* Function Name :   KeyEvent_ConfigureKeysHandler
* Description   :   Configures the dyanamic keyslist for a active browser session
* Parameters    :   APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys
* Changes       :
* Returns       :   STATUS
*                      OK    - Successfully configured keys list
*                      ERROR - failure to configure keys list
*****************************************************************************/
STATUS KeyEvent_ConfigureKeysHandler(_in_ APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys);
#endif /* FEATURE_CMAF */

#endif /*NFP_KEYCONFIG_H_*/

