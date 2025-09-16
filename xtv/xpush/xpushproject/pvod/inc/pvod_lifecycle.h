/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: define the XPUSH PVOD life cycle internal API for PVOD project

  ===========================================================================*/

#ifndef _PVOD_LC_H_
#define _PVOD_LC_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

// These numbers are chosen, in order to add without overflowing
// XLONG, and fit the specific customer requirements
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define     PARTIAL_EXP_DURATION_IN_MILLI  11*TD_DAY*1000
#define		PARTIAL_EXP_MULITPLIER				9
#elif defined (XTVSER_CONFIG_PROJECT_SKYIT)
#define     PARTIAL_EXP_DURATION_IN_MILLI  15*TD_DAY*1000
#define		PARTIAL_EXP_MULITPLIER				4
#else
#define     PARTIAL_EXP_DURATION_IN_MILLI  15*TD_DAY*1000
#define		PARTIAL_EXP_MULITPLIER				3
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_Reset(_in_ XBOOL is_signup_locked);
/*!<
  \Description: Clear LC timer, scan DB from properties updates and set next LC iteration timer
  \Parameters:
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_ProcessEndOfRecording(  _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: Update visibility property upon recording complete notification from PVR panel
  \Parameters: cat_handle - the xpush catatlog view handle
               prog_handle - the recorded program handle
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XBOOL PVOD_LC_IsMsg (_in_ XMSG *msg);
/*!<
  \Description: Check if the message type is in LC range
  \Parameters: msg
    \Returns: XTRUE if yes, XFALSE if no
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_HandleMsg (_in_ XMSG *msg);
/*!<
  \Description: Handle LC message
  \Parameters: msg
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_DisconnectProgram (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: Disconnect program from signup
  \Parameters: cat_handle - the xpush catatlog view handle
               prog_handle - the recorded program handle
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_CheckValidExpiration (_in_out_ XTIME *pExp_time);
/*!<
  \Description: Check that expiration date is earlier than max expiration duration
  \Parameters: exp_time - expiration time to check
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_CheckIfVisabilityUpdates ( _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle,
												_in_ XTIME update_vis_time,
												_out_ XTIME *pVis_time);
/*!<
  \Description: 
  \Parameters: 
      \- cat_handle : 
      \- prog_handle : 
      \- update_vis_time : the new update time
      \- pVis_time : the new visability time
  \Returns: 
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVOD_LC_CheckVisibilityUpdate ( _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: Check if visibility window is in the future and update planner flags accordingly
  \Parameters: cat_handle - the xpush catatlog view handle
               prog_handle - the recorded program handle
    \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/

#endif  /* _PVOD_LC_H_ */



