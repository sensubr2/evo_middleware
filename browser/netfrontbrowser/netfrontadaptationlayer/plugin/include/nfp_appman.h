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
*  Task/Module Name    :  Netfront Plugin
*  File Name           :  nfp_appman.h
*  Author              :  Satish Ambati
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
#ifdef FEATURE_OVERLAY_APP

#ifndef NFP_APPMAN_H_
#define NFP_APPMAN_H_

/*****************************************************************************
*
* Function Name :   ApplicationManager_ApplicationStateChange
* Description   :   Method to notify the application state change
*
* Parameters    :   IN: app_handle - Application handle.
*                   IN: curr_state - current state of application.
* Returns       :   void
*
*****************************************************************************/

void ApplicationManager_ApplicationStateChange(APPMGR_APPLICATION_HANDLE app_handle, 
                                               APPMGR_APP_STATE curr_state);

/*****************************************************************************
*
* Function Name :   ApplicationManager_ApplicationNotifyMessage
* Description   :   Method to notify the application message
*
* Parameters    :   IN: message_data - Message information to send.
*
* Returns       :   void
*
*****************************************************************************/

void ApplicationManager_ApplicationNotifyMessage(APPMGR_APP_MESSAGE_DATA *message_data);

#endif /* NFP_APPMAN_H_ */

#endif
