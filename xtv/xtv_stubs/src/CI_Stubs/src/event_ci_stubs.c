/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "event_ci_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/

PUBFUNC XBOOL EVENT_COMMON_IMPL_IsRecording (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_)
{
    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDING:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDING:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    return ret;
}
                                                                
PUBFUNC XBOOL EVENT_COMMON_IMPL_IsRecorded  (XCATHANDLE cat_handle _in_,
										   XPROGHANDLE prog_handle _in_)
{
	XSTATUS stat = X_OK;
	XULONG event_status = 0;
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDED:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDED:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

	return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_COMMON_IMPL_InPlayingState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{
	
    XSTATUS stat = X_OK;
    XBOOL ret = XFALSE;
	
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, &ret);
	
    if (stat != X_OK) {
        ret = XFALSE;
    }
	
    return ret;
}
