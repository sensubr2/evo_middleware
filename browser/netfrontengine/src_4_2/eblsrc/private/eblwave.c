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
#ifdef SLIM_CONFIG_USE_WEBGL
#include<eblwebglmanager.h>
#endif
#ifdef EBL_USE_GEOLOCATION_MANAGER
#  include "eblgeolocationmanager.h"
#endif
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
#include <slim/app/plginmgr.h>
#endif
/*
 * BrowserTimerImpl
 */
void EBL_WakeUpCallback(TBrowserLib *self)
{
	hEBL	ebl;
	TWnd		wnd;
	TWave		*wave;
	TWnd		desktop;

	if (self->fLibWindow == slim_nil)
		return;
	if (self && self->fLibWindow) {
		wnd = self->fLibWindow->fBrowserWindow->fAWSWindow;
		wave = TWnd_Wave(wnd);
		desktop = TWave_ActiveDesktopWnd(wave);
		ebl = (hEBL)TWnd_UserData(desktop);
		EBL_setTimer(self, 0,(slim_opaque)ebl);
	}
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

slim_int TOIPFApplicationManager_Progress(slim_handle self);

void EBL_progress(hEBL self)
{
	sEBL*					iself;
	slim_int					sleep = -1;
#ifdef SLIM_CONFIG_USE_HBBTV
	slim_int appmgrsleep = -1;
#endif
	slim_int blibsleep = -1;
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
	/* suppressing warnings
	   TPluginManager * pluginmgr;
	   */
	slim_int tpm_sleep = -1;
#endif	/* SLIM_CONFIG_USE_TPLUGINMANAGER	*/
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
	slim_int pn_sleep = -1;
	slim_int temp_sleep = -1;
#endif

#ifdef SLIM_CONFIG_DEBUG_PROGRESS_TIMES
	slim_int delta_null = 0;
	slim_int time_exit;
	slim_int time_enter = slimGetTickCount();
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_TIMES */


#ifdef STB_PATCHES_EBL_PROGRESS_MULTI
	slim_bool progress_repeat = slim_true;
	slim_int  progress_count = 0;
	slim_int  time_now = 0;
	slim_int  time_old = slimGetTickCount();
#endif /* STB_PATCHES_EBL_PROGRESS_MULTI */

#ifdef STB_PATCHES_207
	static slim_bool _in_progress = slim_false;

	if (_in_progress) 
	{
		SLIM_DP(("[LP_DEBUG]<%d> EBL_progress called while ALREADY IN PROGRESS !!!!!!!\n", slimGetTickCountPeer()));
		/*		EBL_setTimer(iself->browserLib, 13, (slim_opaque)self);*/
		/*		should we maybe trigger a new progress wakeup */
		return;
	}
	else
	{
		_in_progress = slim_true;
	}
#endif /* STB_PATCHES_207 */



#ifdef STB_PATCHES_EBL_PROGRESS_MULTI
	/*  START LOOP HERE!  */
	SLIM_DP(("multi progress run: "));
	while (progress_repeat)
	{
		time_now = slimGetTickCount();
		progress_count++;
		SLIM_DP(("#%d@%d ",progress_count,time_now));
#endif /* STB_PATCHES_EBL_PROGRESS_MULTI */

	iself = slim_handle_lock(self);

	if (iself->fSaveProgress)
	{
		slim_int safesleep = TBrowser_AllSafeProgress(iself->browserLib->fBrowser);
		sleep = SLIM_MAX(safesleep, 0);
	}
	else
	{
#ifdef SLIM_CONFIG_USE_TPLUGINMANAGER
		if (iself->fTpluginMgr) {
			tpm_sleep = TPluginManager_Progress((TPluginManager *)iself->fTpluginMgr);
		}
#ifdef SLIM_CONFIG_CEA_2014_A_EXTENSION
		pn_sleep = TApp3PNPolling_Progress((slim_opaque)self, 0);
		temp_sleep = SLIM_MIN(pn_sleep,tpm_sleep);
		blibsleep = TBrowserLib_Progress(iself->browserLib);
		sleep = SLIM_MAX(blibsleep, 0);

		if (temp_sleep < 0) {
			sleep = SLIM_MAX(sleep, temp_sleep);
		}else{
			sleep = SLIM_MIN(sleep, temp_sleep);
		}
#else
		blibsleep = TBrowserLib_Progress(iself->browserLib);
		sleep = SLIM_MAX(blibsleep, 0);

		if (tpm_sleep < 0) {
			sleep = SLIM_MAX(sleep, tpm_sleep);
		}else{
			sleep = SLIM_MIN(sleep, tpm_sleep);
		}
#endif

#else
		blibsleep = TBrowserLib_Progress(iself->browserLib);
		sleep = SLIM_MAX(blibsleep, 0);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV
		if (iself->fAppMgr)
		{
			appmgrsleep = TOIPFApplicationManager_Progress(iself->fAppMgr);
			sleep = SLIM_MIN(appmgrsleep, sleep);
		}
#endif
	}

#ifdef EBL_USE_GEOLOCATION_MANAGER
	EBLGeolocationManager_Progress(iself->fGeolocationManager);
#endif

#ifdef SLIM_CONFIG_USE_WEBGL
	EBLWebGLManagerProgress(iself);

#endif
#ifdef EBL_USE_DRAWATONCE

	if (iself->fFlushPaint)
	{
		iself->fFlushPaint = slim_false;
		EBL_sendPaintEvent(self);
	}

#endif

	/*  END LOOP HERE!  */
#ifdef STB_PATCHES_EBL_PROGRESS_MULTI
	if (progress_count >= STB_PATCHES_EBL_PROGRESS_MULTI_COUNT)
	{
		SLIM_DP(("MAX "));
		progress_repeat = slim_false;
	}
	if (time_now > time_old)
	{
		SLIM_DP(("T2>T1 "));
		progress_repeat = slim_false;
	}
}
SLIM_DP(("done.\n"));
#endif /* STB_PATCHES_EBL_PROGRESS_MULTI */




#ifdef STB_PATCHES_207
	_in_progress = slim_false;
#endif

	EBL_setTimer(iself->browserLib, sleep,
					  (slim_opaque)self);
	slim_handle_unlock(self);

#ifdef SLIM_CONFIG_DEBUG_PROGRESS_TIMES
	time_exit = slimGetTickCount();
	if (time_exit == time_enter)
	{
		delta_null++;
	}
	else
	{
		if (delta_null != 0)
		{
			SLIM_DP(("[DEBUG_TIMING] EBL_progress() %d times with delta_t == 0",delta_null));
			delta_null = 0;
		}
		SLIM_DP(("[DEBUG_TIMING] EBL_progress() %12d (%6d)]",time_enter,(time_exit-time_enter)));
	}
#endif /* SLIM_CONFIG_DEBUG_PROGRESS_TIMES */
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
	TWnd		wnd;
	TWave		*wave;
#ifdef EBL_USE_MULTIPLE_THREADS

	TWnd		desktop;
	hEBL	ebl;
	sEBL	*iebl;
	slim_int	sleep = 0;
#endif
	if (lib->fLibWindow == slim_nil)
		return 0;
	wnd = lib->fLibWindow->fBrowserWindow->fAWSWindow;
	wave = TWnd_Wave(wnd);

#ifdef EBL_USE_MULTIPLE_THREADS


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
	if (lib->fLibWindow == slim_nil)
		return 0;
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

	slim_memset(&event, 0, sizeof event);

	event.fID = fID;
	event.fX = fX;
	event.fY = fY;
	event.fKeyCode = fKeyCode;
	event.fKeyChar = fKeyChar;
	event.fModifiers = fModifiers;
	event.fArg = (slim_opaque)fArg;

	iself = slim_handle_lock(self);
	if (iself->currentpanel == slim_nil)
	{
		slim_handle_unlock(self);
		return;
	}
	lib = (TBrowserLib *)iself->browserLib;
	wnd = lib->fLibWindow->fBrowserWindow->fAWSWindow;

	wave = TWnd_Wave(wnd);
	idle = TWave_Event_ProcessEvent(wave, &event);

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
