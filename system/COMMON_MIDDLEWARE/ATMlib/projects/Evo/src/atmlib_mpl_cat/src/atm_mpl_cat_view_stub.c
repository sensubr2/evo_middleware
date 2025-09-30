/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This component is an implementation for campaign
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT)

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_view.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateEmptyViewspec (ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE *view_spec)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CreateEmptyViewspec)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeViewspec(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE   view_spec)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeViewspec)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewFilterType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE  view_spec,
                                               ATMLIB_MPL_CAT_FILTER_TYPE       filter)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SetViewFilterType)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SetViewSortType(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE    view_spec,
                                             ATMLIB_MPL_CAT_SORT_TYPE           sort )
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SetViewSortType)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_NewView(ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE    view_spec,
                                     ATMLIB_MPL_CAT_VIEW_HANDLE         *view)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_NewView)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeView(ATMLIB_MPL_CAT_VIEW_HANDLE    view)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeView)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}
