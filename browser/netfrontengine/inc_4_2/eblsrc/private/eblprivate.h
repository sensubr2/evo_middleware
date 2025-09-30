/*
	eblprivate.h
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/*!
*	\file eblprivate.h
*   \brief EBLPrivate.h 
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

#ifdef EBL_USE_JS_DEBUGGER
typedef EBLObject hEBLJSDebugger;
#endif

#ifdef SLIM_CONFIG_USE_WEBGL
typedef EBLObject hEBLWebGLManager;
#endif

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

/**
* A structure for storing browser timer and fArg
*/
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

/*!
*	\brief List initialization function
*
*	\param self EBLList instance
*	\param in_itemsize Size of an item
*/
void EBLList_initialize(EBLList* self, slim_int in_itemsize);

/*!
*	\brief Finalization function that destroys the list
*
*	\param self EBLList instance
*/
void EBLList_finalize(EBLList* self);

/*!
*	\brief Removes an item frome the list
*
*	\param self EBLList instance
*	\param pix position of the given item
*/
void EBLList_remove(EBLList* self, slim_pix pix);

/*!
*	\brief Returns a pointer to the first item on the list
*
*	\param self EBLList instance
*
*	\return pointer to the first item
*/
slim_pix EBLList_first(EBLList* self);

/*!
*	\brief Returns a pointer to the last item on the list
*
*	\param self EBLList instance
*
*	\return pointer to the last item
*/
slim_pix EBLList_last(EBLList* self);

/*!
*	\brief Retrieves given item from the list
*
*	\param self EBLList instance
*	\param pix pointer to the given item
*	\param p pointer to the copy of retrieved item
*/
void EBLList_getItem(EBLList* self, slim_pix pix, void* p);

/*!
*	\brief Returns the pix of n-th item
*
*	\param self EBLList instance
*	\param n Number of the element in the list
*
*	\return pointer to the given n-th element
*/
slim_pix EBLList_nth(EBLList* self, slim_int n);

/*!
*	\brief Returns the pix to the next element
*
*	\param self EBLList instance
*	\param pix pointer to the given item
*
*	\return pointer to the next item in the list
*/
slim_pix EBLList_next(EBLList* self, slim_pix pix);

/*!
*	\brief Returns the pix to the previous element
*
*	\param self EBLList instance
*	\param pix pointer to the given item
*
*	\return pointer to the previous item in the list
*/
slim_pix EBLList_prev(EBLList* self, slim_pix pix);

/*!
*	\brief Returns the ordinal position of the item
*
*	\param self EBLList instance
*	\param pix pointer to the given item
*
*	\return ordinal position of item or -1 on empty list or not found
*/
slim_int EBLList_order(EBLList* self, slim_pix pix);

/*!
*	\brief Checks if the list is empty
*
*	\param self EBLList instance
*
*	\return true if the list is empty, false otherwise
*/
slim_bool EBLList_isEmpty(EBLList* self);

/*!
*	\brief Appends new element to the list
*
*	\param self EBLList instance
*	\param item new element appended to the list
*
*	\return pointer to the appended element
*/
slim_pix EBLList_append(EBLList* self, void* item);

/*!
*	\brief Prepends new element to the list
*
*	\param self EBLList instance
*	\param item new element prepended to the list
*
*	\return pointer to the prepended element
*/
slim_pix EBLList_prepend(EBLList* self, void* item);

/*!
*	\brief Returns length of the list
*
*	\param self EBLList instance
*
*	\return integer value representing length
*/
slim_int EBLList_length(EBLList* self);

/*!
*	\brief Chains the item after first element
*
*	\param self EBLList instance
*	\param item element to be chained
*/
void EBLList_chainFirst(EBLList* self, slim_pix item);

/*!
*	\brief Finds item in the list
*
*	\param self EBLList instance
*	\param in_id pix of searched element
*	\param out_entry NOT USED
*
*	\return pointer to the found element or nil if not found
*/
slim_pix EBLList_findItem(EBLList* self, slim_pix in_id, TBrowserVisitEntry* out_entry);

/*!
*	\brief Removes all items from the list
*
*	\param self EBLList instance
*/
void EBLList_removeAll(TBrowserVisit* self); 

/*!
*	\brief Removes given item from the list
*
*	\param self EBLList instance
*	\param pix to be removed
*/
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
	slim_int								fPaneType;
#ifdef SLIM_CONFIG_USE_WIDGET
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
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	slim_bool								fListExists;
	TPtrList								fMPInstanceList; /*CSlimAvWmp**/ 
#endif
	slim_bool                               fCanResize;
#ifdef SLIM_CONFIG_USE_WEBGL
	EBLList								fWebGLInstanceList;
#endif
};
typedef struct sEBLPanel_ sEBLPanel;

enum {
	EBL_BROWSERCOMMAND_NOWAIT = 0,
	EBL_BROWSERCOMMAND_WAIT,
	EBL_BROWSERCOMMAND_ZAPPED
};

struct sEBL_
{
	sEBLEnvironmentPrefs					envSettings;
	EBL_onSetTimerType						settimerproc;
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

	EBL_onRecoverMemoryType					recoveryproc;
	void*									recoveryproc_arg;
	hEBLPanel								currentpanel;

	TBrowserLib								*browserLib;
	void*									fBrowserHeap;
	slim_bool								fHeapAllocated;

	EBLList									fEBLEventQueueList;
	EBLList									fEBLPanelList;
#ifdef STB_PATCHES_SOP_WHITE_LIST
	EBLList									fEBLWhiteFilesPagesList;
#endif /*STB_PATCHES_SOP_WHITE_LIST*/
#ifdef STB_PATCHES_SOP_BLACK_LIST
	EBLList									fEBLBlackFilesPagesList;
	slim_bool								fBlackListEnabled;
#endif /*STB_PATCHES_SOP_BLACK_LIST*/



#ifdef STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING
	EBLList									fEBLCookieList;
#endif /* STB_PATCHES_CISCO_CUSTOM_COOKIE_HANDLING*/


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
	slim_int								fOnlineCacheMode;
#ifdef STB_PATCHES_ONCHANGE
	slim_char*								fTempInputString;
#endif /*STB_PATCHES_ONCHANGE*/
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
#ifdef EBL_USE_MEDIAPLAYER_MANAGER
	hEBLMediaPlayerManager					fMediaPlayerManager;
#endif 
#ifdef EBL_USE_VISUAL_BOOKMARK_MANAGER
	hEBLVisualBookmarkManager				fVisualBookmarkManager;
#endif
#ifdef EBL_USE_PAN_ZOOM
	slim_bool								fPanZoomMode;
	TRect									fHollowRect;
#endif

#ifdef EBL_USE_JS_DEBUGGER
	hEBLJSDebugger							fJSDebugger;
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
	slim_opaque								fUserData;
#endif
#ifdef SLIM_CONFIG_USE_WEBGL
	slim_handle								fWebGLManager;
#endif
	/*slim_int								fDefaultMarqueeScrollAmount;*/
	TUIEventHandler							*fUIEventHandler;

#ifdef EBL_USE_SKINCONVERTER
	sEBLSkinConverter						*fSkinConverter;
#endif

#ifdef EBL_USE_GEOLOCATION_MANAGER
	hEBLGeolocationManager					fGeolocationManager;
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
	slim_int fWaitingBrowserCommandStatus;
	TBrowserCommand fWaitingBrowserCommand;

#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
    slim_bool								fErrorPage;
#endif /*STB_PATCHES_DISABLE_HISTORY_BLACK_LIST*/

};
typedef struct sEBL_ sEBL;

/*!
 * \brief Register SecureFileManager.
 *
 * This function registers the securefilemanager.
 * Additionally all files which are managed by the securefilemanager,
 * will be checked.
 *
 * \param self EBL instance 
 * \param in_securefilemanager 
 *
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

/*!
*	\brief EMPTY BODY
*/
void EBLPorting_finalize(void* pd);

/*!
*	\brief Calculates length of the aligned buffer
*
*	\param in_len base length
*
*	\return calculated length
*/
slim_int calculateAlignedBufferLen(slim_int in_len);

/*!
*	\brief Sets the timer
*
*	\param in_self TBrowserLib pointer
*	\param in_timeout timer timeout
*	\param in_arg EBL handle
*/
void EBL_setTimer(TBrowserLib *in_self, slim_int in_timeout,
					   slim_opaque in_arg);
					   
/*!
*	\brief NO DEFINITION
*/
slim_bool EBL_killTimer(TBrowserTimerImpl *in_self,
							 TBrowserTimer in_timer);

/*!
*	\brief Handles core commands
*
*	\param in_self pointer to TBrowserCommandHandler
*	\param in_cmd pointer to browser command
*	\param in_reply pointer to the reply
*
*	\return appropriate status integer value
*/ 
slim_int EBL_coreCommandHandler(TBrowserCommandHandler *in_self,
									 TBrowserCommand *in_cmd,
									 TBrowserReply *in_reply);

/*!
*	\brief Progress preparation function
*
*	This function is used internally in the initialization
*	of EBL 
*
*	\param in_self pointer to TBrowserMain
*
*	\return integer value
*/ 
slim_int EBL_preProgress(TBrowserMain *in_self);

/*!
*	\brief Progress preparation function
*
*	This function is used internally in the initialization
*	of EBL 
*
*	\param in_self pointer to TBrowserMain
*
*	\return integer value
*/ 
slim_int EBL_postProgress(TBrowserMain *in_self);

/*!
*	\brief Recovers memory using EBL_onRecoverMemoryType callback
*
*	This function is used internally in the initialization
*	of EBL 
*
*	\param in_self pointer to TBrowserMain
*	\param in_flag source of the memory shortage
*/ 
void EBL_RecoverMemory(TBrowserMain *in_self, slim_int in_flag);

/*!
*	\brief NO DEFINITION
*/
slim_word EBL_newTimer(sEBL* iself,BrowserTimer_TimerProc in_proc,
							slim_opaque in_arg);

/*!
*	\brief NO DEFINITION
*/
void EBL_deleteTimer(sEBL* iself,slim_word id);

/*!
*	\brief Updates buttons
*
*	\param self EBLPanel instance
*/ 
void EBLPanel_updateButtons(hEBLPanel self);

/*!
*	\brief Returns callback to control the UI
*
*	\param self EBL instance
*
*	\return callback handle
*/ 
EBL_onUIUpdateType EBL_getUIControlProc(hEBL self);

/*!
*	\brief Returns parameter passed during callback registration
*
*	\param self EBL instance
*
*	\return void pointer
*/ 
void* EBL_getUIControlProcArg(hEBL self);

/*!
*	\brief Creates and appends the event with given parameters to EBLList
*
*	\param self EBL instance
*	\param fID 
*	\param fX 
*	\param fY 
*	\param fKeyCode 
*	\param fKeyChar 
*	\param fModifiers 
*	\param fArg 
*/ 
void EBL_postEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
						slim_int fKeyCode, slim_int fKeyChar,
						slim_int fModifiers, slim_int fArg);

/*!
*	\brief Sends the event with given parameters
*
*	\param self EBL instance
*	\param fID 
*	\param fX 
*	\param fY 
*	\param fKeyCode 
*	\param fKeyChar 
*	\param fModifiers 
*	\param fArg 
*/ 
void EBL_sendEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
						slim_int fKeyCode, slim_int fKeyChar,
						slim_int fModifiers, slim_int fArg);

/*!
*	\brief Returns wave pixel types
*
*	\param in_context platform dependent
*	\param out_type pixel type
*	\param out_type_alpha alpha pixel type
*/ 
void waveGetPixelMapTypePeer(void *in_context, slim_int *out_type,
							 slim_int *out_type_alpha);
							 
/*!
*	\brief NO DEFINITION
*/
void TWindowCompo_SetFocusHandlerType(TWnd self, slim_bool in_is4way);

/*!
*	\brief Returns panel index
*
*	\param self EBLPanel instance
*/ 
slim_int EBLPanel_getPanelIndex(hEBLPanel self);

/*!
*	\brief Sets current bookmark history ID to given ID
*
*	\param self EBLPanel instance
*	\param in_id given ID
*	\param in_present present or not in bookmark history
*/ 
void EBLPanel_setHistoryBookmarkID(hEBLPanel self, slim_int in_id,
								   slim_bool in_present);

/*!
*	\brief Sets file control process
*
*	\param self TWnd instance
*	\param in_proc file control process
*	\param in_arg file control argument
*/ 
void TWindowCompo_SetFileControlBrowseProc(TWnd self,
										   WindowCompo_FileControlBrowseProc
																	 in_proc,
										   slim_opaque in_arg);
										   
/*!
*	\brief Effectively does NOTHING
*
*	\param self TPageDepot instance
*	\param in_FullPathName string with path name
*	\param in_FullPathNameLen path name length
*
*	\return TRUE
*/ 				   
slim_bool EBL_FileUploadCheckSpecialFile(TPageDepot *self,
											 slim_char *in_FullPathName,
											 slim_int in_FullPathNameLen);

/*!
*	\brief Sets a name of file control
*
*	\param self TWnd instance
*	\param in_filectrl input filename
*	\param in_name left for compatibility between AWS compo and PWS compo
*	\param in_name_len left for compatibility between AWS compo and PWS compo
*	\param in_file new file name
*	\param in_len new file name legth
*	\param in_mimetype new file mime type
*	\param in_mimetype_len new file mime type length
*
*	\return slim_true on success
*/ 				
slim_bool TWindowCompo_SetFileControlFileName(TWnd self,
											  TAWSControl in_filectrl,
											  slim_char *in_name,
											  slim_int in_name_len,
											  slim_char *in_file,
											  slim_int in_len,
											  slim_char *in_mimetype,
											  slim_int in_mimetype_len);

/*!
*	\brief Callback to wake up
*
*	\param in_aux browser library handle
*/
void BrowserLib_WakeUpCallback(slim_opaque in_aux);

/*!
*	\brief Updates zoom panning
*
*	\param self EBLPanel instance
*/
void EBLPanel_updatePanZoom(hEBLPanel self);

/*!
*	\brief Updates rectanglar zoom panning
*
*	\param self EBLPanel instance
*/
void EBLPanel_updatePanZoomWithRect(hEBLPanel self);

/*!
*	\brief Updates zoom panning
*
*	\param in_panzoom whether panning should be set on or off
*	\param in_rect zooming rectangle to be set
*/
void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom,
							 TRect* in_rect);
void EBL_setPanZoomInfo(hEBL self, slim_bool in_panzoom,
							 TRect* in_rect);

/*!
*	\brief Called when arrows are used to pan zoom
*
*	\param self EBL instance
*	\param keycode code of the key that's pressed
*
*	\return if pan zoom is not used false is returned
*/
slim_bool EBL_onKeyPressPanZoom(hEBL self, slim_word keycode);

/*!
*	\brief NO DEFINITION
*/
void EBL_focusinfo(hEBL self, TBrowserWindow *in_bw, 
						slim_int in_val);

/*!
*	\brief Reads environment preferences from a given file
*
*	\param self EBL instance
*	\param pointer to structure - ini file containing
*			URL and title
*
*	\return  SLIM_E_OK on success
*/
slim_int EBL_readEnvFromIniFile(hEBL self, sEBLEnvironmentPrefs *in_envPrefs);

/*!
*	\brief Searches for occurence of one string in another
*
*	\param str1 string to be scanned
*	\param str2 string containing the sequence of characters to match
*
*	\return pointer to the first occurence of second
*			string in the first one
*/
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

/*!
*	\brief NO DEFINITION
*/
void EBL_VisualBookmarks_reactOnKeypress(hEBL self,
											  slim_int in_keypress,
											  sEBLVisualBookmarks* inout_snapshot
											  );
											  
/*!
*	\brief NO DEFINITION
*/
void EBL_VisualBookmarks_getSnapshot(hEBL self,
										  sEBLVisualBookmarks* inout_snapshot,
										  slim_int in_category);
#endif

#ifdef EBL_USE_DRAWATONCE

/*!
*	\brief Forces reflush on appropriate command
*
*	\param self pointer to TBrowser
*	\param pointer to brower command
*/
void EBL_SyncCommand(TBrowser* self, TBrowserCommand* in_command);

/*!
*	\brief Forces reflush
*
*	\param in_ebl EBL instance
*/
void ForceToReFlush(hEBL in_ebl);
#endif

/*!
*	\brief Parses the string by tokens
*
*	\param inout_array EBLList pointer to which is appended
*	\param in_string parsed string
*	\param in_tok token
*/
slim_opaque getInstanceFrom(TOIPFAppMgr* in_mgr);
TTree* getInstanceTree(TOIPFAppMgr* in_mgr);

#ifdef __cplusplus
}
#endif
#endif
