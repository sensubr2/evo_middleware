/*
	wave_event.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwave.h>
#include <slim/wave/wvpeer.h>

/* macro */

/* type */
struct TKeyRepeatArg_ {
	slim_int fInitial;
	slim_int fDelay;
	TEvent fEvent;
};
typedef struct TKeyRepeatArg_ TKeyRepeatArg;

/* variable */

/* function */
static slim_bool TWave_Event_StartKeyRepeat(TWave *in_wave, TEvent *in_event, slim_int in_init_delay, slim_int in_delay);
static slim_bool TWave_Event_EndKeyRepeat(TWave *in_wave);

#define Event_QueueListInitialize() 	(TSpecList_Initialize(&in_wave->fEventQueueList, sizeof(TEvent)))
#define Event_QueueListFinalize()		{TSpecList_Finalize(&in_wave->fEventQueueList);}
#define Event_QueueListIsEmpty()		(TSpecList_IsEmpty(&in_wave->fEventQueueList))
#define Event_QueueListGetFirstItem(e)	(TSpecList_GetItem(&in_wave->fEventQueueList, TSpecList_First(&in_wave->fEventQueueList), (e)))
#define Event_QueueListRemoveFirst()	(TSpecList_Remove(&in_wave->fEventQueueList, TSpecList_First(&in_wave->fEventQueueList)))
#define Event_QueueListAppend(e)		(TSpecList_Append(&in_wave->fEventQueueList, (e)))

#define Event_WndTimerListInitialize() 		(TSpecList_Initialize(&in_wave->fWndTimerList, sizeof(TWndTimer)))
#define Event_WndTimerListFinalize()		{TSpecList_Finalize(&in_wave->fWndTimerList);}
#define Event_WndTimerListFirst()			(TSpecList_First(&in_wave->fWndTimerList))
#define Event_WndTimerListNext(pix)			(TSpecList_Next(&in_wave->fWndTimerList, (pix)))
#define Event_WndTimerListGetItem(pix, wt)	(TSpecList_GetItem(&in_wave->fWndTimerList, (pix), (wt)))
#define Event_WndTimerListSetItem(pix, wt)	(TSpecList_SetItem(&in_wave->fWndTimerList, (pix), (wt)))
#define Event_WndTimerListRemove(pix)		(TSpecList_Remove(&in_wave->fWndTimerList, (pix)))
#define Event_WndTimerListAppend(wt)		(TSpecList_Append(&in_wave->fWndTimerList, (wt)))

#define Event_WndTimerListBeginVisit(pix, visit)	(TSpecList_BeginVisit(&in_wave->fWndTimerList, (pix), (visit)))
#define Event_WndTimerListEndVisit(visit)			(TSpecList_EndVisit(&in_wave->fWndTimerList, (visit)))
#define Event_WndTimerListVisitFirst(visit)			((TWndTimer *)(TSpecList_VisitFirst(&in_wave->fWndTimerList, (visit))))
#define Event_WndTimerListVisitNext(visit)			((TWndTimer *)(TSpecList_VisitNext(&in_wave->fWndTimerList, (visit))))

static void
TWave_Event_DoCommand(TWave *in_wave, TEvent *in_event)
{
	EventCommandProcList *cur;
	SLIM_ENTER(TWave_Event_DoCommand);

	for (cur = in_wave->fEventCommandProcList; cur != slim_nil; cur = cur->fNext) {
		(*cur->fEventCommandProc)(in_wave, in_event, cur->fArg);
	}
}

static slim_bool
TWave_Event_ProcessRawEvent(TWave *in_wave, TEvent *in_event)
{
	slim_int id, x, y;
	TEvent event;
	TWnd wnd, desktop;
	TRect r0, r1;
	TScreen *screen;

	SLIM_ENTER(TWave_Event_ProcessRawEvent);

	/* Currently, the cursor function is supported ONLY by the primary screen & desktop. */
	screen = TWave_Screen_GetPrimaryScreen(in_wave);
	desktop = TScreen_DesktopWnd(screen);

	slim_memcpy(&event, in_event, sizeof(event));
	id = in_event->fID;
	x = event.fX;
	y = event.fY;
	switch (id) {
	case SLIM_EVENT_KEYPRESS:
		{
			TGUIStyle *style = TWave_GUIStyle_SystemStyle(in_wave);
			TWave_Event_StartKeyRepeat(in_wave, in_event, style->fKeyRepeatInitialDelay, style->fKeyRepeatDelay);
			wnd = TWave_FocusWnd(in_wave);
			if (wnd == slim_nil) {
				wnd = desktop;
			}
			event.fTarget = wnd;
			return TWave_Event_AppendEvent(in_wave, &event);
		}
	case SLIM_EVENT_KEYRELEASE:
		TWave_Event_EndKeyRepeat(in_wave);
		wnd = TWave_FocusWnd(in_wave);
		if (wnd == slim_nil) {
			wnd = desktop;
		}
		event.fTarget = wnd;
		return TWave_Event_AppendEvent(in_wave, &event);
	case SLIM_EVENT_MOUSEMOVE:
	case SLIM_EVENT_MOUSEDOWN:
	case SLIM_EVENT_MOUSEUP:
	case SLIM_EVENT_MOUSEWHEEL:
		in_wave->fLastMouseMoveTime = slimGetTickCount();
		TWave_Cursor_SetPos(in_wave, x, y);
		/* (x, y) is screen coord. now convert it to desktop coord. */
		in_wave->fLastMouseMoveX = x + screen->fClipRect.fX;
		in_wave->fLastMouseMoveY = y + screen->fClipRect.fY;
		if (x > screen->fClipRect.fWidth || y > screen->fClipRect.fHeight)
			return slim_false;
		x += screen->fClipRect.fX;
		y += screen->fClipRect.fY;
		wnd = TWave_FrameCaptureWnd(in_wave);
		if (wnd == slim_nil)
			wnd = TWave_CaptureWnd(in_wave);
		if (wnd == slim_nil) {
			wnd = TWnd_FindAtPosition(desktop, x, y);
			if (wnd == slim_nil) {
				wnd = desktop;
			}
		}
		/* convert (x, y) to local to content of wnd */
		TWnd_TransPoint(desktop, &x, &y, wnd);
		event.fTarget = wnd;
		event.fX = x;
		event.fY = y;
		event.fArg = slim_nil;
		return TWave_Event_AppendEvent(in_wave, &event);
	case SLIM_EVENT_PAINT:
		/* This event affects only an active desktop. */
		desktop = TWave_ActiveDesktopWnd(in_wave);
		screen = TWnd_Screen(desktop);

		TRect_SetXYXY(&r0, x, y, event.fKeyCode, event.fKeyChar);
		/* r0 is screen coord. now convert it to desktop coord. */
		TRect_Offset(&r0, screen->fClipRect.fX, screen->fClipRect.fY);
		TWnd_FrameRectX(desktop, &r1, desktop);
		TRect_IntersectRect(&r0, &r1, &r1);
		TWnd_InvalRectX(desktop, &r1);
		return slim_false;
	case SLIM_EVENT_COMMAND:
		TWave_Event_DoCommand(in_wave, &event);
		return slim_false;
	case SLIM_EVENT_NIL:
	default:
		if (id >= SLIM_EVENTBASE_EXTEND) {
			return TWave_Event_AppendEvent(in_wave, &event);
		}
		return slim_false;
	}
}

void
TWave_Event_GetMousePos(TWave *in_wave, slim_int *out_x, slim_int *out_y)
{
	TScreen *screen;

	SLIM_ENTER(TWave_Event_GetMousePos);

	/* get primary screen & desktop */
	screen = TWave_Screen_GetPrimaryScreen(in_wave);

	if (TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_GETMOUSEPOS) != slim_nil) {
		(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_GETMOUSEPOS))(TScreen_Context(screen), out_x, out_y);
	} else {
		*out_x = in_wave->fLastMouseMoveX;
		*out_y = in_wave->fLastMouseMoveY;
	}
	*out_x -= screen->fClipRect.fX;
	*out_y -= screen->fClipRect.fY;
}

static slim_bool
TWave_Event_CheckMouseMove(TWave *in_wave, TEvent *out_event)
{
	slim_int x, y, xsave, ysave;
	TWnd wnd, exitwnd, capwnd, desktop;
	slim_int tick;
	TScreen *screen;

	SLIM_ENTER(TWave_Event_CheckMouseMove);

	if (in_wave->fMouseMoveRate < 0)
		return slim_false;

	/* get primary screen & desktop */
	screen = TWave_Screen_GetPrimaryScreen(in_wave);
	desktop = TScreen_DesktopWnd(screen);

	tick = slimGetTickCount();
	if (tick - in_wave->fLastMouseMoveTime >= in_wave->fMouseMoveRate) {
		in_wave->fLastMouseMoveTime = tick;
		(*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_GETMOUSEPOS))(TScreen_Context(screen), &x, &y);
		TWave_Cursor_SetPos(in_wave, x, y);
		/* (x, y) is screen coord. now convert it to desktop coord. */
		x += screen->fClipRect.fX;
		y += screen->fClipRect.fY;
		if (x != in_wave->fLastMouseMoveX || y != in_wave->fLastMouseMoveY || in_wave->fForcePeriodicMouseMove) {
			wnd = TWnd_FindAtPosition(desktop, x, y);
			if (wnd == slim_nil) {
				wnd = desktop;
			}
			exitwnd = TWnd_FindAtPosition(desktop, in_wave->fLastMouseMoveX, in_wave->fLastMouseMoveY);
			if (exitwnd == slim_nil) {
				exitwnd = desktop;
			}
			out_event->fArg = slim_nil;
			if (exitwnd != wnd) {
				out_event->fArg = (slim_opaque)exitwnd;
			}
			capwnd = TWave_FrameCaptureWnd(in_wave);
			if (capwnd == slim_nil)
				capwnd = TWave_CaptureWnd(in_wave);
			if (capwnd != slim_nil){
				if (wnd != capwnd && exitwnd != capwnd) {
					out_event->fArg = slim_nil;
				}
				wnd = capwnd;
			}
			/* convert (x, y) to local to content of wnd */
			xsave = x;
			ysave = y;
			TWnd_TransPoint(desktop, &x, &y, wnd);
			out_event->fID = SLIM_EVENT_MOUSEMOVE;
			out_event->fTarget = wnd;
			out_event->fX = x;
			out_event->fY = y;
			out_event->fModifiers = (*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_GETMODIFIERS))(TScreen_Context(screen));
			in_wave->fLastMouseMoveX = xsave;
			in_wave->fLastMouseMoveY = ysave;
			return slim_true;
		}
	}
	return slim_false;
}

static void
TWave_Event_CheckWndTimer(TWave *in_wave)
{
	slim_pix p, q;
	TWndTimer wt;
	slim_int tick, min;

	SLIM_ENTER(TWave_Event_CheckWndTimer);

	min = SLIM_INT_MAX;
	in_wave->fWndTimerListSemaphore++;
	p = Event_WndTimerListFirst();
	in_wave->fLastWndTimerCheckTime = tick = slimGetTickCount();
	while (p != slim_pix_nil) {
		Event_WndTimerListGetItem(p, &wt);
		if (wt.fDefunct) {
			if (in_wave->fWndTimerListSemaphore == 1) {
				q = p;
				p = Event_WndTimerListNext(p);
				Event_WndTimerListRemove(q);
				continue;
			} else {
				p = Event_WndTimerListNext(p);
				continue;
			}
		}
		if (tick - wt.fStart >= wt.fHz){
			wt.fStart = tick;
			Event_WndTimerListSetItem(p, &wt);
			(*wt.fTimerProc)(wt.fWnd, wt.fArg);
				/* the order of the above two lines is important. */
				/* make waveKillTimer() and waveSetTimer() to self possible in fTimerProc. */
			min = 0;
		} else {
			if (wt.fHz - (tick - wt.fStart) < min)
				min = wt.fHz - (tick - wt.fStart);
		}
		p = Event_WndTimerListNext(p);
	}
	in_wave->fWndTimerListSemaphore--;
	if (min == SLIM_INT_MAX)
		min = -1;
	in_wave->fMinWndTimer = min;
	return;
}

/* API */

void
TWave_Event_Initialize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Event_Initialize);

	SLIM_FROM_PUSH(SLIM_WAVE_FROM_EVENT);
	Event_QueueListInitialize();
	SLIM_FROM_POP();
	SLIM_FROM_PUSH(SLIM_WAVE_FROM_TIMER);
	Event_WndTimerListInitialize();
	SLIM_FROM_POP();
	in_wave->fSuspending = slim_false;
	in_wave->fLastMouseMoveTime = slimGetTickCount();
	in_wave->fLastMouseMoveX = 0;
	in_wave->fLastMouseMoveY = 0;
	in_wave->fWndTimerListSemaphore = 0;
	in_wave->fMouseMoveRate = WAVE_MOUSEMOVE_DEFAULT_RATE;
	in_wave->fMainMouseButton = SLIM_MOUSEBUTTON_LEFT;
	in_wave->fForcePeriodicMouseMove = slim_false;
	in_wave->fEventCommandProcList = slim_nil;
	in_wave->fLockScreen = slim_false;
	in_wave->fEventFilterProc = slim_nil;
	in_wave->fMaxPaintDelay = 1000;
	in_wave->fLastPaintTime = 0;
	in_wave->fModalProgressProc = slim_nil;
	in_wave->fModalProgressArg = (slim_opaque)slim_nil;

	TWave_SetSystemProc(in_wave, WAVE_SYSTEM_PROC_GETNEXTEVENT, waveGetNextEventPeer);
}

void
TWave_Event_Finalize(TWave *in_wave)
{
	SLIM_ENTER(TWave_Event_Finalize);

	TWave_Event_EndKeyRepeat(in_wave);
	Event_QueueListFinalize();
	Event_WndTimerListFinalize();
}

void
TWave_Event_Suspend(TWave *in_wave)
{
	SLIM_ENTER(TWave_Event_Suspend);

	in_wave->fSuspending = slim_true;

	/* cancel key repeat */
	TWave_Event_EndKeyRepeat(in_wave);
}

void
TWave_Event_Resume(TWave *in_wave)
{
	TWnd desktop;
	TRect r;

	SLIM_ENTER(TWave_Event_Resume);
	in_wave->fSuspending = slim_false;

	/* Invalidate all window */
	desktop = TWave_ActiveDesktopWnd(in_wave);
	TWnd_FrameRectX(desktop, &r, desktop);
	TWnd_InvalRectX(desktop, &r);
#ifdef SLIM_CONFIG_WAVE_SUPPORT_UIGUIDANCE
	TWave_Wnd_UpdateGuidance(in_wave);
#endif
}

slim_int
TWave_Event_CanSleepTimer(TWave *in_wave, slim_int in_timeout)
{
	slim_int tick;
	slim_int timeout = in_timeout;
	TWnd desktop;

	if (!in_wave->fSuspending) {
		/* Limit sleeptime if MouseMoveRate or WindowTimer is running */
		tick = slimGetTickCount();
		if (in_wave->fMouseMoveRate >= 0) {
			if (tick - in_wave->fLastMouseMoveTime > in_wave->fMouseMoveRate)
				timeout = 0;
			else if (in_wave->fMouseMoveRate - (tick - in_wave->fLastMouseMoveTime) < timeout || timeout < 0) {
				timeout = in_wave->fMouseMoveRate - (tick - in_wave->fLastMouseMoveTime);
			}
		}
		if (in_wave->fMinWndTimer >= 0) {
			if (tick - in_wave->fLastWndTimerCheckTime > in_wave->fMinWndTimer)
				timeout = 0;
			else if (in_wave->fMinWndTimer - (tick - in_wave->fLastWndTimerCheckTime) < timeout || timeout < 0) {
				timeout = in_wave->fMinWndTimer - (tick - in_wave->fLastWndTimerCheckTime);
			}
		}

		desktop = TWave_FirstDesktopWnd(in_wave);
		while (desktop != slim_nil) {
			if (TScreen_IsLock(TWnd_Screen(desktop))) {
				/* the screen still locked is found. */
				timeout = 0;
				break;
			}
			desktop = TWave_NextDesktopWnd(in_wave, desktop);
		}
		/* find desktop which need update */
		if (timeout != 0 && TWave_DesktopWnd_FindNeedPaint(in_wave) != slim_nil)
			timeout = 0;
	}
	return timeout;
}

slim_bool
TWave_Event_GetNextEvent(TWave *in_wave, TEvent *out_event, slim_int in_timeout)
{
	TWnd needpaint;
	TEvent e;
	slim_int timeout,tick;

	SLIM_ENTER(TWave_Event_GetNextEvent);

	/* If queued event exists,  dequeue it */
	if (!Event_QueueListIsEmpty()) {
		Event_QueueListGetFirstItem(out_event);
		Event_QueueListRemoveFirst();
		return slim_true;
	}

	tick = slimGetTickCount();
	timeout = TWave_Event_CanSleepTimer(in_wave, in_timeout);

	/* GetEvent */
	if ((*TWave_SystemProc(in_wave, WAVE_SYSTEM_PROC_GETNEXTEVENT))(&e, timeout)) {
		if (TWave_Event_ProcessRawEvent(in_wave, &e)) {
			Event_QueueListGetFirstItem(out_event);
			Event_QueueListRemoveFirst();
			return slim_true;
		}
		return slim_false;
	} else {
		TWnd desktop;

		/* There are no external event to be processed. */
		if (in_wave->fSuspending)
			return slim_false;

		desktop = TWave_FirstDesktopWnd(in_wave);
		while (desktop != slim_nil) {
			TScreen *screen = TWnd_Screen(desktop);

			/* Update screen if the screen has locked or if we are idle(i.e. in_timeout != 0) */
			if (TScreen_IsLock(screen)
					|| (in_timeout != 0 && TWave_DesktopWnd_NeedPaint(in_wave, desktop))) {
				needpaint = TWnd_FindNeedPaint(desktop);
				if (needpaint != slim_nil) {
					if (!TScreen_IsLock(screen)) {
						TScreen_Lock(screen, WAVE_LOCK_SCREEN_PAINT);
						if (TWave_ActiveDesktopWnd(in_wave) == desktop)
							TWave_Cursor_DrawBackground(in_wave);
					}
					out_event->fID = SLIM_EVENT_PAINT;
					out_event->fTarget = needpaint;
					return slim_true;
				} else {
					TWave_DesktopWnd_SetNeedPaint(in_wave, desktop, slim_false);
					if (TScreen_IsLock(screen)) {
						if (TWave_ActiveDesktopWnd(in_wave) == desktop)
							TWave_Cursor_DrawBackground(in_wave);
						TScreen_Unlock(screen, WAVE_LOCK_SCREEN_PAINT);
						in_wave->fLastPaintTime = slimGetTickCount();
					}
				}
			} else {
				/* Check internal events */
				if (TWave_Event_CheckMouseMove(in_wave, out_event))
					return slim_true;
				TWave_Event_CheckWndTimer(in_wave);

				if (in_wave->fMaxPaintDelay > 0	&& tick - in_wave->fLastPaintTime > in_wave->fMaxPaintDelay)
					TWave_Event_FlushPaintEvent(in_wave);
			}
			desktop = TWave_NextDesktopWnd(in_wave, desktop);
		}
	}
	return slim_false;
}

void
TWave_Event_DeliverEvent(TWave *in_wave, TEvent *in_event)
{
	TEvent e;
	SLIM_ENTER(TWave_Event_DeliverEvent);

	slim_memcpy(&e, in_event, sizeof(e));
	/* filter event if the wave is in suspending */
	if (in_wave->fSuspending) {
		if (in_event->fID != SLIM_EVENT_COMMAND)
			return;
	}
	/* call user-defined event hook */
	if (in_wave->fEventFilterProc)
		if ((*in_wave->fEventFilterProc)(in_wave, &e))
			return;
	/* purge extend event that is not processed */
	if (e.fID >= SLIM_EVENTBASE_EXTEND)
		return;

	if (!TWnd_SendSysEvent(in_event->fTarget, &e)) {
		/* not system event */
		TWnd_SendEvent(in_event->fTarget, &e);
	}
}

slim_bool
TWave_Event_PeekNextEvent(TWave *in_wave, TEvent *out_event)
{
	SLIM_ENTER(TWave_Event_PeekNextEvent);

	if (!Event_QueueListIsEmpty()) {
		if (out_event)
			Event_QueueListGetFirstItem(out_event);
		return slim_true;
	}
	return slim_false;
}

slim_int
TWave_Event_ProcessEvent(TWave *in_wave, TEvent *inout_event)
{
	TEvent e;
	TWnd needpaint;
	slim_int tick;
	slim_bool empty, enqueue;

	SLIM_ENTER(TWave_Event_ProcessEvent);

	tick = slimGetTickCount();

	enqueue = slim_false;
	empty = Event_QueueListIsEmpty();
	if (inout_event) {
		enqueue = TWave_Event_ProcessRawEvent(in_wave, inout_event);
	}
	if (!empty || enqueue) {
		Event_QueueListGetFirstItem(&e);
		Event_QueueListRemoveFirst();
		TWave_Event_DeliverEvent(in_wave, &e);
	} else {
		TWnd desktop;

		/* There are no external event to be processed. */
		if (in_wave->fSuspending)
			return SLIM_INT_MAX;

		desktop = TWave_FirstDesktopWnd(in_wave);
		while (desktop != slim_nil) {
			TScreen *screen = TWnd_Screen(desktop);

			/* Update screen if the screen has locked or if we are idle(i.e. in_timeout != 0) */
			if (TScreen_IsLock(screen) || TWave_DesktopWnd_NeedPaint(in_wave, desktop)) {
				needpaint = TWnd_FindNeedPaint(desktop);
				if (needpaint != slim_nil) {
					if (!TScreen_IsLock(screen)) {
						TScreen_Lock(screen, WAVE_LOCK_SCREEN_PAINT);
						if (TWave_ActiveDesktopWnd(in_wave) == desktop)
							TWave_Cursor_DrawBackground(in_wave);
					}
					e.fID = SLIM_EVENT_PAINT;
					e.fTarget = needpaint;
					TWave_Event_DeliverEvent(in_wave, &e);
				} else {
					TWave_DesktopWnd_SetNeedPaint(in_wave, desktop, slim_false);
					if (TScreen_IsLock(screen)) {
						if (TWave_ActiveDesktopWnd(in_wave) == desktop)
							TWave_Cursor_DrawBackground(in_wave);
						TScreen_Unlock(screen, WAVE_LOCK_SCREEN_PAINT);
						in_wave->fLastPaintTime = slimGetTickCount();
					}
				}
			} else {
				/* Check internal events */
				if (TWave_Event_CheckMouseMove(in_wave, &e)) {
					TWave_Event_DeliverEvent(in_wave, &e);
				}
				TWave_Event_CheckWndTimer(in_wave);

				if (in_wave->fMaxPaintDelay > 0	&& tick - in_wave->fLastPaintTime > in_wave->fMaxPaintDelay)
					TWave_Event_FlushPaintEvent(in_wave);
			}
			desktop = TWave_NextDesktopWnd(in_wave, desktop);
		}
	}
	return TWave_Event_CanSleepTimer(in_wave, SLIM_INT_MAX);
}

slim_bool
TWave_Event_AppendEvent(TWave *in_wave, TEvent *in_event)
{
	SLIM_ENTER(Event_AppendEvent);

	return (Event_QueueListAppend(in_event) == slim_pix_nil ? slim_false : slim_true);
}

slim_bool
TWave_Event_FlushPaintEventX(TWave *in_wave, slim_bool in_force)
{
	slim_bool bLocked, doPaint;
	TEvent e;
	TWnd desktop;

	SLIM_ENTER(TWave_Event_FlushPaintEvent);

	doPaint = slim_false;
	desktop = TWave_FirstDesktopWnd(in_wave);
	while (desktop != slim_nil) {
		if (TWave_DesktopWnd_NeedPaint(in_wave, desktop)) {
			TScreen *screen = TWnd_Screen(desktop);

			bLocked = slim_false;
			if (!TScreen_IsLock(screen)) {
				TScreen_Lock(screen, WAVE_LOCK_SCREEN_UPDATE);
				bLocked = slim_true;
				if (TWave_ActiveDesktopWnd(in_wave) == desktop)
					TWave_Cursor_DrawBackground(in_wave);
			}
			while (slim_true) {
				TWnd needpaint = TWnd_FindNeedPaint(desktop);
				if (needpaint == slim_nil)
					break;

				e.fID = SLIM_EVENT_PAINT;
				e.fTarget = needpaint;
				TWnd_SendSysEvent(needpaint, &e);
				doPaint= slim_true;
			}
			if (bLocked || in_force) {
				if (!TScreen_IsLock(screen) && TWave_ActiveDesktopWnd(in_wave) == desktop)
					TWave_Cursor_DrawCursor(in_wave);
				if (in_force){
					while (TScreen_IsLock(screen)){	/* Originally a loop is 1 time. */
						TScreen_Unlock(screen, WAVE_LOCK_SCREEN_UPDATE);
					}
				}else{
					TScreen_Unlock(screen, WAVE_LOCK_SCREEN_UPDATE);
				}
				in_wave->fLastPaintTime = slimGetTickCount();
			}
			TWave_DesktopWnd_SetNeedPaint(in_wave, desktop, slim_false);
		}
		desktop = TWave_NextDesktopWnd(in_wave, desktop);
	}

	return doPaint;
}

void
TWave_Event_SetMouseMoveRate(TWave *in_wave, slim_int in_rate)
{
	SLIM_ENTER(TWave_Event_SetMouseMoveRate);

	in_wave->fMouseMoveRate = in_rate;
}

void
TWave_Event_SetForcePeriodicMouseMove(TWave *in_wave, slim_bool in_set)
{
	SLIM_ENTER(TWave_Event_SetForcePeriodicMouseMove);

	in_wave->fForcePeriodicMouseMove = in_set;
}

void
TWave_Event_SetMainMouseButton(TWave *in_wave, slim_int in_button)
{
	in_wave->fMainMouseButton = in_button;
}

slim_bool
TWave_Event_AddEventCommandProc(TWave *in_wave, EventCommandProc in_proc, slim_opaque in_arg)
{
	EventCommandProcList *prev, *cur;
	SLIM_ENTER(TWave_Event_SetEventCommandProc);

	prev = slim_nil;
	for (cur = in_wave->fEventCommandProcList; cur != slim_nil; cur = cur->fNext) {
		prev = cur;
		if (cur->fEventCommandProc == in_proc){
			cur->fArg = in_arg;
			return slim_true;
		}
	}
	cur = slim_memory_alloc(sizeof(EventCommandProcList));
	if (cur) {
		if (prev)
			prev->fNext = cur;
		else
			in_wave->fEventCommandProcList = cur;
		cur->fNext = slim_nil;
		cur->fEventCommandProc = in_proc;
		cur->fArg = in_arg;
		return slim_true;
	}
	return slim_false;
}

slim_opaque
TWave_Event_RemoveEventCommandProc(TWave *in_wave, EventCommandProc in_proc)
{
	slim_opaque arg;
	EventCommandProcList *prev, *cur;
	SLIM_ENTER(TWave_Event_SetEventCommandProc);

	arg = slim_nil;
	prev = slim_nil;
	for (cur = in_wave->fEventCommandProcList; cur != slim_nil; cur = cur->fNext) {
		if (cur->fEventCommandProc == in_proc) {
			if (prev)
				prev->fNext = cur->fNext;
			else
				in_wave->fEventCommandProcList = cur->fNext;
			arg = cur->fArg;
			slim_memory_free(cur);
			break;
		}
		prev = cur;
	}
	return arg;
}

slim_bool
TWave_Event_SetTimer(TWave *in_wave, TWnd in_wnd, slim_int in_hz, WndTimerProc in_proc, slim_opaque in_arg)
{
	TWndTimer wt, *wtp;
	TWndTimerVisit visit;

	SLIM_ENTER(TWave_Event_SetTimer);

	SLIM_ASSERT(in_proc != slim_nil);

	/* if there is TWndTimer which both in_wnd and in_proc are the same as, replace it. */
	if (Event_WndTimerListBeginVisit(slim_pix_nil, &visit)) {
		wtp = Event_WndTimerListVisitFirst(&visit);
		while (wtp != slim_nil) {
			if (wtp->fWnd == in_wnd && wtp->fTimerProc == in_proc) {
				wtp->fDefunct = slim_false;
				wtp->fHz = in_hz;
				wtp->fTimerProc = in_proc;
				wtp->fStart = slimGetTickCount();
				wtp->fArg = in_arg;
				if (in_wave->fMinWndTimer > in_hz || in_wave->fMinWndTimer == -1)
					in_wave->fMinWndTimer = in_hz;
				break;
			}
			wtp = Event_WndTimerListVisitNext(&visit);
		}
		Event_WndTimerListEndVisit(&visit);
		if (wtp != slim_nil) {
			return slim_true;
		} else {
			/* no TWndTimer to replace. so handle as appending. */
		}
	} else {
		/* there is no TWndTimer. so handle as appending. */
	}
	wt.fWnd = in_wnd;
	wt.fDefunct = slim_false;
	wt.fHz = in_hz;
	wt.fTimerProc = in_proc;
	wt.fStart = slimGetTickCount();
	wt.fArg = in_arg;
	if (in_wave->fMinWndTimer > in_hz || in_wave->fMinWndTimer == -1)
		in_wave->fMinWndTimer = in_hz;
	return (Event_WndTimerListAppend(&wt) != slim_pix_nil);
}

slim_opaque
TWave_Event_KillTimer(TWave *in_wave, TWnd in_wnd, WndTimerProc in_proc)
{
	TWndTimer *wtp;
	TWndTimerVisit visit;
	slim_opaque ret;

	SLIM_ENTER(TWave_Event_KillTimer);

	ret = slim_nil;
	if (Event_WndTimerListBeginVisit(slim_pix_nil, &visit)) {
		wtp = Event_WndTimerListVisitFirst(&visit);
		while (wtp != slim_nil) {
			if (wtp->fWnd == in_wnd && wtp->fTimerProc == in_proc) {
				wtp->fDefunct = slim_true;
				ret = wtp->fArg;
				wtp->fArg = slim_nil;
				break;
			}
			wtp = Event_WndTimerListVisitNext(&visit);
		}
		Event_WndTimerListEndVisit(&visit);
	}
	return ret;
}

static void
TWave_Event_KeyRepeatProc(TWnd self, slim_opaque in_arg)
{
	TKeyRepeatArg *arg = (TKeyRepeatArg *)in_arg;

	arg->fEvent.fTarget = TWave_FocusWnd(TWnd_Wave(self));
	if (arg->fEvent.fTarget == slim_nil)
		arg->fEvent.fTarget = self;
	TWnd_PostEvent(arg->fEvent.fTarget, &arg->fEvent);
	if (arg->fInitial)
		TWave_Event_SetTimer(TWnd_Wave(self), self, arg->fDelay, TWave_Event_KeyRepeatProc, in_arg);
	arg->fInitial = slim_false;
}

static slim_bool
TWave_Event_StartKeyRepeat(TWave *in_wave, TEvent *in_event, slim_int in_init_delay, slim_int in_delay)
{
	TKeyRepeatArg *arg;

	if (in_init_delay == 0 && in_delay == 0)
		return slim_false;

	SLIM_ASSERT(in_event != slim_nil);
	if (in_event == slim_nil)
		return slim_false;
	SLIM_ASSERT(in_init_delay > 0 && in_delay > 0);
	if (in_init_delay <= 0 || in_delay <= 0)
		return slim_false;

	TWave_Event_EndKeyRepeat(in_wave);	/* disable keyrepeat in progress */

	arg = slim_memory_alloc(sizeof(TKeyRepeatArg));
	if (arg) {
		arg->fInitial = slim_true;
		arg->fDelay = in_delay;
		slim_memcpy(&arg->fEvent, in_event, sizeof(arg->fEvent));
		arg->fEvent.fModifiers |= SLIM_REPEAT_MASK;
		if (!TWave_Event_SetTimer(in_wave, TWave_ActiveDesktopWnd(in_wave), in_init_delay, TWave_Event_KeyRepeatProc, (slim_opaque)arg)) {
			slim_memory_free(arg);
			return slim_false;
		}
		return slim_true;
	}
	return slim_false;
}

static slim_bool
TWave_Event_EndKeyRepeat(TWave *in_wave)
{
	slim_opaque arg;

	arg = TWave_Event_KillTimer(in_wave, TWave_ActiveDesktopWnd(in_wave), TWave_Event_KeyRepeatProc);
	if (arg)
		slim_memory_free(arg);
	return slim_true;
}

#if defined SLIM_CONFIG_WEB_MODE_IPLAYER || defined STB_PATCHES_191
void 
TWave_Event_ClearAllEvent(TWave *in_wave)
{
	TWave_Event_EndKeyRepeat(in_wave);
while (!Event_QueueListIsEmpty()) {
	Event_QueueListRemoveFirst();
}
}
#endif /* SLIM_CONFIG_WEB_MODE_IPLAYER */    /* STB_PATCHES_191 */
