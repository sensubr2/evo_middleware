/*
	widget.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  widget.h
 */

#ifndef SLIM_WIDGET_H
#define SLIM_WIDGET_H

#include <slim/slim.h>
#include <slim/widget/widgetplayer/widget/widgetbase.h>
#include <slim/widget/widgetplayer/widget/wdgtpeer.h>
#include <slim/nf/applog/nf_applog.h>
#include <slim/widget/widgetutil/widgetutil.h>
#include <slim/nf/browser/browsaux.h>

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#include <slim/widget/bondisecuritymgr/bondisecuritymgr.h>
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/widget/widgetplayer/bondi/bondi.h>
#endif /* SLIM_CONFIG_USE_BONDI */

#ifdef SLIM_CONFIG_USE_JIL_BRONZE
#include <slim/widget/widgetplayer/jil/jil.h>
#endif /* SLIM_CONFIG_USE_JIL_BRONZE */

SLIM_BEGIN_C_LINKAGE

#define SLIM_WIDGET_VERSION_MAJOR (3)
#define SLIM_WIDGET_VERSION_MINOR (0)
#define SLIM_WIDGET_VERSION_MICRO (0)
#define SLIM_WIDGET_VERSION_STRING SLIM_T("3.0.0")

/* Debug Symbols */

#ifdef SLIM_CONFIG_DEBUG

/*
 * Define the following symbol if you want to use Widget_TEST() in order to do unit
 * test for widget functions
 */
/* #define SLIM_CONFIG_DEBUG_WIDGET_TEST */

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
/*
 * Define the following symbol if you want to use TWResXMLParser_TEST() in order to do unit
 * test for the response xml parser.
 */
#define SLIM_CONFIG_DEBUG_WIDGETUPDATE_WIDGET_RESPONSE_XML_PARSER_TEST
#define SLIM_CONFIG_DEBUG_WIDGETUPDATE_PLAYER_RESPONSE_XML_PARSER_TEST

/*
 * Define the following symbol if you want to use TBrowser_WidgetUpdate_TEST in order to do unit
 * test for widget update.
 */
/* #define SLIM_CONFIG_DEBUG_WIDGET_UPDATE_UNITTEST */

#endif

#endif /* SLIM_CONFIG_DEBUG */

/* TWidgetInitInfo */

/**
 * Callback function which notifies an URL to be opened by an external application (ex. web browser)
 *
 * @param      self          Browser Engine instance
 * @param[in]  in_window     Browser Window instance
 * @param[in]  in_url        URL
 * @param[in]  in_url_len    Length of in_url (bytes)
 * @param[in]  in_charset    Charset of in_url (SLIM_CHARSET_XXX)
 * @param[in]  in_user_data  User data
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Failed
 *
 * This callback function is called in the following cases.
 *
 *   - widget.openURL() is invokded
 *   - a link to an external URL is clicked
 *   - a form which sends information to an external URL is submitted
 */
typedef slim_int (*TBrowser_WidgetOpenURLProc)(TBrowser *self, TBrowserWindow *in_window,
	slim_char *in_url, slim_int in_url_len, slim_int in_charset, slim_opaque in_user_data);

struct TWidgetInitInfo_ {
	slim_opaque fUserData;
	slim_opaque fStorage;			/* TWMStorage */
	slim_opaque fSecurityManager;
	TBrowser_WidgetOpenURLProc fOpenURLProc;
	slim_bool fTransparent;
};
typedef struct TWidgetInitInfo_ TWidgetInitInfo;

#define SLIM_WIDGET_FLAG_NORMAL 0x00000001
#define SLIM_WIDGET_FLAG_MAXIMIZE 0x00000002
#define SLIM_WIDGET_FLAG_DISPLAY_DONE 0x00000004
#define SLIM_WIDGET_FLAG_LANDSCAPE 0x00000008  /* deprecated */

/* TWidgetJSClass */

struct TWidgetJSClass_ {
	TJSDelayCCodeObject *fJSWidgetObject_BindFunction;
	slim_int fJSWidgetObject_Size_BindFunction;
};
typedef struct TWidgetJSClass_ TWidgetJSClass;

#ifdef SLIM_CONFIG_DEBUG
#ifdef SLIM_CONFIG_DEBUG_WIDGETUPDATE_WIDGET_RESPONSE_XML_PARSER_TEST
SLIM_API void TWContentResXMLParser_TEST(void);
#endif
#ifdef SLIM_CONFIG_DEBUG_WIDGETUPDATE_PLAYER_RESPONSE_XML_PARSER_TEST
SLIM_API void TWPlayerResXMLParser_TEST(void);
#endif
#endif 

/* TWidgetContentClass */

struct TWidgetContentClass_ {
	TMultiContentClass fBase;
	slim_int fReadFileChunkSize;
	slim_int fMaxReadersPerContent;
	TWidgetConfigXMLParserClass fConfigXMLParserClass;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TWidgetSignatureXMLParserClass fSignatureXMLParserClass;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct TWidgetContentClass_ TWidgetContentClass;

/* TWidgetContentChannelClass */

struct TWidgetContentChannelClass_ {
	TMultiContentChannelClass fBase;
};
typedef struct TWidgetContentChannelClass_ TWidgetContentChannelClass;

/* TWidgetClass */

/**
 * Allows to access to network unconditionally
 *
 * This is an internal flag.
 */
#define SLIM_WIDGET_CLASS_FLAG_UNCONDITIONAL_NETWORK_ACCESS	0x00000001

/**
 * Executes an additional initialization for TWidget
 *
 * @param  self  TWidget instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This callback fuction is called after basic initialization for TWidget.
 */
typedef slim_int (*TWidgetInitializeInstanceProc)(TWidget self);

/**
 * Executes an additional finalization for TWidget
 *
 * @param  self  TWidget instance
 *
 * This callback function is called before basic finalization for TWidget.
 */
typedef void (*TWidgetFinalizeInstanceProc)(TWidget self);

/**
 */
typedef slim_bool (*TBrowserWidgetCheckSchemeProc)(TBrowser *self, TBrowserWindow *in_window,
	TURLString in_url);

#ifdef SLIM_CONFIG_USE_BONDI

/* TWidgetJSBondiClass */

struct TWidgetJSBondiClass_ {
	TWidgetJSClass fJSBondiObjectClass;
	TJSCCodeInfo *fJSCCodeInfo_GenericError;
	TJSCCodeInfo *fJSCCodeInfo_DeviceAPIError;
	TJSCCodeInfo *fJSCCodeInfo_SecurityError;
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	TJSCCodeInfo *fJSCCodeInfo_GalleryError;
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	TJSCCodeInfo *fJSCCodeInfo_PositionError;
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
};
typedef struct TWidgetJSBondiClass_ TWidgetJSBondiClass;

#endif /* SLIM_CONFIG_USE_BONDI */

#ifdef SLIM_CONFIG_USE_JIL_SILVER

/* TWidgetJSJilClass */

struct TWidgetJSJilClass_ {
	TWidgetJSClass fJSJilWidgetObjectClass;
	TJSCCodeInfo *fJSCCodeInfo_Exception;
};
typedef struct TWidgetJSJilClass_ TWidgetJSJilClass;

#endif /* SLIM_CONFIG_USE_JIL_SILVER */


struct TWidgetClass_ {
	slim_int fFlag;	/* SLIM_WIDGET_CLASS_FLAG_XXX */
	TDataArena fDataArena;
	TWidgetJSClass fJSWidgetClass;
	BrowserWindow_ProgressProc fOriginalProgressProc;
	TBrowserWidgetCheckSchemeProc fCheckSchemeProc;
	TPageDepotScriptEngine_NewContextProc fOriginalNewContextProc;
	TPageDepotScriptEngine_DeleteContextProc fOriginalDeleteContextProc;
	TDOMCheckXHRPolicyProc fOriginalCheckXHRPolicyProc;
	PageDepot_OpenInclusionProc fOriginalOpenInclusion;
	HTMLBoxHandlers_HandleProc fOriginalPrepareOpenElement;
	TWidgetInitInfo fInitInfo;
	TWidgetContentClass fWidgetContentClass;
	TWidgetContentChannelClass fWidgetContentChannelClass;
	slim_bool fLockPref;
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
	TJSCustomClass fJSCustomClass;
#ifdef SLIM_CONFIG_USE_JS_CUSTOM_LOCATION
	TJSCustomLocationObjectClass fJSCustomLocationObjectClass;
#endif
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
#ifdef SLIM_CONFIG_USE_BONDI
	TWidgetJSBondiClass fJSBondiClass;
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	TWidgetJSJilClass fJSJilClass;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	TBrowserCommandHandler fBrowserCommandHandler;

	/* for customization */
	slim_int fInstanceSize;
	TWidgetInitializeInstanceProc fInitializeInstanceProc;
	TWidgetFinalizeInstanceProc fFinalizeInstanceProc;

#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TAppLogManager fAppLogManager;/*It must NOT be in handle. i.e. It's address must NOT be moved.*/
#endif
};

/* TBrowser Extensions */

/**
 * Initializes a Browser Engine instance as the widget player
 *
 * @param      self             Browser Engine instance
 * @param[in]  in_widget_class  Widget Class instance
 * @param[in]  in_init_info     Initialization Information
 *
 * @retval  !=slim_false  Succeeded
 * @retval  ==slim_false  Failed
 *
 * This API calls TBrowser_StandardInitialize() internally to process the basic initialization of
 * the Browser Engine, after that processes a widget-specific initialization.
 *
 * When this API returns slim_false, the caller must not call TBrowser_WidgetFinalize(). Otherwise,
 * the caller must call TBrowser_WidgetFinalize() in finalization of the widget player application.
 *
 * in_init_info must not be slim_nil. If slim_nil, this API returns slim_false.
 */
SLIM_API slim_bool TBrowser_WidgetInitialize(TBrowser *self, TWidgetClass *in_widget_class,
	TWidgetInitInfo *in_init_info);

/**
 * Finalizes a Browser Engine instance as the widget player
 *
 * @param      self             Browser Engine instance
 * @param[in]  in_widget_class  Widget Class instance
 *
 * @return  None
 *
 * This API finalizes a Browser Engine instance as widget player engine.
 *
 * This API calls TBrowser_StandardFinalize() internally to process the basic finalization of the
 * Browser Engine after finalizing a widget-specific finalization.
 */
SLIM_API void TBrowser_WidgetFinalize(TBrowser *self, TWidgetClass *in_widget_class);

/**
 * Set default values of PWS preferences for NFB Widgets
 *
 * @param  self  Browser Engine instance
 *
 * - Disable to draw focus outline around a focused frame/iframe pane
 */
SLIM_API void TBrowser_WidgetSetDefaultPWSPref(TBrowser *self);

/**
 * Loads a widget content
 *
 * @param      self            Browser Engine instance
 * @param[in]  in_window       Browser Window instance
 * @param[in]  in_flag         Window mode flag (SLIM_WIDGET_FLAG_XXX)
 * @param[in]  in_content_id   Content ID
 * @param[in]  in_instance_id  Instance ID
 * @param[in]  in_base_uri     Base URl for Widget (C string)
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_INVAL     Invalid arguments
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_NOTFOUND  There is no widget content specified by in_content_id
 * @retval  SLIM_E_FOUND     Need to unload widget content already loaded
 * @retval  SLIM_E_GENERIC   Other error
 *
 * This API loads a widget content to the target browser window.
 *
 * It is necessary to call TBrowser_WindowUnloadWidget() before loading other widget content into
 * the target browser window which had already loaded a widget content. This API returns
 * SLIM_E_FOUND when a widget content had already been loaded into the target browser window.
 *
 * in_instance_id is required. This API returns SLIM_E_INVAL if in_instance_id is equal to slim_nil
 * or empty C string.
 */
SLIM_API slim_int TBrowser_WindowLoadWidget(TBrowser *self, TBrowserWindow *in_window,
	slim_int in_flag, slim_opaque in_content_id, slim_opaque in_instance_id, slim_char *in_base_uri);

/**
 * Unload widget content
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This API is unload the widget.
 * After called this API, you MUST call TBrowser_AllProgress().
 * Because "onunload" and "onremove" event are occurred in progress.
 *
 */
SLIM_API slim_int TBrowser_WindowUnloadWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * Reload a widget content
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_NOTFOUND  No widget content is loaded to the window
 * @retval  SLIM_E_GENERIC   Other error
 */
SLIM_API slim_int TBrowser_WindowReloadWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * Tidy widget content
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * This API is tidy the widget.
 *
 */
SLIM_API void TBrowser_WindowTidyWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * Checks whether a JavaScript property is defined or not
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 * @param[in]  in_path    Path to the property to be checked
 *
 * @retval  slim_true     Defined
 * @retval  slim_false    Undefined
 */
SLIM_API slim_bool TBrowser_WindowCheckJSWidgetProperty(TBrowser *self, TBrowserWindow *in_window,
	slim_char *in_path);

/**
 * Checks whether a JavaScript event handler is defined or not
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 * @param[in]  in_path    Path to the property to be checked
 *
 * @retval  slim_true     Defined
 * @retval  slim_false    Undefined
 */
SLIM_API slim_bool TBrowser_WindowCheckJSWidgetEventHandler(TBrowser *self,
	TBrowserWindow *in_window, slim_char *in_path);

/**
 * Maximize widget window
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This API fire "onmaximze" event of the widget.
 *
 */
SLIM_API slim_int TBrowser_WindowMaximizeWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * Restore widget window
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This API fire "onminimze" event of the widget.
 *
 */
SLIM_API slim_int TBrowser_WindowRestoreWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * Dock widget window
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This API fire "ondock" event of the widget.
 *
 */
SLIM_API slim_int TBrowser_WindowDockWidget(TBrowser *self, TBrowserWindow *in_window);

#ifdef SLIM_CONFIG_USE_JIL_SILVER

/**
 * Wakeup widget window
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Other error
 *
 * This API fire "onWakeup" event of the widget.
 *
 */
SLIM_API slim_int TBrowser_WindowWakeupWidget(TBrowser *self, TBrowserWindow *in_window);

#endif /* SLIM_CONFIG_USE_JIL_SILVER */

/**
 * Get information about config.xml of a widget loaded to a browser window
 *
 * @param       self       Browser Engine instance
 * @param[in]   in_window  Browser Window instance
 * @param[out]  out_info   TWidgetConfigXMLInfo instance
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_INVAL    Invalid argument
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 */
SLIM_API slim_int TBrowser_WindowWidgetConfigXMLInfo(TBrowser *self, TBrowserWindow *in_window,
	TWidgetConfigXMLInfo *out_info);

/**
 * Set timeout value for SLIM_BRCOMMAND_WIDGET_NOTIFY_DISPLAY_DONE.
 *
 * @param       self       Browser Engine instance
 * @param[in]   in_timeout  timeout value(ms)
 *
 */
SLIM_API void TBrowser_SetWidgetDisplayDoneTimeout(TBrowser *self, slim_int in_timeout);

/**
 * Remove widget window
 *
 * @warning  This API is obsolete. Please use TBrowser_WindowUnloadWidget().
 */
SLIM_API slim_int TBrowser_WindowRemoveWidget(TBrowser *self, TBrowserWindow *in_window);

/**
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_INVAL     in_window == slim_nil
 * @retval  SLIM_E_NOTFOUND  Widget content is not loaded
 */
SLIM_API slim_int TBrowser_WindowWidgetContentID(TBrowser *self, TBrowserWindow *in_window,
	slim_opaque *out_content_id);

/**
 * Checks whether preference is changed or not
 *
 * @param      self       Browser Engine instance
 * @param[in]  in_window  Browser Window instance
 */
SLIM_API slim_bool TBrowser_WindowIsWidgetPreferenceChanged(TBrowser *self,
	TBrowserWindow *in_window);

/**
 * Gets size of serialized preference data
 */
SLIM_API slim_int TBrowser_WindowSerializedWidgetPreferenceSize(TBrowser *self,
	TBrowserWindow *in_window);

/**
 * Serializes preference data
 */
SLIM_API slim_int TBrowser_WindowSerializeWidgetPreference(TBrowser *self,
	TBrowserWindow *in_window, slim_byte *out_buf, slim_int in_len, slim_int *out_len);

/**
 * Gets widget instance ID
 */
SLIM_API slim_int TBrowserWindow_WidgetInstanceID(TBrowserWindow *self, slim_opaque *out_instance_id);

SLIM_API slim_int TBrowser_WidgetHandleSetLocation(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply);
SLIM_API slim_int TBrowser_WidgetHandleOpenWindow(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply);
SLIM_API slim_int TBrowser_WidgetHandleDeleteWindow(TBrowser *self, TBrowserCommand *in_cmd,
	TBrowserReply *in_reply);

/**
 */
SLIM_API void TBrowser_WidgetWindowSuspend(TBrowser *self, TBrowserWindow *in_window);

/**
 */
SLIM_API void TBrowser_WidgetWindowResume(TBrowser *self, TBrowserWindow *in_window);

/**
 * Gets widget engine version
 *
 * @param      self          Browser Engine instance
 * @param[in]  in_window     Browser Window instance
 * @out_engine_version       SLIM_WIDGET_CONTENT_ENGINE_VERSION_xxx
 *
 * @retval                   SLIM_E_OK, SLIM_E_GENERIC
 */
SLIM_API slim_int TBrowser_WidgetWindowEngineVersion(TBrowser *self, TBrowserWindow *in_window, slim_int *out_engine_version);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/**
 */
SLIM_API slim_int TBrowser_WidgetPromptCacheInfo(TBrowser *self, TBrowserWindow *in_window,
	TBONDISecurityPromptCacheInfo **out_info, slim_int *out_num);

/**
 */
SLIM_API void
TBrowser_WidgetClearPromptData(TBrowser *self, TBrowserWindow *in_window);

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

enum {
	SLIM_WIDGET_SIGNATURE_TYPE_SIGNATURE = 0,
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	SLIM_WIDGET_SIGNATURE_TYPE_DISTRIBUTORSIGNATURE,
	SLIM_WIDGET_SIGNATURE_TYPE_AUTHORSIGNATURE,
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	SLIM_WIDGET_SIGNATURE_TYPES
};

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#define SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_UPDATE         0x00000001
#define SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_BLACKLIST      0x00000002
#define SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_FALSIFICATION  0x00000004
#define SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_MASK (SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_UPDATE|SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_BLACKLIST|SLIM_WIDGETCONTENT_UPDATECHECK_METHOD_FALSIFICATION)

enum {
	SLIM_WIDGET_UPDATE_STATUS_NONE = -1,
	SLIM_WIDGET_UPDATE_STATUS_NOTUPDATE = 0,
	SLIM_WIDGET_UPDATE_STATUS_UPDATE,
	SLIM_WIDGET_UPDATE_STATUS_SECURITY_UPDATE,
	SLIM_WIDGET_UPDATE_STATUS_RECOMMEND_DELETE,
	SLIM_WIDGET_UPDATE_STATUS_EXPIRED,
	SLIM_WIDGET_UPDATE_STATUS_UNKNOWN = 9
#ifndef STB_PATCHES_ST20
,		/* possibility of adding */
#endif /* !STB_PATCHES_ST20 */
};

enum {
	SLIM_WIDGETVERIFY_STATUS_NONE = -1,
	SLIM_WIDGETVERIFY_STATUS_GOOD = 0,
	SLIM_WIDGETVERIFY_STATUS_BAD = 1,
	SLIM_WIDGETVERIFY_STATUS_UNKNOWN = 2
};

struct TWidgetContentInfo_ {
	slim_char *fContentId;
	slim_int fContentIdLen;
	slim_char *fTitle;
	slim_int fTitleLen;
	slim_char *fVersion;
	slim_int fVersionLen;
	slim_char *fDistributeURL;
	slim_int fDistributeURLLen;
};
typedef struct TWidgetContentInfo_ TWidgetContentInfo;

struct TWidgetContentUpdateInfo_ {
	TURLString fUpdateURI;
	slim_int fUpdateStatus;
	slim_int fBlackListedStatus;
	slim_int fFalsifiedStatus;
};
typedef struct TWidgetContentUpdateInfo_ TWidgetContentUpdateInfo;

struct TWidgetPlayerInfo_ {
	slim_char *fId;
	slim_int fIdLen;
	slim_char *fVersion;
	slim_int fVersionLen;
	slim_char *fLang;
	slim_int fLangLen;
	slim_char *fURI;
	slim_int fURILen;
};
typedef struct TWidgetPlayerInfo_ TWidgetPlayerInfo;

struct TWidgetPlayerUpdateInfo_ {
	slim_int fStatus;
	TString fVersion;
	TURLString fUpdateURI;
	slim_byte *fHash;
	slim_int fHashLen;
};
typedef struct TWidgetPlayerUpdateInfo_ TWidgetPlayerUpdateInfo;


/**
 * Retrieve widget update information from servers
 *
 * @param      self         Browser Engine instance
 *
 * @retval                  Possible sleep time (ms)
 *                          Returns SLIM_INT_MAX if it is possible to sleep indefinitely.
 */
SLIM_API slim_int TBrowser_WidgetUpdate_Progress(TBrowser *self);

/**
 * Test whether a URL is for an update request
 *
 * @param      self         Browser Engine instance
 * @param[in]  in_url       URL
 *
 * @retval  slim_true       in_url is for an update request
 * @retval  slim_false      in_url is not for an update request
 */
SLIM_API slim_bool TBrowser_WidgetUpdate_IsUpdateRequestURL(TBrowser *self, TURLString in_url);

/**
 * Add a widget content to check for update
 *
 * @param      self         Browser Engine instance
 * @param[in]  in_node_id   Widget content's ID in storage
 * @param[in]  in_info      Various information of the widget contents specified by in_node_id
 * @param[in]  in_method    Update check method (update/blacklist/falsification)
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_INVAL     TBrowser instance has not been initialized as a widget player
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
SLIM_API slim_int TBrowser_WidgetUpdate_AddWidget(TBrowser *self, 
					slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method);
/**
 * Remove a widget content
 *
 * @param      self         Browser Engine instance
 * @param[in]  in_node_id   Widget content's ID in storage
 */
SLIM_API void TBrowser_WidgetUpdate_RemoveWidget(TBrowser *self, slim_opaque in_node_id);

/**
 * Start checking widget update information
 *
 * @param      self         Browser Engine instance
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Failed
 * @retval  SLIM_E_INVAL     TBrowser instance has not been initialized as a widget player
 */
SLIM_API slim_int TBrowser_WidgetUpdate_WidgetStartChecking(TBrowser *self);

/**
 * Abort retrieving widget update information.
 *
 * @param      self         Browser Engine instance
 *
 */
SLIM_API void TBrowser_WidgetUpdate_WidgetAbort(TBrowser *self);


SLIM_API slim_int TBrowser_WidgetUpdate_GetWidgetUpdateErrorCode(TBrowser *self);

/**
 * Get widget update information
 *
 * @param      self         Browser Engine instance
 * @param[in]  in_node_id   Widget content's ID in storage
 * @param[out] out_info     Update information
 *
 * @retval   slim_true      Success
 * @retval   slim_false     Failure
 */
SLIM_API slim_bool TBrowser_WidgetUpdate_GetWidgetUpdateInfo(TBrowser *self, 
           slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info);

/**
 * Delete all widget update information stored in Browser Engine
 *
 * @param      self         Browser Engine instance
 */
SLIM_API void TBrowser_WidgetUpdate_DeleteWidgetUpdateInfo(TBrowser *self);

/**
 * Start checking player update information
 *
 * @param      self         Browser Engine instance
 * @param[in]  in_info      Player information for update check
 *
 * @retval  SLIM_E_OK        Succeeded
 * @retval  SLIM_E_GENERIC   Failed
 * @retval  SLIM_E_INVAL     TBrowser instance has not been initialized as a widget player
 */
SLIM_API slim_int TBrowser_WidgetUpdate_PlayerStartChecking(TBrowser *self, TWidgetPlayerInfo *in_info);

/**
 * Abort retrieving player update information.
 *
 * @param      self         Browser Engine instance
 *
 */
SLIM_API void TBrowser_WidgetUpdate_PlayerAbort(TBrowser *self);

SLIM_API slim_int TBrowser_WidgetUpdate_GetPlayerUpdateErrorCode(TBrowser *self);

/**
 * Get player update information
 *
 * @param      self         Browser Engine instance
 * @param[out] out_info     Update information
 *
 * @retval   slim_true      Success
 * @retval   slim_false     Failure
 */
SLIM_API slim_bool TBrowser_WidgetUpdate_GetPlayerUpdateInfo(TBrowser *self, TWidgetPlayerUpdateInfo *out_info);

/**
 * Delete the player update information stored in Browser Engine
 *
 * @param      self         Browser Engine instance
 */
SLIM_API void TBrowser_WidgetUpdate_DeletePlayerUpdateInfo(TBrowser *self);

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */


/* from brwwdgt.h */
struct TBrowserNotifyDisplayDone_ {
	TBrowserWindow *fWindow;
};
typedef struct TBrowserNotifyDisplayDone_ TBrowserNotifyDisplayDone;
typedef void (*TBrowser_NotifyDisplayDoneProc)(TBrowser *self, TBrowserNotifyDisplayDone *in_notify);

enum {
	SLIM_WIDGET_DISP_STATE_NORMAL,
	SLIM_WIDGET_DISP_STATE_MAXIMIZED,
	SLIM_WIDGET_DISP_STATE_DOCKED,
	SLIM_WIDGET_DISP_STATES
};

struct TBrowserWidgetChangeDisplayState_ {
	TBrowserWindow *fWindow;
	slim_int fDispState;
};
typedef struct TBrowserWidgetChangeDisplayState_ TBrowserWidgetChangeDisplayState;
typedef void (*TBrowser_WidgetChangeDisplayStateProc)(TBrowser *self, TBrowserWidgetChangeDisplayState * in_state);

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
enum {
	SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE,
	SLIM_WIDGETCONTENT_UPDATECHECK_STATE_SETUP,
	SLIM_WIDGETCONTENT_UPDATECHECK_STATE_RETRIEVING,
	SLIM_WIDGETCONTENT_UPDATECHECK_STATE_DONE,
	SLIM_WIDGETCONTENT_UPDATECHECK_STATES
};

struct TBrowserWidgetContentUpdateCheckState_ {
	slim_int fState;
};
typedef struct TBrowserWidgetContentUpdateCheckState_ TBrowserWidgetContentUpdateCheckState;

typedef void (*TBrowser_NotifyWidgetContentUpdateCheckStateProc)(TBrowser *self, TBrowserWidgetContentUpdateCheckState *in_state);

enum {
	SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE,
	SLIM_WIDGETPLAYER_UPDATECHECK_STATE_SETUP,
	SLIM_WIDGETPLAYER_UPDATECHECK_STATE_RETRIEVING,
	SLIM_WIDGETPLAYER_UPDATECHECK_STATE_DONE,
	SLIM_WIDGETPLAYER_UPDATECHECK_STATES
};

struct TBrowserWidgetPlayerUpdateCheckState_ {
	slim_int fState;
};
typedef struct TBrowserWidgetPlayerUpdateCheckState_ TBrowserWidgetPlayerUpdateCheckState;

typedef void (*TBrowser_NotifyWidgetPlayerUpdateCheckStateProc)(TBrowser *self, TBrowserWidgetPlayerUpdateCheckState *in_state);

#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE*/

SLIM_API void TBrowser_SetNotifyDisplayDoneProc(TBrowser *self, TBrowser_NotifyDisplayDoneProc in_proc);
SLIM_API void TBrowser_SetWidgetChangeDisplayStateProc(TBrowser *self, TBrowser_WidgetChangeDisplayStateProc in_proc);
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
SLIM_API void TBrowser_SetNotifyWidgetContentUpdateCheckStateProc(TBrowser *self, TBrowser_NotifyWidgetContentUpdateCheckStateProc in_proc);
SLIM_API void TBrowser_SetNotifyWidgetPlayerUpdateCheckStateProc(TBrowser *self, TBrowser_NotifyWidgetPlayerUpdateCheckStateProc in_proc);
SLIM_API slim_int TBrowser_WidgetUpdate_GetWidgetUpdateCheckState(TBrowser *self);
SLIM_API slim_int TBrowser_WidgetUpdate_GetPlayerUpdateCheckState(TBrowser *self);
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

SLIM_API slim_int TBrowserMain_WidgetInitialize(TBrowserMain *self, TBrowser *in_browser);
SLIM_API void TBrowserMain_WidgetFinalize(TBrowserMain *self, TBrowser *in_browser);

/* For library debug */

#ifdef SLIM_CONFIG_DEBUG_WIDGET

enum {
	SLIM_WIDGET_DEBUG_LEVEL_INFO = 0,
	SLIM_WIDGET_DEBUG_LEVEL_WARN,
	SLIM_WIDGET_DEBUG_LEVEL_ERROR,
	SLIM_WIDGET_DEBUG_LEVEL_FATAL,
	SLIM_WIDGET_DEBUG_LEVEL_LOG,
	SLIM_WIDGET_DEBUG_LEVELS
};

SLIM_API void slimWidgetDebugMessagePeer(slim_char *in_module, slim_int in_level, char *in_func, char *in_format, ...);
SLIM_API void slimWidgetDebugMessageFinalizePeer();

#define SLIM_WIDGET_DEBUG_PLAYER_LOG0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_LOG, func, format)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG1(func, format, arg1)				\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_LOG, func, format, arg1)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_LOG, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG3(func, format, arg1, arg2, arg3)	\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_LOG, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_LOG, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_PLAYER_INFO0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO1(func, format, arg1)				\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO3(func, format, arg1, arg2, arg3)	\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_PLAYER_WARN0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN1(func, format, arg1)				\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN3(func, format, arg1, arg2, arg3)	\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_PLAYER_ERROR0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR1(func, format, arg1)				\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR3(func, format, arg1, arg2, arg3)	\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_PLAYER_FATAL0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL1(func, format, arg1)				\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL3(func, format, arg1, arg2, arg3)	\
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("Player"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1(func, format, arg1)			\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO3(func, format, arg1, arg2, arg3) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_INFO, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN1(func, format, arg1)			\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN3(func, format, arg1, arg2, arg3) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_WARN, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1(func, format, arg1)			\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR3(func, format, arg1, arg2, arg3) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_ERROR, func, format, arg1, arg2, arg3, arg4)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL0(func, format)					\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL1(func, format, arg1)			\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL2(func, format, arg1, arg2)		\
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL3(func, format, arg1, arg2, arg3) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2, arg3)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL4(func, format, arg1, arg2, arg3, arg4) \
	slimWidgetDebugMessagePeer(SLIM_T("JSCustom"), SLIM_WIDGET_DEBUG_LEVEL_FATAL, func, format, arg1, arg2, arg3, arg4)

#else

#define SLIM_WIDGET_DEBUG_PLAYER_INFO0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO1(func, format, arg1)						((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO3(func, format, arg1, arg2, arg3)			((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_INFO4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_PLAYER_WARN0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN1(func, format, arg1)						((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN3(func, format, arg1, arg2, arg3)			((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_WARN4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_PLAYER_ERROR0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR1(func, format, arg1)						((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR3(func, format, arg1, arg2, arg3)			((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_ERROR4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_PLAYER_FATAL0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL1(func, format, arg1)						((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL3(func, format, arg1, arg2, arg3)			((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_FATAL4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_PLAYER_LOG0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG1(func, format, arg1)						((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG3(func, format, arg1, arg2, arg3)			((void)0)
#define SLIM_WIDGET_DEBUG_PLAYER_LOG4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1(func, format, arg1)					((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO3(func, format, arg1, arg2, arg3)		((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_INFO4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN1(func, format, arg1)					((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN3(func, format, arg1, arg2, arg3)		((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_WARN4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1(func, format, arg1)					((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR3(func, format, arg1, arg2, arg3) 		((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL0(func, format)							((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL1(func, format, arg1)					((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL2(func, format, arg1, arg2)				((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL3(func, format, arg1, arg2, arg3) 		((void)0)
#define SLIM_WIDGET_DEBUG_JSCUSTOM_FATAL4(func, format, arg1, arg2, arg3, arg4)	((void)0)

#endif /* SLIM_CONFIG_DEBUG_WIDGET */

#ifdef SLIM_CONFIG_DEBUG_WIDGET_TEST
SLIM_API void Widget_TEST(void);
#endif

#ifdef SLIM_CONFIG_DEBUG_WIDGET_UPDATE_UNITTEST
SLIM_API void TBrowser_WidgetUpdate_TEST(TBrowser *self, 
					slim_opaque in_node_id, TWidgetContentInfo *in_info);
#endif
SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGET_H */
