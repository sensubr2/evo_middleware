/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: appfunc.h $    $Revision: 14 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 1:56p $

\*****************************************************************************/

#ifndef _APPFUNC_H_
#define _APPFUNC_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _APPFUNC_MODULE 37

/*invalid parameters given*/
#define E_APPFUNC_INVALID_PARAMS    X_ERR_CREATE(_APPFUNC_MODULE,XSTATUS_INVALID_PARAMS,"")


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetFilterByType(XFILTER_FUNC_TYPE filter_type,
										filterFUNC *filter);
/*!<
  \Description: Get filter function by enumaration.
				Those filters are used for filtering catalogs.
  \Parameters:
      \- filter_type : Filter type.
      \- filter : Filter function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetSortByType(XSORT_FUNC_TYPE sort_type,
									  sortFUNC *sort);
/*!<
  \Description: Get sort function by enumeration.
  \Parameters:
      \- sort_type : Sort type.
      \- sort : Sort function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetFilterByConflictType(XCONFLICT_TYPE conf_type,
												conflictFilterFUNC *filter);
/*!<
  \Description: Get conflict filter function accoridng to conflict type.
				Those filters are used for internal conflict checks.
  \Parameters:
      \- conf_type : Conflict type.
      \- filter : Filter function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetSortByConflictType(XCONFLICT_TYPE conf_type,
											  sortFUNC *sort);
/*!<
  \Description: Get default sort function accoridng to conflict type.
				Those sorts are used as defaults.
  \Parameters:
      \- conf_type : Conflict type.
      \- sort : Sort function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTunerPrioritySort(prioritySortFUNC *sort);
/*!<
  \Description: Get priority sort function
  \Parameters:
      \- sort : Sort function.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeByFilter (filterFUNC filter,
										 XFILTER_FUNC_TYPE *filter_type);
/*!<
  \Description: Get enum. value from filter function.
  \Parameters:
      \- filter : Filter function.
      \- filter_type : Filter type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_GetTypeBySort(sortFUNC sort,
									  XSORT_FUNC_TYPE *sort_type);
/*!<
  \Description: Get enumeration value from sort function.
  \Parameters:
      \- sort : Sort function.
      \- sort_type : Sort type.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS APPFUNC_ComputeBitrate (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XULONG *max_bitrate,
                                        XULONG *ave_bitrate);
/*!<
  \Description: Compute Bitrate Function.
  \Parameters:
      \- cat_handle : Catalog handle
      \- prog_handle : Program handle
      \- max_bitrate : Maximum possible bitrate
      \- ave_bitrate : Expected average of program
  \Returns:
\*===========================================================================*/

#endif /* _APPFUNC_H_ */
