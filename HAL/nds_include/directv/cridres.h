/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: define the CRID RESOLVER

  ===========================================================================
  VSS file:    $Workfile: CRIDRES.h $    $Revision: 2 $
  VSS last change:    $Author: Mfriedma $    $Date: 10/04/04 12:24p $    $Modtime: 9/26/04 3:17p $
  
\*****************************************************************************/


#ifndef _CRIDRES_H_
#define _CRIDRES_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xpush_types.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define E_CRIDRES_FATAL_ERROR			150		/*fatal error-crid resolver can't run at all*/
#define E_CRIDRES_LIST_IS_FULL			155		/*can't add crid -list is full*/
#define E_CRIDRES_NOT_IN_LIST			156		/*trying to delete a crid which isn't in list*/
#define E_CRIDRES_QUE_IS_FULL			157		/*if trying to use handle which is unavailable*/
#define E_CRIDRES_HANDLE_UNAVAILABLE	158		/*if trying to use handle which is unavailable*/
#define E_CRIDRES_WRONG_FORMAT			159		/*if information arrives in wrong format*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_Initlized (_out_ XULONG *client_data_handle);
/*!<
  \Description: when crid res finished initlization it tells so crid manager
  \Parameters: 
  \func:func to save
   \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Add (_in_ XPUSH_CRID crid, _in_ XCRID_HANDLE handle);
/*!<
  \Description: add new crid to store
  \Parameters: 
  \crid:crid to add
  \handle:handle to the crid 
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_Delete (_in_ XCRID_HANDLE handle);
/*!<
  \Description: delete new crid from store
  \Parameters: 
  \handle:handle to crid
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/

PUBFUNC XSTATUS CRIDRES_CB_Query (_in_ XULONG client_data_handle,_in_ XPUSH_CRID *crid, _out_  XCRID_HANDLE *handle, _out_ XBOOL *is_stored);
/*!<
  \Description: query is crid is used by crid manager
  \Parameters: 
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS CRIDRES_CB_ResultAvailable (_in_ XULONG client_data_handle,_in_ XCRIDRES_HANDLE handle);
/*!<
  \Description: give crid manager handle of info
  \Parameters: 
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS CRIDRES_GetInfo (_in_ XCRIDRES_HANDLE handle, _out_ XRESOLVE_INFO *info);
/*!<
  \Description: get info connected to handle
  \Parameters: 
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE handle);
/*!<
  \Description: release handle
  \Parameters: 
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_LocatorCancelled ( _in_ XCRID_HANDLE crid_handle,
                                           _in_ XPUSH_UCRID ucrid,
						                   _in_ XLOCATOR_EVENT * event,
                                           _in_ XTIME * startTime );
/*!<
  \Description: Reschedule search for a particular event for a specific crid.
  \Parameters: 
  \crid_handle-handle to the crid storage
  \ucrid-ucrid of cancelled event
  \event-locator of canceled event
  \start time- start time of canceled event
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

    
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CRIDRefresh ( _in_ XCRID_HANDLE crid_handle);
/*!<
  \Description: Reschedule search for all future events of a specific crid.
  \Parameters: 
  \crid_handle-handle to the crid storage
    \Returns: XSTATUS_OK if ok,
              E_CRIDRES_HANDLE_UNAVAILABLE,
              E_CRIDRES_LIST_IS_FULL
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_SetScheduleDepthThreshold(XTIME schedule_depth);
/*!<
\Description: Set the schedule depth threshold beyond which searches will
not be performed, and results not reported.
Note: 1) When the CRID Resolver is first created, it does not have
a threshold. All results will be reported. It is the 
responsibility of the Client to maintain this threshold as appropriate.
2) XTIME_NULL will be used to denote 'no threshold', meaning the 
entire schedule will be searched.
\Parameters: 
\ schedule_depth - The schedule depth threshold expressed as an absolute time value.

\Returns: XSTATUS_OK The schedule depth threshold was set successfully. 
The CRID Resolver shall not report results beyond the threshold 
specified. If possible, the CRID Resolver will not search the 
schedule beyond the threshold.
XSTATUS_ERROR The schedule depth threshold was not set successfully 
following an unspecified error. It should be assumed that the
previous threshold, if any, will persist.
XSTATUS_PARAM_ERROR	The schedule depth provided is invalid.
XSTATUS_NOT_INITIALIZED	The CRID Resolver has not been initialised. 
\*===========================================================================*/


#endif  /* _CRIDMG_H_ */




