/*
	loom_dom.h
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_LOOM_DOM_H
#define SLIM_LOOM_DOM_H

#ifdef SLIM_CONFIG_LOOM
#ifndef SLIM_LIBINET_H
#include <slim/libinet.h>
#endif

#ifndef SLIM_LIBWWW_H
#include <slim/www/wwwbase.h>
#include <slim/www/aws.h>
#include <slim/www/outline.h>
#include <slim/www/style.h>
#include <slim/www/css.h>
#include <slim/www/nsplugin.h>
#endif

#include <slim/www/htmltk.h>

#include <jsb/jsbinding.h>

#ifdef SLIM_CONFIG_DOM
#ifdef SLIM_CONFIG_DEBUG
#define SLIM_CONFIG_DOM_DEBUG
#endif
#endif

#include <slim/libjs.h>

#ifdef SLIM_CONFIG_DOM

#define TScriptEngineContext TJSContext
#define TScriptEngine TJSThread
#define TScriptEngineClass TJSClass
#define TDOMObjClass TJSObjectClass
#define TDOMObj TJSObject
#define iTDOMObj iTJSObject
typedef jsFState TDOMArgs;
struct TDOMArgsContainer_ {
	TLinearArray fBase;
};
typedef struct TDOMArgsContainer_ TDOMArgsContainer;
typedef jsFValue TDOMValue;
#define TDOMEnumCookie TJSEnumCookie
#define TDOMString TJSString
#define TDOMStringFormatCookie TJSStringFormatCookie
#define TDOMCanPutInfo TJSCanPutInfo

SLIM_BEGIN_C_LINKAGE

/* declare */
typedef struct TDOMBindClass_ TDOMBindClass;
typedef struct TDOMBind_ TDOMBind;

/*
 * DOMBind
 */

typedef struct TDOMAttrInfo_ TDOMAttrInfo;
struct TDOMAttrInfo_ {
    TToken fBase;	/* must be the first field */
    slim_int fType;
    slim_int fAttrIFType;
    slim_int fFlags[1];	/* variable length */
};

typedef struct TDOMIFInfo_ TDOMIFInfo;
struct TDOMIFInfo_ {
    slim_int fNodeType;
	slim_int fBaseIFType;
    slim_int fChildren[1];	/* variable length */
};

#define SLIM_DOM_TIMER_TYPE_ONESHOT		0x01
#define SLIM_DOM_TIMER_TYPE_PERIODIC	0x02
#define SLIM_DOM_TIMER_TYPE_FUNC		0x04
#define SLIM_DOM_TIMER_TYPE_EXPR		0x08
#define SLIM_DOM_TIMER_REMOVE			0x10
#define SLIM_DOM_TIMER_DONE				0x20

enum {
	SLIM_DOM_TIMER_STATE_WAITING = 0,
	SLIM_DOM_TIMER_STATE_RUNNING,
	SLIM_DOM_TIMER_STATES
};

struct TDOMBindTimerEntry_ {
	TDOMBind *fBind;
	TScriptEngineContext fContext;
	slim_pix fPageThread;
	slim_int fRemainTick;
	slim_short fFlag;
	slim_short fState;
	slim_int fInterval;
	slim_int fID;
	union {
		TDOMArgsContainer fArgs;
		TDOMString fExpr;
	} fArgsExpr;
};
typedef struct TDOMBindTimerEntry_ TDOMBindTimerEntry;

/* progress entry */

typedef struct TDOMBindProgressEntry_ TDOMBindProgressEntry;
typedef slim_int (*TDOMBindProgressEntry_ProgressProc)(TDOMBind *in_bind, slim_pix in_entry_pix, TDOMBindProgressEntry *in_entry, slim_int in_limit_time, slim_int *out_sleep);
typedef void (*TDOMBindProgressEntry_FinalizeProc)(TDOMBind *in_bind, slim_pix in_entry_pix, TDOMBindProgressEntry *in_entry, slim_int in_err);

struct TDOMBindProgressEntry_ {
	TDOMBindProgressEntry_ProgressProc fProgressProc;
	TDOMBindProgressEntry_FinalizeProc fFinalizeProc;
	slim_int fProgressSleepTime;
};

typedef struct TDOMMethodInfo_ TDOMMethodInfo;
struct TDOMMethodInfo_ {
    TToken fBase;	/* must be the first field */
    slim_int fArgs;
    slim_int fFlags[1];	/* variable length */
};

typedef struct TDOMModuleEntry_ TDOMModuleEntry;

#define TDOMMethodProcInfo TJSCCodeInfo
#define TDOMMethodProc js_ccode
#define TDOMNewPrototypeProc js_proc_new_proto
#define TDOMMethodPreCheckProc slim_jsccode_precheck_proc
typedef slim_bool (*TDOMAttrProc)(TScriptEngine in_engine, TDOMBind *in_bind, TDOMObj in_obj, slim_int in_objiftype, TDOMAttrInfo *in_info, TDOMValue *out_val, slim_bool in_get);
typedef TDOMMethodInfo *(*TDOMMethodFindProc)(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMMethodProcInfo **out_proc_info, sii_uc_split_ss *out_name);
typedef TDOMAttrInfo *(*TDOMAttrFindProc)(TDOMModuleEntry *in_entry, sii_wchar *in_s, slim_int in_len, TDOMAttrProc *out_proc, jsFOwnPropertyRef_vtbl **out_vtbl, sii_uc_split_ss *out_name);
typedef slim_bool (*TDOMCheckIFProc)(slim_int *in_flags, slim_int in_iftype);
typedef slim_bool (*TDOMHasInterfaceObjectProc)(slim_int in_iftype);
typedef	slim_int (*TDOMSpecialProc)(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_value);
typedef slim_char *(*TDOMObjCustomNameProc)(TDOMBind *in_bind, TDOMObj in_obj);
typedef slim_char *(*TDOMObjCustomTypeofProc)(TDOMBind *in_bind, TDOMObj in_obj, slim_int *out_len);
typedef slim_bool (*TDOMCheckPolicyProc)(TScriptEngine self, TDOMObj in_obj, TToken *in_info, slim_int in_type);
typedef slim_bool (*TDOMCheckPolicyUSProc)(TScriptEngine self, TURLString in_target_url, slim_bool in_target_override);
typedef slim_bool (*TDOMCheckXHRPolicyProc)(TScriptEngine self, TURLString in_target_url);
#define TDOMBind_IsDomainManualOverride(self)		((self)->fBindFlag & SLIM_DOM_BIND_FLAG_DOMAIN_MANUAL_OVERRIDE)
#ifdef SLIM_CONFIG_DOM_DEBUG
typedef void (*TDOMDebugPrintfProc)(char *in_format, ...);
typedef void (*TDOMDebugNotifyProc)(TDOMBind *in_bind, slim_int in_op, slim_opaque in_arg1, slim_opaque in_arg2);
#endif

struct TDOMModuleEntry_ {
	TDOMMethodFindProc fMethodFind;
	TDOMMethodPreCheckProc fPreCheck;
	TDOMAttrFindProc fAttrFind;
	TDOMCheckIFProc fCheckIF;
	TDOMHasInterfaceObjectProc fHasInterfaceObject;
	TDOMIFInfo *fInfo;
	slim_int fItemSize;
	slim_char **fIFNameTable;
	TDOMMethodProcInfo *fMethodProcTable;
	TDOMAttrProc *fAttrProcTable;
    jsFCellObject_vtbl *fIFClassTable;
};

enum {
	SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION = 20000,
		SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONCOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONMANAGER,
		SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONPRIVATEDATA,
		SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT,
		SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENTARRAY,
		SLIM_OBJCLASS_DOM_EXT_OIPF_AVCONTROL,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CAPABILITIES,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELCONFIG,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELLIST,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATIONPLUGIN,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DISCINFO,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADCOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADMANAGER,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADTRIGGER,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFOCOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFORMATION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_KEYEVENT,
		SLIM_OBJCLASS_DOM_EXT_OIPF_KEYSET,
		SLIM_OBJCLASS_DOM_EXT_OIPF_OBJECTFACTORY,	
		SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALCONTROLMANAGER,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATING,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGCOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEME,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEMECOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMME,
		SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMMECOLLECTION,
		SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST,
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
		SLIM_OBJCLASS_DOM_EXT_OIPF_SEARCHMANAGER,
		SLIM_OBJCLASS_DOM_EXT_OIPF_METADATASEARCH,
		SLIM_OBJCLASS_DOM_EXT_OIPF_QUERY,
		SLIM_OBJCLASS_DOM_EXT_OIPF_SEARCHRESULTS,
#endif
		SLIM_OBJCLASS_DOM_EXT_enums
};

#define SLIM_CONFIG_DOM_EXT_CLASS_COUNT (SLIM_OBJCLASS_DOM_EXT_enums-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION) /* Total number of DOM Extension classes */

/* add another name of supported plugins */
#define SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT_NAME SLIM_T("application/oipfDrmAgent")










#if defined SLIM_CONFIG_USE_TYPEDARRAYS && defined SLIM_CONFIG_USE_HBBTV
#define SLIM_CONFIG_DOM_MAX_MODULES 5
#elif defined SLIM_CONFIG_USE_TYPEDARRAYS || defined SLIM_CONFIG_USE_HBBTV
#define SLIM_CONFIG_DOM_MAX_MODULES 4
#else 
#define SLIM_CONFIG_DOM_MAX_MODULES 3
#endif

struct TDOMModules_ {
	slim_int fModules;
	TDOMModuleEntry fEntry[SLIM_CONFIG_DOM_MAX_MODULES];
};
typedef struct TDOMModules_ TDOMModules;

enum {
	SLIM_DOM0_NAVIGATOR_USER_AGENT = 0,
	SLIM_DOM0_NAVIGATOR_APP_CODE_NAME,
	SLIM_DOM0_NAVIGATOR_APP_NAME,
	SLIM_DOM0_NAVIGATOR_APP_VERSION,
	SLIM_DOM0_NAVIGATOR_APP_MINOR_VERSION,
	SLIM_DOM0_NAVIGATOR_OS_CPU,
	SLIM_DOM0_NAVIGATOR_CPU_CLASS,
	SLIM_DOM0_NAVIGATOR_PLATFORM,
	SLIM_DOM0_NAVIGATOR_LANGUAGE,
	SLIM_DOM0_NAVIGATOR_BROWSER_LANGUAGE,
	SLIM_DOM0_NAVIGATOR_SYSTEM_LANGUAGE,
	SLIM_DOM0_NAVIGATOR_USER_LANGUAGE,
	SLIM_DOM0_NAVIGATOR_VENDOR,
	SLIM_DOM0_NAVIGATOR_VENDOR_SUB,
	SLIM_DOM0_NAVIGATOR_PRODUCT,
	SLIM_DOM0_NAVIGATOR_PRODUCT_SUB,

	SLIM_DOM0_NAVIGATOR_enums
};

enum {
	SLIM_OBJCLASS_DOM_OBJECT = SLIM_OBJCLASS_JS_enums,
	SLIM_OBJCLASS_DOM_REDIRECT,
	SLIM_OBJCLASS_DOM_CLASS,
	SLIM_OBJCLASS_DOM_PROTO,
	SLIM_OBJCLASS_DOM_DORMANT,
	SLIM_OBJCLASS_DOM_EVENT,
	SLIM_OBJCLASS_DOM_XMLHTTPREQ,
	SLIM_OBJCLASS_DOM_NDCOBJECT,
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
	SLIM_OBJCLASS_DOM_TYPEDARRAY,
#endif
	SLIM_OBJCLASS_DOM_enums
};

/* TDOMBindClass::fFlag */
#define SLIM_DOMBIND_IECOMPATIBLE				0x01		/* enable IE compatible DOM */
#define SLIM_DOMBIND_NOENTERCONTROL_WHEN_FOCUS	0x02
#define SLIM_DOMBIND_COOKIE_ENABLED				0x04
#define SLIM_DOMBIND_OFFLINE					0x08
#define SLIM_DOMBIND_DISABLE_XMLHTTPREQUEST		0x10

#define SLIM_DOMBIND_EVENTOBJ_METHODS	3
#define SLIM_DOMBIND_MOUSEEVENT_METHODS 1
#define SLIM_DOMBIND_KEYEVENT_METHODS 1
#ifdef SLIM_CONFIG_USE_XDM
#define SLIM_DOMBIND_MESSAGEEVENT_METHODS 1
#endif /* SLIM_CONFIG_USE_XDM */
#define SLIM_DOMBIND_XMLHTTPREQ_METHODS 6
#define SLIM_DOMBIND_STORAGEEVENTOBJ_METHODS	1

#define SLIM_DOM_BIND_WINDOW_FLAG_INVALID 0x00000001
#define SLIM_DOM_BIND_WINDOW_FLAG_DELETED 0x00000002
#define SLIM_DOM_BIND_WINDOW_FLAG_SECONDARY 0x00000004

typedef struct TDOMBindWindow_ TDOMBindWindow;
typedef void (*TDOMBindWindow_FinalizeProc)(TDOMBindWindow *in_window);

struct TDOMBindWindow_ {
	TBrowserPane *fPane;
	TNetDoc *fNetDoc;
	TDOMBind *fBind;
	slim_int fWindowFlag;
	slim_int fUseCount;
	TDOMBindWindow_FinalizeProc fFinalizeProc;
};

/* DOM - Crypto library Interface */
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
typedef struct TDOMBindCryptoInterface_ TDOMBindCryptoInterface;

/* Arguments structure of each method */
typedef struct TDOMBindCryptoRandomInfo_ TDOMBindCryptoRandomInfo;
typedef struct TDOMBindCryptoSignTextInfo_ TDOMBindCryptoSignTextInfo;
typedef struct TDOMBindCryptoKeyGenInfo_ TDOMBindCryptoKeyGenInfo;
typedef struct TDOMBindCryptoGenEnrollReqInfo_ TDOMBindCrypoGenEnrollReqInfo;

/* new/delete */
typedef slim_int (*DOMBindCrypto_NotifyNewProc)(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata);
typedef void (*DOMBindCrypto_NotifyDeleteProc)(slim_opaque in_userdata);

/* random */
typedef slim_int (*DOMBindCrypto_NotifyStartRandomProc)(slim_opaque in_userdata, TDOMBindCryptoRandomInfo *in_info);
typedef slim_int (*DOMBindCrypto_RandomProc)(slim_opaque in_userdata, slim_char **out_random, slim_int *out_random_len);
typedef void (*DOMBindCrypto_NotifyEndRandomProc)(slim_opaque in_userdata);
/* signText */
typedef slim_int (*DOMBindCrypto_NotifyStartSignTextProc)(slim_opaque in_userdata, TDOMBindCryptoSignTextInfo *in_info);
typedef slim_int (*DOMBindCrypto_SignTextProc)(slim_opaque in_userdata, slim_char **out_signed_text, slim_int *out_signedtext_len);
typedef void (*DOMBindCrypto_NotifyEndSignTextProc)(slim_opaque in_userdata);
/* keyGen */
typedef slim_int (*DOMBindCrypto_NotifyStartKeyGenProc)(slim_opaque in_userdata, TDOMBindCryptoKeyGenInfo *in_info);
typedef slim_int (*DOMBindCrypto_KeyGenProc)(slim_opaque in_userdata, slim_char **out_public_hash, slim_int *out_publichash_len);
typedef void (*DOMBindCrypto_NotifyEndKeyGenProc)(slim_opaque in_userdata);
/* genEnrollReq */
typedef slim_int (*DOMBindCrypto_NotifyStartGenEnrollReqProc)(slim_opaque in_userdata, TDOMBindCrypoGenEnrollReqInfo *in_info);
typedef slim_int (*DOMBindCrypto_GenEnrollReqProc)(slim_opaque in_userdata, slim_char **out_enroll_req, slim_int *out_enrollreq_len);
typedef void (*DOMBindCrypto_NotifyEndGenEnrollReqProc)(slim_opaque in_userdata);

struct TDOMBindCryptoInterface_ {
	/* must be implemented. */
	DOMBindCrypto_NotifyNewProc fNotifyNewProc;
	DOMBindCrypto_NotifyDeleteProc fNotifyDeleteProc;
	/* must be implemented, if you support random method. */
	DOMBindCrypto_NotifyStartRandomProc fNotifyStartRandomProc;
	DOMBindCrypto_RandomProc fRandomProc;	
	DOMBindCrypto_NotifyEndRandomProc fNotifyEndRandomProc;
	/* must be implemented, if you support signText method. */
	DOMBindCrypto_NotifyStartSignTextProc fNotifyStartSignTextProc;
	DOMBindCrypto_SignTextProc fSignTextProc;
	DOMBindCrypto_NotifyEndSignTextProc fNotifyEndSignTextProc;
	/* must be implemented, if you support keyGen method. */
	DOMBindCrypto_NotifyStartKeyGenProc fNotifyStartKeyGenProc;
	DOMBindCrypto_KeyGenProc fKeyGenProc;
	DOMBindCrypto_NotifyEndKeyGenProc fNotifyEndKeyGenProc;
	/* must be implemented, if you support genEnrollmentRequest method. */	
	DOMBindCrypto_NotifyStartGenEnrollReqProc fNotifyStartGenEnrollReqProc;
	DOMBindCrypto_GenEnrollReqProc fGenEnrollReqProc;
	DOMBindCrypto_NotifyEndKeyGenProc fNotifyEndGenEnrollReqProc;
};

#define SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_RANDOM			0x00000001
#define SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_SIGNTEXT		0x00000002
#define SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_KEYGEN			0x00000004
#define SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_GENENROLLREQ	0x00000008

#define SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_ALL			(SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_RANDOM| \
														SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_SIGNTEXT| \
														SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_KEYGEN| \
														SLIM_DOM_BIND_CRYPTO_FLAG_METHOD_GENENROLLREQ)

/* Arguments of each method */

enum {
	SLIM_DOM_BIND_CRYPTO_UNSPECIFIED = -1,
	SLIM_DOM_BIND_CRYPTO_KEYTYPE_RSA,
	SLIM_DOM_BIND_CRYPTO_KEYTYPE_ECC,
	SLIM_DOM_BIND_CRYPTO_KEYUSAGE_AUTHKEY,
	SLIM_DOM_BIND_CRYPTO_KEYUSAGE_NONREPKEY,
	SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_NONE,
	SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_USERKEYHASH,
	SLIM_DOM_BIND_CRYPTO_KEYIDTYPE_KEYLABEL,
};

/* Options */
#define SLIM_DOM_BIND_CRYPTO_OPTION_ASK					0x00000001
#define SLIM_DOM_BIND_CRYPTO_OPTION_AUTO				0x00000002
#define SLIM_DOM_BIND_CRYPTO_OPTION_NOCERT				0x00000010

#define SLIM_DOM_BIND_CRYPTO_CA_OPTION(options)			(options & 0x0000000f)
#define SLIM_DOM_BIND_CRYPTO_CERT_OPTION(options)		(options & 0x000000f0)

struct TDOMBindCryptoRandomInfo_ {
	slim_int fBytes;
};

struct TDOMBindCryptoSignTextInfo_ {
	slim_char *fText;
	slim_int fTextLength;
	slim_char *fCAList;
	slim_int fCAListLen;
	slim_int fCharset;
	slim_int fOptions;
};

struct TDOMBindCryptoKeyGenInfo_ {
	slim_char *fKeyLabel;
	slim_int fKeyLabelLength;
	slim_int fKeyType;
	slim_int fKeyLen;
	slim_int fKeyUsage;
	slim_char *fEncAttrs;
	slim_int fEncAttrsLength;
	slim_char *fAuthCode;
	slim_int fAuthCodeLength;
	slim_int fCharset;
};

struct TDOMBindCryptoGenEnrollReqInfo_ {
	slim_char *fNameInfo;
	slim_int fNameInfoLength;
	slim_int fKeyType;
	slim_int fKeyLen;
	slim_int fKeyUsage;
	slim_int fKeyIDType;
	slim_char *fKeyID;
	slim_int fKeyIDLength;
	slim_char *fAuthCode;
	slim_int fAuthCodeLength;
	slim_int fCharset;
};

#endif /*  SLIM_CONFIG_USE_DOM_CRYPTO */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
typedef struct TDOMBindExternalInterface_ TDOMBindExternalInterface;

/* new/delete */
typedef slim_int (*DOMBindExternal_NotifyNewProc)(TBrowser *in_browser, TBrowserPane *in_pane, slim_opaque *out_userdata);
typedef void (*DOMBindExternal_NotifyDeleteProc)(slim_opaque in_userdata);

/* addfavorite */
typedef void (*DOMBindExternal_AddFavoriteProc)(slim_opaque in_userdata, slim_char *in_url, slim_int in_url_len, slim_char *in_title, slim_int in_title_len, slim_int in_charset);

struct TDOMBindExternalInterface_ {
	/* must be implemented. */
	DOMBindExternal_NotifyNewProc fNotifyNewProc;
	DOMBindExternal_NotifyDeleteProc fNotifyDeleteProc;
	/* must be implemented, if you support addfavorite method. */
	DOMBindExternal_AddFavoriteProc fAddFavoriteProc;	
};

#endif /*  SLIM_CONFIG_USE_DOM_EXTERNAL */

struct TDOMBindClass_ {
	TBrowser *fBrowser;
	slim_int fFlag;
	TTree fClassTree;
	slim_pix fWindowList;

	/* modules */
	TDOMModules fModules;
	/* plugins */
	TNSPlugin *fPlugin;

	/* obj class */
	TDOMObjClass fDOMObjClass;
	TDOMObjClass fDOMNobindingClass;
	TDOMObjClass fDOMRedirectClass;
	TDOMObjClass fDOMRedirectMethodClass;
	TDOMObjClass fDOMClassClass;
	TDOMObjClass fDOMProtoClass;
	TDOMObjClass fDOMDormantClass;
	TDOMObjClass fDOMEventObjClass;

	/* method list */
	TJSDelayCCodeObject fDOMEventObj_MethodList[SLIM_DOMBIND_EVENTOBJ_METHODS + 1];
	TJSDelayCCodeObject fDOMMouseEventObj_MethodList[SLIM_DOMBIND_EVENTOBJ_METHODS + SLIM_DOMBIND_MOUSEEVENT_METHODS + 1];
	TJSDelayCCodeObject fDOMKeyEventObj_MethodList[SLIM_DOMBIND_EVENTOBJ_METHODS + SLIM_DOMBIND_KEYEVENT_METHODS + 1];
#ifdef SLIM_CONFIG_USE_XDM
	TJSDelayCCodeObject fDOMMessageEventObj_MethodList[SLIM_DOMBIND_EVENTOBJ_METHODS + SLIM_DOMBIND_MESSAGEEVENT_METHODS + 1];
#endif /* SLIM_CONFIG_USE_XDM */
	
	/* function */
	TDOMMethodProcInfo fDOMParserProcInfo;
	TDOMMethodProcInfo fXMLSerializerProcInfo;
	/* Typed arrays: */
	#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
/*ArrayBuffer*/
	TDOMObjClass fDOMArrayBufferClass;
	TDOMMethodProcInfo fArrayBufferProcInfo;
	/*ArrayBufferView*/
	TDOMObjClass fDOMArrayBufferViewClass;
	TDOMMethodProcInfo fArrayBufferViewProcInfo;
	/*Int8Array*/
	TDOMObjClass fDOMInt8ArrayClass;
	TDOMMethodProcInfo fInt8ArrayProcInfo;
	/*Uint8Array*/
	TDOMObjClass fDOMUint8ArrayClass;
	TDOMMethodProcInfo fUint8ArrayProcInfo;
	/*Int16Array*/
	TDOMObjClass fDOMInt16ArrayClass;
	TDOMMethodProcInfo fInt16ArrayProcInfo;
	/*Uint16Array*/
	TDOMObjClass fDOMUint16ArrayClass;
	TDOMMethodProcInfo fUint16ArrayProcInfo;
	/*Int32Array*/
	TDOMObjClass fDOMInt32ArrayClass;
	TDOMMethodProcInfo fInt32ArrayProcInfo;
	/*Uint32Array*/
	TDOMObjClass fDOMUint32ArrayClass;
	TDOMMethodProcInfo fUint32ArrayProcInfo;
	/*Float32Array*/
	TDOMObjClass fDOMFloat32ArrayClass;
	TDOMMethodProcInfo fFloat32ArrayProcInfo;
	/*Float64Array*/
	TDOMObjClass fDOMFloat64ArrayClass;
	TDOMMethodProcInfo fFloat64ArrayProcInfo;
	/*DataView*/
	TDOMObjClass fDOMDataViewClass;
	TDOMMethodProcInfo fDataViewProcInfo;
	/*TypedArrays.*/
#endif  /*SLIM_CONFIG_USE_TYPEDARRAYS*/

	/*Frames*/
	TDOMObjClass fDOMFramesClass;
	TDOMMethodProcInfo fFramesProcInfo;

	TDOMMethodProcInfo fNewImageProcInfo;
	TDOMMethodProcInfo fNewOptionProcInfo;
#ifdef SLIM_CONFIG_DOM_DEBUG
	TDOMMethodProcInfo fDebugPrintProcInfo;
#endif
	/* XMLHttpRequest */
	TDOMObjClass fDOMXMLHttpReqClass;
	TJSDelayCCodeObject fXMLHttpReqObj_MethodList[SLIM_DOMBIND_XMLHTTPREQ_METHODS + 1];
	TDOMMethodProcInfo fXMLHttpRequestProcInfo;
#ifdef SLIM_CONFIG_USE_NSPLUGIN
	/* plugin */
	TDOMObjClass fNDCObjClass;
	TDOMMethodProcInfo fNDCMethodProcInfo;
#endif

	TDOMObjClass fDOMExtClass[SLIM_CONFIG_DOM_EXT_CLASS_COUNT];
	TJSDelayCCodeObject* fDOMExtClassObj_MethodList[SLIM_CONFIG_DOM_EXT_CLASS_COUNT];
	TDOMMethodProcInfo fDOMExtClassProcInfo[SLIM_CONFIG_DOM_EXT_CLASS_COUNT];
	/* DOM timer */
	TSpecList fTimerList;
	slim_int fLastTick;
	slim_int fLastID;

	/* DOM0 config */
	TFixedString fUserAgent;	/* navigator.userAgent */
	TString fAppCodeName;		/* navigator.appCodeName */
	TString fAppName;			/* navigator.appName */
	TString fAppVersion;		/* navigator.appVersion */
	TString fAppMinorVersion;	/* navigator.appMinorVersion */
	TString fOSCPU;				/* navigator.oscpu */
	TString fCPUClass;			/* navigator.cpuClass */
	TString fPlatform;			/* navigator.platform */
	TString fLanguage;			/* navigator.language */
	TString fBrowserLanguage;	/* navigator.browserLanguage */
	TString fSystemLanguage;	/* navigator.systemLanguage */
	TString fUserLanguage;		/* navigator.userLanguage */
	TString fVendor;			/* navigator.vendor */
	TString fVendorSub;			/* navigator.vendorSub */
	TString fProduct;			/* navigator.product */
	TString fProductSub;		/* navigator.productSub */

	/* special case */
	TDOMSpecialProc fSpecialProc;

	/* callback */
	void (*fInitFinNotifyProc)(struct TDOMBind_ *self, slim_bool in_init, slim_opaque in_opaque);
	slim_opaque fInitFinNotifyAux;

	/* customize */
	TDOMObjCustomNameProc fObjNameProc;
	TDOMObjCustomTypeofProc fObjTypeofProc;
	
	/* policy check */
    TDOMCheckPolicyProc fCheckPolicyProc;
	TDOMCheckPolicyUSProc fCheckPolicyUSProc;
	TDOMCheckXHRPolicyProc fCheckXHRPolicyProc;

	slim_bool (*fCheckOnLineProc)(TScriptEngine in_engine, struct TDOMBind_  *in_bind, TDOMObj in_obj);
	slim_int (*fReadCookieProc)(TScriptEngine in_engine, struct TDOMBind_  *in_bind, TDOMObj in_obj, TString *out_cookie);
	slim_int (*fReadReferrerProc)(TScriptEngine in_engine, struct TDOMBind_  *in_bind, TDOMObj in_obj, TURLString in_url, TURLString *out_new_url, slim_opaque in_aux);
	slim_opaque fReadReferrerAux;

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TDOMBindCryptoInterface fCryptoIF;
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TDOMBindExternalInterface fExternalIF;
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */

#ifdef SLIM_CONFIG_DOM_DEBUG
	TDOMDebugPrintfProc fPrintfProc;	/* printf procedure		*/
	TDOMDebugNotifyProc fNotifyProc;	/* callback procedure 	*/
#endif

#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TJSDelayCCodeObject fDOMStorageEventObj_MethodList[SLIM_DOMBIND_EVENTOBJ_METHODS + SLIM_DOMBIND_STORAGEEVENTOBJ_METHODS+ 1];
#endif /*  SLIM_CONFIG_USE_WEBSTORAGE */

};

#ifdef SLIM_CONFIG_POINTER_MEMNODE
typedef TPtrVarBag TDOMVarBag;
#else
typedef TVarBag TDOMVarBag;
#endif

#define SLIM_DOM_BIND_HASH_FLAG_REACHED_LIMIT 0x0001

struct TDOMBindHashX_ {
	slim_pix *fTable; /* slim_pix is for TDOMBindEntry */
	TDOMVarBag *fItemColl;
	slim_short fBindHashFlag;
	slim_short fSizeIndex;
	slim_int fSize;
	slim_int fCurrendUsed;
#ifdef SLIM_CONFIG_DEBUG_HASH_DISTRIBUTION
	slim_int fFinds;
	slim_int fSkips;
	slim_int fDebugMaxItems;
	slim_short *fDistribution;
#endif
};
typedef struct TDOMBindHashX_ TDOMBindHashX;

struct TDOMBindHash_ {
	TDOMVarBag *fItemColl;
	TDOMBindHashX fHashMain;
	TDOMBindHashX fHashNotifiedReset;
	TDOMBindHashX fHashNotifiedChainUnchain;
};
typedef struct TDOMBindHash_ TDOMBindHash;

/* TDOMBind::fBindFlag */
#define SLIM_DOM_BIND_FLAG_ABOUT_BLANK 0x00000001
#define SLIM_DOM_BIND_FLAG_DOMAIN_MANUAL_OVERRIDE 0x00000002

struct TDOMBind_ {
	slim_int fBindFlag;
	TDOMVarBag fVarBag;
	TDOMBindClass *fClass;
	TScriptEngineClass *fScriptEngineClass;
	TScriptEngineContext fScriptEngineContext;
	TBrowserPane *fSelfPane;
	TPageDepotScriptEngine *fPageDepotScriptEngine;
	slim_pix fSelfWindowPix;
	TDOMString fEmptyDOMString;
	TURLString fSOPURL;		/* scheme + host + port. For same origin policy */
	TURLString fOriginalSOPURL;		/* url at initializaion */
	slim_pix fLocalParamRoot;
	slim_pix fProgressEntryList;
	slim_pix fLastProgressEntryPix;
	TDOMBindHash fBindHash;
	TDOMObj fXMLHttpReqProtoObj;
	slim_int fLastProgressTickCount;
#ifdef SLIM_CONFIG_DOM_DEBUG	
	TDOMObj fDebugPrint;
#endif	
};

enum {
	SLIM_DOM_BIND_TYPE_METHOD,
	SLIM_DOM_BIND_TYPE_REDIRECT,
	SLIM_DOM_BIND_TYPE_CLASS,
	SLIM_DOM_BIND_TYPE_PROTO,
	SLIM_DOM_BIND_TYPE_NODE,
	SLIM_DOM_BIND_TYPE_STYLE,
	SLIM_DOM_BIND_TYPE_ATTR_NODE,
	SLIM_DOM_BIND_TYPE_WINDOW_OBJECT,
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	SLIM_DOM_BIND_TYPE_CRYPTO_OBJECT,
#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
	SLIM_DOM_BIND_TYPE_TYPEDARRAYS_OBJECT,
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	SLIM_DOM_BIND_TYPE_WEBGL_OBJECT,
#endif
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	SLIM_DOM_BIND_TYPE_EXTERNAL_OBJECT,
#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */
	SLIM_DOM_BIND_TYPE_SIMPLE_OBJECT,
	SLIM_DOM_BIND_TYPE_COMPLEX_OBJECT,
	SLIM_DOM_BIND_TYPE_SIMPLE_LIST,
	SLIM_DOM_BIND_TYPE_TAGNAME_LIST,
	SLIM_DOM_BIND_TYPE_COMPLEX_LIST,
	SLIM_DOM_BIND_TYPE_INDEXED_OBJECT,
#ifdef SLIM_CONFIG_USE_CANVAS
	SLIM_DOM_BIND_TYPE_CANVAS_GRADIENT_OBJECT,
#endif /* SLIM_CONFIG_USE_CANVAS */
	SLIM_DOM_BIND_TYPE_NODEITERATOR_OBJECT,
	SLIM_DOM_BIND_TYPE_TREEWALKER_OBJECT,
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	SLIM_DOM_BIND_TYPE_GEOLOCATION_OBJECT,
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	SLIM_DOM_BIND_TYPE_SESSIONSTORAGE_OBJECT,
	SLIM_DOM_BIND_TYPE_LOCALSTORAGE_OBJECT,
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
	SLIM_DOM_BIND_TYPE_RANGE_OBJECT,
	SLIM_DOM_BIND_TYPE_HBBTV_OBJECT,
	SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_OBJECT,
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	SLIM_DOM_BIND_TYPE_HBBTV_PARAMETRIZED_OBJECT,
#endif
	SLIM_DOM_BIND_TYPE_HBBTV_LIST,
	SLIM_DOM_BIND_TYPE_HBBTV_UNIQUE_LIST,
	SLIM_DOM_BIND_TYPE_HBBTV_INDEXED_OBJECT,
	SLIM_DOM_BIND_TYPES
};

#define SLIM_DOM_BIND_FLAG_READONLY			0x0001
#define SLIM_DOM_BIND_FLAG_ATTRTOKEN		0x0002
#define SLIM_DOM_BIND_FLAG_COMPUTEDSTYLE	0x0004  /* Ugh!: Used to distinguish ComputedStyle and CurrentStyle by TDOMBindEntry_HashEqual(). */

struct TDOMBindEntryBase_ {
	slim_short fType;		/* common */
	slim_short fFlag;		/* common */
	TDOMObj fObj;			/* common */
	slim_opaque fHashNext;	/* common for HASH */
};
typedef struct TDOMBindEntryBase_ TDOMBindEntryBase;

struct TDOMBindMethodEntry_ {
	TDOMBindEntryBase fBase;/* common */
	sii_wchar *fMethodName;	/* name of DOMMethod */
};
typedef struct TDOMBindMethodEntry_ TDOMBindMethodEntry;

struct TDOMBindRedirectEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_int fIFType;		/* interface type of class */
	slim_pix fWindowPix;	/* pix of window */
};
typedef struct TDOMBindRedirectEntry_ TDOMBindRedirectEntry;

struct TDOMBindClassEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_int fIFType;		/* interface type of class */
};
typedef struct TDOMBindClassEntry_ TDOMBindClassEntry;

struct TDOMBindProtoEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_int fIFType;		/* interface type of class */
};
typedef struct TDOMBindProtoEntry_ TDOMBindProtoEntry;

struct TDOMBindNodeEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	slim_pix fTreePix;			/* pix of document tree */
	slim_pix fWindowPix;		/* pix of window */
	slim_pix fAttrList;			/* pix of attr named node map entry (simple list) */
};
typedef struct TDOMBindNodeEntry_ TDOMBindNodeEntry;

struct TDOMBindStyleEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TDOMObj fNodeObj;		/* node obj */
};
typedef struct TDOMBindStyleEntry_ TDOMBindStyleEntry;

struct TDOMBindAttrNodeEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_int fHashValue;
	TDOMObj fNodeObj;		/* node obj */
	TFixedString fURI;
	TFixedString fPrefix;
	TFixedString fLocalName;/* name string */
	TDOMString fValue;		/* value string */
};
typedef struct TDOMBindAttrNodeEntry_ TDOMBindAttrNodeEntry;

struct TDOMBindWindowObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TBrowserPane *fPane;	/* browser pane */
	slim_pix fWindowPix;	/* browser pane window pix */
};
typedef struct TDOMBindWindowObjEntry_ TDOMBindWindowObjEntry;

#ifdef SLIM_CONFIG_USE_DOM_CRYPTO

struct TDOMBindCryptoObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_pix fWindowPix;	/* DOMBindWindow pix */ /* Ugh!: this is hash value. */
	slim_int fFlag;
	TDOMBindCryptoInterface *fCryptoIF;
	slim_opaque fUserData;	/* for Crypto Interface */
};
typedef struct TDOMBindCryptoObjEntry_ TDOMBindCryptoObjEntry;

#endif /* SLIM_CONFIG_USE_DOM_CRYPTO */

#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL

struct TDOMBindExternalObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	slim_pix fWindowPix;	/* DOMBindWindow pix */ /* Ugh!: this is hash value. */
	slim_int fFlag;
	TDOMBindExternalInterface *fExternalIF;
	slim_opaque fUserData;	/* for External Interface */
};
typedef struct TDOMBindExternalObjEntry_ TDOMBindExternalObjEntry;

#endif /* SLIM_CONFIG_USE_DOM_EXTERNAL */

struct TDOMBindSimpleObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
};
typedef struct TDOMBindSimpleObjEntry_ TDOMBindSimpleObjEntry;
#ifdef SLIM_CONFIG_USE_WEBGL
struct TDOMBindSimpleUniqueObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_int fStamp;
};
typedef struct TDOMBindSimpleUniqueObjEntry_ TDOMBindSimpleUniqueObjEntry;
#endif

struct TDOMBindHbbTvObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
};
typedef struct TDOMBindHbbTvObjEntry_ TDOMBindHbbTvObjEntry;

struct TDOMBindHbbTvUniqueObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_int fTickCount;		/* to make each object unique */
};
typedef struct TDOMBindHbbTvUniqueObjEntry_ TDOMBindHbbTvUniqueObjEntry;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
struct TDOMBindHbbTvParametrizedObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_opaque fuserData;		/* to make each object parametrized */
};
typedef struct TDOMBindHbbTvParametrizedObjEntry_ TDOMBindHbbTvParametrizedObjEntry;
#endif
struct TDOMBindHbbTvListEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_int fLength;
};
typedef struct TDOMBindHbbTvListEntry_ TDOMBindHbbTvListEntry;

struct TDOMBindHbbTvUniqueListEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_int fLength;
	slim_int fTickCount;		/* to make each object unique */
};
typedef struct TDOMBindHbbTvUniqueListEntry_ TDOMBindHbbTvUniqueListEntry;

struct TDOMBindHbbTvIndexedObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TDOMObj fParent;		/* parent obj */
	TString  fIndex;		/* index */
};
typedef struct TDOMBindHbbTvIndexedObjEntry_ TDOMBindHbbTvIndexedObjEntry;

struct TDOMBindComplexObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TDOMObj fParent;		/* parent obj */
	TToken *fToken;			/* token of DOMAttr/DOMMethod */
	TFixedString fArg;		/* arg string */
};
typedef struct TDOMBindComplexObjEntry_ TDOMBindComplexObjEntry;

#define SLIM_DOM_RECENT_ITEM_UNKNOWN (-2)
struct TSimpleListEntryRecentItem_ {
	slim_int fNth;
	slim_pix fItem;
};
typedef struct TSimpleListEntryRecentItem_ TSimpleListEntryRecentItem;

struct TDOMBindSimpleListEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	slim_char *fHTMLElemName;	/* token name of HTMLElement */		
								/* fields blow are not used in hash cmp */
	slim_short fLength;			/* lengh of list */
	slim_short fMode;			/* search mode of list */
	slim_pix fFirstItem;		/* pix of the first list item bind entry */
	slim_pix fLastItem;			/* pix of the last list item bind entry */
	TPageOutlineTraverse fTrav;		/* cookie to continue traversaling document tree */
	TSimpleListEntryRecentItem fRecentItem;
};
typedef struct TDOMBindSimpleListEntry_ TDOMBindSimpleListEntry;

struct TDOMBindTagNameListEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	TToken *fToken;				/* token of DOMAttr/DOMMethod */
	TFixedString fLocalName;	/* localName */		
								/* fields blow are not used in hash cmp */
	slim_short fLength;			/* lengh of list */
	slim_short fMode;			/* search mode of list */
	slim_pix fFirstItem;		/* pix of the first list item bind entry */
	slim_pix fLastItem;			/* pix of the last list item bind entry */
	TPageOutlineTraverse fTrav;		/* cookie to continue traversaling document tree */
	TSimpleListEntryRecentItem fRecentItem;
	TFixedString fNamespaceURI; /* namespaceURI */
};
typedef struct TDOMBindTagNameListEntry_ TDOMBindTagNameListEntry;

struct TDOMBindComplexListEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TDOMObj fParent;		/* parent obj */
	TToken *fToken;			/* token of DOMAttr/DOMMethod */
	TFixedString fArg;		/* arg string */
							/* fields blow are not used in hash cmp */
	slim_short fLength;			/* lengh of list */
	slim_short fMode;			/* search mode of list */
	slim_pix fFirstItem;	/* pix of the first list item bind entry */
	slim_pix fLastItem;		/* pix of the last list item bind entry */
	TTreeTraverse fTrav;		/* cookie to continue traversaling document tree */
	TSimpleListEntryRecentItem fRecentItem;
	slim_pix fFoundOutlinePixById;	/* for SLIM_DOM_TRAVERSE_MODE_DOCPROP */
};
typedef struct TDOMBindComplexListEntry_ TDOMBindComplexListEntry;

struct TDOMBindIndexedObjEntry_ {
	TDOMBindEntryBase fBase;/* common */
	TDOMObj fParent;		/* parent obj */
	slim_pix fIndex;		/* index (integer or pix) */
};
typedef struct TDOMBindIndexedObjEntry_ TDOMBindIndexedObjEntry;

#ifdef SLIM_CONFIG_USE_CANVAS
struct TDOMBindCanvasGradientObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	slim_opaque fUserData;		/* handle of CanvasGradient */
};
typedef struct TDOMBindCanvasGradientObjEntry_ TDOMBindCanvasGradientObjEntry;

struct TDOMBindTypedArraysObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	slim_handle fUserData;		/* handle of CanvasGradient */
};
typedef struct TDOMBindTypedArraysObjEntry_ TDOMBindTypedArraysObjEntry;
#ifdef SLIM_CONFIG_USE_WEBGL
struct TDOMBindWebGLObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	slim_handle fUserData;
	slim_int fifType;
	slim_handle fparent;
	slim_bool fownMemory;
};
typedef struct TDOMBindWebGLObjEntry_ TDOMBindWebGLObjEntry;
#endif
#endif /* SLIM_CONFIG_USE_CANVAS */

struct TDOMBindNodeIteratorObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fRoot;				/* root node */
	slim_pix fRootPix;			/* root node pix(outline) */
	slim_pix fCurrentPix;		/* current node pix(outline) */
	slim_pix fCheckPix;			/* next check pix(outline) */
	slim_int fPosition;			/* position indicate(SLIM_LEFT | SLIM_RIGHT) */
	TJSObject fFilter;			/* NodeFilter object */
	slim_word fWhatToShow;		/* WhatToShow flag */
	slim_bool fExpandEntity;	/* expandEntityReferences */
	slim_bool fIsDetached;		/* state */
};
typedef struct TDOMBindNodeIteratorObjEntry_ TDOMBindNodeIteratorObjEntry;

struct TDOMBindTreeWalkerObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fRoot;				/* root node */
	TDOMObj fCurrentNode;		/* current node */
	slim_pix fRootPix;			/* root node pix(outline) */
	slim_pix fCurrentPix;		/* current node pix(outline) */
	TJSObject fFilter;			/* NodeFilter object */
	slim_word fWhatToShow;		/* WhatToShow flag */
	slim_bool fExpandEntity;	/* expandEntityReferences */
};
typedef struct TDOMBindTreeWalkerObjEntry_ TDOMBindTreeWalkerObjEntry;

#ifdef SLIM_CONFIG_USE_GEOLOCATION
struct TDOMBindGeolocationObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	slim_opaque fUserData;		/* handle of Geolocation */
};
typedef struct TDOMBindGeolocationObjEntry_ TDOMBindGeolocationObjEntry;
#endif /* SLIM_CONFIG_USE_GEOLOCATION */

#ifdef SLIM_CONFIG_USE_WEBSTORAGE
struct TDOMBindWebStorageObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */
	slim_opaque fUserData;		/* handle of WebStorage */
};
typedef struct TDOMBindWebStorageObjEntry_ TDOMBindWebStorageObjEntry;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */

enum {
	SLIM_DOMRANGE_METHOD_NONE = 0,
	SLIM_DOMRANGE_METHOD_CLONECONTENTS,
	SLIM_DOMRANGE_METHOD_CLONERANGE,
	SLIM_DOMRANGE_METHOD_COLLAPSE,
	SLIM_DOMRANGE_METHOD_COMPAREBOUNDARYPOINTS,
	SLIM_DOMRANGE_METHOD_DELETECONTENTS,
	SLIM_DOMRANGE_METHOD_DETACH,
	SLIM_DOMRANGE_METHOD_EXTRACTCONTENTS,
	SLIM_DOMRANGE_METHOD_INSERTNOE,
	SLIM_DOMRANGE_METHOD_SELECTNODE,
	SLIM_DOMRANGE_METHOD_SELECTNODECONTENTS,
	SLIM_DOMRANGE_METHOD_SETEND,
	SLIM_DOMRANGE_METHOD_SETENDAFTER,
	SLIM_DOMRANGE_METHOD_SETENDBEFORE,
	SLIM_DOMRANGE_METHOD_SETSTART,
	SLIM_DOMRANGE_METHOD_SETSTARTAFTER,
	SLIM_DOMRANGE_METHOD_SETSTARTBEFORE,
	SLIM_DOMRANGE_METHOD_SURROUNDCONTENTS,
	SLIM_DOMRANGE_METHOD_TOSTRING,
	SLIM_DOMRANGE_METHOD_enums
};

struct TDOMBindRangeObjEntry_ {
	TDOMBindEntryBase fBase;	/* common */
	TDOMObj fParent;			/* parent obj */ /* Ugh!: this is hash value. */
	slim_pix fStartContainer;
	slim_pix fEndContainer;
	slim_opaque fStartBound;
	slim_opaque fEndBound;
	slim_int fStartOffset;
	slim_int fEndOffset;
	slim_int fInvoker;
};
typedef struct TDOMBindRangeObjEntry_ TDOMBindRangeObjEntry;

/* access template for var bag item */
union TDOMBindEntry_ {
	TDOMBindEntryBase			fBase;
	TDOMBindMethodEntry			fMethod;
	TDOMBindRedirectEntry		fRedirect;
	TDOMBindClassEntry			fClass;
	TDOMBindProtoEntry			fProto;
	TDOMBindNodeEntry			fNode;
	TDOMBindStyleEntry			fStyle;
	TDOMBindAttrNodeEntry		fAttrNode;
	TDOMBindWindowObjEntry		fWindowObj;
#ifdef SLIM_CONFIG_USE_DOM_CRYPTO
	TDOMBindCryptoObjEntry		fCryptoObj;
#endif	/* SLIM_CONFIG_USE_DOM_CRYPTO */
#ifdef SLIM_CONFIG_USE_DOM_EXTERNAL
	TDOMBindExternalObjEntry	fExternalObj;
#endif	/* SLIM_CONFIG_USE_DOM_EXTERNAL */
	TDOMBindSimpleObjEntry		fSimpleObj;
	TDOMBindHbbTvObjEntry		fHbbTvObj;
	TDOMBindHbbTvUniqueObjEntry		fHbbTvUniqueObj;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	TDOMBindHbbTvParametrizedObjEntry fHbbTvParametrizedObj;
#endif
	TDOMBindHbbTvIndexedObjEntry	fHbbTvIndexedObj;
	TDOMBindHbbTvListEntry		fHbbTvList;
	TDOMBindHbbTvUniqueListEntry	fHbbTvUniqueList;
	TDOMBindComplexObjEntry		fComplexObj;
	TDOMBindSimpleListEntry		fSimpleList;
	TDOMBindTagNameListEntry	fTagNameList;
	TDOMBindComplexListEntry	fComplexList;
	TDOMBindIndexedObjEntry		fIndexedObj;
#ifdef SLIM_CONFIG_USE_CANVAS
	TDOMBindCanvasGradientObjEntry	fCanvasGradientObj;
#ifdef SLIM_CONFIG_USE_TYPEDARRAYS
	TDOMBindTypedArraysObjEntry	fTypedArraysObj;
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	TDOMBindWebGLObjEntry	fWebGLObj;
#endif
#endif /* SLIM_CONFIG_USE_CANVAS */
	TDOMBindNodeIteratorObjEntry fNodeIteratorObj;
	TDOMBindTreeWalkerObjEntry fTreeWalkerObj;
#ifdef SLIM_CONFIG_USE_GEOLOCATION
	TDOMBindGeolocationObjEntry fGeolocationObj;
#endif /* SLIM_CONFIG_USE_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_WEBSTORAGE
	TDOMBindWebStorageObjEntry fWebStorageObj;
#endif /* SLIM_CONFIG_USE_WEBSTORAGE */
	TDOMBindRangeObjEntry fRangeObj;
};
typedef union TDOMBindEntry_ TDOMBindEntry;

struct TDOMBindListItem_ {
	TDOMObj fObj;		/* TDOMObj (bound object)	*/
	slim_pix fNext;		/* pix of next list item	*/
	slim_pix fPrev;		/* pix of prev list item	*/
};
typedef struct TDOMBindListItem_ TDOMBindListItem;

/*
 * TDOMEventObj
 *
 * This is an extension from iTDOMObj
 *
 * CAUTION:
 * Before touching fEventTarget,
 * you must check object class by jsFCellObject_MatchesDOMEventObjClass()
 */
struct iTDOMEventObj_ {
	iTDOMObj b;
	TDOMObj fEventTarget;
	jsbFString *fType;
};

typedef struct iTDOMEventObj_ iTDOMEventObj, *TDOMEventObj;

#endif /* SLIM_CONFIG_DOM */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_LOOM */
#endif
