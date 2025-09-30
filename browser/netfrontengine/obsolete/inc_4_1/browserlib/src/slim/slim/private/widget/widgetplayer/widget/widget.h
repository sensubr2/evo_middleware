/*
	widget.h
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   widget.h
 * @brief  Private APIs for widget
 */

#include <slim/slim.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/wdgtpref.h>
#include <slim/private/widget/widgetplayer/widget/widgetupdatechecker.h>
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
#include <slim/widget/widgetplayer/widget/widgetlog.h>
#endif
#include <slim/private/widget/widgetplayer/widget/widgetjsglue.h>

#ifndef SLIM_WIDGET_H_PRIVATE
#define SLIM_WIDGET_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#define SLIM_WIDGET_ENGINE_NAME			SLIM_T("NetFront Widgets")
#define SLIM_WIDGET_ENGINE_PROVIDER		SLIM_T("ACCESS CO., LTD.")
#define SLIM_WIDGET_ENGINE_VERSION		SLIM_T("NetFront Widgets/1.1")

/* JavaScript Widget Object */

enum {
	SLIM_WIDGET_OBJCLASS_JS_WIDGET = SLIM_OBJCLASS_JS_enums + 507,	/** @todo */
#ifdef SLIM_CONFIG_USE_BONDI
	SLIM_WIDGET_OBJCLASS_JS_BONDI,
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	SLIM_WIDGET_OBJCLASS_JS_JIL,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	SLIM_WIDGET_OBJCLASS_JS_enums
};

/**
 */
slim_char *TJSWidgetObject_Name(TJSClass *in_class, TJSObject self);
slim_bool TJSWidgetObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, slim_int in_flag, TJSGlueValue *out_value);
slim_bool TJSWidgetObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);

void TJSWidgetObject_openURL(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_preferenceForKey(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_setPreferenceForKey(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_savePreferences(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_maximize(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_restore(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSWidgetObject_dock(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
/**
 */
TJSObject JSWidgetObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state);

/* TWidgetJSClass */

/**
 * Initializes TWidgetJSClass instance
 *
 * @param  in_class  TWidgetClass instance
 */
void WidgetJSWidget_Initialize(TWidgetJSClass *in_class);

/**
 * Finalizes TWidgetJSClass instance
 *
 * @param  in_class  TWidgetClass instance
 */
void WidgetJSWidget_Finalize(TWidgetJSClass *in_class);

/**
 */
void WidgetJSWidget_InitializeClassTables(TWidgetJSClass *in_class);

/**
 */
void WidgetJSWidget_FinalizeClassTables(TWidgetJSClass *in_class);

enum {
	SLIM_WIDGET_JSOBJECT_TYPE_WIDGET = 0,
#ifdef SLIM_CONFIG_USE_BONDI
	SLIM_WIDGET_JSOBJECT_TYPE_BONDI,
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	SLIM_WIDGET_JSOBJECT_TYPE_JIL,
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
	SLIM_WIDGET_JSOBJECT_TYPES
};

/**
 */
slim_bool WidgetJSObject_Register(TJSThread in_thread, TJSObject in_global_object,
								  TWidgetJSClass *in_class, slim_char *in_name);
slim_bool WidgetJSObject_Get(TJSThread in_thread, TJSObject in_object, TFixedString in_name,
							 slim_int in_flag, slim_char *in_obj_name, TJSGlueValue *out_value);
TJSObject WidgetJSObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state,
							 TWidgetJSClass *in_class);

/* TWidgetContentClass */

/**
 * Initialize TWidgetContentClass
 */
void WidgetContent_Initialize(TWidgetContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena,
						 TWidgetContentChannelClass *in_channelcls, TURLSchemeInfoClass *in_url_scheme_info_class);

/**
 * Finalize TWidgetContentClass
 */
void WidgetContent_Finalize(TWidgetContentClass *in_class);

/**
 *  Constructor of TWidgetContent 
 */
TWidgetContent WidgetContent_New(TWidgetContentClass *in_class, slim_opaque in_storage,
	slim_opaque in_content_id);

/**
 * Set a chunk size of reading file
 */
#define WidgetContent_SetReadFileChunkSize(in_class, in_size)	((in_class)->fReadFileChunkSize = (in_size))

/**
 * Default function of TWidgetContentClass::fBase.fUpdateContentSpec
 *
 * You have to call this function in your function which overrides
 * TWidgetContentClass::fBase.fUpdateContentSpec.
 */
slim_int iTWidgetContent_UpdateContentSpec(iTMultiContent *base, TContentSpec in_spec);

/* TWidgetContent */

struct iTWidgetContent_ {
	iTMultiContent fBase;
	slim_opaque fStorage;
	slim_opaque fContentID;
	slim_int fFlag;
	slim_int fState;
	slim_int fReaders;
	TWidget fWidget;
	TWidgetConfigXMLInfo fConfigXMLInfo;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int fSigState;
	TWidgetSignatureCNInfo fSignatureCNInfo;
	TWidgetSignatureCNInfo fAuthorSignatureCNInfo;
	TWidgetSignatureCNInfo fDistributorSignatureCNInfo;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
#ifdef SLIM_CONFIG_USE_BONDI
	slim_int fNetworkAccesses;
	slim_handle fNetworkAccessList;  /* TString */
	slim_handle fAsciiNetworkAccessList;  /* TString. Converted to ASCII characters using algorithm of RFC3490 */
#endif /* SLIM_CONFIG_USE_BONDI */
	TWidgetPref fPref;

	/* temporal variables */
	slim_opaque fFileHandle;
	slim_vhandle fFileBuf;
	slim_int fFileBufLen;
	slim_int fStartFileTypeID;
	slim_opaque fData;	/* TWidgetConfigXMLParser or TWidgetPrefCookie */
};
typedef struct iTWidgetContent_ iTWidgetContent;

enum {
	SLIM_WIDGET_CONTENT_FLAG_SUSPEND = 0x00000001,
	SLIM_WIDGET_CONTENT_FLAG_tail
};

enum {
	SLIM_WIDGET_CONTENT_STATE_LOAD_CONTENT = 0,
	SLIM_WIDGET_CONTENT_STATE_OPEN_CONFIG_XML,
	SLIM_WIDGET_CONTENT_STATE_LOAD_CONFIG_XML,
	SLIM_WIDGET_CONTENT_STATE_PARSE_CONFIG_XML,
	SLIM_WIDGET_CONTENT_STATE_CLOSE_CONFIG_XML,
	SLIM_WIDGET_CONTENT_STATE_OPEN_PREF_FILE,
	SLIM_WIDGET_CONTENT_STATE_LOAD_PREF_FILE,
	SLIM_WIDGET_CONTENT_STATE_CLOSE_PREF_FILE,
	SLIM_WIDGET_CONTENT_STATE_LOAD_STARTFILE,
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	SLIM_WIDGET_CONTENT_STATE_SIGNATURE_XML,
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	SLIM_WIDGET_CONTENT_STATE_AVAILABLE,
	SLIM_WIDGET_CONTENT_STATES
};

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
enum {
	SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_SIGNATURE_XML = 0,
	SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_SIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_SIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_SIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_DISTRIBUTORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_DISTRIBUTORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_DISTRIBUTORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_DISTRIBUTORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_OPEN_AUTHORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_LOAD_AUTHORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_PARSE_AUTHORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATE_CLOSE_AUTHORSIGNATURE_XML,
	SLIM_WIDGET_CONTENT_SIGSTATES
};
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */


#define TWidgetContent_Lock(self)		((iTWidgetContent *)TMultiContent_Lock((self)))
#define TWidgetContent_Unlock(self)		(TMultiContent_Unlock((self)))
#define TWidgetContent_Locate(self)		((iTWidgetContent *)TMultiContent_Locate((self)))
#define TWidgetContent_Unlocate(self)	(TMultiContent_Unlocate((self)))
#define TWidgetContent_Copy(self)		((TWidgetContent)TMultiContent_Copy((TMultiContent)(self)))
#define TWidgetContent_Close(self)		(TMultiContent_Close((TMultiContent)(self)))

#define TWidgetContent_PeekHandle(self, name)							\
	(slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTWidgetContent, name)))
#define TWidgetContent_Widget(self)		((TWidget)TWidgetContent_PeekHandle(self, fWidget))
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#define TWidgetContent_SecurityExecution(self)	(TWidgetContent_Widget(self)!=slim_nil?TWidget_SecurityExecution(TWidgetContent_Widget(self)):slim_nil)
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#define iTWidgetContent_Class(iself)	((TWidgetContentClass *)(iself)->fBase.fClass)

/**
 * Setter of TWidgetContent::fWidget
 *
 * @param  self			TWidgetContent instance
 * @param  in_widget	TWidget instance
 */
void TWidgetContent_SetWidget(TWidgetContent self, TWidget in_widget);

/**
 * Clone TWidgetConfigXMLInfo
 */
slim_bool TWidgetContent_CloneConfigXMLInfo(TWidgetContent self, TWidgetConfigXMLInfo *out_info);

/**
 */
slim_bool TWidgetContent_ConfigXMLIsNetworkAccessAllowed(TWidgetContent self);

/**
 */
slim_int TWidgetContent_GetPref(TWidgetContent self, slim_char *in_key, slim_int in_key_len,
	slim_char **out_value, slim_int *out_value_len);

/**
 */
slim_int TWidgetContent_SetPref(TWidgetContent self, slim_char *in_key, slim_int in_key_len,
	slim_char *in_value, slim_int in_value_len);

/**
 */
slim_int TWidgetContent_RemovePref(TWidgetContent self, slim_char *in_key, slim_int in_key_len);

/**
 */
slim_int TWidgetContent_SavePref(TWidgetContent self);

void TWidgetContent_Suspend(TWidgetContent self);
void TWidgetContent_Resume(TWidgetContent self);

/* TWidgetContentChannel */

/**
 * Initialize TWidgetContentChannelClass
 */
void WidgetContentChannel_Initialize(TWidgetContentChannelClass *in_class,
	TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class);

/**
 * Finalize TWidgetContentChannelClass
 */
void WidgetContentChannel_Finalize(TWidgetContentChannelClass *in_class);

/* TWidgetContentChannel */

struct iTWidgetContentChannel_ {
	iTMultiContentChannel fBase;
	slim_bool fHasEntryHandle;
	slim_opaque fContentEntryHandle;
};
typedef struct iTWidgetContentChannel_ iTWidgetContentChannel;
typedef struct iTWidgetContentChannel_ **TWidgetContentChannel;

/* TWidgetClass */

slim_bool Widget_IsWidgetURL(TURLString in_url);

enum {
	SLIM_WIDGET_STATE_DOCK,
	SLIM_WIDGET_STATE_RESTORE,
	SLIM_WIDGET_STATE_MAXIMIZE,
	SLIM_WIDGET_STATES
};

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
enum {
	SLIM_WIDGET_SPECAILNETWORKACCESS_UNINSPECTED,
	SLIM_WIDGET_SPECAILNETWORKACCESS_ALLOW,
	SLIM_WIDGET_SPECAILNETWORKACCESS_DISALLOW,
	SLIM_WIDGET_SPECAILNETWORKACCESSES,
};
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

/* TWidget */

struct iTWidget_ {
	TWidgetClass *fClass;
	slim_opaque fInstanceID;
	TURLString fBaseURI;
	slim_opaque fWidgetHandle;
	TWidgetContent fWidgetContent;
	slim_int fState; /* SLIM_WIDGET_STATE_XXX */
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_opaque fSecurityExecution;
	slim_int fSpecialNetworkAccess; /* allows network access to any host for NFW2X. use SLIM_WIDGET_SPECAILNETWORKACCESS_XXX */
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct iTWidget_ iTWidget;

#define TWidget_PeekInt(self, name)		(slim_handle_peek_int((slim_int)(self), SLIM_OFFSETOF(iTWidget, name)))
#define TWidget_PeekPtr(self, name)		(slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTWidget, name)))
#define TWidget_PeekHandle(self, name)	(slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTWidget, name)))
#define TWidget_PeekOpaque(self, name)	(slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTWidget, name)))

#define TWidget_Class(self)			((TWidgetClass *)TWidget_PeekPtr((self), fClass))
#define TWidget_InstanceID(self)	((slim_opaque)TWidget_PeekOpaque((self), fInstanceID))
#define TWidget_BaseURI(self)		((TURLString)TWidget_PeekHandle((self), fBaseURI))
#define TWidget_WidgetContent(self)	((TWidgetContent)TWidget_PeekHandle((self), fWidgetContent))
#define TWidget_WidgetHandle(self)	(TWidget_PeekOpaque((self), fWidgetHandle))
#define TWidget_State(self)	((slim_handle)TWidget_PeekInt((self), fState))

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
#define TWidget_SpecialNetworkAccess(self)	(TWidget_PeekInt((self), fSpecialNetworkAccess))
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

slim_int TWidget_CheckSchemePermission(TWidget self);

/**
 * Utility of detecting URL for Widget.
 *
 * @param  self   TWidget instance
 * @param  in_url Target URL
 */
slim_bool TWidget_IsWidgetURL(TWidget self, TURLString in_url);

/**
 * Gets a content id
 */
slim_opaque TWidgetContent_ContentID(TWidgetContent self);

/**
 */
slim_bool TWidget_GetPref(TWidget self, slim_char *in_key, slim_int in_key_len,
	slim_char **out_value, slim_int *out_value_len);

/**
 */
slim_bool TWidget_SetPref(TWidget self, slim_char *in_key, slim_int in_key_len, slim_char *in_value,
	slim_int in_value_len);

/**
 */
slim_bool TWidget_RemovePref(TWidget self, slim_char *in_key, slim_int in_key_len);

/**
 */
slim_int TWidget_SavePref(TWidget self);

/**
 */
slim_int Widget_StartPrefReadWrite(TWidgetClass *self);

/**
 */
void Widget_EndPrefReadWrite(TWidgetClass *self);

/**
 */
void TWidget_SetState(TWidget self, slim_int in_state);

/**
 */
void TWidget_SetSuspend(TWidget self, slim_bool in_set);

/**
 */
slim_bool TWidgetContent_IsPrefChanged(TWidgetContent self);

/**
 */
slim_int TWidgetContent_PrefSize(TWidgetContent self);

/**
 */
slim_int
TWidgetContent_SerializePref(TWidgetContent self, slim_byte *out_buf, slim_int in_len,
	slim_int *out_len);

/* TBRLocalParam_Widget */

#define SLIM_WIDGET_DEFAULT_DISPLAY_DONE_TIMEOUT 5000

enum {
	SLIM_BRLCPRM_WIDGET = SLIM_BRLCPRM_USER_start + 38202	/** @todo */
};

struct TBRLocalParam_Widget_ {
	TBRLocalParam fBase;
	TWidgetClass *fWidgetClass;
	TBrowser_NotifyDisplayDoneProc fNotifyDisplayDoneProc;
	slim_int fNotifyDisplayDoneTimeout;
	TBrowser_WidgetChangeDisplayStateProc fChangeDisplayStateProc;
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	TBrowser_WidgetLogNotifyInfoCallback fNotifyLogInfoCallback;
	slim_opaque fNotifyLogInfoCallbackAux;
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	TWidgetUpdateChecker *fUpdateChecker;
	TBrowser_NotifyWidgetContentUpdateCheckStateProc fNotifyWidgetContentUpdateCheckStateProc;
	TBrowser_NotifyWidgetPlayerUpdateCheckStateProc fNotifyWidgetPlayerUpdateCheckStateProc;
#endif
};
typedef struct TBRLocalParam_Widget_ TBRLocalParam_Widget;

/* TBRLocalParam_WidgetWindow */

enum {
	SLIM_WIDGET_WINDOW_UNLOADSTATE_NONE = 0, /* occurred by TBrowser_WindowDeleteWithEvent and etc. */
	SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVE,   /* occurred by TBrowser_WindowUnloadWidget */
	SLIM_WIDGET_WINDOW_UNLOADSTATE_REMOVED,  /* onremove event was occurred when TBrowser_WindowUnloadWidget*/
	SLIM_WIDGET_WINDOW_UNLOADSTATES
};

struct TBRLocalParam_WidgetWindow_ {
	TBRLocalParam fBase;
	TWidget fWidget;
	slim_int fFlag; /* SLIM_WIDGET_FLAG_XXX */
	slim_int fUnloadState;
	slim_int fBaseTick;
	slim_int fDisplayDoneTimeLimit;
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	slim_bool fOnLoadLogRegistered;
	slim_int fKeepAliveLogTick;
#endif
};
typedef struct TBRLocalParam_WidgetWindow_ TBRLocalParam_WidgetWindow;

/* Browser Extensions */

enum {
	SLIM_WIDGET_INVOKE_FLAG_NONE,
	SLIM_WIDGET_INVOKE_FLAG_NORMAL,
	SLIM_WIDGET_INVOKE_FLAG_MAXIMIZED,
	SLIM_WIDGET_INVOKE_FLAG_DOCKED
};

#define SLIM_WIDGET_BRCOMMAND_OFFSET 50
enum {
	SLIM_BRCOMMAND_WIDGET_NOTIFY_DISPLAY_DONE = SLIM_BRCOMMAND_NF + SLIM_WIDGET_BRCOMMAND_OFFSET,
	SLIM_BRCOMMAND_WIDGET_CHANGE_DISPLAY_STATE,
#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
	SLIM_BRCOMMAND_NOTIFY_WIDGETCONTENT_UPDATECHECK_STATE,
	SLIM_BRCOMMAND_NOTIFY_WIDGETPLAYER_UPDATECHECK_STATE,
#endif
#ifdef SLIM_CONFIG_USE_WIDGET_LOG
	SLIM_BRCOMMAND_WIDGET_APPLOG_NOTIFY_INFO,
#endif
	SLIM_BRCOMMAND_WIDGET_tail
};

struct TBrowserCommand_WidgetNotifyDisplayDone_ {
	TBrowserWindow *fWindow;
};
typedef struct TBrowserCommand_WidgetNotifyDisplayDone_ TBrowserCommand_WidgetNotifyDisplayDone;

struct TBrowserCommand_WidgetChangeDisplayState_ {
    TBrowserWindow *fWindow;
    slim_int fDispState;
};
typedef struct TBrowserCommand_WidgetChangeDisplayState_ TBrowserCommand_WidgetChangeDisplayState;

slim_bool TBrowser_PostWidgetChangeDisplayState(TBrowser *self, TBrowserWindow *in_window, slim_int in_disp_state);

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
struct TBrowserCommand_WidgetContentUpdateCheckState_ {
	slim_int fState;
};
typedef struct TBrowserCommand_WidgetContentUpdateCheckState_ TBrowserCommand_WidgetContentUpdateCheckState;

slim_bool TBrowser_PostWidgetContentUpdateCheckState(TBrowser *self, slim_int in_state);

struct TBrowserCommand_WidgetPlayerUpdateCheckState_ {
	slim_int fState;
};
typedef struct TBrowserCommand_WidgetPlayerUpdateCheckState_ TBrowserCommand_WidgetPlayerUpdateCheckState;

slim_bool TBrowser_PostWidgetPlayerUpdateCheckState(TBrowser *self, slim_int in_state);
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */

slim_bool TBrowser_WidgetCheckScheme(TBrowser *self, TBrowserWindow *in_window, TURLString in_url);

/**
 * Invokes an event handler (JavaScript Function object) specified by in_s
 */
slim_int TBrowser_WidgetInvokeFunctionX(TBrowser *self, TBrowserWindow *in_window, slim_char *in_s,
	slim_int in_len, PageDepot_NotifyTimerDoneProc in_timer_done_proc,slim_int in_flag);

TBrowserPane *WidgetJS_BrowserPane(TJSThread in_thread);
TBrowser *WidgetJS_Browser(TJSThread in_thread);
TBrowserWindow *WidgetJS_BrowserWindow(TJSThread in_thread);
TWidget WidgetJS_Widget(TJSThread in_thread);
TWidgetClass *WidgetJS_WidgetClass(TJSThread in_thread);
TWidgetClass *TBrowser_WidgetClass(TBrowser *self);
TJSContext TBrowserPane_JSContext(TBrowserPane *in_pane);
TWidgetClass *WidgetJS_WidgetClass(TJSThread in_thread);
TJSObject WidgetJS_GetObjectSS(TJSThread in_thread, slim_char *in_path, slim_int in_len);

/**
 * Checking whether the URL is accessible from Widget.
 *
 * @param  self       TBrowser instance
 * @param  in_window  TBrowserWindow instance
 * @param  in_url     Target URL
 *
 * Accessible URL is written in config.xml. (XPath: /widget/security/access)
 */
slim_bool TBrowser_WidgetAccessibleURL(TBrowser *self, TBrowserWindow *in_window, TURLString in_url);

/**
 * Checking whether the URL is accessible from XMLHttpRequest in Widget Content.
 *
 * @param  self              TScriptEngine instance
 * @param  in_target_url     Target URL
 *
 * Accessible URL is written in config.xml. (XPath: /widget/security/access)
 */
slim_bool TScriptEngine_CheckWidgetXHRPolicy(TScriptEngine self, TURLString in_target_url);

/**
 * Checking whether the URL is accessible from JavaScript excluding XMLHttpRequest in Widget Content.
 *
 * @param  self              TScriptEngine instance
 * @param  in_target_url     Target URL
 *
 * Accessible URL is written in config.xml. (XPath: /widget/security/access)
 */
slim_bool TScriptEngine_CheckWidgetPolicy(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type);

/**
 * Gets TWidget instance from TBrowserWindow instance
 */
TWidget TBrowserWindow_Widget(TBrowserWindow *self);

/**
 */
slim_int TBrowserWindow_WidgetProtectionDomainID(TBrowserWindow *self);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
slim_opaque TWidget_SecurityExecution(TWidget self);
slim_int TWidget_CheckSecurityPolicyByNetaccess(TWidget in_widget, TURLString in_url, slim_int in_method,
											 slim_char *in_conn, slim_int *out_policy);
slim_int TWidget_RootCN(TWidget self, TString *out_root_cn, slim_int in_sig_type, slim_bool *out_trusted);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

slim_int TWidget_CheckSecurityPolicyByProperty(TWidget in_widget, TURLString in_feature, TJSCustomManager *in_jscustom_manager,
										  slim_pix in_property_pix, TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy);

SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGET_H_PRIVAE */
