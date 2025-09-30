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
*  Project Name        :  QTBrowser
*  Task/Module Name    :  QTBrowser
*  File Name           :  wkengine.h
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef _WK_ENGINE_H_
#define _WK_ENGINE_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef enum KeyEventType_ {
    KEY_PRESS = 0,
    KEY_RELEASE
}KeyEventType;

typedef enum MarkerEventType_ {
    MARKER_WEBKIT_EXIT_CURRENT = 4001, 
    MARKER_WEBKIT_EXIT_ALL
}MarkerEventType;

/* To check whether passed 'keyCode' will be used */
STATUS WKKEYEVENT_IsRegisteredKey(ULONG keyCode);
#ifdef FEATURE_CMAF
STATUS WKKEYEVENT_ConfigureKeysHandler(void *configureKeys);
#endif /*FEATURE_CMAF*/
void WKKEYEVENT_ResetConfigState(void);
/* To send a keyevent to qt */
STATUS WKKEYEVENT_Send(ULONG keyCode, KeyEventType type);

#ifdef FEATURE_HID_SUPPORT
STATUS WKDEVICE_EventSend(ULONG protocol, UBYTE* deviceName, ULONG eventType);
#endif

BOOLEAN WKENGINIT_IsOverlayApp(void);

BOOLEAN WebKitBrowser_IsOverlayApp(void);

TAG WKENGINIT_GetGraphicsAreaTag(void);

#ifdef __cplusplus
}
#endif

#endif /* _WK_ENGINE_H_ */

