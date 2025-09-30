/*
	plginmgr.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef	PLUGINMGR_H
#define	PLUGINMGR_H

/* #include	<sdk/app/libapp.h> (wildcat porting) */
#include	<slim/libcore.h>
/* #include	<apps/common/common.h> (wildcat porting) */
#include <slim/wave/wave.h>
#include <slim/package/libbrow/brwlib.h>
#include	<slim/ex_ids.h>
#include "ce_apppeer.h"	/*(wildcat porting) 20100302*/




SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER

/************************************************/
/* Define                                       */
/************************************************/

/*--- Error Code -------------------------------*/
enum {
	SLIM_TPM_E_OK = SLIM_E_OK,
	SLIM_TPM_E_GENERIC = SLIM_E_GENERIC,
	SLIM_TPM_E_NOMEM = SLIM_E_NOMEM,
	SLIM_TPM_E_INVAL  = SLIM_E_INVAL,
	SLIM_TPM_E_NOTSUPPORTED = SLIM_E_NOTSUPPORTED,
	SLIM_TPM_E_VALUEMAX = SLIM_E_enum_tail,
	SLIM_TPM_E_MAX
};

/*--- PluginManager EventID --------------------*/
enum {
	SLIM_TPM_EVENTTYPE_NOTIFIER = 0,			/* Notify event					*/
	SLIM_TPM_EVENTTYPE_PROGRESS,				/* Progress event				*/
	SLIM_TPM_EVENTTYPE_MAX
};

/*--- CallBack Function ------------------------*/
typedef slim_bool (*TPluginManagerCallback)(slim_opaque self, TAWSEvent *in_event);

/*--- ModuleType Base --------------------------*/
#define SLIM_TPM_MODULETYPE_BASE (SLIM_TPM_MODULETYPE_TCPWRAPPER)

/*--- Plugin Data ------------------------------*/
#define SLIM_TPM_PLUGIN_TYPE_MAX (SLIM_TPM_MODULETYPE_MAX-SLIM_TPM_MODULETYPE_BASE)

/*--- Macro function ---------------------------*/
#define SLIM_TPM_CHGMODULE_ID(module_type) ((module_type) - SLIM_TPM_MODULETYPE_BASE)

/*=== Config Data ==============================*/
/*--- PluginManager UserModule Type ------------*/
enum {
	SLIM_TPM_MODULETYPE_TCPWRAPPER = 2/*APP_EVENT_EXT_TPM_TCPWRAPPER*/,
	SLIM_TPM_MODULETYPE_AVCONTROL = 3/*APP_EVENT_EXT_TPM_AVCONTROL*/,
	SLIM_TPM_MODULETYPE_MAX
};

/*--- Plugin Max Number ------------------------*/
#define SLIM_TPM_PLUGIN01_NUM_MAX 4				/* Plugin01(TCPWrapper)			*/
#define SLIM_TPM_PLUGIN02_NUM_MAX 4				/* Plugin02(A/V Control Plugin)	*/
#define SLIM_TPM_PLUGIN03_NUM_MAX 0				/* Plugin03						*/
#define SLIM_TPM_PLUGIN04_NUM_MAX 0				/* Plugin04						*/
#define SLIM_TPM_PLUGIN05_NUM_MAX 0				/* Plugin05						*/
#define SLIM_TPM_PLUGIN06_NUM_MAX 0				/* Plugin06						*/
#define SLIM_TPM_PLUGIN07_NUM_MAX 0				/* Plugin07						*/
#define SLIM_TPM_PLUGIN08_NUM_MAX 0				/* Plugin08						*/
#define SLIM_TPM_PLUGIN09_NUM_MAX 0				/* Plugin09						*/
#define SLIM_TPM_PLUGIN10_NUM_MAX 0				/* Plugin10						*/

/*--- Plugin MIME Type -------------------------*/
#define SLIM_TPM_MIMETYPE_LEN_MAX 64

#define SLIM_TPM_MIMETYPE_NOTIFSOCKET 	"application/notifsocket"
#define SLIM_TPM_MIMETYPE_AVCONTROL 	"video/mpeg"
#define SLIM_TPM_MIMETYPE_DUMMY		 	"application/x-simple-plugin"

#define SLIM_TPM_PLUGIN01_MIMETYPE SLIM_TPM_MIMETYPE_NOTIFSOCKET
#ifdef SLIM_CONFIG_USE_HBBTV
#define SLIM_TPM_PLUGIN02_MIMETYPE SLIM_TPM_MIMETYPE_AVCONTROL
#else
#define SLIM_TPM_PLUGIN02_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#endif
#define SLIM_TPM_PLUGIN03_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN04_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN05_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN06_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN07_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN08_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN09_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY
#define SLIM_TPM_PLUGIN10_MIMETYPE SLIM_TPM_MIMETYPE_DUMMY

/************************************************/
/* Structure                                    */
/************************************************/
/*--- TPluginInfo ------------------------------*/
struct TPluginInfo_ {
	slim_bool fIsValid;							/* Valid Flag					*/
	slim_int fKeyWord;							/* KeyWord ext.Plugin instance	*/
	slim_opaque fUserData;						/* UserData						*/
	TPluginManagerCallback fCallBack;			/* CallBack Function			*/
	slim_int fInterval;							/* Progress Interval /msec		*/
	slim_int fTimeOut;							/* Timeout Time					*/
};
typedef struct TPluginInfo_ TPluginInfo;

/*--- TPluginType ------------------------------*/
struct TPluginType_ {
	slim_int fPluginInfoMax;					/* Plugin Max Number			*/
	slim_int fPluginInfoCnt;					/* Plugin Counter				*/
	TPluginInfo *fPluginInfo;					/* Plugin Information			*/
};
typedef struct TPluginType_ TPluginType;

/*--- TPluginManager ---------------------------*/
struct TPluginManager_ {
	TBrowser *fBrowser;							/* TBrowserインスタンス格納用	*/
	slim_int fProgressCnt;						/* Progress Flag				*/
	TPluginType fPluginType[SLIM_TPM_PLUGIN_TYPE_MAX]; /* TPluginType			*/
};
typedef struct TPluginManager_ TPluginManager;

/************************************************/
/* Function                                     */
/************************************************/
SLIM_API slim_int TPluginManager_Initialize(TPluginManager **pself, TBrowser *in_browser);
SLIM_API void TPluginManager_Finalize(TPluginManager *self);
SLIM_API slim_bool TPluginManager_HandleEvent(TPluginManager *self, TEvent *in_event);
SLIM_API slim_int TPluginManager_RegisterNotify(TPluginManager *self, slim_int in_type, slim_int in_keyword, slim_opaque in_userdata, TPluginManagerCallback in_function);
SLIM_API slim_int TPluginManager_UnRegisterNotify(TPluginManager *self, slim_int in_type, slim_int in_keyword);
SLIM_API slim_int TPluginManager_RegisterProgress(TPluginManager *self, slim_int in_type, slim_int in_keyword, slim_int in_interval);
SLIM_API slim_int TPluginManager_UnRegisterProgress(TPluginManager *self, slim_int in_type, slim_int in_keyword);
SLIM_API slim_int Browser_GetTPMInstance(NPP in_plugin, TPluginManager **out_instance);
SLIM_API slim_int TPluginManager_Progress(TPluginManager *self);

/*** Debug **************************************/
#ifdef	SLIM_CONFIG_DEBUG
SLIM_API TPluginManager *TPluginManager_TestGetTPMInstance(void);
#endif	/* SLIM_CONFIG_DEBUG */

/*----------------------------------------------*/

#endif	/* SLIM_CONFIG_USE_TPLUGINMANAGER		*/

SLIM_END_C_LINKAGE

#endif	/* PLUGINMGR_H */
