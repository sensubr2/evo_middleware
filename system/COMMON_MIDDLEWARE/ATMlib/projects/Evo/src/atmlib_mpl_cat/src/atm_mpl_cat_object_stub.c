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

/* project include files */
#include "atmlib_mpl_cat.h"
#include "cdb_common.h"
#include "cdb_utils.h"
#include "cdb_sspec.h"
#include "cdb_value_list.h"
#include "tbl_camp.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_instances.h"
#include "tbl_crd.h"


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

SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbInstanceEntries(int *num_of_instances_in_db)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CheckDbInstanceEntries)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CheckDbIntegrity(bool *is_valid)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CheckDbIntegrity)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_BeginTransaction(ATMLIB_MPL_CAT_CLIENT_ID client_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_BeginTransaction)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Commit(ATMLIB_MPL_CAT_CLIENT_ID   client_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Commit)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_RollBack(ATMLIB_MPL_CAT_CLIENT_ID client_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_RollBack)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Insert(ATMLIB_MPL_CAT_CLIENT_ID       client_id,
                                     ATMLIB_MPL_CAT_OBJECT_TYPE     object_type,
                                     ATMLIB_MPL_CAT_VIEW_VALUE_LIST value_list)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Insert)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Update(ATMLIB_MPL_CAT_CLIENT_ID           client_id,
                                     ATMLIB_MPL_CAT_OBJECT_TYPE         object_type,
                                     ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE  select_handle,
                                     ATMLIB_MPL_CAT_VIEW_VALUE_LIST     value_list)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Update)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Delete(ATMLIB_MPL_CAT_CLIENT_ID           client_id,
                                     ATMLIB_MPL_CAT_OBJECT_TYPE         object_type,
                                     ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE  select_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Delete)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS  ATMLIB_MPL_CAT_Count(ATMLIB_MPL_CAT_CLIENT_ID            client_id,
                                    ATMLIB_MPL_CAT_OBJECT_TYPE         object_type,
                                    uint32_t                           *number_of_rows)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Count)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}
