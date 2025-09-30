/*
	eblprivate.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef _EBL_PRIVATE_H_
#define _EBL_PRIVATE_H_

#ifdef __cplusplus
extern "C" 
{
#endif

#include "ebl.h"
#include "eblglue.h"
#include <slim/package/libbrow/brwlib.h>
/*#include "eblprivate.h"*/
#include "eblskinconverter.h"

#ifdef SLIM_CONFIG_MOD_MEMORY
#include <slim/tank/tmemory.h>
#endif
#ifdef SLIM_CONFIG_USE_SVG
#include <slim/www/ml/svg/svgnpp.h>
#endif

typedef EBLObject hEBLBookmark;
typedef EBLObject hEBLCategory;
typedef EBLObject hEBLBookmarkManager;

#ifdef EBL_USE_SECUREFILE_MANAGER
typedef EBLObject hEBLSecureFile;
typedef EBLObject hEBLSecureFileManager;
#endif

typedef EBLObject hEBLSettingsManager;
typedef EBLObject hEBLDownloader;
typedef EBLObject hEBLSchemeManager;

/* intern EBL related macros */
#define EBL_C_TIMERS_COUNT						1
#define EBL_C_TIMERS_VALID_OFFSET				1
#define EBL_C_BOOKMARK_MAX_CATEGORIES_DEFAULT	3
#define EBL_C_BOOKMARK_MAX_DEFAULT				5
#define EBL_C_MAX_MOUSECURSORS					4
#ifdef STB_PATCHES_138
#define EBL_C_MAX_HISTORY_ITEMS_DEFAULT			10
#endif /* STB_PATCHES_138 */

/* swift/navi related macros */
#define EBL_C_SWIFTNAVI_DEFAULT_PROCESSCYCLE	100
#define EBL_C_SWIFTNAVI_DEFAULT_FIRST_VELOCITY	30
#define EBL_C_SWIFTNAVI_DEFAULT_FRICTION		15
#define EBL_C_SWIFTNAVI_DEFAULT_START_MOVE_PIX	4
#define EBL_C_SWIFTNAVI_DEFAULT_ACCELERATE_LIMIT	20
#define EBL_C_SWIFTNAVI_DEFAULT_SMARTNAVI_START_TIME	300

#define EBL_USE_HARDCODED_CERTIFICATES

struct CBrowserTimerItem {
	BrowserTimer_TimerProc fCallback;
	slim_opaque fArg;
};

#ifdef EBL_USE_JAVASCRIPT_EXT

#include "ebljsext.h"

struct TNF3JSExtClass_ {
	TJSObjectClass			fObjectClass;
	TJSObjectClass			fObjectPrototypeClass;
	slim_char*				fClassName;
	TJSDelayCConsObject		fDelayCConsObject;
	slim_int				fDelayCCodeObjectCount;
	TJSDelayCCodeObject*	fDelayCCodeObject;
};
typedef struct TNF3JSExtClass_ TNF3JSExtClass;

struct TNF3JSExtClassFactory_
{
	slim_int fClassCount;
	TNF3JSExtClass* fClassArray;
	
	slim_char* fRelationships;
};
typedef struct TNF3JSExtClassFactory_ TNF3JSExtClassFactory;

TNF3JSExtClassFactory* GetNF3JSExtClassFactory(TJSClass *in_class);
slim_bool EBL_JSExt_initialize(hEBL self, void* in_arg, const sEBLJSExtUserClassFactory* in_jsClassSet,const slim_char* in_relationships);
void EBL_JSExt_finalize(hEBL self);
void EBL_StartJSExtCommand(TBrowserPane* self);
#endif


typedef slim_bool (*EBL_ExIMEStartProc)(hEBL self, sEBLFepParam *in_param);
typedef void (*EBL_ExIMEAbortProc)(hEBL self);

typedef TSpecList EBLList;

void EBLList_initialize(EBLList* self, slim_int in_itemsize);
void EBLList_finalize(EBLList* self);
void EBLList_remove(EBLList* self, slim_pix pix);
slim_pix EBLList_first(EBLList* self);
slim_pix EBLList_last(EBLList* self);
void EBLList_getItem(EBLList* self, slim_pix pix, void* p);
slim_pix EBLList_nth(EBLList* self, slim_int n);
slim_pix EBLList_next(EBLList* self, slim_pix pix);
slim_pix EBLList_prev(EBLList* self, slim_pix pix);
slim_int EBLList_order(EBLList* self, slim_pix pix);
slim_bool EBLList_isEmpty(EBLList* self);
slim_pix EBLList_append(EBLList* self, void* item);
slim_pix EBLList_prepend(EBLList* self, void* item);
slim_int EBLList_length(EBLList* self);
void EBLList_chainFirst(EBLList* self, slim_pix item);
slim_pix EBLList_findItem(EBLList* self, slim_pix in_id, TBrowserVisitEntry* out_entry);
void EBLList_removeAll(TBrowserVisit* self); 
void EBLList_removeHistoryItem(TBrowserVisit* self, slim_pix pix);

struct sEBLPanel_
{
	TBrowserWindow							*bw;
	TBrowserCompo							browserPanel;
	TWnd									m_window;
	hEBL								ebl;
	slim_pix								pix;
	slim_int								currentbookmarkhistoryid;
	slim_bool								presentinbookmarkhistory;
	slim_int								currentProgress;
	slim_bool								fAlreadySthOpened;
	slim_bool                               fIsFullscreen;
#ifdef EBL_USE_PAN_ZOOM
	slim_bool								fPanZoomMode;
	slim_int								fPanZoomMinPercentage;
	TRect									fPanZoomRect;
	slim_int								fPanZoomStepSize;
	slim_bool								fOriginal;
	slim_int								fNumerator;
	slim_int								fDenominator;
	slim_int								fDocWidth, fDocHeight;
	slim_bool								fScrollRequested;
	slim_bool								fScrollRequestedWithRect;
	TRect									fRequestRect;
	slim_int								fScrollX, fScrollY;
	slim_bool								fZoomed;
	slim_int								fNumeratorZoomed;
	slim_int								fDenominatorZoomed;
#endif
	slim_int								fCurrentZoom;
	slim_int								fCurrentZoomDenom;

	TString									lastURLByUser;
	slim_bool								fPaneFirstOpen;

	slim_bool								fFixedWindowMode;
	slim_int								fVirtualWidth;
	slim_int								fVirtualHeight;
#ifdef EBL_USE_EVENTLISTENER
	TAWSEventListener						fAWSEventListenerMouse;
	TAWSEventListener						fAWSEventListenerKey;
#endif
	slim_int								fCurrentWrapMode;
	slim_int								fCurrentFontSizeId;
	slim_int								fCurrentAutoDetect;
#ifdef SLIM_CONFIG_USE_WIDGET
	slim_int								fPaneType;
	slim_int								fNodeID;	/* WMStorage node id related to the opened widget */	
	slim_int								fStatus;	/* current display mode */
	slim_int								fMinHeight;
	slim_int								fMinWidth;
	slim_int								fMaxHeight;
	slim_int								fMaxWidth;
	slim_opaque								*fJilCameraContext;
	slim_opaque								*fUiManager;
	TRect                                   fWidgetRect;
#endif
};
typedef struct sEBLPanel_ sEBLPanel;


struct sEBL_
{
	sEBLEnvironmentPrefs					envSettings;
	EBL_onSetTimerType							settimerproc;
	void*									settimerprocarg;
	slim_int								fSaveProgress;
	EBL_onFreeType							freeproc;
	EBL_onMallocType						mallocproc;
	EBL_onReallocType						reallocproc;
	EBL_onCommandType						precallback;
	EBL_onCommandType						postcallback;
	void*									callback_arg;
	EBL_onUIUpdateType						uiproc;
	void*									uiproc_arg;

	EBL_onFocusInfoType						focusinfoproc;
	void*									focusinfoproc_arg;

	EBL_onScrollInfoType					scrollinfoproc;
	void*									scrollinfoproc_arg;

	EBL_onVirtualPointerStateInfoType		virtualpointerproc;
	void*									virtualpointerproc_arg;

	EBL_onSetMouseCursorType				setmousecursorproc;
	void*									setmousecursorproc_arg;

	EBL_onRecoverMemoryType				recoveryproc;
	void*									recoveryproc_arg;
	hEBLPanel								currentpanel;

	TBrowserLib								*browserLib;

	void*									fBrowserHeap;
	slim_bool								fHeapAllocated;

	EBLList									fEBLEventQueueList;
	EBLList									fEBLPanelList;

	EBL_onTextInputType						texteditorproc;
	void*									texteditorproc_arg;
	TWnd									textControl;
	slim_int								fTextBoxLimitLength;

	EBL_onWMLButtonsType					wmlbuttonsproc;
	void*									wmlbuttonsproc_arg;
	slim_int								fWMLButtonsCount;

	EBL_onFileControlBrowseType				filecontrolbrowseproc;
	void*									filecontrolbrowseproc_arg;

	slim_int								fEBLState;

#ifdef EBL_USE_SECUREFILE_MANAGER
    hEBLSecureFileManager					fSecureFileManager;
#endif
#ifdef EBL_USE_BOOKMARK_MANAGER
    hEBLBookmarkManager						fBookmarkManager;
#endif

#ifdef STB_PATCHES_138
#ifdef EZB_USE_HISTORY_MANAGER
	hEZHistoryManager						fHistoryManager;
#endif /*EZB_USE_HISTORY_MANAGER*/
#endif /*STB_PATCHES_138*/

#ifdef EBL_USE_SETTINGS_MANAGER
	hEBLSettingsManager						fSettingsManager;
#endif
#ifdef EBL_USE_DOWNLOADER
	hEBLDownloader							fDownloader;
#endif
#ifdef EBL_USE_SCHEMEMANAGER
	hEBLSchemeManager						fSchemeManager;
#endif
#ifdef EBL_USE_VISUAL_BOOKMARK_MANAGER
	hEBLVisualBookmarkManager				fVisualBookmarkManager;
#endif
#ifdef EBL_USE_PAN_ZOOM
	slim_bool								fPanZoomMode;
	TRect									fHollowRect;
#endif

#ifdef SLIM_CONFIG_USE_WEBDATA_MANAGER
	TWebDataManager							fWebDataManager;
#endif

#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
	slim_opaque fTpluginMgr;
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	TPtrList	fWindow3PNList;
	TPtrList 	fClientList;
	TString 	fHeader;
	THTTPChannelClass *fChannelClass;
#endif

	slim_bool								fWirelessProfile;
	slim_bool								fUpdateURLTitle;

	TFocusHandler							fFocusHandlerForSearch;
	TFocusHandler							fFocusHandlerForJump;
	TFocusHandler							fFocusHandlerForScroll;
	TFocusHandler							fFocusHandlerForDesktop;

	TWave fWave;
	TPWSEmbedInterface						fEmbedIF;
	TPWSInterface							fPWSInterface;
	TFontDatabase							fFontDatabase;
	TMouseCursor							fDefaultCursor0;
	TMouseCursor							fDefaultCursor1;
	TMouseCursor							*fCursors[EBL_C_MAX_MOUSECURSORS];
	TWavePWSContext							*fWavePWSContext;
	slim_opaque								fWaveClassContext[WAVE_CLASSCONTEXTS_PWS];
	EBL_onScrollPositionType				fScrollPositionProc;

	slim_int								fPixelMapType;
	slim_int								fPixelMapTypeA;
	slim_bool								fIsQuit;
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_handle								fAppMgr;
#endif
	slim_opaque								fUserData;
	/*slim_int								fDefaultMarqueeScrollAmount;*/
	TUIEventHandler							*fUIEventHandler;

#ifdef EBL_USE_SKINCONVERTER
	sEBLSkinConverter						*fSkinConverter;
#endif

	TWavePWSContext *(*fWavePWSContextNewProc)(hEBL self,
											   TPWSInterface *inout_awsif,
											   TPWSEmbedInterface *inout_embedif);
	void (*fWavePWSContextDeleteProc)(hEBL self, TWavePWSContext *in_ctx,
									  TPWSInterface *inout_awsif,
								  	  TPWSEmbedInterface *inout_embedif);

#ifdef EBL_USE_DRAWATONCE
	slim_bool		fFlushPaint;
#endif

#ifdef EBL_USE_JAVASCRIPT_EXT
	void*							fJSExtArg;
	TNF3JSExtClassFactory			fNF3JSExtClassFactory;
	sEBLJSExtUserClassFactory*		fJSExtUserClassFactory;
	sEBLJSExtMethodParams			fJSExtMethodParams;
	slim_int						fJSExtMethodMaxParams;
	slim_bool						fUserRegisteredExtClass;
	sEBLJSExtMethodParam				fRetValue;
	slim_bool						fRetValueSet;
	TJSString						fRetString;
#endif
	slim_bool iIsMemmapOptional;

#ifdef SLIM_CONFIG_USE_SVG
	TNFSVGPluginPref				fSVGPref;
	TNFTextDraw						fSVGTextDraw;
#endif
	
#ifdef BROWSERLIB_CONFIG_USE_SWIFTNAVI
	EBLSwiftNaviType				fSwiftNaviType;
	slim_bool						fSwiftActive;
	slim_int						swiftX;
	slim_int						swiftY;
	slim_int						fStartMovePix;
	slim_int						fAcclerateLimit;

	slim_int						fSmartNaviTickTime;
	slim_int						fSmartNaviStartTime;

	slim_int						fSmoothDragStartX;
	slim_int						fSmoothDragStartY;
	slim_int						fSmoothDragDestX;
	slim_int						fSmoothDragDestY;
	slim_bool						fSmoothDragActive;
#endif
	slim_int                        fIniState;
#ifdef MEMORY_CRISIS_STB_PATCHES
	EBLADVTOOLFLAG                  fAdvToolFlag;
#endif
#ifdef STB_PATCHES_099
#ifdef EZB_USE_NUMPAD_ENTRY
	EBL_CB_drawafterfocusoutline			fDrawAfterFocusOutlineproc;
#endif
#endif
};
typedef struct sEBL_ sEBL;

/*!
 * \brief Register SecureFileManager.
 *
 * This function registers the securefilemanager.
 * Additional all files which are managed by the securefilemanager,
 * will be checked.
 *
 * \param self EBL instance 
 * \param in_securefilemanager 
 * \return success
 */
#ifdef EBL_USE_SECUREFILE_MANAGER
slim_bool EBL_setSecureFileManager(hEBL self,
								hEBLSecureFileManager in_securefilemanager);
#endif
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
/*void		StandardBrowser_EventTidyProc(TApplicationClass *in_class, TApplicationEvent *in_event);*/
/*slim_bool	StandardBrowser_EventProc(TAppBrowser in_app, TApplicationEvent *in_event);*/
slim_int StandardBrowser_CommandProc(slim_opaque in_user_data, TBrowserCommand *in_cmd, TBrowserReply *inout_reply);
slim_bool Standard3PNPolling_Initialize( slim_opaque self ); 
void Standard3PNPolling_Finalize(slim_opaque self);
void
TApp3PNPolling_Delete_PollingClient(slim_opaque self, slim_pix in_pix);
slim_int
TApp3PNPolling_Progress(slim_opaque self, slim_int in_flag);
slim_bool
StandardBrowser_3PN_Multi_CheckCancelURL(slim_opaque self, TURLString in_url);
slim_bool
StandardBrowser_3PN_Multi_CheckSameURL(slim_opaque self, TURLString in_url);
#endif
void EBLPorting_initialize(void* pd);
void EBLPorting_finalize(void* pd);

slim_int calculateAlignedBufferLen(slim_int in_len);

void EBL_setTimer(TBrowserLib *in_self, slim_int in_timeout,
					   slim_opaque in_arg);
slim_bool EBL_killTimer(TBrowserTimerImpl *in_self,
							 TBrowserTimer in_timer);
slim_int EBL_coreCommandHandler(TBrowserCommandHandler *in_self,
									 TBrowserCommand *in_cmd,
									 TBrowserReply *in_reply);
slim_int EBL_preProgress(TBrowserMain *in_self);
slim_int EBL_postProgress(TBrowserMain *in_self);
void EBL_RecoverMemory(TBrowserMain *in_self, slim_int in_flag);
slim_word EBL_newTimer(sEBL* iself,BrowserTimer_TimerProc in_proc,
							slim_opaque in_arg);
void EBL_deleteTimer(sEBL* iself,slim_word id);

void EBLPanel_updateButtons(hEBLPanel self);
EBL_onUIUpdateType EBL_getUIControlProc(hEBL self);
void* EBL_getUIControlProcArg(hEBL self);

void EBL_postEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
						slim_int fKeyCode, slim_int fKeyChar,
						slim_int fModifiers, slim_int fArg);

void EBL_sendEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
						slim_int fKeyCode, slim_int fKeyChar,
						slim_int fModifiers, slim_int fArg);

void waveGetPixelMapTypePeer(void *in_context, slim_int *out_type,
							 slim_int *out_type_alpha);
void TWindowCompo_SetFocusHandlerType(TWnd self, slim_bool in_is4way);

slim_int EBLPanel_getPanelIndex(hEBLPanel self);
void EBLPanel_setHistoryBookmarkID(hEBLPanel self, slim_int in_id,
								   slim_bool in_present);

void TWindowCompo_SetFileControlBrowseProc(TWnd self,
										   WindowCompo_FileControlBrowseProc
																	 in_proc,
										   slim_opaque in_arg);
slim_bool EBL_FileUploadCheckSpecialFile(TPageDepot *self,
											 slim_char *in_FullPathName,
											 slim_int in_FullPathNameLen);

slim_bool TWindowCompo_SetFileControlFileName(TWnd self,
											  TAWSControl in_filectrl,
											  slim_char *in_name,
											  slim_int in_name_len,
											  slim_char *in_file,
											  slim_int in_len,
											  slim_char *in_mimetype,
											  slim_int in_mimetype_len);

void BrowserLib_WakeUpCallback(slim_opaque in_aux);

void EBLPanel_updatePanZoom(hEBLPanel self);
void EBLPanel_updatePanZoomWithRect(hEBLPanel self);
void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom,
							 TRect* in_rect);
void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom,
							 TRect* in_rect);
slim_bool EBL_onKeyPressPanZoom(hEBL self, slim_word keycode);

void EBL_focusinfo(hEBL self, TBrowserWindow *in_bw, 
						slim_int in_val);

slim_int EBL_readEnvFromIniFile(hEBL self, sEBLEnvironmentPrefs *in_envPrefs);

slim_char* EBL_strstr(const slim_char * str1, const slim_char * str2);

#ifdef EBL_USE_PAN_ZOOM
/*!
 * \param self EBLPanel instance
 * \param in_panzoom sets the Pan&Zoom mode
 * \param in_minpercentage sets the minimum magnification
 *		for the panel
 */
void EBLPanel_setPanZoom(hEBLPanel self, slim_bool in_panzoom,
						 slim_int in_minpercentage,
						 slim_int in_stepsize);

/*!
 * \param self EBLPanel instance
 *
 * \return slim_true, if PanZoom is activated, slim_false otherwise
 */
slim_bool EBLPanel_getPanZoom(hEBLPanel self);

/*!
 * Retrieves the info about Pan&Zoom feature
 *
 * \param self EBL instance
 * \param out_rect rectangle to draw
 *
 * \return slim_true if the rect should be drawn
 */
slim_bool EBL_getPanZoomInfo(hEBL self, TRect* out_rect);

/*@{*/

#endif
/*!
 * \name Visual Bookmarks
 * <b>Description:</b>
 */
/*@{*/
#ifdef EBL_USE_VISUAL_BOOKMARK_MANAGER
void EBL_VisualBookmarks_reactOnKeypress(hEBL self,
											  slim_int in_keypress,
											  sEBLVisualBookmarks* inout_snapshot
											  );
void EBL_VisualBookmarks_getSnapshot(hEBL self,
										  sEBLVisualBookmarks* inout_snapshot,
										  slim_int in_category);
#endif

#ifdef EBL_USE_DRAWATONCE
void EBL_SyncCommand(TBrowser* self, TBrowserCommand* in_command);
void ForceToReFlush(hEBL in_ebl);
#endif

slim_opaque getInstanceFrom(TOIPFAppMgr* in_mgr);
TTree* getInstanceTree(TOIPFAppMgr* in_mgr);

void EBL_GetParsedStringList(EBLList* inout_array, slim_char* in_string, slim_char in_tok);
#ifdef __cplusplus
}
#endif
#endif
