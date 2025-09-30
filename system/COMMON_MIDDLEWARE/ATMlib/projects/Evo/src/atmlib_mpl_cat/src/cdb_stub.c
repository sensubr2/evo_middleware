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

#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#include "nds/xstd.h"
#include "atm_debug.h"
#include "string.h"

/* project include files */
#include "cdb_common.h" 
#include "cdb_utils.h"
#include "atmlib_mpl_cat.h"
#include "dbengine_api.h"
#include "cdb_sspec.h"
#include "cdb_view.h"
#include "cdb_value_list.h"
#include "cdb_select.h"
#include "tbl_camp.h"
#include "tbl_ads.h"
#include "tbl_cai.h"
#include "tbl_instances.h"
#include "tbl_db_ver.h"
#include "tbl_crd.h"
#include "systemconfig.h"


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
SYSTEM_STATUS ATMLIB_MPL_CAT_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Init)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_Term)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_OpenDbFile(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_OpenDbFile)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_ReOpenDbFile(bool isAdsmartPartition, bool *isDiskRequestRequired)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_ReOpenDbFile)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_CloseDbFile(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_CloseDbFile)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteDbFile(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_DeleteDbFile)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_DeleteRamDbFile(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_DeleteDbFile)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATM_STATUS_OK;
}
