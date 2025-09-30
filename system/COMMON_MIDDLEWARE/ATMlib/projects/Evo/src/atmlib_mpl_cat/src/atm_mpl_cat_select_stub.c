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
#include "string.h"
#include "atm_debug.h"

/* project include files */
#include "cdb_select.h"
#include "atmlib_mpl_cat.h"
#include "dbengine_api.h"
#include "cdb_sspec.h"
#include "cdb_view.h"
#include "cdb_utils.h"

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
SYSTEM_STATUS ATMLIB_MPL_CAT_Select(ATMLIB_MPL_CAT_CLIENT_ID            client_id,
                                    ATMLIB_MPL_CAT_VIEW_HANDLE          view,
                                    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE   select_handle,
                                    ATMLIB_MPL_CAT_SELECT_RESULTS       *select_results)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Select)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsFree(ATMLIB_MPL_CAT_SELECT_RESULTS select_results)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsFree)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsNextRow(ATMLIB_MPL_CAT_SELECT_RESULTS  select_results)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsNextRow)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetLong(ATMLIB_MPL_CAT_SELECT_RESULTS  select_results,
                                             ATMLIB_MPL_CAT_PROP           prop,
                                             uint32_t                      *value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetLong)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetSignedLong(ATMLIB_MPL_CAT_SELECT_RESULTS select_results,
                                                   ATMLIB_MPL_CAT_PROP          prop,
                                                   int32_t                      *value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetSignedLong)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetShort(ATMLIB_MPL_CAT_SELECT_RESULTS select_results,
                                              ATMLIB_MPL_CAT_PROP           prop,
                                              uint16_t                      *value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetShort)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetChar(ATMLIB_MPL_CAT_SELECT_RESULTS  select_results,
                                             ATMLIB_MPL_CAT_PROP            prop,
                                             uint8_t                        *value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetChar)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_SResultsGetBool(ATMLIB_MPL_CAT_SELECT_RESULTS  select_results,
                                             ATMLIB_MPL_CAT_PROP            prop,
                                             bool                           *value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_SResultsGetBool)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}
