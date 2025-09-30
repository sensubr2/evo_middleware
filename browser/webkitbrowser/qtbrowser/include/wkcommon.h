/*****************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Common Header
*  File Name           :  wkcommon.h
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef _WK_COMMON_H_
#define _WK_COMMON_H_

#ifdef __cplusplus
extern          "C" {
#endif

typedef enum _WK_EXIT_STATE
{
    WK_EXIT_STATE_CURRENT = 0,
    WK_EXIT_STATE_ALL
} WK_EXIT_STATE;

typedef enum _STATE_CHANGE_TRANSITION_
{
    STATE_CHANGE_TRANSITION_NONE = 0,
    STATE_CHANGE_TRANSITION_MIMIMIZED_TO_FOCUSSED = 1,  /* APP focus change - Minimized to Focussed */
    STATE_CHANGE_TRANSITION_LAST
}STATE_CHANGE_TRANSITION;

typedef void (*StateChangeCallback)(STATE_CHANGE_TRANSITION state, void* payload);

#define WEBKIT_BROWSER_PERSISTENT_STORAGE_PATH           "/mnt/flash/"
#define WEBKIT_BROWSER_PERSISTENT_STORAGE_CHILD_DIR_NAME "qtwebkit"
#define WEBKIT_BROWSER_CERT_STORAGE_CHILD_DIR_NAME "APPCERT/"

void initLauncherSyncSem(void);
int blockLauncherTask(int timeout);
void unblockLauncherTask(void);
void wkMediaInit(void);
void wkTearDownActiveMediaPlayer(void);
void wkMediaTerm(void);
const char* getWebkitBrowserVersion(void);
const char* getWebkitBrowserVersionDateTime(void);
const char* getWebkitBrowserRcsId(void);
void WKENGINIT_Exit(WK_EXIT_STATE exit_state);
void updateWebKitBrowserAliveStatus(void);
#ifdef __cplusplus
}
#endif

#endif /* _WK_COMMON_H_ */
