/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/* system include files */
#include <string.h>
#include "systemconfig.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_profile_storage.h"
#include "atmlib_mpl_profile_message.h"


/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
//#include "dp_common.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"
#include "service_common.h"

#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

#define LAST_DAILY_CAP_TIMEOUT_TIME     "last_daily_cap_timeout_time"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
#define MAX_KEY_LENGTH                  20


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool IsInit = false;
static NVRAM_DAI_INFO dai_info = {0};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************        API functions          ***********************/
/*****************************************************************************/

/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_PS_PAM_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_PAM_Init)
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    ATM_LOG_FN_ENTRY();
    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

SYSTEM_STATUS ATMLIB_MPL_PS_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_Init)
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    ATM_LOG_FN_ENTRY();
    ATM_XERR_CHECK_RAISE_P(IsInit, false ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    IsInit = true;

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_Term)
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_LOG_FN_ENTRY();

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreByteArray(uint8_t *byte_array, uint32_t array_length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreByteArray)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE(array_length <= EPGE_NV_MAX_DAI_PAM_LENGTH ,sys_status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);
    ATM_XERR_CHECK_RAISE(byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    /* Use the Get Storage API to get from the cached version in storage component */
    status =  STORAGE_API_GetDAIInfo(&dai_info);
    ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    memcpy(dai_info.PAM, byte_array, array_length);
    dai_info.PAM_length = array_length;

    /* Use the Put Storage API to write dai info in NVRAM*/
    status = STORAGE_API_PutDAIInfo(&dai_info);
    ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreUint32(const char* keyname, uint32_t value)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int32_t result = 0;
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreUint32)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE( keyname!=NULL ,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    strcmp_s(LAST_DAILY_CAP_TIMEOUT_TIME,strlen(LAST_DAILY_CAP_TIMEOUT_TIME),keyname,&result);
    if(result == 0)
    {
        /* Use the Get Storage API to get from the cached version in storage component */
        status =  STORAGE_API_GetDAIInfo(&dai_info);
        ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

        dai_info.last_daily_cap_timeout_time = value;

        /* Use the Put Storage API to write dai info in NVRAM*/
        status = STORAGE_API_PutDAIInfo(&dai_info);
        ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    }

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetByteArray(uint8_t **byte_array, uint32_t *array_length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    errno_t rc;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetByteArray)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE(byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(*byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(array_length != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    /* Use the Get Storage API to get from the cached version in storage component */
    status =  STORAGE_API_GetDAIInfo(&dai_info);
    ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    if(dai_info.PAM_length == 0U)
    {
        ATM_LOG_WARNING_0("DAI info not found in NVRAM..!");
        sys_status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
    }
    else
    {
        ATM_LOG_LOW_REPORT_1("max size of PAM (of array):[%d]", EPGE_NV_MAX_DAI_PAM_LENGTH);
        ATM_LOG_LOW_REPORT_1("size of PAM array(value):[%d]", dai_info.PAM_length);

        /*check that the size does not exceed the size of the store array*/
        ATM_XERR_CHECK_RAISE(dai_info.PAM_length <= EPGE_NV_MAX_DAI_PAM_LENGTH, sys_status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);

        /*Assign Required values*/
        rc = memcpy_s((*byte_array), EPGE_NV_MAX_DAI_PAM_LENGTH, dai_info.PAM, dai_info.PAM_length);
        ATM_XERR_CHECK_RAISE_P(rc, EOK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

        *array_length = dai_info.PAM_length;
    }

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetUint32(const char* keyname, uint32_t *value)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int32_t result = 0;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetUint32)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE( keyname!=NULL ,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE( value!=NULL ,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    strcmp_s(LAST_DAILY_CAP_TIMEOUT_TIME,strlen(LAST_DAILY_CAP_TIMEOUT_TIME),keyname,&result);
    if(result == 0)
    {
        *value = 0;
        /* Use the Get Storage API to get from the cached version in storage component */
        status =  STORAGE_API_GetDAIInfo(&dai_info);
        ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

        if(dai_info.last_daily_cap_timeout_time == 0U)
        {
            ATM_LOG_WARNING_0("DAI info not found in NVRAM..!");
            sys_status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
        }
        else
        {
            *value = dai_info.last_daily_cap_timeout_time;
            ATM_LOG_LOW_REPORT_1(" last_daily_cap_timeout_time value = %d ",*value);
        }
    }

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_ClearStorage(void)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    uint8_t byte_array[EPGE_NV_MAX_DAI_PAM_LENGTH] = {0};

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_ClearStorage)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

    /* Use the Get Storage API to get from the cached version in storage component */
    status =  STORAGE_API_GetDAIInfo(&dai_info);
    ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    memcpy(dai_info.PAM, byte_array, EPGE_NV_MAX_DAI_PAM_LENGTH);
    dai_info.PAM_length = 0;
    dai_info.last_daily_cap_timeout_time = 0;

    /* Use the Put Storage API to write dai info in NVRAM*/
    status = STORAGE_API_PutDAIInfo(&dai_info);
    ATM_XERR_CHECK_RAISE_P(status, OK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

