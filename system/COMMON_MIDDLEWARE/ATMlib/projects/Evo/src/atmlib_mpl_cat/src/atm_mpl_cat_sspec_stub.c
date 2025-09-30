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
#include "systemutil_thread.h"

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_sspec.h"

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
SYSTEM_STATUS ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE        select_type,
                                              ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE *select_spec)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CreateSelectSpec)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_FreeSelectSpec(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_FreeSelectSpec)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectParam(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
                                            ATMLIB_MPL_CAT_PROP               prop,
                                            ATMLIB_MPL_CAT_COMPARISON         comparison,
                                            uint32_t                          value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_AddSelectParam)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_AddSelectUserFunction(ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_spec,
                                                   ATMLIB_MPL_CAT_SELECT_USER_FUNC   select_user_func,
                                                   uint32_t                          user_data,
                                                   ATMLIB_MPL_CAT_VIEW_VALUE_LIST    value_list)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_AddSelectUserFunction)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}
