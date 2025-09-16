/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "xdebug_ng.h"
#include "rcm.h"
#include "xinit_int.h"
#include "pscser_common.h"
#include "xsems.h"
#include "const.h"
#include "series.h"
#include "expiry.h"
#include "x37_init.h"
#include "xpvr_test_mw_simulation.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XBOOL STB_in_Live_Mode;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_DeleteExpired(XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
                                    XBOOL *was_deleted){
	return 0;
}
/*!<
  \Description: Delete an expired program.
  \Parameters: 
		 In:                                                               
		   cat_handle           Catalog handle.                            
		   prog_handle          Expired program handle.                    
		 Out:                                                              
		   was_deleted          TRUE if program was actually deleted.      
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS TRACK_Delete (
					_in_ XULONG ser_id ,/*track id */
					_in_ XPROGRAM_ID prog_id /*program id*/
					){
	return 0;
}

/*!<
  \Description: Deletes a tracking series from series DB so it won't be reolved later.Client:EPG
  \Parameters: 
      \- ser_id : series identifier
      \- prog_id : program identifeir in psc of program with which series is added
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC const XCDATA* XCDATA_MakeConst (_in_ XCDATA* pXcdata_param){
	return pXcdata_param;
}
/*!<
  \Description: 
  \Parameters: 
      \- xcdata_param : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves XTV system state.
    @param[out] pState XTV system state.
    @return XSTATUS_OK if everything is OK.
*/
PUBFUNC XSTATUS XINIT_GetState(_out_ XINIT_STATE *pState /* \XRPC OUT */   )
{
	if(STB_in_Live_Mode == XTRUE)
		*pState = E_XINIT_STATE_LIVE_MODE;
	else
	*pState = E_XINIT_STATE_PVR_MODE;
	
	printf(" Inside XINIT_GetState \n");
	return 0;
}


/*===========================================================================*/
PKGFUNC XSTATUS XSEMS_Delete (
            _in_ XCATHANDLE     cat_handle ,
            _in_ XPROGHANDLE prog_handle ){
	return 0;
}
/*!<
  \Description: Delete Event from SEMS
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XTV_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData){
	XDEBUG_DEFINE_FUNC(XTV_Notify)
	XSTATUS ret;
    ret = PVR_TESTS_XTV_Notify(event,pEventData);
	return ret;
}


/*!<
  \Description: Notify the module about an event - this module is responsible
				for passing the event to other modules.
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS XTV_SendMessage (XMSG *msg)
{	
	if (msg->msg_class != PVR_TESTS_MSG_CLASS){
		XTVServicesMWSendMsg((XMSG *) msg);	
	}
	return 0;
}

/*===========================================================================*/
PUBFUNC XSTATUS XTV_ReceiveMessage (XMSG *msg, XBOOL *b_used){
    XDEBUG_DEFINE_FUNC(XTV_ReceiveMessage)
	XSTATUS ret;
	ret =	PVR_TESTS_XTV_ReceiveMessage(msg,b_used);
	return ret;
}

/*==========================================================================*/
PUBFUNC XSTATUS XINIT_GetPVRLogicalDeviceHandle(XDEVMAN_LOGICAL_DEVICE_HANDLE *pXinitLogicalDeviceHandle){
*pXinitLogicalDeviceHandle = 777;
	return 0;
}


