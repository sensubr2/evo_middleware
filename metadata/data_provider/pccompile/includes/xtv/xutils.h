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

#ifndef _XUTILS_H_
#define _XUTILS_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

#include "xutils_low.h"
#include "x37_ctlg.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XUTIL_FATAL_ERROR_STRING_MAX_LEN 20

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_HIGH_Init(void);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SetAnimationLed(XBOOL value);
/*!<
  \Description: To set the Play and Record leds and the spin led Forward Reverse
                (Format Like Mode)
  \Parameters: XBOOL value: ON/OFF
  \Returns:
\*===========================================================================*/
/*===========================================================================*/

 PUBFUNC XSTATUS XUTIL_HIGH_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, 
                                        _in_ XSYSTEM_MODE_ACTION action, 
                                        _in_ XINIT_CHANGE_MODE_CALLBACK cb, 
                                        _in_ XULONG tag);
/*!<
  \Description: Receive Messages for XUTILS modules
  \Parameters:
		mode - The mode the XUTIL wants to enter
		action - The action to be done depending on the mode
		
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured

\*===========================================================================*/
 /*==========================================================================*/
   PUBFUNC XSTATUS XUTIL_HIGH_StopDeviceActivity( _in_ XDEVMAN_LOGICAL_DEVICE_HANDLE   hDevice,
                                                    _in_    XSTOP_DEVICE_REASON             reason,
                                                    _in_    XINIT_STOP_DEVICE_CALLBACK      cb_func,
                                                    _in_    XULONG                          compTag);
/*!<
  \Description:currently, do nothing. The closure is done in EnterMode function, 
      when moving from PVR mode to LIVE mode. 
  
  \Parameters:
		
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
*/
/*===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_ReceiveMessage (XMSG *pMsg,XBOOL *pB_used);
/*!<
  \Description: Receive Messages for XUTILS modules
  \Parameters:
		pMsg - The message to pass to XTV Services
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_SendMessage (XMSG *pMsg);
/*!<
  \Description: Send  XUTILS modules internal messages
  \Parameters:
		pMsg - The message to send to XUTIL
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
/** @brief Displays catalog and disk statistics
  * @param[in] cat_handle catalog handle - passed for catalog display
  * @param[in] is_full - passed for catalog display
  * @returns XSTATUS
*/
PUBFUNC XSTATUS XUTIL_Display (XCATHANDLE cat_handle,
										 XBOOL is_full);
/*===========================================================================*/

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
/** @brief Partially terminates the XTV modules. Called before format external
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

  @note	MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
*/
PUBFUNC XSTATUS XUTIL_XTV_PartTerm(void);
PUBFUNC XSTATUS XUTIL_HIGH_Term(void);

/*==========================================================================*/

#endif /* _XUTILS_H_ */
/* EOF */
