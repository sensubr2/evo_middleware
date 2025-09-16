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
#define E_CRIDRES_NOT_ACTIVE			170		/*if information arrives in wrong format*/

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
PUBFUNC XSTATUS CRIDRES_Term (void);
/*!<
  \Description: terminate the Crid Resolver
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

PUBFUNC XSTATUS CRIDRES_ReleaseHandle (_in_ XCRIDRES_HANDLE);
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
  \Description: Reschedule search for a different instance of a particular event for a specific crid.
  \Parameters: 
  \crid_handle-handle to the crid storage
  \ucrid-ucrid of cancelled event
  \event-locator of canceled event
  \start time- start time of canceled event
  \func:func to be used
    \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_LocatorDelete ( _in_ XCRID_HANDLE crid_handle,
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
XSTATUS CRIDRES_SetMaxDepth ( _in_ XPUSH_CRID crid, _in_ XUSHORT max_depth );
/*!<
  \Description: This API will be used by the XTV Services to set the limits for searching the ads
  \Parameters: 
  \crid - crid for which the max search depth has to be applied
  \max_depth- The limit in minutes. For eg. An input of 10 represents searching an ad with given “crid” for next 10 minutes 
    \Returns: XSTATUS_OK if ok
                XSTATUS_ERROR other error 
\*===========================================================================*/
#endif  /* _CRIDMG_H_ */




