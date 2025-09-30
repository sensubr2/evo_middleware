#ifndef _NETFRONT_FUNCTION_DEC_H
#define _NETFRONT_FUNCTION_DEC_H

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
typedef enum _LOADING_ICON_EVENT_STATE
{
    LOADING_ICON_EVENT_NONE,
    LOADING_ICON_EVENT_DOC_START,
    LOADING_ICON_EVENT_DOC_END,
    LOADING_ICON_EVENT_FOCUS,
    LOADING_ICON_EVENT_MINIMIZE
}LOADING_ICON_EVENT_STATE;

typedef enum _LOADING_ICON_DOC_STATE
{
    DOCSTATE_START,
    DOCSTATE_END
}LOADING_ICON_DOC_STATE;
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */

extern void     NetFrontEng_EngineProgress(void);

 extern slim_int NetFrontpre_CommandCallBack(NF_ENGINE_DATA_TYPE_EFront self,
                                             void* args,
                                             TBrowserCommand* in_cmd,
                                             TBrowserReply* in_reply);

 extern  slim_int NetFrontpost_CommandCallBack(NF_ENGINE_DATA_TYPE_EFront self,
                                               void* args,
                                               TBrowserCommand* in_cmd,
                                               TBrowserReply* in_reply);


extern void    NetFrontEngineSetPreferences(NF_ENGINE_DATA_TYPE_EFront     appEzFront);
extern void    cleanBuffer(TRect in_r);
extern void    NetFront_PeerFocusHandlerSetFocus(void);


extern void      NetFrontPanelEventHandler(NF_ENGINE_DATA_TYPE_EFront app, void* arg, NF_ENGINE_DATA_TYPE_SEUIEvent* event);
extern void      NetFrontSchemaEventHandler(NF_ENGINE_DATA_TYPE_EFront app, void* arg, slim_char* in_url);
extern STATUS    NetfrontKeyInput_Handler(ULONG event, void *payload);

/* Gets the NF Browser application Engine alarm client handle  */
extern ULONG Netfront_GetAlarmClientHandle(void);

extern STATUS    NetFrontBrowser_Hide(void);

extern STATUS Netfront_Sms_key_TimerExpired(ULONG event, void *payload);
extern STATUS NetFrontSocketHandler(ULONG event, void *payload);

extern STATUS NetfrontEng_Init(UBYTE *szHomePageURL,
                              TAG area_tag,
                              TAG offscreen_area_tag,
                              TAG onscreen_plane_id);


STATUS NetfrontEng_SetHomePage(NF_ENGINE_DATA_TYPE_EPanel panel);
NF_ENGINE_DATA_TYPE_EFront NetfrontEng_getEZFront(void);

extern slim_int MenuCallJavaScript(void);
extern MENU_LEVEL getBrowserMenuType(void);
extern void contextualZoom_restoreVideoWinState(void);

BROWSER_STATUS NetfrontInit_GetStatus(void);

/*******************************************************************************
* Function Name :   DNSPEER_ResolutionEventHandler
* Description   :   This event handler will be called when  
*                   DNS RESOLUTION EVENT is triggered
*
* Parameters    :   in ULONG : event
*                   in void  : *payload
*
* Returns       :   STATUS : STATUS_DEFER_DEFAULT
*******************************************************************************/
STATUS DNSPEER_ResolutionEventHandler(_in_ ULONG event, _in_ void *payload);

/*******************************************************************************
* Function Name :   NFCOOKIES_SaveToFile
* Description   :   Saves the persistent cookies present in engine to flash file.
*
*
* Parameters    :   None
*
* Returns       :   None
*******************************************************************************/
void NFCOOKIES_SaveToFile(void);

/*******************************************************************************
* Function Name :   NFCOOKIES_LoadFromFile
* Description   :   Loads the persistent cookies present in flash file engine.
*
*
* Parameters    :   In: the engine instance where the cookie information is to
*                   be stored
*
* Returns       :   None
*******************************************************************************/
void NFCOOKIES_LoadFromFile(_in_ NF_ENGINE_DATA_TYPE_EFront app_ez_front);

/*******************************************************************************
* Function Name :   Netfront_IsOverlayApp
* Description   :   Checks if the NetFront Engine is started in overlay mode or
*                   normal mode (individual application)
*
* Parameters    :   None
*
* Returns       :   BOOLEAN - TRUE if overlay mode
*******************************************************************************/
BOOLEAN Netfront_IsOverlayApp(void);

/*******************************************************************************
* Function Name :   NetfrontEventHandler_Init
* Description   :   Initializes the Event handler of NF ADP layer with
*                   AppManager
*
* Parameters    :   None
*
* Returns       :   STATUS
*******************************************************************************/
STATUS  NetfrontEventHandler_Init(void);

/*******************************************************************************
* Function Name :   NetfrontEng_Exit
* Description   :   Kill NetFront browser based on the mode of launch
*
* Parameters    :   NF_EXIT_STATE
*
* Returns       :   Void
*******************************************************************************/
void NetfrontEng_Exit(NF_EXIT_STATE enNFExitState);

#ifdef PATCH_IGNORE_KEYS_ON_LOADING
/*******************************************************************************
* Function Name :   NetfrontEng_SetPageLoadingStatus
* Description   :   Sets the f_is_page_loading with the parameter.
*
* Parameters    :   IN:BOOLEAN - status
*
* Returns       :   Void
*******************************************************************************/
void NetfrontEng_SetPageLoadingStatus(BOOLEAN state);

/*******************************************************************************
* Function Name :   NetfrontEng_GetPageLoadingStatus
* Description   :   Get the current status of the f_is_page_loading.
*
* Parameters    :   None
*
* Returns       :   current f_page_loading_status status.
*******************************************************************************/
BOOLEAN NetfrontEng_GetPageLoadingStatus(void);
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/

/*******************************************************************************
* Function Name :   NetFrontEng_GetFGAreaTag
* Description   :   Gets the onscreen area tag
*
* Parameters    :   IN: TAG* - ON Screen Area Tag
*
* Returns       :   Void
*******************************************************************************/
void NetFrontEng_GetFGAreaTag(TAG *on_screen);

/*******************************************************************************
* Function Name :   NETFRONTENG_GetOnScreenPlaneId
* Description   :   Gets the onscreen plane Id
*
* Parameters    :   OUT: TAG* - onscreen plane id
*
* Returns       :   Void
*******************************************************************************/
void NETFRONTENG_GetOnScreenPlaneId(TAG *onscr_plane_id);

/*****************************************************************************
*
* Function Name :   NetfrontMinuteTicker
* Description   :   handler of time.
* Parameters    :   in- ULONG :  event
*                   in- void *payload:
* Changes       :
* Returns       :   STATUS
*                    STATUS_DEFER_DEFAULT : event need to handel by some other handler.
*
*
*****************************************************************************/
STATUS NFCOOKIES_MinuteTicker(ULONG event, void *payload);

#ifdef ENABLE_PLUGIN_SERVICE_SELECTION
/*****************************************************************************
*
* Function Name :   NetfrontStartTriggerHandler
* Description   :   call-back function to handel start triger event from lower layer.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*                    OK : if event is consumed by apllication call-back function
*                    STATUS_DEFER_DEFAULT: otherwise.
*
*****************************************************************************/
STATUS NetfrontStartTriggerHandler(ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   NetfrontSecondTicker
* Description   :   handler of time.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*                    STATUS_DEFER_DEFAULT : event need to handel by some other handler.
*
*
*****************************************************************************/
STATUS NetfrontSecondTicker( ULONG event, void *payload );

/*****************************************************************************
*
* Function Name :   SERVICES_HandleServiceStatus
* Description   :   handler of service event.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*					 OK: if event is consumed.
*                    STATUS_DEFER_DEFAULT : event need to handel by some other handler.
*
*
*****************************************************************************/
STATUS SERVICES_HandleServiceStatus(ULONG event, void *payload);

/*****************************************************************************
*
* Function Name :   SERVICES_LaunchTriggerURL
* Description   :   handler of trigger URL event.
* Parameters    :   None
*
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void SERVICES_LaunchTriggerURL(void);

#endif /* ENABLE_PLUGIN_SERVICE_SELECTION */

#ifdef ENABLE_NDS_SGW
/*******************************************************************************
* Function Name :   SGW_RegisterNDSDigestAuthCreate
* Description   :   Overide the default MD5 authentication algorithm with
*                   NDS properitary secure gateway algorithm
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void SGW_RegisterNDSDigestAuthCreate(void);
#endif /* ENABLE_NDS_SGW */

/*******************************************************************************
* Function Name :   NetfrontSearchKeyFromList
* Description   :   Check if key is registered by application
*
*
* Parameters    :   keyCode
*
* Returns       :   TRUE:  if key is registered by Application
                    FALSE:  other wise.
*******************************************************************************/
BOOLEAN NetfrontSearchKeyFromList(slim_int keycode);

/*******************************************************************************
* Function Name :   NetFrontEng_LaunchErrorPageTriggerURL
* Description   :   Launch the page on which the error page is triggered because
*                   of any error. URL of the page will be part of the query
*                   parameter of error page url "errorURL"
*
* Parameters    :   None
*
* Returns       :   Void
*******************************************************************************/
void NetFrontEng_LaunchErrorPageTriggerURL(void);

/*****************************************************************************
* Function Name :   NETFRONTENG_IsActive
* Description   :   To check the NetFront Browser status
* Parameters    :
* Changes       :
* Returns       :   BOOLEAN : TRUE  -> Active
*                           : FALSE -> Not active
*****************************************************************************/
BOOLEAN NETFRONTENG_IsActive(void);

/*******************************************************************************
* Function Name :   SYSEVENT_SearchEventFromList
* Description   :   Check if System event is registered by application
*
*
* Parameters    :   event
*
* Returns       :   OK:  if event is registered by Application
                    STATUS_DEFER_DEFAULT:  other wise.
*******************************************************************************/
STATUS SYSEVENT_SearchEventFromList(ULONG event);

/*****************************************************************************
*
* Function Name :   NetfrontInit_GetStatus
* Description   :   Returns the netfront browser status
*
* Parameters    :
*
* Returns       :   Return the browser status
*
*****************************************************************************/
BROWSER_STATUS NetfrontInit_GetStatus(void);

/*****************************************************************************
*
* Function Name :   NetfrontInit_SetErrorCode
* Description   :   Sets the error code
*
* Parameters    :   APPMGR_ERROR_CODE error_code
*
* Returns       :   void
*
*****************************************************************************/
void NetfrontInit_SetErrorCode(APPMGR_ERROR_CODE error_code);

/*****************************************************************************
*
* Function Name :   NETFRONTEVENTHANDLER_DefaultKeyHandling
* Description   :   Handler function to handle the default keys.
* Parameters    :   in- ULONG : df_key_code
*
*
* Returns       :  None
*****************************************************************************/
void NETFRONTEVENTHANDLER_DefaultKeyHandling(ULONG df_keycode);

/*****************************************************************************
*
* Function Name :   NetFrontEng_GetHomePageURL
* Description   :   Returns the currently showing home page
*
* Parameters    :
*
* Returns       :   Return the home page url
*
*****************************************************************************/
UBYTE* NetFrontEng_GetHomePageURL(void);

/*****************************************************************************
*
* Function Name :   NETFRONTEZBCALLBACK_GetLaunchUrlFlag(void);
* Description   :   Returns the flag if launch url is present
*
* Parameters    :
*
* Returns       :   Returns TRUE - If launch url is present
                            FALSE- If launch url is not present
*
*****************************************************************************/
BOOLEAN NETFRONTEZBCALLBACK_GetLaunchUrlFlag(void);

/*****************************************************************************
* Function Name :   NETFRONTENG_IsHDResolution
* Description   :   To check the current display resolution
* Parameters    :
* Changes       :
* Returns       :   BOOLEAN : TRUE  -> HD RESOLUTION
*                           : FALSE -> SD RESOLUTION
*****************************************************************************/
BOOLEAN NETFRONTENG_IsHDResolution(void);

/*****************************************************************************
* Function Name :   NETFRONTENG_ShowKeyboardApp
* Description   :   Activates the keyboard application
* Parameters    :
* Changes       :
* Returns       :   None
*****************************************************************************/
void NETFRONTENG_ShowKeyboardApp(void);

/*****************************************************************************
* Function Name :   NETFRONTENG_ShowContentApp
* Description   :   Activates the actual content application
* Parameters    :
* Changes       :
* Returns       :   None
*****************************************************************************/
void NETFRONTENG_ShowContentApp(void);


#ifdef STB_PATCHES_WINSTATE_DOCLOAD
/*****************************************************************************
* Function Name :   NETFRONTENG_ShowLoadingIcon
* Description   :   Plays an animated Loading Icon
* Parameters    :   event_state:
*                   if the event is LOADING_ICON_EVENT_DOC_START (or)
*                   LOADING_ICON_EVENT_FOCUS, then the loading icon is displayed
*                   and the loading icon active state is set as active
* Changes       :
* Returns       :   None
*****************************************************************************/
void NETFRONTENG_ShowLoadingIcon(LOADING_ICON_EVENT_STATE event_state);


/*****************************************************************************
* Function Name :   NETFRONTENG_HideLoadingIcon
* Description   :   Hides the animated Loading Icon
* Parameters    :   event_state:
*                   if the event is LOADING_ICON_EVENT_DOC_END (or)
*                   LOADING_ICON_EVENT_MINIMIZE, then the loading icon is hided
*                   and the loading icon active state is set as inactive
* Changes       :
* Returns       :   None
*****************************************************************************/
void NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_STATE event_state);
#endif /*STB_PATCHES_WINSTATE_DOCLOAD*/

#if defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG) && defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES)
/*****************************************************************************
* Function Name :   NFDEBUG_MemoryStatistics
* Description   :   API to print the Memory statistics(Image, Script, etc)
* Parameters    :   None
* Changes       :
* Returns       :   None
*****************************************************************************/
void NFDEBUG_MemoryStatistics(void);
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG && SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
#endif /*_NETFRONT_FUNCTION_DEC_H*/

