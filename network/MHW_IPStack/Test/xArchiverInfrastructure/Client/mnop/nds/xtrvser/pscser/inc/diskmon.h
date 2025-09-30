/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: disk monitoring modul
			repeating timer write to disk,check disk conflict,
            and check expired programs (rental)
  ===========================================================================
  VSS file:    $Workfile: DiskMon.h $    $Revision: 15 $
  VSS last change:    $Author: Dtoubian $ 	$Date: 4/18/04 5:50p $    $Modtime: 4/18/04 11:20a $
\*****************************************************************************/

#ifndef DISK_MON_H
#define DISK_MON_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* need to change numbers */
#define FREE_DISK_MINIMUM_SIZE 500
#define DEFAULT_DISKMON_TIMER (30 * MILI_PER_SEC) /* milli seconds*/

/* message macros */
#define DISK_POWER_ON info.l[0]


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_Init(void);
/*!<
  \Description: Initialize disk monitoring
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_Term(void);
/*!<
  \Description: Terminate disk monitoring.
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_ReceiveMessage(XMSG *msg,XBOOL *b_used);
/*!<
  \Description: Dispatch messages
  \Parameters:
      \- msg :
      \- b_used :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_AddToSizeLimit(XLONG size);
/*!<
  \Description: add/sub from the disk size limit, size can be <0
		this function should be called when record start or stops with
		the size we assume equal to the limit we expect,
		i.e. if we usually want to warn user 5 minutes before record stops,
		we should add 5 minutes in KB when record starts and reduce when record
		ends. why- we want to warn user when it has at least X seconds to record.
		If for example 2 recordings	are done simulatniouslly, warning might be
		when free disk= 5 minutes but both recordings will reach the end of disk
		after 2.5 minutes.
  \Parameters:
      \- size :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_SetMonitoringTimeInterval(XDURATION newTimeOffset);
/*!<
  \Description: set time interval between monitoring
  \Parameters:
      \- timeOffset :
  \Returns: XSTATUS
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_CheckDisk (void);
/*!<
  \Description: check if there is a disk conflict and if so, send msg to psc
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_Run(void);
/*!<
  \Description: main function of disk monitoring process
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_UpdateLimit (void);
/*!<
  \Description: update limit
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_GetCurrentLimit (XULONG *limit);
/*!<
  \Description: return current disk size limit.
	Note: when recording , this size is larger then setup disk size limit
  \Parameters:
      \- limit :
  \Returns: X_OK
\*===========================================================================*/

/*============================================================================*/
PUBFUNC XBOOL DISKMON_IsDiskPowerOn(void);
/*!<
  \Description: Check whether disk power state is on.
  \Parameters:
  \Returns: XTRUE - if disk power state is "on", XFALSE - otherwise.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS DISKMON_SetDiskPower(_in_ XBOOL is_on);
/*!<
  \Description: Sets disk power according to user requests and system state.
	NOTE: Disk is turned on whenever requested, but disk is turned off only
 	 if conditions allow it (no recording is currently on, etc.)
  \Parameters:
      \- is_on : whether requesting power state to be turned off or on.
  \Returns: X_OK - if ok, error status - otherwise.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS DISKMON_SetDiskPowerSaveMode(_in_ XBOOL is_on);
/*!<
  \Description: Sets disk power save mode.
  \Parameters:
      \- is_on : whether requesting power save mode to be turned off or on.
  \Returns: X_OK - if ok, error status - otherwise.
\*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_WaitDiskPower(_in_ XBOOL is_on);
/*!<
  \Description: Wait for disk power state
  \Parameters:
      \- is_on : whether waiting for power ON or power OFF
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS DISKMON_IsRecordingAllowed (XBOOL *is_allowed);
/*!<
  \Description:
	DISKMON_IsRecordingAllowed return whether there is enough disk space
	to initiate a recording.
	Note: this number is checked when initiating the recording and is much smaller than the
	size that makes the PSC notify EPG about disk conflict.
  \Parameters:
      \- is_allowed :
  \Returns:
\*===========================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS DISKMON_SetForceDiskPower(_in_ XBOOL is_on);
/*!<
  \Description: Forces disk power according to user requests.
    NOTE: Disk is turned on or off whenever requested without any conditions
  \Parameters:
      \- is_on : whether requesting power state to be turned off or on.
  \Returns: X_OK - if ok, error status - otherwise.
\*============================================================================*/

/*============================================================================*/
PUBFUNC XSTATUS DISKMON_SetForceDiskPowerSaveMode(_in_ XBOOL is_on);
/*!<
  \Description: Forces disk power save mode.
  \Parameters:
      \- is_on : whether requesting power save mode to be turned off or on.
  \Returns: X_OK - if ok, error status - otherwise.
\*============================================================================*/

#endif /* DISK_MON_H */
