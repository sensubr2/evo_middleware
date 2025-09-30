/*
	ebl_wave.c
	Copyright(c) 2005-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblprivate.h"
#include "slim/wave/wvpeer.h"
#include "eblprivate.h"
#include "ebldownloader.h"

/*
 * BrowserTimerImpl
 */
void EBL_WakeUpCallback(TBrowserLib *self)
{
	hEBL	ebl;
	TWnd		wnd;
	TWave		*wave;
	TWnd		desktop;

	wnd = self->fLibWindow->fBrowserWindow->fAWSWindow;
	wave = TWnd_Wave(wnd);
	desktop = TWave_ActiveDesktopWnd(wave);
	ebl = (hEBL)TWnd_UserData(desktop);
	EBL_setTimer(self, 0,(slim_opaque)ebl);
}

void EBL_setTimer(TBrowserLib *in_self, slim_int in_timeout, slim_opaque in_arg)
{
	EBL_onSetTimerType		settimerproc;
	void* settimerprocarg;
	sEBL* iself;

	iself = slim_handle_lock((slim_handle)in_arg);

	/* Still running? */
	if (iself->fEBLState == EBL_E_STATE_RUNNING || iself->fEBLState == EBL_E_STATE_SUSPENDED)
	{
		settimerproc = iself->settimerproc;
		settimerprocarg = iself->settimerprocarg;
		if(settimerproc)
		{
			(*settimerproc)(settimerprocarg, in_timeout);
		}
	}
	slim_handle_unlock((slim_handle)in_arg);
}

void EBL_progress(hEBL self)
{
	sEBL*					iself;
	slim_int					sleep;

	iself = slim_handle_lock(self);

	if (iself->fSaveProgress)
	{
		sleep = SLIM_MAX(TBrowser_AllSafeProgress(iself->browserLib->fBrowser), 0);
	}
	else
	{
		sleep = SLIM_MAX(TBrowserLib_Progress(iself->browserLib), 0);
	}

#if 0
#ifdef EBL_USE_DRAWATONCE

	if (iself->fFlushPaint)
	{
		iself->fFlushPaint = slim_false;
//		EBL_sendPaintEvent(self); /* beirong_nds */
	}

#endif
#endif
	EBL_setTimer(iself->browserLib, sleep,
					  (slim_opaque)self);
	slim_handle_unlock(self);
}

void EBL_suspend(hEBL self)
{
	sEBL* iself;
	iself = (sEBL*)slim_handle_lock(self);
	TBrowserLib_Suspend(iself->browserLib);
	slim_handle_unlock(self);
}

void EBL_resume(hEBL self)
{
	sEBL* iself;
	iself = (sEBL*)slim_handle_lock(self);
	TBrowserLib_Resume(iself->browserLib);
	slim_handle_unlock(self);
}

/*
 * BrowserMain
 */
slim_int EBL_preProgress(TBrowserMain *in_self)
{
	TEvent		event;
	TBrowserLib *lib = (TBrowserLib *)in_self->fUserData;
	TWnd		wnd = lib->fLibWindow->fBrowserWindow->fAWSWindow;
	TWave		*wave = TWnd_Wave(wnd);

#ifdef EBL_USE_MULTIPLE_THREADS

	TWnd		desktop;
	hEBL	ebl;
	sEBL	*iebl;
	slim_int	sleep = 0;

	desktop = TWave_ActiveDesktopWnd(wave);
	ebl = (hEBL)TWnd_UserData(desktop);
	iebl = slim_handle_lock(ebl);

	slim_memset(&event, 0, sizeof event);

	if (EBLList_isEmpty(&iebl->fEBLEventQueueList) == slim_true)
	{
		TWave_Event_ProcessEvent(wave, &event);	
	}
	else
	{
		while (EBLList_length(&iebl->fEBLEventQueueList) > 0)
		{			
			EBLList_getItem(&iebl->fEBLEventQueueList,
							EBLList_first(&iebl->fEBLEventQueueList), &event);
			EBLList_remove(&iebl->fEBLEventQueueList,
						   EBLList_first(&iebl->fEBLEventQueueList));

			sleep = TWave_Event_ProcessEvent(wave, &event);
		}
	}

	slim_handle_unlock(ebl);
	return 0;

#else

	slim_memset(&event, 0, sizeof event);
	TWave_Event_ProcessEvent(wave, &event);
	return 0;
	
#endif
}

slim_int EBL_postProgress(TBrowserMain *in_self)
{
	slim_int		idle = 0;
	TWave			*wave;
	hEBL		ebl;
	sEBL		*iebl;
	TBrowserLib		*lib;
	TWnd			desktop, wnd;
#ifdef EBL_USE_DOWNLOADER
	sEBLDownloader* iDownloader = slim_nil;
#endif
	
	lib = (TBrowserLib *)in_self->fUserData;
	wnd = lib->fLibWindow->fBrowserWindow->fAWSWindow;
	wave = TWnd_Wave(wnd);

	desktop = TWave_ActiveDesktopWnd(wave);
	ebl = (hEBL)TWnd_UserData(desktop);
	iebl = slim_handle_lock(ebl);

#ifdef EBL_USE_DOWNLOADER
	if (iebl->fDownloader)
	{
		iDownloader = slim_handle_lock(iebl->fDownloader);
	}
#endif

	if (TWave_Event_PeekNextEvent(wave, slim_nil))
	{
		idle = 0;
	}
	else
	{
		idle = TWave_Event_CanSleepTimer(wave, SLIM_INT_MAX);
	}

#ifdef EBL_USE_DOWNLOADER
	idle = SLIM_MIN(TDownloader_Progress(&iDownloader->fDownloader), idle);
	if (iebl->fDownloader)
	{
		slim_handle_unlock(iebl->fDownloader);
	}
#endif

	slim_handle_unlock(ebl);
	return idle;
}

void EBL_sendEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
					   slim_int fKeyCode, slim_int fKeyChar,
					   slim_int fModifiers, slim_int fArg)
{
	TEvent event;
	sEBL* iself;

	slim_int idle;
	TBrowserLib	*lib;
	TWave	*wave;
	TWnd	wnd;

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	slim_alt_memory_enter_task(tEBL_sendEvent);
#endif

	slim_memset(&event, 0, sizeof event);

	event.fID = fID;
	event.fX = fX;
	event.fY = fY;
	event.fKeyCode = fKeyCode;
	event.fKeyChar = fKeyChar;
	event.fModifiers = fModifiers;
	event.fArg = (slim_opaque)fArg;

	iself = slim_handle_lock(self);
	lib = (TBrowserLib *)iself->browserLib;
	wnd = lib->fLibWindow->fBrowserWindow->fAWSWindow;

	wave = TWnd_Wave(wnd);
	idle = TWave_Event_ProcessEvent(wave, &event);

#ifdef SLIM_CONFIG_USE_ALT_MEMORY_LEAK_DETECTION
	slim_alt_memory_leave_task(tEBL_sendEvent);
#endif

	slim_handle_unlock(self);
}

void EBL_postEvent(hEBL self, slim_int fID, slim_int fX, slim_int fY,
					   slim_int fKeyCode, slim_int fKeyChar,
					   slim_int fModifiers, slim_int fArg)
{
	TEvent event;
	sEBL* iself;

	slim_memset(&event, 0, sizeof event);

	event.fID = fID;
	event.fX = fX;
	event.fY = fY;
	event.fKeyCode = fKeyCode;
	event.fKeyChar = fKeyChar;
	event.fModifiers = fModifiers;
	event.fArg = (slim_opaque)fArg;

	iself = slim_handle_lock(self);

	EBLList_append(&iself->fEBLEventQueueList, &event);
	EBL_WakeUpCallback(iself->browserLib);
	slim_handle_unlock(self);
}
