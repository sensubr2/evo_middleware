/*
	svgglue.h
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#ifndef SLIM_WWW_SVG_GLUE_H
#define SLIM_WWW_SVG_GLUE_H

#include <slim/libcore.h>
#include <slim/www/ml/svg/svg.h>
#include <slim/www/ml/svg/svgplyr.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_SVG

/*
 *  NFSVGContentSource
 */

struct iTNFSVGContentSource_ {
	iTContentSource fBase;
	TContent fContent;
	TContentDeterminer fContentDeterminer;
	slim_int  fState;
	slim_bool fOwnContent;
};
typedef struct iTNFSVGContentSource_      iTNFSVGContentSource;
typedef struct iTNFSVGContentSource_     **TNFSVGContentSource;

struct TNFSVGContentSourceClass_ {
	TContentSourceClass fBase;
	TContentClass *fContentClass;
	slim_int fNumInstances;
};
typedef struct  TNFSVGContentSourceClass_  TNFSVGContentSourceClass;

slim_bool NFSVGContentSource_Initialize(TNFSVGContentSourceClass* in_cls, TContentClass *fContentClass);
void     NFSVGContentSource_Finalize(TNFSVGContentSourceClass* in_cls);
TNFSVGContentSource  NFSVGContentSource_New(TNFSVGContentSourceClass* in_cls, TContent in_content);
TNFSVGContentSource NFSVGContentSource_NewMessage(TNFSVGContentSourceClass* in_cls, TSVGPlayer *in_player, TSVGMessageItem_RequestURL *in_msg);
void TNFSVGContentSource_SetOwnContent(TNFSVGContentSource self, slim_bool in_own);
TContent TNFSVGContentSource_Content(TNFSVGContentSource src);

/*
 * utility
 */
void WWWImage_SVGInitialize(TWWWImageClass* in_class, TWWWPixelMapClassPool *in_pool, slim_int in_screen_type);

/*
 *
 */
struct TNFSVGPref_ {
	slim_bool fRestrictScroll;
};
typedef struct TNFSVGPref_ TNFSVGPref;

/*
 * TNFSVGPlayerClass
 */
typedef struct TNFSVGPlayer_      TNFSVGPlayer;
typedef struct TNFSVGPlayerClass_ TNFSVGPlayerClass;

typedef void     (*TNFSVGPlayer_SetURLProc)(TNFSVGPlayer *self, TFixedString in_url, TFixedString in_target);
typedef slim_int (*TNFSVGPlayer_HandleUIEventProc)(TNFSVGPlayer *self, TSVGUIEvent* in_evt);

struct TNFSVGPlayerClass_ {
	TNFSVGContentSourceClass fNFSVGContentSourceClass;
	TSVGPlayerClass *fSVGPlayerClass;
	TWWWPixelMapClassPool *fWWWPixelMapClassPool;
	TNFSVGPref fPref;
	/* interface */
	TNFSVGPlayer_SetURLProc fSetURLProc;
	TNFSVGPlayer_HandleUIEventProc fHandleUIEventProc;
};

slim_int NFSVGPlayer_Initialize(TNFSVGPlayerClass *self, TWWWPixelMapClassPool *in_www_pixel_map_class_pool, TContentClass *in_content_class, TSVGTextDraw* in_draw);
void     NFSVGPlayer_Finalize(TNFSVGPlayerClass *self);
#define  NFSVGPlayer_Instances(self) SVGPlayer_Instances((self)->fSVGPlayerClass)

/* default method implementation */
slim_int TNFSVGPlayer_HandleUIEventBase(TNFSVGPlayer *base, TSVGUIEvent* in_evt);

/*
 * TSVGPlayerTime
 */
enum {
	SLIM_SVG_PLAYER_TIME_RUNNING,
	SLIM_SVG_PLAYER_TIME_PAUSED,
	SLIM_SVG_PLAYER_TIMES
};

struct TSVGPlayerTime_ {
	slim_int fState;
	slim_int fDurFrame;
	slim_int fCurrent; /* current time on the content */
	slim_int fLastTick;
};
typedef struct TSVGPlayerTime_ TSVGPlayerTime;

void TSVGPlayerTime_Clear(TSVGPlayerTime* self, slim_int in_tick);
void TSVGPlayerTime_Pause(TSVGPlayerTime* self);
void TSVGPlayerTime_Run(TSVGPlayerTime* self);
slim_bool TSVGPlayerTime_IsPaused(TSVGPlayerTime* self);
void TSVGPlayerTime_ToggleRun(TSVGPlayerTime* self);
void TSVGPlayerTime_Update(TSVGPlayerTime* self, slim_int in_tick);
void TSVGPlayerTime_NextFrame(TSVGPlayerTime* self);

/*
 * TNFSVGPlayer
 */

enum {
	SLIM_NFSVG_STATE_NOT_OPEN,
	SLIM_NFSVG_STATE_READY,
	SLIM_NFSVG_STATE_PROGRESS,
	SLIM_NFSVG_STATE_MESSAGE,
	SLIM_NFSVG_STATE_VALIDATE,
	SLIM_NFSVG_STATE_CLEAR,
	SLIM_NFSVG_STATE_RENDER,
	SLIM_NFSVG_STATE_ERROR,
	SLIM_NFSVG_STATES
};

struct TNFSVGPlayer_ {
	TNFSVGPlayerClass *fClass;
	TSVGPlayer  *fSVGPlayer;
	slim_int     fScreenType;
	slim_int     fScreenWidth;
	slim_int     fScreenHeight;
	TRect        fScreenInvalRect;
	TWWWPixelMap fOffScreen;
	TRect        fViewportRect;
	TSVGPlayerTime fPlayerTime;
	slim_bool    fUsesZoomAndPan;
	TRect        fClearRect;
	slim_int     fState;
	slim_int     fProgressError;
	TMessageSlot fNotifySlot;
};

slim_bool TNFSVGPlayer_Initialize(TNFSVGPlayer *self, TNFSVGPlayerClass *in_class, slim_int in_pmtype);
void TNFSVGPlayer_Finalize(TNFSVGPlayer *self);

void TNFSVGPlayer_AddScreenInvalRect(TNFSVGPlayer* self, TRect* in_rect);
void TNFSVGPlayer_ClearScreenInvalRect(TNFSVGPlayer* self);
void TNFSVGPlayer_ScreenInvalRect(TNFSVGPlayer* self, TRect* out_rect);

#define TNFSVGPlayer_SetURL(self, in_url, in_target) ((self)->fClass->fSetURLProc)(self, in_url, in_target)
#define TNFSVGPlayer_HandleUIEvent(self, in_evt) ((self)->fClass->fHandleUIEventProc)(self, in_evt)

void TNFSVGPlayer_MarkAreaInvalid(TNFSVGPlayer *self, TRect* in_rect);
void TNFSVGPlayer_MarkWholeAreaInvalid(TNFSVGPlayer *self);

slim_int TNFSVGPlayer_Progress(TNFSVGPlayer *self);

enum {
	SLIM_NFSVG_WINDOW_FULL,
	SLIM_NFSVG_WINDOW_EMBED,
	SLIM_NFSVG_WINDOWS
};

slim_bool TNFSVGPlayer_SetWindowSize(TNFSVGPlayer *self, slim_int in_width, slim_int in_height, slim_int in_window_mode);
void TNFSVGPlayer_WindowSize(TNFSVGPlayer *self, slim_int *out_width, slim_int *out_height);
slim_bool TNFSVGPlayer_Open(TNFSVGPlayer *self, TNFSVGContentSource in_root, slim_int in_window_mode);
void TNFSVGPlayer_Close(TNFSVGPlayer *self);
slim_bool TNFSVGPlayer_IsOpen(TNFSVGPlayer *self);
slim_int TNFSVGPlayer_MakeTitle(TNFSVGPlayer *self, TString *out_str);
slim_int TNFSVGPlayer_Charset(TNFSVGPlayer *self);
slim_int TNFSVGPlayer_SetSystemLanguage(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len);
void TNFSVGPlayer_ViewportRect(TNFSVGPlayer *self, TRect *out_rect);
void TNFSVGPlayer_SetViewportRect(TNFSVGPlayer *self, TRect *in_rect);

#define TNFSVGPlayer_SetTextDC(self, dc) TSVGPlayer_SetTextDrawContext(((self)->fSVGPlayer), dc)
slim_int TNFSVGPlayer_SleepTime(TNFSVGPlayer *self);
void TNFSVGPlayer_Scroll(TNFSVGPlayer *self, slim_int in_dx, slim_int in_dy);
void TNFSVGPlayer_ScrollToRect(TNFSVGPlayer *self, TRect *in_rect);
void TNFSVGPlayer_RotateView(TNFSVGPlayer *self, slim_int in_deg);
void TNFSVGPlayer_Rotate(TNFSVGPlayer *self, slim_int in_deg, slim_int in_x, slim_int in_y);
void TNFSVGPlayer_ScaleView(TNFSVGPlayer *self, slim_int in_scale);
void TNFSVGPlayer_Scale(TNFSVGPlayer *self, slim_int in_scale, slim_int in_x, slim_int in_y);
void TNFSVGPlayer_ResetView(TNFSVGPlayer *self);

/* state controll */
void TNFSVGPlayer_Pause(TNFSVGPlayer *self);
void TNFSVGPlayer_NextFrame(TNFSVGPlayer *self);
void TNFSVGPlayer_Run(TNFSVGPlayer *self);
void TNFSVGPlayer_ToggleRun(TNFSVGPlayer* self);

#define TNFSVGPlayer_SetCurrentFocus(self, in_focus) TSVGPlayer_SetCurrentFocus((self)->fSVGPlayer, in_focus)
#define TNFSVGPlayer_CurrentFocus(self) TSVGPlayer_FindCurrentFocus((self)->fSVGPlayer)
#define TNFSVGPlayer_FirstFocus(self) TSVGPlayer_FirstFocus((self)->fSVGPlayer)
#define TNFSVGPlayer_NextFocus(self, in_focus) TSVGPlayer_FindNextFocus((self)->fSVGPlayer, in_focus)
#define TNFSVGPlayer_PrevFocus(self, in_focus) TSVGPlayer_FindPrevFocus((self)->fSVGPlayer, in_focus)
#define TNFSVGPlayer_FocusBound(self, in_focus, out_rect) TSVGPlayer_FocusBound((self)->fSVGPlayer, in_focus, out_rect)
#define TNFSVGPlayer_CurrentFocusBound(self, out_rect) TSVGPlayer_FocusBound((self)->fSVGPlayer, TNFSVGPlayer_CurrentFocus(self), out_rect)
#define TNFSVGPlayer_StartReadFocus(self, in_focus, out_read) TSVGPlayer_StartReadFocus((self)->fSVGPlayer, in_focus, out_read)
#define TNFSVGPlayer_EndReadFocus(self, in_focus, in_read) TSVGPlayer_EndReadFocus((self)->fSVGPlayer, in_focus, in_read)
#define TNFSVGPlayer_IsRendering(self) (!TRect_IsEmpty(&(self)->fClearRect))

enum {
	SLIM_NFSVG_NAV_NEXT,
	SLIM_NFSVG_NAV_PREV,
	SLIM_NFSVG_NAV_UP,
	SLIM_NFSVG_NAV_UP_RIGHT,
	SLIM_NFSVG_NAV_RIGHT,
	SLIM_NFSVG_NAV_DOWN_RIGHT,
	SLIM_NFSVG_NAV_DOWN,
	SLIM_NFSVG_NAV_DOWN_LEFT,
	SLIM_NFSVG_NAV_LEFT,
	SLIM_NFSVG_NAV_UP_LEFT,
	SLIM_NFSVG_NAVIGATIONS
};

slim_int TNFSVGPlayer_ActivateCurrentFocus(TNFSVGPlayer* self);
slim_int TNFSVGPlayer_NavigateFocus(TNFSVGPlayer *self, slim_int in_direction);
slim_int TNFSVGPlayer_ActivateAccessKey(TNFSVGPlayer *self, slim_int in_key);
slim_bool TNFSVGPlayer_HasFocus(TNFSVGPlayer* self);

slim_int TNFSVGPlayer_BeginElementById(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time);
slim_int TNFSVGPlayer_EndElementById(TNFSVGPlayer *self, slim_char *in_s, slim_int in_len, slim_int in_time);

/* notification hook */
void  NFSVGPlayer_SignalNotifyBase(slim_opaque in_env, TMessageItem* in_item);
void TNFSVGPlayer_SetNotifySlot(TNFSVGPlayer* self, MessageSlot_SignalProc in_proc, slim_opaque in_env);

/* UI Event */
slim_int TNFSVGPlayer_PostUIEvent(TNFSVGPlayer *self, TSVGUIEvent *in_evt);


#define TNFSVGPlayer_IsViewControllable(self) TSVGPlayer_IsViewControllable((self)->fSVGPlayer)
#define TNFSVGPlayer_SetUsesZoomAndPan(self, bool) ((self)->fUsesZoomAndPan = (bool))
#define TNFSVGPlayer_UsesZoomAndPan(self) ((self)->fUsesZoomAndPan)

#endif /* SLIM_CONFIG_USE_SVG */

SLIM_END_C_LINKAGE


#endif /*SLIM_WWW_SVG_GLUE_H*/
