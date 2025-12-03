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
#include "iris-mpl-ext-fs.h"
#include "iris-mpl-ext-fs-impl.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-thread.h" /*For event E_IRIS_IMPL_EVENT_CLASS_DISK_READY*/
#include "iris-mpl-live.h"
#include "iris-mpl-live-impl.h"
#include "iris-impl-api.h"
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
#include "deviceman.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* Idendifier to find the different IRIS data to store and retrive from persistent storage*/
#define IRIS_IMPL_ARRAY_DATA_INDEX_ZERO 0
#define IRIS_IMPL_ARRAY_DATA_INDEX_ONE 1
#define IRIS_IMPL_ARRAY_DATA_INDEX_TWO 2

#define IRIS_IMPL_NOTIFICATION_NONE          0x00
#define IRIS_IMPL_NOTIFICATION_SDK           0x02
#define IRIS_IMPL_NOTIFICATION_SUBSTITUTION  0x04

#define IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK     (0x3FFF)
#define IRIS_IMPL_OPERATING_MODE_MASK        (0xC000)
#define IRIS_IMPL_OPERATING_MODE_SHIFT_COUNT (14)
#define IRIS_IMPL_PAM_DELETE_VALUE           (8189)
/* brief Active segment id for logging */
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_Storage_IMPL_logging_id

/*@brief IRIS MPL PS Segment Name for logs*/
#define IRIS_MPL_PS_SEGMENT_NAME                   "MPL_PS"

/*Client name for deviceman*/
#define IRIS_MPL_STORAGE_CLIENT_NAME               "IRIS_DISK"

#define IRIS_MPL_STORAGE_DEF_OP_MODE               "BROADCAST"

#ifdef IRIS_EXTERNAL_FS_SUPPORT
static E_IRIS_MPL_LIVE_ADSUBST_STATUS f_adsubst_status = E_IRIS_MPL_LIVE_ADSUBST_STATUS_UNDEF;
static bool f_wait_for_subst_stop = FALSE;
static IRIS_MPL_STORAGE_DISK_STATE f_current_disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;
static uint32_t f_complete_notification=IRIS_IMPL_NOTIFICATION_NONE;
#endif /* IRIS_EXTERNAL_FS_SUPPORT */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_Storage_IMPL_logging_id;

/*@brief reference count to avoid multiple Init and Term from Clients*/
static uint32_t f_iris_mpl_ps_init_ref_count = 0U;

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
/*@brief IRIS info structure*/
static NVRAM_DAI_INFO f_iris_mpl_ps_info = {0};

/*@brief DAI related information cached from nvram */
static bool f_nvram_data_cached = FALSE;
#endif /*FEATURE_EPGE_NVRAM_TLV_FORMAT*/

typedef struct _IRIS_MPL_STORAGE_DISK_INFO
{
    XINIT_USER_HANDLE       xtv_user_handle;
    DEVICEMAN_CLIENT_HANDLE xtv_deviceman_handle;
    XDEVMAN_PHYSICAL_DEVICE_HANDLE xtv_device_handle;
    uint16_t                command_tag;
    bool deviceman_ack;
    bool stop_ack;
} IRIS_MPL_STORAGE_DISK_INFO;

static IRIS_MPL_STORAGE_DISK_STATE_LISTENER f_storage_disk_state_listener=NULL;

#ifdef IRIS_EXTERNAL_FS_SUPPORT
static IRIS_MPL_STORAGE_DISK_INFO f_storage_disk_info;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void IRIS_MPL_STORAGE_DiskStateCallback(void * client_data,
                                             XLONG  event_data_1,
                                             XLONG  event_data_2);
static XSTATUS IRIS_MPL_STORAGE_DiskDeviceStopCallback(
                                                XULONG  device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG user_data);
static XSTATUS IRIS_MPL_STORAGE_DiskDeviceModeCallback(
                                                XINIT_MODE_BITMASK  mode,
                                                XULONG              user_data);
static IRIS_IMPL_STATUS IRIS_MPL_STORAGE_DiskRegisterClient(void);
static XSTATUS IRIS_MPL_STORAGE_AcknowledgeDiskSuspend(void);
static XSTATUS IRIS_MPL_STORAGE_AcknowledgeDiskStop(void);
static IRIS_IMPL_STATUS IRIS_MPL_IsDiskInActiveState(bool *is_disk_active);
static void IRIS_MPL_Set_and_Notify_DiskStateOnCompletion(IRIS_MPL_STORAGE_DISK_STATE disk_state,uint32_t disk_notification);
static void IRIS_MPL_STORAGE_CheckSubstStatusandNotifySuspend(IRIS_MPL_STORAGE_DISK_STATE disk_state);

/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */
void IRIS_MPL_STORAGE_DiskStateHandleComplete(IRIS_MPL_STORAGE_DISK_STATE disk_state);
#endif

static void iris_impl_storage_DiskSuspendOnCompletion(IRIS_MPL_STORAGE_DISK_STATE disk_state);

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
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            api_stat = STORAGE_API_GetDAIInfo (&f_iris_mpl_ps_info);
            if (OK != api_stat)
            {
                IRIS_LOG_ERROR(("Failed to get IRIS info from NVRAM..!!"));
            }
            else
            {
                f_nvram_data_cached = TRUE;
                IRIS_LOG_MIL(("Nvram Iris Dynamic bit val %u, Opert Mode %u",
                              (f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK),
                              ((f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_OPERATING_MODE_MASK) >> IRIS_IMPL_OPERATING_MODE_SHIFT_COUNT)));
            }
#else
            IRIS_LOG_ERROR(("NVRAM Storage not supported..!!"));
#endif /* FEATURE_EPGE_NVRAM_TLV_FORMAT */
        }
#ifdef IRIS_EXTERNAL_FS_SUPPORT
        if(!IRIS_SYSTEM_STATUS_IS_OK( status = IRIS_MPL_STORAGE_DiskRegisterClient()))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_STORAGE_DiskRegisterClient failed with 0x%08X", status));
            status = IRIS_IMPL_STATUS_FAILED;
        }
#endif
        if(status == IRIS_IMPL_STATUS_OK)
        {
            f_iris_mpl_ps_init_ref_count++;
            IRIS_LOG_MIL(("Initialized ref_count[%d]",f_iris_mpl_ps_init_ref_count));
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
#ifdef IRIS_EXTERNAL_FS_SUPPORT
    XSTATUS       xstatus;
#endif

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
#ifdef IRIS_EXTERNAL_FS_SUPPORT
        else if(X_OK != ((xstatus = XINIT_UnregisterCommandFuncs(f_storage_disk_info.xtv_user_handle))))
        {
            IRIS_LOG_ERROR(("XINIT_UnregisterCommandFuncs Failed - status = %d",xstatus));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        else if(X_OK != ((xstatus = DEVICEMAN_UnregisterClient(f_storage_disk_info.xtv_deviceman_handle))))
        {
            IRIS_LOG_ERROR(("DEVICEMAN_UnregisterClient Failed - status = %d",xstatus));
            status = IRIS_IMPL_STATUS_FAILED;
        }
#endif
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
    uint32_t prop_value = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_RetrieveByteArray");

    /*Verify IRIS MPL PS is initialized*/
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U),status,IRIS_MPL_STATUS_NOT_READY,"PS MPL not initialized yet..!!");

    /*Protect from Invalid Params*/
    IRIS_CHECK_STATUS_E_SET_AB((p_byte_array != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid Data Pointer..!!");
    IRIS_CHECK_STATUS_E_SET_AB((p_byte_array_size != NULL),status,IRIS_MPL_STATUS_INVALID_PARAM,"Invalid Data size Pointer..!!");

    if (property_id > IRIS_IMPL_ARRAY_DATA_INDEX_TWO)
    {
        IRIS_LOG_ERROR(("Not supported IRIS property id [%u]",property_id));
        status = IRIS_MPL_STATUS_NOT_IMPLEMENTED;
        GOTO_EXIT_LABEL;
    }

    IRIS_LOG_MIL(("property_id=%d Input buffer Size[%d]", property_id, *p_byte_array_size));

    if (FALSE == f_nvram_data_cached)
    {
        /* Use the Get Storage API to get from the cached version in storage component */
        api_stat = STORAGE_API_GetDAIInfo(&f_iris_mpl_ps_info);

        if(OK != api_stat)
        {
            status = IRIS_MPL_STATUS_FAILURE;
            IRIS_LOG_ERROR(("Failed to get IRIS info from NVRAM..!!"));
            GOTO_EXIT_LABEL;
        }

        f_nvram_data_cached = TRUE;
    }

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    /* Currently we are Retrieve only PAM so all data retrived corresponds to PAM */
    if (property_id == IRIS_IMPL_ARRAY_DATA_INDEX_ZERO)
    {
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
    /* reusing the last_daily_cap_timeout_time value for storing IRIS enable status in NVRAM */
    else if (IRIS_IMPL_ARRAY_DATA_INDEX_ONE == property_id)
    {
        /* default attribute - 14 bit (1 to 14 bits) */
        prop_value = (f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK);
        if (EOK == memcpy_s (p_byte_array,*p_byte_array_size, &prop_value, sizeof (uint32_t)))
        {
            *p_byte_array_size = sizeof (uint32_t);
        }
        else
        {
            IRIS_LOG_ERROR(("Failed to copy default attribute"));
            status = IRIS_MPL_STATUS_FAILURE;
        }
    }
    else if (IRIS_IMPL_ARRAY_DATA_INDEX_TWO == property_id)
    {
        /* IRIS operating mode - 2 bit (15th & 16th bit) */
        prop_value = (f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_OPERATING_MODE_MASK);
        prop_value >>= IRIS_IMPL_OPERATING_MODE_SHIFT_COUNT;
        if (EOK == memcpy_s (p_byte_array,*p_byte_array_size, &prop_value, sizeof (uint32_t)))
        {
            *p_byte_array_size = sizeof (uint32_t);
        }
        else
        {
            IRIS_LOG_ERROR(("Failed to copy IRIS operating mode"));
            status = IRIS_MPL_STATUS_FAILURE;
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
 *  Function Name : IRIS_MPL_STORAGE_PersistByteArray
 *****************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_PersistByteArray(IRIS_MPL_STORAGE_PROPID property_id,
                                                  const uint8_t* p_byte_array,
                                                  uint32_t byte_array_size)
{
    IRIS_MPL_STATUS   status          = IRIS_MPL_STATUS_OK;
    STATUS api_stat = OK;
    uint32_t prop_value = 0;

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
        /* Copy the PAM default attribute value -14 bit (1 to 14 bits) */
        if (EOK != memcpy_s (&prop_value, sizeof (uint32_t), p_byte_array, byte_array_size))
        {
            IRIS_LOG_ERROR(("Failed to copy default attribute len[%u]", byte_array_size));
            status = IRIS_MPL_STATUS_FAILURE;
        }

        /*if PAM value is set to 8189 then clear the PAM length also to 0*/
        /*Ensure old value is not 8189*/
        if(((f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK) != IRIS_IMPL_PAM_DELETE_VALUE) &&
            (prop_value == IRIS_IMPL_PAM_DELETE_VALUE))
        {
            IRIS_LOG_MIL(("Delete PAM received clearing cache"));

            /*Memset the existing PAM buffer to 0*/
            if(EOK != memset_s(f_iris_mpl_ps_info.PAM,SAFE_ARRAY_SIZE(EPGE_NV_MAX_DAI_PAM_LENGTH),0,f_iris_mpl_ps_info.PAM_length))
            {
                IRIS_LOG_ERROR(("Failed to memset PAM buffer"));
            }
            f_iris_mpl_ps_info.PAM_length = 0;
        }

        /* Reset the 14 bit(1 to 14th bit) and then update the PAM attribute value */
        f_iris_mpl_ps_info.last_daily_cap_timeout_time =  f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_OPERATING_MODE_MASK;
        f_iris_mpl_ps_info.last_daily_cap_timeout_time |=  (prop_value & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK);
    }
    else if (IRIS_IMPL_ARRAY_DATA_INDEX_TWO == property_id)
    {
        /* Copy the IRIS operating mode value - 2 bit (15th & 16th bit) */
        if (EOK != memcpy_s (&prop_value, sizeof (uint32_t), p_byte_array, byte_array_size))
        {
            IRIS_LOG_ERROR(("Failed to copy IRIS operating mode len[%u]", byte_array_size));
            status = IRIS_MPL_STATUS_FAILURE;
        }

        prop_value = ((prop_value << IRIS_IMPL_OPERATING_MODE_SHIFT_COUNT) & IRIS_IMPL_OPERATING_MODE_MASK);

        /* Reset the 2 bit(15th & 16th bit) and then update the operating mode */
        f_iris_mpl_ps_info.last_daily_cap_timeout_time =  f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK;
        f_iris_mpl_ps_info.last_daily_cap_timeout_time |=  prop_value;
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
            /* f_iris_mpl_ps_info updated before nvram device update. if nvram device update failed there will be
             * data mismacth between f_iris_mpl_ps_info & nvram device. so set f_nvram_data_cached as FALSE
             * to retrive the actual nvram data and store it in f_iris_mpl_ps_info.
             */
            f_nvram_data_cached = FALSE;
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

    /* default attribute - 14 bit (1 to 14 bits) */
    *p_iris_enabled_value = (f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_DEFAULT_ATTRIBUTE_MASK);

    IRIS_LOG_MIL(("iris_enabled_value[%u]", *p_iris_enabled_value));

EXIT_POINT:
    IRIS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_GetOperatingMode
 *****************************************************************************/
char *IRIS_MPL_STORAGE_INTERNAL_GetOperatingMode(void)
{
    uint32_t operating_Mode_val=0;
    char *operating_mode=IRIS_MPL_STORAGE_DEF_OP_MODE;
    IRIS_MPL_STATUS   status = IRIS_MPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_INTERNAL_GetOperatingMode");

    /* Verify IRIS MPL PS is initialized */
    IRIS_CHECK_STATUS_E_SET_AB((f_iris_mpl_ps_init_ref_count != 0U), status, IRIS_MPL_STATUS_NOT_READY, "PS MPL not initialized yet..!!");

    /* Operating Mode - 14th and 15th bit */
    operating_Mode_val = (f_iris_mpl_ps_info.last_daily_cap_timeout_time & IRIS_IMPL_OPERATING_MODE_MASK);
    operating_Mode_val >>= IRIS_IMPL_OPERATING_MODE_SHIFT_COUNT;

    IRIS_LOG_INFO(("OperatingMode_value[%u]", operating_Mode_val));

    if( operating_Mode_val == E_IRIS_IMPL_OPERATING_MODE_DTH)
    {
        operating_mode="BROADCAST";
    }
    else if( operating_Mode_val == E_IRIS_IMPL_OPERATING_MODE_IP)
    {
        operating_mode="IP";
    }
    else
    {
        operating_mode=IRIS_MPL_STORAGE_DEF_OP_MODE;
    }

EXIT_POINT:
    return operating_mode;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_RegisterDiskStateChangeListener
 *  Description   : This function registers Listener for Disk State change
 *
 *  Parameters    : [in] Listener to register
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_RegisterDiskStateChangeListener(IRIS_MPL_STORAGE_DISK_STATE_LISTENER iris_disk_state_listener)
{
    f_storage_disk_state_listener = iris_disk_state_listener;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_UnRegisterDiskStateChangeListener
 *  Description   : This function Unregisters Listener for Disk State change
 *
 *  Parameters    : [in] Listener to Unregister
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_UnRegisterDiskStateChangeListener(IRIS_MPL_STORAGE_DISK_STATE_LISTENER iris_disk_state_listener)
{
    if(f_storage_disk_state_listener == iris_disk_state_listener)
    {
        f_storage_disk_state_listener = NULL;
    }
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_NotifyDiskReady
 *  Description   : This function notifies registered Listener for Disk State ready
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_NotifyDiskReady(void)
{
    if(NULL != f_storage_disk_state_listener)
    {
        IRIS_LOG_MIL(("Disk is Ready Notifying Listener"));
        f_storage_disk_state_listener(E_IRIS_MPL_STORAGE_DISK_STATE_READY,false,NULL);
    }
}

/*******************************************************************************
 *
 *  Function Name : iris_impl_storage_DiskSuspendOnCompletion
 *  Description   : This function is acknowledge callback of suspend disk register
 *
 *  Returns       : None
 *
 ******************************************************************************/

static void iris_impl_storage_DiskSuspendOnCompletion(IRIS_MPL_STORAGE_DISK_STATE disk_state)
{
    if(disk_state == E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS)
    {
        IRIS_LOG_MIL(("Disk suspend Notification Acknowledge received"));
    }
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_NotifyDiskSuspend
 *  Description   : This function notifies registered Listener for Disk State ready
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_NotifyDiskSuspend(void)
{
    if(NULL != f_storage_disk_state_listener)
    {
        IRIS_LOG_MIL(("Disk is suspend Notifying Listener"));
        f_storage_disk_state_listener(E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS,true,iris_impl_storage_DiskSuspendOnCompletion);
    }
}

/******************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_INTERNAL_UpdateDiskActiveState
 *****************************************************************************/
 /*!
 *  \brief      brief Get the Get the disk state is in active status and update to iris plugin.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_MPL_STATUS_NOT_READY in case of not ready
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_STORAGE_INTERNAL_UpdateDiskActiveState (void)
{
    IRIS_IMPL_STATUS impl_status = IRIS_IMPL_STATUS_OK;

#ifdef IRIS_EXTERNAL_FS_SUPPORT
    bool is_active= false;

    if(IRIS_IMPL_STATUS_OK == IRIS_MPL_IsDiskInActiveState(&is_active))
    {
        if(is_active)
        {
            /*Disk is already active so notify via thread to the listener by not blocking the caller*/
            impl_status = IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_DISK_READY, NULL,0);
            if ( impl_status != IRIS_IMPL_STATUS_OK)
            {
                IRIS_LOG_ERROR(("Disk Ready PostEvent failed"));
            }
        }
    }
#elif IRIS_FLASH_FS_SUPPORT
    /* create iris directory to store all iris contents*/
    if(IRIS_MPL_EXT_FS_STATUS_OK == IRIS_MPL_EXT_FS_MkDir(IRIS_FS_BASE_PATH_WITH_IRIS_BASE))
    {
        IRIS_MPL_STORAGE_NotifyDiskReady();
    }
#endif /* IRIS_FLASH_FS_SUPPORT */

    IRIS_LOG_FN_EXIT(impl_status);
    return impl_status;
}

#ifdef IRIS_EXTERNAL_FS_SUPPORT
/******************************************************************************
 *!
 *  Function Name : IRIS_MPL_STORAGE_DiskStateHandleComplete
 *  \brief         Acknowledgement function for disk client to be called during
 *                 suspend/release.
 *
 *  \param[in]     disk_state      - Disk state for which acknowlegement has to be sent
 *
 *  \return        None
 *
 *****************************************************************************/
void IRIS_MPL_STORAGE_DiskStateHandleComplete(IRIS_MPL_STORAGE_DISK_STATE disk_state)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskStateHandleComplete");
    IRIS_MPL_Set_and_Notify_DiskStateOnCompletion(disk_state,IRIS_IMPL_NOTIFICATION_SDK);
}

/******************************************************************************
 *!
 *  Function Name : IRIS_MPL_STORAGE_DiskRegisterClient
 *  \brief          Registers client with deviceman and registers with xinit to get
 *                  notification about PVR mode
 *
 *  \param[in]     None
 *
 *  \return        IRIS_IMPL_STATUS_OK - on success IRIS_IMPL_STATUS_FAILED - on failure.
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_STORAGE_DiskRegisterClient(void)
{
    IRIS_IMPL_STATUS impl_status = IRIS_IMPL_STATUS_OK;
    XSTATUS          status       = X_OK;
    XINIT_COMMAND_FUNCS command_function    = {0};

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskRegisterClient");

    /*Registering the callback function to get the notification
     * like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
    command_function.entering_mode_func = IRIS_MPL_STORAGE_DiskDeviceModeCallback;

    /*Registering callback to get XTV notification for device disconnection before safe removal viz. E_XSTOP_REASON_ORDERLY_DISCONNECTION*/
    command_function.stop_device_activity_func = IRIS_MPL_STORAGE_DiskDeviceStopCallback;

    if(X_OK != ((status = XINIT_RegisterCommandFuncs((XCHAR*)IRIS_MPL_STORAGE_CLIENT_NAME, command_function, 0, &f_storage_disk_info.xtv_user_handle))))
    {
        IRIS_LOG_ERROR(("XINIT_RegisterCommandFuncs Failed - status = %d",status));
        impl_status = IRIS_IMPL_STATUS_FAILED;
    }
    else if(X_OK != ((status = DEVICEMAN_RegisterClient ((XCHAR*)IRIS_MPL_STORAGE_CLIENT_NAME,
                                            F_DEVICEMAN_CLIENT_NOTIFY_DEVICE((int)E_DEVICEMAN_DEVICE_DISK1),
                                            IRIS_MPL_STORAGE_DiskStateCallback,
                                            (void*)0, &f_storage_disk_info.xtv_deviceman_handle))))
    /*Devman register to get the HDD spin up and Spin down notification*/
    {
        IRIS_LOG_ERROR(("DEVICEMAN_RegisterClient Failed - status = %d",status));
        impl_status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        IRIS_LOG_MIL(("DEVICEMAN_RegisterClient success DeviceH:0x%x",f_storage_disk_info.xtv_deviceman_handle));
    }
    IRIS_LOG_FN_EXIT(impl_status);

    return(impl_status);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_DiskDeviceStopCallback
 *****************************************************************************/
 /*!
 *  \brief          callback to get XTV notification for device disconnection before safe removal
 *                       viz. E_XSTOP_REASON_ORDERLY_DISCONNECTION
 *
 * \param[in]       device_handle - device handle which is stopped
 * \param[in]       reason        - device stop reason
 * \param[in]       user_data     - user_data provided during registration
 *  \return         Returns the status :
 *                  XSTATUS_ASYNCHRONOUS always
 *
 *****************************************************************************/
static XSTATUS IRIS_MPL_STORAGE_DiskDeviceStopCallback(
                                                XULONG  device_handle,
                                                XINIT_STOP_DEVICE_REASON reason,
                                                XULONG user_data)
{
    XSTATUS                  status = XSTATUS_ASYNCHRONOUS;
    IRIS_MPL_STORAGE_DISK_STATE disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskDeviceStopCallback");

    /*avoid pclint*/
    user_data = user_data;

    if (reason == (XINIT_STOP_DEVICE_REASON)E_XINIT_STOP_REASON_ORDERLY_DISCONNECTION)
    {
        IRIS_LOG_MIL(("stop reason:%d",reason));
        f_storage_disk_info.xtv_device_handle = device_handle;
        f_storage_disk_info.stop_ack          = true;
        disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NOT_READY;

        /* Notify event to IRIS */
        if (f_storage_disk_state_listener!=NULL)
        {
            IRIS_LOG_MIL(("Notifying Listener State:%u",disk_state));
            f_storage_disk_state_listener(disk_state,false,NULL);
        }

    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_DiskStateCallback
 *****************************************************************************/
 /*!
 *  \brief       The deviceman calback notifying the power state and the disk suspend.
 *
 * \param[in]    client_data - data given during client registration
 *               event_data_1 - Notify type
 *               event_data_2 - Power state
 *  \return      None
 *
 *****************************************************************************/
static void IRIS_MPL_STORAGE_DiskStateCallback(void * client_data,
                                             XLONG  event_data_1,
                                             XLONG  event_data_2)
{
    XNOTIFY_PAYLOAD         payload     = {0};
    DEVICEMAN_NOTIFY        notify_type = E_DEVICEMAN_NOTIFY_UNDEF;

    IRIS_MPL_STORAGE_DISK_STATE disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskStateCallback");

    /* To remove PCLINT warning */
    client_data = client_data;

    f_complete_notification = IRIS_IMPL_NOTIFICATION_NONE;
    f_current_disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;

    notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

    IRIS_LOG_MIL(("Notify type = %d",notify_type));

    if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
    {
        /*lint -save -e704 */
        payload.result.unsigned_short_val [0] =
                (XUSHORT)DEVICEMAN_NOTIFY_POWER_STATE (event_data_1,event_data_2);
        payload.result.unsigned_short_val [1] =
                (XUSHORT)DEVICEMAN_NOTIFY_DEVICE (event_data_1, event_data_2);
        /*lint -restore */

        IRIS_LOG_MIL(("power state %d",payload.result.unsigned_short_val [0]));

        /*These events says the disk is going for a spin up or down*/
        switch (payload.result.unsigned_short_val [0])
        {
            case E_DEVICEMAN_POWER_STATE_OFF:
                disk_state              = E_IRIS_MPL_STORAGE_DISK_STATE_NOT_READY;
            break;

            case E_DEVICEMAN_POWER_STATE_ON:
               disk_state              = E_IRIS_MPL_STORAGE_DISK_STATE_READY;
            break;
#if 0
            /*Disabling for now Need to verify in 73565*/
            case E_DEVICEMAN_POWER_STATE_ABOUT_TO_TURN_OFF:
                disk_state              = E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS;
                f_storage_disk_info.deviceman_ack             = true;
            break;
#endif
            default: break;
        }
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
    {
        /*If listeners not registered then notify suspend immediately from here*/
        if(NULL == f_storage_disk_state_listener)
        {
            IRIS_MPL_STORAGE_AcknowledgeDiskSuspend();
        }
        else
        {
            /* This is given when the format is selected by user. Deviceman requests all the
             * client to stop all the disk activity. This requires acknowledgement to the devman after
             * processing the suspend request internally*/
            f_storage_disk_info.command_tag = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
            disk_state              = E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS;
            f_storage_disk_info.deviceman_ack             = true;
        }
    }
    else if (notify_type == (DEVICEMAN_NOTIFY)E_DEVICEMAN_NOTIFY_RELEASE_DISK)
    {
        /*If listeners not registered then notify stop immediately from here*/
        if(NULL == f_storage_disk_state_listener)
        {
            IRIS_MPL_STORAGE_AcknowledgeDiskStop();
        }
        else
        {
            f_storage_disk_info.command_tag = DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2);
            disk_state              = E_IRIS_MPL_STORAGE_DISK_STATE_RELEASE_ACCESS;
            f_storage_disk_info.deviceman_ack             = true;
        }
    }

    /* Notify event to IRIS */
    if (f_storage_disk_state_listener!=NULL)
    {
        IRIS_LOG_MIL(("Notifying Listener State:%u",disk_state));

        if((disk_state == E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS) ||
           (disk_state == E_IRIS_MPL_STORAGE_DISK_STATE_RELEASE_ACCESS))
        {
            IRIS_MPL_STORAGE_CheckSubstStatusandNotifySuspend(disk_state);
            f_storage_disk_state_listener(disk_state,true,IRIS_MPL_STORAGE_DiskStateHandleComplete);
        }
        else
        {
            f_storage_disk_state_listener(disk_state,false,NULL);
        }
    }
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_DiskDeviceModeCallback
 *****************************************************************************/
 /*!
 *  \brief          Callback function to get Entering Mode notification from XTV
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *
 *****************************************************************************/
static XSTATUS IRIS_MPL_STORAGE_DiskDeviceModeCallback(
                                                XINIT_MODE_BITMASK  mode,
                                                XULONG              user_data)
{
    XSTATUS                  status = XSTATUS_OK;
    IRIS_MPL_STORAGE_DISK_STATE disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskDeviceModeCallback");

    /*avoid pclint*/
    user_data = user_data;
    /*lint -save -e655 */
    if (mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR)
    /*lint -restore */
    {
        disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_READY;
        IRIS_LOG_MIL(("storage state:%d",mode));

        /* Notify event to IRIS */
        if (f_storage_disk_state_listener!=NULL)
        {
            IRIS_LOG_MIL(("Notifying Listener State:%u",disk_state));
            f_storage_disk_state_listener(disk_state,false,NULL);
        }

    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}


/*****************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_AcknowledgeDiskSuspend
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the suspend
 *                  event.
 *
 * \param[in]
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  XSTATUS_OK - Request executed successfully.
 *                  XSTATUS_ERROR - on failure
 *
 *****************************************************************************/
static XSTATUS IRIS_MPL_STORAGE_AcknowledgeDiskSuspend(void)
{
    XSTATUS         status = XSTATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_AcknowledgeDiskSuspend");

    /* Notifying to XTV about suspend */
    IRIS_LOG_MIL(("Notifying XTV for suspend."));

    status = DEVICEMAN_CommandStatusCallback(
                                f_storage_disk_info.xtv_deviceman_handle,
                                f_storage_disk_info.command_tag,
                                (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);
    f_storage_disk_info.deviceman_ack          = false;

    if(XSTATUS_OK != status )
    {
        IRIS_LOG_ERROR(("Acknowledging the suspend call failed, status %d", status));
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_STORAGE_AcknowledgeDiskStop
 *****************************************************************************/
 /*!
 *  \brief          This function calls the XTV functionn to acknowledge the Disconnect
 *                  event. (during safe removal of disk)
 *
 * \param[in]       None
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  XSTATUS_OK - Request executed successfully.
 *                  XSTATUS_ERROR - on failure
 *
 *****************************************************************************/
static XSTATUS IRIS_MPL_STORAGE_AcknowledgeDiskStop(void)
{
    XSTATUS         status = XSTATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_AcknowledgeDiskStop");

    /* Acknowledge to XTV about disk stop */
    IRIS_LOG_MIL(("Notifying XTV for stop."));

    status = DEVICEMAN_CommandStatusCallback(
                                f_storage_disk_info.xtv_deviceman_handle,
                                f_storage_disk_info.command_tag,
                                (DEVICEMAN_COMMAND_STATUS)E_COMMAND_STATUS_SUCCESS);

    XINIT_ClientStoppedDevice(f_storage_disk_info.xtv_user_handle, f_storage_disk_info.xtv_device_handle, XSTATUS_OK);
    f_storage_disk_info.xtv_device_handle = 0xff;
    f_storage_disk_info.stop_ack          = false;

    if(XSTATUS_OK != status )
    {
        IRIS_LOG_ERROR(("Acknowledging the stop call failed, status %d", status));
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_IsDiskInActiveState
 *****************************************************************************/
 /*!
 *  \brief          This function returns whether disk is in active state or not
 *
 * \param[out]      is_disk_active is TRUE if disk active else FALSE.
 *  \return         Returns the status of the request as DISK_INT_STATUS.
 *                  possible values are
 *                  XSTATUS_OK - Request executed successfully.
 *                  XSTATUS_ERROR - on failure
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_IsDiskInActiveState(bool *is_disk_active)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_IsDiskInActiveState");
    IRIS_IMPL_STATUS status=IRIS_IMPL_STATUS_FAILED;

    *is_disk_active=false;
    XSTATUS       xstatus = XSTATUS_OK;
    XINIT_MODE_BITMASK            mode;
    XUSHORT                       nConnectedDevicesNum = 0;
    XDEVMAN_LOGICAL_DEVICE_HANDLE phConnectedDevices;

    xstatus = XDEVMAN_GetConnectedDevices(
                    E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL,
                    &phConnectedDevices,
                    &nConnectedDevicesNum);

    /*TODO - Based on project specific, external disk type should be checked for status */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = XINIT_GetCurrentMode(&mode);

        /*lint -save -e655 */
        if ((mode == (XINIT_MODE_BITMASK)XINIT_MODE_FULL_PVR) && (XSTATUS_OK == xstatus))
        /*lint -restore */
        {
            *is_disk_active   = true;
            status            = IRIS_IMPL_STATUS_OK;
            IRIS_LOG_INFO(("Disk in active state"));
        }
        else
        {
            status            = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_WARN(("Disk in error state"));
        }
    }

    IRIS_LOG_FN_EXIT(status);

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_DiskRequest
 *  Description   : This function spin up/down the disk based on requested flag
 *  param[in]     : requested - if its true waits till disk power on
                    if its false just sets powerNeed to FALSE
 *  Returns       : IRIS_MPL_STATUS_OK on success IRIS_MPL_STATUS_FAILURE on failure
 *
 ******************************************************************************/
IRIS_MPL_STATUS IRIS_MPL_STORAGE_DiskRequest(bool requested)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_STORAGE_DiskRequest");
    IRIS_MPL_STATUS status=IRIS_MPL_STATUS_OK;

    XSTATUS       xstatus;
    DEVICEMAN_POWER_STATE powerState = E_DEVICEMAN_POWER_STATE_UNDEF;

    xstatus = DEVICEMAN_SetClientPowerNeed(f_storage_disk_info.xtv_deviceman_handle,E_DEVICEMAN_DEVICE_DISK1,requested );

    if(xstatus == X_OK)
    {
        if(requested == TRUE)
        {
            xstatus = DEVICEMAN_GetPowerState(E_DEVICEMAN_DEVICE_DISK1, &powerState);
            if(xstatus == X_OK)
            {
                if(E_DEVICEMAN_POWER_STATE_ON != powerState)
                {
                    xstatus = DEVICEMAN_WaitPowerState(E_DEVICEMAN_DEVICE_DISK1,E_DEVICEMAN_POWER_STATE_ON );
                    if(xstatus != X_OK)
                    {
                        status=IRIS_MPL_STATUS_FAILURE;
                    }
                }
            }
            else
            {
                status=IRIS_MPL_STATUS_FAILURE;
            }
        }
    }
    else
    {
        status = IRIS_MPL_STATUS_FAILURE;
    }
    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_SetSubstStatus
 *  Description   : This function sets substitution status
 *  param[in]     : adsubststatus - current substitution status
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_STORAGE_SetSubstStatus(E_IRIS_MPL_LIVE_ADSUBST_STATUS adsubststatus)
{
    /*if wait for subst stop is enabled and stop is received check and notify for suspend*/
    if(f_wait_for_subst_stop)
    {
        if(adsubststatus == E_IRIS_MPL_LIVE_ADSUBST_STATUS_STOPPED)
        {
            IRIS_LOG_MIL(("Substitution Stop received acknowledge for disk state:%u",f_current_disk_state));
            IRIS_MPL_Set_and_Notify_DiskStateOnCompletion(f_current_disk_state,IRIS_IMPL_NOTIFICATION_SUBSTITUTION);
            f_wait_for_subst_stop = FALSE;
        }
    }
    f_adsubst_status = adsubststatus;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_Set_and_Notify_DiskStateOnCompletion
 *  Description   : This function sets notification completion and sends acknowledgement for disk suspend/release
 *  param[in]     : disk_state - either suspend or release
                  : disk_notification - Value for completion notification of either sub or sdk
 *  Returns       : None
 *
 ******************************************************************************/
static void IRIS_MPL_Set_and_Notify_DiskStateOnCompletion(IRIS_MPL_STORAGE_DISK_STATE disk_state,uint32_t disk_notification)
{

    f_complete_notification|=disk_notification;

    if(((f_complete_notification & IRIS_IMPL_NOTIFICATION_SDK) == IRIS_IMPL_NOTIFICATION_SDK) &&
       ((f_complete_notification & IRIS_IMPL_NOTIFICATION_SUBSTITUTION) == IRIS_IMPL_NOTIFICATION_SUBSTITUTION))
    {
        if((true == f_storage_disk_info.deviceman_ack) && \
           (E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS == disk_state))
        {
            IRIS_MPL_STORAGE_AcknowledgeDiskSuspend();
        }
        else if((true == f_storage_disk_info.stop_ack) && \
                (E_IRIS_MPL_STORAGE_DISK_STATE_RELEASE_ACCESS == disk_state))
        {
            IRIS_MPL_STORAGE_AcknowledgeDiskStop();
        }
        f_complete_notification = IRIS_IMPL_NOTIFICATION_NONE;
    }
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_STORAGE_CheckSubstStatusandNotifySuspend
 *  Description   : This function cecks substitution running status and notifies to disable
 *  Returns       : None
 *
 ******************************************************************************/
static void IRIS_MPL_STORAGE_CheckSubstStatusandNotifySuspend(IRIS_MPL_STORAGE_DISK_STATE disk_state)
{

    f_wait_for_subst_stop = FALSE;
    f_current_disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;

    /*Check whether substitution started*/
    if(f_adsubst_status == E_IRIS_MPL_LIVE_ADSUBST_STATUS_STARTED)
    {
        IRIS_LOG_MIL(("Substitution is in progress wait for subst end"));
        f_wait_for_subst_stop = TRUE;
        f_current_disk_state = disk_state;
    }

    /*Notify about Disk Format to player*/
    if(IRIS_IMPL_STATUS_OK != IRIS_MPL_LIVE_DisableSubstitutionForDiskSuspend())
    {
        /*if failure then no need to wait for substitution stop*/
        f_wait_for_subst_stop = FALSE;
        f_current_disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;
        f_complete_notification |= IRIS_IMPL_NOTIFICATION_SUBSTITUTION;
    }
    else
    {
        /*if substitution is not running then set notification substitution*/
        if(!f_wait_for_subst_stop)
        {
            f_current_disk_state = E_IRIS_MPL_STORAGE_DISK_STATE_NONE;
            f_complete_notification |= IRIS_IMPL_NOTIFICATION_SUBSTITUTION;
        }
    }

}
#endif

