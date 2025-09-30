#include "eblgeolocationmanager.h"

#include <slim/private/package/libbrow/brwlibpv.h>
#include <slim/libcore.h>
#include <slim/slim.h>
#include <slim/www/geolocation.h>
#include "eblgeolocationmanger_private.h"

#ifdef EBL_USE_GEOLOCATION_MANAGER

slim_bool EBLGeolocationManager_initialize(hEBLGeolocationManager* self, hEBL ebl)
{
	sEBLGeolocationManager* iself;

	*self = slim_handle_alloc(sizeof(sEBLGeolocationManager));

	iself = slim_handle_lock(*self);

	iself->fEBL = ebl;

	EBLList_initialize(&iself->fGetPositionTaskList,sizeof(hEBLGeolocationTaskInfo));

	EBLList_initialize(&iself->fGetPositionPendingList,sizeof(hEBLGeolocationTaskInfo));
	
	EBLList_initialize(&iself->fWatchPositionTaskList,sizeof(hEBLGeolocationTaskInfo));

	EBLList_initialize(&iself->fWatchPositionPendingList,sizeof(hEBLGeolocationTaskInfo));

	slim_handle_unlock(*self);

	return SLIM_E_OK;

}

slim_bool EBLGeolocationManager_finalize(hEBLGeolocationManager self)
{
	sEBLGeolocationManager* iself;
	hEBLGeolocationTaskInfo		hTask;
	slim_pix pix;
	iself = slim_handle_lock(self);
	EBLList_finalize(&iself->fGetPositionTaskList);
	
	pix = EBLList_first(&iself->fGetPositionPendingList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionPendingList, pix, &hTask);
		if (hTask)
			slim_handle_free(hTask);
		pix = EBLList_next(&iself->fGetPositionPendingList, pix);
	}
	
	
	EBLList_finalize(&iself->fGetPositionPendingList);
	
	EBLList_finalize(&iself->fWatchPositionTaskList);
	
	EBLList_finalize(&iself->fWatchPositionPendingList);
	slim_handle_unlock(self);
	if (self)
		slim_handle_free(self);
	return SLIM_E_OK;
}

/* notifications device -> ebl */

void EBLGeolocationManager_NotifyPositionUnavailable( hEBLGeolocationManager self )
{
	/*callback to check navogator availability*/

	hEBLGeolocationTaskInfo hTask;
	sEBLGeolocationTaskInfo* itask;
	
	sEBLGeolocationManager* iself;
	slim_pix pix;
	
	
	iself = (sEBLGeolocationManager*)slim_handle_lock(self);
	
	/* loop get current position*/
	pix = EBLList_first(&iself->fGetPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionTaskList, pix, &hTask);
		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
			itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE
			);

		slim_handle_free(hTask);
		
		EBLList_remove(&iself->fGetPositionTaskList,pix);
		
		pix = EBLList_first(&iself->fGetPositionTaskList);
		
	}
	
	/* loop watch position*/
	pix = EBLList_first(&iself->fWatchPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fWatchPositionTaskList, pix, &hTask);

		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
			itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_POSITION_UNAVAILABLE
			);

		slim_handle_unlock(hTask);
		
		pix = EBLList_next(&iself->fWatchPositionTaskList,pix);
	}
	
	slim_handle_unlock(self);	
}

void EBLGeolocationManager_NotifyPositionChanged( hEBLGeolocationManager self, sEBLGeoPositionInfo* in_positioninfo)
{
	hEBLGeolocationTaskInfo hTask;
	
	sEBLGeolocationManager* iself;
	slim_pix pix;


	iself = (sEBLGeolocationManager*)slim_handle_lock(self);

	/* loop get current position*/
	pix = EBLList_first(&iself->fGetPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionTaskList, pix, &hTask);

		EBLGeolocationManager_NotifyGeolocationPosition(self,in_positioninfo,hTask,SLIM_GEOLOCATION_NOTIFY_TYPE_SUCCESS);

		slim_handle_free(hTask);

		EBLList_remove(&iself->fGetPositionTaskList,pix);

		pix = EBLList_first(&iself->fGetPositionTaskList);

	}

	/* loop watch position*/
	pix = EBLList_first(&iself->fWatchPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fWatchPositionTaskList, pix, &hTask);
		
		EBLGeolocationManager_NotifyGeolocationPosition(self,in_positioninfo,hTask,SLIM_GEOLOCATION_NOTIFY_TYPE_SUCCESS);
		
		pix = EBLList_next(&iself->fWatchPositionTaskList,pix);
	}

	slim_handle_unlock(self);	

}

/* progress */
void EBLGeolocationManager_Progress(hEBLGeolocationManager self)
{
	slim_int current_tick;
	hEBLGeolocationTaskInfo		hTask;
	sEBLGeolocationTaskInfo*	itask;

	sEBLGeolocationManager* iself;
	slim_pix pix;
	slim_pix next_pix;
	sEBL* iebl;

	current_tick = slimGetTickCountPeer();
	iself = (sEBLGeolocationManager*)slim_handle_lock(self);
	iebl = (sEBL*)slim_handle_lock(iself->fEBL);

	/* loop get current position */
	pix = EBLList_first(&iself->fGetPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionTaskList, pix, &hTask);
		itask = slim_handle_lock(hTask);

		/* check if timeout */
		if( (itask->fTimeout >= 0) && ((current_tick - itask->fTimer) > itask->fTimeout ) )
		{
			TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
				itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_TIMEOUT );
			slim_handle_unlock(hTask);
			slim_handle_free(hTask);

			next_pix = EBLList_next(&iself->fGetPositionTaskList,pix);		
			EBLList_remove(&iself->fGetPositionTaskList,pix);
			pix = next_pix;
			break;
		}
		else
		{
			slim_handle_unlock(hTask);
		}
		pix = EBLList_next(&iself->fGetPositionTaskList,pix);
	}

	/* loop get current position */
	pix = EBLList_first(&iself->fWatchPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fWatchPositionTaskList, pix, &hTask);		
		itask = slim_handle_lock(hTask);
		
		/* SLIM_DP(("EBLGeolocationManager_Progress() fWatchPositionTaskList given timeout = %d, istimeout = %d", itask->fTimeout, current_tick - itask->fTimer)); */

		/* check if timeout */
		if( (itask->fTimeout >= 0) && ((current_tick - itask->fTimer) > itask->fTimeout ) )
		{
			TBrowser_PaneNotifyGeolocationPosition(EBL_getBrowserMain(iself->fEBL)->fBrowser, 
				itask->fPane, itask->fAsyncInfo, SLIM_GEOLOCATION_NOTIFY_TYPE_ERROR, (slim_opaque)SLIM_GEOLOCATIONERROR_TIMEOUT );
			itask->fTimer = slimGetTickCountPeer();
		}
		slim_handle_unlock(hTask);
		pix = EBLList_next(&iself->fWatchPositionTaskList,pix);
	}
	slim_handle_unlock(self);
}

/* set preferences*/
void EBLGeolocationManager_SetGeolocationPreferences(hEBLGeolocationManager self, sEBLGoelocationPreferences* in_prefs)
{
	sEBLGeolocationManager* iself;

	iself = (sEBLGeolocationManager*)slim_handle_lock(self);

	iself->fGeolocationPreferences = *in_prefs;
	iself->fPreferencesFlag = 0;

	if (in_prefs->fGeolocationSupportAltitude) {
		iself->fPreferencesFlag |= SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDE;
	}
	if (in_prefs->fGeolocationSupportAltitudeAccuracy) {
		iself->fPreferencesFlag |= SLIM_GEOLOCATION_SUPPORTED_FLAG_ALTITUDEACCURACY;
	}
	if (in_prefs->fGeolocationSupportHeading) {
		iself->fPreferencesFlag |= SLIM_GEOLOCATION_SUPPORTED_FLAG_HEADING;
	}
	if (in_prefs->fGeolocationSupportSpeed) {
		iself->fPreferencesFlag |= SLIM_GEOLOCATION_SUPPORTED_FLAG_SPEED;
	}

	slim_handle_unlock(self);
}


/* geolocations tasks management*/

void EBLGeolocationManager_AddGeolocationGetCurrentPositionTask( 
										hEBLGeolocationManager self,TBrowserPane* in_pane,TGeolocationAsyncInfo in_async_info,slim_int in_timeout)
{

	hEBLGeolocationTaskInfo hTask;
	sEBLGeolocationTaskInfo* itask;
	sEBLGeolocationManager* iself;
	sEBL* iebl;

	hTask = slim_handle_alloc(sizeof(sEBLGeolocationTaskInfo));

	itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);

	itask->fAsyncInfo = in_async_info;
	itask->fPane = in_pane;
	itask->fTimeout = in_timeout;
	itask->fTimer = slimGetTickCountPeer();
	

	iself = (sEBLGeolocationManager*)slim_handle_lock(self);
	
	iebl = (sEBL*)slim_handle_lock(iself->fEBL);

	iself->securitycallback(iself->fEBL, iself->securitycallback_arg, iebl->currentpanel);

	/*add to list*/
	EBLList_append(&iself->fGetPositionPendingList, &hTask);

	slim_handle_unlock(hTask);
	slim_handle_unlock(iself->fEBL);
	slim_handle_unlock(self);

}

void EBLGeolocationManager_AddGeolocationWatchPositionTask( 
										hEBLGeolocationManager self,TBrowserPane* in_pane,TGeolocationAsyncInfo in_async_info,slim_int in_timeout)
{

	hEBLGeolocationTaskInfo hTask;
	sEBLGeolocationTaskInfo* itask;
	sEBLGeolocationManager* iself;
	sEBL* iebl;

	hTask = slim_handle_alloc(sizeof(sEBLGeolocationTaskInfo));

	itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);

	itask->fAsyncInfo = in_async_info;
	itask->fPane = in_pane;
	itask->fTimeout = in_timeout;
	itask->fTimer = slimGetTickCountPeer();

	iself = (sEBLGeolocationManager*)slim_handle_lock(self);
	iebl = (sEBL*)slim_handle_lock(iself->fEBL);

	iself->securitycallback(iself->fEBL, iself->securitycallback_arg, iebl->currentpanel);

	/*add to list*/
	EBLList_append(&iself->fWatchPositionPendingList, &hTask);
	
	
	slim_handle_unlock(hTask);
	slim_handle_unlock(iself->fEBL);
	slim_handle_unlock(self);
}

void EBLGeolocationManager_DeleteGeolocationTask( hEBLGeolocationManager self, TBrowserPane *in_pane )
{

	hEBLGeolocationTaskInfo hTask;
	
	sEBLGeolocationManager* iself;
	slim_pix pix;
	sEBLGeolocationTaskInfo* itask;
	
	
	iself = (sEBLGeolocationManager*)slim_handle_lock(self);
	
	/* loop get current position*/
	pix = EBLList_first(&iself->fGetPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionTaskList, pix, &hTask);
		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		if(itask->fPane==in_pane)
		{
			slim_handle_unlock(hTask);
			slim_handle_free(hTask);
			EBLList_remove(&iself->fGetPositionTaskList,pix);
			break;
		}
		else
		{
			slim_handle_unlock(hTask);
		}
		pix = EBLList_next(&iself->fGetPositionTaskList,pix);

	}


	
	/* loop watch position*/
	pix = EBLList_first(&iself->fWatchPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fWatchPositionTaskList, pix, &hTask);	
		itask = (sEBLGeolocationTaskInfo*)slim_handle_lock(hTask);
		if(itask->fPane==in_pane)
		{
			slim_handle_unlock(hTask);
			slim_handle_free(hTask);					
			EBLList_remove(&iself->fWatchPositionTaskList,pix);
			break;
		}
		else
		{
			slim_handle_unlock(hTask);
		}		
		pix = EBLList_next(&iself->fWatchPositionTaskList,pix);
		
	}	
	slim_handle_unlock(self);		
}

void EBLGeolocationManager_RemoveGeolocationWatchPositionTask( hEBLGeolocationManager self, TGeolocationAsyncInfo in_async_info )
{
	sEBLGeolocationManager* iself;
	sEBLGeolocationTaskInfo* itask;
	hEBLGeolocationTaskInfo htask;
	slim_pix pix;
	iself = slim_handle_lock(self);

	pix = EBLList_first(&iself->fGetPositionTaskList);
	while (pix)
	{
		EBLList_getItem(&iself->fGetPositionTaskList, pix, &htask);
		itask = slim_handle_lock(htask);
		if(itask->fAsyncInfo==in_async_info)
		{
			slim_handle_unlock(htask);
			slim_handle_free(htask);
			EBLList_remove(&iself->fGetPositionTaskList,pix);
			break;
		}

		slim_handle_unlock(htask);		
		pix = EBLList_next(&iself->fGetPositionTaskList,pix);
	}
	
	slim_handle_unlock(self);
}


/* helper function*/
void EBLGeolocationManager_NotifyGeolocationPosition(
							hEBLGeolocationManager self, sEBLGeoPositionInfo *in_positioninfo ,hEBLGeolocationTaskInfo in_task, slim_int in_resultType)
{
	
	TGeolocationPosition position;
	slim_opaque result_data;
	sEBLGeolocationTaskInfo* itask;
	sEBLGeolocationManager* iself;

	iself = slim_handle_lock(self);


	EBLGeolocationManager_SetGeolocationPosition(self,in_positioninfo,&position);
	result_data = (slim_opaque)&position;

	itask = slim_handle_lock(in_task);

	TBrowser_PaneNotifyGeolocationPosition(
		EBL_getBrowserMain(iself->fEBL)->fBrowser, itask->fPane, itask->fAsyncInfo, in_resultType, result_data);

	slim_handle_unlock(in_task);
	slim_handle_unlock(self);
}

void EBLGeolocationManager_SetGeolocationPosition(hEBLGeolocationManager self, sEBLGeoPositionInfo *in_positioninfo,TGeolocationPosition* out_position)
{
	sEBLGeolocationManager* iself;

	iself = (sEBLGeolocationManager*)slim_handle_lock(self);

	out_position->fCoords.fFlag = in_positioninfo->fFlag;
	/*UGH! make flag from preferences */
	/*out_position->fCoords.fFlag = /*prefrences*/
	/*out_position->fCoords.fFlag = ;*/
	out_position->fCoords.fLatitude = in_positioninfo->fLatitude;
	out_position->fCoords.fLongitude = in_positioninfo->fLongitude;
	out_position->fCoords.fAltitude = in_positioninfo->fAltitude;
	out_position->fCoords.fAccuracy = in_positioninfo->fAccuracy;
	out_position->fCoords.fAltitudeAccuracy = in_positioninfo->fAltitudeAccuracy;
	out_position->fCoords.fHeading = in_positioninfo->fHeading;
	out_position->fCoords.fSpeed = in_positioninfo->fSpeed;
	slim_time_msectime(&out_position->fTimestamp);

	slim_handle_unlock(self);
}

hEBLGeolocationManager EBL_GetGeolocationManager( hEBL ebl )
{
	hEBLGeolocationManager ret;
	sEBL* iebl=(sEBL*)slim_handle_lock(ebl);
	
	ret = iebl->fGeolocationManager;

	slim_handle_unlock(ebl);
	return ret;
}





#ifdef SLIM_CONFIG_USE_GEOLOCATION

slim_int
slimGeolocationObjectNewPeer(TBrowserPane *in_pane, slim_opaque *out_object)
{
	return SLIM_E_OK;
}

void
slimGeolocationObjectDeletePeer(TBrowserPane *in_pane, slim_opaque in_object)
{
	hEBL hebl;
	sEBL* iEbl;
	
	hebl = (hEBL)TBrowser_BrowserLib(in_pane->fBrowserWindow->fApp)->fUserData;
	iEbl = (sEBL*)slim_handle_lock(hebl);
	
	EBLGeolocationManager_DeleteGeolocationTask(
		iEbl->fGeolocationManager,in_pane);
	
}

slim_int
slimGeolocationObjectGetCurrentPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
											TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info,
											TURLString in_url)
{
	hEBL hebl;
	sEBL* iebl;
	
	
	hebl = (hEBL)TBrowser_BrowserLib(in_pane->fBrowserWindow->fApp)->fUserData;
	iebl = (sEBL*)slim_handle_lock(hebl);
	
	EBLGeolocationManager_AddGeolocationGetCurrentPositionTask(
		iebl->fGeolocationManager,in_pane,in_async_info,in_options->fTimeout);
	
	return SLIM_E_OK;
}

slim_int
slimGeolocationObjectWatchPositionPeer(TBrowserPane *in_pane, slim_opaque in_object,
									   TGeolocationPositionOptions *in_options, TGeolocationAsyncInfo in_async_info, slim_int in_watch_id,
									   TURLString in_url)
{
	hEBL	hebl;
	sEBL*	iebl;
	
	
	hebl = (hEBL)TBrowser_BrowserLib(in_pane->fBrowserWindow->fApp)->fUserData;
	iebl = (sEBL*)slim_handle_lock(hebl);
	
	
	EBLGeolocationManager_AddGeolocationWatchPositionTask(
		iebl->fGeolocationManager,in_pane,in_async_info,in_options->fTimeout);
	
	
	return SLIM_E_OK;
	
}

slim_int
slimGeolocationObjectClearWatchPeer(TBrowserPane *in_pane, slim_opaque in_object, TGeolocationAsyncInfo in_async_info, slim_int in_watch_id)
{
	hEBL	hebl;
	sEBL*	iebl;
	
	hebl = (hEBL)TBrowser_BrowserLib(in_pane->fBrowserWindow->fApp)->fUserData;
	iebl = (sEBL*)slim_handle_lock(hebl);
	
	EBLGeolocationManager_RemoveGeolocationWatchPositionTask(iebl->fGeolocationManager,in_async_info);
	
	return SLIM_E_OK;
}

#endif

#endif /* EBL_USE_GEOLOCATION_MANAGER */
