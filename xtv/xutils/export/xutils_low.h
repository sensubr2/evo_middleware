/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  \File       : xutils.h
  \Created    : March 20, 2005 11:19:18
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

#ifndef _XUTILS_LOW_H_
#define _XUTILS_LOW_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XUTIL_FATAL_ERROR_STRING_MAX_LEN 20

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/

    PUBFUNC XSTATUS XUTIL_Term(void);

/*===========================================================================*/

    PUBFUNC XSTATUS XUTIL_Init(void);


/*===========================================================================*/
PUBFUNC void XUTIL_PrintTimeStamp (XSTRING str, XBOOL is_start);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetTimeAvailable (void);
/*!<
  \Description: sets flag "time Available"
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsTimeAvailable (XBOOL *is_init);
/*!<
  \Description: checks if time available
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetTuningInfoAvailable (void);
/*!<
  \Description: set stream needs avialbale (TSL,SVL)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsTuningInfoAvailable (XBOOL *is_init);
/*!<
  \Description: checks if stream needs avialbale (TSL,SVL)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetRecordingAvailable (void);
/*!<
  \Description: set recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_IsRecordingAvailable (XBOOL *is_init);
/*!<
  \Description: check whether recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_SetFatalErrorInfo (XSTATUS stat, XSTRING str);
/*!<
  \Description: set fatal error status and string
  \Parameters:
		stat - status code of fatal error.
		str - error string describing where the fatal error occurred.
				string up to XUTIL_FATAL_ERROR_STRING_MAX_LEN characters
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetFatalErrorExtendedInfo (XSTATUS status, XSTATUS extended_status, XSTRING str);

/*!<
  \Description: set extended fatal error status and string
  \Parameters:
		stat - status code of fatal error.
		extended_status - currently used to set additional xtvfs error status in case of  disk failures.
						But can be used to set any additional error status
		str - error string describing where the fatal error occurred.
				string up to XUTIL_FATAL_ERROR_STRING_MAX_LEN characters
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_GetFatalErrorInfo (XSTATUS *pStat, XSTRING str);
/*!<
  \Description: get fatal error code and its string
  \Parameters:
		pStat - status code of fatal error.
		str - error string describing where the fatal error occurred.
				string up to XUTIL_FATAL_ERROR_STRING_MAX_LEN characters
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_GetFatalError (void);
/*!<
  \Description: Returns fatal error status.
  \Parameters:
		- void.
  \Returns: status of fatal error if exist , or X_OK
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_GetFatalExtendedError(void);
/*!<
  \Description: Returns fatal extended error status.
  \Parameters:
		- void.
  \Returns: status of fatal error if exist , or X_OK
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetInCriticalState(XBOOL is_critical);
/*!<
  \Description: Set to XTRUE, when XTV services enter to critical state 
				and every error can be considered as fatal
  \Parameters: 
      \- is_critical :	if XTRUE - XTV services enters the critical state
						if XFALSE - XTV services leaves the crirical state
  \Returns: X_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL XUTIL_IsInCriticalState(void);
/*!<
  \Description: Returns XTRUE if the XTV services in the critical state, 
				XFALSE otherwise
  \Parameters: 
      \-  : 
  \Returns: critical state 
\*===========================================================================*/
	
/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_SetInitStep(XLONG init_step);
/*!<
 \Description: Sets the initialization process step
 \Parameters: 
	 \- init_step : the initialization step
\Returns: X_OK if everything is OK, X_ERROR in another case
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,  _in_ XSYSTEM_MODE_ACTION action, 
									_in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
/*!<
  \Description: Start specific mode in utils
  \Parameters:
      \- mode : The required mode to start
      \- action : The required action
      \- cb : A callback function to call at completetion, in case this EnterMode function is asynchronous.
      \- tag : Should be sent as a parameter to the above cb. For the caller-use.
\Returns: X_OK if everything is OK, X_ERROR in another case
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);
/*!<
  \Description: Stop activity on a specific device
  \Parameters:
      \- hDevice : The stopped device
      \- reason : The reason for stopping the device
      \- cb_func : A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
      \- compTag : Should be sent as a parameter to the above cb. For the caller-use.
\Returns: X_OK if everything is OK, X_ERROR in another case
\*===========================================================================*/

#endif /* _XUTILS_H_ */
/* EOF */

