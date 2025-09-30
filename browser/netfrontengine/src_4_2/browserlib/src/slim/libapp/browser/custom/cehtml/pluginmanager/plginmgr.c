/*
	plginmgr.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/app/plginmgr.h>

/*#define SLIM_CONFIG_TPM_DEBUG*/

/*#ifdef	SLIM_CONFIG_TPM_DEBUG*/
/*#include <stdarg.h>*/
/*#endif*/	/* SLIM_CONFIG_TPM_DEBUG */

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER

/*** Function ***********************************/

static void TPluginManager_AllMemoryFree(TPluginManager *self);
static TPluginInfo *PluginManager_TableSearch(TPluginType *in_plugintype, slim_int in_keyword);
/*static slim_int TPluginManager_CheckProgress(TPluginManager *self);*/
static slim_bool PluginManager_FunctionExe(TPluginInfo *in_pinfo, TAWSEvent *in_event);
static slim_bool PluginManager_ModuleTypeCheck(slim_int in_type);

/*** Debug **************************************/
#ifdef	SLIM_CONFIG_TPM_DEBUG

enum {
	SLIM_TPM_DEBUG_FATAL = 0,
	SLIM_TPM_DEBUG_ERROR,
	SLIM_TPM_DEBUG_NORMAL,
	SLIM_TPM_DEBUG_MAX
};

#define SLIM_TPM_DEBUG_LEVEL SLIM_TPM_DEBUG_NORMAL
#define SLIM_TPM_DEBUG_LOGSIZE 256

slim_bool TPluginManager_TestCallBack(slim_opaque self, TAWSEvent *in_event);
void TPluginManager_TestFunction(TPluginManager *self);
void TPluginManager_DebugPrintf(slim_int in_level, slim_char *in_message, ...);

#if 0  /* Debug */ /* Debug Log出力用の定義を追加したが、今は使えない */
#define TPM_FATAL_DP(arg) {TPluginManager_DebugPrintf(SLIM_TPM_DEBUG_FATAL, (slim_char *)(arg));}
#define TPM_ERROR_DP(arg) {TPluginManager_DebugPrintf(SLIM_TPM_DEBUG_ERROR, (slim_char *)(arg));}
#define TPM_NORMAL_DP(arg) {TPluginManager_DebugPrintf(SLIM_TPM_DEBUG_NORMAL, (slim_char *)(arg));}

#else /* Debug */

#define TPM_FATAL_DP SLIM_DP
#define TPM_ERROR_DP SLIM_DP
#define TPM_NORMAL_DP SLIM_DP
#endif /* Debug */

static TPluginManager *TPluginManager_DebugInstance;

#else

#define TPM_FATAL_DP(arg) ((void)0)
#define TPM_ERROR_DP(arg) ((void)0)
#define TPM_NORMAL_DP(arg) ((void)0)

#endif	/* SLIM_CONFIG_TPM_DEBUG */

/************************************************/
/* Function										*/
/************************************************/
/*==============================================*/
/* 外部API										*/
/*==============================================*/
/*----------------------------------------------*/
/* Initialize									*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_Initialize(TPluginManager **pself, TBrowser *in_browser)
{
	slim_int ret = SLIM_TPM_E_OK;				/* return code				*/
	slim_int cnt = 0;							/* loop counter				*/
	slim_int get_size = 0;						/* memory get size			*/
	slim_int plugin_max = 0;					/* plugin_max number		*/
	slim_pix class_pix;							/* class pix				*/
	slim_split_ss split_ss;						/* split ss					*/
	TNSPlugin_Class *plugin_class = slim_nil;	/* plugin class				*/
	slim_int plugin_max_table[] = 
									{SLIM_TPM_PLUGIN01_NUM_MAX,
									 SLIM_TPM_PLUGIN02_NUM_MAX,
									 SLIM_TPM_PLUGIN03_NUM_MAX,
									 SLIM_TPM_PLUGIN04_NUM_MAX,
									 SLIM_TPM_PLUGIN05_NUM_MAX,
									 SLIM_TPM_PLUGIN06_NUM_MAX,
									 SLIM_TPM_PLUGIN07_NUM_MAX,
									 SLIM_TPM_PLUGIN08_NUM_MAX,
									 SLIM_TPM_PLUGIN09_NUM_MAX,
									 SLIM_TPM_PLUGIN10_NUM_MAX};
	slim_char plugin_mimetype[][SLIM_TPM_MIMETYPE_LEN_MAX] = 
									{SLIM_TPM_PLUGIN01_MIMETYPE,
									 SLIM_TPM_PLUGIN02_MIMETYPE,
									 SLIM_TPM_PLUGIN03_MIMETYPE,
									 SLIM_TPM_PLUGIN04_MIMETYPE,
									 SLIM_TPM_PLUGIN05_MIMETYPE,
									 SLIM_TPM_PLUGIN06_MIMETYPE,
									 SLIM_TPM_PLUGIN07_MIMETYPE,
									 SLIM_TPM_PLUGIN08_MIMETYPE,
									 SLIM_TPM_PLUGIN09_MIMETYPE,
									 SLIM_TPM_PLUGIN10_MIMETYPE};
	TPluginManager *pluginmgr = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_Initialize"));

	/*--- Parameter Check ----------------------*/
	if ((in_browser == slim_nil) || (pself == slim_nil)) {

		TPM_FATAL_DP(("***FATAL***[TPM] Initialize param in_browser=%d,pself=%d", in_browser, pself));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_Initialize"));

		return SLIM_TPM_E_INVAL;
	}
	/*------------------------------------------*/

	/*--- PluginManager Initialize -------------*/
	get_size = sizeof(TPluginManager);
	pluginmgr = slim_memory_zeroalloc( get_size );

	if (pluginmgr != slim_nil) {				/* alloc success			*/
		for (cnt = 0; cnt < SLIM_TPM_PLUGIN_TYPE_MAX; cnt++) {
			plugin_max = plugin_max_table[cnt];	/* get plugin max			*/

			if (plugin_max != 0) {				/* plugin起動数が有効である	*/
				/*--- member Initialize --------*/
				pluginmgr->fPluginType[cnt].fPluginInfoMax = plugin_max;
				get_size = sizeof(TPluginInfo) * plugin_max;

				pluginmgr->fPluginType[cnt].fPluginInfo = slim_memory_zeroalloc( get_size );
				if (pluginmgr->fPluginType[cnt].fPluginInfo == slim_nil ) {
					ret = SLIM_TPM_E_NOMEM;
					TPM_ERROR_DP(("***ERROR***[TPM] Initialize zeroalloc cnt=%d", cnt));
					break;
				}

				/*--- Plugin_Class Data Set ----*/
				split_ss.s = SLIM_T(&plugin_mimetype[cnt][0]);
				split_ss.len = slim_strlen(SLIM_T(&plugin_mimetype[cnt][0]));

				class_pix = TNSPlugin_FindClass(&in_browser->fNSPlugin, &split_ss, slim_nil, slim_nil, slim_nil);
				if (class_pix) {
					plugin_class = TNSPlugin_LocateItem(&in_browser->fNSPlugin, class_pix);
					plugin_class->fUserData = (slim_opaque)pluginmgr;
					TNSPlugin_UnlocateItem(&in_browser->fNSPlugin, class_pix);
				} else {
					ret = SLIM_TPM_E_GENERIC;
					TPM_FATAL_DP(("***FATAL***[TPM] Initialize TNSPlugin_FindClass() cnt=%d", cnt));
					break;
				}
			}
		}
		pluginmgr->fBrowser = in_browser;
	}
	else {
		ret = SLIM_TPM_E_NOMEM;
		TPM_ERROR_DP(("***ERROR***[TPM] Initialize zeroalloc"));
	}
	/*------------------------------------------*/

	/*--- error case ---------------------------*/
	if (ret == SLIM_TPM_E_OK) {					/* Initialize成功			*/
		(*pself) = pluginmgr;
#ifdef	SLIM_CONFIG_TPM_DEBUG
		TPluginManager_DebugInstance = pluginmgr;
#endif	/* SLIM_CONFIG_TPM_DEBUG */
	} else {
		if (pluginmgr != slim_nil) {			/* Error時memory解放		*/
			TPluginManager_AllMemoryFree(pluginmgr);
		}
		(*pself) = slim_nil;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d,pluginmgr=0x%x", ret, pluginmgr));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_Initialize"));

    return ret;
}

/*----------------------------------------------*/
/* Finalize										*/
/*----------------------------------------------*/
SLIM_API void
TPluginManager_Finalize(TPluginManager *self)
{
	TPM_NORMAL_DP(("[TPM][I] TPluginManager_Finalize"));

	/*--- Parameter Check ----------------------*/
	if (self == slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] Finalize param self=%d", self));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_Finalize"));

		return;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] self=0x%x", self));

	/*--- PluginManager Finalize ---------------*/
	TPluginManager_AllMemoryFree(self);			/* Allメモリ解放			*/
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM][O] TPluginManager_Finalize"));

	return;
}

/*----------------------------------------------*/
/* Handle Event									*/
/*----------------------------------------------*/
SLIM_API slim_bool
TPluginManager_HandleEvent(TPluginManager *self,
                           TEvent *in_event)
{
	slim_bool ret = slim_true;
	slim_int moduleID = 0;
	TAWSEvent event;
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_HandleEvent"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_event == slim_nil) || !PluginManager_ModuleTypeCheck(in_event->fModifiers)) {

		TPM_FATAL_DP(("***FATAL***[TPM] HandleEvent param self=%d,in_event=%d", self, in_event));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_Finalize"));

		return slim_false;
	}
	/*------------------------------------------*/

	slim_memset(&event, 0x0, sizeof(TAWSEvent));

	moduleID = SLIM_TPM_CHGMODULE_ID(in_event->fModifiers);

	TPM_NORMAL_DP(("[TPM] EventCode=%d,SubCode=%d,moduleID=%d", in_event->fKeyCode, in_event->fKeyChar, moduleID));

	plugininfo = PluginManager_TableSearch(&(self->fPluginType[moduleID]), (slim_int)(in_event->fX));

	if (plugininfo != slim_nil) {				/* 検索hitあり				*/
		TPM_NORMAL_DP(("[TPM] hit module ID=%d", moduleID));

		/*--- EventCopy ------------------------*/
		event.fType = SLIM_TPM_EVENTTYPE_NOTIFIER;
		event.fX = in_event->fX;
		event.fY = in_event->fY;
		event.fModifiers = in_event->fModifiers;
		event.fKeyCode = in_event->fKeyCode;
		event.fKeyChar = in_event->fKeyChar;

		/*--- Event Notification ---------------*/
		ret = PluginManager_FunctionExe(plugininfo, &event);

	} else {									/* 検索hitなし				*/
		ret = slim_false;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_Finalize"));

    return ret;
}

/*----------------------------------------------*/
/* RegisterNotify								*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_RegisterNotify(TPluginManager *self,
                              slim_int in_type,
                              slim_int in_keyword,
                              slim_opaque in_userdata,
                              TPluginManagerCallback in_function)
{
	slim_int ret = SLIM_TPM_E_OK;
	slim_int cnt = 0;
	slim_int moduleID = SLIM_TPM_CHGMODULE_ID(in_type);
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_RegisterNotify"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_keyword == 0) || !PluginManager_ModuleTypeCheck(in_type)) {

		TPM_FATAL_DP(("***FATAL***[TPM] RegisterNotify param self=%d,in_keyword=%d,in_type=%d", self, in_keyword, in_type));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_RegisterNotify"));

		return SLIM_TPM_E_INVAL;
	}
												/* 登録最大OVER				*/
	if (self->fPluginType[moduleID].fPluginInfoCnt >= self->fPluginType[moduleID].fPluginInfoMax) {

		TPM_ERROR_DP(("***ERROR***[TPM] RegisterNotify fPluginInfoCnt=%d", self->fPluginType[moduleID].fPluginInfoCnt));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_RegisterNotify"));

		return SLIM_TPM_E_VALUEMAX;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] in_type=%d,in_keyword=%d,moduleID=%d", in_type, in_keyword, moduleID));

	/*--- 重複登録check ------------------------*/
	plugininfo = PluginManager_TableSearch(&(self->fPluginType[moduleID]), in_keyword);
	if (plugininfo != slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] RegisterNotify multi regist"));
		ret = SLIM_TPM_E_GENERIC;
	} else {

		/*--- 空きtable search -----------------*/
		for (cnt = 0; cnt < self->fPluginType[moduleID].fPluginInfoMax; cnt++) {
			if (!self->fPluginType[moduleID].fPluginInfo[cnt].fIsValid) {
				plugininfo = &(self->fPluginType[moduleID].fPluginInfo[cnt]);

				/*--- RegisterNotify -----------*/
				plugininfo->fIsValid = slim_true;
				plugininfo->fKeyWord = in_keyword;
				plugininfo->fUserData = in_userdata;
				plugininfo->fCallBack = in_function;
				plugininfo->fInterval = 0;
				plugininfo->fTimeOut = 0;

				self->fPluginType[moduleID].fPluginInfoCnt++;

				TPM_NORMAL_DP(("[TPM] hit count=%d", cnt));
				break;
			}
		}

		/*--- 空きtableなし --------------------*/
		if (cnt == self->fPluginType[moduleID].fPluginInfoMax) {
			TPM_ERROR_DP(("***ERROR***[TPM] RegisterNotify value max cnt=%d", cnt));
			ret = SLIM_TPM_E_VALUEMAX;
		}
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_RegisterNotify"));

    return ret;
}

/*----------------------------------------------*/
/* UnRegisterNotify								*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_UnRegisterNotify(TPluginManager *self,
                                slim_int in_type,
                                slim_int in_keyword)
{
	slim_int ret = SLIM_TPM_E_OK;
	slim_int moduleID = SLIM_TPM_CHGMODULE_ID(in_type);
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_UnRegisterNotify"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_keyword == 0) || !PluginManager_ModuleTypeCheck(in_type)) {

		TPM_FATAL_DP(("***FATAL***[TPM] UnRegisterNotify param self=%d,in_keyword=%d,in_type=%d", self, in_keyword, in_type));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_UnRegisterNotify"));

		return SLIM_TPM_E_INVAL;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] in_type=%d,in_keyword=%d,moduleID=%d", in_type, in_keyword, moduleID));

	/*--- UnRegisterNotify ---------------------*/
	plugininfo = PluginManager_TableSearch(&(self->fPluginType[moduleID]), in_keyword);
	if (plugininfo == slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] UnRegisterNotify No Hit"));
		ret = SLIM_TPM_E_GENERIC;
	} else {
		/*--- Initialize -----------------------*/
		if ( plugininfo->fInterval != 0) {		/* 通常は不要 シーケンスエラー時の補正動作 */
			TPM_ERROR_DP(("***ERROR***[TPM] fProgressCnt=%d", self->fProgressCnt));
			self->fProgressCnt--;
		}

		slim_memset(plugininfo, 0x0, sizeof(TPluginInfo));

		self->fPluginType[moduleID].fPluginInfoCnt--;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_UnRegisterNotify"));

    return ret;
}

/*----------------------------------------------*/
/* RegisterProgress								*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_RegisterProgress(TPluginManager *self,
                                slim_int in_type,
                                slim_int in_keyword,
                                slim_int in_interval)
{
	slim_int ret = SLIM_TPM_E_OK;
	slim_int cur_time = 0;
	slim_int moduleID = SLIM_TPM_CHGMODULE_ID(in_type);
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_RegisterProgress"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_keyword == 0) || !PluginManager_ModuleTypeCheck(in_type) || (in_interval <= 0)) {

		TPM_FATAL_DP(("***FATAL***[TPM] RegisterNotify param self=%d,in_keyword=%d,in_type=%d,in_interval=%d", self, in_keyword, in_type, in_interval));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_RegisterProgress"));

		return SLIM_TPM_E_INVAL;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] in_type=%d,in_keyword=%d,in_interval=%d,moduleID=%d", in_type, in_keyword, in_interval, moduleID));

	/*--- TableSearcgh--------------------------*/
	plugininfo = PluginManager_TableSearch(&(self->fPluginType[moduleID]), in_keyword);
	if (plugininfo == slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] RegisterProgress No Hit"));
		ret = SLIM_TPM_E_GENERIC;
	} else {
		if (plugininfo->fInterval != 0) {
			TPM_FATAL_DP(("***FATAL***[TPM] RegisterProgress Not UnRegister"));
			ret = SLIM_TPM_E_GENERIC;
		} else {
			cur_time = slimGetTickCount();

			/*--- Progress登録 -----------------*/
			plugininfo->fInterval = in_interval;
			plugininfo->fTimeOut = in_interval + cur_time;

			/*--- ProgressカウンタUP -----------*/
			self->fProgressCnt++;

			/*--- Browser WakeUp ---------------*/
			TBrowser_WakeUpApplication(self->fBrowser);
		}
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_RegisterProgress"));

    return ret;
}

/*----------------------------------------------*/
/* UnRegisterProgress							*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_UnRegisterProgress(TPluginManager *self,
                                  slim_int in_type,
                                  slim_int in_keyword)
{
	slim_int ret = SLIM_TPM_E_OK;
	slim_int moduleID = SLIM_TPM_CHGMODULE_ID(in_type);
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_UnRegisterProgress"));

	/*--- Parameter Check ----------------------*/
	if ((self == slim_nil) || (in_keyword == 0) || !PluginManager_ModuleTypeCheck(in_type)) {

		TPM_FATAL_DP(("***FATAL***[TPM] UnRegisterProgress param self=%d,in_keyword=%d,in_type=%d", self, in_keyword, in_type));
		TPM_NORMAL_DP(("[TPM][O] TPluginManager_UnRegisterProgress OUT"));

		return SLIM_TPM_E_INVAL;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] in_type=%d,in_keyword=%d,moduleID=%d", in_type, in_keyword, moduleID));

	/*--- UnRegisterProgress -------------------*/
	plugininfo = PluginManager_TableSearch(&(self->fPluginType[moduleID]), in_keyword);
	if (plugininfo == slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] UnRegisterProgress No Hit"));
		ret = SLIM_TPM_E_GENERIC;
	} else {
		if (plugininfo->fInterval == 0) {
			TPM_FATAL_DP(("***FATAL***[TPM] UnRegisterProgress Not Register"));
			ret = SLIM_TPM_E_GENERIC;
		} else {
			/*--- Initialize -------------------*/
			plugininfo->fInterval = 0;
			plugininfo->fTimeOut = 0;

			/*--- ProgressカウンタDown ---------*/
			self->fProgressCnt--;
		}
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_UnRegisterProgress OUT"));

	return ret;
}

/*----------------------------------------------*/
/* Get TPluginManager Instance					*/
/*----------------------------------------------*/
SLIM_API slim_int
Browser_GetTPMInstance(NPP in_plugin,
                       TPluginManager **out_instance)
{
	slim_int ret = SLIM_TPM_E_OK;

	TPM_NORMAL_DP(("[TPM][I] TBrowser_GetTPMInstance"));

	/*--- Parameter Check ----------------------*/
	if ((in_plugin == slim_nil) || (out_instance == slim_nil)) {
		ret = SLIM_TPM_E_INVAL;

		TPM_FATAL_DP(("***FATAL***[TPM] GetTPMInstance param in_plugin=%d,out_instance=%d", in_plugin, out_instance));
		TPM_NORMAL_DP(("[TPM][O] TBrowser_GetTPMInstance"));

		return ret;
	}
	/*------------------------------------------*/

	/*--- Get TPluginManager Instance ----------*/
	*out_instance = (TPluginManager *)NPN_GetClassUserData(in_plugin);
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] TBrowser_GetTPMInstance"));

	return ret;
}

/*----------------------------------------------*/
/* PluginManager Progress						*/
/*----------------------------------------------*/
SLIM_API slim_int
TPluginManager_Progress(TPluginManager *self)
{
	slim_int type_cnt = 0;
	slim_int info_cnt = 0;
	slim_int cur_time = 0;
	slim_int ret_time = -1;
	TAWSEvent event;
	TPluginInfo *plugininfo = slim_nil;

	/*--- Parameter Check ----------------------*/
	if (self == slim_nil) {
		TPM_FATAL_DP(("***FATAL***[TPM] Progress param self=%d", self));

		return ret_time;
	}
	/*------------------------------------------*/

	/*--- PluginManager Progress ---------------*/
	slim_memset(&event, 0x0, sizeof(TAWSEvent));

#ifdef	SLIM_CONFIG_TPM_DEBUG
	TPluginManager_TestFunction(self);
#endif	/* SLIM_CONFIG_TPM_DEBUG */

	if (self->fProgressCnt <= 0) {					/* Progress Check不要		*/
		return ret_time;
	}

	cur_time = slimGetTickCount();

	/*--- Time Check ---------------------------*/
	for (type_cnt = 0; type_cnt < SLIM_TPM_PLUGIN_TYPE_MAX; type_cnt++) {
		for (info_cnt = 0; info_cnt < self->fPluginType[type_cnt].fPluginInfoMax; info_cnt++) {

			plugininfo = &(self->fPluginType[type_cnt].fPluginInfo[info_cnt]);
			if ((plugininfo != slim_nil) && (plugininfo->fInterval != 0)) {

				/*--- タイマ発火可否 -----------*/
				if (plugininfo->fTimeOut <= cur_time) {

					/*--- Event Notification ---*/
					event.fType = SLIM_TPM_EVENTTYPE_PROGRESS;
					event.fX = plugininfo->fKeyWord;
					event.fY = 0;
					event.fModifiers = SLIM_TPM_MODULETYPE_BASE + type_cnt;
					event.fKeyCode = 0;
					event.fKeyChar = 0;

					PluginManager_FunctionExe(plugininfo, &event);

					/*--- timeout時刻更新 ------*/
					plugininfo->fTimeOut = plugininfo->fInterval + cur_time;
				}

				/*--- Sleep時間算出 ------------*/
				if (ret_time < 0) {
					ret_time = plugininfo->fTimeOut - cur_time;
				} else {
					ret_time = SLIM_MIN(ret_time, (plugininfo->fTimeOut - cur_time));
				}
			}
		}
	}
	/*------------------------------------------*/

	return ret_time;
}


/*==============================================*/
/* 内部API										*/
/*==============================================*/
static void 
TPluginManager_AllMemoryFree(TPluginManager *self)
{
	slim_int cnt = 0;							/* loop counter				*/

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_AllMemoryFree"));

	/*--- PluginManager ALL Memory Free --------*/
	for (cnt = 0; cnt < SLIM_TPM_PLUGIN_TYPE_MAX; cnt++) {
		if (self->fPluginType[cnt].fPluginInfo != slim_nil) {
			slim_memory_free(self->fPluginType[cnt].fPluginInfo);
			self->fPluginType[cnt].fPluginInfo = slim_nil;
		}
		self->fPluginType[cnt].fPluginInfoMax = 0;
		self->fPluginType[cnt].fPluginInfoCnt = 0;
	}

	self->fBrowser = slim_nil;
	self->fProgressCnt = 0;

	slim_memory_free(self);
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM][O] TPluginManager_AllMemoryFree"));

	return;
}

static TPluginInfo *
PluginManager_TableSearch(TPluginType *in_plugintype,
                          slim_int in_keyword)
{
	slim_int cnt = 0;							/* loop counter				*/
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] PluginManager_TableSearch"));

	/*--- PluginManager TableSearch ------------*/
	if (in_plugintype != slim_nil) {
		for (cnt=0; cnt < in_plugintype->fPluginInfoMax; cnt++) {
			if (in_plugintype->fPluginInfo[cnt].fKeyWord == in_keyword) {
				plugininfo = &(in_plugintype->fPluginInfo[cnt]);
				break;
			}
		}

		if (in_plugintype->fPluginInfoMax == cnt) {
			TPM_NORMAL_DP(("[TPM] Search Hit Nothing"));
		}

	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] cnt=%d", cnt));
	TPM_NORMAL_DP(("[TPM][O] PluginManager_TableSearch"));

	return plugininfo;

}

#if 0
static slim_int
TPluginManager_CheckProgress(TPluginManager *self)
{
	slim_int ret = SLIM_TPM_E_OK;
	slim_int type_cnt = 0;
	slim_int info_cnt = 0;
	slim_int progress_cnt = 0;
	TPluginInfo *plugininfo = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] TPluginManager_CheckProgress"));

	/*--- Check Progress -----------------------*/
	for (type_cnt = 0; type_cnt < SLIM_TPM_PLUGIN_TYPE_MAX; type_cnt++) {
		for (info_cnt = 0; info_cnt < self->fPluginType[type_cnt].fPluginInfoMax; info_cnt++) {
			/*--- Check Request ----------------*/
			plugininfo = &(self->fPluginType[type_cnt].fPluginInfo[info_cnt]);
			if (plugininfo != slim_nil) {
				if (plugininfo->fInterval != 0) {
					progress_cnt++;
				}
			}
		}
	}

	/*--- Progress Counter Check ---------------*/
	if (self->fProgressCnt == progress_cnt) {
		TPM_NORMAL_DP(("[TPM] check OK"));
	} else {
		TPM_ERROR_DP(("***ERROR***[TPM] check NG fProgressCnt=%d,progress_cnt=%d", self->fProgressCnt, progress_cnt));
		self->fProgressCnt = progress_cnt;
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d,progress_cnt=%d", ret, progress_cnt));
	TPM_NORMAL_DP(("[TPM][O] TPluginManager_CheckProgress"));

	return ret;

}
#endif

static slim_bool
PluginManager_FunctionExe(TPluginInfo *in_pinfo, TAWSEvent *in_event)
{
	slim_bool ret = slim_true;
	TNSPlugin_Instance *tns_instance = slim_nil;

	TPM_NORMAL_DP(("[TPM][I] PluginManager_FunctionExe"));

	/*--- Event Notification -----------*/
	if (in_pinfo->fCallBack == slim_nil) {
		tns_instance =  (TNSPlugin_Instance *)(((NPP)(in_pinfo->fKeyWord))->ndata);
		ret = TNSPlugin_HandleEvent2(tns_instance->fNSPlugin, tns_instance->fNPInstancePix, (void *)in_event, slim_false);
	} else {
		ret = (*in_pinfo->fCallBack)(in_pinfo->fUserData, in_event);
	}
	/*------------------------------------------*/

	TPM_NORMAL_DP(("[TPM] ret=%d", ret));
	TPM_NORMAL_DP(("[TPM][O] PluginManager_FunctionExe"));

	return ret;

}

static slim_bool
PluginManager_ModuleTypeCheck(slim_int in_type)
{
	slim_bool ret = slim_true;

	if ((in_type < SLIM_TPM_MODULETYPE_BASE) || (in_type >= SLIM_TPM_MODULETYPE_MAX)) {
		ret = slim_false;
	}

	return ret;
}

/*==============================================*/
/* Debug用API									*/
/*==============================================*/
#ifdef	SLIM_CONFIG_TPM_DEBUG

void
TPluginManager_TestFunction(TPluginManager *self)
{
	slim_int test_mode;
	slim_int type;
	slim_int keyword;
	slim_int userdata;
	slim_int interval;

	test_mode = 0;
	type = SLIM_TPM_MODULETYPE_BASE;
	keyword = 12345;
	userdata = 67890;
	interval = 10000;

	/*--- Test ---------------------------------*/
	switch (test_mode) {
	case 1:										/* 登録							*/
		TPluginManager_RegisterNotify(self, type, keyword, (slim_opaque)userdata, TPluginManager_TestCallBack);
		TPluginManager_RegisterProgress(self, type, keyword, interval);
		break;

	case 2:										/* 解除							*/
		TPluginManager_UnRegisterProgress(self, type, keyword);
		TPluginManager_UnRegisterNotify(self, type, keyword);
		break;

	default:
		break;
	}
	/*------------------------------------------*/

	return;

}

slim_bool
TPluginManager_TestCallBack(slim_opaque self,
                            TAWSEvent *in_event)
{

	/*--- Test CallBack ------------------------*/
	TPM_NORMAL_DP(("[TPM] ----- CallBack -----"));
	TPM_NORMAL_DP(("[TPM] self          = %d", self));
	TPM_NORMAL_DP(("[TPM] fType         = %d", in_event->fType));
	TPM_NORMAL_DP(("[TPM] fX            = %d", in_event->fX));
	TPM_NORMAL_DP(("[TPM] fY            = %d", in_event->fY));
	TPM_NORMAL_DP(("[TPM] fModifiers    = %d", in_event->fModifiers));
	TPM_NORMAL_DP(("[TPM] fKeyCode      = %d", in_event->fKeyCode));
	TPM_NORMAL_DP(("[TPM] fKeyChar      = %d", in_event->fKeyChar));
	TPM_NORMAL_DP(("[TPM] --------------------"));
	/*------------------------------------------*/

	return slim_true;
}

SLIM_API TPluginManager *
TPluginManager_TestGetTPMInstance(void)
{
	return TPluginManager_DebugInstance;
}

void 
TPluginManager_DebugPrintf(slim_int in_level, slim_char *in_message, ...)
{
/*	va_list list;*/
	slim_char buf[SLIM_TPM_DEBUG_LOGSIZE+1];	/* Log出力バッファ				*/

	slim_memset(buf, 0x0, SLIM_TPM_DEBUG_LOGSIZE+1);

/*	va_start( list, in_message );*/

	/*--- ログ出力 -----------------------------*/
	switch (in_level) {
	case SLIM_TPM_DEBUG_FATAL :
		slim_strncpy(buf, (slim_char *)("**FATAL** "), SLIM_TPM_DEBUG_LOGSIZE);
		slim_strncat(buf, in_message, SLIM_TPM_DEBUG_LOGSIZE);
		break;
	case SLIM_TPM_DEBUG_ERROR :
		slim_strncpy(buf, (slim_char *)("**ERROR** "), SLIM_TPM_DEBUG_LOGSIZE);
		slim_strncat(buf, in_message, SLIM_TPM_DEBUG_LOGSIZE);
		break;
	case SLIM_TPM_DEBUG_NORMAL :
		slim_strncpy(buf, in_message, SLIM_TPM_DEBUG_LOGSIZE);
/*		slim_strncpy(buf, va_arg(list, unsigned char *), SLIM_TPM_DEBUG_LOGSIZE);*/
		break;
	default :
		SLIM_ASSERT(slim_false);
		break;
	}

/*	va_end( list );*/

	if (in_level <= SLIM_TPM_DEBUG_LEVEL) {
		SLIM_DP(((char *)buf));
	}
	/*------------------------------------------*/

	return;
}

#endif	/* SLIM_CONFIG_TPM_DEBUG */

/*----------------------------------------------*/

#endif	/* SLIM_CONFIG_USE_TPLUGINMANAGER		*/

