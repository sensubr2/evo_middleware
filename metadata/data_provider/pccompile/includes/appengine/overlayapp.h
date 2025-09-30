/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  System utilities                                    *
*  File Name           :  overlayapp.h                                        *
*  Author              :  Saravanan KR                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Overlay Application          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
*                                                                             *
******************************************************************************/

#ifndef _OVERLAYAPP_H_
#define _OVERLAYAPP_H_

/* Overlay Application Notification Types */
typedef enum _OVERLAY_APP_NOTIFICATION_TYPE {
    OVERLAY_APP_NOTIFY_NEW_URL,
    OVERLAY_APP_NOTIFY_STATE_CHANGE
} OVERLAY_APP_NOTIFICATION_TYPE;

/*****************************************************************************
*
* Function Name :   OVERLAYAPP_IsOverlayAppURL
* Description   :   Checks whether the given URL corresponds to a Overlay
*               :   Application or not
*
* Parameters    :   IN: url
*
* Returns       :   TRUE if the url belongs to an Overlay Application
*
*****************************************************************************/
BOOLEAN OVERLAYAPP_IsOverlayAppURL (_in_ UBYTE* url);

/*****************************************************************************
*
* Function Name :   OVERLAYAPP_OFSHandler
* Description   :   Handles the OFS Open Request
*
* Parameters    :   IN: event
*               :   IN: payload
*
* Returns       :   Status
*
*****************************************************************************/
STATUS OVERLAYAPP_OFSHandler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   OVERLAYAPP_LaunchOverlayApplication
* Description   :   Launches the Overlay Application by opening the given url
*
* Parameters    :   IN: overlay_properties
*
* Returns       :   Status
*
*****************************************************************************/
STATUS OVERLAYAPP_LaunchOverlayApplication(_in_ APPMGR_CB_OVERLAY_PROPERTIES* overlay_properties);

#endif /* _OVERLAYAPP_H_ */

