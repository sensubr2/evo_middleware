/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xquota.c $    $Revision: 9 $
  VSS last change:    $Author: Azentner $    $Date: 7/27/04 12:02p $    $Modtime: 7/27/04 11:50a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "pscser_common.h"


/* project include files */
#include "deviceman.h"
#include "xdevman_xtv.h"
#include "xinfo.h"
#include "ctlg.h"
#include "event.h"
#include "xsetup.h"
#include "xutil_disk.h"
#include "event.h"
#include "xquota.h"
#include "pvr.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "rb.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"
#include "xsched.h"
#include "xclient.h"

#include "xquota_common.h"
#include "xquota_utils.h"
#include "xquota_proj_config.h"
#include "xinit_int.h"

#ifdef XTVSER_FEATURE_HDD_EXTENDER
#include "x37_xdevman.h"
#endif


#ifdef XTVSER_FEATURE_XADS
#include "xpsched.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(XQTA)
XDEBUG_DEFINE_FILE(__FILE__, XQTA)

typedef enum _XQUOTA_RCM_EVENT_TYPE {
	XQUOTA_RCM_EVENT_NONE = 0,
	XQUOTA_RCM_EVENT_DISK_ENABLED,
	XQUOTA_RCM_EVENT_DISK_DISABLED,
	XQUOTA_RCM_EVENT_DISK_LAST
} XQUOTA_RCM_EVENT_TYPE;

#ifdef XTVSER_FEATURE_XADS
#define NUM_OF_CALLBACKS 1
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
static const char *XQUOTA_VersionString = "not in use";
XQUOTA_INTERNAL_DATA XquotaData;
XBOOL                XquotaIsInitialized  =  XFALSE;
XBOOL                XquotaIsPrepared     =  XFALSE;
XBOOL                is_max_quota_size_checked = XFALSE;

#ifdef XTVSER_FEATURE_XADS
static XPSCHED_XQUOTA_GetUsedSizeNfy GetUsedSizeCbs[NUM_OF_CALLBACKS];
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER
static XQUOTA_CLIENT XquotaClients[MAX_XQUOTA_CLIENTS];
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XquotaCheckOversizes(void);
PRVFUNC XSTATUS XquotaCacheDiskFreeSize(void);

#ifdef XTVSER_FEATURE_PDL
PRVFUNC XSTATUS XquotaHandlePreReserved(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XULONG *pProgSize);
#endif /* XTVSER_FEATURE_PDL */
PRVFUNC XSTATUS XquotaRecalculateGhostUsedSize(void);
PRVFUNC void xquota_intl_deviceman_callback ( XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, XDEVMAN_STATE_TYPE stateType, XUSHORT oldState, XUSHORT newState, XULONG nData);
PRVFUNC XSTATUS xquota_intl_activate_device(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle);
PRVFUNC XSTATUS xquota_intl_deactivate_device(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle);
PRVFUNC XSTATUS XQUOTA_SetDiskQuotas(_in_ XQUOTA_DISK_REFERENCE *diskRef, _in_ XQUOTA_SETUP_DEV *config);
PRVFUNC XSTATUS XQUOTA_GetMaxSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part, _out_ XULONG* pSize);
PRVFUNC XSTATUS XQUOTA_GetUsedSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part, _out_ XULONG* pSize);
PRVFUNC XSTATUS XQUOTA_GetFreeSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part, _out_ XULONG* pSize);
PRVFUNC XSTATUS XQUOTA_ResetWarningLimits(void);
PRVFUNC XSTATUS XQUOTA_RecalculateUsedSize(void);
PRVFUNC XSTATUS XQUOTA_GetMinimumRecordingQuotaSize(XQUOTA_PART_HANDLE part, XULONG * pMinimumRecordingSize);

#ifndef XQUOTA_USE_XTVFS_HIDDEN

#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC XSTATUS XQUOTA_GetConfig(	_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, _out_ XQUOTA_SETUP_DEV **quotaConfig);
PRVFUNC void XQUOTA_CheckMonitorEvents(_in_ XQUOTA_PART_HANDLE part);
PRVFUNC XBOOL XQUOTA_CheckEvent(_in_ XQUOTA_PART_HANDLE part, _in_ XQUOTA_MONITOR_EVENT_CONFIG* eventConfig);
#else
PRVFUNC XSTATUS XQUOTA_GetConfig(	_in_ XDEVMAN_LOGICAL_DEVICE_TYPE devType, _out_ XQUOTA_SETUP_DEV **quotaConfig);
#endif
#endif

PRVFUNC XSTATUS XQUOTA_GetPartFromCatalog(	_in_ XCATHANDLE catHandle, _in_ XPROGHANDLE progHandle, _out_ XQUOTA_PART_HANDLE *part);
PRVFUNC XSTATUS XQUOTA_NotifyFunc(_in_ ALARM_REL *timer);
PRVFUNC XSTATUS XQUOTA_TimerSet(void);
PRVFUNC XSTATUS XQUOTA_RCMNotification(_in_ XQUOTA_PART_HANDLE part, _in_ XQUOTA_RCM_EVENT_TYPE nType);
PRVFUNC XSTATUS XQUOTA_GetDevDriveLetter(	_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle, _out_ XCHAR *drvLetter);
PRVFUNC XSTATUS XQUOTA_GetQuotaTypeTotal(_in_ XQUOTA_ID id, _in_ XQUOTA_STAT_TYPE stype, _out_ XULONG *total);
PRVFUNC XSTATUS XQUOTA_InitInternal(void);
PRVFUNC XSTATUS XQUOTA_GetHiddenSpaceConfig(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice ,_in_ XQUOTA_DISK_REFERENCE *diskRef, _out_ XQUOTA_SETUP_DEV **quotaConfig);
PRVFUNC XBOOL XquotaEventIsEnded(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XBOOL XquotaEventIsActive(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XSTATUS XquotaPrepare(void);
PRVFUNC XSTATUS XquotaEnable(void);
PRVFUNC XSTATUS XquotaDisable(void);
PRVFUNC XBOOL xquota_intl_filter_by_user_quota(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XBOOL xquota_intl_filter_by_network_quota(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XLONG xquota_intl_sort_event_by_deletion_policy(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl);
PRVFUNC XLONG xquota_intl_sort_by_network_quota(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl);
PRVFUNC XLONG xquota_intl_sort_by_user_quota(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl);
PRVFUNC XSTATUS xquota_intl_get_program_size(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XULONG* program_size);
PRVFUNC XSTATUS xquota_intl_delete_old_events_upto_max_size(XQUOTA_ENTRY* quota_part_entry);

#ifdef XTVSER_FEATURE_USE_TMPFS
PRVFUNC XSTATUS XQUOTA_TmpFsGetConfig(_in_ XDEVMAN_LOGICAL_DEVICE_TYPE devType,_out_ XQUOTA_SETUP_DEV **quotaConfig);
#endif

extern XULONG XTVFS_GetTotalLba(void);
extern XSTATUS XCATALOG_OpenInternal ( _out_ XCATHANDLE *cat_handle, _in_ filterFUNC filter, _in_ sortFUNC sort, _in_ const XUCHAR *cat_name );
extern XSTATUS CATALOG_GetBookingType( XCATHANDLE  cat_handle, XPROGHANDLE prog_handle, XBOOL* bIsCSERBookingType, XBOOL* bIsCSERAndOtherBookingType );
extern XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XULONG delete_strategy);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Init(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_Init)

	XSTATUS		stat = XSTATUS_OK;
#ifdef XTVSER_FEATURE_XADS
	XUSHORT		i = 0;
#endif

	XDEBUG_APIENTER_0(0u, "started");

	if (XquotaIsInitialized == XFALSE)
    {
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
        stat = XDEBUG_REGISTER(XQTA, XFALSE, EXTRA_DEBUG, XQUOTA_VersionString, XDEBUG_UNIT_TEST_NONE);
#else
		stat = XDEBUG_REGISTER(XQTA, XTRUE, EXTRA_DEBUG, XQUOTA_VersionString, XDEBUG_UNIT_TEST_NONE);
#endif
		if (stat != XSTATUS_OK)
		{
			XDEBUG_WARNING_1(0u, "XDEBUG_REGISTER failed (stat = %d)", stat);
			stat = XSTATUS_OK;
		}

		XDEBUG_LOW_REPORT_0(0u, "Start low");
		XDEBUG_HIGH_REPORT_0(0u, "Start high");


		XquotaData.timeOffset = DEFAULT_XQUOTA_TIMER;
		XquotaData.flags = 0;
		XquotaData.deviceManClient = XDEVMAN_ILLEGAL_HANDLE;

        XquotaIsInitialized = XTRUE;
		XquotaIsPrepared = XFALSE;
#ifdef XTVSER_FEATURE_XADS
		for(i = 0; i < NUM_OF_CALLBACKS; i++){
					GetUsedSizeCbs[i] = XNULL;
				}

#endif
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Term(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_Term)

	XDEBUG_APIENTER_0(0u, "started");

	XquotaIsInitialized = XFALSE;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", X_OK);

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_StopDeviceActivity)
    XSTATUS stat = XSTATUS_OK;
	XDEBUG_LOW_REPORT_1(0u, "XQUOTA_StopDeviceActivity called. device:%u", hDevice);

    stat = xquota_intl_deactivate_device(hDevice);
    if(stat == XSTATUS_OK){


	    stat = ALARM_ClearREL(&XquotaData.alarm);

    }
    XDEBUG_LOW_REPORT_2(0u, "XQUOTA_StopDeviceActivity called. device:%u stat:%d", hDevice,stat);
    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_EnterMode)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_OK;
	XBOOL isPrepared = XquotaIsPrepared;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	if ((mode & (E_XMODE_PVR|E_XMODE_PDL))==0)
	{
		if (isPrepared == XTRUE)
		{
			if (action == E_XMODE_ACTION_RUN)
			{
				stat = XquotaDisable();
				XERR_GO(stat == XSTATUS_OK);

				isPrepared = XFALSE;
			}
		}
	}
	else /* one of the modes requiring XQuota is ON */
	{
		if (action == E_XMODE_ACTION_PREPARE)
		{
			stat = XquotaPrepare();
			XERR_GO(stat == XSTATUS_OK);

			isPrepared = XTRUE;
		}
      else if (action == E_XMODE_ACTION_RUN)
      {
          XDEBUG_ERROR_0(0u, "ENTER ");

         XQUOTA_ResetWarningLimits();
         XQUOTA_RecalculateUsedSize();
         is_max_quota_size_checked = XTRUE;

         XDEBUG_ERROR_0(0u, "EXIT ");
      }
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,"XQUOTA_EnterMode, stat = %d, lock_stat = %d", stat,lock_stat);
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	/*We cannot change the global variable because XQuota_UTILS_Lock/Unlock function
	depends on the value and it should not change in the middle of locked section */
	if(stat == X_OK)
	{
		XquotaIsPrepared = isPrepared;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_TimeArrived(void)
{
	if(XquotaIsPrepared)
	{
		return XquotaEnable();
	}
	else
	{
		return X_ERROR;
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Display(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_Display)

	XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	XQUOTA_UTILS_Display();

XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_2(XDEBUG_LABU_MSG_FLAG,"XQUOTA_Display, stat = %d, lock_stat = %d", stat,lock_stat);
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_Check(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_Check)

    XULONG		actualQuotaSize = 0;
    XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;
    XMSG		msg;
	XUSHORT		i = 0;
	XUSHORT		j = 0;
	XQUOTA_DISK_REFERENCE *diskRef;
	XQUOTA_ENTRY *entry;


    lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	/* Calculate all current sizes and warnings in the system for check */
	XDEBUG_LOW_REPORT_0(0u, "Calling XQUOTA_RecalculateUsedSize");

	stat = XQUOTA_RecalculateUsedSize();
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_ResetWarningLimits();
	XERR_GO(stat == XSTATUS_OK);

	/* Check whether here is enough space in the quotas */
	for(j = 0; j < XQUOTA_MAX_DEVICES; j++) {
		stat = XQUOTA_UTILS_GetDiskByIndex(j,&diskRef);
		if(stat == XQUOTA_ERR_INVALID_PARAMS) {
			stat = XSTATUS_OK;
			continue;
		}
		for (i = 0; i < XQUOTA_MAX_QUOTAS; i++) {
			stat = XQUOTA_UTILS_GetDiskEntryByIndex(diskRef,i,&entry);
			if(stat == XQUOTA_ERR_INVALID_PARAMS) {
				stat = XSTATUS_OK;
				continue;
			}
			if(entry->maxSize < entry->usedSize) {
				/* this case should have been handled in "recalculate" */
				XDEBUG_ASSERT_ZERO("");
				actualQuotaSize = 0;
			}
			else {
				actualQuotaSize= entry->maxSize - entry->usedSize;
			}

		#ifdef XTVSER_FEATURE_HDD_EXTENDER
		if(!(entry->flags & XQUOTA_ENTRY_FLAG_EXT_HDD))/*No check for eHDD*/
			{
		#endif
			/* If left space less than warning limit of a quota - send warning message to the system */
			if ((stat == XSTATUS_OK) && (actualQuotaSize < entry->warningLimit)) {
				msg.XCLASS = PSC_MSG_CLASS;
				msg.XTYPE = E_PSC_NOTIFY_INTERNAL_DISK_QUOTA_OUT_OF_SPACE;
				msg.MSG_XQUOTA_PART = entry->handle;
				msg.MSG_XQUOTA_ACTUAL_SIZE = actualQuotaSize;
				stat = XTV_SendMessage(&msg);
				XERR_OK_AB(stat);
				XDEBUG_LOW_REPORT_3(0u, "Quota:%x with free size:%d passed its warning limit:%d",
								entry->handle, actualQuotaSize, entry->warningLimit);
				MIL_LOG_3(stat, XQUOTA_WARNING_LIMIT_PASSED__QUOTA_ID_x_FREE_SIZE_d_WARNING_LIMIT_d,
							entry->handle, actualQuotaSize, entry->warningLimit);
			}
		#ifdef XTVSER_FEATURE_HDD_EXTENDER
				XQUOTA_CheckMonitorEvents(entry->handle);
			}
		#endif
		}
	}

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;


	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetWarningLimit(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pLimit)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetWarningLimit)

	XSTATUS	stat = XSTATUS_OK;
	XSTATUS	lock_stat = XSTATUS_ERROR;
	XQUOTA_ENTRY *entry;


	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	stat = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	XERR_GO(stat == XSTATUS_OK);

	/* yadler: I don't think that we should allow calling this internal API for legacy quota's */
	/* it's not clear whether adding the quota part gives the required limit */
	if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
		stat = XSTATUS_ERROR;
		XERR_OK_AB(stat);
	}

	*pLimit = 0;

	stat = XQUOTA_ResetWarningLimits();
	XERR_GO(stat == XSTATUS_OK);

	*pLimit = entry->warningLimit;


XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, warning limit = %d", (XLONG)stat, *pLimit);

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetLimitPerProgram(_in_ XCATHANDLE cat_handle,
										  _in_ XPROGHANDLE prog_handle,
										  _out_ XULONG *pLimitPerProgram)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetLimitPerProgram)

	XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;
	XULONG		max_bitrate = 0;
	XULONG		ave_bitrate = 0;
	XDURATION	quota_limit_duration = XDURATION_NULL;

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, Program hadle = %d", cat_handle, prog_handle);

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	stat=CATALOG_ComputeBitrates (cat_handle,prog_handle,&max_bitrate,&ave_bitrate);
	XERR_GO(stat == XSTATUS_OK);

	/* Gets a project warning limit value in seconds */
	stat=XSETUP_GetDiskSizeLimit (&quota_limit_duration);
	XERR_GO(stat == XSTATUS_OK);

	/* calculate the disk limit in KB */
	stat=XUTIL_DISK_ComputeApproxSizeByBitrate (quota_limit_duration,max_bitrate,
											ave_bitrate, pLimitPerProgram);

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Limit = %d", (XLONG)stat, *pLimitPerProgram);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pSize)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_MaxSizeInKB)

	XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;


	*pSize = 0;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

		stat = XQUOTA_GetMaxSizeInKBInternal(part,pSize);

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_LOW_REPORT_2(0u, "Finished with status = %d, size = %d", stat, *pSize);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pSize)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetFreeSizeInKB)

	XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;


	*pSize = 0;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	/*	TODO very inefficient */

	stat = XQUOTA_RecalculateUsedSize();
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_GetFreeSizeInKBInternal(part, pSize);
	XERR_GO(stat == XSTATUS_OK);

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, size = %d", stat, *pSize);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(	_in_ XQUOTA_PART_HANDLE part,
										_out_ XULONG* pSize)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetUsedSizeInKB)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS	lock_stat = XSTATUS_ERROR;


	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	/*	TODO very inefficient */

	stat = XQUOTA_RecalculateUsedSize();
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_GetUsedSizeInKBInternal(part, pSize);

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, size = %d", stat, *pSize);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(	_in_ XQUOTA_PART_HANDLE part,
											_out_ XDURATION* pDuration)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetMaxSizeInSeconds)

	XSTATUS		stat = XSTATUS_OK;
	XULONG		size = 0;


	*pDuration = 0;

	/* get max size in kilobytes */
	stat = XQUOTA_GetMaxSizeInKB(part,&size);

	if(stat == XSTATUS_OK) {
		/* convert kilobytes to seconds with approximate bitrate */
		stat = XQUOTA_UTILS_ConvertKBToSeconds(part, size, pDuration);
	}

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, duration = %d", stat, *pDuration);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_PART_HANDLE part,
											_out_ XDURATION* pDuration)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetFreeSizeInSeconds)
	XSTATUS		stat = XSTATUS_OK;
	XULONG		size = 0;


	*pDuration = 0;

	stat = XQUOTA_GetFreeSizeInKB(part,&size);

	if(stat == XSTATUS_OK) {
		/* convert kilobytes to seconds with approximate bitrate */
		stat = XQUOTA_UTILS_ConvertKBToSeconds(part, size, pDuration);
	}

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, duration = %d", stat, *pDuration);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_PART_HANDLE part,
											_out_ XDURATION* pDuration)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetUsedSizeInSeconds)
	XSTATUS		stat = XSTATUS_OK;
	XULONG		size = 0;


	*pDuration = 0;


	/* get free size in kilobytes */
	stat = XQUOTA_GetUsedSizeInKB(part, &size);

	/* convert kilobytes to seconds with approximate bitrate */
	if (stat == XSTATUS_OK) {
		stat = XQUOTA_UTILS_ConvertKBToSeconds(part, size, pDuration);
	}

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, duration = %d", stat, *pDuration);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_IsRecordingAllowed (	_in_ XQUOTA_PART_HANDLE part,
											_out_ XBOOL *pIsAllowed)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_IsRecordingAllowed)

	XSTATUS		stat = XSTATUS_OK;
	XSTATUS		lock_stat = XSTATUS_ERROR;
    XULONG		actualQuotaSize = 0;
	XULONG		recordingLimit = 0;
	XBOOL		quota_is_present = XFALSE;


	*pIsAllowed = XFALSE;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	stat = XQUOTA_IsPresent(part,&quota_is_present);
	XERR_GO(stat == XSTATUS_OK);

	if (quota_is_present == XFALSE) {
		stat = XQUOTA_ERR_INVALID_PARAMS;
		XERR_GO(0);
	}


	stat = XQUOTA_RecalculateUsedSize();
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_GetFreeSizeInKBInternal(part, &actualQuotaSize);
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_GetMinimumRecordingQuotaSize(part, &recordingLimit);
	XERR_GO(stat == XSTATUS_OK);

	/* recording available only if in the quota present more space than minimum recording limit */
	if(actualQuotaSize > recordingLimit) {
		*pIsAllowed = XTRUE;
	}
	else {
		*pIsAllowed = XFALSE;
		XDEBUG_LOW_REPORT_3(0u, "Not allowed recording in part: %x, remaining size:%d, limit:%d",
						part, actualQuotaSize, recordingLimit);
		MIL_LOG_3(stat, XQUOTA_RECORDING_NOT_ALLOWED__QUOTA_ID_x_FREE_SIZE_d_RECORDING_LIMIT_d,
					part, actualQuotaSize, recordingLimit );
	}

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Recording is allowed = %d", (XLONG)stat, *pIsAllowed);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetQuotaByProgramInternal(_in_ XPROGRAM_ID prog_id,
												 _out_ XQUOTA_PART_HANDLE *part)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetQuotaByProgramInternal)

	XSTATUS				stat = XSTATUS_OK;
	XSTATUS				lock_stat = XSTATUS_ERROR;
	XSTATUS				prog_handle_stat = XSTATUS_ERROR;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_APIENTER_1(0u, "Program ID = %d", prog_id);

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	stat = CATALOG_GetHandle(&cat_handle);
	XERR_GO(stat == XSTATUS_OK);

	prog_handle_stat = XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
	XERR_GO(prog_handle_stat == XSTATUS_OK);

	stat = XQUOTA_GetPartFromCatalog(cat_handle,prog_handle,part);

XDEBUG_EXIT_POINT;
	if (prog_handle_stat == XSTATUS_OK)
        prog_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	if(stat == XSTATUS_OK)
		stat = prog_handle_stat;

	if(lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (stat == XSTATUS_OK)
		stat = lock_stat;

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Quota part handle = 0x%x", (XLONG)stat, *part);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_SetMonitoringTimeInterval(XDURATION newTimeOffset)
{

    XDEBUG_DEFINE_FUNC(XQUOTA_SetMonitoringTimeInterval)

    XSTATUS stat = XSTATUS_OK;

	XDEBUG_APIENTER_1(0u, "Monitoring time interval = %d", newTimeOffset);

	XquotaData.timeOffset = newTimeOffset;

    stat = ALARM_ClearREL(&XquotaData.alarm);
    if (stat == XSTATUS_OK)
        stat = XQUOTA_TimerSet();

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_ReceiveMessage (XMSG *msg, XBOOL *b_used)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_ReceiveMessage)

	XSTATUS status = XSTATUS_OK;
	#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
	#endif

	XDEBUG_APIENTER_1(0u, "Message type = %d", msg->XTYPE);

    switch (msg->XTYPE) {
		case E_PSC_NOTIFY_INTERNAL_DISK_ACTIVATED:
			#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			devHandle = (XDEVMAN_LOGICAL_DEVICE_HANDLE)msg->info.l[0];
			status = XDEVMAN_GetDeviceInfo(devHandle,&devInfo);
			if(status == XSTATUS_OK)
			{
				/*sivakrishnal- Activate the device only if it is PVR capable. Client asks for the activation of eHDD disk if that is enabled by engine.*/
				if(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)
				status = xquota_intl_activate_device(devHandle);
			}
			#else
			status = xquota_intl_activate_device(msg->info.l[0]);
			#endif
			break;

		case E_PSC_NOTIFY_INTERNAL_DISK_DISCONNECTED:
			#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			devHandle = (XDEVMAN_LOGICAL_DEVICE_HANDLE)msg->info.l[0];
			status = XDEVMAN_GetDeviceInfo(devHandle,&devInfo);
			if(status == XSTATUS_OK)
			{
				/*sivakrishnal- Deactivate the device only if it is PVR capable. Client asks for the deactivation of eHDD disk.*/
				if(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)
				status = xquota_intl_deactivate_device(devHandle);
			}
			#else
			status = xquota_intl_deactivate_device(msg->info.l[0]);
			#endif
			break;

		case E_PSC_NOTIFY_INTERNAL_XQUOTA_TIMER:
			status = XQUOTA_Check();
			ALARM_ClearREL(&XquotaData.alarm);
			XQUOTA_TimerSet();
			break;

		default:
			break;
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)status);
    return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetPartHandle(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_in_ XQUOTA_ID id,
									_out_ XQUOTA_PART_HANDLE *part)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartHandle)

	XSTATUS status = XSTATUS_ERROR;
	int i,j;
	XQUOTA_ID qid;


	*part = XQUOTA_PART_ILLEGAL;
	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		if(XquotaData.diskRefs[i].deviceHandle == devHandle) {
			for(j = 0; j < XquotaData.diskRefs[i].entryCount; j++) {
				if(XQUOTA_UTILS_GetQuotaIDFromPart(XquotaData.diskRefs[i].entries[j],&qid) == XSTATUS_OK) {
					if(qid == id) {
						*part = XquotaData.diskRefs[i].entries[j];
						status = XSTATUS_OK;
						break;
					}
				}
			}
			break;
		}
	}


	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetNumOfParts(_in_ XQUOTA_ID id,
									_out_ XUSHORT *numParts)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetNumOfParts)

	XSTATUS status = XSTATUS_OK;


	if(id < XQUOTA_MAX_QUOTAS) {
		*numParts = XquotaData.typeParts[id].entryCount;
	}
	else {
		status = XSTATUS_ERROR;
	}

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Parts number = %d", status, *numParts);

	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetPartHandleFromIndex(	_in_ XQUOTA_ID id,
												_in_ XUSHORT idx,
												_out_ XQUOTA_PART_HANDLE *part)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartHandleFromIndex)

	XSTATUS status = XSTATUS_ERROR;

	XDEBUG_HIGH_REPORT_3(0u,"Quota id = %d, Index = %d, Quota part handle pointer = 0x%x",
		id, idx, part);

	if(id < XQUOTA_MAX_QUOTAS) {
		*part = XquotaData.typeParts[id].entries[idx];
		if(*part != XQUOTA_PART_ILLEGAL) {
			status = XSTATUS_OK;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u, "Finished with status = %d, Quota part handle = %d", status, *part);

	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetPartQuotaID(_in_ XQUOTA_PART_HANDLE part,
										_out_ XQUOTA_ID *id)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartQuotaID)
	XSTATUS status = X_OK;


	status = XQUOTA_UTILS_GetQuotaIDFromPart(part,id);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Quota id = %d", status, *id);

	return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_GetPartDeviceHandle(	_in_ XQUOTA_PART_HANDLE part,
											_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartDeviceHandle)
	XSTATUS status = X_OK;


	status = XQUOTA_UTILS_GetDevHandleFromPart(part,devHandle);

	XDEBUG_EAPIEXIT_2(0u, "Finished with status = %d, Device handle = %d", status, *devHandle);

	return status;
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_IsPresent(_in_ XQUOTA_PART_HANDLE part,
								_out_ XBOOL* pIs_present)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_IsPresent)

	XSTATUS status = XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XQUOTA_ENTRY *entry;


	*pIs_present = XFALSE;
	/* lock xquota */
	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	status = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	XERR_GO(status == XSTATUS_OK);

	if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
		*pIs_present = XTRUE;
		XDEBUG_LOW_REPORT_1(0u, "Legacy quota type %d",part);
	}

	if(entry->flags & XQUOTA_ENTRY_FLAG_ACTIVE) {
		*pIs_present = XTRUE;
	}

XDEBUG_EXIT_POINT;
	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;


	return status;
}


#ifdef  XTVSER_FEATURE_XADS
PUBFUNC XSTATUS XPSCHED_XQUOTA_Register(_in_ XPSCHED_XQUOTA_GetUsedSizeNfy get_used_size_cb,
	_out_ XQUOTA_USER_HANDLE *handle)
{
	XDEBUG_DEFINE_FUNC(XPSCHED_XQUOTA_Register);

	XSTATUS status = XSTATUS_OK;
	int i = 0;
	*handle = XQUOTA_ILLEGAL_HANDLE;

	if (status == XSTATUS_OK)
{
		for (i = 0; i < NUM_OF_CALLBACKS; i++) {
			if ((GetUsedSizeCbs[i] == XNULL) && ((*handle) == XQUOTA_ILLEGAL_HANDLE)) {
				GetUsedSizeCbs[i] = get_used_size_cb;
				*handle = i;
			}
		}
	}

	XDEBUG_ASSERT(*handle != XQUOTA_ILLEGAL_HANDLE);

	return status;
}

/*---------------------------------------------------------------------------*/

PUBFUNC XSTATUS XPSCHED_XQUOTA_UnRegister(_in_ XQUOTA_USER_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(XPSCHED_XQUOTA_UnRegister);

	XSTATUS status = XSTATUS_OK;

	GetUsedSizeCbs[handle] = XNULL;

	return status;
			}

#endif

/*===========================================================================*/



#ifdef XTVSER_FEATURE_HDD_EXTENDER

PUBFUNC XSTATUS XQUOTA_SetDeviceActiveState(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE DeviceHandle, _in_ XBOOL DeviceReady)
/*!<
  \Description: Activate or deavtivate the eHDD device.
  \Parameters:
      \- Devicehandle : Device Handle of the Device.
      \- DeviceReady : Boolean Value.

  \Returns:Status
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_SetDeviceActiveStatus)
    XSTATUS status = XSTATUS_ERROR;
	if(DeviceReady == XTRUE)
	{
		status = xquota_intl_activate_device(DeviceHandle);
		XDEBUG_LOW_REPORT_2(0u, "Status is: %d after Activating eHDD devHandle: %x",status,DeviceHandle);
	}
	else
	{
		status = xquota_intl_deactivate_device(DeviceHandle);
		XDEBUG_LOW_REPORT_2(0u, "Status is: %d after Deactivating eHDD devHandle: %x",status,DeviceHandle);
	}

    return status;
}

PUBFUNC XSTATUS XQUOTA_RegisterClient(_in_ char* client_name, _in_ void* client_data, _in_ MonitorCallback callback, _out_ XULONG* client_id)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_RegisterClient)

    XSTATUS status = XSTATUS_ERROR;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XULONG i = 0;

	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	*client_id = XQUOTA_ILLEGAL_CLIENT_ID;

	for(i=0; i<MAX_XQUOTA_CLIENTS; i++)
	{
		if(XquotaClients[i].clientID == XQUOTA_ILLEGAL_CLIENT_ID)
		{
		    XQUOTA_ClearClient(&XquotaClients[i]);
			strncpy(XquotaClients[i].clientName,client_name,XQUOTA_CLIENT_NAME_MAX_SIZE);
			XquotaClients[i].clientData = client_data;
			XquotaClients[i].callBackFunc = callback;
			*client_id = i;
			XquotaClients[i].clientID = i;
			status = XSTATUS_OK;
			break;
		}
	}

	XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;
	XDEBUG_LOW_REPORT_3(0u, "Status is: %d after registering client: %s and returned clientID: %lu ",status,client_name,*client_id);
	return(status);
}

PUBFUNC XSTATUS XQUOTA_UnregisterClient(_in_ XULONG client_id)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UnregisterClient)

    XSTATUS status = XSTATUS_OK;
    XSTATUS lock_stat = XSTATUS_ERROR;

    lock_stat = XQUOTA_UTILS_Lock();
    XERR_GO(lock_stat == XSTATUS_OK);

	XDEBUG_ASSERT(client_id < MAX_XQUOTA_CLIENTS);
	XDEBUG_ASSERT(XquotaClients[client_id].clientID != XQUOTA_ILLEGAL_CLIENT_ID);

	XQUOTA_ClearClient(&XquotaClients[client_id]);

	XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;
	XDEBUG_LOW_REPORT_2(0u, "Status is: %d after unregistering clientID: %lu ",status,client_id);
	return(status);

}


PUBFUNC XSTATUS XQUOTA_MonitorPart(_in_ XULONG client_id, _in_ XQUOTA_MONITOR_PART* monitor_part)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_MonitorPart)

    XSTATUS status = XSTATUS_ERROR;
    XSTATUS lock_stat = XSTATUS_ERROR;

    lock_stat = XQUOTA_UTILS_Lock();
    XERR_GO(lock_stat == XSTATUS_OK);

	XDEBUG_ASSERT(client_id < MAX_XQUOTA_CLIENTS);
	XDEBUG_ASSERT(XquotaClients[client_id].clientID != XQUOTA_ILLEGAL_CLIENT_ID);
	XDEBUG_ASSERT(monitor_part != NULL);

	status = XQUOTA_UTILS_SetMonitorEvents(&XquotaClients[client_id],monitor_part);

	XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;
	XDEBUG_LOW_REPORT_2(0u, "Status is: %d for clientID: %lu ",status,client_id);
	return(status);

}

#endif

/*****************************************************************************************************************/
/******************************************** PRIVATE FUNCTIONS **************************************************/
/*****************************************************************************************************************/

PRVFUNC void xquota_intl_deviceman_callback(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
	XDEVMAN_STATE_TYPE stateType,
	XUSHORT oldState,
	XUSHORT newState,
	XULONG nData)
	/*!<
	\Description: Callback function for device manager notifications to PSC. If disk power state
	has changed - sends notification to PSC.
	\Parameters:
	\- data : User data transfered from device manager (currently null).
	\- eventData1 : Parameter no. 1 from device manager.
	\- eventData2 : Parameter no. 2 from device manager.
	\Returns:
	\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(xquota_intl_deviceman_callback)

		XMSG msg;

	XDEBUG_LOW_REPORT_4(0u, "DeviceManCallback - DevHandle: %x, stateType: %d state: %d was %d\n", devHandle, stateType, newState, oldState);

	switch (stateType) {
	case XDEVMAN_STATE_TYPE_ACTIVATION:
		/*	if state doesn't change, ignore message */
		XJMP_GO(oldState != newState);

		msg.XCLASS = PSC_MSG_CLASS;
		msg.info.l[0] = devHandle;
		switch (newState) {
		case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
			msg.XTYPE = E_PSC_NOTIFY_INTERNAL_DISK_ACTIVATED;
			XTV_SendMessage(&msg);
			break;
		case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
			msg.XTYPE = E_PSC_NOTIFY_INTERNAL_DISK_DISCONNECTED;
			XTV_SendMessage(&msg);
			break;
		default:
			/* Anything else from active is an inactivation */
			if (oldState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
				msg.XTYPE = E_PSC_NOTIFY_INTERNAL_DISK_DISCONNECTED;
				XTV_SendMessage(&msg);
			}
			break;
		}
		break;

	case XDEVMAN_STATE_TYPE_DISK_SUSPEND:
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	case XDEVMAN_STATE_TYPE_RELEASE_DISK:
#endif
		DEVICEMAN_CommandStatusCallback(XquotaData.deviceManClient, DEVICEMAN_NOTIFY_COMMAND_TAG(nData), E_COMMAND_STATUS_SUCCESS);
		break;
	default:
		break;
	}

	XDEBUG_EXIT_POINT;
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS xquota_intl_activate_device(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle)
/** @brief Upon message of device activation sets up the quotas
  * @param[in] devHandle Handle of activated device
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(xquota_intl_activate_device)

	XSTATUS status = X_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XQUOTA_DISK_REFERENCE *diskRef = XNULL;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
	XQUOTA_SETUP_DEV *quotaConfig = XNULL;
	XCHAR drvLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH] = "";

	XQUOTA_UTILS_Display();

    lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	status = XDEVMAN_GetDeviceInfo(devHandle,&devInfo);
	XERR_GO(status == XSTATUS_OK);

	if( (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) &&
	    (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM) &&
		(devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION) ) {
		status = XSTATUS_ERROR;
	}
	XERR_GO(status == XSTATUS_OK);

	/*	disk must be active */
	if(devInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
	{
		XJMP_GO(0);
	}

	status = XQUOTA_UTILS_DevHandle2DiskRef(devHandle,&diskRef);
	if(status == XSTATUS_OK) {
		XDEBUG_HIGH_REPORT_1(0u, "Reactivate devHandle %x\n",devHandle);
	}
	else {	/* create new disk structure */
		XDEBUG_HIGH_REPORT_1(0u, "Activate devHandle %x\n",devHandle);
		status = XQUOTA_AllocateDisk(devHandle,&diskRef);
	}
	XERR_GO(status == XSTATUS_OK);

	strncpy((char *)drvLetter,(char *)devInfo.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);

	status = XUTIL_DriveSizeInKB(drvLetter,&(diskRef->size));
	XERR_GO(status == XSTATUS_OK);

	diskRef->devType = devInfo.deviceType;

/* Depending on project requirement, XTVSER_CONFIG_QUOTA_DVRLITE can be enabled along with XTVSER_DVRLITE_CONFIG_NETWORK_QUOTA_X in defines.mk to
make use of disk quota configuration meant for different sized HDDs in any kind of box configuration (i.e, XTVFS\EXT2 based DVRLite\PVR) */
#if XTVSER_FEATURE_USE_TMPFS
    if(devInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM)
    {
        status = XQUOTA_TmpFsGetConfig(devInfo.deviceType, &quotaConfig);
        XERR_GO(status == XSTATUS_OK);
        status = XQUOTA_SetDiskQuotas(diskRef,quotaConfig);
        XERR_GO(status == XSTATUS_OK);
    }
#endif    
#ifdef XTVSER_CONFIG_QUOTA_DVRLITE
	status = XQUOTA_GetConfig(devInfo.deviceType, &quotaConfig);
	XERR_GO(status == XSTATUS_OK);

	if(quotaConfig->cb == XNULL){
		status = XQUOTA_SetDiskQuotas(diskRef,quotaConfig);
	}
	else{
		XquotaSetDiskQuotasCb(diskRef,quotaConfig);
	}
#else
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
if(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) { /* TBD - Use device type instead of capability if Device man can give correct device type*/
	/*	to support the obsolete "hidden space" scheme from XTVFS	*/
	status = XQUOTA_GetHiddenSpaceConfig(devHandle ,diskRef,&quotaConfig);
	if(status == XSTATUS_OK) {
		status = XQUOTA_SetDiskQuotas(diskRef,quotaConfig);
		XJMP_GO(0);
	}
}
#ifdef XTVSER_FEATURE_HDD_EXTENDER
else
{
	status = XQUOTA_GetConfig(devHandle, &quotaConfig);
	XERR_GO(status == XSTATUS_OK);

	if(quotaConfig->cb == XNULL){
		status = XQUOTA_SetDiskQuotas(diskRef,quotaConfig);
	}
	else{
#ifdef XTVSER_CONFIG_QUOTA_DVRLITE
		XquotaSetDiskQuotasCb(diskRef,quotaConfig);
#endif
	}

}
#endif
#else

#ifdef XQUOTA_USE_XTVFS_HIDDEN
	if(devInfo.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) {
		/*	to support the obsolete "hidden space" scheme from XTVFS	*/
		status = XQUOTA_GetHiddenSpaceConfig(devHandle ,diskRef,&quotaConfig);
		if(status == XSTATUS_OK) {
			status = XQUOTA_SetDiskQuotas(diskRef,quotaConfig);
			XJMP_GO(0);
		}
	}
#endif

#endif

#endif

XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;

	XQUOTA_UTILS_Display();

	return(status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS xquota_intl_deactivate_device(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle)
/** @brief Upon message of device deactivation removes the quotas
  * @param[in] devHandle Handle of activated device
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(xquota_intl_deactivate_device)

	XSTATUS status = X_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;
	XQUOTA_DISK_REFERENCE *diskRef = XNULL;
	int i = 0;

	XQUOTA_UTILS_Display();

    lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	XDEBUG_LOW_REPORT_1(0u, "Deactivate devHandle %x\n",devHandle);

	status = XQUOTA_UTILS_DevHandle2DiskRef(devHandle,&diskRef);
	XERR_GO(status == XSTATUS_OK);

	for(i = 0; i < diskRef->entryCount; i++) {
		/* TODO notify other clients */

		/* RCM notification */
		status = XQUOTA_RCMNotification(diskRef->entries[i],XQUOTA_RCM_EVENT_DISK_DISABLED);

		/* XCLIENT notification */
        status = XCLIENT_NotifyEvent(E_XQUOTA_NOTIFY_QUOTA_PART_DISABLED,diskRef->entries[i],0,XCLIENT_ILLEGAL_ID);

		/* do actual release */
		status = XQUOTA_UTILS_ReleasePart(diskRef->entries[i]);
	}
	status = XQUOTA_ReleaseDisk(devHandle);

XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;

	XQUOTA_UTILS_Display();
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
       ALARM_ClearREL(&XquotaData.alarm);
#endif
	return(status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_SetDiskQuotas(_in_ XQUOTA_DISK_REFERENCE *diskRef,
										_in_ XQUOTA_SETUP_DEV *config)
/** @brief Upon message of device activation sets the quotas
  * @param[in] diskRef Pointer to structure containing disk quota info
  * @param[in] config Pointer to configuration structure
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_SetDiskQuotas)

	int i;
	XSTATUS status = XSTATUS_ERROR;
	XQUOTA_ENTRY *entry;
	XULONG remainingSize;
	XULONG kbSize;

	#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XULONG eHDDFlag = 0x0;
	XDEVMAN_LOGICAL_DEVICE_INFO		device_info;
	XDEVMAN_GetDeviceInfo(diskRef->deviceHandle, &device_info);
	if(!(device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR))
		eHDDFlag = XQUOTA_ENTRY_FLAG_EXT_HDD; /*sivakrishnal - Set flag as eHDD*/
	#endif

	/* usable space is total - unassigned */
	diskRef->unassigned = config->unassigned;
	remainingSize = diskRef->size - diskRef->unassigned;

	for(i = 0; i < config->quotaCount; i++) {
		status = XQUOTA_UTILS_AllocatePart(diskRef->diskID,config->quotas[i].id,&(diskRef->entries[i]));
		if(status != XSTATUS_OK) {
			break;
		}
		status = XQUOTA_UTILS_PartHandle2PartEntry(diskRef->entries[i],&entry);
		if(status != XSTATUS_OK) {
			break;
		}
		entry->quotaType = config->quotas[i].id;
		switch(config->quotas[i].sizeType) {
			case XQUOTA_SETUP_SIZE_PCT:
				if((diskRef->size / 100 * config->quotas[i].size) <= remainingSize) {
					entry->maxSize = diskRef->size / 100 * config->quotas[i].size;
					remainingSize -= entry->maxSize;
				}
				else {
					status = XQUOTA_ERR_OVER_SIZE;
					/* ERROR the requested size isn't available */
				}
				break;
			case XQUOTA_SETUP_SIZE_KB:
				if(config->quotas[i].size <= remainingSize) {
					entry->maxSize = config->quotas[i].size;
					remainingSize -= entry->maxSize;
				}
				else {
					status = XQUOTA_ERR_OVER_SIZE;
					/* ERROR the requested size isn't available */
				}
				break;
			case XQUOTA_SETUP_SIZE_SEC:
				status = XQUOTA_UTILS_ConvertSecondsToKB(entry->quotaType,config->quotas[i].size,&kbSize);
				if(status == XSTATUS_OK) {
					if(kbSize <= remainingSize) {
						entry->maxSize = kbSize;
						remainingSize -= entry->maxSize;
					}
					else {
						status = XQUOTA_ERR_OVER_SIZE;
						/* ERROR the requested size isn't available */
					}
				}
				break;

			case XQUOTA_SETUP_SIZE_REMAIN:
				if(remainingSize > 0) {
					entry->maxSize = remainingSize;
					remainingSize = 0;
					entry->flags |= XQUOTA_ENTRY_FLAG_DEFAULT;
				}
				else {
					status = XQUOTA_ERR_OVER_SIZE;
					/* ERROR the requested size isn't available */
				}
				break;
			default:
				status = XQUOTA_ERR_INVALID_PARAMS;
				break;
		}
		if(status != XSTATUS_OK) {
			break;
		}
		entry->warningLimit = 0;	/*	no recordings yet... */
		entry->flags |= XQUOTA_ENTRY_FLAG_ACTIVE;
		#ifdef XTVSER_FEATURE_HDD_EXTENDER
		/*sivakrishnal - Flag the part as eHDD*/
		entry->flags |= eHDDFlag;
		#endif
		XDEBUG_LOW_REPORT_2(0u, "Quota established: type %d, size %lu",	entry->quotaType,entry->maxSize);
	}
	diskRef->flags |= XQUOTA_DISK_FLAG_ACTIVE;
	diskRef->unusedSize = remainingSize;
	diskRef->entryCount = i;

		/* TODO notify other clients of new part(s) */

	for(i = 0; i < diskRef->entryCount; i++) {
		/* RCM notification */
		status = XQUOTA_RCMNotification(diskRef->entries[i],XQUOTA_RCM_EVENT_DISK_ENABLED);

		/* XCLIENT notification */
        status = XCLIENT_NotifyEvent(E_XQUOTA_NOTIFY_QUOTA_PART_ENABLED,diskRef->entries[i],0,XCLIENT_ILLEGAL_ID);
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_GetMaxSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part,
												_out_ XULONG* pSize)
/** @brief Gets the total size of the named part
  * @param[in] part Handle of part
  * @param[out] pSize Maximum space in quota part
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_MaxSizeInKBInternal)

	XSTATUS	status = XSTATUS_OK;
	XQUOTA_ENTRY *entry;

	*pSize = 0;

	status = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	if(status == XSTATUS_OK) {
		/* legacy support */
		if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
			status = XQUOTA_GetQuotaTypeTotal((XQUOTA_ID)part,XQUOTA_STAT_TOTAL_SIZE,pSize);
		}
		else {
			*pSize = entry->maxSize;
		}
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_GetUsedSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part,
												_out_ XULONG* pSize)
/** @brief Gets the total used size of the named part
  * @param[in] part Handle of part
  * @param[out] pSize Used space of quota part
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetUsedSizeInKBInternal)

	XSTATUS	status = XSTATUS_OK;
	XQUOTA_ENTRY *entry;

	*pSize = 0;

	status = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	if(status == XSTATUS_OK) {
		/* legacy support */
		if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
			status = XQUOTA_GetQuotaTypeTotal((XQUOTA_ID)part,XQUOTA_STAT_USED_SIZE,pSize);
		}
		else {
			*pSize = entry->usedSize;
		}
	}

	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_GetFreeSizeInKBInternal(	_in_ XQUOTA_PART_HANDLE part,
												_out_ XULONG* pSize)
/** @brief Gets the total free size of the named part
  * @param[in] part Handle of part
  * @param[out] pSize Free space of quota part
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetFreeSizeInKBInternal)

	XSTATUS	status = XSTATUS_OK;
	XULONG usedSize;
	XULONG maxSize;

	*pSize = 0;

	status = XQUOTA_GetUsedSizeInKBInternal(part, &usedSize);
	XERR_OK_GO(status);

	status = XQUOTA_GetMaxSizeInKBInternal(part, &maxSize);
	XERR_OK_AB(status);

	if (maxSize >= usedSize) {
		*pSize = maxSize - usedSize;
	} else {
		/* this case should have been handled in "recalculate" */
		XDEBUG_ASSERT_ZERO("");
		*pSize = 0;
	}

XDEBUG_EXIT_POINT;
	return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_ResetWarningLimits(void)
/** @brief Recalculates the warning limits of parts being recorded to
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_ResetWarningLimits)

	XSTATUS			stat = XSTATUS_OK;
	XSTATUS				cat_lock_stat = XSTATUS_ERROR;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID			prog_id = XPROGRAM_ID_ILLEGAL;
	XUSHORT i;
	RECORD_HANDLE		rec_handles[RECORD_MAX_HANDLES_NUM];
	XULONG				handles_num = 0;
	XQUOTA_PART_HANDLE part;
	XULONG limitPerProgram = 0;
	XULONG threshold = 0;
	XQUOTA_ENTRY *entry;

	XQUOTA_UTILS_ClearWarningLimits();

	/* add basic 7 min (threshold) to each entry warning limit */
	for (i = 1 ; i < XQUOTA_MAX_PARTS; i++) {

		#ifdef XTVSER_FEATURE_HDD_EXTENDER
		if(XquotaData.entries[i].flags & XQUOTA_ENTRY_FLAG_EXT_HDD)
			continue; /* No need to set warning limit for eHDD*/
		#endif
		stat = XQUOTA_GetMinimumRecordingQuotaSize(XquotaData.entries[i].handle, &threshold);
		XERR_GO(stat == XSTATUS_OK);

		XquotaData.entries[i].warningLimit += threshold;
	}

	/* for each recording, add 7 min to matching part */
	stat = CATALOG_GetHandle(&cat_handle);
	XERR_GO(stat == XSTATUS_OK);

	cat_lock_stat = XCATALOG_Lock (cat_handle);
	stat = cat_lock_stat;
	XERR_GO(stat == XSTATUS_OK);

	/* get all recordings that are present in the system at the moment */
	stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM,rec_handles,&handles_num);
	XERR_GO(stat == XSTATUS_OK);

	for (i=0; (i<handles_num) && (stat == XSTATUS_OK); i++) {

        stat = Record_GetProgram(rec_handles[i], &prog_id);
		if(stat != XSTATUS_OK) {
			continue;
		}

		stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
		if(stat != XSTATUS_OK) {
			continue;
		}

		/* Get warning limit per one recording */
		stat = XQUOTA_GetLimitPerProgram(cat_handle,prog_handle, &limitPerProgram);
		if(stat != XSTATUS_OK) {
			continue;
		}

		stat = XQUOTA_GetPartFromCatalog(cat_handle,prog_handle,&part);
		if(stat != XSTATUS_OK) {
			stat = XSTATUS_OK; /* RB start entry are known do be problematic */
			continue;
		}

		stat = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
		if(stat != XSTATUS_OK) {
			stat = XSTATUS_OK; /* RB start entry are known do be problematic */
			continue;
		}

		entry->warningLimit += limitPerProgram;
		XDEBUG_LOW_REPORT_3(0u, "part:0x%x, add limit:%u, prog:%u", part, limitPerProgram, prog_handle);
	}


XDEBUG_EXIT_POINT;

	if(cat_lock_stat == XSTATUS_OK)
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
	if(stat == XSTATUS_OK)
		stat = cat_lock_stat;
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XQUOTA_RecalculateUsedSize(void)
/** @brief Recalculates the usage of all quota parts
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_RecalculateUsedSize)

	XSTATUS				stat = XSTATUS_OK;
	XSTATUS				cat_lock_stat = XSTATUS_ERROR;
	XSTATUS				prog_handle_stat = XSTATUS_ERROR;

	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;

	XULONG				num = 0;
	#ifdef XTVSER_FEATURE_XADS
	XUSHORT			 cb_id = 0;
	#endif
	XUSHORT				i = 0;
	XULONG				prog_size = 0, total_size = 0;
	XBOOL				isDeleted = XFALSE;
	XBOOL				isReviewBuffer = XFALSE;
	RB_HANDLE			rb_handles[RB_MAX_HANDLE];
	XULONG				num_handles = 0;

	XBOOL				isRcmDeleted = XFALSE;

	XQUOTA_PART_HANDLE part;
	XQUOTA_ENTRY *entry;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XCHAR diskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
#else
	XCHAR diskLabel[XCATALOG_DISK_LABEL_LEN];
#endif

	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle;
	XDEVMAN_LOGICAL_DEVICE_HANDLE dev_Handle = XDEVMAN_ILLEGAL_HANDLE;

	#ifdef XTVSER_FEATURE_XADS
	XULONG				cb_used_size_in_kb = 0;
	#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    XBOOL  is_fusion_rec = XFALSE;
    XUCHAR file_name [XFILE_NAME_MAX_LEN] = {'\0'};
    XUCHAR prev_file_name [XFILE_NAME_MAX_LEN] = {'\0'};
#endif

#ifndef FUSION_PVR_PLAYBACK_SUPPORT
	stat = CATALOG_GetHandle(&cat_handle);
#else
	stat = CATALOG_GetSortedByFileNameHandle(&cat_handle);
#endif
	XERR_GO(stat == XSTATUS_OK);

	cat_lock_stat = XCATALOG_Lock (cat_handle);
	stat = cat_lock_stat;
	XERR_GO(stat == XSTATUS_OK);

	XQUOTA_UTILS_ClearUsedSize();

	/* for ghost size calculations */
    stat = XquotaCacheDiskFreeSize();
	XERR_AB(stat == XSTATUS_OK);

	/* first calculate size of RB files if it is quota for review buffer */
	/* Currently, it is hardcoded. In future should calculate size of every event for every quota */
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	stat = RB_GetRecHandles(RB_MAX_HANDLE, rb_handles, &num_handles);
#else
	stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &num_handles);
#endif
	XDEBUG_LOW_REPORT_2 (0u, "NoOfActive RBs : %d stat:%d", num_handles, stat );

	for (i = 0; (i<num_handles) && (stat == XSTATUS_OK); i++) {

		stat = RB_GetTotalDiskSize(rb_handles[i], &prog_size);
		if(stat != XSTATUS_OK) {
			stat = X_OK;
			continue;
		}

		/* PD 9/11/08 don't need RB if it takes no space */
		/* yadler 13/1/09 if removed RB functions return garbage */
		if(prog_size == 0) {
			continue;
		}

		stat = RB_GetRbDiskLabel(rb_handles[i],(XUCHAR *)&diskLabel[0]);
		XERR_GO(stat == XSTATUS_OK);

		stat = XQUOTA_UTILS_DiskLabel2DevHandle(diskLabel,&devHandle);
		if(stat == XDEVMAN_ERR_NOT_FOUND)
		{
			stat = X_OK;
			continue;
		}
		XERR_GO(stat == XSTATUS_OK);

		XERR_GO(devHandle != XDEVMAN_ILLEGAL_HANDLE);

		stat = XQUOTA_GetPartHandle(devHandle,XQUOTA_FOR_REVIEW_BUFFER,&part);
		if(stat != XSTATUS_OK) {
			XDEBUG_ERROR_2(0u, "WARNING: Unknown quota part: %x / %d",devHandle,XQUOTA_FOR_REVIEW_BUFFER);
		}
		XERR_GO(stat == XSTATUS_OK);

		stat = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
		XERR_GO(stat == XSTATUS_OK);

		entry->usedSize += prog_size;
		XDEBUG_LOW_REPORT_3(0u, "part:0x%x, RB (%d) size:%d", part, i, prog_size);

		#ifdef XTVSER_FEATURE_XADS
		for(cb_id = 0; cb_id < NUM_OF_CALLBACKS; cb_id++)
		{
			if(GetUsedSizeCbs[cb_id] != XNULL)
			{
				stat = GetUsedSizeCbs[cb_id](entry->quotaType, &cb_used_size_in_kb);
				XERR_GO(stat == XSTATUS_OK);

				entry->usedSize += cb_used_size_in_kb;
			}
		}

		#endif
	}


	/* get number of elements in the catalog */
	stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & num);

	for (i=0; i < num; i++)
	{
		prog_size = 0;
		total_size = 0;

		/* if there is a program handle, free it */
		if(prog_handle_stat == XSTATUS_OK)
		{
			prog_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
			prog_handle_stat = XSTATUS_ERROR;
		}

		prog_handle_stat = XINFO_Get_Item(cat_handle, &prog_handle, i);
		if (prog_handle_stat != X_OK)
		     prog_handle = XPROGHANDLE_ILLEGAL;

		stat = prog_handle_stat;
		if(stat != XSTATUS_OK)
		{
			continue;
		}

		{
		     #ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
             XCHAR disk_Label[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
			 #else
		     XCHAR disk_Label[XCATALOG_DISK_LABEL_LEN];
			 #endif
		     XULONG quotaID;

		     part = XQUOTA_PART_ILLEGAL;
		     stat = XINFO_Read_Prop_Num(cat_handle,prog_handle,E_XCATALOG_PROP_DISK_QUOTA_ID,&quotaID);
		     if (stat == XSTATUS_OK)
		     {
			  disk_Label[0] = '\0';
			  #ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			  stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,(XUCHAR *)disk_Label);
			  #else
			  stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_DISK_LABEL,(XUCHAR *)disk_Label);
			  #endif
		     }
		     if (stat == XSTATUS_OK)
		     {
			  if (*disk_Label != 0)
			  {
			       stat = XQUOTA_UTILS_DiskLabel2DevHandle(disk_Label,&dev_Handle);
			       if (stat == X_OK)
				    stat = XQUOTA_GetPartHandle(dev_Handle,quotaID,&part);
			  }
			  else
			  {
			       /* A warning that Its a known issue for
				* RB start entries */
			       stat = XSTATUS_ERROR;
			  }
		     }
		}
		if(stat != XSTATUS_OK) {
			stat = XSTATUS_OK;	/* skip this entry..... */
			continue;
		}

		stat = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
		if(stat != XSTATUS_OK) {
			continue;
		}

		/* no calculations for deleted items */
		stat = XINFO_Is_Delete (cat_handle, prog_handle, &isDeleted);
		if(stat != XSTATUS_OK) {
			continue;
		}

		/* no calculations for RCM marked for delete items */
		stat = XINFO_Read_Prop_Bool (cat_handle,prog_handle,
				E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,&isRcmDeleted);
		if(stat != XSTATUS_OK) {
			continue;
		}

		if (stat == X_OK)
		{
              	  stat = XINFO_Read_Prop_Bool (cat_handle,prog_handle,
					E_XCATALOG_PROP_RB_SIZE_COUNTED,&isReviewBuffer);
		}

        	if (isReviewBuffer == XTRUE) {
                     stat = XCATALOG_SetPropBool (cat_handle,prog_handle,
					E_XCATALOG_PROP_RB_SIZE_COUNTED, XFALSE);
		}

        	if(stat != XSTATUS_OK) {
			continue;
		}

		if ((isDeleted) || (isReviewBuffer)) {
			/* assuming only one skip reason */
			XDEBUG_LOW_REPORT_3(0u, "part:0x%x, skiped prog:%d. reason:(%s)", part, prog_handle,
				isDeleted ? "deleted" : isReviewBuffer ? "RB" : "unknown");
			continue;
		}

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
		}

		if (stat == X_OK)
		{
			stat = CATALOG_GetProgramFileName (cat_handle,	prog_handle, file_name);
		}

		XDEBUG_LOW_REPORT_5(0u, "prog_handle:0x%x prev_file_name:%s, file_name:%s, is_fusion_rec:%d, stat:%d", prog_handle, prev_file_name, file_name, is_fusion_rec, stat);

		/*
		 * In fusion, back to back recordings are stored in same file. So while calculating the
		 * used size, add the size of the folder containing back to back recordings only once.
		 */
		if(is_fusion_rec == XTRUE)
		{
			if(strncmp(prev_file_name,file_name,XFILE_NAME_MAX_LEN) == 0)
			{
				XDEBUG_LOW_REPORT_0(0u, "already added this file's size.. continue..");
				continue;
			}
			else
			{
				strncpy(prev_file_name,file_name,XFILE_NAME_MAX_LEN);
				stat = CATALOG_GetProgramSizeInKB(cat_handle, prog_handle, &prog_size);
				if(stat != X_OK)
				{
					/* it is possible that the device is removed - edge case, but not bug */
					stat = X_OK;
					continue;
				}
				XDEBUG_LOW_REPORT_3(0u, "prog_handle:0x%x file_name:%s size:%d",prog_handle,file_name,prog_size);
			}
		}
		else
#endif
        {
            /*  calculate only sizes of the recorded or recording events */
            if (XquotaEventIsEnded(cat_handle, prog_handle) == XTRUE) {
                stat = XINFO_Read_Prop_Num(cat_handle, prog_handle,
                        E_XCATALOG_PROP_PROGRAM_SIZE_KB, &prog_size);
                XDEBUG_LOW_REPORT_3(0u, "part:0x%x, Ended prog:%d size:%d", part, prog_handle, prog_size);
            }
            else if (XquotaEventIsActive(cat_handle, prog_handle) == XTRUE) {
                stat = CATALOG_GetProgramSizeInKB(cat_handle, prog_handle, &prog_size);
                if(stat != X_OK)
                {
                    /* it is possible that the device is removed - edge case, but not bug */
                    stat = X_OK;
                    continue;
                }
                XDEBUG_LOW_REPORT_3(0u, "part:0x%x, Active prog:%d size:%d", part, prog_handle,prog_size);
            }
            /* else prog_size must be 0 */
        }
		/* if pre-reserved bit is on, take the expected size value */
#ifdef XTVSER_FEATURE_PDL
		stat = XquotaHandlePreReserved(cat_handle, prog_handle, &prog_size);
		XERR_OK_AB(stat);
#endif /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

		if(stat == X_OK)
		{
			stat = XINFO_Read_Prop_Num(cat_handle, prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB, &total_size);
		}
		XDEBUG_LOW_REPORT_3(0u, "part:0x%x, Ended prog:%d size:%d", part, prog_handle, total_size);
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		if(stat==X_OK)
		{
			XULONG booking_type;

			stat = XCATALOG_GetPropNumber (
											cat_handle,
											prog_handle,
											E_XCATALOG_PROP_BOOKING_TYPE,
											&booking_type );

			//printf ( "\nMY_DEBUG (%s %d)> stat:%d\n", __FILE__, __LINE__, stat );

			/* Event is not booked as prime time only */
			if((stat == X_OK)&&((booking_type&F_XBOOKING_TYPE_CSER) != 0))
			{
					XQUOTA_ENTRY 			*prime_time_entry=XNULL;
					XQUOTA_PART_HANDLE 	prime_time_part;

					/* if RCM marked to delete, don't count in size and add size to chached disk free size, so that
					   ghost event calculation will consider this space avaliable */
					//printf ( "\nMY_DEBUG (%s %d)>\n", __FILE__, __LINE__ );
					stat = XQUOTA_GetPartHandle(dev_Handle,XQUOTA_ID_NETWORK,&prime_time_part);
					//printf ( "\nMY_DEBUG (%s %d)>\n", __FILE__, __LINE__ );

					if(stat==X_OK)
					{
						stat = XQUOTA_UTILS_PartHandle2PartEntry(prime_time_part,&prime_time_entry);
					}
					//printf ( "\nMY_DEBUG (%s %d)>\n", __FILE__, __LINE__ );

					if (isRcmDeleted == XTRUE)
					{
						prime_time_entry->cachedDiskFreeSize += prog_size + total_size;

						XDEBUG_LOW_REPORT_3(0u, "part:0x%x, skiped prog:%d. reason:(%s)", prime_time_part, prog_handle,
							"RCM deleted");
						continue;
					}
					//printf ( "\nMY_DEBUG (%s %d)>\n", __FILE__, __LINE__ );

					/* add the used size at last */
					prime_time_entry->usedSize += prog_size + total_size;

					XDEBUG_LOW_REPORT_3(0u, "part:0x%x,Used size :%lu prog_size:%d", part,entry->usedSize, prog_size);
					if((booking_type&F_XBOOKING_TYPE_EXPLICIT) == 0)
							continue;
			}
			//printf ( "\nMY_DEBUG (%s %d)>\n", __FILE__, __LINE__ );
			/* if RCM marked to delete, don't count in size and add size to chached disk free size, so that
			   ghost event calculation will consider this space avaliable */
			if (isRcmDeleted == XTRUE)
			{
				entry->cachedDiskFreeSize += prog_size + total_size;
				XDEBUG_LOW_REPORT_3(0u, "part:0x%x, skiped prog:%d. reason:(%s)", part, prog_handle,
					"RCM deleted");
				continue;
			}

			/* add the used size at last */
			entry->usedSize += prog_size + total_size;

			XDEBUG_LOW_REPORT_3(0u, "part:0x%x,Used size :%lu prog_size:%d", part,entry->usedSize, prog_size);
		}
#else
		/* if RCM marked to delete, don't count in size and add size to chached disk free size, so that
		   ghost event calculation will consider this space avaliable */
		if (isRcmDeleted == XTRUE) {

			entry->cachedDiskFreeSize += prog_size + total_size;

			XDEBUG_LOW_REPORT_3(0u, "part:0x%x, skiped prog:%d. reason:(%s)", part, prog_handle,
				"RCM deleted");
			continue;
		}

		/* add the used size at last */
		entry->usedSize += prog_size + total_size;

		XDEBUG_LOW_REPORT_3(0u, "part:0x%x,Used size :%lu prog_size:%d", part,entry->usedSize, prog_size);

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
	}
	/*	clear remaining handle */
	if (prog_handle_stat == XSTATUS_OK) {
		prog_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	/* handle ghost events. each part free size shall be = min(part free size, disk free size) of the right disk
	   so the part used size = max(part used size, disk used size) */
	stat = XquotaRecalculateGhostUsedSize();
	XERR_OK_AB(stat);

	/* check if there are any oversizes */
	stat = XquotaCheckOversizes();
	XERR_OK_AB(stat);

XDEBUG_EXIT_POINT;
	if(cat_lock_stat == XSTATUS_OK)
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
	if(stat == XSTATUS_OK)
		stat = cat_lock_stat;

	XQUOTA_UTILS_Display();
	return stat;
}

/* need to check old and new statuses, since we can't garantee what will be the usage */
PRVFUNC XBOOL XquotaEventIsActive(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XquotaEventIsActive)

	XSTATUS stat = XSTATUS_OK;
	XRECORD_BOOKING_STATUS recordStatus = E_XRECORD_BOOKING_STATUS_ILLEGAL;
	XDOWNLOAD_BOOKING_STATUS downloadStatus = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL ret = XFALSE;
	XBOOL isFailed = XTRUE;

	stat = XCATALOG_GetProp32(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, (uint32_t*)&recordStatus);
	XERR_OK_AB(stat);

	stat = XCATALOG_GetProp32(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (uint32_t*)&downloadStatus);
	XERR_OK_AB(stat);

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &isFailed);
	XERR_OK_AB(stat);

	if (isFailed == XFALSE) {

	if (EVENT_IsRecording(cat_handle, prog_handle) == XTRUE)
	{
		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u is active, info from:%s", prog_handle, "EVENT_IsRecording");

	} else if ((recordStatus == E_XRECORD_BOOKING_STATUS_RECORDING) ||
			   (recordStatus == E_XRECORD_BOOKING_STATUS_ENDING_RECORD)) {
			   /* 	E_XRECORD_BOOKING_STATUS_STARTING_RECORD removed because RB future events had a size attached */

		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u is active, info from:%s", prog_handle, "RECORD_BOOKING_STATUS");

	} else if ((downloadStatus == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING) ||
			   (downloadStatus == E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD)) {

		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u is active, info from:%s", prog_handle, "DOWNLOAD_BOOKING_STATUS");
	}
	}

XDEBUG_EXIT_POINT;
	if (stat != XSTATUS_OK) {
		ret = XFALSE;
	}
	return ret;
}

/* need to check old and new statuses, since we can't garantee what will be the usage */
PRVFUNC XBOOL XquotaEventIsEnded(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XquotaEventIsEnded)

	XSTATUS stat = XSTATUS_OK;
	XRECORD_BOOKING_STATUS recordStatus = E_XRECORD_BOOKING_STATUS_ILLEGAL;
	XDOWNLOAD_BOOKING_STATUS downloadStatus = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
	XBOOL ret = XFALSE;
	XBOOL isFailed = XTRUE;

	stat = XCATALOG_GetProp32(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_BOOKING_STATUS, (uint32_t*)&recordStatus);
	XERR_OK_AB(stat);

	stat = XCATALOG_GetProp32(cat_handle, prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, (uint32_t*)&downloadStatus);
	XERR_OK_AB(stat);
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, &isFailed);
	XERR_OK_AB(stat);

	if (isFailed == XFALSE) {

	if (EVENT_IsRecorded(cat_handle, prog_handle) == XTRUE)
	{
		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u ended, info from:%s", prog_handle, "EVENT_IsRecorded");

	} else if ((recordStatus == E_XRECORD_BOOKING_STATUS_ENDED) ||
			   (recordStatus == E_XRECORD_BOOKING_STATUS_SUSPENDED)) {

		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u ended, info from:%s", prog_handle, "RECORD_BOOKING_STATUS");

	} else if ((downloadStatus == E_XDOWNLOAD_BOOKING_STATUS_ENDED) ||
			   (downloadStatus == E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED)) {

		ret = XTRUE;
		XDEBUG_LOW_REPORT_2(0u, "prog:%u ended, info from:%s", prog_handle, "DOWNLOAD_BOOKING_STATUS");
	}
}

XDEBUG_EXIT_POINT;
	if (stat != XSTATUS_OK) {
		ret = XFALSE;
	}
	return ret;
}

#ifdef XTVSER_FEATURE_PDL
PRVFUNC XSTATUS XquotaHandlePreReserved(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XULONG *pProgSize)
{
	XDEBUG_DEFINE_FUNC(XquotaHandlePreReserved)

	XSTATUS stat = XSTATUS_OK;
	XULONG				preReservedSize = 0;
	XBOOL				isPreReserved = XFALSE;

	/* if a pre-reservation requested, used the pre defined value */
	stat = XCATALOG_GetPropBool (cat_handle,prog_handle, E_XCATALOG_PROP_IS_QUOTA_RESERVED,&isPreReserved);
	XERR_OK_AB(stat);

	if (isPreReserved == XTRUE) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				 E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &preReservedSize);
		XERR_OK_AB(stat);

		if (*pProgSize > preReservedSize) {
			XDEBUG_WARNING_3(0u, "Not enough reservation, using real size. prog_handle:%u, reserved:%u, real:%u",
									prog_handle, preReservedSize, *pProgSize);
		} else {
			*pProgSize = preReservedSize;
			XDEBUG_LOW_REPORT_2(0u, "Pre-reserved:%d size:%d",prog_handle, *pProgSize);
		}
	}

XDEBUG_EXIT_POINT;
	return stat;
}
#endif /* XTVSER_FEATURE_PDL */

PRVFUNC XBOOL xquota_intl_filter_by_user_quota(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_filter_by_user_quota)
    XSTATUS stat = X_OK;
    XULONG u32_pgm_quota_id;
    XBOOL is_cser_booking_type;
    XBOOL is_cser_and_other_booking_type;

    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &u32_pgm_quota_id);
    XERR_OK_AB(stat);

    if(u32_pgm_quota_id != XQUOTA_ID_USER)
    {
        return XFALSE;
    }

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    stat = CATALOG_GetBookingType(cat_handle, prog_handle, &is_cser_booking_type, &is_cser_and_other_booking_type);
    XERR_OK_AB(stat);

    if(is_cser_booking_type == XTRUE && is_cser_and_other_booking_type == XFALSE )
    {
        /* it is only PT event so no need for user quota calcualtion */
        return XFALSE;
    }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

    XDEBUG_EXIT_POINT;
    return XTRUE;
}

PRVFUNC XBOOL xquota_intl_filter_by_network_quota(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_filter_by_network_quota)
    XSTATUS stat = X_OK;
    XULONG u32_pgm_quota_id;
    XBOOL is_cser_booking_type;
    XBOOL is_cser_and_other_booking_type;

    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &u32_pgm_quota_id);
    XERR_OK_AB(stat);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    if(u32_pgm_quota_id == XQUOTA_ID_USER)
    {
        stat = CATALOG_GetBookingType(cat_handle, prog_handle, &is_cser_booking_type, &is_cser_and_other_booking_type);
        XERR_OK_AB(stat);

        if(is_cser_booking_type == XTRUE)
        {
            /* it is PT event so include in network calculation */
            return XTRUE;
        }
    }
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

    if(u32_pgm_quota_id != XQUOTA_ID_NETWORK)
    {
        return XFALSE;
    }

    XDEBUG_EXIT_POINT;
    return XTRUE;
}

PRVFUNC XLONG xquota_intl_sort_event_by_deletion_policy(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_sort_event_by_deletion_policy )
    XSTATUS stat = X_OK;
    XBOOL lhs_viewed;
    XBOOL rhs_viewed;


    {
        XBOOL lhs_is_keep;
        XBOOL rhs_is_keep;

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_KEEP, &lhs_is_keep);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_KEEP, &rhs_is_keep);
        XERR_OK_AB(stat);

        if(lhs_is_keep == XTRUE && rhs_is_keep == XFALSE)
        {
            return 1;
        }
        else if(lhs_is_keep == XFALSE && rhs_is_keep == XTRUE)
        {
            return -1;
        }
    }
    {
        XBOOL lhs_is_ppv;
        XBOOL rhs_is_ppv;
        XBOOL lhs_is_oppv;
        XBOOL rhs_is_oppv;
        XBOOL lhs_is_ippv;
        XBOOL rhs_is_ippv;
        XBOOL lhs_is_ca_viewed;
        XBOOL rhs_is_ca_viewed;
        XBOOL lhs_is_viewed;
        XBOOL rhs_is_viewed;
        XBOOL lhs_is_copy;
        XBOOL rhs_is_copy;

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_OPPV, &lhs_is_oppv);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_OPPV, &rhs_is_oppv);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_VIEWED, &lhs_is_viewed);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_VIEWED, &rhs_is_viewed);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_CA_VIEWED, &lhs_is_ca_viewed);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_CA_VIEWED, &rhs_is_ca_viewed);
        XERR_OK_AB(stat);

        lhs_viewed = ((lhs_is_viewed == XTRUE) || (lhs_is_ca_viewed == XTRUE)) ? XTRUE : XFALSE;
        rhs_viewed = ((rhs_is_viewed == XTRUE) || (rhs_is_ca_viewed == XTRUE)) ? XTRUE : XFALSE;

        /* If both events are OPPV then non-viewed event is higher then viewed event */
        if(lhs_is_oppv == XTRUE && rhs_is_oppv == XTRUE)
        {
            if(lhs_viewed == XFALSE && rhs_viewed == XTRUE)
            {
                return 1;
            }
            else if(lhs_viewed == XTRUE && rhs_viewed == XFALSE)
            {
                return -1;
            }
        }

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_IPPV, &lhs_is_ippv);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_IPPV, &rhs_is_ippv);
        XERR_OK_AB(stat);

        lhs_is_ppv = ((lhs_is_oppv == XTRUE) || (lhs_is_ippv == XTRUE)) ? XTRUE : XFALSE;
        rhs_is_ppv = ((rhs_is_oppv == XTRUE) || (rhs_is_ippv == XTRUE)) ? XTRUE : XFALSE;

        /* Viewed OPPV or IPPV */
        if(lhs_is_ppv == XTRUE && rhs_is_ppv == XTRUE)
        {
            if(lhs_viewed == XTRUE && rhs_viewed == XFALSE)
            {
                return 1;
            }
            else if(lhs_viewed == XFALSE && rhs_viewed == XTRUE)
            {
                return -1;
            }
        }

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_COPY, &lhs_is_copy);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_COPY, &rhs_is_copy);
        XERR_OK_AB(stat);

        /* Events set to "Copy" */
        if(lhs_is_copy == XTRUE && rhs_is_copy == XFALSE)
        {
            return 1;
        }
        else if(lhs_is_copy == XFALSE && rhs_is_copy == XTRUE)
        {
            return -1;
        }

        /* Non-viewed IPPV events */
        if(lhs_is_ippv == XTRUE && rhs_is_ippv == XFALSE)
        {
            return 1;
        }
        else if(lhs_is_ippv == XFALSE && rhs_is_ippv == XTRUE)
        {
            return -1;
        }
    }

    {
        XULONG quota_id;
        XULONG  current_booking_type;

        stat = XINFO_Read_Prop_Num(cat_handle,lhs_pgm_hndl,E_XCATALOG_PROP_DISK_QUOTA_ID,&quota_id);
        XERR_OK_AB(stat);
#ifdef XTVSER_FEATURE_CSER_ENABLE
        stat = XCATALOG_GetPropNumber (cat_handle, lhs_pgm_hndl, E_XCATALOG_PROP_BOOKING_TYPE, &current_booking_type);
        XERR_OK_AB(stat);

        /*check if cser booking set*/
        if((quota_id == XQUOTA_ID_NETWORK) || (current_booking_type == F_XBOOKING_TYPE_CSER))
#else
        if(quota_id == XQUOTA_ID_NETWORK)
#endif /*XTVSER_FEATURE_CSER_ENABLE*/
        {
        }
        else
        {
            /* Non-viewed events */
            if(lhs_viewed == XFALSE && rhs_viewed == XTRUE)
            {
                return 1;
            }
            else if(lhs_viewed == XTRUE && rhs_viewed == XFALSE)
            {
                return -1;
            }
        }
    }
    {
        XULONG lhs_start_time;
        XULONG rhs_start_time;

        stat = XCATALOG_GetPropNumber (cat_handle, lhs_pgm_hndl, E_XCATALOG_PROP_START_TIME, &lhs_start_time);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropNumber (cat_handle, rhs_pgm_hndl, E_XCATALOG_PROP_START_TIME, &rhs_start_time);
        XERR_OK_AB(stat);

        if(lhs_start_time != rhs_start_time)
        {
            return (lhs_start_time > rhs_start_time) ? 1 : -1;
        }
    }

    {
        XULONG lhs_duration;
        XULONG rhs_duration;

        stat = XCATALOG_GetPropNumber (cat_handle, lhs_pgm_hndl, E_XCATALOG_PROP_DURATION_REAL, &lhs_duration);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropNumber (cat_handle, rhs_pgm_hndl, E_XCATALOG_PROP_DURATION_REAL, &rhs_duration);
        XERR_OK_AB(stat);

        if(lhs_duration != rhs_duration)
        {
            return (lhs_duration > rhs_duration) ? 1 : -1;
        }
    }

    {
        XULONG lhs_logical_channel_no;
        XULONG rhs_logical_channel_no;

        stat = XCATALOG_GetPropNumber (cat_handle, lhs_pgm_hndl, E_XCATALOG_PROP_LOGICAL_CHANNEL, &lhs_logical_channel_no);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropNumber (cat_handle, rhs_pgm_hndl, E_XCATALOG_PROP_LOGICAL_CHANNEL, &rhs_logical_channel_no);
        XERR_OK_AB(stat);

        if(lhs_logical_channel_no != rhs_logical_channel_no)
        {
            return (lhs_logical_channel_no > rhs_logical_channel_no) ? 1 : -1;
        }
    }

    return (lhs_pgm_hndl < rhs_pgm_hndl) ? 1 : -1;

XDEBUG_EXIT_POINT;
    XDEBUG_ERROR_0(0u,"some error occured");
    return 0;
}

PRVFUNC XLONG xquota_intl_sort_by_network_quota(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_sort_by_network_quota )
    XSTATUS stat = XSTATUS_OK;

    {
        XBOOL lhs_is_expired;
        XBOOL rhs_is_expired;

        stat = XCATALOG_GetPropBool(cat_handle,lhs_pgm_hndl, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, &lhs_is_expired);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropBool(cat_handle,rhs_pgm_hndl, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, &rhs_is_expired);
        XERR_OK_AB(stat);

        if(lhs_is_expired == XTRUE && rhs_is_expired == XFALSE)
        {
            return -1;
        }
        else if(lhs_is_expired == XFALSE && rhs_is_expired == XTRUE)
        {
            return 1;
        }
    }

    {
        XULONG lhs_planner_flag;
        XULONG rhs_planner_flag;

        stat = XCATALOG_GetPropNumber (cat_handle, lhs_pgm_hndl, E_XCATALOG_PROP_PLANNER_FLAGS, &lhs_planner_flag);
        XERR_OK_AB(stat);

        stat = XCATALOG_GetPropNumber (cat_handle, rhs_pgm_hndl, E_XCATALOG_PROP_PLANNER_FLAGS, &rhs_planner_flag);
        XERR_OK_AB(stat);

        if(((lhs_planner_flag & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) != 0) && ((rhs_planner_flag & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) == 0) )
        {
            return 1;
        }
        else if(((lhs_planner_flag & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) == 0) && ((rhs_planner_flag & F_XPLANNER_FLAGS_ON_DEMAND_PLANNER) != 0) )
        {
            return -1;
        }
    }

    return xquota_intl_sort_event_by_deletion_policy(cat_handle, lhs_pgm_hndl, rhs_pgm_hndl);

XDEBUG_EXIT_POINT;
    return 0;
}

PRVFUNC XLONG xquota_intl_sort_by_user_quota(XCATHANDLE cat_handle, XPROGHANDLE lhs_pgm_hndl, XPROGHANDLE rhs_pgm_hndl)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_sort_by_user_quota )
    return xquota_intl_sort_event_by_deletion_policy(cat_handle, lhs_pgm_hndl, rhs_pgm_hndl);
}

PRVFUNC XSTATUS xquota_intl_get_program_size(XCATHANDLE cat_handle, XPROGHANDLE prog_handle, XULONG* program_size)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_get_program_size)
    XSTATUS stat = XSTATUS_OK;
    XULONG total_size = 0;
    *program_size = 0;

    /*  calculate only sizes of the recorded or recording events */
    if( XquotaEventIsEnded( cat_handle, prog_handle ) == XTRUE )
    {
        stat = XINFO_Read_Prop_Num( cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, program_size );
        XERR_OK_AB(stat);

        XDEBUG_LOW_REPORT_2( 0u, "ended prog:%d size:%d", prog_handle, *program_size );
    }
    else if( XquotaEventIsActive( cat_handle, prog_handle ) == XTRUE )
    {
        stat = CATALOG_GetProgramSizeInKB( cat_handle, prog_handle, program_size );
        XERR_OK_AB(stat);

        XDEBUG_LOW_REPORT_2( 0u, "Active prog:%d size:%d", prog_handle, *program_size );
    }

    /* else prog_size must be 0 */

    /* if pre-reserved bit is on, take the expected size value */
#ifdef XTVSER_FEATURE_PDL
    stat = XquotaHandlePreReserved( cat_handle, prog_handle, program_size );
    XERR_OK_AB(stat);
#endif /* XTVSER_FEATURE_PDL */

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    stat = XINFO_Read_Prop_Num( cat_handle, prog_handle, E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB, &total_size );
    XERR_OK_AB(stat);

    *program_size = *program_size + total_size;

    XDEBUG_LOW_REPORT_2( 0u, "Ended prog:%d size:%d", prog_handle, total_size );
#endif
    XDEBUG_EXIT_POINT;

    return stat;
}

PRVFUNC XSTATUS xquota_intl_delete_old_events_upto_max_size(XQUOTA_ENTRY* quota_part_entry)
{
    XDEBUG_DEFINE_FUNC( xquota_intl_delete_old_events_upto_max_size )
    XSTATUS stat = XSTATUS_OK;
    XULONG u32_quota_max_size;
    XULONG u32_quota_size_counter = 0;
    XULONG u32_no_of_ctlg_items = 0;
    XCATHANDLE cat_handle;
    XPROGHANDLE prog_handle;
    filterFUNC pfn_filter_by_quota;
    sortFUNC pfn_sort_by_quota;
    XBOOL is_deletion_started = XFALSE;
    XBOOL is_catalog_opened = XFALSE;
    int i = 0;
    E_DEL_STRATEGY delete_strategy = E_DEL_STRATEGY_DELETE_CONTENT;

    if(quota_part_entry == NULL)
    {
        return stat;
    }

    u32_quota_max_size = quota_part_entry->maxSize - quota_part_entry->warningLimit;

    if(quota_part_entry->quotaType == XQUOTA_ID_USER)
    {
        pfn_filter_by_quota = (filterFUNC)&xquota_intl_filter_by_user_quota;
        pfn_sort_by_quota = (sortFUNC)&xquota_intl_sort_by_user_quota;
    }
    else
    {
        pfn_filter_by_quota = (filterFUNC)&xquota_intl_filter_by_network_quota;
        pfn_sort_by_quota = (sortFUNC)&xquota_intl_sort_by_network_quota;
#ifdef XTVSER_FEATURE_CSER_ENABLE
        delete_strategy = E_DEL_STRATEGY_CANCEL_CSER;
#endif /* XTVSER_FEATURE_CSER_ENABLE */
    }

    XDEBUG_LOW_REPORT_5(0U,"ENTER QuotaId[%d], MaxSize[%d], UsedSize[%d], ThresholdSize[%d], NewUsedSize[%d]", quota_part_entry->quotaType, quota_part_entry->maxSize, quota_part_entry->usedSize, quota_part_entry->warningLimit, u32_quota_max_size);

    stat = XCATALOG_OpenInternal(&cat_handle, pfn_filter_by_quota, pfn_sort_by_quota, (const XUCHAR*)"TEMP_CAT");
    XERR_OK_AB(stat);

    is_catalog_opened = XTRUE;

    stat = XCATALOG_GetNumItems(cat_handle, &u32_no_of_ctlg_items);
    XERR_OK_AB(stat);

    for(i = 0; i < u32_no_of_ctlg_items; i++)
    {
        XULONG u32_program_size = 0;

        stat = XCATALOG_GetItem(cat_handle, &prog_handle,i);
        XERR_OK_AB(stat);

        stat = xquota_intl_get_program_size(cat_handle, prog_handle, &u32_program_size);
        XERR_OK_AB(stat);

        if(is_deletion_started == XFALSE)
        {
            if((u32_quota_size_counter + u32_program_size) >  u32_quota_max_size)
            {
                XDEBUG_ERROR_1(0u,"started deletion, counter_size[%d]", u32_quota_size_counter);
                is_deletion_started = XTRUE;
            }
            else
            {
                XDEBUG_LOW_REPORT_2(0u,"current_counter_size[%d], pgm_size[%d]", u32_quota_size_counter, u32_program_size);
                u32_quota_size_counter += u32_program_size;
                continue;
            }
        }

        XDEBUG_LOW_REPORT_2(0u,"deleting pgm_handle[%d] size[%d]", prog_handle, u32_program_size);
        stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, delete_strategy);

		switch (stat)
		{
			case XSTATUS_ASYNCHRONOUS:
			case W_CATALOG_WAIT_STOP_RECORD:
			case W_CATALOG_WAIT_STOP_PLAY:
			case XCATALOG_WARN_WAIT_STOP_CONVERSION:
				stat = X_OK;
				break;

			default:
				break;
		}
        XERR_OK_AB(stat);
    }

    quota_part_entry->usedSize = u32_quota_size_counter;

XDEBUG_EXIT_POINT;
    if(is_catalog_opened == XTRUE)
    {
        XCATALOG_Close(cat_handle);
    }

    if(stat != X_OK)
    {
        quota_part_entry->usedSize = quota_part_entry->maxSize;
    }

    return stat;
}

/* check if any of the parts have an oversize problem */
PRVFUNC XSTATUS XquotaCheckOversizes(void)
{
	XDEBUG_DEFINE_FUNC(XquotaCheckOversizes)

	XSTATUS stat = XSTATUS_OK;
	XQUOTA_DISK_REFERENCE *diskRef;
	XQUOTA_ENTRY *entry;
	XUSHORT i = 0;
	XUSHORT j = 0;

	/* go through all of the quota parts */
  for( j = 0; j < XQUOTA_MAX_DEVICES; j++ )
  {
		stat = XQUOTA_UTILS_GetDiskByIndex(j,&diskRef);

    if( stat == XQUOTA_ERR_INVALID_PARAMS )
    {
			stat = XSTATUS_OK;
			continue;
		}

    for( i = 0; i < XQUOTA_MAX_QUOTAS; i++ )
    {
			stat = XQUOTA_UTILS_GetDiskEntryByIndex(diskRef,i,&entry);

      if( stat == XQUOTA_ERR_INVALID_PARAMS )
      {
				stat = XSTATUS_OK;
				continue;
			}

      if(entry->usedSize >= (entry->maxSize - entry->warningLimit))
      {
         XDEBUG_ERROR_3( 0u, "XQuota oversize. quota part:0x%x used:%u max:%u", entry->handle, entry->usedSize, entry->maxSize );

         if(is_max_quota_size_checked == XFALSE)
         {
            xquota_intl_delete_old_events_upto_max_size(entry);
         }
				stat = XSTATUS_OK;
            }
		}
	}

  return ( stat );
}

/* save the disk used size per part. need to be done before calculation because of
   on going recordings */
PRVFUNC XSTATUS XquotaCacheDiskFreeSize(void)
{
	XDEBUG_DEFINE_FUNC(XquotaCacheDiskFreeSize)

	XSTATUS stat = XSTATUS_OK;
	XUSHORT i = 0;
	XUSHORT j = 0;
	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XCHAR drvString[8];
	XULONG diskFreeSize = 0;
	XQUOTA_ENTRY *entry;
	XQUOTA_DISK_REFERENCE *diskRef;

	/* go through all of the quota parts */
	for(j = 0; j < XQUOTA_MAX_DEVICES; j++) {
		stat = XQUOTA_UTILS_GetDiskByIndex(j,&diskRef);
		if(stat == XQUOTA_ERR_INVALID_PARAMS) {
			stat = XSTATUS_OK;
			continue;
		}
		for (i = 0; i < XQUOTA_MAX_QUOTAS; i++) {
			stat = XQUOTA_UTILS_GetDiskEntryByIndex(diskRef,i,&entry);
			if(stat == XQUOTA_ERR_INVALID_PARAMS) {
				stat = XSTATUS_OK;
				continue;
			}

			stat = XQUOTA_UTILS_GetDevHandleFromPart(entry->handle, &devHandle);
			XERR_GO(stat == XSTATUS_OK);

			stat = XQUOTA_GetDevDriveLetter(devHandle,drvString);
			/* if device is not found it is possible that it is removed already - it is edge case, but not error */
			if(stat == XDEVMAN_ERR_NOT_FOUND)
			{
				stat = X_OK;
				continue;
			}
			XERR_GO(stat == XSTATUS_OK);

			/* if disk if off, used previous free size value */
			stat = XDEVMAN_GetDeviceInfo(devHandle, &deviceInfo);
			/* if device is not found it is possible that it is removed already - it is edge case, but not error */
			if(stat == XDEVMAN_ERR_NOT_FOUND)
			{
				stat = X_OK;
				continue;
			}
			XERR_AB(stat == XSTATUS_OK);

			if (deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON) {
				stat = XUTIL_DriveFreeSizeInKB(drvString,&diskFreeSize);
				XERR_GO(stat == XSTATUS_OK);

				entry->cachedDiskFreeSize = diskFreeSize;
			} else {
				XDEBUG_LOW_REPORT_0(0u, "Using previous cached size because disk is off");
			}

			XDEBUG_LOW_REPORT_3(0u, "part:0x%x, disk:%s, free:%u", entry->handle, drvString, entry->cachedDiskFreeSize);
		}
	}

XDEBUG_EXIT_POINT;
	return stat;
}

/* handle ghost events. each part free size shall be = min(part free size, disk free size) of the right disk
	   so the part used size = max(part used size, disk used size) */
PRVFUNC XSTATUS XquotaRecalculateGhostUsedSize(void)
{
	XDEBUG_DEFINE_FUNC(XquotaRecalculateGhostUsedSize)

	XSTATUS stat = XSTATUS_OK;
	XUSHORT i = 0;
	XUSHORT j = 0;
	XQUOTA_ENTRY *entry;
	XQUOTA_DISK_REFERENCE *diskRef;
	XULONG ghostUsedSize = 0;


	/* go through all of the quota parts */
	for(j = 0; j < XQUOTA_MAX_DEVICES; j++) {
		stat = XQUOTA_UTILS_GetDiskByIndex(j,&diskRef);
		if(stat == XQUOTA_ERR_INVALID_PARAMS) {
			stat = XSTATUS_OK;
			continue;
		}
		for (i = 0; i < XQUOTA_MAX_QUOTAS; i++) {
			stat = XQUOTA_UTILS_GetDiskEntryByIndex(diskRef,i,&entry);
			if(stat == XQUOTA_ERR_INVALID_PARAMS) {
				stat = XSTATUS_OK;
				continue;
			}

			/* set ghost used size in a way that ghost free size will be min(quota,disk) */
			if (entry->cachedDiskFreeSize < entry->maxSize) {
				ghostUsedSize = entry->maxSize - entry->cachedDiskFreeSize;
			} else {
                ghostUsedSize = 0;
			}

			/* check if disk has less free size that the quota free size */
			if (ghostUsedSize > entry->usedSize) {

				XDEBUG_WARNING_3(0u, "Quota part: %x reported ghost used size:%u instead of real used size:%u",
					entry->handle, ghostUsedSize, entry->usedSize);

				entry->usedSize = ghostUsedSize;
			}

		}
	}

	return stat;
}

PRVFUNC XSTATUS XQUOTA_GetMinimumRecordingQuotaSize(_in_ XQUOTA_PART_HANDLE part,
													_out_ XULONG * pMinimumRecordingSize)
/** @brief Get the minimum space required to begin recording to the quota part
  * @param[in] part Handle of part
  * @param[out] pMinimumRecordingSize minimum space required
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetMinimumRecordingQuotaSize)

	XSTATUS 			stat = XSTATUS_OK;
	XULONG				quota_size = 0;

	/* if quota is max size 0 we need a patch so that we won't have
	   warning limit > max size */
	stat = XQUOTA_GetMaxSizeInKBInternal(part,&quota_size);
	XERR_GO(stat == XSTATUS_OK);

	if (quota_size == 0)
	{
		*pMinimumRecordingSize = 0;
	}
	else
	{
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		XQUOTA_ID quota_id;

		XQUOTA_UTILS_GetQuotaIDFromPart ( part,&quota_id);

		if(quota_id==XQUOTA_ID_NETWORK)
		{
			stat = XSETUP_GetMinimumRecordingDiskSizesCSERPartition(pMinimumRecordingSize);
		}
		else
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
		{
		stat = XSETUP_GetMinimumRecordingDiskSize(pMinimumRecordingSize);
	}


	}

XDEBUG_EXIT_POINT;
	return stat;
}

#ifndef XQUOTA_USE_XTVFS_HIDDEN


#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC XSTATUS XQUOTA_GetConfig(	_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_out_ XQUOTA_SETUP_DEV **quotaConfig)/* sivakrishnal - Chnaged prototype as the number of devices are no more 1*/

#else
PRVFUNC XSTATUS XQUOTA_GetConfig(	_in_ XDEVMAN_LOGICAL_DEVICE_TYPE devType,
									_out_ XQUOTA_SETUP_DEV **quotaConfig)
#endif

{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetConfig)
	XSTATUS status = XSTATUS_ERROR;
	int i;
	XULONG numOfSectors, minNumOfSectors, maxNumOfSectors;
	XUSHORT pReturnedDevicesNum;
	XDEVMAN_LOGICAL_DEVICE_INFO		device_info;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	phLDevices[XDEVMAN_MAX_DEVICES];
	XQUOTA_SETUP_DEV ** srcQuotaConfig = XquotaConfig;
	XUSHORT size = XELEMENTS(XquotaConfig);

	#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XDEVMAN_GetDeviceInfo(devHandle, &device_info);
	if(!(device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR))
	{
		srcQuotaConfig = XquotaConfigExtHDD; /* Use eHDD quota config for eHDD*/
		size = XELEMENTS(XquotaConfigExtHDD);
	}
	#else
	XDEVMAN_GetConnectedDevices(devType, phLDevices, &pReturnedDevicesNum);
	XDEBUG_ASSERT(pReturnedDevicesNum == 1);
	XDEVMAN_GetDeviceInfo(phLDevices[0], &device_info);
	#endif

	XDEBUG_ASSERT(srcQuotaConfig[0] != XNULL);
	XTVFS_GetDeviceSize((char *)device_info.deviceSpec.diskInfo.driveLetter, &numOfSectors);

	*quotaConfig = XNULL;
	for(i = 0; i < size; i++) {
		minNumOfSectors = srcQuotaConfig[i]->minSize / 512 * 1000;
		maxNumOfSectors = srcQuotaConfig[i]->maxSize / 512 * 1000;
		/* we subtract 2000000 sectors (1 Gb) in order to be on the safe side*/
		if(minNumOfSectors > 2000000){
			minNumOfSectors-= 2000000;
			maxNumOfSectors-= 2000000;
		}
		#ifdef XTVSER_FEATURE_HDD_EXTENDER
		if(srcQuotaConfig[i]->devType != device_info.deviceType)
		#else
		if(srcQuotaConfig[i]->devType != devType)
		#endif
		{
			continue;
		}
		if((minNumOfSectors > 0) && (minNumOfSectors > numOfSectors)) {
			continue;
		}
		if((maxNumOfSectors > 0) && (maxNumOfSectors <= numOfSectors)) {
			continue;
		}
		*quotaConfig = srcQuotaConfig[i];
		status = XSTATUS_OK;
		break;
	}

	/* TODO ?? make a default config if none fit ?? */

	return(status);
}

#endif

#ifdef XTVSER_FEATURE_USE_TMPFS
PRVFUNC XSTATUS XQUOTA_TmpFsGetConfig(_in_ XDEVMAN_LOGICAL_DEVICE_TYPE devType,_out_ XQUOTA_SETUP_DEV **quotaConfig)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_TmpFsGetConfig)

    static XQUOTA_SETUP_DEV tmpfsQuotaConfig;
    XSTATUS                 status = XSTATUS_ERROR;
    static  XBOOL           isConfig = XFALSE;
    XDEVMAN_LOGICAL_DEVICE_INFO device_info = {0};
    XDEVMAN_LOGICAL_DEVICE_HANDLE   phLDevices[XDEVMAN_MAX_DEVICES];
    XUSHORT                 pReturnedDevicesNum = 0;
    XCHAR                   drvString[8] = {0};
    XULONG                  diskTotalSize = 0;

    if(isConfig == XFALSE) {

        status = XDEVMAN_GetConnectedDevices(devType, phLDevices, &pReturnedDevicesNum);
        XDEBUG_ASSERT(pReturnedDevicesNum == 1);
        status = XDEVMAN_GetDeviceInfo(phLDevices[0], &device_info);

        status = XQUOTA_GetDevDriveLetter(phLDevices[0],drvString);
        XERR_GO(status == XSTATUS_OK);

        status = XUTIL_DriveSizeInKB(drvString,&diskTotalSize);
        XERR_GO(status == XSTATUS_OK);

        if(status == X_OK){

            tmpfsQuotaConfig.quotas[0].id = XQUOTA_ID_NETWORK;
            tmpfsQuotaConfig.quotas[0].sizeType = XQUOTA_SETUP_SIZE_KB;
#ifdef XTVSER_TMPFS_CONFIG_NETWORK_QUOTA_KB
            tmpfsQuotaConfig.quotas[0].size = XTVSER_TMPFS_CONFIG_NETWORK_QUOTA_KB;
#else
            tmpfsQuotaConfig.quotas[0].size = 0;
#endif

#ifdef XTVSER_TMPFS_CONFIG_USER_QUOTA_KB
            tmpfsQuotaConfig.quotas[1].id = XQUOTA_ID_USER;
            tmpfsQuotaConfig.quotas[1].sizeType = XQUOTA_SETUP_SIZE_KB;
            tmpfsQuotaConfig.quotas[1].size = XTVSER_TMPFS_CONFIG_USER_QUOTA_KB;
#else
            tmpfsQuotaConfig.quotas[1].id = XQUOTA_ID_USER;
            tmpfsQuotaConfig.quotas[1].sizeType = XQUOTA_SETUP_SIZE_REMAIN;
            tmpfsQuotaConfig.quotas[1].size = 0;
#endif
            tmpfsQuotaConfig.devType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM;
            tmpfsQuotaConfig.minSize = 0;
            tmpfsQuotaConfig.maxSize = 0;
            tmpfsQuotaConfig.unassigned = 0;
            tmpfsQuotaConfig.quotaCount = 2;

            isConfig = XTRUE;
        }
        else{
            XDEBUG_WARNING_0(0u,"Getting device info FAILED ");
            XDEBUG_ASSERT_ZERO("Getting device info FAILED ");
            return status;
        }
    }

    *quotaConfig = &tmpfsQuotaConfig;
    status = XSTATUS_OK;

XDEBUG_EXIT_POINT;
    return(status);

}
#endif

PRVFUNC XSTATUS XQUOTA_GetPartFromCatalog(	_in_ XCATHANDLE catHandle,
											_in_ XPROGHANDLE progHandle,
											_out_ XQUOTA_PART_HANDLE *part)
/** @brief Requests disk and quota info from catalog, converts into part handle
  * @param[in] catHandle catalog handle
  * @param[in] progHandle program handle
  * @param[out] part Handle of part
  * @returns XSTATUS
  */
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetPartFromCatalog)

	XSTATUS stat = XSTATUS_OK;
	#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XCHAR diskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
	#else
	XCHAR diskLabel[XCATALOG_DISK_LABEL_LEN];
	#endif
	XULONG quotaID;
	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle;
	XRECORD_BOOKING_STATUS bookStatus;
	XCHAR evName[MW_MAX_EVENT_NAME + 1];
	XULONG progSize = 0;

	*part = XQUOTA_PART_ILLEGAL;
	stat = XCATALOG_GetPropNumber(catHandle,progHandle,E_XCATALOG_PROP_DISK_QUOTA_ID,&quotaID);
	XERR_GO(stat == XSTATUS_OK);

	#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	stat = XCATALOG_GetPropString(catHandle,progHandle,E_XCATALOG_PROP_UNIQUE_DISK_ID,(XUCHAR *)diskLabel);
	#else
	stat = XCATALOG_GetPropString(catHandle,progHandle,E_XCATALOG_PROP_DISK_LABEL,(XUCHAR *)diskLabel);
	#endif
	XERR_GO(stat == XSTATUS_OK);

	if(*diskLabel == 0) {
		stat = XCATALOG_GetProp32(catHandle,progHandle,E_XCATALOG_PROP_RECORD_BOOKING_STATUS,(uint32_t *)&bookStatus);
		stat = XCATALOG_GetPropString(catHandle,progHandle,E_XCATALOG_PROP_EVENT_NAME,(XUCHAR *)evName);
		stat = XCATALOG_GetPropNumber(catHandle,progHandle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&progSize);
		XDEBUG_WARNING_4(0u, "WARNING: Empty disk label entry prog: %d (%d) %s, size: %d",progHandle,bookStatus,evName,progSize);
		XDEBUG_WARNING_0(0u, "For RB start entries, this is a know issue");
		stat = XSTATUS_ERROR;
		XERR_OK_GO(stat);
	}
	stat = XQUOTA_UTILS_DiskLabel2DevHandle(diskLabel,&devHandle);
	XERR_GO(stat == XSTATUS_OK);

	stat = XQUOTA_GetPartHandle(devHandle,quotaID,part);
	if(stat != XSTATUS_OK) {
		XDEBUG_ERROR_3(0u, "WARNING: Unknown quota part: %x (%s) / %d",devHandle,diskLabel,quotaID);
	}

XDEBUG_EXIT_POINT;
	return(stat);
}

PRVFUNC XSTATUS XQUOTA_NotifyFunc(_in_ ALARM_REL *timer)
/** @brief Notify function to be called by the timer
  * @param[in] timer
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XQUOTA_NotifyFunc)

    XMSG msg;

    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_XQUOTA_TIMER;

    XTV_SendMessage(&msg);

    return XSTATUS_OK;
}

PRVFUNC XSTATUS XQUOTA_TimerSet(void)
/** @brief Set the timer
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(XQUOTA_TimerSet)

    XSTATUS stat = XSTATUS_OK;

	XquotaData.alarm.milli = XquotaData.timeOffset;
	XquotaData.alarm.timer_proc = XQUOTA_NotifyFunc;
	XquotaData.alarm.userdata = XNULL;
	XquotaData.alarm.repeat = XFALSE; /* NO REPEATS - to avoid message overload if the xquota operations take long time */
	stat = ALARM_SetREL(&XquotaData.alarm);

    return stat;
}

PRVFUNC XSTATUS XQUOTA_RCMNotification(_in_ XQUOTA_PART_HANDLE part,
										_in_ XQUOTA_RCM_EVENT_TYPE rcmEvent)
/** @brief Notify RCM about a quota event
  * @param[in] part Handle of part
  * @param[in] rcmEventnType Notification type
  * @returns XSTATUS
  */
/*----------------------------------------------------------------------------*/
{
	XSTATUS status = XSTATUS_OK;
	RCM_RESOURCE_UPDATE_INFO rcmInfo;

	rcmInfo.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
	rcmInfo.resource_identifier.host_id = RCM_SINGLE_HOST;
	rcmInfo.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
	rcmInfo.specific_info.disk_info.quota_part_handle = part;
	switch(rcmEvent) {
		case XQUOTA_RCM_EVENT_DISK_DISABLED:
			rcmInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_DISABLED;
			break;
		case XQUOTA_RCM_EVENT_DISK_ENABLED:
			rcmInfo.event = E_RCM_RESOURCE_UPDATE_EVENT_ENABLED;
			break;
		default:
			status = XSTATUS_ERROR;
			break;
	}
	if(status == XSTATUS_OK) {
		status = RCM_UpdateResource(&rcmInfo);
	}

	return(status);
}

PRVFUNC XSTATUS XQUOTA_GetDevDriveLetter(	_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
											_out_ XCHAR *drvLetter)
/** @brief From device handle gets drive letter
  * @param[in] devHandle Handle of device
  * @param[out] drvString Drive letter of device
  * @returns XSTATUS
  */
/*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetDevDriveLetter)

    XSTATUS status = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	status = XDEVMAN_GetDeviceInfo(devHandle,&devInfo);
	if(status == XSTATUS_OK) {
		/*	disk must be active */
		if(devInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
			strncpy((char *)drvLetter,(char *)devInfo.deviceSpec.diskInfo.driveLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
			if(strlen((char *)drvLetter) == 0) {
				status = XSTATUS_ERROR;
			}
		}
	}
	return(status);
}

PRVFUNC XSTATUS XQUOTA_GetQuotaTypeTotal(_in_ XQUOTA_ID id,
										_in_ XQUOTA_STAT_TYPE stype,
										_out_ XULONG *total)
/** @brief From quota ID totals stat type desired (for legacy)
  * @param[in] id Quota id to total
  * @param[in] stype Which statistic to total
  * @param[out] total Will contain the total figure
  * @returns XSTATUS
  */
/*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetQuotaTypeTotal)

    XSTATUS status = XSTATUS_OK;
	XQUOTA_TYPE_PART *typePart;
	XQUOTA_ENTRY *entry;
	int i;

	*total = 0;

	status = (id < XQUOTA_MAX_QUOTAS) ? XSTATUS_OK : XSTATUS_ERROR;
	XERR_GO(status == XSTATUS_OK);

	typePart = &(XquotaData.typeParts[id]);
	for(i = 0; i < typePart->entryCount; i++) {
		status = XQUOTA_UTILS_PartHandle2PartEntry(typePart->entries[i],&entry);
		XERR_GO(status == XSTATUS_OK);
		switch (stype) {
			case XQUOTA_STAT_TOTAL_SIZE:
				*total += entry->maxSize;
				break;
			case XQUOTA_STAT_USED_SIZE:
				*total += entry->usedSize;
				break;
			case XQUOTA_STAT_WARNING_LIMIT:
				*total += entry->warningLimit;
				break;
			default:
				status = XSTATUS_ERROR;
				XERR_OK_AB(status);
				break;
		}
	}

XDEBUG_EXIT_POINT;
	return(status);
}

PRVFUNC XSTATUS XquotaPrepare(void)
{
	XDEBUG_DEFINE_FUNC(XquotaPrepare)

	XUSHORT		i = 0;
	XSTATUS		stat = XSTATUS_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
#endif

	/* Initialize structures */
	stat = XQUOTA_InitInternal();
	XERR_GO(stat == XSTATUS_OK);

	stat = XDEVMAN_AddDevicesNativeUser((XCHAR *)"XQUOTA",
											E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
											xquota_intl_deviceman_callback,
											0,
											&XquotaData.deviceManClient);
	XERR_GO(stat == XSTATUS_OK);

	/* check for internal drive */
	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
										&(existingDisks[0]),
										&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);

	for(i = 0; i < existingDiskCount; i++) {
		stat = xquota_intl_activate_device(existingDisks[i]);
	}

#ifdef XTVSER_FEATURE_USE_TMPFS
	/* check for tempfs RAM disk */
	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM,
										&(existingDisks[0]),
										&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);

	for(i = 0; i < existingDiskCount; i++) {
		stat = xquota_intl_activate_device(existingDisks[i]);
	}
#endif

	/* get external drives already */
	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION,
										&(existingDisks[0]),
										&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);

	/* attach external disk(s) */
	for(i = 0; i < existingDiskCount; i++) {
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		stat = XDEVMAN_GetDeviceInfo(existingDisks[i],&devInfo);
		XERR_GO(stat == XSTATUS_OK);
		/*sivakrishnal- Activate the device only if it is PVR capable. Client asks for the activation of eHDD disk if that is enabled by engine.*/
		if(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)
		{
			stat = xquota_intl_activate_device(existingDisks[i]);
		}
#else
		stat = xquota_intl_activate_device(existingDisks[i]);
#endif


	}

XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS XquotaEnable(void)
{
	XDEBUG_DEFINE_FUNC(XquotaEnable)

	XSTATUS stat = XSTATUS_OK;

	ALARM_ClearREL(&XquotaData.alarm);

	stat = XQUOTA_TimerSet();

    return stat;
}

PRVFUNC XSTATUS XquotaDisable(void)
{
	XDEBUG_DEFINE_FUNC(XquotaDisable)

	XSTATUS stat = XSTATUS_OK;

	stat = ALARM_ClearREL(&XquotaData.alarm);
	XERR_GO(stat == XSTATUS_OK);

	stat = XDEVMAN_RemoveDevicesUser(XquotaData.deviceManClient,
									 E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
	XERR_GO(stat == XSTATUS_OK);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
         XQUOTA_InitInternal();
#endif

XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS XQUOTA_InitInternal(void)
/** @brief Initializes internal arrays
  * @returns XSTATUS
  */
/*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_InitInternal)

	int i;
	int j;

	/* Initialize structures */
	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		XQUOTA_ClearDiskEntry(&XquotaData.diskRefs[i]);
	}
	for (j = 0 ; j < XQUOTA_MAX_PARTS; j++) {
		XQUOTA_ClearPartEntry(&XquotaData.entries[j]);
	}
	XquotaData.entries[0].flags |= XQUOTA_ENTRY_FLAG_LEGACY;

	for(i = 0; i < XQUOTA_MAX_QUOTAS; i++) {
		XquotaData.typeParts[i].entryCount = 0;
		for (j = 0 ; j < XQUOTA_MAX_DEVICES; j++) {
			XquotaData.typeParts[i].entries[j] = XQUOTA_PART_ILLEGAL;
		}
	}

	XquotaData.totalPartsUsed = 0;
	for (j = 0 ; j < XQUOTA_MAX_PARTS; j++) {
		XquotaData.allInUse[j] = XQUOTA_PART_ILLEGAL;
	}

	XquotaData.nextPartHandle = 1;

	#ifdef XTVSER_FEATURE_HDD_EXTENDER
	for(i = 0; i < MAX_XQUOTA_CLIENTS; i++)
	   XQUOTA_ClearClient(&XquotaClients[i]);
	#endif

	return(XSTATUS_OK);
}
PRVFUNC XSTATUS XQUOTA_GetHiddenSpaceConfig(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice,_in_ XQUOTA_DISK_REFERENCE *diskRef,
											_out_ XQUOTA_SETUP_DEV **quotaConfig)
/** @brief Uses the obsolete hidden space scheme to set the internal disk quotas
  * @param[in] diskRef Structure containing disk info
  * @param[out] quotaConfig a pointer to the hidden space configuration struct
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XQUOTA_GetHiddenSpaceConfig)

	static XQUOTA_SETUP_DEV hsQuotaConfig;
	XSTATUS status = XSTATUS_ERROR;

	XULONG					releasedSize = 0;
	XLONG					dummyHigh32bits = 0;
	XI64					releasedSize64bits = {{0,0}};
	XI64					bytePerKB = {{0,0}};
	XTVFSHiddenSpaceInfo	hiddenSpaceInfo;
	XTVFSSTATUS				fsStat = XTVFS_ERROR;
	static	XBOOL isConfig = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	if(isConfig == XFALSE) {


		if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
			XDEBUG_WARNING_0(0u,"Got illegal device handle ");
          	XDEBUG_ASSERT_ZERO("hLDevice== XDEVMAN_ILLEGAL_HANDLE");
			status = XSTATUS_ERROR;
			return status;
		}
		status = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);

		if(status == X_OK){
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
			XI64SetLong(&(hiddenSpaceInfo.totalReleasedSpace), 0, (2*1000*1000*1000));  
			XI64SetLong(&(hiddenSpaceInfo.hiddenSpace), 0, (1*1000*1000*1000));  
#else
			fsStat = XTVFS_GetTotalReleasedDiskSpace (devInfo.deviceSpec.diskInfo.driveLetter,&hiddenSpaceInfo);
			XERR_GO(fsStat == XTVFS_SUCCEED);
#endif
			releasedSize64bits = hiddenSpaceInfo.totalReleasedSpace;

			/* translate from 64 to 32 bytes */
			XI64SetLong(&bytePerKB, 0, BYTE_PER_KILO_BYTE);

			/* translate from bytes to kilobytes */
			XI64Div(&releasedSize64bits,&releasedSize64bits,&bytePerKB);

			/* translate from 64 to 32 bytes */
			XI64GetLong(&releasedSize64bits, &dummyHigh32bits, &releasedSize);

			/* Make sure we got sensible data */
			if (!XDEBUG_CHECK_ABORT(dummyHigh32bits == 0))
				releasedSize = 0;
			if (!XDEBUG_CHECK_ABORT(releasedSize <= diskRef->size))
				releasedSize = 0;

			hsQuotaConfig.quotas[0].id = XQUOTA_ID_NETWORK;
			hsQuotaConfig.quotas[0].sizeType = XQUOTA_SETUP_SIZE_KB;
			hsQuotaConfig.quotas[0].size = releasedSize;

			hsQuotaConfig.quotas[1].id = XQUOTA_ID_USER;
			hsQuotaConfig.quotas[1].sizeType = XQUOTA_SETUP_SIZE_REMAIN;
			hsQuotaConfig.quotas[1].size = releasedSize;

#ifdef XTVSER_FEATURE_HDD_EXTENDER
			hsQuotaConfig.devType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION;/* TBD - Remove this if Device man can give correct device type*/
#else
			hsQuotaConfig.devType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL;
#endif
			hsQuotaConfig.devType = E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL;
			hsQuotaConfig.minSize = 0;
			hsQuotaConfig.maxSize = 0;
			hsQuotaConfig.unassigned = 0;
			hsQuotaConfig.quotaCount = 2;

			isConfig = XTRUE;
		}
		else{
			XDEBUG_WARNING_0(0u,"Getting device info FAILED ");
          	XDEBUG_ASSERT_ZERO("Getting device info FAILED ");
			return status;
		}
	}

	*quotaConfig = &hsQuotaConfig;
	status = XSTATUS_OK;
	XDEBUG_LOW_REPORT_2(0u, "Using hidden space NETWORK = %d, remaining = %d\n",releasedSize,diskRef->size - releasedSize);

XDEBUG_EXIT_POINT;
	return(status);
}
#ifdef XTVSER_FEATURE_HDD_EXTENDER

/*===========================================================================*/
PRVFUNC void XQUOTA_CheckMonitorEvents(_in_ XQUOTA_PART_HANDLE part)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_CheckMonitorEvents)

		XULONG i = 0;
	XULONG j = 0;
	XULONG k = 0;
	XBOOL isEventOccured = XFALSE;

	XDEBUG_LOW_REPORT_1(0u, "Enter for part %d ", part);
	XDEBUG_ASSERT(part != XQUOTA_PART_ILLEGAL);

	for (i = 0; i<MAX_XQUOTA_CLIENTS; i++)
	{
		if (XquotaClients[i].clientID != XQUOTA_ILLEGAL_CLIENT_ID)
		{
			for (j = 0; j<XQUOTA_MAX_PARTS; j++)
			{
				if (XquotaClients[i].partsToMonitor[j].partHandle == part)
				{
					for (k = 0; k<MAX_XQUOTA_MONITOR_EVENTS; k++)
					{
						if (XquotaClients[i].partsToMonitor[j].eventConfig[k].event != XQUOTA_MONITOR_EVENT_ILLEGAL)
	{
							isEventOccured = XFALSE;
							isEventOccured = XQUOTA_CheckEvent(part, &XquotaClients[i].partsToMonitor[j].eventConfig[k]);
							XDEBUG_LOW_REPORT_1(0u, "isEventOccured %d ", isEventOccured);
							if ((isEventOccured) && (XquotaClients[i].callBackFunc != NULL))
								XquotaClients[i].callBackFunc(part, XquotaClients[i].partsToMonitor[j].eventConfig[k].event, (void*)&XquotaClients[i].partsToMonitor[j].eventConfig[k].config, XquotaClients[i].clientData);
						}
					}
				}
			}
			}
		}
    }

/*===========================================================================*/

PRVFUNC XBOOL XQUOTA_CheckEvent(_in_ XQUOTA_PART_HANDLE part, _in_ XQUOTA_MONITOR_EVENT_CONFIG* eventConfig)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_CheckEvent)
		XBOOL isEventOccured = XFALSE;
	XQUOTA_ENTRY *entry;
	XSTATUS		stat = XSTATUS_OK;
	XULONG freesize;
	XDURATION freeTime;

	XDEBUG_LOW_REPORT_3(0u, "Enter for part %d and event %d and config %d", part, eventConfig->event, eventConfig->config);

	XDEBUG_ASSERT(part != XQUOTA_PART_ILLEGAL);
	XDEBUG_ASSERT(eventConfig->event != XQUOTA_MONITOR_EVENT_ILLEGAL);
	XDEBUG_ASSERT(eventConfig->config != XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG);

	stat = XQUOTA_UTILS_PartHandle2PartEntry(part, &entry);
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	if (eventConfig->event == XQUOTA_MONITOR_EVENT_USED_SIZE_PCT)
	{
		if ((entry->usedSize) > ((entry->maxSize / 100UL)* eventConfig->config))
			isEventOccured = XTRUE;
	}
	else if (eventConfig->event == XQUOTA_MONITOR_EVENT_FREE_SIZE_MIN)
{

		freesize = entry->maxSize - entry->usedSize;
		XQUOTA_UTILS_ConvertKBToSeconds(entry->quotaType, freesize, &freeTime);
		if ((freeTime / 60) < eventConfig->config)
			isEventOccured = XTRUE;
	}
	else
	{
		XDEBUG_ASSERT_ZERO("Illegal Event");
	}

	return isEventOccured;

}

#endif

#ifdef XTVSER_FEATURE_SIMULATE_DISK_CONFLICT
PUBFUNC XSTATUS XQUOTA_SetNetworkQuotaSize_PerDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE logical_device_handle,
														_in_ XULONG network_quota_size,
														_in_ XQUOTA_PART_HANDLE network_part_handle)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_SetNetworkQuotaSize_PerDevice)

	XSTATUS status = X_OK;
	XSTATUS lock_stat = XSTATUS_ERROR;

	XQUOTA_DISK_REFERENCE *diskRef = XNULL;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	XQUOTA_ENTRY *network_entry;
	XQUOTA_ENTRY *user_entry;
	XQUOTA_PART_HANDLE user_part_handle;
	lock_stat = XQUOTA_UTILS_Lock();
	XERR_GO(lock_stat == XSTATUS_OK);

	if(status == X_OK){
		status = XDEVMAN_GetDeviceInfo(logical_device_handle,&devInfo);
	}

	XDEBUG_LOW_REPORT_1(0u,"After getting Dev info stat %d ",status);
	if(status == X_OK){
	if( (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) &&
		(devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION) ) {
		status = XSTATUS_ERROR;
		}
	}

	XERR_GO(status == XSTATUS_OK);

	if(devInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
	{
		status = XSTATUS_ERROR;
	}
	XDEBUG_LOW_REPORT_1(0u,"After getting Dev info stat %d ",status);
	XERR_GO(status == XSTATUS_OK);

	if(status == X_OK){
		status = XQUOTA_UTILS_DevHandle2DiskRef(logical_device_handle,&diskRef);
		XDEBUG_LOW_REPORT_1(0u," After XQUOTA_UTILS_DevHandle2DiskRef stat %d ",status);
	}
	XERR_GO(status == XSTATUS_OK);

	if(status == X_OK){
		status = XQUOTA_GetPartHandle(logical_device_handle,XQUOTA_ID_USER,&user_part_handle);
		XDEBUG_LOW_REPORT_3(0u," Device handle %d user_part_handle %d stat %d ",logical_device_handle,user_part_handle,status);
	}
	XERR_GO(status == XSTATUS_OK);

	if(status == X_OK){
		status = XQUOTA_UTILS_PartHandle2PartEntry(network_part_handle,&network_entry);
		XDEBUG_LOW_REPORT_3(0u,"After XQUOTA_UTILS_PartHandle2PartEntry netwrok_part_handle %d netwrok entry %d stat %d ",network_part_handle,*network_entry,status);
	}
	XERR_GO(status == XSTATUS_OK);

	if(status == X_OK){
		status = XQUOTA_UTILS_PartHandle2PartEntry(user_part_handle,&user_entry);
		XDEBUG_LOW_REPORT_3(0u," After XQUOTA_UTILS_PartHandle2PartEntry user_part_handle %d user entry %d stat %d ",user_part_handle,*user_entry,status);
	}
	XERR_GO(status == XSTATUS_OK);

	if(status == X_OK){
		if(network_quota_size < diskRef->size){
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

			network_entry->maxSize = network_quota_size;

			XDEBUG_LOW_REPORT_1(0u,"network max size %d ",network_entry->maxSize);
#endif /*XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK*/
		}
		else{
			status = XSTATUS_INVALID_PARAMS;
		}
		XERR_GO(status == XSTATUS_OK);
		if(status == X_OK){

			user_entry->maxSize = (diskRef->size - network_entry->maxSize);
			XDEBUG_LOW_REPORT_1(0u," user maxsize %d ",user_entry->maxSize);
		}
		status = XQUOTA_Check();
	}
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if (lock_stat == XSTATUS_OK)
		lock_stat = XQUOTA_UTILS_Unlock();
	if (status == XSTATUS_OK)
		status = lock_stat;

	return(status);
}

#endif /*XTVSER_FEATURE_SIMULATE_DISK_CONFLICT*/
/*---------------------------------------------------------------------------*/

