/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: psc types functions
			mostly:convert to string,psc disk size & faytal error

  ===========================================================================
  VSS file:    $Workfile: PSCTYPE.h $    $Revision: 24 $
  VSS last change:    $Author: Sarmon $    $Date: 7/05/04 6:21p $    $Modtime: 7/05/04 6:02p $

\*****************************************************************************/

#ifndef PSCTYPE_H
#define PSCTYPE_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PSCTYPE_MAX_LOCATOR_STRING_LEN 40

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XpropToString	(const XUCHAR prop_num, XSTRING str);
/*!<
  \Description: convert property to string (should be public)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XmsgToString (const XMSG *msg, XSTRING str);
/*!<
  \Description: convert message type to string-
				note: str must be bigger then 35
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XeventStatusToString (const XEVENT_STATUS event_stat,
											  XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XrecordReasonToString (const XRECORD_REASON reason,
											   XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSCTYPE_ConfTypeToString (const XCONFLICT_TYPE conf _in_,
										  XSTRING str _out_);  /* MULTI CLIENT */
/*!<
  \Description: Translates conflict type to output string.
  \Parameters:
		In:
			conf:	Type of conflict.
		Out:
			str:	String of conflict type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSCTYPE_XlocatorToString (const XLOCATOR *xlocator _in_,
										  XSTRING str _out_);
/*!<
  \Description: generate debug string representing event reference.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XtimeToString (XTIME time, XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XtimeToDateString (XTIME time, XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XtimeToTimeString (XTIME time, XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PSC_TimeStamp (XSTRING str, XBOOL is_start);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_SetFatalErrorInfo (XSTATUS stat, XSTRING str);
/*!<
  \Description: set fatal error status and string
				string up to 20 characters
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_GetFatalErrorInfo (XSTATUS *stat, XSTRING str);
/*!<
  \Description: get fatal error and its string
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_GetFatalError (void);
/*!<
  \Description:
  \Parameters:
  \Returns: status of fatal error if exist , or X_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskCleanUpProcess(XCATHANDLE cat_handle);
/*!<
  \Description: Start the DiskCleanUpProcess with stopping all Xconn
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_GetProgramSizeInSeconds (XCATHANDLE cat_handle,
        XPROGHANDLE prog_handle,
        XDURATION *duration);
/*!<
  \Description: program size in seconds (using bitrate)
  \Parameters:
		Out:
			duration: program size in seconds
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_GetProgramSizeInKB (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XULONG *size);
/*!<
  \Description: size of program in kilobytes
  \Parameters:
		Out:
			size: program size in kilobytes
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_SetTimeAvailable (void);
/*!<
  \Description: sets flag "time Available"
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_IsTimeAvailable (XBOOL *is_init);
/*!<
  \Description: checks if time available
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_SetTuningInfoAvailable (void);
/*!<
  \Description: set stream needs avialbale (TSL,SVL)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_IsTuningInfoAvailable (XBOOL *is_init);
/*!<
  \Description: checks if stream needs avialbale (TSL,SVL)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_SetRecordingAvailable (void);
/*!<
  \Description: set recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_IsRecordingAvailable (XBOOL *is_init);
/*!<
  \Description: check whether recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PSC_PrintDiskContent(void);
/*!<
  \Description: Printf disk content
  \Parameters:
  \Returns:
\*===========================================================================*/

#endif

