/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Setup functions for XTV.

    1. Translate comments to understandable English
    2. Fill in function headers
    3. Write comments for lines with "????"

  ===========================================================================
  VSS file:    $Workfile: xsetup.h $    $Revision: 33 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:43p $    $Modtime: 7/19/04 12:55p $

\*****************************************************************************/

#ifndef _XSETUP_H_
#define _XSETUP_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XSETUP_MINIMUM_RECORDING_LIMIT (7*SEC_PER_MIN)

/* compute bitrate function */
typedef XSTATUS (*bitrateFUNC) (_in_  XCATHANDLE     cat_handle,
                                _in_  XPROGHANDLE prog_handle,
                                _out_ XULONG         *pMax,
                                _out_ XULONG         *pAverage);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS  XSETUP_Init (void);
/*!<
  \Description: Initialize module
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_Term (void);
/*!<
  \Description: Terminate module
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimitInKB (
		_out_ XULONG *pSize);
/*!<
  \Description: get disk size (kilo-bytes) to warn user
  \Parameters:
      \- pSize : Disk size
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetMinimumRecordingSizeLimit (
			_out_ XDURATION *pDuration);
/*!<
  \Description: Get the minimum disk space to allow recording
  \Parameters:
      \- pDuration: the minimum disk space to allow recording
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSize (
		_out_ XULONG *pSize);
/*!<
  \Description: Get the minimum disk space to allow starting a recording
  \Parameters:
      \- pSize : the minimum disk space to allow starting a recording
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_SetTimeZoneParam (
			_in_ XDURATION TimeZone);
/*!<
  \Description:
  \Parameters:
      \- TimeZone :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetTimeZoneParam (
			_out_ XDURATION *pTimeZone);
/*!<
  \Description:
  \Parameters:
      \- pTimeZone :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_SetMWLedMode (
			_in_ XLED_MODE mode);
/*!<
  \Description:
  \Parameters:
      \- mode :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTunerSortFunction (
			_in_ sortFUNC func);

/*!<
  \Description:
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTunerSortFunction (
			_out_ sortFUNC *pFunc);
/*!<
  \Description:
  \Parameters:
      \- pFunc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskSortFunction (
			_in_ sortFUNC func);
/*!<
  \Description:
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskSortFunction (
			_out_ sortFUNC *pFunc);
/*!<
  \Description:
  \Parameters:
      \- pFunc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTunerFilterFunction (
			_in_ conflictFilterFUNC func);
/*!<
  \Description:
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTunerFilterFunction(
			_out_ conflictFilterFUNC *pFunc);
/*!<
  \Description:
  \Parameters:
      \- pFunc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskFilterFunction (
			_in_ conflictFilterFUNC func);
/*!<
  \Description:
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskFilterFunction (
			_out_ conflictFilterFUNC *pFunc);
/*!<
  \Description:
  \Parameters:
      \- pFunc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetBitrateFunc (
			_in_ bitrateFUNC func);
/*!<
  \Description:
  \Parameters:
      \- func :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetBitrateFunc (
			_out_ bitrateFUNC *pFunc);
/*!<
  \Description:
  \Parameters:
      \- pFunc :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetCleanUpProcessAttempts (
            _in_ XULONG attempts);
/*!<
  \Description: 
  \Parameters: 
      \- attempts : the number of attempts for the CleanUpProcess 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetCleanUpProcessAttempts (
            _out_ XULONG *pAttempts);
/*!<
  \Description: 
  \Parameters: 
      \- pAttempts : the number of attempts for the CleanUpProcess 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeRecord(
			_in_ XDURATION duration );
/*!<
  \Description: Set how much time before event start should we start proceesing it
                (i.e. tune to record)
  \Parameters:
      \- duration :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeRecord (
			 _out_ XDURATION *pDuration);
/*!<
  \Description: Get how much time before event start should we start proceesing it
                (i.e. tune to record)
  \Parameters:
      \- pDuration :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetConflictResolutionTime (
			 _out_ XDURATION *pDuration);
/*!<
  \Description: The time before the actuall recording starts
  that conflict resolution is done (In MILLI).
 
  \Parameters: 
      \- pDuration : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskWarningTimeBeforeRecord (
			_in_ XDURATION duration);
/*!<
  \Description: Set how much time before event start recording should we check disk conflict
  \Parameters:
      \- duration :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskWarningTimeBeforeRecord (
			_out_ XDURATION *pDuration);
/*!<
  \Description: Get how much time before event start recording should we check disk conflict
  \Parameters:
      \- pDuration :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDefaultMaxBitrate (
			_in_ XULONG bitrate );
/*!<
  \Description: Set default maximum bitrate
  \Parameters:
      \- pBitrate : bits per second
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDefaultMaxBitrate (
			_out_ XULONG *pBitrate);
/*!<
  \Description: Get default maximum bitrate
  \Parameters:
      \- pBitrate : bits per second
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetStartAutoRecordGuardTime (
		_out_ XBOOL *pStart_auto_guard_time );
/*!<
  \Description:
  \Parameters:
      \- pAuto_guard_time :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetEndAutoRecordGuardTime (
		_out_ XBOOL *pEnd_auto_guard_time );
/*!<
  \Description:
  \Parameters:
      \- pAuto_guard_time :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetVersionID(
		_in_ XPSC_Version_ID VersionID);
/*!<
  \Description:
  \Parameters:
      \- VersionID :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetVersionID(
		_out_ XPSC_Version_ID *pVersionID);
/*!<
  \Description:
  \Parameters:
      \- pVersionID :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XSETUP_GetDefaultPriorityRange(
            _in_  XCLIENT_NOTIFY_TYPE clientType,
            _out_ XLONG        *pMinPrio,
            _out_ XLONG        *pMaxPrio);
/*!<
  \Description: Get default priority range for types of clients.
  \Parameters:
      \- clientType: Type of client.
      \- pMinPrio  : Lower value of edge.
      \- pMaxPrio  : Higher value of edge.
  \Returns:
\*===========================================================================*/

#endif

