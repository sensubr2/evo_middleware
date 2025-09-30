/*
	nf_browser_swiftnavi.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/nf/browser/brswift.h>

/* SwiftNavi default impl */
slim_bool
TBrowserPane_IsFrameSetFX(TBrowserPane *self)
{
	TBrowserPane *parent;

	parent = self->fParent;
	if (parent == slim_nil)
		return slim_false;
	/*if (parent->fContent == slim_nil)
		return slim_true;*/ /* typical frameset feature */
	if (self->fFramePix == slim_pix_nil)
		return slim_false;
	if ((self->fPaneFlag & (SLIM_PANE_HAS_OWN_SPLITTER | SLIM_PANE_PSEUDO_FRAME)) == (SLIM_PANE_HAS_OWN_SPLITTER | SLIM_PANE_PSEUDO_FRAME))
		return slim_true;
	return slim_false;
}

slim_bool
TBrowserWindow_SwiftNavi_NotifyScroll_Default(TBrowserWindow *in_window, slim_int in_dx, slim_int in_dy)
{
	TBrowserPane *pane;
	slim_int dx, dy, ox, oy;

	dx = in_dx;
	dy = in_dy;
	pane = in_window->fFocusedPane;
	if (pane == slim_nil || TBrowserPane_IsFrameSetFX(pane))
		pane = TBrowserWindow_RootPane(in_window);
	ox = pane->fPageLayout.fDisplayLeft;
	oy = pane->fPageLayout.fDisplayTop;
	TBrowser_PaneScrollBy(TBrowserWindow_Browser(in_window), pane, dx, dy);
	dx -= (pane->fPageLayout.fDisplayLeft - ox);
	dy -= (pane->fPageLayout.fDisplayTop - oy);
	return (dx != in_dx || dy != in_dy);
}

/* SwiftNavi setting API */
SLIM_API slim_bool
TSwiftNaviSetting_Initialize(TSwiftNaviSetting *self, TSwiftNaviTimerEngine in_engine, TSwiftNaviTimerEngine_SetTimerProc in_set_proc, TSwiftNaviTimerEngine_KillTimerProc in_kill_proc)
{
	SLIM_ASSERT(self != slim_nil);
	self->fFirstVelocity = 30;
	self->fFriction = 15;
	self->fProcessCycle = 100;
	self->fMinTimerCycle = 5;
	self->fTimerEngine = in_engine;
	self->fSetTimerProc = in_set_proc;
	self->fKillTimerProc = in_kill_proc;
	self->fNotifyScrollProc = TBrowserWindow_SwiftNavi_NotifyScroll_Default;
	self->fNotifyStartProc = slim_nil;
	self->fNotifyEndProc = slim_nil;
	return slim_true;
}

SLIM_API void
TSwiftNaviSetting_Finalize(TSwiftNaviSetting *self)
{
	self->fTimerEngine = slim_nil;
	self->fSetTimerProc = slim_nil;
	self->fKillTimerProc = slim_nil;
	self->fNotifyScrollProc = slim_nil;
	self->fNotifyStartProc = slim_nil;
	self->fNotifyEndProc = slim_nil;
}

SLIM_API TBrowserWindow_SwiftNavi_NotifyScrollProc
TSwiftNaviSetting_SetNotifyScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyScrollProc in_notify_proc)
{
	TBrowserWindow_SwiftNavi_NotifyScrollProc prev;

	SLIM_ASSERT(in_notify_proc != slim_nil);
	prev = self->fNotifyScrollProc;
	self->fNotifyScrollProc = in_notify_proc;
	return prev;
}

SLIM_API TBrowserWindow_SwiftNavi_NotifyStartScrollProc
TSwiftNaviSetting_SetNotifyStartScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyStartScrollProc in_start_proc)
{
	TBrowserWindow_SwiftNavi_NotifyStartScrollProc prev;

	prev = self->fNotifyStartProc;
	self->fNotifyStartProc = in_start_proc;
	return prev;
}

SLIM_API TBrowserWindow_SwiftNavi_NotifyEndScrollProc
TSwiftNaviSetting_SetNotifyEndScrollProc(TSwiftNaviSetting *self, TBrowserWindow_SwiftNavi_NotifyEndScrollProc in_end_proc)
{
	TBrowserWindow_SwiftNavi_NotifyEndScrollProc prev;

	prev = self->fNotifyEndProc;
	self->fNotifyEndProc = in_end_proc;
	return prev;
}

SLIM_API slim_int
TSwiftNaviSetting_SetFirstVelocity(TSwiftNaviSetting *self, slim_int in_fv)
{
	if (in_fv < 0)
		return SLIM_E_INVAL;
	self->fFirstVelocity = in_fv;
	return SLIM_E_OK;
}

SLIM_API slim_int
TSwiftNaviSetting_SetFriction(TSwiftNaviSetting *self, slim_int in_friction)
{
	if (in_friction < 0)
		return SLIM_E_INVAL;
	self->fFriction = in_friction;
	return SLIM_E_OK;
}

SLIM_API slim_int
TSwiftNaviSetting_SetProcessCycle(TSwiftNaviSetting *self, slim_int in_cycle)
{
	if (in_cycle <= 0)
		return SLIM_E_INVAL;
	self->fProcessCycle = in_cycle;
	return SLIM_E_OK;
}

/* SwiftNavi context */
static void TSwiftNaviContext_OnTimer(TSwiftNaviTimerArg arg);
static void TSwiftNaviContext_BrakeX(TSwiftNaviContext *self);

SLIM_API slim_bool
TSwiftNaviContext_Initialize(TSwiftNaviContext *self, TSwiftNaviSetting *in_setting)
{
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_setting != slim_nil);
	self->fSetting = in_setting;
	self->fVX = self->fVY = self->fAX = self->fAY = self->fSurplusX = self->fSurplusY = 0;
	self->fTimerID = (TSwiftNaviTimerID)0;
	return slim_true;
}

SLIM_API void
TSwiftNaviContext_Finalize(TSwiftNaviContext *self)
{
	SLIM_ASSERT(self != slim_nil);
	TSwiftNaviContext_BrakeX(self);
}

static void
TSwiftNaviContext_Brake_X(TSwiftNaviContext *self)
{
	self->fVX = self->fAX = self->fSurplusX = 0;
}

static void
TSwiftNaviContext_Brake_Y(TSwiftNaviContext *self)
{
	self->fVY = self->fAY = self->fSurplusY = 0;
}

static void
TSwiftNaviContext_KillTimer(TSwiftNaviContext *self)
{
	TSwiftNaviSetting *setting;
	setting = self->fSetting;
	if (self->fTimerID != (TSwiftNaviTimerID)0) {
		if (setting->fKillTimerProc != slim_nil) {
			(*setting->fKillTimerProc)(setting->fTimerEngine, self->fTimerID);
			self->fTimerID = (TSwiftNaviTimerID)0;
		}
	}
	SLIM_ASSERT(self->fTimerID == (TSwiftNaviTimerID)0);
}

static slim_bool
TSwiftNaviContext_SetTimer(TSwiftNaviContext *self, slim_int in_hz)
{
	TSwiftNaviSetting *setting;
	slim_int diff;
	setting = self->fSetting;

	SLIM_DP(("TSwiftNaviContext_SetTimerX() hz=%d", in_hz));
	if (self->fTimerID != (TSwiftNaviTimerID)0) {
		diff = self->fNextProcessTick - slimGetTickCount();
		if (diff <= in_hz)
			return slim_true;
		TSwiftNaviContext_KillTimer(self);
	}
	if (self->fTimerID == (TSwiftNaviTimerID)0 && setting->fSetTimerProc != slim_nil) {
		self->fTimerID = (*setting->fSetTimerProc)(setting->fTimerEngine, in_hz, TSwiftNaviContext_OnTimer, (TSwiftNaviTimerArg)self);
	}
	return (self->fTimerID != (TSwiftNaviTimerID)0);
}

static void
TSwiftNaviContext_BrakeX(TSwiftNaviContext *self)
{
	TSwiftNaviContext_Brake_X(self);
	TSwiftNaviContext_Brake_Y(self);
	TSwiftNaviContext_KillTimer(self);
	SLIM_ASSERT(!TSwiftNaviContext_IsActive(self));
}

static slim_bool
TSwiftNaviContext_Evaluate(TSwiftNaviContext *self, slim_int in_times, slim_int *out_dx, slim_int *out_dy)
{
	TSwiftNaviSetting *setting;
	slim_int dx, dy, tmp;

	SLIM_ASSERT(out_dx != slim_nil);
	SLIM_ASSERT(out_dy != slim_nil);

	dx = 0;
	dy = 0;
	setting = self->fSetting;
	while (in_times-- > 0) {
		if (self->fVX == 0 && self->fAX == 0) {
			goto eval_y;
		}
		tmp = self->fVX;
		self->fVX += self->fAX;
		if (self->fVX == 0 ||
			(tmp > 0 && self->fVX < 0) || (tmp < 0 && self->fVX > 0)) {
			/* stop */
			TSwiftNaviContext_Brake_X(self);
			goto eval_y;
		}
		self->fAX -= (self->fVX * setting->fFriction / 100);
		/* calc dx */
		tmp = self->fVX + self->fSurplusX;
		self->fSurplusX = tmp % 100;
		dx += (tmp - self->fSurplusX) / 100;
	eval_y:
		if (self->fVY == 0 && self->fAY == 0) {
			continue;
		}
		tmp = self->fVY;
		self->fVY += self->fAY;
		if (self->fVY == 0 ||
			(tmp > 0 && self->fVY < 0) || (tmp < 0 && self->fVY > 0)) {
			/* stop */
			TSwiftNaviContext_Brake_Y(self);
			continue;
		}
		self->fAY -= (self->fVY * setting->fFriction / 100);
		/* calc dy */
		tmp = self->fVY + self->fSurplusY;
		self->fSurplusY = tmp % 100;
		dy += (tmp - self->fSurplusY) / 100;
	}
	*out_dx = dx;
	*out_dy = dy;
	SLIM_DP(("TSwiftNaviContext_Evaluate() dx=%d dy=%d", dx, dy));
	return (dx != 0 || dy != 0);
}

static void
TSwiftNaviContext_OnTimer(TSwiftNaviTimerArg arg)
{
	TSwiftNaviContext *self;
	TSwiftNaviSetting *setting;
	TBrowserWindow *window;
	slim_int cur, diff, cycle, dx, dy;
	slim_bool ret;

	SLIM_ASSERT(arg != slim_nil);
	self = (TSwiftNaviContext*)arg;

	window = self->fWindow;
	setting = self->fSetting;
	ret = slim_false;
	if (!TSwiftNaviContext_IsActive(self)) {
		return;
	}
	/* active */
	cur = slimGetTickCount();
	diff = (cur - self->fNextProcessTick);
	cycle = setting->fProcessCycle;
	TSwiftNaviContext_KillTimer(self);
	if (diff < 0) {
		TSwiftNaviContext_SetTimer(self, SLIM_MAX(setting->fMinTimerCycle, cycle + diff));
		SLIM_ASSERT(self->fTimerID != (TSwiftNaviTimerID)0);
		return;
	}
	ret = TSwiftNaviContext_Evaluate(self, 1 + (diff / cycle), &dx, &dy);
	if (ret) {
		TSwiftNaviContext_SetTimer(self, cycle /*- (diff % cycle)*/);
		SLIM_ASSERT(self->fTimerID != (TSwiftNaviTimerID)0);
		self->fNextProcessTick = cur + cycle;
		if (setting->fNotifyScrollProc != slim_nil) {
			ret = (*setting->fNotifyScrollProc)(window, dx, dy);
		}
	}
	if (!ret || !TSwiftNaviContext_IsActive(self)) {
		TSwiftNaviContext_BrakeX(self);
		SLIM_ASSERT(!TSwiftNaviContext_IsActive(self));
		/* Notify end scroll */
		if (setting->fNotifyEndProc != slim_nil) {
			(*setting->fNotifyEndProc)(window);
		}
	}
}

static slim_bool
TSwiftNaviContext_AccelerateX(TSwiftNaviContext *self, TBrowserWindow *in_window, slim_int in_ax, slim_int in_ay)
{
	TSwiftNaviSetting *setting;
	TBrowserPane *pane;
	TPageLayout *layout;
	slim_int orient;

	setting = self->fSetting;
	if (self->fWindow != in_window) {
		TSwiftNaviContext_BrakeX(self);
	} else {
		if (self->fVX == 0) {
			/* reset deceleration */
			self->fAX = 0;
		} else if (self->fAX != 0 && in_ax != 0) {
			orient = self->fVX * in_ax;
			if (orient < 0) {
				/* against acceleration. brake */
				TSwiftNaviContext_Brake_X(self);
				in_ax = 0;
			} else if (self->fAX * in_ax < 0) {
				/* follow acceleration. reset deceleration */
				self->fAX = 0;
			}
		}
		if (self->fVY == 0) {
			/* reset deceleration */
			self->fAY = 0;
		} else if (self->fAY != 0 && in_ay != 0) {
			orient = self->fVY * in_ay;
			if (orient < 0) {
				/* against acceleration. brake */
				TSwiftNaviContext_Brake_Y(self);
				in_ay = 0;
			} else if (self->fAY * in_ay < 0) {
				/* follow acceleration. reset deceleration */
				self->fAY = 0;
			}
		}
	}

	/* check the availability of the arguments : afford to scroll ? */
	if (in_ax != 0) {
		pane = in_window->fFocusedPane;
		if (pane == slim_nil)
			pane = TBrowserWindow_RootPane(in_window);
		while (pane != slim_nil) {
			layout = &pane->fPageLayout;
			if (!((in_ax < 0 && pane->fPageLayout.fDisplayLeft == 0) ||
				  (in_ax > 0 && layout->fDisplayLeft + TPageLayout_ContentWidth(layout) >= layout->fDocumentWidth)))
				break;
			pane = pane->fParent;
		}
		if (pane == slim_nil) {
			/* edge of X-axis. brake */
			TSwiftNaviContext_Brake_X(self);
			in_ax = 0;
		}
	}
	if (in_ay != 0) {
		pane = in_window->fFocusedPane;
		if (pane == slim_nil)
			pane = TBrowserWindow_RootPane(in_window);
		while (pane != slim_nil) {
			layout = &pane->fPageLayout;
			if (!((in_ay < 0 && layout->fDisplayTop == 0) ||
				  (in_ay > 0 && layout->fDisplayTop + TPageLayout_ContentHeight(layout) >= layout->fDocumentHeight)))
				break;
			pane = pane->fParent;
		}
		if (pane == slim_nil) {
			/* edge of Y-axis. brake */
			TSwiftNaviContext_Brake_Y(self);
			in_ay = 0;
		}
	}

	/* acceleration */
	self->fAX += in_ax;
	self->fAY += in_ay;
	self->fWindow = in_window;
	if (self->fAX == 0 && self->fAY == 0) {
		TSwiftNaviContext_BrakeX(self);
		return slim_false;
	}
	TSwiftNaviContext_KillTimer(self);
	if (!TSwiftNaviContext_SetTimer(self, setting->fMinTimerCycle)) {
		TSwiftNaviContext_BrakeX(self);
		return slim_false;
	}
	self->fNextProcessTick = slimGetTickCount();
	if (self->fVX == 0 && self->fVY == 0) {
		/* first velocity */
		self->fVX = in_ax * setting->fFirstVelocity / 100;
		self->fVY = in_ay * setting->fFirstVelocity / 100;
	}
	return slim_true;
}

/* API of TSwiftNaviContext */
SLIM_API slim_bool
TSwiftNaviContext_Accelerate(TSwiftNaviContext *self, TBrowserWindow *in_window, slim_int in_ax, slim_int in_ay)
{
	TSwiftNaviSetting *setting;
	slim_bool pre_active, active, ret;

	pre_active = TSwiftNaviContext_IsActive(self);
	ret = TSwiftNaviContext_AccelerateX(self, in_window, in_ax, in_ay);
	active = TSwiftNaviContext_IsActive(self);
	setting = self->fSetting;
	/* Notify if need */
	if (!pre_active && active) {
		/* Notify start scroll */
		if (setting->fNotifyStartProc != slim_nil) {
			ret = (*setting->fNotifyStartProc)(in_window);
			if (!ret) {
				TSwiftNaviContext_BrakeX(self);
				return slim_false;
			}
		}
	} else if (pre_active && !active) {
		/* braked */
		/* Notify end scroll */
		if (setting->fNotifyEndProc != slim_nil) {
			(*setting->fNotifyEndProc)(in_window);
		}
		active = slim_true;
	}
	return active;
}

SLIM_API void
TSwiftNaviContext_Brake(TSwiftNaviContext *self)
{
	TBrowserWindow *window;
	slim_bool pre_active;

	pre_active = TSwiftNaviContext_IsActive(self);
	window = self->fWindow;
	TSwiftNaviContext_BrakeX(self);
	if (pre_active) {
		SLIM_ASSERT(window != slim_nil);
		SLIM_ASSERT(!TSwiftNaviContext_IsActive(self));
		/* Notify end scroll */
		if (self->fSetting->fNotifyEndProc != slim_nil) {
			(*self->fSetting->fNotifyEndProc)(window);
		}
	}
}

SLIM_API slim_bool
TSwiftNaviContext_IsActive(TSwiftNaviContext *self)
{
	return (self->fWindow != slim_nil && self->fTimerID != (TSwiftNaviTimerID)0 && (self->fVX != 0 || self->fVY != 0 || self->fAX != 0 || self->fAY != 0));
}
