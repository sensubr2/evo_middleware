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

#define DEFAULT_PAM_LENGTH 256

/*****************************************************************************\
 \Static and global variables
\*****************************************************************************/
static bool IsInit = false;
uint8_t default_PAM_Data[5] = {0x02, 0x3F, 0x01, 0x2C, 0x7F};

uint8_t pam_payload[DEFAULT_PAM_LENGTH] = {0};
uint32_t pam_payload_length = 0;
uint32_t last_daily_cap_timeout_time = 0;

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  ***********************/
/*****************************************************************************/

/*===========================================================================*/

SYSTEM_STATUS ATMLIB_MPL_PS_PAM_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_PAM_Init)
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int rc;

    ATM_LOG_FN_ENTRY();
    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

    rc = memset_s(pam_payload,DEFAULT_PAM_LENGTH,0,DEFAULT_PAM_LENGTH);
    ATM_XERR_CHECK_RAISE_P(rc, EOK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    rc = memcpy_s(pam_payload, DEFAULT_PAM_LENGTH, default_PAM_Data,sizeof(default_PAM_Data));
    ATM_XERR_CHECK_RAISE_P(rc, EOK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    pam_payload_length = sizeof(default_PAM_Data);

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
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreByteArray)
    ATM_LOG_LOW_REPORT_0("start");
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int rc;

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE(array_length <= DEFAULT_PAM_LENGTH ,sys_status, ATMLIB_MPL_PS_STATUS_OUT_OF_BOUND);
    ATM_XERR_CHECK_RAISE(byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    if(array_length > 0)
    {
        rc = memcpy_s(pam_payload, DEFAULT_PAM_LENGTH, byte_array,array_length);
        ATM_XERR_CHECK_RAISE_P(rc, EOK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

        pam_payload_length = array_length;
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("size of PAM is ZERO");
    }

    ATM_EXIT_POINT
    return sys_status;

}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_StoreUint32(const char* keyname, uint32_t value)
{
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int32_t result = 0;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_StoreUint32)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

    last_daily_cap_timeout_time = value;

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetByteArray(uint8_t **byte_array, uint32_t *array_length)
{
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int rc;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetByteArray)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE(byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(*byte_array != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(array_length != NULL,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    if(pam_payload_length >0)
    {
        ATM_LOG_LOW_REPORT_1("max size of PAM (of array):[%d]", DEFAULT_PAM_LENGTH);
        ATM_LOG_LOW_REPORT_1("size of PAM array(value):[%d]", pam_payload_length);

        rc = memcpy_s((*byte_array), DEFAULT_PAM_LENGTH, pam_payload,pam_payload_length);
        ATM_XERR_CHECK_RAISE_P(rc, EOK, sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

        *array_length = pam_payload_length;
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("size of PAM is ZERO");
    }

    ATM_EXIT_POINT
    return sys_status;

}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_GetUint32(const char* keyname, uint32_t *value)
{
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;
    int32_t result = 0;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_GetUint32)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);
    ATM_XERR_CHECK_RAISE( value!=NULL ,sys_status, ATMLIB_MPL_PS_STATUS_ERROR);

    if(last_daily_cap_timeout_time == 0U)
    {
        ATM_LOG_WARNING_0("DAI info not found in NVRAM..!");
        sys_status = ATMLIB_MPL_PS_STATUS_DATA_NOT_FOUND;
    }
    else
    {
        *value = last_daily_cap_timeout_time;
        ATM_LOG_LOW_REPORT_1(" last_daily_cap_timeout_time value = %d ",*value);
    }

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PS_ClearStorage(void)
{
    SYSTEM_STATUS sys_status = ATMLIB_MPL_PS_STATUS_OK;

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PS_ClearStorage)
    ATM_LOG_FN_ENTRY();

    ATM_XERR_CHECK_RAISE_P(IsInit, true ,sys_status, ATMLIB_MPL_PS_STATUS_NOT_INIT);

    memset_s(pam_payload,DEFAULT_PAM_LENGTH,0, DEFAULT_PAM_LENGTH);
    pam_payload_length = 0;
    last_daily_cap_timeout_time = 0;

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(sys_status);
    return sys_status;
}

