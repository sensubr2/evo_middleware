/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: xquota_utils.c $    $Revision: 9 $
  VSS last change:    $Author: Pdissen $    $Date: 3/27/08 12:02p $    $Modtime: 3/27/08 11:50a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "pscser_common.h"
#include "xtv1_037.h"
#include "pscser_common.h"
#include "stdio.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "xutil_disk.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"

#include "xquota_common.h"
#include "xquota_utils.h"
#include "x37_psched.h"
#include "xutils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("f", XQTA)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_UTILS_PartHandle2PartEntry(	_in_ XQUOTA_PART_HANDLE part,
													_out_ XQUOTA_ENTRY **entry)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_PartHandle2PartEntry)

	XSTATUS status = XSTATUS_ERROR;
	XULONG partOffset = (part >> 16);

	if(partOffset < XQUOTA_MAX_PARTS) {
		if((partOffset == 0) || (XquotaData.entries[partOffset].handle == part) ) {	
			*entry = &(XquotaData.entries[partOffset]);
			status = XSTATUS_OK;
		}
		else {
			XDEBUG_LOW_REPORT_1(0u, "Given part handle = 0x%x does not exist!",part);
			status = XQUOTA_ERR_OBSOLETE_PART;
		}
	}	
	else {
		status = XQUOTA_ERR_INVALID_PARAMS;
	}
	return(status);

}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_UTILS_GetQuotaIDFromPart(_in_ XQUOTA_PART_HANDLE part,
												_out_ XQUOTA_ID *quotaID)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_GetQuotaIDFromPart)

	XSTATUS status = XSTATUS_ERROR;
	XQUOTA_ENTRY *entry;

	*quotaID = XQUOTA_ID_ILLEGAL;
	status = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	if(status == XSTATUS_OK) {
		if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
			*quotaID = part;
		}
		else if(entry->flags & XQUOTA_ENTRY_FLAG_ACTIVE) {
			*quotaID = entry->quotaType;
		}
		else {
			status = XSTATUS_ERROR;
		}
	}

	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_UTILS_GetDevHandleFromPart(	_in_ XQUOTA_PART_HANDLE part,
													_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_GetDevHandleFromPart)

	XSTATUS status = XSTATUS_ERROR;
	XQUOTA_ENTRY *entry;

	*devHandle = XDEVMAN_ILLEGAL_HANDLE;
	status = XQUOTA_UTILS_PartHandle2PartEntry(part,&entry);
	if(status == XSTATUS_OK) {
		if(entry->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
			status = XSTATUS_ERROR;
		}
		else if(entry->flags & XQUOTA_ENTRY_FLAG_ACTIVE) {
			*devHandle = XquotaData.diskRefs[entry->diskID].deviceHandle;
		}
		else {
			status = XSTATUS_ERROR;
		}
	}

	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_UTILS_ConvertKBToSeconds(_in_ XQUOTA_ID id, 
												_in_ XULONG size,
										  		_out_ XDURATION *pDuration)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_ConvertKBToSeconds)

	XSTATUS				status = XSTATUS_OK;
	XULONG				max_bitrate = 0;
	XULONG				average_bitrate = 0;

	/* if for every quota will be possible to store its bitrate,
	should make functions XQUOTA_GetMaxBitrate  and XQUOTA_GetAverageBitrate */
	status = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
	XERR_GO(status == XSTATUS_OK);

	status = XSETUP_GetDefaultAverageBitrate (&average_bitrate);
	XERR_GO(status == XSTATUS_OK);

	status = XUTIL_DISK_ComputeApproxDurationByBitrate (size,
			max_bitrate, average_bitrate, pDuration);

XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_UTILS_ConvertSecondsToKB(_in_ XQUOTA_ID id, 
												_in_ XDURATION duration,
										  		_out_ XULONG *pSize)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_ConvertSecondsToKB)

	XSTATUS				status = XSTATUS_OK;
	XULONG				max_bitrate = 0;
	XULONG				average_bitrate = 0;

	/* if for every quota will be possible to store its bitrate,
	should make functions XQUOTA_GetMaxBitrate  and XQUOTA_GetAverageBitrate */
	status = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
	XERR_GO(status == XSTATUS_OK);

	status = XSETUP_GetDefaultAverageBitrate (&average_bitrate);
	XERR_GO(status == XSTATUS_OK);

	status = XUTIL_DISK_ComputeApproxSizeByBitrate (duration,
			max_bitrate, average_bitrate, pSize);

XDEBUG_EXIT_POINT;
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_IsSingleQuota(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
											_out_ XBOOL *isSingle)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_IsSingleQuota)

	XSTATUS status = XSTATUS_OK;
	XQUOTA_DISK_REFERENCE *diskRef;

	*isSingle = XFALSE;
	status = XQUOTA_UTILS_DevHandle2DiskRef(devHandle,&diskRef);

	if(status == XSTATUS_OK) {
		if(diskRef->flags & XQUOTA_DISK_FLAG_SINGLE) {
			*isSingle = XTRUE;
		}
	}

	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_Lock(void)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_Lock)

	XSTATUS		status = XSTATUS_OK;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;

	if (XquotaIsPrepared == XTRUE) {
		/* obtain a catalog handle */
		status = CATALOG_GetHandle(&cat_handle);
		XERR_GO(status == XSTATUS_OK);

		/* do the actual lock */
		status = XCATALOG_Lock (cat_handle);

		if (status != XSTATUS_OK) {
			PSC_SetFatalErrorInfo (status, (XUCHAR *)"XQUOTA_UTILS_Lock");
		}
	}

XDEBUG_EXIT_POINT;
	XDEBUG_ASSERT (status == XSTATUS_OK);
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_Unlock(void)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_Unlock)

	XSTATUS	status = XSTATUS_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    if (XquotaIsPrepared == XTRUE) {
		/* obtain a catalog handle */
		status = CATALOG_GetHandle (&cat_handle);
		XERR_GO(status == XSTATUS_OK);

		/* do the actual unlock */
		status = XCATALOG_Unlock (cat_handle);

		if (status != XSTATUS_OK) {
			PSC_SetFatalErrorInfo (status, (XUCHAR *)"XQUOTA_UTILS_Unlock");
		}
	}

XDEBUG_EXIT_POINT;
	XDEBUG_ASSERT (status == XSTATUS_OK);
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_AllocatePart(	_in_ XULONG diskID,
											_in_ XQUOTA_ID id,
											_out_ XQUOTA_PART_HANDLE *partHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_AllocatePart)

	XSTATUS status = XSTATUS_ERROR;
	XULONG i;
	XQUOTA_TYPE_PART *typePart;

	*partHandle = XQUOTA_PART_ILLEGAL;
	for(i = 1; i < XQUOTA_MAX_PARTS; i++) {
		if(XquotaData.entries[i].handle == 0) {
			status = XSTATUS_OK;
			XquotaData.entries[i].handle = (i << 16) + XquotaData.nextPartHandle++;
			if(XquotaData.nextPartHandle > 0xFFFE) {	/* loop around */
				XquotaData.nextPartHandle = 1;
			}
			XquotaData.entries[i].quotaType = id;

			XquotaData.entries[i].diskID = diskID;
			*partHandle = XquotaData.entries[i].handle;

			typePart = &(XquotaData.typeParts[id]);

			typePart->entries[typePart->entryCount] = *partHandle;
			typePart->entryCount++;

			break;
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_ReleasePart(_in_ XQUOTA_PART_HANDLE partHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_ReleasePart)

	XSTATUS status = XSTATUS_ERROR;
	XULONG partOffset = (partHandle >> 16);
	XQUOTA_TYPE_PART *typePart;
	int i;
	int j;

/*	TODO send message/callback */
	if(partOffset > 0 && partOffset < XQUOTA_MAX_PARTS) {
		if(XquotaData.entries[partOffset].handle == partHandle) {	
			/* release from quota type list */
			typePart = &(XquotaData.typeParts[XquotaData.entries[partOffset].quotaType]);
			for(i = 0; i < typePart->entryCount; i++) {
				if(typePart->entries[i] == partHandle) {
					for(j = i; j < typePart->entryCount; j++) {
						typePart->entries[j] = typePart->entries[j+1];
					}
					typePart->entryCount--;
					break;
				}
			}
			XQUOTA_ClearPartEntry(&(XquotaData.entries[partOffset]));
		}
		else {
		/* TODO error, obsolete handle */
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC void XQUOTA_ClearPartEntry(_in_ XQUOTA_ENTRY *entry)
{
	entry->handle = 0;
	entry->quotaType = XQUOTA_ID_ILLEGAL;
	entry->maxSize = XQUOTA_SIZE_ILLEGAL;
	entry->usedSize = 0;
	entry->warningLimit = 0;
	entry->flags = 0;
	entry->diskID = XQUOTA_DISK_ID_ILLEGAL;
	entry->cachedDiskFreeSize = 0xFFFFFFFF;
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_AllocateDisk(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_out_ XQUOTA_DISK_REFERENCE **diskRef)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_AllocateDisk)

	XSTATUS status = XSTATUS_ERROR;
	int i;

	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		if(XquotaData.diskRefs[i].flags & XQUOTA_DISK_FLAG_ACTIVE) {
			if(XquotaData.diskRefs[i].deviceHandle == devHandle) {
				/* TODO error already assigned */
				*diskRef = &(XquotaData.diskRefs[i]);
				break;
			}
		}
		else {
			*diskRef = &(XquotaData.diskRefs[i]);
			XquotaData.diskRefs[i].deviceHandle = devHandle;
			/* for now just use array offset */
			XquotaData.diskRefs[i].diskID = i;
			status = XSTATUS_OK;
			break;
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_ReleaseDisk(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_ReleaseDisk)

	XSTATUS status = XSTATUS_ERROR;
	int i;

	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		if(XquotaData.diskRefs[i].flags & XQUOTA_DISK_FLAG_ACTIVE) {
			if(XquotaData.diskRefs[i].deviceHandle == devHandle) {
				XQUOTA_ClearDiskEntry(&XquotaData.diskRefs[i]);
				XquotaData.diskRefs[i].flags &= ~XQUOTA_DISK_FLAG_ACTIVE;
				status = XSTATUS_OK;
				break;
			}
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC void XQUOTA_ClearDiskEntry(_in_ XQUOTA_DISK_REFERENCE *diskRef)
{
	int j;

	diskRef->deviceHandle = XDEVMAN_ILLEGAL_HANDLE;
	diskRef->diskID &= 0xFF;
	diskRef->unassigned = 0;
	diskRef->flags = 0;
	diskRef->minimum = 0;
	diskRef->size = 0;
	diskRef->unusedSize = 0;
	diskRef->entryCount = 0;
	for (j = 0 ; j < XQUOTA_MAX_QUOTAS; j++) {
		diskRef->entries[j] = XQUOTA_ID_ILLEGAL;
	}	
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_GetNumberOfDevices(_out_ int *numDevices)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_GetNumberOfDevices)

	XSTATUS status = XSTATUS_OK;
	int i;

	*numDevices = 0;
	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		if(XquotaData.diskRefs[i].flags & XQUOTA_DISK_FLAG_ACTIVE) {
			(*numDevices)++;
		}	
	}

	return(status);
}

/*===========================================================================*/

PUBFUNC void XQUOTA_UTILS_ClearWarningLimits(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_ClearWarningLimits)

	int i;

	for (i = 1 ; i < XQUOTA_MAX_PARTS; i++) {
		XquotaData.entries[i].warningLimit = 0;
	}
}

/*===========================================================================*/

PUBFUNC void XQUOTA_UTILS_ClearUsedSize(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_ClearUsedSize)

	int i;

	for (i = 1 ; i < XQUOTA_MAX_PARTS; i++) {
		XquotaData.entries[i].usedSize= 0;
	}
}

/*===========================================================================*/

PUBFUNC char *XQUOTA_UTILS_QuotaTypeName(XULONG qtype)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_QuotaTypeName)

	char *names[] = {
		"DEFAULT",
		"USER",
		"NETWORK",
		"UNASSGND",
		"UNKNOWN"
	};

	if(qtype >= XQUOTA_MAX_QUOTAS) {
		qtype = XQUOTA_MAX_QUOTAS;
	}
	return(names[qtype]);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_GetDiskByIndex(_in_ XUSHORT indx,
											_out_ XQUOTA_DISK_REFERENCE **diskRef)
{
	XSTATUS status = XQUOTA_ERR_INVALID_PARAMS;

	*diskRef = XNULL;
	if(indx < XQUOTA_MAX_DEVICES) {
		if(XquotaData.diskRefs[indx].flags & XQUOTA_DISK_FLAG_ACTIVE) {
			*diskRef = &(XquotaData.diskRefs[indx]);
			status = XSTATUS_OK;
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_GetDiskEntryByIndex(_in_ XQUOTA_DISK_REFERENCE *diskRef,
												_in_ XUSHORT indx,
												_out_ XQUOTA_ENTRY **entry)
{
	XSTATUS status = XQUOTA_ERR_INVALID_PARAMS;

	if(diskRef && indx < XQUOTA_MAX_QUOTAS) {
		status = XQUOTA_UTILS_PartHandle2PartEntry(diskRef->entries[indx],entry);
		if(status == XSTATUS_OK) {
			if((*entry)->flags & XQUOTA_ENTRY_FLAG_LEGACY) {
				status = XSTATUS_ERROR;
				*entry = XNULL;
			}
			else if(! ((*entry)->flags & XQUOTA_ENTRY_FLAG_ACTIVE) ) {
				status = XSTATUS_ERROR;
				*entry = XNULL;
			}
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC void XQUOTA_UTILS_Display(void)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_Display)

	XULONG		i = 0;
	XULONG		j = 0;
	XDURATION   used_duration = XDURATION_NULL;
	XDURATION   free_duration = XDURATION_NULL;
	XDURATION   max_duration = XDURATION_NULL;
	XDURATION   warning_duration = XDURATION_NULL;
	XQUOTA_DISK_REFERENCE *diskRef;
	XQUOTA_ENTRY *entry;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
	char buff[256];
	XSTATUS status;

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG,"--- XQUOTA display start---");


	XDEBUG_LOW_REPORT_7(XDEBUG_UART_MSG_FLAG ,
					"%8s  %-8s  %12s  %12s  %12s  %6s  %s\n",
					"Handle","Type","Size","Minimum","Reserved","Letter","Label");
	for(j = 0; j < XQUOTA_MAX_DEVICES; j++) {
		diskRef = &(XquotaData.diskRefs[j]);
		if(! (diskRef->flags & XQUOTA_DISK_FLAG_ACTIVE) ) {
			continue;
		}
		memset(&devInfo,0,sizeof(devInfo));
		XDEVMAN_GetDeviceInfo(diskRef->deviceHandle, &devInfo);
		if(devInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
			sprintf(buff, "%8lx  %-8s  %12lu  %12lu  %12lu  %s\n",diskRef->deviceHandle,
					diskRef->devType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL ? "INTERNAL" : "EXTERNAL", 
					diskRef->size,diskRef->minimum,diskRef->unassigned,"INACTIVE!!");
		}
		else {
			sprintf(buff, "%8lx  %-8s  %12lu  %12lu  %12lu  %-6s  %s\n",diskRef->deviceHandle,
					diskRef->devType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL ? "INTERNAL" : "EXTERNAL", 
					diskRef->size,diskRef->minimum,diskRef->unassigned,
					devInfo.deviceSpec.diskInfo.driveLetter,devInfo.deviceSpec.diskInfo.diskLabel);
		}
		XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG ,buff);
	}
	/* Print the information about present quotas */
	XDEBUG_LOW_REPORT_7(XDEBUG_UART_MSG_FLAG ,
				"%-8s  %-8s  %8s  %19s  %19s  %19s  %19s\n",
				"Device","Quota","Part","  Maximum Size  ","    Used Size   ","    Free Size   "," Warning Limit  ");
	XDEBUG_LOW_REPORT_7(XDEBUG_UART_MSG_FLAG ,
				"%-8s  %-8s  %8s  %19s  %19s  %19s  %19s\n",
				"Handle","Type","ID","KB      Sec","KB      Sec","KB      Sec","KB      Sec");
	for(j = 0; j < XQUOTA_MAX_DEVICES; j++) {
		diskRef = &(XquotaData.diskRefs[j]);
		if(! (diskRef->flags & XQUOTA_DISK_FLAG_ACTIVE) ) {
			continue;
		}
		sprintf(buff,"%8lx",diskRef->deviceHandle);
		for (i = 0; i < diskRef->entryCount; i++) {
			status = XQUOTA_UTILS_PartHandle2PartEntry(diskRef->entries[i],&entry);
			if (status != XSTATUS_OK) {
				/* TODO error */
				sprintf(buff,"%-8.8s  %8lx Error getting part",buff,diskRef->entries[i]);
				XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG ,buff);
				sprintf(buff,"        ");
				continue;
			}
			XQUOTA_UTILS_ConvertKBToSeconds(i, entry->maxSize, &max_duration);
			XQUOTA_UTILS_ConvertKBToSeconds(i, entry->usedSize, &used_duration);
			XQUOTA_UTILS_ConvertKBToSeconds(i, entry->maxSize - entry->usedSize, &free_duration);
			XQUOTA_UTILS_ConvertKBToSeconds(i, entry->warningLimit, &warning_duration);
			sprintf(buff,"%-8.8s  %-8.8s  %8lx  %10lu  %7ld  %10lu  %7ld  %10lu  %7ld  %10lu  %7ld",buff,
					XQUOTA_UTILS_QuotaTypeName(entry->quotaType),diskRef->entries[i],entry->maxSize,max_duration,
					entry->usedSize,used_duration,entry->maxSize - entry->usedSize,
					free_duration,entry->warningLimit,warning_duration);
			XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG ,buff);
			sprintf(buff,"        ");
				
			MIL_LOG_5( stat, XQUOTA_DISPLAY1__QUOTA_ID_d_MAX_SIZE_KB_d_MAX_SIZE_SEC_d_USED_SIZE_KB_d_USED_SIZE_SEC_d,
				i, entry->maxSize, max_duration, entry->dSize, used_duration );
			MIL_LOG_4( stat, XQUOTA_DISPLAY2__FREE_SIZE_KB_d_FREE_SIZE_SEC_d_WARNING_LIMIT_KB_d_WARNING_LIMIT_SEC_d,
					entry->maxSize - entry->usedSize, free_duration, 
					entry->warningLimit, warning_duration);
		}
	}

	XDEBUG_LOW_REPORT_0(XDEBUG_UART_MSG_FLAG,"--- XQUOTA display end---");
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_DevHandle2DiskRef(XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
													XQUOTA_DISK_REFERENCE **diskRef)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_DevHandle2DiskRef)

	XSTATUS status = XSTATUS_ERROR;
	int i;

	*diskRef = XNULL;
	for(i = 0; i < XQUOTA_MAX_DEVICES; i++) {
		if(XquotaData.diskRefs[i].deviceHandle == devHandle) {
			*diskRef = &(XquotaData.diskRefs[i]);
			status = XSTATUS_OK;
			break;
		}
	}
	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_DiskLabel2DevHandle( _in_ XCHAR *diskLabel,
												_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_DiskLabel2DevHandle)

	XSTATUS status = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO pInfo;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDATA	dev_data;
#endif
	*devHandle = XDEVMAN_ILLEGAL_HANDLE;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	dev_data.data = diskLabel;
	dev_data.length = strlen(diskLabel);
	status = XDEVMAN_FindLogicalDeviceHandleEx(XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&dev_data,devHandle);
#else
	pInfo.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
	strncpy((char *)pInfo.value.diskLabel,(char *)diskLabel, XTV_DISK_LABEL_LENGTH);
	status = XDEVMAN_FindLogicalDeviceHandle(&pInfo,devHandle);
#endif

	return(status);
}

/*===========================================================================*/

PUBFUNC XSTATUS XQUOTA_UTILS_DriveLetter2DevHandle( _in_ XCHAR *drvLetter,
												_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle)
{
    XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_DriveLetter2DevHandle)

	XSTATUS status = XSTATUS_ERROR;
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO pInfo;

	*devHandle = XDEVMAN_ILLEGAL_HANDLE;

	pInfo.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER;
	strncpy((char *)pInfo.value.driveLetter,(char *)drvLetter, XDEVMAN_MAX_DRIVE_LETTER_LENGTH);

	status = XDEVMAN_FindLogicalDeviceHandle(&pInfo,devHandle);

	return(status);
}

/*---------------------------------------------------------------------------*/

#ifdef XTVSER_FEATURE_HDD_EXTENDER
 PUBFUNC void XQUOTA_ClearClient( _in_ XQUOTA_CLIENT* client)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_ClearClient)
		
	XULONG i = 0;
	XULONG j = 0;

	strcpy(client->clientName,"\0");
	client->clientID = XQUOTA_ILLEGAL_CLIENT_ID;
	client->clientData = NULL;
	client->callBackFunc = NULL;
	for(i=0; i<XQUOTA_MAX_PARTS; i++)
	{
		client->partsToMonitor[i].partHandle = XQUOTA_PART_ILLEGAL;
		client->partsToMonitor[i].numberOfEvents = 0;
		for(j=0; j<MAX_XQUOTA_MONITOR_EVENTS; j++)
		{
			client->partsToMonitor[i].eventConfig[j].event = XQUOTA_MONITOR_EVENT_ILLEGAL;
			client->partsToMonitor[i].eventConfig[j].config = XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG;
		}
	}
}

 PUBFUNC void XQUOTA_ClearClientPart( _in_ XQUOTA_MONITOR_PART* part)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_ClearClientPart)

	XULONG i = 0;

	part->partHandle = XQUOTA_PART_ILLEGAL;
	part->numberOfEvents = 0;
	for(i=0; i<MAX_XQUOTA_MONITOR_EVENTS; i++)
	{
		part->eventConfig[i].event = XQUOTA_MONITOR_EVENT_ILLEGAL;
		part->eventConfig[i].config = XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG;
	}

}


PUBFUNC XSTATUS XQUOTA_UTILS_SetMonitorEvents( _in_ XQUOTA_CLIENT* client, _in_ XQUOTA_MONITOR_PART* monitor_part)
{
	XDEBUG_DEFINE_FUNC(XQUOTA_UTILS_SetMonitorEvents)

	XBOOL isEventFound = XFALSE;
	XBOOL isPartFound = XFALSE;
	XULONG i = 0;
	XULONG j = 0;
	XULONG k = 0;	
	
	XDEBUG_ASSERT( monitor_part->partHandle != XQUOTA_PART_ILLEGAL);
	XDEBUG_ASSERT( monitor_part->numberOfEvents != 0);
	XDEBUG_ASSERT( monitor_part->eventConfig != NULL);

	for(i=0; i<XQUOTA_MAX_PARTS; i++)
	{
		if(client->partsToMonitor[i].partHandle == monitor_part->partHandle)/*Client already added the part*/
		{
			for(j=0; j<monitor_part->numberOfEvents; j++)
			{
				XDEBUG_ASSERT(monitor_part->eventConfig[j].event != XQUOTA_MONITOR_EVENT_ILLEGAL);
				XDEBUG_ASSERT(monitor_part->eventConfig[j].event < XQUOTA_MONITOR_EVENT_LAST);
				isEventFound = XFALSE;
				for(k=0; k<MAX_XQUOTA_MONITOR_EVENTS; k++)
				{
					if(client->partsToMonitor[i].eventConfig[k].event == monitor_part->eventConfig[j].event)/*Requested event is already in monitoring*/
					{
						client->partsToMonitor[i].eventConfig[k].config = monitor_part->eventConfig[j].config;
						XDEBUG_LOW_REPORT_4(0u, "Updated config as: %lu for event : %d of part handle: %lu for client: %lu",monitor_part->eventConfig[j].config,monitor_part->eventConfig[j].event,monitor_part->partHandle,client->clientID);
						if(monitor_part->eventConfig[j].config == XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG)/*If new config is illegal, remove the event from monitoring*/
						{
							client->partsToMonitor[i].eventConfig[k].event = XQUOTA_MONITOR_EVENT_ILLEGAL;
							client->partsToMonitor[i].numberOfEvents--;
							XDEBUG_LOW_REPORT_3(0u, "Disabled event : %d of part handle: %lu for client: %lu",monitor_part->eventConfig[j].event,monitor_part->partHandle,client->clientID);
						}
						isEventFound = XTRUE;
						break;
					}
				}
				if(!isEventFound)/*Requested event is new*/
				{
					for(k=0; k<MAX_XQUOTA_MONITOR_EVENTS; k++)
					{
						if(client->partsToMonitor[i].eventConfig[k].event == XQUOTA_MONITOR_EVENT_ILLEGAL)/*check for empty slot*/
						{
							if(monitor_part->eventConfig[j].config == XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG)/*Illegal config is not allowed for new event*/
								return XQUOTA_ERR_INVALID_PARAMS;
							client->partsToMonitor[i].eventConfig[k].event = monitor_part->eventConfig[j].event;
							client->partsToMonitor[i].eventConfig[k].config = monitor_part->eventConfig[j].config;
							client->partsToMonitor[i].numberOfEvents++;
							XDEBUG_LOW_REPORT_4(0u, "Enabled event : %d of part handle: %lu for client: %lu with config: %lu",monitor_part->eventConfig[j].event,monitor_part->partHandle,client->clientID,monitor_part->eventConfig[j].config);
							isEventFound = XTRUE;
							break;
						}
					}
					if(!isEventFound)/*If no slot found*/
					 return XSTATUS_ERROR;
				}
				
			}
			if(client->partsToMonitor[i].numberOfEvents == 0)/*If all the events of  part are disabled*/
			{
				client->partsToMonitor[i].partHandle = XQUOTA_PART_ILLEGAL;
				XDEBUG_LOW_REPORT_2(0u, "Removed part handle: %lu for client: %lu",monitor_part->partHandle,client->clientID);
			}
			isPartFound = XTRUE;
			break;
		}
	}
	if(!isPartFound)/*Requested part is new*/
	{
		for(i=0; i<XQUOTA_MAX_PARTS; i++)
		{
			if(client->partsToMonitor[i].partHandle == XQUOTA_PART_ILLEGAL)/*check for empty slot*/
			{				
				XQUOTA_ClearClientPart(&client->partsToMonitor[i]);
				for(j=0; j<monitor_part->numberOfEvents; j++)
				{
					XDEBUG_ASSERT(monitor_part->eventConfig[j].event != XQUOTA_MONITOR_EVENT_ILLEGAL);
					XDEBUG_ASSERT(monitor_part->eventConfig[j].event < XQUOTA_MONITOR_EVENT_LAST);
					isEventFound = XFALSE;
					for(k=0; k<MAX_XQUOTA_MONITOR_EVENTS; k++)
					{
						if(client->partsToMonitor[i].eventConfig[k].event == XQUOTA_MONITOR_EVENT_ILLEGAL)/*check for empty slot*/
						{
							if(monitor_part->eventConfig[j].config == XQUOTA_MONITOR_EVENT_ILLEGAL_CONFIG)/*Illegal config is not allowed for new event*/
								return XQUOTA_ERR_INVALID_PARAMS;
							client->partsToMonitor[i].eventConfig[k].event = monitor_part->eventConfig[j].event;
							client->partsToMonitor[i].eventConfig[k].config = monitor_part->eventConfig[j].config;
							client->partsToMonitor[i].numberOfEvents++;
							isEventFound = XTRUE;
							XDEBUG_LOW_REPORT_4(0u, "Enabled event : %d of part handle: %lu for client: %lu with config: %lu",monitor_part->eventConfig[j].event,monitor_part->partHandle,client->clientID,monitor_part->eventConfig[j].config);
							break;
						}
						else if(client->partsToMonitor[i].eventConfig[k].event == monitor_part->eventConfig[j].event)/*If the same event is requested more than once*/
							return XQUOTA_ERR_INVALID_PARAMS;
					}
					if(!isEventFound)/*If no slot found*/
					 return XSTATUS_ERROR;
				}
				client->partsToMonitor[i].partHandle = monitor_part->partHandle;
				XDEBUG_LOW_REPORT_2(0u, "Added part handle: %lu for client: %lu",monitor_part->partHandle,client->clientID);
				isPartFound = XTRUE;
				break;
			}
					
		}
		if(!isPartFound)/*No slot for part*/
		 return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}

#endif


