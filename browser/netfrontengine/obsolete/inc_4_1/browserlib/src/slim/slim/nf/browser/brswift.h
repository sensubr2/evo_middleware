/*
	brswift.h
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_NF_BROWSER_SWIFTNAVI_H
#define SLIM_NF_BROWSER_SWIFTNAVI_H

#include <slim/libwww.h>

SLIM_BEGIN_C_LINKAGE

typedef struct TSwiftNaviSetting_ TSwiftNaviSetting;
typedef struct TSwiftNaviContext_ TSwiftNaviContext;
typedef slim_opaque TSwiftNaviTimerEngine;
typedef slim_opaque TSwiftNaviTimerID;
typedef slim_opaque TSwiftNaviTimerArg;
typedef void (*TSwiftNaviTimerArg_TimerProc)(TSwiftNaviTimerArg);
typedef TSwiftNaviTimerID (*TSwiftNaviTimerEngine_SetTimerProc)(TSwiftNaviTimerEngine in_engine, slim_int in_hz, void (*in_proc)(TSwiftNaviTimerArg), TSwiftNaviTimerArg in_arg);
typedef void (*TSwiftNaviTimerEngine_KillTimerProc)(TSwiftNaviTimerEngine in_engine, TSwiftNaviTimerID in_id);
typedef slim_bool (*TBrowserWindow_SwiftNavi_NotifyStartScrollProc)(TBrowserWindow *in_window);
typedef slim_bool (*TBrowserWindow_SwiftNavi_NotifyScrollProc)(TBrowserWindow *in_window, slim_int in_dx, slim_int in_dy);
typedef void (*TBrowserWindow_SwiftNavi_NotifyEndScrollProc)(TBrowserWindow *in_window);

struct TSwiftNaviSetting_ {
	slim_int fFirstVelocity; /* (percent for first acceleration) */
	slim_int fFriction;  /* (percent for the velocity / cycle) */
	slim_int fProcessCycle; /* (ms) */
	slim_int fMinTimerCycle; /* (ms) */
	TSwiftNaviTimerEngine fTimerEngine;
	TSwiftNaviTimerEngine_SetTimerProc fSetTimerProc;
	TSwiftNaviTimerEngine_KillTimerProc fKillTimerProc;
	TBrowserWindow_SwiftNavi_NotifyScrollProc fNotifyScrollProc;
	TBrowserWindow_SwiftNavi_NotifyStartScrollProc fNotifyStartProc;
	TBrowserWindow_SwiftNavi_NotifyEndScrollProc fNotifyEndProc;
};

struct TSwiftNaviContext_ {
	TSwiftNaviSetting *fSetting;
	TSwiftNaviTimerID fTimerID;
	TBrowserWindow *fWindow;
	slim_int fVX, fVY, fAX, fAY; /* /100 (pixel) */
	slim_int fSurplusX, fSurplusY; /* /100 (pixel), < 100 */
	slim_int fNextProcessTick;
};

/* API */
/* SwiftNaviSetting */
SLIM_API slim_bool TSwiftNaviSetting_Initialize(TSwiftNaviSetting *self, TSwiftNaviTimerEngine in_engine, TSwiftNaviTimerEngine_SetTimerProc in_set_proc, TSwiftNaviTimerEngine_KillTimerProc in_kill_proc);
SLIM_API void TSwiftNaviSetting_Finalize(TSwiftNaviSetting *self);
SLIM_API TBrowserWindow_SwiftNavi_NotifyStartScrollProc TSwiftNaviSetting_SetNotifyStartScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyStartScrollProc in_start_proc);
SLIM_API TBrowserWindow_SwiftNavi_NotifyScrollProc TSwiftNaviSetting_SetNotifyScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyScrollProc in_notify_proc);
SLIM_API TBrowserWindow_SwiftNavi_NotifyEndScrollProc TSwiftNaviSetting_SetNotifyEndScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyEndScrollProc in_end_proc);
SLIM_API slim_int TSwiftNaviSetting_SetFirstVelocity(TSwiftNaviSetting *self, slim_int in_fv);
SLIM_API slim_int TSwiftNaviSetting_SetFriction(TSwiftNaviSetting *self, slim_int in_friction);
SLIM_API slim_int TSwiftNaviSetting_SetProcessCycle(TSwiftNaviSetting *self, slim_int in_cycle);

/* SwiftNaviContext */
SLIM_API slim_bool TSwiftNaviContext_Initialize(TSwiftNaviContext *self, TSwiftNaviSetting *in_setting);
SLIM_API void TSwiftNaviContext_Finalize(TSwiftNaviContext *self);
SLIM_API slim_bool TSwiftNaviContext_Accelerate(TSwiftNaviContext *self, TBrowserWindow *in_window, slim_int in_ax, slim_int in_ay);
SLIM_API void TSwiftNaviContext_Brake(TSwiftNaviContext *self);
SLIM_API slim_bool TSwiftNaviContext_IsActive(TSwiftNaviContext *self);


SLIM_END_C_LINKAGE

#endif /* SLIM_NF_BROWSER_SWIFTNAVI_H */
