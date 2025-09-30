/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: API for DAM (Dynamic)

  ==========================================================================
  
\*****************************************************************************/


#ifndef _XPUSH_BDL_DAM_H_
#define _XPUSH_BDL_DAM_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "tv_core.h"
#include "xpush_types.h"
#include "x37_common.h"
#include "xpush_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XPUSH_DAM_EVENT_STATUS
{
    E_XPUSH_DAM_EVENT_STATUS_FIRST = 0,
    E_XPUSH_DAM_EVENT_STATUS_RECORDED,  
    E_XPUSH_DAM_EVENT_STATUS_DELETED,    
    E_XPUSH_DAM_EVENT_STATUS_DISK_CONFLICT,          
    E_XPUSH_DAM_EVENT_STATUS_LAST       
}XPUSH_DAM_EVENT_STATUS;

typedef struct _XPUSH_DAM_AD_ID
{
    XULONG id;
}XPUSH_DAM_AD_ID;

/*Check whether if a BDL booking is needed*/
typedef XBOOL (*XPUSH_DAM_IsBookingNeededNfy)( _in_ XPUSH_UCRID ucrid, _out_ XPUSH_DAM_AD_ID *ad_id , _in_ XAD_INFO* xad_info);

/*notify when booking is completed, if not completed it will not be called*/
typedef void (*XPUSH_DAM_EndOfBookingNfy)( _in_ XPROGRAM_ID program_id, _in_ XPUSH_UCRID ucrid, _in_ XPUSH_DAM_AD_ID *ad_id , _in_ XAD_INFO* xad_info);

/*Initiated when a BDL recording is completed in order to indicate whether the event is been deleted by XPUSH or not*/
typedef void (*XPUSH_DAM_StatusNfy)( _in_ XPROGRAM_ID program_id, _in_ XPUSH_DAM_EVENT_STATUS event_status);

/*Notify when an XAD signup is been removed*/
typedef void (*XPUSH_DAM_SignupRemoved)(_in_ XSIGNUP_HANDLE signup_handle);
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSH_DAM_Register  ( _in_ XPUSH_DAM_IsBookingNeededNfy is_booking_cb,	
                                      _in_ XPUSH_DAM_EndOfBookingNfy	end_of_booking_cb,
                                      _in_ XPUSH_DAM_StatusNfy			status_cb,
                                      _in_ XPUSH_DAM_SignupRemoved      removed_signup_cb);
/*!<
  \Description: register for a BDL notification callbacks
  \Parameters:
    \- is_booking_cb: callback function before booking
    \- end_of_booking_cb: callback function in the end of booking
    \- end_of_recording_cb: callback function in the end of recording
    \- removed_signup_cb: callback function when XAD signup is been removed
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/



#endif  /* _XPUSH_BDL_DAM_H_ */




