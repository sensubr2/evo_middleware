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
#include "cdb_value_list.h"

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
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE        object_type,
                                      ATMLIB_MPL_CAT_VIEW_VALUE_LIST    *value_list)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistNew)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistFree(ATMLIB_MPL_CAT_VIEW_VALUE_LIST   value_list)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistFree)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetLong(ATMLIB_MPL_CAT_VIEW_VALUE_LIST    value_list,
                                          ATMLIB_MPL_CAT_PROP               prop,
                                          uint32_t                          value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetLong)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetShort(ATMLIB_MPL_CAT_VIEW_VALUE_LIST   value_list,
                                           ATMLIB_MPL_CAT_PROP              prop,
                                           uint16_t                         value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetShort)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetChar(ATMLIB_MPL_CAT_VIEW_VALUE_LIST    value_list,
                                          ATMLIB_MPL_CAT_PROP               prop,
                                          uint8_t                           value)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetChar)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetBool(ATMLIB_MPL_CAT_VIEW_VALUE_LIST    value_list,
                                          ATMLIB_MPL_CAT_PROP               prop,
                                          bool                              value)
{
    return (ATMLIB_MPL_CAT_VlistSetChar(value_list, prop, (uint8_t)value));
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAT_VlistSetOperand(ATMLIB_MPL_CAT_VIEW_VALUE_LIST value_list,
                                             ATMLIB_MPL_CAT_PROP            prop,
                                             ATMLIB_MPL_CAT_OPERAND         operand)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAT_VlistSetOperand)
    ATM_LOG_LOW_REPORT_0("Start");
    return ATMLIB_MPL_CAT_STATUS_OK;
}
