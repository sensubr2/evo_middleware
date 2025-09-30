#ifndef EBL_GEOLOCATIONMANAGER_PRIVATE_H_
#define EBL_GEOLOCATIONMANAGER_PRIVATE_H_

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>
#include "ebl.h"
#include "eblsettings.h"
#include "eblprivate.h"
#include "eblgeolocationmanager.h"

#ifdef EBL_USE_GEOLOCATION_MANAGER

SLIM_BEGIN_C_LINKAGE

/* geolocation manager structure*/
struct sEBLGeolocationManager_
{	
	EBLList fGetPositionTaskList;
	EBLList fGetPositionPendingList;
	EBLList fWatchPositionTaskList;
	EBLList fWatchPositionPendingList;
	sEBLGoelocationPreferences fGeolocationPreferences;
	slim_int fPreferencesFlag;
	hEBL	fEBL;
	EBL_onGeolocationCreatePrompt securitycallback;
	void* securitycallback_arg;
};
typedef struct sEBLGeolocationManager_ sEBLGeolocationManager;

struct sEBLGeolocationTaskInfo_ {
	TBrowserPane *fPane;
	TGeolocationAsyncInfo fAsyncInfo;
	slim_int fTimeout;
	slim_int fTimer;
};
typedef struct sEBLGeolocationTaskInfo_ sEBLGeolocationTaskInfo;

/* private */
/*progress*/
void EBLGeolocationManager_Progress(hEBLGeolocationManager self);

/* geolocation tasks managment*/
void EBLGeolocationManager_AddGeolocationGetCurrentPositionTask(
																hEBLGeolocationManager self,TBrowserPane* in_pane,TGeolocationAsyncInfo in_async_info,slim_int in_timeout);

void EBLGeolocationManager_AddGeolocationWatchPositionTask( 
														   hEBLGeolocationManager self,TBrowserPane* in_pane,TGeolocationAsyncInfo in_async_info,slim_int in_timeout);

void EBLGeolocationManager_RemoveGeolocationWatchPositionTask(
															  hEBLGeolocationManager self, TGeolocationAsyncInfo in_async_info);

void EBLGeolocationManager_DeleteGeolocationTask(
												 hEBLGeolocationManager self, TBrowserPane *in_pane);

void EBLGeolocationManager_NotifyGeolocationPosition(hEBLGeolocationManager self, sEBLGeoPositionInfo *in_positioninfo ,hEBLGeolocationTaskInfo in_task, slim_int in_resultType);

void EBLGeolocationManager_SetGeolocationPosition(
												  hEBLGeolocationManager self, sEBLGeoPositionInfo *in_positioninfo,TGeolocationPosition *out_position);

SLIM_END_C_LINKAGE
#endif /* EBL_USE_GEOLOCATION_MANAGER */
#endif /*EBL_GEOLOCATIONMANAGER_PRIVATE_H_*/
