/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name        : IRIS-MPL
*  Task/Module Name    : IRIS-MPL-INFRA-STORAGE
*  File Name           : iris-mpl-infra-storage.c
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-INFRA-STORAGE MPL layer.
******************************************************************************/

#include "iris-mpl-storage.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV Includes */
#include "x37_ctlg.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"

/* Storage Includes */
#include "nvcfg.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#else
#include "type.h"
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

/* Additional EVOLUTION dependencies */
#include "fusionsafec.h"    /* For errno_t, EOK, memcpy_s */

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* Idendifier to find the different IRIS data to store and retrive from persistent storage*/
#define IRIS_IMPL_ARRAY_DATA_INDEX_ZERO 0
#define IRIS_IMPL_ARRAY_DATA_INDEX_ONE 1

/* brief Active segment id for logging */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_Storage_IMPL_logging_id

/*@brief IRIS MPL PS Segment Name for logs*/
#define IRIS_MPL_PS_SEGMENT_NAME                   "MPL_PS"

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_Storage_IMPL_logging_id;

/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_ps_init_ref_count = 0U;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/*@brief IRIS info structure*/
static NVRAM_DAI_INFO f_iris_mpl_ps_info = {0};
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_Init
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_Init (void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    STATUS api_stat = OK;

    /*Safe check to confirm IRIS_MPL_PS is already intialized confirm reference count is zero*/
    if(f_iris_mpl_ps_init_ref_count == 0U)
    {
        status = IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(IRIS_MPL_PS_SEGMENT_NAME,
                                                                    (uint32_t)strlen(IRIS_MPL_PS_SEGMENT_NAME),
                                                                    &g_IRIS_Storage_IMPL_logging_id);
        IRIS_CHECK_STATUS_AB(status,
                "IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(%s) FAILED, status:0X%X",
                IRIS_MPL_PS_SEGMENT_NAME, status);

        if(status == IRIS_IMPL_STATUS_OK)
        {
            f_iris_mpl_ps_init_ref_count++;
            IRIS_LOG_MIL(("Initialized ref_count[%d]",f_iris_mpl_ps_init_ref_count));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            api_stat = STORAGE_API_GetDAIInfo (&f_iris_mpl_ps_info);
            if (OK != api_stat)
            {
                IRIS_LOG_ERROR(("Failed to get IRIS info from NVRAM..!!"));
            }
            else
            {
                IRIS_LOG_MIL(("Nvram Iris Dynamic bit val %u", f_iris_mpl_ps_info.last_daily_cap_timeout_time));
            }
#else
            IRIS_LOG_ERROR(("NVRAM Storage not supported..!!"));
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
        }
    }
    else
    {
        /*Increment Init reference count to avoid multiple Init and Term from Clients*/
        f_iris_mpl_ps_init_ref_count++;
        IRIS_LOG_INFO(("Already Initialized, ref_count[%d]..!!",f_iris_mpl_ps_init_ref_count));
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_Term
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_Term (void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_Term");

    /*Verify MPL is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U),status,IRIS_IMPL_STATUS_INVALID_STATE,"PS MPL not initialized yet..!!");

    /*Terminate only if Init reference count is one*/
    if(f_iris_mpl_ps_init_ref_count == 1U)
    {
        if(IRIS_IMPL_STATUS_OK != IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(g_IRIS_Storage_IMPL_logging_id))
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment failed..!!"));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            status = IRIS_IMPL_STATUS_OK;
            f_iris_mpl_ps_init_ref_count = 0;
        }
    }
    else
    {
        /*Decrement Init reference count to avoid multiple Init and Term from Clients*/
        f_iris_mpl_ps_init_ref_count--;
        IRIS_LOG_INFO(("Term Pending ref_count[%d]",f_iris_mpl_ps_init_ref_count));
    }

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_RetrieveByteArray
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_RetrieveByteArray(IRIS_MPL_STORAGE_PROPID property_id,
                                                   uint8_t *p_byte_array,
                                                   uint32_t *p_byte_array_size)
{

    IRIS_MPL_STATUS   status          = IRIS_MPL_STATUS_OK;
    STATUS api_stat = OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_RetrieveByteArray");

    /*Verify IRIS MPL PS is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U),status,IRIS_MPL_STATUS_NOT_READY,"PS MPL not initialized yet..!!");

    /*Protect from Invalid Params*/
    IRIS_CHECK_STATUS_E_SET_AB((p_byte_array != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid Data Pointer..!!");
    IRIS_CHECK_STATUS_E_SET_AB((p_byte_array_size != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid Data size Pointer..!!");

    IRIS_LOG_MIL(("property_id=%d Input buffer Size[%d]",property_id,*p_byte_array_size));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    /* Currently we are Retrieve only PAM so all data retrived corresponds to PAM */
    if ( property_id == IRIS_IMPL_ARRAY_DATA_INDEX_ZERO )
    {
        IRIS_LOG_INFO(("Calling get stored IRIS Info.."));
        /* Use the Get Storage API to get from the cached version in storage component */
        api_stat = STORAGE_API_GetDAIInfo(&f_iris_mpl_ps_info);

        if(OK != api_stat)
        {
            status = IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Failed to get IRIS info from NVRAM..!!"));
            GOTO_EXIT_LABEL;
        }
        /*Copy the PAM data to output pointer*/
        if(EOK == memcpy_s(p_byte_array,*p_byte_array_size,f_iris_mpl_ps_info.PAM,f_iris_mpl_ps_info.PAM_length))
        {
            /*Set PAM Length*/
            *p_byte_array_size = f_iris_mpl_ps_info.PAM_length;
             IRIS_LOG_MIL(("Retrived PAM len[%u]",*p_byte_array_size));
        }
        else
        {
            IRIS_LOG_ERROR(("Failed to copy PAM data len[%u]", *p_byte_array_size));
            status = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else if (IRIS_IMPL_ARRAY_DATA_INDEX_ONE == property_id)
    {
        /* Use the Get Storage API to get from the cached version in storage component */
        api_stat = STORAGE_API_GetDAIInfo (&f_iris_mpl_ps_info);
        if (OK != api_stat)
        {
            status = IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Failed to get IRIS info from NVRAM..!!"));
            GOTO_EXIT_LABEL;
        }

        /* reusing the last_daily_cap_timeout_time value for storing IRIS enable status in NVRAM */
        if (EOK == memcpy_s (p_byte_array,*p_byte_array_size, &f_iris_mpl_ps_info.last_daily_cap_timeout_time, sizeof (uint32_t)))
        {
            *p_byte_array_size = sizeof (uint32_t);
        }
        else
        {
            IRIS_LOG_ERROR(("Failed to copy last_daily_cap_timeout_time"));
            status = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else
    {
            IRIS_LOG_ERROR(("Not supported IRIS property id [%u]",property_id));
            status = IRIS_MPL_STATUS_NOT_IMPLEMENTED;
    }

#else
    status = IRIS_MPL_STATUS_NOT_IMPLEMENTED;
    IRIS_LOG_ERROR(("NVRAM Storage not supported..!!"));
    GOTO_EXIT_LABEL;
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_PersistByteArray
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_PersistByteArray(IRIS_MPL_STORAGE_PROPID property_id,
                                                  const uint8_t* p_byte_array,
                                                  uint32_t byte_array_size)
{
   IRIS_MPL_STATUS   status          = IRIS_MPL_STATUS_OK;
    STATUS api_stat = OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_PersistByteArray");

    /*Verify IRIS MPL PS is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U),status,IRIS_IMPL_STATUS_INVALID_STATE,"PS MPL not initialized yet..!!");

    /*Check PAM data Input pointer is valid*/
    IRIS_CHECK_STATUS_E_SET_AB((p_byte_array != NULL),status,IRIS_IMPL_STATUS_INVALID_PARAM,"Invalid Data Pointer..!!");

    IRIS_LOG_MIL(("Received property_id[%d]PAM len[%u]",property_id,byte_array_size));

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    /* Currently we are storing only PAM so all data stored corresponds to PAM */
    if ( property_id == IRIS_IMPL_ARRAY_DATA_INDEX_ZERO )
    {
        /*Copy the PAM data*/
        if(EOK == memcpy_s(f_iris_mpl_ps_info.PAM,SAFE_ARRAY_SIZE(EPGE_NV_MAX_DAI_PAM_LENGTH),p_byte_array,byte_array_size))
        {
            /*Set PAM Length*/
            f_iris_mpl_ps_info.PAM_length = byte_array_size;
        }
        else
        {
            IRIS_LOG_ERROR(("Failed to copy PAM data len[%u]", byte_array_size));
            status = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else if (IRIS_IMPL_ARRAY_DATA_INDEX_ONE == property_id)
    {
        /* Copy the pam default attribute value  */
        if(EOK != memcpy_s(&f_iris_mpl_ps_info.last_daily_cap_timeout_time, sizeof (uint32_t), p_byte_array, byte_array_size))
        {
            IRIS_LOG_ERROR(("Failed to copy daily capping data len[%u]", byte_array_size));
            status = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Not supported IRIS property id [%u]",property_id));
        status = IRIS_MPL_STATUS_NOT_IMPLEMENTED;
    }

    /*Store the data*/
    if(status == IRIS_MPL_STATUS_OK)
    {
        /*Use the Put Storage API to write IRIS info in NVRAM*/
        IRIS_LOG_INFO(("Calling put stored IRIS Info.."));

        api_stat = STORAGE_API_PutDAIInfo(&f_iris_mpl_ps_info);

        if(OK != api_stat)
        {
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("Failed to Put IRIS info into NVRAM..!!"));
            GOTO_EXIT_LABEL;
        }
    }
#else
    status = IRIS_MPL_STATUS_NOT_IMPLEMENTED;
    IRIS_LOG_ERROR(("NVRAM Storage not supported..!!"));
    GOTO_EXIT_LABEL;
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue (uint32_t* p_iris_enabled_value)
{
    IRIS_MPL_STATUS   status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_INTERNAL_GetIRISEnabledValue");

    /* default value initialization */
    *p_iris_enabled_value = 0;

    /* Verify IRIS MPL PS is initialized */
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U), status, IRIS_MPL_STATUS_NOT_READY, "PS MPL not initialized yet..!!");

    *p_iris_enabled_value = f_iris_mpl_ps_info.last_daily_cap_timeout_time;

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

