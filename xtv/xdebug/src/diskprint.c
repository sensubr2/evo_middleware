/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* project include files */
#include "xdebug_ng.h"
#if !defined(XDEBUG_STANDALONE)
#include "xtvser_common.h"
#else												 /* XDEBUG_STANDALONE */
#include "xdebug.h"
#endif											 /* XDEBUG_STANDALONE */

#include "xtvtypes.h"
#include "xporting.h"
#if !defined(XDEBUG_STANDALONE)
#include "xt_t048.h"
#include "xtv1_037.h"
#include "xdevman_xtv.h"
#include "xdebug_xinit.h"
#endif											 /* !XDEBUG_STANDALONE */

#include "xsnprintf.h"
#include "general.h"
#include "diskprint.h"
#include "deviceman.h"

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_FILE("diskprint.c", XDBG)
#if 0 /* Reset indentation from the macros above */
;
#endif
#define FILEMODE  (XDBG_FS_OPEN_MODE_RDWR | XDBG_FS_OPEN_MODE_CREATE | XDBG_FS_OPEN_MODE_APPEND)
#define MAX_BLOCK_NUMBER  0xFFFFFFFF
#define XDEBUG_SERIAL_BUFFER_15_16_FULL_SIZE	(XDEBUG_SERIAL_BUFFER_SIZE - (XDEBUG_SERIAL_BUFFER_SIZE >> 4))
/*****************************************************************************\
  \Gloabls
  \*****************************************************************************/
/*****************************************************************************\
  \Variables
  \*****************************************************************************/
/* disk file details */
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
static XULONG   MaxLogFiles = 0u;	/* max old log files to keep on a disk */
static char     LogFileName[20];	/* current log file name */
#endif											 /* Debug compilation */

#if !defined(XDEBUG_STANDALONE) || (defined(XDEBUG_STANDALONE_WITH_FS))
XDBG_FS_HANDLE  Log_File_Handle = XDBG_FS_INVALID_HANDLE;
#endif

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT)
#if defined(XDEBUG_LEVEL_FATAL_ENABLED)
static XULONG  *End_Buffer_p = NULL;	/* This is a pointer to a variable in the PM area, to allow Dual to work properly */

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
extern XBOOL    XDEBUG_DiskPrintEnabled;
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

static XULONG   Temp_Lost_Msgs;
static XULONG  *Lost_Msgs = &Temp_Lost_Msgs;	/* Also a pointer for Dual */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
static XULONG   Current_Block_To_Write = MAX_BLOCK_NUMBER;
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
XSTATUS         XDEBUG_cleanup(void);
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL)
static XBOOL    Flush_in_Progress = XFALSE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */


/*****************************************************************************\
  \Functions Prototypes
  \*****************************************************************************/

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
#ifndef XDEBUG_STANDALONE
PRVFUNC void    XdebugNotifyFunc(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData);
#endif

PRVFUNC XSTATUS Find_Next_Log_File(void);
PRVFUNC XSTATUS Check_Write_Buffer(char *buf, XULONG len);
PRVFUNC XSTATUS Check_Write_Buffer_wh(char *buf, XULONG len);
PRVFUNC XSTATUS Write_To_Disk(XUCHAR * write_buf, const XUCHAR * end_of_data, XULONG buf_size);
PRVFUNC XSTATUS Write_Buffer(char *addr, XULONG size);
#endif

/*****************************************************************************\
  \Functions bodies
  \*****************************************************************************/

#if !defined(XDEBUG_STANDALONE)
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
#if defined(XDEBUG_CONFIG_FS_XTVFS)
/*lint -save -esym(818,clientData) *//* Can't be const */
PRVFUNC void    XdebugNotifyFunc(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XDEVMAN_STATE_TYPE eStateType, XUSHORT oldState, XUSHORT newState, XULONG nData)
	/*lint -restore */
{
	XSTATUS         status;
	XDEVMAN_LOGICAL_DEVICE_INFO device_info;
	XDEBUG_DEFINE_FUNC(XdebugNotifyFunc);

	XDEBUG_LOW_REPORT_5(0u, "device 0x%lX, state 0x%X 0x%X->0x%X (data 0x%lX)", (XULONG) hDevice, eStateType, oldState, newState, nData);

	if( eStateType == XDEVMAN_STATE_TYPE_DISK_SUSPEND)
	{
		DEVICEMAN_CommandStatusCallback(XdebugClientHandle,DEVICEMAN_NOTIFY_COMMAND_TAG(nData),E_COMMAND_STATUS_SUCCESS);
		return;
	}
#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	else if (eStateType == XDEVMAN_STATE_TYPE_RELEASE_DISK)
	{
		DEVICEMAN_CommandStatusCallback(XdebugClientHandle,DEVICEMAN_NOTIFY_COMMAND_TAG(nData),E_COMMAND_STATUS_SUCCESS);
		return;
	}
#endif
	else if (eStateType != XDEVMAN_STATE_TYPE_ACTIVATION) {
		XDEBUG_LOW_REPORT_0(0u, "Ignoring change of irrelevant state");
		return;
	}
	if (hDevice == XdebugDeviceHandle) {
		/* If it's the current device, it should only be a disconnect */
		if (newState == (XUSHORT) XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
			XDEBUG_ASSERT_ZERO("Can't activate active device!");
		} else {
			XDEBUG_Disk_Status(XDEBUG_CONFIG_FS_ROOT, XDEBUG_EVENT_UMOUNT);
			sprintf(XDEBUG_CONFIG_FS_ROOT, "%s", "");
			XdebugDeviceHandle = XDEVMAN_ILLEGAL_HANDLE;
		}
	} else if (hDevice == XDEVMAN_ILLEGAL_HANDLE) {
		/* Could be a new disk */
		if (newState == (XUSHORT) XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
			status = XDEVMAN_GetDeviceInfo(hDevice, &device_info);
			if (status != XSTATUS_OK) {
				XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "XDEVMAN_GetDeviceInfo returned an error");
				return;
			}

			if (device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL
#ifdef XDEBUG_CONFIG_USE_EXTERNAL_DISK
					|| device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION
#endif
			   ) {
				XdebugDeviceHandle = hDevice;
				(void) xsnprintf(XDEBUG_CONFIG_FS_ROOT, sizeof (device_info.deviceSpec.diskInfo.driveLetter), "%s", device_info.deviceSpec.diskInfo.driveLetter);
				XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "Initializing drive %s...", XDEBUG_CONFIG_FS_ROOT);
				XDEBUG_Disk_Status(XDEBUG_CONFIG_FS_ROOT, XDEBUG_EVENT_MOUNT);
			} else {
				XDEBUG_LOW_REPORT_0(0u, "Irrelevant drive");
			}
		} else {
			XDEBUG_LOW_REPORT_0(0u, "Irrelevant newState");
		}
	} else {
		/* We already have a disk connected: not interested in any new ones */
		XDEBUG_LOW_REPORT_0(0u, "A disk is already activated");
	}
	return;
}

#endif											 /* XDEBUG_CONFIG_FS_XTVFS */
#endif
#endif											 /* XDEBUG_STANDALONE */

#if !defined(XDEBUG_STANDALONE)
PUBFUNC XSTATUS XDEBUG_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_StopDeviceActivity)
		;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	XDATA dev_val;
	XULONG capable_check; 
	XSTATUS stat;
#endif
	(void) cb_func;
	(void) compTag;
	XDEBUG_MILESTONE_2(0u, "Stopping device 0x%lX. reason = %d", (XULONG) hDevice, reason);

	/* Use the existing XdebugNotifyFunc to disconnect the disk */
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		dev_val.length = sizeof(XULONG);
		dev_val.data = &capable_check;
		stat = XDEVMAN_GetLogicalDeviceProp(hDevice,XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,&dev_val);
		if((stat == X_OK) && (((capable_check) & XDEVMAN_LD_CAPABILITY_PVR) != 0)){
#endif
	
	XdebugNotifyFunc(hDevice, XDEVMAN_STATE_TYPE_ACTIVATION, XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE, XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED, 0);
	/* Switch to D2S */
	XDEBUG_SwitchOutput(UART_TYPE_BUF_MAGIC);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	}
#endif
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XDEBUG_EnterMode(XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION	action, XINIT_CHANGE_MODE_CALLBACK cb_func, XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_EnterMode)
		;

	(void) cb_func;
	(void) compTag;
	switch(mode)
	{
		case SYSTEM_MODE_FULL_PVR :
			if (action == E_XMODE_ACTION_RUN)
			{
				#ifdef XDEBUG_CONFIG_USE_EXTERNAL_DISK
					#ifdef XDEBUG_CONFIG_LOG_TO_DISK
					/* CQ01258487 */
					 /*if D2D && External disk is present then put xdebug in D2D mode */
				 	XDEBUG_SwitchOutput(DISK_TYPE_BUF_MAGIC);
					#endif
				#else
				XDEBUG_MILESTONE_2(0u, "Ignoring call to change mode to 0x%lX with action 0x%lX", (XULONG) mode, (XULONG) action);		
				#endif
			}
			else
			{
			 XDEBUG_MILESTONE_2(0u, "Ignoring call to change mode to 0x%lX with action 0x%lX", (XULONG) mode, (XULONG) action);
			}
			break;
		default:	
			XDEBUG_MILESTONE_2(0u, "Ignoring call to change mode to 0x%lX with action 0x%lX", (XULONG) mode, (XULONG) action);
	}



	return XSTATUS_OK;
}
#endif /* !XDEBUG_STANDALONE */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS Find_Next_Log_File(void)
	/*!<
	  \Description:  Find Next file to use after current is full
	  \Parameters:
	  \Returns:  XTVFS_SUCCEED if no error occurred
	  \*--------------------------------------------------------------------------- */
{
	XULONG          next;
	XDEBUG_DEFINE_FUNC(Find_Next_Log_File)
		;

	/* First close the Current file */

	if (XSTATUS_OK != XDBG_FS_Close(Log_File_Handle)) {
#ifdef ENABLE_LP64_SUPPORT
		XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "XTVFS_Close of <%s> handle=%d failed", LogFileName, (const char *) Log_File_Handle);
#else
		XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG, "XTVFS_Close of <%s> handle=%d failed", LogFileName, (int) Log_File_Handle);
#endif
	} else {
		Log_File_Handle = XDBG_FS_INVALID_HANDLE;
	}

	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = 0u;	/* We will open new file */

	/* Find the next file that should be used */

	next = XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] + 1u;

	if (next >= MaxLogFiles) {
		next = 0u;
	} else {
		/* The only case that we don't delete is when the list is short */
		/* Like this "0 1 2 3 4 5" (first is "0" last will be "6" ) */
		if ((XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER] <= XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER]) && (next < (MaxLogFiles - LOOP_EXTRA_SIZE))) {

			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = next;
			/* No change of FIRST (yet) */
			return XSTATUS_OK;
		}
	}
	(void) DISKPRINT_GetFileName(LogFileName, (int) XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER]);

	if (XSTATUS_OK != XDBG_FS_Delete(LogFileName)) {
		XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_Delete of <%s> failed", LogFileName);
	} else {

		XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "D2D delete old log file <%s>", LogFileName);
	}

	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = next;

	XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER]++;

	if (XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER] >= MaxLogFiles) {
		XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER] = 0u;
	}

	return XSTATUS_OK;
}
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */

/*===========================================================================*/
XSTATUS XDEBUG_StartNewLogFile(void)
{
	XDEBUG_DEFINE_FUNC(XDEBUG_StartNewLogFile)
		;
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
	if (XSTATUS_OK != Find_Next_Log_File()) {
		return XSTATUS_ERROR;
	}

	(void) DISKPRINT_GetFileName(LogFileName, (int) XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER]);

	XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "Create new DBG file=<%s>", LogFileName);

	if (XSTATUS_OK != XDBG_FS_Open(LogFileName, FILEMODE, &Log_File_Handle)) {
		XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "XFS_Open of <%s> failed", LogFileName);
		return XSTATUS_ERROR;
	}
#else												 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_ERROR;
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_OK;
}

#else /* !defined XDEBUG_LEVEL_FATAL_ENABLED */

#if !defined(XDEBUG_STANDALONE)
PUBFUNC XSTATUS XDEBUG_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag)
{
	(void) hDevice;
	(void) reason;
	(void) cb_func;
	(void) compTag;
	return XSTATUS_OK;
}

PUBFUNC XSTATUS XDEBUG_EnterMode(XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION	action, XINIT_CHANGE_MODE_CALLBACK cb_func, XULONG compTag)
{
	(void) mode;
	(void) action;
	(void) cb_func;
	(void) compTag;
	return XSTATUS_OK;
}
#endif /* !defined(XDEBUG_STANDALONE) */
#endif /* !defined XDEBUG_LEVEL_FATAL_ENABLED */
#endif											 /* defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) */

#if !defined(XDEBUG_STANDALONE) || defined(XDEBUG_STANDALONE_WITH_FS)

/*===========================================================================*/
PUBFUNC XSTATUS DISKPRINT_GetFileName(char *filename, int number)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_GetFileName)
		;
	if (filename == NULL) {
		return XSTATUS_ERROR;
	}
	sprintf(filename, "%s%sDBG_%d.LOG", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR, number);
	XDEBUG_HIGH_REPORT_1(0u, "Filename is %s", filename);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DISKPRINT_GetConfigFileName(char *filename)
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_GetFileName)
		;
	if (filename == NULL) {
		return XSTATUS_ERROR;
	}
	sprintf(filename, "%s%sXDebug.cfg", XDEBUG_CONFIG_FS_ROOT, XDEBUG_CONFIG_FS_SEPARATOR);
	XDEBUG_HIGH_REPORT_1(0u, "Config file is %s", filename);
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC void Find_Last_Log_File(XULONG * current, XULONG * first)
{
#ifndef XTVSER_CONFIG_MW_MI_SLAVE
	XULONG          i;
	XBOOL           exists = XFALSE;
	XDEBUG_DEFINE_FUNC(Find_Last_Log_File)
		;
	/* Find the first file that was used (up to LOOP_EXTRA_SIZE) */

	for (i = 0u; i <= LOOP_EXTRA_SIZE; i++) {
		(void) DISKPRINT_GetFileName(LogFileName, (int) i);

		(void) XDBG_FS_CheckExist(LogFileName, &exists);
		if (XTRUE == exists) {
			break;
		}
	}
	if (i > LOOP_EXTRA_SIZE) {
		/* No file was found - formated disk! start from 0 */
		*current = 0u;
		*first = 0u;
		return;
	}
	*first = i;
	/* We found the first one, now lets find the GAP (if any ) */
	for (i = 1u; i < (MaxLogFiles - LOOP_EXTRA_SIZE); i++) {
		(void) DISKPRINT_GetFileName(LogFileName, (int) *first + (int) i);

		(void) XDBG_FS_CheckExist(LogFileName, &exists);
		if (XFALSE == exists) {
			break;
		}
	}
	if (i >= (MaxLogFiles - LOOP_EXTRA_SIZE)) {
		/* All the list is present! (e.g. the list is "2 3 4 5 6 7 8" or "1 2 3 4 5 6 7"
		 * (while MaxLogFiles == 7 + 2)) The GAP is at start and possibly at
		 * the end too */

		*current = (*first + (MaxLogFiles - LOOP_EXTRA_SIZE)) - 1u;
		/* First is already set properly */
		return;
	}

	*first += i - 1u;															 /* The first before the GAP (if any ) */
	/* It can be GAP of size LOOP_EXTRA_SIZE or can be the end of the list (if
	 * no GAP) so check if there is a file after the GAP */

	(void) DISKPRINT_GetFileName(LogFileName, (int) *first + 1 + (int) LOOP_EXTRA_SIZE);

	(void) XDBG_FS_CheckExist(LogFileName, &exists);
	if (XFALSE == exists) {

		/* No file was found after the GAP (no GAP), so the last file is the
		 * "first" (e.g. the list is "0 1 2 3 4 5") */

		*current = *first;
		*first = 0u;
		return;
	}
	/* There is a GAP so all list is there like: "0 1 2    5 6 7 8"
	 * (while MaxLogFiles == 7 + 2) and the last one is "2" and first == "5" */

	*current = *first;
	*first += 1u + LOOP_EXTRA_SIZE;
#else												 /* XTVSER_CONFIG_MW_MI_SLAVE */

	*current = *first = 0u;
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
	return;
}
#endif											 /* XDEBUG_STANDALONE */

/*===========================================================================*/
XSTATUS DISKPRINT_SetOutputDisk(const char *diskname, XBOOL enabled)
{
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE) && defined(XDEBUG_LEVEL_FATAL_ENABLED)
	XI64            disk_size;
	XLONG           sizeHigh;
	XULONG          sizeLow;
	XI64            minDiskSize;
	long            MaxLogDiskSpace;
	float           maxLogDiskSpaceF;
	XULONG          low_file_size;
	XLONG           hi_file_size;
	XI64            file_size;
	XBOOL           exists;
	XDEBUG_DEFINE_FUNC(DISKPRINT_SetOutputDisk)
		;

	if (diskname[0] == '\0') {
		return XSTATUS_NOT_AVAILABLE;
	}
#ifdef XDEBUG_CONFIG_FS_XTVFS
	(void) xsnprintf(XDEBUG_CONFIG_FS_ROOT, (size_t) 3 /* 2 + 1 null */ , "%s", diskname);
#endif											 /* XDEBUG_CONFIG_FS_XTVFS */

	if (XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] != 0u) {	/* In cold boot it get set to 0 */

		MaxLogFiles = XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] + LOOP_EXTRA_SIZE;

		if (enabled == XTRUE) {
			(void) DISKPRINT_GetFileName(LogFileName, (int) XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER]);
			(void) XDBG_FS_CheckExist(LogFileName, &exists);
			if (XTRUE == exists) {
				/* Open the last file we worked on */
				if (XSTATUS_OK != XDBG_FS_Open(LogFileName, FILEMODE, &Log_File_Handle)) {
					XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "XFS_Open failed to open last worked DBG file=<%s>", LogFileName);
					return XSTATUS_ERROR;
				}

				XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Open last worked DBG file=<%s>, size=%lu KB", LogFileName, XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] >> 10u);

				return XSTATUS_OK;
			} else {
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "Can't find last worked file=<%s> - assume disk was formatted", LogFileName);
			}
		}
	}

	if (XSTATUS_OK != XDBG_FS_GetTotalSpace(XDEBUG_CONFIG_FS_ROOT, &disk_size)) {
		XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_DiskFreeSpace for <%s> failed", XDEBUG_CONFIG_FS_ROOT);
		return XSTATUS_ERROR;
	}

	/* if the disk size is less than the minimal size for printing - set LogDiskName to "\0" */
	XI64SetLong(&minDiskSize, MIN_DISK_SIZE_HIGH, MIN_DISK_SIZE_LOW);

	if (!(XI64GE(&disk_size, &minDiskSize))) {
#ifdef XDEBUG_DEBUG
#ifdef XDEBUG_CONFIG_READ_D2D
		if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		{
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !ERR -XDBG >**** XDEBUG: Disk too small for D2D support! (required minimum: %d GB)\r\n", MIN_DISK_SIZE_HIGH * 4);
		}
#endif
		return XSTATUS_ERROR;
	}

	/* calculate the max number of files to be written to the disk - 1% of disk size divided to 100M */
	XI64GetLong(&disk_size, &sizeHigh, &sizeLow);

	MaxLogDiskSpace = (sizeHigh * (XLONG) HIGH_TO_MB) + ((XLONG) sizeLow / (XLONG) LOW_TO_MB);	/* calculate the total space in MB  */
	maxLogDiskSpaceF = (float) MaxLogDiskSpace *(float) SPACE_FOR_LOG;	/* size of 1% in KB */
	MaxLogDiskSpace = (long) maxLogDiskSpaceF;

	MaxLogFiles = (XULONG) MaxLogDiskSpace / MAX_FILE_SIZE_IN_MB;

	if (MaxLogFiles > MAX_DISK_FILES) {
		XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG, "Found MaxLogFiles=%lu, limit to=%d", MaxLogFiles, MAX_DISK_FILES);
		MaxLogFiles = MAX_DISK_FILES;
	}

	XDEBUG_MILESTONE_1(XDEBUG_LABU_MSG_FLAG, "Set MaxLogFiles=%lu", MaxLogFiles);

	MaxLogFiles += LOOP_EXTRA_SIZE;

	Find_Last_Log_File(&XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER], &XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER]);

	(void) DISKPRINT_GetFileName(LogFileName, (int) XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER]);

	(void) XDBG_FS_CheckExist(LogFileName, &exists);
	if (XTRUE == exists) {
		if (XSTATUS_OK == XDBG_FS_GetFileSize(LogFileName, &file_size)) {
			XI64GetLong(&file_size, &hi_file_size, &low_file_size);
			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = low_file_size;
		} else {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_stat of <%s> failed!", LogFileName);
			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = 0u;
		}
	} else {
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_stat of <%s> failed!", LogFileName);
		XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = 0u;
	}
	if (enabled == XTRUE) {
		if (XSTATUS_OK != XDBG_FS_Open(LogFileName, FILEMODE, &Log_File_Handle)) {
			XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "XFS_Open failed to open last worked DBG file=<%s>", LogFileName);
			return XSTATUS_ERROR;
		}
		XDEBUG_MILESTONE_2(XDEBUG_LABU_MSG_FLAG, "Open last used DBG file=<%s>, size=%lu KB", LogFileName, XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] >> 10);
	}
	XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] = MaxLogFiles - LOOP_EXTRA_SIZE;
#else
	/* Stub function */
	(void) diskname;
	(void) enabled;
#endif											 /* !XTVSER_CONFIG_MW_MI_SLAVE */
	return XSTATUS_OK;
}

#if defined(XDEBUG_CONFIG_SUPPORT_DISK_PRINT) && defined(XDEBUG_LEVEL_FATAL_ENABLED)

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
#ifndef XDEBUG_CONFIG_LIMIT_WRITE_SIZE
#define XDEBUG_CONFIG_LIMIT_WRITE_SIZE (1024u*1024u)
#endif											 /* XDEBUG_CONFIG_LIMIT_WRITE_SIZE */

PRVFUNC XSTATUS Write_Buffer(char *addr, XULONG size)
{
	int             bytesWritten;
	XULONG          tmp_cur_dbg_log_size;
	XLONG           hi_file_size;
	char           *p = addr;
	XI64            file_size;
	XBOOL           exists;
	XULONG          bytes_to_write = XDEBUG_CONFIG_LIMIT_WRITE_SIZE;

	XDEBUG_DEFINE_FUNC(Write_Buffer)
		;

	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] += size;

	if (!(XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER] & 0x1FFu)) {	/* Validate current log size every 512 blocks */

		(void) XDBG_FS_CheckExist(LogFileName, &exists);
		if (XTRUE == exists) {
			if (XSTATUS_OK != XDBG_FS_GetFileSize(LogFileName, &file_size)) {
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_stat of <%s> failed!", LogFileName);
				XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = MAX_FILE_SIZE_IN_BYTES;
			} else {
				XI64GetLong(&file_size, &hi_file_size, &tmp_cur_dbg_log_size);

				if (tmp_cur_dbg_log_size > (XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] + XDEBUG_BUFFER_SIZE)) {

					XDEBUG_WARNING_3(XDEBUG_LABU_MSG_FLAG, "Mismatch1 %s size, stat size=%lu, memory size=%lu", LogFileName, tmp_cur_dbg_log_size, XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE]);

					XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = MAX_FILE_SIZE_IN_BYTES;
				} else {
					if ((tmp_cur_dbg_log_size > (MAX_FILE_SIZE_IN_BYTES + XDEBUG_BUFFER_SIZE)) && (XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] < MAX_FILE_SIZE_IN_BYTES)) {

						XDEBUG_WARNING_3(XDEBUG_LABU_MSG_FLAG, "Mismatch2 %s size, stat size=%lu, memory size=%lu", LogFileName, tmp_cur_dbg_log_size, XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE]);

						XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = MAX_FILE_SIZE_IN_BYTES;
					}
				}
			}
		} else {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "XTVFS_stat of <%s> failed!", LogFileName);
			XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = MAX_FILE_SIZE_IN_BYTES;
		}
	}

	if ((XDBG_FS_INVALID_HANDLE == Log_File_Handle) || (XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] >= MAX_FILE_SIZE_IN_BYTES)) {
		if (XSTATUS_OK != XDEBUG_StartNewLogFile()) {
			return XSTATUS_ERROR;
		}
	}

	while (size > 0u) {
		if (size > XDEBUG_CONFIG_LIMIT_WRITE_SIZE) {
			bytes_to_write = XDEBUG_CONFIG_LIMIT_WRITE_SIZE;
		} else {
			bytes_to_write = size;
		}
		if (XSTATUS_OK != XDBG_FS_Write(Log_File_Handle, p, (int) bytes_to_write, &bytesWritten)) {
			return XSTATUS_ERROR;
		}
		size -= bytes_to_write;
		p += bytes_to_write;
	}

	return XSTATUS_OK;
}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
PRVFUNC XSTATUS Check_Write_Buffer(char *buf, XULONG len)
{
	XDEBUG_DEFINE_FUNC(Check_Write_Buffer)
		;

	if (XSTATUS_OK != Write_Buffer(buf, len)) {

		if (Current_Block_To_Write != MAX_BLOCK_NUMBER) {
			XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "write block=%lu failed", Current_Block_To_Write);
		} else {
			XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG, "post mortem block=%lu write failed", Current_Block_To_Write);
		}

		return XSTATUS_ERROR;
	}
	return XSTATUS_OK;
}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
PRVFUNC XSTATUS Check_Write_Buffer_wh(char *buf, XULONG len)
{
	XDEBUG_DEFINE_FUNC(Check_Write_Buffer_wh)
		;

	buf[XDEBUG_MSG_SOM_POS] = (char) XDEBUG_SOM;
	buf[XDEBUG_MSG_LEN_POS] = (char) len;
	buf[XDEBUG_MSG_OFC_LEVELS_POS] = (char) XDEBUG_LEVEL_MILESTONE;
	buf[XDEBUG_MSG_USR_LEVELS_POS] = 0;
	buf[XDEBUG_MSG_USR_FLAGS_POS] = 0;
	buf[XDEBUG_MSG_OFC_FLAGS_POS] = (char) XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_NO_ENCRYPT_FLAG);
	buf[XDEBUG_MSG_HEADER_LEN + len] = '\n';

	return Check_Write_Buffer(buf, len + XDEBUG_MSG_OVERHEAD_LEN);
}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
PRVFUNC XSTATUS Write_To_Disk(XUCHAR * write_buf, const XUCHAR * end_of_data, XULONG buf_size)
{
	XUCHAR         *cur_msg_p = write_buf;
	XUCHAR          cur_size;
	XUCHAR          out_of_sync = 0u;
	XUCHAR          i = 0u;
	XUCHAR         *p;
	XUCHAR          real_size;
	XDEBUG_DEFINE_FUNC(Write_To_Disk)
		;

	while ((XULONG) cur_msg_p < (XULONG) end_of_data) {

		if (*cur_msg_p != XDEBUG_SOM) {
			p = cur_msg_p + 1;
			for (cur_size = 0u; cur_size < XDEBUG_MAX_MSG_LEN; cur_size++) {
				if (*p == XDEBUG_SOM) {
					break;
				}
				p++;
			}
			*(p - 1) = (XUCHAR) '\0';
			XDEBUG_ERROR_3(XDEBUG_LABU_MSG_FLAG, "Buffer offset=%lu, out of sync, lost size=%d, data=<%s>", (XULONG) cur_msg_p - (XULONG) write_buf, cur_size, cur_msg_p);
			cur_msg_p = p;
			if (out_of_sync++ > MAX_OUT_OF_SYNC) {
				XDEBUG_WARNING_0(XDEBUG_LABU_MSG_FLAG, "Too many out of sync messages in buffer; dropping the buffer");

				return XSTATUS_OK;											 /* We can't recover from this problem */
			}
			continue;
		}
		out_of_sync = 0u;
		real_size = (cur_size = cur_msg_p[XDEBUG_MSG_LEN_POS]);

#if !defined(XDEBUG_CONFIG_D2S_VIA_CORE)

#if defined(XDEBUG_DEBUG)
#ifdef XDEBUG_CONFIG_READ_D2D
		if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		{
			if (cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_LABU_MSG_FLAG)) {
				XDEBUG_SERIAL_OUT1("%s\r\n", cur_msg_p + XDEBUG_MSG_START_LEN);
				cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] &= (XUCHAR) ~ XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_LABU_MSG_FLAG);
			}
		}
#endif											 /* XDEBUG_DEBUG */

#ifdef XDEBUG_CONFIG_READ_D2D
		if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		{
			if (cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_UART_MSG_FLAG)) {
				XDEBUG_SERIAL_OUT1("%s", cur_msg_p + XDEBUG_MSG_START_LEN);
				cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] &= (XUCHAR) ~ XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_UART_MSG_FLAG);
			}
		}
		/* !Exclusive_UART */
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

		/* CQ 14806 again */
		if (cur_size == 0u) {
			real_size = (cur_size = (cur_msg_p[XDEBUG_MSG_LEN_POS] = XDEBUG_MAX_MSG_LEN));
		}

		/* Check what is the real size - in case msg is the max size */
		if (cur_size == XDEBUG_MAX_MSG_LEN) {

			p = cur_msg_p + XDEBUG_MSG_HEADER_LEN;
			real_size = (XUCHAR) strlen((char *) p);

			if (real_size > XDEBUG_MAX_MSG_LEN) {			 /* Should not happen */
				/* TODO: Add an assert here! */
				real_size = XDEBUG_MAX_MSG_LEN;
			}

			if (real_size < XDEBUG_MAX_MSG_LEN) {

				p += real_size;
				*p++ = (XUCHAR) '\n';

				/* Pad with blanks (if size is not  XDEBUG_MAX_MSG_LEN) */
				for (i = real_size + 1u; i < XDEBUG_MAX_MSG_LEN; i++) {
					*p++ = (XUCHAR) ' ';
				}
			}
		}

		/*This flag is misnamed -- it means either NOT to be encrypted, or already Done */
		if (!(cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] & XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_TO_DO_ENCRYPTION))) {
#ifdef XDEBUG_CONFIG_ENCRYPTION_ON
			/* Encrypt the message */
			XDEBUG_EncMessage((char *) cur_msg_p + XDEBUG_MSG_HEADER_LEN, (int) cur_size);
			cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] |= XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_ENCRYP_DONE_FLAG);
#else
			/* Mark it as not needing encryption */
			cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] |= XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_TO_DO_ENCRYPTION);
			cur_msg_p[XDEBUG_MSG_OFC_FLAGS_POS] |= XDEBUG_GET_OFC_FLAGS_VALUE(XDEBUG_NO_ENCRYPT_FLAG);
#endif
		}

		cur_msg_p[(cur_size + XDEBUG_MSG_OVERHEAD_LEN) - 1u] = (XUCHAR) '\n';

		cur_msg_p += cur_size + XDEBUG_MSG_OVERHEAD_LEN;
	}

	*cur_msg_p++ = (XUCHAR) '\n';
	/* Pad with blanks till buf_size */
	p = write_buf + buf_size;
	while ((XULONG) cur_msg_p < (XULONG) p) {
		*cur_msg_p++ = (XUCHAR) ' ';
	}
	*--cur_msg_p = (XUCHAR) '\n';

	XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_END_BUF_ENC_STATE;

	return Check_Write_Buffer((char *) write_buf, buf_size);
}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

/*===========================================================================*/
XUCHAR         *DISKPRINT_XDEBUG_get_buf(XUSHORT msg_len, XULONG level_flags, XULONG * msg_no)
{

	XUCHAR         *start_msg_p;
	XBOOL           send_buffer = XFALSE;
#ifdef XDEBUG_DEBUG
	/* Save the status so we can print a message after the critical section */
	XULONG          original_state = 0u;
#endif
	XDEBUG_DEFINE_FUNC(DISKPRINT_XDEBUG_get_buf)
		;

	/* If we're planning on halting, don't allocate any new messages */
	if (LatestAssert.halt == XTRUE) {
		return NULL;
	}

	if (!Xdebug_Is_Ready) {
		return NULL;
	}
#ifdef XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL
	if (Flush_in_Progress == XTRUE) {
		return NULL;
	}
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

	if (!(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		START_CRITICAL;
	}

	if (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] > *End_Buffer_p) {	/* The buffer is full  */

		if ((XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_ABNORMAL_REBOOT_STATE) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_WARM_REBOOT_STATE)) {

			/* We don't switch buffers if POST MORTEM is expected */
			if (!(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
				END_CRITICAL;
			}
			(*Lost_Msgs)++;
			return NULL;
		}

		if (XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] != 0u) {
			/* second buffer is busy; didn't finish the last dump - or boot
			 * time and both buffers are full  */

			/* try to recover by losing current buffer */
			XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = XDEBUG_Memory_Flags[USED_BUFFER_POS];

			*Lost_Msgs += (XUSHORT) XDEBUG_Memory_Flags[CUR_MSGS_IN_POS];
			XDEBUG_Memory_Flags[CUR_MSGS_IN_POS] = 0u;

			if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_ACTIVE_STATE) {
				XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_COPY_BUF_READY_STATE;
			}
#ifdef XDEBUG_DEBUG
			else {
				original_state = XDEBUG_Memory_Flags[XDEBUG_STATE_POS];
			}
#endif
		} else {

			XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] = XDEBUG_Memory_Flags[USED_BUFFER_POS];	/* dump the current buffer */
			XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS] = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];

			XDEBUG_Memory_Flags[CUR_MSGS_IN_POS] = 0u;

			/* swap buffers */
			if (XDEBUG_Memory_Flags[USED_BUFFER_POS] == XDEBUG_BUFFER_0_ADDR) {

				XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = (XDEBUG_Memory_Flags[USED_BUFFER_POS] = XDEBUG_BUFFER_1_ADDR);
			} else {

				XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = (XDEBUG_Memory_Flags[USED_BUFFER_POS] = XDEBUG_BUFFER_0_ADDR);
			}
			XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] += HEADER_TIME_STR_LEN + XDEBUG_MSG_OVERHEAD_LEN;	/* reserve room */

			/* set the new end of current buffer */
			*End_Buffer_p = (((XDEBUG_Memory_Flags[USED_BUFFER_POS] + XDEBUG_BUFFER_SIZE) - XDEBUG_MAX_MSG_LEN) - XDEBUG_MSG_OVERHEAD_LEN);
			send_buffer = XTRUE;
		}
	}

	start_msg_p = (XUCHAR *) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];

	if (!msg_len || (msg_len > XDEBUG_MAX_MSG_LEN)) {
		msg_len = XDEBUG_MAX_MSG_LEN;
	}

	XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] += (XULONG) msg_len + XDEBUG_MSG_OVERHEAD_LEN;

	if (level_flags & XDEBUG_RAW_MSG_FLAG) {
		*msg_no = XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS];	/* Just to know if it was taken */
	} else {
		*msg_no = XDEBUG_Memory_Flags[XDEBUG_MSG_COUNTER_POS]++;
	}

	/* See the comment in serialprint.c for why we add a basic header here (or CQ 14806) */
	start_msg_p[XDEBUG_MSG_SOM_POS] = XDEBUG_SOM;
	start_msg_p[XDEBUG_MSG_LEN_POS] = (XUCHAR) 0;

	XDEBUG_Memory_Flags[CUR_MSGS_IN_POS]++;

	if (!(level_flags & XDEBUG_KERNEL_CONTEXT_FLAG)) {
		END_CRITICAL;
	}
#if defined XDEBUG_DEBUG
	if (original_state != 0u) {
#ifdef XDEBUG_CONFIG_READ_D2D
		if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
		{
			XDEBUG_SERIAL_OUT1("9999 ^00000000 !ERR -XDBG >#### XDEBUG lost buffer, in state=%lu\r\n", original_state);
		}
	}
#endif

	if (send_buffer) {
		/* We can't write buffer - if disk is not ready yet */
		if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_ACTIVE_STATE) {

#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL) && defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH)
			XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >**** Flush Signalled\r\n");
			XDEBUG_MILESTONE_0(0u, "Flush signalled");
			Flush_in_Progress = XTRUE;
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

			XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_COPY_BUF_READY_STATE;
#ifdef XDEBUG_DEBUG
#ifdef XDEBUG_CONFIG_READ_D2D
			if (!Exclusive_UART)
#endif											 /* XDEBUG_CONFIG_READ_D2D */
			{
				XDEBUG_SERIAL_OUT1("9999 ^00000000 !MIL -XDBG >#### XDEBUG D2D block is ready T=%lu\r\n", XDEBUG_get_time_in_ms());
			}
#endif
		} else {
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG, "Disk not ready state=%lu", XDEBUG_Memory_Flags[XDEBUG_STATE_POS]);
		}
	} else {
	}

	return start_msg_p;
}

/*===========================================================================*/
void DISKPRINT_XDEBUG_Ck_Ready(void)
{
	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		Xdebug_Is_Ready = XFALSE;

		if (XDEBUG_Init_Was_Called != XDEBUG_INITIALIZED) {
			return;
		}

		Xdebug_Is_Ready = XTRUE;
	}
}

/*===========================================================================*/
void DISKPRINT_Abnormal_Dump()
{
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
	XULONG          last_buffer_used_size;
	char           *disk_msg_p = &XDEBUG_Tmp_Buf[XDEBUG_MSG_HEADER_LEN];
	XDEBUG_DEFINE_FUNC(DISKPRINT_Abnormal_Dump)
		;

	/* Always rewrite one before last buffer - possibly disk write was not
	 * completed */
#ifdef XDEBUG_DEBUG
	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### XDEBUG Start POST MORTEM check\r\n");
#endif

	switch (XDEBUG_Memory_Flags[XDEBUG_LAST_STATE_POS]) {
		case XDEBUG_COPY_BUF_READY_STATE:
			if (!XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS]) {	/* Just to be sure */
				break;
			}

			strcpy(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG START dump one before last POST MORTEM buffer\r\n");
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
			(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));

			(void) Write_To_Disk((XUCHAR *) XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], (XUCHAR *) XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS], XDEBUG_BUFFER_SIZE);

			strcpy(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG END dump one before last POST MORTEM buffer\r\n");

#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
			(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));

			break;

		case XDEBUG_START_BUF_ENC_STATE:
		case XDEBUG_END_BUF_ENC_STATE:
		case XDEBUG_END_BUF_WRITE_STATE:
			if (!XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS]) {	/* Just to be sure */
				break;
			}

			strcpy(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG dump one before last POST MORTEM buffer (check for duplication)\r\n");
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
			(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));

			if (XDEBUG_Memory_Flags[XDEBUG_LAST_STATE_POS] == (XULONG) XDEBUG_START_BUF_ENC_STATE) {
				(void) Write_To_Disk((XUCHAR *) XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], (XUCHAR *) XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS], XDEBUG_BUFFER_SIZE);
			} else {
				(void) Check_Write_Buffer((char *) XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], XDEBUG_BUFFER_SIZE);
			}
			break;
		default:
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### XDEBUG one before last buffer was written OK to disk\r\n");
#endif
			break;
	}

	if ((last_buffer_used_size = (XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[USED_BUFFER_POS])) > 0u) {

		sprintf(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG START dump POST MORTEM last block=%lu used size=%lu KB to log=%s\r\n", XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER] - 1u, last_buffer_used_size >> 10, LogFileName);

#ifdef XDEBUG_DEBUG
		XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
		(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));

		(void) Write_To_Disk((XUCHAR *) XDEBUG_Memory_Flags[USED_BUFFER_POS], (XUCHAR *) XDEBUG_Memory_Flags[CUR_BUFFER_P_POS], XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] - XDEBUG_Memory_Flags[USED_BUFFER_POS]);
		strcpy(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG END dump POST MORTEM last buffer\r\n");
#ifdef XDEBUG_DEBUG
		XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
		(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));
	} else {
		strcpy(disk_msg_p, "9999 ^00000000 !MIL -XDBG >#### XDEBUG POST MORTEM last buffer is empty\r\n");
#ifdef XDEBUG_DEBUG
		XDEBUG_SERIAL_OUT(disk_msg_p);
#endif
		(void) Check_Write_Buffer_wh(XDEBUG_Tmp_Buf, (XULONG) strlen(disk_msg_p));
	}
#ifdef XDEBUG_DEBUG
	XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >#### XDEBUG End POST MORTEM check\r\n");
#endif
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */
}

#if !defined(XTVSER_CONFIG_MW_MI_SLAVE)
/*===========================================================================*/
/*lint -save -esym(818,v) *//* Can't be const */
void DISKPRINT_FlushMemMain(void *v)
	/*lint -restore */
{
	XULONG          task_pull_delay = X_NDS_OS_Time_Tick_Per_Sec() >> 5;	/* Sleep for 32 ms */
	XBOOL           do_delay;
	XDEBUG_DEFINE_FUNC(DISKPRINT_FlushMemMain)
		;

	/* Fixed prototype - unused variable */
	(void) v;

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_DISK_READY_STATE) {
			XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_ACTIVE_STATE;
		}
	}

	while (XTRUE) {

		do_delay = XTRUE;

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
		if (XDEBUG_DiskPrintEnabled)
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */
		{

			XDEBUG_last_run_time = XDEBUG_get_time_in_ms();

			if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != DISK_TYPE_BUF_MAGIC) {
				X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
				continue;
			}

			if (XDEBUG_Check_Unit_Test) {
				XDEBUG_Check_Unit_Test = XFALSE;
				XDEBUG_Perform_Unit_Test();
				continue;
			}
#ifdef XDEBUG_CONFIG_NETWORKING_MENU
			RUNTIME_CheckIPMenu();
#endif											 /* XDEBUG_CONFIG_NETWORKING_MENU */

			switch (XDEBUG_Memory_Flags[XDEBUG_STATE_POS]) {

				case XDEBUG_COPY_BUF_READY_STATE:

					if (XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] == 0u) {
						/* should never happen */
						XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "Interanl error COPY_OUT_BUFFER_POS is not set!");
						do_delay = XFALSE;										 /* In this case we ignore this request */
						break;
					}
					Current_Block_To_Write = XDEBUG_Memory_Flags[LOG_BLOCK_NUMBER] - 1u;

					XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_START_BUF_ENC_STATE;

					/* add time stamp in the start of current working buffer */
					XDEBUG_Add_Time_Stamp((XUCHAR *) XDEBUG_Memory_Flags[USED_BUFFER_POS], *Lost_Msgs);
					*Lost_Msgs = 0u;

					XDEBUG_Memory_Flags[LAST_OUT_BUFFER_POS] = XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS];
					XDEBUG_Memory_Flags[LAST_END_BUFFER_POS] = XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS];

					if (Write_To_Disk((XUCHAR *) XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], (XUCHAR *) XDEBUG_Memory_Flags[D2D_END_BUFFER_P_POS], XDEBUG_BUFFER_SIZE) == XSTATUS_OK) {
						do_delay = XFALSE;
					}
					break;

				case XDEBUG_END_BUF_ENC_STATE:

					(void) Check_Write_Buffer((char *) XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS], XDEBUG_BUFFER_SIZE);
					do_delay = XFALSE;											 /* Keep going, even if the write did fail again */
					break;

				default:
					break;
			}
		}
		/* END OF if (XDEBUG_DiskPrintEnabled) */
		if (do_delay) {
			X_NDS_OS_Time_Delay(task_pull_delay);
			continue;
		}

		XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_END_BUF_WRITE_STATE;

		XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] = 0u;

#ifdef XDEBUG_DEBUG
		XDEBUG_SERIAL_OUT2("9999 ^00000000 !MIL -XDBG >#### XDEBUG D2D block=%lu was written T=%lu\r\n", Current_Block_To_Write, XDEBUG_get_time_in_ms());
#endif
		(void) XDBG_FS_Flush(Log_File_Handle);

		XDEBUG_Memory_Flags[XDEBUG_STATE_POS] = (XULONG) XDEBUG_DISK_ACTIVE_STATE;

#if defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL) && defined(XDEBUG_CONFIG_DEBUG_ON_DEMAND_AUTOMATIC_FLUSH)
		Flush_in_Progress = XFALSE;
		XDEBUG_SERIAL_OUT("9999 ^00000000 !MIL -XDBG >**** Flush Finished\r\n");
		XDEBUG_MILESTONE_0(0u, "Flush finished");
#endif											 /* XDEBUG_CONFIG_DEBUG_ON_DEMAND_BLOCKS_WHEN_FULL */

		if (*Lost_Msgs) {
#ifdef XDEBUG_DEBUG
			XDEBUG_SERIAL_OUT2("9999 ^00000000 !WRN -XDBG >#### XDEBUG D2D lost=%lu, msgs T=%lu\r\n", *Lost_Msgs, XDEBUG_get_time_in_ms());
#endif
		}
	}
}
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

/*===========================================================================*/
void DISKPRINT_Local_Init()
{
	XDEBUG_DEFINE_FUNC(DISKPRINT_Local_Init)
		;

	End_Buffer_p = &XDEBUG_Memory_Flags[D2D_LOCAL_END_BUFFER_P_POS];
	Lost_Msgs = &XDEBUG_Memory_Flags[D2D_LOCAL_LOST_MSGS];
	*Lost_Msgs = Temp_Lost_Msgs;
	Xdebug_Msg_Tail_Len = XDEBUG_D2D_MSG_TAIL_LEN;

	if ((XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_WARM_REBOOT_STATE) || (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] == (XULONG) XDEBUG_ABNORMAL_REBOOT_STATE)) {

		/* Reset just local End_Buffer_p */
		*End_Buffer_p = ((XDEBUG_Memory_Flags[USED_BUFFER_POS] + XDEBUG_BUFFER_SIZE) - XDEBUG_MAX_MSG_LEN) - XDEBUG_MSG_OVERHEAD_LEN;
		return;
	}

	/* Reset Everything */
	XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] = DISK_TYPE_BUF_MAGIC;

	XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] = XDEBUG_BUFFER_0_ADDR;

	XDEBUG_Memory_Flags[USED_BUFFER_POS] = XDEBUG_Memory_Flags[CUR_BUFFER_P_POS];

	*End_Buffer_p = ((XDEBUG_Memory_Flags[USED_BUFFER_POS] + XDEBUG_BUFFER_SIZE) - XDEBUG_MAX_MSG_LEN) - XDEBUG_MSG_OVERHEAD_LEN;

	XDEBUG_Add_Time_Stamp((XUCHAR *) XDEBUG_Memory_Flags[USED_BUFFER_POS], *Lost_Msgs);
	*Lost_Msgs = 0u;

	XDEBUG_Memory_Flags[CUR_MSGS_IN_POS] = 0u;
	XDEBUG_Memory_Flags[CUR_BUFFER_P_POS] += XDEBUG_MSG_OVERHEAD_LEN + HEADER_TIME_STR_LEN;	/* go over the stamp */

	XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] = 0u;
	XDEBUG_Memory_Flags[LAST_OUT_BUFFER_POS] = 0u;
}

/* DELETEME */
#if !defined(XTVSER_CONFIG_MW_MI_SLAVE) && !defined(XDEBUG_STANDALONE)
extern XSTATUS  XDEVMAN_WaitForDiskIsReadyForUser(XDEVMAN_USER_HANDLE hDeviceUser, XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice, XULONG nTimeout);
#ifdef XDEBUG_CONFIG_FS_XTVFS
PUBFUNC void DISKPRINT_Disk_Reg()
{
	XSTATUS         status;
	XDEVMAN_LOGICAL_DEVICE_HANDLE LDevices[XDEVMAN_MAX_DEVICES];
	XUSHORT         num_devices;
	XUSHORT         i;
	XBOOL           found = XFALSE;
	XDEBUG_DEFINE_FUNC(Disk_Reg)
		;

	status = XDEVMAN_AddDevicesNativeUser((XCHAR *) "XDebug", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, XdebugNotifyFunc, 0u, &XdebugClientHandle);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "XDEVMAN_AddDevicesNativeUser returned an error");
		return;
	}

	status = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, LDevices, &num_devices);
	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "XDEVMAN_GetConnectedDevices returned an error");
		return;
	}

	/* Find the internal & External disk */
	for (i = 0u; i < num_devices; i++) {
		XDEVMAN_LOGICAL_DEVICE_INFO device_info;

		status = XDEVMAN_GetDeviceInfo(LDevices[i], &device_info);
		if (status != XSTATUS_OK) {
			XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "XDEVMAN_GetDeviceInfo returned an error");
			return;
		}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		if((status == X_OK) && ((device_info.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0)){
#endif
		if ((device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL)
#ifdef XDEBUG_CONFIG_USE_EXTERNAL_DISK
			 ||(device_info.deviceType == E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION)
#endif 			
		   )
		{
			XDEBUG_LOW_REPORT_2(0u, "Found a disk (offset %d) Type(%d)",i,device_info.deviceType);
			found = XTRUE;

			XdebugDeviceHandle = LDevices[i];
			(void) xsnprintf(XDEBUG_CONFIG_FS_ROOT, sizeof (device_info.deviceSpec.diskInfo.driveLetter), "%s", device_info.deviceSpec.diskInfo.driveLetter);
			break;
		}
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		}
#endif
	}

	if (found == XFALSE) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "No disk found!");
		return;
	}
#if 0																						 /* Removed in CQ404329, as per Igor. This API is for the PSC only */
	status = DEVICEMAN_SetClientPowerSave(XdebugClientHandle, E_DEVICEMAN_DEVICE_DISK1, XTRUE);

	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "DEVICEMAN_SetClientPowerSave return an error");
		return;
	}
#endif											 /* 0 */

#ifdef XDEBUG_DEBUG
	XDEBUG_MILESTONE_0(XDEBUG_LABU_MSG_FLAG, "XDEBUG Disk Register completed");
#endif

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] == DISK_TYPE_BUF_MAGIC) {
		status = XDEVMAN_SetDeviceNeed(XdebugClientHandle, XdebugDeviceHandle, XDEVMAN_DEVICE_NEED_SHARE);
		status = XDEVMAN_WaitForDeviceIsReadyForUser(XdebugClientHandle,XdebugDeviceHandle,XDEBUG_WAIT_DEVICE_TIMEOUT);
		/*(void) XDEVMAN_WaitForDiskIsReadyForUser(XdebugClientHandle, XdebugDeviceHandle, (XULONG) - 1);*/
	} else {
		status = XDEVMAN_SetDeviceNeed(XdebugClientHandle, XdebugDeviceHandle, XDEVMAN_DEVICE_NEED_NONE);
	}

	if (status != XSTATUS_OK) {
		XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG, "Couldn't set the power state!");
		return;
	}
}
#endif											 /* XDEBUG_CONFIG_FS_XTVFS */
#endif											 /* XTVSER_CONFIG_MW_MI_SLAVE */

/*===========================================================================*/
void DISKPRINT_check_sanity()
{

	if (XDEBUG_Memory_Flags[XDEBUG_BUFFER_TYPE_POS] != DISK_TYPE_BUF_MAGIC) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;																			 /* In wrong state - possibly becuase serail load was before */
	}

	if ((XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] != 0u) && (XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] != XDEBUG_BUFFER_0_ADDR) && (XDEBUG_Memory_Flags[COPY_OUT_BUFFER_POS] != XDEBUG_BUFFER_1_ADDR)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
	if ((XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] < 1u) || (XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] > MAX_DISK_FILES)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
	if ((XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] > (XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] + LOOP_EXTRA_SIZE)) || (XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER] > (XDEBUG_Memory_Flags[XDEBUG_MAX_DISK_FILES] + LOOP_EXTRA_SIZE))) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
	if (XDEBUG_Memory_Flags[XDEBUG_STATE_POS] >= (XULONG) XDEBUG_LAST_DISK_STATE) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}

	if ((XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_SERIAL) && (XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_UDP) && (XDEBUG_Memory_Flags[D2S_DEST_POS] != E_TARGET_TCP)) {
		XDEBUG_Memory_Flags[MAGIC_POS] = 0u;
		return;
	}
	return;
}

#ifdef XDEBUG_CONFIG_D2S_VIA_CORE
/*===========================================================================*/
XSTATUS XDEBUG_cleanup(void)
{
	XULONG          i;
	XTVFSSTATUS     stat;
	XTVFSFileStatus info;
	XDEBUG_DEFINE_FUNC(XDEBUG_cleanup)
		;

	XDEBUG_DiskPrintEnabled = XFALSE;

	if (XDBG_FS_INVALID_HANDLE != Log_File_Handle)
	{
		XDBG_FS_Close(Log_File_Handle);
		Log_File_Handle = XDBG_FS_INVALID_HANDLE;
	}

	for (i = 0; i < MAX_DISK_FILES + LOOP_EXTRA_SIZE; i++) {
		(void) DISKPRINT_GetFileName(LogFileName, (int) i);
		stat = XTVFS_stat(LogFileName, &info);
		if (stat == XTVFS_SUCCEED) {
			stat = XDBG_FS_Delete(LogFileName);
		}
	}
	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_NUMBER] = 0;
	XDEBUG_Memory_Flags[XDEBUG_FIRST_DISK_NUMBER] = 0;
	XDEBUG_Memory_Flags[XDEBUG_CUR_DISK_SIZE] = 0;	/* We will open new file in the D2D flush task */

	XDEBUG_DiskPrintEnabled = XTRUE;
	return (XSTATUS_OK);
}
#endif											 /* XDEBUG_CONFIG_D2S_VIA_CORE */

#endif
