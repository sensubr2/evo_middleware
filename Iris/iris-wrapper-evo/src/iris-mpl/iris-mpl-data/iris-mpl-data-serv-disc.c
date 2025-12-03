/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-DATA
*  File Name           : iris-mpl-data-serv-disc.c
*  Author              :
*  Originated          :
*
*  Description         : Implementation of IRIS-DATA layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */

/* External dependencies */
#include <string.h>         /* For strcmp() */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <semaphore.h>
/* External dependencies */
#include "type.h"
#include <sys/time.h>       /* For 'struct timezone' and 'struct timeval' in ucos.h */
#include "xtvtypes.h"

#include "ucos.h"               /* For OSSem* */

#include "systemconfig.h"   /* For SYSTEMCONFIG_* */
#include "fusionsafec.h"        /* For errno_t, EOK, memset_s */

#include "apitype.h"

#include "iris-mpl-infra-probe-impl.h"
#include "iris-mpl-data-serv-disc.h"
#include "iris-impl-common.h"
#include "iris-mpl-common-types.h"
#include "iris-mpl-data-service.h"
#include "iris-mpl-data-impl.h"

#include "system_common.h"   /* For SYSTEMCONFIG_* */
#include "iris-impl-util-thread.h"

/* internal dependencies*/
#include "iris-impl-util-mem.h"
#include "iris-mpl-data-enqutils.h"
#include "iris-mpl-data-serv-api.h"

/*cmcf include */
#include "memman_api.h"
#include "apidbm.h"
#include "apisienq.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
/** @brief Defines the name for iris impl config file*/
#define IRIS_MPL_CONFIG_FILENAME       "iris_impl.cfg"

/** @brief Defines the name DAI service section in config file */
#define IRIS_MPL_DATA_SERVICE_SECTION  "IRIS_DAI_SERVICE"

#define IRIS_MPL_POOL_DATA              "IRIS_MPL_POOL_DATA"
#define IRIS_MPL_POOL_SIZE              "IRIS_MPL_POOL_SIZE"
#define IRIS_MPL_POOL_CHUNK_SIZE        "IRIS_MPL_POOL_CHUNK_SIZE"

#define MAX_SECTION_SIZE 1024

#define MAX_NIT_SECTIONS 2

#define IRIS_MPL_MEM_MEMORY_POOL_SIZE    (MAX_SECTION_SIZE * MAX_NIT_SECTIONS)

#define DEFAULT_SIZE_TRANSPONDER_LIST  32
#define DEFAULT_SIZE_SERVICE_LIST 30
#define IRIS_DEFAULT_KWORD_LENGTH 100
#define TABLE_ID_AND_SECTION_LENGTH_BYTES     (3)

#define MAX_SERVICE_IDS                    (30)

#define TABLE_ID_AND_SECTION_LENGTH_BYTES     (3)

#define SCD_EXTENSION_DESCRIPTOR              (0xD1)
#define LINKAGE_DESCRIPTOR_TAG                (0x4A)
#define TENANTID_LINKAGE_TYPE                 (0xAA)
#define IRIS_NETWORK_DESC_LOOP_LENGTH_BITS    (68) /*Network descriptors length is from 9th byte half*/
#define IRIS_NETWORK_DESC_START_BYTE           10
#define IRIS_MILLI_IN_SECONDS                 (1000)

#undef IRIS_IMPL_LOG_ACTIVE_SEGID
#define IRIS_IMPL_LOG_ACTIVE_SEGID  g_IRIS_IMPL_logging_id

typedef uintptr_t IRIS_MPL_DATA_CONFIG_HANDLE;

IRIS_IMPL_MEM_POOLHANDLE      f_si_poolHandle;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */

typedef struct
{
    uint8_t tag;
    uint8_t length;
    uint16_t end_of_descriptor;
} IRIS_MPL_DESCRIPTOR_HEAD;

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
typedef enum IRIS_MPL_TENANT_TYPES_
{
    IRIS_MPL_TENANT_TYPE_DEVELOPEMENT,
    IRIS_MPL_TENANT_TYPE_INTEGRATION,
    IRIS_MPL_TENANT_TYPE_PRODUCTION,
    IRIS_MPL_TENANT_TYPE_LAST
}IRIS_MPL_TENANT_TYPE;

typedef struct IRIS_MPL_TENANT_INFO_
{
    char tenant_id[IRIS_IMPL_MAX_TENANT_NAME_LEN];
    char tenant_end_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
}IRIS_MPL_TENANT_INFO;

static IRIS_MPL_TENANT_INFO f_tenant_info[IRIS_MPL_TENANT_TYPE_LAST];
static bool f_is_default_tenant_enabled;
static char f_user_agent_id[IRIS_IMPL_MAX_USER_AGENT_ID_LEN];
static TIMER_HANDLE f_nit_wait_timer_handle=TIMER_HANDLE_INVALID;
static uint32_t f_nit_wait_time=IRIS_IMPL_DEFAULT_NIT_WAIT_TIME;
#ifdef IRIS_SDK_TENANT_SIMULATOR
char f_simulator_tenant_id[IRIS_IMPL_MAX_TENANT_NAME_LEN];
char f_simulator_end_url[IRIS_IMPL_MAX_ENDPOINT_URL_LEN];
#endif
#endif

OS_EVENT* f_acquire_sem;
OS_EVENT* f_shadow_sem;
OS_EVENT* f_callback_sem;

/* Variables to maintain the count of version updates of NIT*/
static uint32_t f_nit_update_count = 0;
static IRIS_MPL_LISTENER f_nit_listener_callback = NULL;
static IRIS_MPL_NIT_UPDATE_LISTENER f_iris_mpl_nit_listener = NULL;
/* buffer to hold all the NIT sections */
static uint8_t      *f_nit_data_buffer = NULL;
static uint16_t     f_num_of_nit_sections = 0;

/* count of SCD services */
static uint16_t     f_scd_service_ids_count = 0;

/* List of SCD services */
static uint16_t     *f_scd_service_ids_list = NULL;

/* service ids count in f_service_ref_list */
static uint16_t     f_service_ref_list_count = 0;

/* shadow copy of f_service_ref_list_count */
static uint16_t     f_shadow_service_ref_list_count = 0;

/* List of services stored after parsing NIT */
static IRIS_MPL_SERVICE_REF      f_service_ref_list[MAX_SERVICE_IDS] = {{0}};

/* shadow copy of  f_service_ref_list */
static IRIS_MPL_SERVICE_REF      *f_shadow_service_ref_list = NULL;

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
static IRIS_TENANT_LISTENER f_tenantid_listener_callback = NULL;
static char f_tenant_id[IRIS_IMPL_MAX_TENANT_NAME_LEN];
static char f_NIT_shadow_tenant_id[IRIS_IMPL_MAX_TENANT_NAME_LEN];
/*Update tenant id is retrived from NIT(True) or using default(false)*/
static bool f_isTenantFromNIT = false;
static bool f_is_endpoint_url_available=TRUE;
static char f_default_endpointURL[]="https://client-discovery-apb.iris.synamedia.com/<tenantId>/discovery.json";

#endif
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static IRIS_IMPL_STATUS IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool(void) ;

static IRIS_IMPL_STATUS  IRIS_MPL_DATA_UnRegister_NIT_Updates(void);
IRIS_IMPL_STATUS IRIS_MPL_DATA_CopySections(IRIS_MPL_TABLE_TYPE table_type);
void IRIS_MPL_DATA_UpdateCallback(USHORT table_type,XCONNECTION_HANDLE xconnection);

/*Callback will be triggred on receiving data on rule/splice pid*/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_Get_Api_Params(IRIS_MPL_TABLE_TYPE table_type,
                                                 void * session_handle,
                                                 TABLE_TYPE* si_table,
                                                 XCONNECTION_HANDLE* xcon,
                                                 USHORT* service_id);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification(IRIS_MPL_DATA_DISC_TABLE_REGISTRATION si_table_reg);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification(IRIS_MPL_TABLE_TYPE table_type);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_ParseNITDescriptor(void);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_StoreSCDDescriptor(void);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_NITAcquireSections(   _in_ IRIS_MPL_TABLE_TYPE table_type,
                                                        _in_ void* session_handle,
                                                        _out_ uint16_t *num_sections,
                                                        _out_ uint8_t **section_data);
static IRIS_IMPL_STATUS IRIS_MPL_DATA_NITReleaseSections( uint8_t* section_data);

static void IRIS_MPL_DATA_NIT_NQ_ExtractSectionLength(uint8_t *section,
                                           uint16_t *section_length);

static void IRIS_MPL_DATA_NIT_NQ_ExtractSCDServiceReferences(uint8_t *section,
                                                  IRIS_MPL_SERVICE_REF  (*service_ref_list)[],
                                                  uint16_t *service_ref_list_count);

static void IRIS_MPL_DATA_NIT_NQ_ExtractDescriptorHeader(uint8_t *section,
                                              uint16_t *bits_processed,
                                              IRIS_MPL_DESCRIPTOR_HEAD *desc);

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
static void IRIS_MPL_DATA_NIT_NQ_ExtractTenantID(uint8_t *section,char *p_tenant_id);
static char * IRIS_MPL_DATA_GetTenantTypeString(IRIS_MPL_TENANT_TYPE tenant_type);
static char * IRIS_MPL_DATA_GetPrefixKwordFromTenantType(IRIS_MPL_TENANT_TYPE tenant_type);
static void IRIS_MPL_ParseAndDetectTenantIdChange(void);
static IRIS_MPL_TENANT_TYPE IRIS_MPL_GetTenantTypeForNIT_TenantId(char *p_tenant_id);
static void IRIS_MPL_Set_NIT_WaitTimer(void);
static void IRIS_MPL_Cancel_NIT_WaitTimer(void);
static void IRIS_MPL_NIT_Wait_Timer_CB(TIMER_HANDLE timer_handle,
                                       void *p_user_data);
#endif
/* ========================================================================= */
/*                         IRIS-DATA API FUNCTIONS                        */
/* ========================================================================= */
/* Internal interfaces being implemented by this file */

/*============================================================================*/

/******************************************************************************
 *  Function Name : IRIS_MPL_SCDDiscovery_Init
 *****************************************************************************/
 /*!
 *  \brief
 *****************************************************************************/

IRIS_IMPL_STATUS IRIS_MPL_DATA_SCDDiscovery_Init(void)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_SCDDiscovery_Init");

    if(!IRIS_SYSTEM_STATUS_IS_OK( status = IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool()))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool failed with 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }

    f_acquire_sem   = OSSemCreate(1);
    f_shadow_sem    = OSSemCreate(1);
    f_callback_sem  = OSSemCreate(1);

    if (!IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_Register_NIT_Updates()))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_Register_NIT_Updates() FAILED"));
        status = IRIS_IMPL_STATUS_FAILED;
    }

    IRIS_LOG_FN_EXIT(status);

    return (status);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_AllocateMemory
 ****************************************************************************/
 /*!
 *  \brief          To allocate memory
 *
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_AllocateMemory(uint32_t size, void **ptr)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_AllocateMemory");

    if(NULL != ptr)
    {
        status = IRIS_IMPL_UTIL_MEM_AllocateStaticP(f_si_poolHandle,size,ptr);
    }
    else
    {
        IRIS_LOG_ERROR(("invalid ptr%u", status ));
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_FreeMemory
 ****************************************************************************/
 /*!
 *  \brief          To free the allocated memory
 *
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_FreeMemory (void *ptr)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_FreeMemory");

    if(NULL != ptr)
    {
        status = IRIS_IMPL_UTIL_MEM_FreeStaticP(f_si_poolHandle,ptr);
    }
    else
    {
        IRIS_LOG_ERROR(("invalid ptr%u", status ));
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool
 ****************************************************************************/
 /*!
 *  \brief          Reads the config file and creates memory pool
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel Prepare is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool(void)
{
    IRIS_IMPL_STATUS        status = IRIS_IMPL_STATUS_OK;
    SYSTEMCONFIG_HANDLE     file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t                initial_size = 0U;
    uint32_t                chunk_size = 0U;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
    uint32_t tenant_str_buf_len = IRIS_IMPL_MAX_TENANT_NAME_LEN;
    uint32_t endpoint_str_buf_len = IRIS_IMPL_MAX_ENDPOINT_URL_LEN;
    uint32_t useragent_str_buf_len = IRIS_IMPL_MAX_USER_AGENT_ID_LEN;
    IRIS_MPL_TENANT_TYPE tenant_type;
    char keyword_buff[IRIS_DEFAULT_KWORD_LENGTH];
#endif

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_ReadConfigAndCreateMemoryPool");

    /* Open config file */
    if(!SYSTEM_STATUS_IS_OK(status = SYSTEMCONFIG_OpenFile(IRIS_MPL_CONFIG_FILENAME, &file_handle)))
    {
        IRIS_LOG_FATAL(("SYSTEMCONFIG_OpenFile() failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                              IRIS_MPL_POOL_DATA,
                                                              IRIS_MPL_POOL_SIZE,
                                                              &initial_size)))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                              IRIS_MPL_POOL_DATA,
                                                              IRIS_MPL_POOL_CHUNK_SIZE,
                                                              &chunk_size)))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK(status = IRIS_IMPL_UTIL_MEM_CreatePool(&f_si_poolHandle,((initial_size + chunk_size)+ IRIS_MPL_MEM_MEMORY_POOL_SIZE))))
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_CreatePool failed %u", status ));
    }
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
    else if(!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(file_handle,
                                                              "IP",
                                                              "NIT_WAIT_TIMEOUT",
                                                              &f_nit_wait_time)))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetBooleanValue(
                                                                        file_handle,
                                                                        "IP",
                                                                        "USE_DEFAULT_TENANTID",
                                                                        &f_is_default_tenant_enabled))))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(USE_DEFAULT_TENANTID) failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetStringValue(
                                                                        file_handle,
                                                                        "IP",
                                                                        "USERAGENTID",
                                                                        &useragent_str_buf_len,
                                                                        f_user_agent_id))))
    {
        IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(USERAGENTID) failed 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        for(tenant_type=IRIS_MPL_TENANT_TYPE_DEVELOPEMENT;tenant_type<IRIS_MPL_TENANT_TYPE_LAST;++tenant_type)
        {
            tenant_str_buf_len = IRIS_IMPL_MAX_TENANT_NAME_LEN;
            endpoint_str_buf_len = IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

            sprintf(keyword_buff,"%s_%s",IRIS_MPL_DATA_GetPrefixKwordFromTenantType(tenant_type),"TENANTID");

            if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetStringValue(file_handle,
                                                           IRIS_MPL_DATA_GetTenantTypeString(tenant_type),
                                                           keyword_buff,
                                                           &tenant_str_buf_len,
                                                           f_tenant_info[tenant_type].tenant_id))))
            {
                IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(%s) from Section %s "
                                 "FAILED, status 0x%08X","TENANTID"
                                 ,IRIS_MPL_DATA_GetTenantTypeString(tenant_type)
                                 , status));
                status = IRIS_IMPL_STATUS_FAILED;
                break;
            }

            sprintf(keyword_buff,"%s_%s",IRIS_MPL_DATA_GetPrefixKwordFromTenantType(tenant_type),"ENDPOINT_URL");

            if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetStringValue(file_handle,
                                               IRIS_MPL_DATA_GetTenantTypeString(tenant_type),
                                               keyword_buff,
                                               &endpoint_str_buf_len,
                                               f_tenant_info[tenant_type].tenant_end_url))))
            {
                IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(%s) from Section %s "
                                 "FAILED, status 0x%08X","ENDPOINT_URL"
                                 ,IRIS_MPL_DATA_GetTenantTypeString(tenant_type)
                                 , status));
                status = IRIS_IMPL_STATUS_FAILED;
                f_is_endpoint_url_available = FALSE;
                break;
            }
            IRIS_LOG_MIL((" %s[TENANTID:%s ENDPOINT_URL:%s]",IRIS_MPL_DATA_GetTenantTypeString(tenant_type),
            f_tenant_info[tenant_type].tenant_id,f_tenant_info[tenant_type].tenant_end_url));
        }

#ifdef IRIS_SDK_TENANT_SIMULATOR

        tenant_str_buf_len = IRIS_IMPL_MAX_TENANT_NAME_LEN;

        if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetStringValue(file_handle,
                                                       "SIMULATION_TENANT",
                                                       "SIM_TENANTID",
                                                       &tenant_str_buf_len,
                                                       f_simulator_tenant_id))))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(%s) from Section %s "
                             "FAILED, status 0x%08X","SIM_TENANTID"
                             ,"SIMULATION_TENANT"
                             , status));
            status = IRIS_IMPL_STATUS_FAILED;
        }

        endpoint_str_buf_len = IRIS_IMPL_MAX_ENDPOINT_URL_LEN;

        if(!SYSTEM_STATUS_IS_OK((status = SYSTEMCONFIG_GetStringValue(file_handle,
                                           "SIMULATION_TENANT",
                                           "SIM_ENDPOINT_URL",
                                           &endpoint_str_buf_len,
                                           f_simulator_end_url))))
        {
            IRIS_LOG_ERROR(("SYSTEMCONFIG_GetStringValue(%s) from Section %s "
                             "FAILED, status 0x%08X","ENDPOINT_URL"
                             ,"SIMULATION_TENANT"
                             , status));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        /*For simulator tenant not processing NIT
         *So setting default tenant enabled to true
         */
        f_is_default_tenant_enabled = TRUE;
        IRIS_LOG_MIL((" %s[TENANTID:%s ENDPOINT_URL:%s]","SIMULATION_TENANT",
        f_simulator_tenant_id,f_simulator_end_url));
#endif
    }

    IRIS_LOG_MIL(("USE_DEFAULT_TENANTID:%u USERAGENTID:%s NIT_WAIT_TIMEOUT:%u",
        f_is_default_tenant_enabled,f_user_agent_id,f_nit_wait_time));

#endif
    /* Close the file */
    if(file_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(file_handle);
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}


/*****************************************************************************
 *  Function Name : IRIS_IMPL_SCDDiscovery_Term
 ****************************************************************************/
 /*!
 *  \brief          Destroy memory pool and semaphore
 *
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/

IRIS_IMPL_STATUS IRIS_MPL_DATA_SCDDiscovery_Term(void)
{
    IRIS_IMPL_STATUS   status = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_SCDDiscovery_Term");

    if (!IRIS_SYSTEM_STATUS_IS_OK((status = IRIS_MPL_DATA_UnRegister_NIT_Updates())))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_UnRegister_NIT_Updates() failed with 0x%08X", status));
        status = IRIS_IMPL_STATUS_OK;
    }

    (void)OSSemDestroy(f_acquire_sem);
    (void)OSSemDestroy(f_shadow_sem);
    (void)OSSemDestroy(f_callback_sem);

    if (NULL != f_shadow_service_ref_list)
    {
        IRIS_MPL_SI_FREE(f_shadow_service_ref_list);
        f_shadow_service_ref_list = NULL;
    }

    if (NULL != f_scd_service_ids_list)
    {
        IRIS_MPL_SI_FREE(f_scd_service_ids_list);
        f_scd_service_ids_list = NULL;
    }
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
    if (TIMER_HANDLE_INVALID != f_nit_wait_timer_handle)
    {
        IRIS_MPL_Cancel_NIT_WaitTimer();
    }
#endif
    f_nit_update_count = 0;
    status = IRIS_IMPL_UTIL_MEM_DestroyPool(f_si_poolHandle);
    if( status != IRIS_IMPL_STATUS_OK )
    {
        IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_MEM_DestroyPool %u", status ));
    }

    IRIS_LOG_FN_EXIT(status);

    return (status);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_Register_NIT_UpdateListener
 ****************************************************************************/
 /*!
 *  \brief          This function will register  to receive table updates for NIT
 *
 *
 *  \return         void
 *
 *****************************************************************************/
void  IRIS_MPL_DATA_Register_NIT_UpdateListener(IRIS_MPL_NIT_UPDATE_LISTENER Nit_Update_Listener)
{
    f_iris_mpl_nit_listener =  Nit_Update_Listener;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_UnRegister_NIT_UpdateListener
 ****************************************************************************/
 /*!
 *  \brief          This function will Unregister NIT Update listener
 *
 *
 *  \return         void
 *
 *****************************************************************************/

void  IRIS_MPL_DATA_UnRegister_NIT_UpdateListener(void)
{
    f_iris_mpl_nit_listener = NULL;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_NITUpdateNotificationCallback
 ****************************************************************************/
 /*!
 *  \brief          NIT Update Notification Callback received when new NIT acquired
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel Prepare is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
static void IRIS_MPL_DATA_NITUpdateNotificationCallback(void)
{

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_NITUpdateNotificationCallback");

    IRIS_LOG_INFO(("NIT Update available "));

    IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_NEW_NIT_UPDATE, NULL,0);

    IRIS_LOG_FN_EXIT(0);
}

/****************************************************************************
*
*  Function Name:  IRIS_MPL_DATA_UpdateCallback
*  Description   : Callback function invoked by middleware on table updates
*  param [in]    : table_type - type of table for which the callback is triggered
*  param [in]    : xconnection - xconnection id
*  Parameters    :
*  Returns       : void
*
*****************************************************************************/

void IRIS_MPL_DATA_UpdateCallback(USHORT table_type,XCONNECTION_HANDLE xconnection)
{
    uint8_t os_err = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_UpdateCallback");
    IRIS_LOG_INFO(("update callback received for table_type %d , xconnection %d ",table_type,xconnection));

    /* Locking to protect callback pointers */
    OSSemPend(f_callback_sem, OS_NO_TIMEOUT, &os_err);
    switch(table_type)
    {
        case NIT:
            if (f_nit_listener_callback != NULL)
            {
                IRIS_LOG_INFO(("invoking iris callback for NIT"));
                f_nit_listener_callback();
            }
            break;
        default:
            IRIS_LOG_ERROR(("unknown table"));
            break;
    }
    (void)OSSemPost(f_callback_sem);
    IRIS_LOG_FN_EXIT("IRIS_MPL_DATA_UpdateCallback");

}

/****************************************************************************
*
*  Function Name:  IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification
*  Description   : mpl api to register for table updates
*  param [in]    : si_table_reg - details of callback registration
*  Parameters    :
*  Returns       : IRIS_IMPL_STATUS_OK for success, IRIS_IMPL_STATUS_FAILED for failure
*
*****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification(IRIS_MPL_DATA_DISC_TABLE_REGISTRATION si_table_reg)
{
    IRIS_IMPL_STATUS status             = IRIS_IMPL_STATUS_OK;
    TABLE_TYPE si_table                 = 0;
    XCONNECTION_HANDLE xconnection      = XCONNECTION_INVALID;
    TID_EXTENSIONS tid_extensions       = {0};
    STATUS apistatus                    = OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification");

    tid_extensions.table_id_extension_1 = 0;
    tid_extensions.sub_table_id_mask   = EXTENSIONS_NONE;

    switch(si_table_reg.table_type)
    {
        case E_IRIS_MPL_TABLE_TYPE_NIT:
            si_table  = NIT;
            f_nit_listener_callback = si_table_reg.nit_listener;
            status   = IRIS_IMPL_STATUS_OK;

            break;
        default:
            IRIS_LOG_ERROR(("Unknown table id"));
            status = IRIS_IMPL_STATUS_FAILED;
            break;
    }

    if (status  !=  IRIS_IMPL_STATUS_FAILED)
    {
        IRIS_LOG_INFO(("Initating APIRegisterSIUpdateNotification for table_type %d ", si_table_reg.table_type));
        IRIS_LOG_INFO(("mpl_table_type %d , mw table type %d, xconnection %d, tid_extensions[%d,%d,%d,sub_table_id_mask:%d] ",
                                si_table_reg.table_type,
                                si_table,
                                xconnection,
                                tid_extensions.table_id_extension_1,
                                tid_extensions.table_id_extension_2,
                                tid_extensions.table_id_extension_3,
                                tid_extensions.sub_table_id_mask));

        apistatus =  APIRegisterSIUpdateNotification(si_table, tid_extensions,xconnection, IRIS_MPL_DATA_UpdateCallback);

        if(apistatus != OK)
        {
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("APIRegisterSIUpdateNotification failed for mpl_table_type %d status %d\n",si_table_reg.table_type, apistatus));
        }
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/****************************************************************************
*
*  Function Name:  IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification
*  Description   : iris api to unregister for table updates
*  param [in]    : table_type - denotes the table for which updates are getting unsubscribed
*  Parameters    :
*  Returns       : IRIS_IMPL_STATUS_OK for success, IRIS_IMPL_STATUS_FAILED for failure
*
*****************************************************************************/

static IRIS_IMPL_STATUS IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification(IRIS_MPL_TABLE_TYPE table_type)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    TABLE_TYPE si_table_type  = 0;
    UBYTE os_err              = 0 ;
    STATUS api_stat           = OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification");
    OSSemPend(f_callback_sem, OS_NO_TIMEOUT, &os_err);

    if (table_type == E_IRIS_MPL_TABLE_TYPE_NIT)
    {
        si_table_type = NIT;
        f_nit_listener_callback = NULL;
    }
    else
    {
        status = IRIS_IMPL_STATUS_FAILED;
    }
    (void)OSSemPost(f_callback_sem);

    if(status == IRIS_IMPL_STATUS_OK)
    {
        api_stat = APIUnRegisterSIUpdateNotification(si_table_type);

        if(api_stat  != OK)
        {
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("APIUnRegisterSIUpdateNotification failed with status :%d \n",api_stat));
        }
    }

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_Register_NIT_Updates
 ****************************************************************************/
 /*!
 *  \brief          This function will register  to receive table updates for NIT
 *
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS  IRIS_MPL_DATA_Register_NIT_Updates(void)
{
    IRIS_IMPL_STATUS status                     = IRIS_IMPL_STATUS_OK;
    IRIS_MPL_DATA_DISC_TABLE_REGISTRATION si_table_reg = {0};

    IRIS_LOG_FN_ENTRY("IRIS_IMPL_Register_NIT_Updates");

    /* Listener callback functions for table updates */
    si_table_reg.nit_listener = (IRIS_MPL_LISTENER)IRIS_MPL_DATA_NITUpdateNotificationCallback;

    /* Register for nit table updates */

    si_table_reg.table_type = E_IRIS_MPL_TABLE_TYPE_NIT;

    /* For each table call the mpl function to register for updates */
    if (!IRIS_SYSTEM_STATUS_IS_OK((status =
                    IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification(
                        si_table_reg))))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_SCD_DISC_RegisterNITUpdateNotification() failed with 0x%08X", status));
        status =  IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = IRIS_IMPL_STATUS_OK;
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_UnRegister_NIT_Updates
 ****************************************************************************/
 /*!
 *  \brief          This function will un-register  table updates for NIT
 *
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS  IRIS_MPL_DATA_UnRegister_NIT_Updates(void)
{

    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    IRIS_MPL_TABLE_TYPE table = E_IRIS_MPL_TABLE_TYPE_NIT;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_UnRegister_NIT_Updates");

    if (!IRIS_SYSTEM_STATUS_IS_OK((status =
                    IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification(table))))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_SCD_DISC_UnRegisterNITUpdateNotification() failed with 0x%08X", status));
        status =  IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        status = IRIS_IMPL_STATUS_OK;
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/****************************************************************************
*
*  Description   : IRIS_MPL_DATA_Get_Api_Params
*  brief         : Get the parameters
*  Parameters    :  table_type - type of table(mpl)
*  Parameters    :  session_handle - player session handle,
*  Parameters    :  si_table - middleware table type
*  Parameters    :  xcon -xconnection id
*  Parameters    :  servie id -service id
*  Returns       : IRIS_IMPL_STATUS_OK for success, IRIS_IMPLSTATUS_FAILED for failure
*
*****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_Get_Api_Params(   IRIS_MPL_TABLE_TYPE table_type,
                                                    void * session_handle,
                                                    TABLE_TYPE* si_table,
                                                    XCONNECTION_HANDLE* xcon,
                                                    USHORT* service_id)
{
    IRIS_IMPL_STATUS   status           = IRIS_IMPL_STATUS_OK;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_Get_Api_Params");
    switch(table_type)
    {
        case E_IRIS_MPL_TABLE_TYPE_NIT:
            *si_table = NIT;
            *xcon   = XCONNECTION_INVALID;
            break;

        default:
            status = IRIS_IMPL_STATUS_FAILED;
            break;
    }

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/****************************************************************************
*
*  Function Name:  IRIS_MPL_DATA_NITAcquireSections
*  Description   : Allocates memory and copy the section data for the specified table
*  Parameters[in]: table_type - type of table
*  Parameters[in]: session_handle - player session handle
*  Parameters[in]: session_handle - player session handle
*  Parameters[out]: num_sections - num of sections
*  Parameters[out]: section_data - pointer to allocate memory to and then copy the data
*  Returns       : IRIS_IMPL_STATUS_OK for success, IRIS_IMPL_STATUS_FAILED for failure
*
*****************************************************************************/

static IRIS_IMPL_STATUS IRIS_MPL_DATA_NITAcquireSections(  _in_ IRIS_MPL_TABLE_TYPE table_type,
                                                        _in_ void* session_handle,
                                                        _out_ uint16_t *num_sections,
                                                        _out_ uint8_t **section_data)
{
    IRIS_IMPL_STATUS status      = IRIS_IMPL_STATUS_OK;
    XCONNECTION xcon             = XCONNECTION_INVALID;
    TABLE_TYPE si_table          = 0 ;
    TID_EXTENSIONS tid_extension = {0};
    STATUS api_stat              = OK;
    STATUS lock_stat             = OK;
    USHORT total_sections_length = 0;
    DB_HANDLE access_handle      = NULL;
    USHORT service_id            = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_NITAcquireSections");
    IRIS_LOG_INFO(("iris_table_type %d ",table_type));

    /* Get the parameters required to invoke the middleware api's */
    status = IRIS_MPL_DATA_Get_Api_Params(table_type,session_handle,&si_table, &xcon,&service_id);

    if (status == IRIS_IMPL_STATUS_OK)
    {
        if(table_type == E_IRIS_MPL_TABLE_TYPE_PMT)
        {
            tid_extension.table_id_extension_1 = service_id;
            tid_extension.sub_table_id_mask   = EXTENSIONS_1;
        }
        else
        {

            tid_extension.table_id_extension_1 = 0;
            tid_extension.sub_table_id_mask   = EXTENSIONS_NONE;
        }


        lock_stat = APICommenceSITableEnquiry(si_table, xcon,&access_handle);
        if (lock_stat == OK)
        {
            api_stat=APIGetTotalSectionsLength(si_table, tid_extension,
                    (USHORT*)num_sections, &total_sections_length, &access_handle);


            if (api_stat == OK && total_sections_length > 0)
            {
                /* valid length */
                /* Allocate memory to copy the section data */
                status = IRIS_MPL_SI_MALLOC(total_sections_length,(void*)section_data );

                if((IRIS_IMPL_STATUS_OK == status)&&(*section_data != NULL))
                {
                    api_stat =  APIAcquireSections(si_table, tid_extension, *section_data, &access_handle);

                    if (api_stat != OK)
                    {
                        IRIS_LOG_ERROR(("APIAcquireSections failed with status %d",api_stat));
                        /*Free the memory in case of failure?*/
                        IRIS_MPL_SI_FREE(*section_data);
                        *section_data = NULL;
                        status = IRIS_IMPL_STATUS_FAILED;
                    }
                }
                else
                {
                    IRIS_LOG_ERROR(("memory allocation for section data failed"));
                    status = IRIS_IMPL_STATUS_FAILED;
                }
            }
            else
            {
                IRIS_LOG_ERROR(("APIGetTotalSectionsLength()  status %d,total_sections_length %d\n",lock_stat,total_sections_length));
                *section_data = NULL;
                status = IRIS_IMPL_STATUS_FAILED;
            }

        }
        else
        {
            *section_data = NULL;
            status = IRIS_IMPL_STATUS_FAILED;
            IRIS_LOG_ERROR(("APICommenceSITableEnquiry() failed :status %d\n",lock_stat));
        }

        if(lock_stat == OK)
        {
            api_stat  =  APIFinishSITableEnquiry(si_table,&access_handle);

            if (api_stat != OK)
            {
                status = IRIS_IMPL_STATUS_FAILED;
                IRIS_LOG_ERROR(("APIFinishSITableEnquiry() failed :status %d\n",lock_stat));
            }
        }

    }
    IRIS_LOG_FN_EXIT(status);

    return status;
}

/****************************************************************************
*
*  Function Name:  IRIS_MPL_DATA_NITReleaseSections
*  Description   : Release the memory used for section data buffers
*  Parameters    :
*  Returns       : IRIS_IMPL_STATUS_OK for success, IRIS_IMPL_STATUS_FAILED for failure
*
*****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_NITReleaseSections( uint8_t* section_data)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    if (section_data != NULL)
    {
        IRIS_MPL_SI_FREE(section_data);
    }
    else
    {
        status = IRIS_IMPL_STATUS_FAILED;

    }
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_CopySections
 ****************************************************************************/
 /*!
 *  \brief          Copying the SI table sections to section buffer
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel Prepare is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_CopySections(IRIS_MPL_TABLE_TYPE table_type)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint16_t num_sections = 0;
    UBYTE os_err = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_CopySections");

    IRIS_LOG_INFO(("table_type = %d ", table_type ));

    OSSemPend(f_acquire_sem, OS_NO_TIMEOUT, &os_err);

    /* Allocate memory for the section_buffer with total_section_size */
    if (table_type == E_IRIS_MPL_TABLE_TYPE_NIT)
    {
        if (!IRIS_SYSTEM_STATUS_IS_OK((status = IRIS_MPL_DATA_NITAcquireSections(  E_IRIS_MPL_TABLE_TYPE_NIT,
                                                                                NULL,
                                                                                &num_sections,
                                                                                &f_nit_data_buffer))))
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_NITAcquireSections()for NIT failed with 0x%08X", status));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        else if (f_nit_data_buffer != NULL)
        {
            f_num_of_nit_sections = num_sections;
            status = IRIS_IMPL_STATUS_OK;
            IRIS_LOG_INFO(("%d sections acquired for NIT ",f_num_of_nit_sections));
        }
        else
        {
            IRIS_LOG_ERROR(("f_nit_data_buffer is NULL "));
            status = IRIS_IMPL_STATUS_FAILED;
        }
    }
    else
    {
        IRIS_LOG_ERROR(("Invalid table_type %d ",table_type));
    }

    (void)OSSemPost(f_acquire_sem);

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_ParseNITDescriptor
 ****************************************************************************/
 /*!
 *  \brief          Parse the NIT sections buffer to get the SCD descriptor values.
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel Prepare is successful
 *                  IRIS_IMPL_STATUS_FAILED - in case of any errors
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_ParseNITDescriptor(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint16_t section_length = 0;
    uint16_t num_of_sections_count = 0;
    uint16_t sections_index = 0;
    UBYTE os_err = 0;
    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_ParseNITDescriptor");

    OSSemPend(f_acquire_sem, OS_NO_TIMEOUT, &os_err);

    if(EOK != memset_s(&f_service_ref_list, sizeof(f_service_ref_list), 0, sizeof(f_service_ref_list)))
    {
        IRIS_LOG_ERROR(("memset_s failed"));
    }

    f_service_ref_list_count = 0;

    while (num_of_sections_count < f_num_of_nit_sections)
    {
        IRIS_MPL_DATA_NIT_NQ_ExtractSectionLength(f_nit_data_buffer + sections_index, &section_length);

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
        /*If default tenant id is enabled then no need to fetch it from NIT*/
        if(!f_is_default_tenant_enabled)
        {
            IRIS_MPL_DATA_NIT_NQ_ExtractTenantID(f_nit_data_buffer + sections_index,f_NIT_shadow_tenant_id);
        }
#endif
        IRIS_MPL_DATA_NIT_NQ_ExtractSCDServiceReferences(f_nit_data_buffer + sections_index,
                                                     &f_service_ref_list, &f_service_ref_list_count);
        section_length += TABLE_ID_AND_SECTION_LENGTH_BYTES;
        sections_index += section_length;
        ++num_of_sections_count;
     }

    if(f_nit_data_buffer != NULL)
    {
        if( IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_DATA_NITReleaseSections(f_nit_data_buffer)))
        {
            f_nit_data_buffer = NULL;
        }
        else
        {
            IRIS_LOG_ERROR(("IRIS_MPL_DATA_NITReleaseSections failed"));
            status = IRIS_IMPL_STATUS_FAILED;
        }
    }

    IRIS_LOG_MIL(("service_ref_list_count [%u]\n", f_service_ref_list_count));

    (void)OSSemPost(f_acquire_sem);

    IRIS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_StoreSCDDescriptor
 ****************************************************************************/
 /*!
 *  \brief          Parse the SCD descriptor and store the values.
 *
 *
 *  \return         IRIS_IMPL_STATUS_OK - Runlevel Prepare is successful
 *                  IRIS_IMPL_STATUS_FAILURE - in case of any errors
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS IRIS_MPL_DATA_StoreSCDDescriptor(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    uint16_t indx = 0;
    UBYTE os_err = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_StoreSCDDescriptor");

    OSSemPend(f_shadow_sem, OS_NO_TIMEOUT, &os_err);

    if (f_shadow_service_ref_list != NULL)
    {
        IRIS_MPL_SI_FREE(f_shadow_service_ref_list);
        f_shadow_service_ref_list = NULL;
        f_shadow_service_ref_list_count = 0;
    }

    if (f_service_ref_list_count > 0)
    {
        status = IRIS_MPL_SI_MALLOC( f_service_ref_list_count * sizeof(IRIS_MPL_SERVICE_REF),(void*)&f_shadow_service_ref_list);

        if (( IRIS_IMPL_STATUS_OK == status ) && ( f_shadow_service_ref_list != NULL ))
        {
            if(EOK != memset_s(f_shadow_service_ref_list, (size_t)(f_service_ref_list_count * sizeof(IRIS_MPL_SERVICE_REF)), 0,
                        (size_t)(f_service_ref_list_count * sizeof(IRIS_MPL_SERVICE_REF))))
            {
                IRIS_LOG_ERROR(("memset_s failed"));
            }
            IRIS_LOG_INFO(("f_service_ids_count [%u]", f_service_ref_list_count));

            for (indx = 0; indx < f_service_ref_list_count; ++indx)
            {
                f_shadow_service_ref_list[indx] = f_service_ref_list[indx];

                IRIS_LOG_INFO(("original_network_id [%u] transport_stream_id [%u] service_id [%u]\n",
                                                                    f_service_ref_list[indx].original_network_id,
                                                                    f_service_ref_list[indx].transport_stream_id,
                                                                    f_service_ref_list[indx].service_id));
            }

            f_shadow_service_ref_list_count = f_service_ref_list_count;

            /*Send D1 Info to Probe*/
            IRIS_MPL_PROBE_D1_DATA(f_nit_update_count, f_shadow_service_ref_list_count, f_shadow_service_ref_list);
        }
        else
        {
            IRIS_LOG_ERROR(("IRIS_MPL_SI_MALLOC() failed"));
        }
    }
    else
    {
        /*In NEW NIT D1 is removed so notify*/
        IRIS_MPL_PROBE_D1_DATA(f_nit_update_count,0, NULL);
        IRIS_LOG_ERROR(("No SCD services found in the NIT descriptors"));
    }

    (void)OSSemPost(f_shadow_sem);

    IRIS_LOG_FN_EXIT(status);

    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_SCD_DISC_NITEventHandlings
 ****************************************************************************/
 /*!
 *  \brief          This function will Event updates for NIT
 *
 *
 *  \return        IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS  IRIS_MPL_DATA_DISC_NITEventHandlings(void)
{
    IRIS_IMPL_STATUS status  = IRIS_IMPL_STATUS_OK;
    IRIS_LOG_FN_ENTRY("IRIS_IMPL_SCD_DISC_NITEventHandlings");

    f_nit_update_count++;

    if (!IRIS_SYSTEM_STATUS_IS_OK((status = IRIS_MPL_DATA_CopySections(E_IRIS_MPL_TABLE_TYPE_NIT))))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_CopySections(NIT) failed with 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK((status = IRIS_MPL_DATA_ParseNITDescriptor())))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_ParseNITDescriptor() failed with 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if (!IRIS_SYSTEM_STATUS_IS_OK((status = IRIS_MPL_DATA_StoreSCDDescriptor())))
    {
        IRIS_LOG_ERROR(("IRIS_MPL_DATA_StoreSCDDescriptor() failed with 0x%08X", status));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        /*Notify the clients about NIT update*/
        if(NULL != f_iris_mpl_nit_listener)
        {
            f_iris_mpl_nit_listener();
        }
        status  = IRIS_IMPL_STATUS_OK;
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
        /*If default tenantid is not enabled then compare and notify listener if there is any change in tenantid*/
        if(!f_is_default_tenant_enabled)
        {
            IRIS_MPL_ParseAndDetectTenantIdChange();
        }
        else
        {
            f_isTenantFromNIT = FALSE;
        }
#endif
    }

    IRIS_LOG_FN_EXIT(IRIS_IMPL_STATUS_OK);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_IsTenatIDRetFrmNIT
 *  Description   : This function retrieves tenant id retrieved from default tenant config
 *                      or value retrieved from NIT
 *
 *  Parameters    : no
 *
 *  Returns       : If true retrieved from NIT, False means from default config
 *
 ******************************************************************************/
#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
bool IRIS_MPL_DATA_IsTenatIDRetFrmNIT(void)
{
    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_IsTenatIDRetFrmNIT");

    IRIS_LOG_INFO(("f_isTenantFromNIT[%d]",f_isTenantFromNIT));

    IRIS_LOG_FN_EXIT(0U);
    return(f_isTenantFromNIT);
}
#endif/*ENABLE_IRIS_MPL_IP_SUPPORT*/
/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_GetSCDServiceIdsListCount
 ****************************************************************************/
 /*!
 *  \brief          This function will get SCD service ids list count.
 *
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *  \param[in]      OUT uint16_t *scd_service_ids_list_count
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_API_GetSCDServiceIdsListCount(   uint16_t original_network_id,
                                                            uint16_t transport_stream_id,
                                                            uint16_t *scd_service_ids_list_count)
{
    uint16_t indx = 0;
    IRIS_IMPL_STATUS status  = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    UBYTE os_err = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_API_GetSCDServiceIdsListCount");

    OSSemPend(f_shadow_sem, OS_NO_TIMEOUT, &os_err);

    if (f_shadow_service_ref_list != NULL && f_shadow_service_ref_list_count > 0)
    {
        for (indx = 0; indx < f_shadow_service_ref_list_count; ++indx)
        {
            if (original_network_id
                         == f_shadow_service_ref_list[indx].original_network_id
                && transport_stream_id
                         == f_shadow_service_ref_list[indx].transport_stream_id)
            {
                ++f_scd_service_ids_count;
            }
        }
    }

    if (f_scd_service_ids_count > 0)
    {
        status = IRIS_MPL_SI_MALLOC((f_scd_service_ids_count * sizeof(uint16_t)), (void*)&f_scd_service_ids_list);

        if( IRIS_IMPL_STATUS_OK != status )
        {
            IRIS_LOG_ERROR(("IRIS_MPL_SI_MALLOC() failed"));
            status = IRIS_IMPL_STATUS_FAILED;
        }
        else if (f_scd_service_ids_list != NULL && f_shadow_service_ref_list != NULL
                && f_shadow_service_ref_list_count > 0 )
        {
            if(EOK != memset_s(f_scd_service_ids_list,
                (size_t)(f_scd_service_ids_count * sizeof(uint16_t)), 0,
                (size_t)(f_scd_service_ids_count * sizeof(uint16_t))))
            {
                IRIS_LOG_ERROR(("memset_s failed"));
            }
            f_scd_service_ids_count = 0;

            for (indx = 0; indx < f_shadow_service_ref_list_count; ++indx)
            {
                if (original_network_id ==
                        f_shadow_service_ref_list[indx].original_network_id
                        && transport_stream_id
                        == f_shadow_service_ref_list[indx].transport_stream_id)
                {
                    f_scd_service_ids_list[f_scd_service_ids_count]
                        = f_shadow_service_ref_list[indx].service_id;
                    ++f_scd_service_ids_count;
                }
            }

            status = IRIS_IMPL_STATUS_OK;
        }
    }

    *scd_service_ids_list_count = f_scd_service_ids_count;

    (void)OSSemPost(f_shadow_sem);

    IRIS_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_GetSCDServiceIdsList
 ****************************************************************************/
 /*!
 *  \brief          This function will get SCD service ids list.
 *
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *  \param[in]      OUT uint16_t *scd_service_ids_list
 *
 *  \return         IRIS_IMPL_STATUS
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_DATA_API_GetSCDServiceIdsList(uint16_t original_network_id,
                                                    uint16_t transport_stream_id,
                                                    uint16_t *scd_service_ids_list)

{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_SCD_NOTFOUND;
    UBYTE os_err = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_API_GetSCDServiceIdsList");

    OSSemPend(f_shadow_sem, OS_NO_TIMEOUT, &os_err);

    if(EOK != memcpy_s(scd_service_ids_list, (size_t)(f_scd_service_ids_count * sizeof(uint16_t)),
                       f_scd_service_ids_list,
                       (size_t)(f_scd_service_ids_count * sizeof(uint16_t))))
    {
        IRIS_LOG_ERROR(("memcpy_s failed"));
    }
    else
    {
        status = IRIS_IMPL_STATUS_OK;
    }

    if (f_scd_service_ids_list != NULL)
    {
        IRIS_MPL_SI_FREE(f_scd_service_ids_list);
    }

    f_scd_service_ids_list = NULL;
    f_scd_service_ids_count = 0;

    (void)OSSemPost(f_shadow_sem);

    IRIS_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_API_IsSCDServiceAvailable
 ****************************************************************************/
 /*!
 *  \brief          This function will return whether SCD service is there or not
 *                  for given tsid and onid
 *  \param[in]      IN uint16_t original_network_id,
 *  \param[in]      IN uint16_t transport_stream_id,
 *
 *  \return         bool - TRUE - if scd service is available
                           FALSE - if scd service is not available
 *
 *****************************************************************************/
bool IRIS_MPL_DATA_API_IsSCDServiceAvailable (uint16_t original_network_id,
                                              uint16_t transport_stream_id)
{
    uint16_t indx = 0;
    bool     is_scd_found = FALSE;
    UBYTE    os_err = 0;

    OSSemPend(f_shadow_sem, OS_NO_TIMEOUT, &os_err);

    if (f_shadow_service_ref_list != NULL && f_shadow_service_ref_list_count > 0)
    {
        for (indx = 0; indx < f_shadow_service_ref_list_count; ++indx)
        {
            if (original_network_id
                         == f_shadow_service_ref_list[indx].original_network_id
                && transport_stream_id
                         == f_shadow_service_ref_list[indx].transport_stream_id)
            {
                is_scd_found = TRUE;
                break;
            }
        }
    }

    (void)OSSemPost(f_shadow_sem);
    return is_scd_found;
}

bool IRIS_MPL_DATA_API_IsSCDD1Available(void)
{
    bool is_scd_d1_avail=false;
    UBYTE    os_err = 0;

    OSSemPend(f_shadow_sem, OS_NO_TIMEOUT, &os_err);

    if((f_shadow_service_ref_list != NULL) && (f_shadow_service_ref_list_count > 0))
    {
        is_scd_d1_avail = true;
    }

    (void)OSSemPost(f_shadow_sem);

    return is_scd_d1_avail;
}
/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractNITVersion
 *  Description   : It extracts NIT version form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT uint8_t *nit_version_number
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractNITVersion(uint8_t *section,
                                        uint16_t *bits_processed,
                                        uint8_t *nit_version_number)
{
    uint8_t embeded_Version_Byte = 0x00;

    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND
                          + BITS_RESERVED_3 + BITS_SECTION_LENGTH + BITS_ON_ID);

    embeded_Version_Byte = IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection(section,
                                                                 bits_processed);

    /* In this byte, 2 bits are reserved for future use, next 5 bits are represented
     * as version number and last bit is for cunrrent next indicator
     */

    embeded_Version_Byte = embeded_Version_Byte << 2;
    embeded_Version_Byte = embeded_Version_Byte >> 3;
    *nit_version_number = embeded_Version_Byte & BIT_VERSION_MASK;

    return;
}


/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractNITHeader
 *  Description   : It extracts NIT header form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT IRIS_IMPL_NIT_HEADER *nit_head
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractNITHeader(uint8_t *section,
                                       uint16_t *bits_processed,
                                       IRIS_MPL_NIT_HEADER *nit_head)
{
    bits_processed[0] += (BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3);
    nit_head->end_of_section = ((IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(section,
                              bits_processed)  - LEN_CRC + LEN_SEC_START) * BITS_IN_BYTE);
    nit_head->subtable_id =  IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(section,
                                                                         bits_processed);
    bits_processed[0] += (BITS_RESERVED_2 + BITS_VERSION_NUMBER + BITS_CURRENT_NEXT
                        + BITS_SECTION_NUMBER + BITS_LAST_SECTION_NUM + BITS_RESERVED_4);
    nit_head->end_of_network_info
               = IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(section, bits_processed);
    nit_head->end_of_network_info
               = ((nit_head->end_of_network_info * BITS_IN_BYTE) + bits_processed[0]);

    return;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractTransportStreamHeader
 *  Description   : It extracts transport stream header form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed
 *                  OUT IRIS_IMPL_TRANSPORT_HEADER *ts_head
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 ******************************************************************************/
void IRIS_MPL_DATA_NIT_NQ_ExtractTransportStreamHeader(uint8_t *section,
                                                   uint16_t *bits_processed,
                                                   IRIS_MPL_TRANSPORT_HEADER *ts_head)
{
    ts_head->transport_stream_id
             = IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(section, bits_processed);
    ts_head->original_network_id
             = IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(section, bits_processed);
    bits_processed[0] += BITS_RESERVED_4;
    ts_head->end_of_ts_descriptor
      = IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(section, bits_processed);
    ts_head->end_of_ts_descriptor
         = ((ts_head->end_of_ts_descriptor * BITS_IN_BYTE) + bits_processed[0]);

    return;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractDescriptorHeader
 *  Description   : It extracts descriptor header form section data.
 *
 *  Parameters    : IN uint8_t *section,
 *                  OUT uint16_t *bits_processed,
 *                  OUT DESCRIPTOR_HEAD *desc
 *
 *  Changes       : uint16_t *bits_processed Pointer to the number of
 *                  bits processed from array
 *  Returns       : void
 *
 ******************************************************************************/
static void IRIS_MPL_DATA_NIT_NQ_ExtractDescriptorHeader(uint8_t *section,
                                                     uint16_t *bits_processed,
                                                     IRIS_MPL_DESCRIPTOR_HEAD *desc)
{
    desc->tag = IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection(section, bits_processed);
    desc->length = IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteFromSection(section, bits_processed);
    desc->end_of_descriptor = bits_processed[0] + (desc->length * BITS_IN_BYTE);

    return;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractSectionLength
 *  Description   : This function extracts the section length fron NIT section.
 *
 *  Parameters    : IN - section : to extract the section length
 *                : OUT - section_length : section length of the NIT section.
 *  Returns       : void
 *
 ******************************************************************************/

static void IRIS_MPL_DATA_NIT_NQ_ExtractSectionLength(  uint8_t *section,
                                                    uint16_t *section_length)
{
    uint16_t bits_processed = 0;
    uint16_t len = 0, sec_len = 0;

    /* To retrieve the section length of each section :
     * section_length is last 4 bits of 2nd byte + 3rd byte,
     * so skipping the initial 12 bits
     */
    bits_processed = BITS_TABLE_ID + BITS_SECTION_SYNTAX_IND + BITS_RESERVED_3;

    /* retrieving the lst 4 bits of 2nd byte */
    len = IRIS_MPL_DATA_ENQ_UTILS_RetrieveByteBitsFromSection(section, &bits_processed, 4);
    len = len << 8;

    /* retrieving the 3rd byte */
    sec_len = IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(section, &bits_processed);
    sec_len = sec_len >> 8;
    sec_len |= len;

    *section_length = sec_len;

    return;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractSCDServiceReferences
 *  Description   : This function get the SCD service reference list from the NIT
 *
 *  Parameters    : IN  uint8_t *section
 *                  OUT  IRIS_IMPL_SERVICE_REF  (*service_ref_list)[]
 *                  OUT uint16_t *service_ref_list_count
 *
 *  Changes       : IRIS_IMPL_SERVICE_REF  *service_ref, uint16_t *service_ids_count
 *  Returns       : void
 *
 ******************************************************************************/
static void IRIS_MPL_DATA_NIT_NQ_ExtractSCDServiceReferences(   uint8_t *section,
                                                            IRIS_MPL_SERVICE_REF  (*service_ref_list)[],
                                                            uint16_t *service_ref_list_count)
{
    uint16_t bits_processed = 0;
    uint16_t transport_loop_length = 0;
    IRIS_MPL_DESCRIPTOR_HEAD desc = {0};
    IRIS_MPL_TRANSPORT_HEADER ts_head = {0};
    IRIS_MPL_NIT_HEADER nit_head = {0};
    uint8_t indx = 0;

    IRIS_LOG_FN_ENTRY("IRIS_MPL_DATA_NIT_NQ_ExtractSCDServiceReferences");

    IRIS_MPL_DATA_NIT_NQ_ExtractNITHeader(section, &bits_processed, &nit_head);
    bits_processed = nit_head.end_of_network_info;
    bits_processed += BITS_RESERVED_4;

    transport_loop_length
      = IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(section, &bits_processed);

    transport_loop_length
           = (transport_loop_length * BITS_IN_BYTE) + bits_processed;

    while((bits_processed < transport_loop_length))
    {

        IRIS_MPL_DATA_NIT_NQ_ExtractTransportStreamHeader(section,
                                                &bits_processed, &ts_head);

        while(bits_processed < ts_head.end_of_ts_descriptor)
        {
            IRIS_MPL_DATA_NIT_NQ_ExtractDescriptorHeader(section, &bits_processed, &desc);

            if (*service_ref_list_count < MAX_SERVICE_IDS)
            {
                if(desc.tag == (uint8_t)SCD_EXTENSION_DESCRIPTOR)
                {
                    IRIS_LOG_INFO(("Tag value is [0x%x] ", desc.tag));
                    IRIS_LOG_INFO(("Tag length is [0x%x] ", desc.length));

                    for (indx = 0; indx < (desc.length / 2); ++indx)
                    {
                        (*service_ref_list + service_ref_list_count[0])->service_id
                               = IRIS_MPL_DATA_ENQ_UTILS_RetrieveShortFromSection(section, &bits_processed);
                        (*service_ref_list + service_ref_list_count[0])
                                 ->transport_stream_id = ts_head.transport_stream_id;
                        (*service_ref_list + service_ref_list_count[0])
                                 ->original_network_id = ts_head.original_network_id;

                        IRIS_LOG_INFO(("Service  Ref is [0x%x:0x%x:0x%x]\n",
                              (*service_ref_list + service_ref_list_count[0])->original_network_id,
                              (*service_ref_list + service_ref_list_count[0])->transport_stream_id,
                              (*service_ref_list + service_ref_list_count[0])->service_id));
                        ++service_ref_list_count[0];
                    }
                }
            }
            bits_processed = desc.end_of_descriptor;
        }
        bits_processed = ts_head.end_of_ts_descriptor;
    }

    IRIS_LOG_FN_EXIT(IRIS_IMPL_STATUS_OK);

    return;
}

#ifdef ENABLE_IRIS_MPL_IP_SUPPORT
/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_GetTenantID
 *  Description   : This function retrieves tenant id based on default tenant config
 *                  if config means returns default value otherwise value from NIT
 *
 *  Parameters    : [out]p_tenant_id valid tenant id if success
 *
 *  Returns       : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetTenantID(char *p_tenant_id)
{
    IRIS_IMPL_STATUS return_status=IRIS_IMPL_STATUS_OK;
    int result = 0;

#ifdef IRIS_SDK_TENANT_SIMULATOR
    strcpy_s(p_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_simulator_tenant_id);
#else
    if((EOK == strcmp_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
    {
        /*Tenant id is not valid give production tenant id by default*/
        IRIS_LOG_WARN(("[TENANT]Tenant Id not valid So Providing Tenantid of Prod[%s:Tenantid:%s]"
                ,IRIS_MPL_DATA_GetTenantTypeString(IRIS_MPL_TENANT_TYPE_PRODUCTION),
                f_tenant_id));

        strcpy_s(p_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_id);
    }
    else
    {
        strcpy_s(p_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_tenant_id);
    }
#endif
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name  : IRIS_IMPL_GetEndPointURL
 *  Description       : This function retrieves appropriate EndPoint URL based on the IRIS_SDK_TENANT
 *                             set as part of the build
 *
 *  Parameters       : [out] valid p_endpoint_url on success.
 *
 *  Returns            : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetEndPointURL(char *p_endpoint_url)
{
    IRIS_IMPL_STATUS return_status=IRIS_IMPL_STATUS_OK;
    IRIS_MPL_TENANT_TYPE tenant_type=IRIS_MPL_TENANT_TYPE_LAST;

#ifdef IRIS_SDK_TENANT_SIMULATOR
    strcpy_s(p_endpoint_url,IRIS_IMPL_MAX_ENDPOINT_URL_LEN,f_simulator_end_url);
#else
    if (f_is_endpoint_url_available== TRUE)
    {
        tenant_type = IRIS_MPL_GetTenantTypeForNIT_TenantId(f_tenant_id);
        if(tenant_type != IRIS_MPL_TENANT_TYPE_LAST)
        {
            IRIS_LOG_INFO(("[TENANT]Providing EndPointURL of [%s:Tenantid:%s URL:%s]"
                    ,IRIS_MPL_DATA_GetTenantTypeString(tenant_type),
                    f_tenant_id,
                    f_tenant_info[tenant_type].tenant_end_url));
            strcpy_s(p_endpoint_url,IRIS_IMPL_MAX_ENDPOINT_URL_LEN,f_tenant_info[tenant_type].tenant_end_url);
        }
        else
        {
            IRIS_LOG_WARN(("[TENANT]Tenant Id not matched with configured tenantid So Providing EndPointURL of Prod[%s:Tenantid:%s URL:%s]"
                    ,IRIS_MPL_DATA_GetTenantTypeString(IRIS_MPL_TENANT_TYPE_PRODUCTION),
                    f_tenant_id,
                    f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_end_url));
            strcpy_s(p_endpoint_url,IRIS_IMPL_MAX_ENDPOINT_URL_LEN,f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_end_url);
        }
    }
    else
    {
        IRIS_LOG_MIL(("use default EndPoint URL:%s",f_default_endpointURL));
        strcpy_s(p_endpoint_url,IRIS_IMPL_MAX_ENDPOINT_URL_LEN,f_default_endpointURL);
    }
#endif
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name  : IRIS_IMPL_GetUserAgentID
 *  Description       : This function retrieves respective useragent id for the project
 *
 *  Parameters       : [out] valid p_useragent_id on success.
 *
 *  Returns            : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_GetUserAgentID(char *p_useragent_id)
{
    IRIS_IMPL_STATUS return_status=IRIS_IMPL_STATUS_OK;

    IRIS_LOG_MIL(("User Agent Id:%s",f_user_agent_id));

    strcpy_s(p_useragent_id,IRIS_IMPL_MAX_USER_AGENT_ID_LEN,f_user_agent_id);

    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : IRIS_IMPL_parse_linkage_descriptor
 *  Description   : This function parses Tenantid from Network descriptors loop
 *
 *  Parameters    : [in] data - pointer to the section
 *                  [in] length - Length of Network Descriptors loop
 *                  [out]p_tenant_id valid tenant id if success
 *
 *  Returns       : IRIS_IMPL_STATUS_OK if success, IRIS_IMPL_STATUS_FAILED is failure.
 *
 ******************************************************************************/
static void IRIS_IMPL_parse_linkage_descriptor(uint8_t* data, size_t length,char *p_tenant_id)
{
    size_t offset = 0;

    while (offset < length)
    {

        uint8_t descriptor_tag = data[offset];
        uint8_t descriptor_length = data[offset + 1];
        uint8_t tenant_id_length = 0;

        if (descriptor_tag == LINKAGE_DESCRIPTOR_TAG)
        {
            uint8_t linkage_type = data[offset + 8];
            if(linkage_type == TENANTID_LINKAGE_TYPE)
            {
                /*Finding the real tenant id length by subtracting desc length with eliminating length 
                 *of Tsid(2Byte)/Onid(2Byte)/Service id(2Byte) and Linkage Type(1Byte)*/
                tenant_id_length = descriptor_length- 7;
                IRIS_LOG_INFO(("[TENANT]Tenantid Linkage Type found in LinkageDesc TenantidLen:%u",tenant_id_length));
                if(tenant_id_length >0)
                {
                    memcpy_s(p_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,&data[offset+9],tenant_id_length);
                    p_tenant_id[tenant_id_length]='\0';
                    /*Expecting only one tenantid in the networkdesc loop so breaking*/
                    IRIS_LOG_INFO(("[TENANT]Tenantid in NIT is:%s",p_tenant_id));
                    break;
                }
            }
        }
        offset += descriptor_length + 2; // Move to the next descriptor
    }
}


/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_NIT_NQ_ExtractTenantID
 *  Description   : This function retrieves Networkdescriptor loop length and calls parsing linkage desc
 *
 *  Parameters    : [in] section - pointer to the section
 *                  [out]p_tenant_id valid tenant id if success
 *
 *  Returns       : None
 *
 ******************************************************************************/
static void IRIS_MPL_DATA_NIT_NQ_ExtractTenantID(uint8_t *section,char *p_tenant_id)
{
    uint16_t bits_processed = IRIS_NETWORK_DESC_LOOP_LENGTH_BITS; /*Till Netword desc length field 8bytes are there*/
    uint16_t Network_desc_loop_length = 0;

    Network_desc_loop_length = IRIS_MPL_DATA_ENQ_UTILS_RetrieveThreeNibblesFromSection(section, &bits_processed);

    /*If Network desc length is 0 then no need to anything*/
    if(Network_desc_loop_length)
    {
        IRIS_IMPL_parse_linkage_descriptor(section+IRIS_NETWORK_DESC_START_BYTE,Network_desc_loop_length,p_tenant_id);
    }
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_RegisterTenantIdChangeListener
 *  Description   : This function registers Listener for Tenant Id change
 *
 *  Parameters    : [in] Listener to register
 *
 *  Returns       : None
 *
 ******************************************************************************/
void IRIS_MPL_DATA_RegisterTenantIdChangeListener(IRIS_TENANT_LISTENER Tenantid_listener)
{
    f_tenantid_listener_callback = Tenantid_listener;

    /*To avoid download to start bootup itself, delaying tenantid posting
     *for specified wait time. So that download starts later
     */
    IRIS_MPL_Set_NIT_WaitTimer();
}

/*******************************************************************************
 *
 *  Function Name : IRIS_MPL_DATA_UnRegisterTenantIdChangeListener
 *  Description   : This function unregisters Listener for Tenant Id change
 *
 *  Parameters    : [in] Listener to unregister
 *
 *  Returns       : None
 *
 ******************************************************************************/

void IRIS_MPL_DATA_UnRegisterTenantIdChangeListener(IRIS_TENANT_LISTENER Tenantid_listener)
{
    if(f_tenantid_listener_callback == Tenantid_listener)
    {
        f_tenantid_listener_callback = NULL;
    }
}

/*****************************************************************************
 *  Function Name : IRIS_MPL_DATA_ValidateTenantAndNotify
 ****************************************************************************/
 /*!
 *  \brief          Notify the listener about tenantid availability
 *
 *
 *  \return         None
 *
 *****************************************************************************/
void IRIS_MPL_DATA_ValidateTenantAndNotify(void)
{
    int result = 0;

#ifdef IRIS_SDK_TENANT_SIMULATOR
    if(NULL != f_tenantid_listener_callback)
    {
        f_tenantid_listener_callback(f_simulator_tenant_id);
    }
#else
    if(NULL != f_tenantid_listener_callback)
    {
        /*First check whether NIT tenant id is valid one*/
        if((EOK == strcmp_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
        {
            IRIS_LOG_ERROR(("[TENANT]NIT is not having valid TenantId"));

            if((EOK == strcmp_s(f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
            {
                IRIS_LOG_ERROR(("[TENANT]Prod Config Tenantid is invalid"));
            }
            else if((EOK == strcmp_s(f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_end_url,IRIS_IMPL_MAX_ENDPOINT_URL_LEN ,"", &result) && (result == 0)))
            {
                IRIS_LOG_ERROR(("[TENANT]Prod Config TenantEndURL is invalid"));
            }
            else
            {
                /*NIT is not having valid tenant id so loading configured production tenantid*/
                IRIS_LOG_MIL(("[TENANT]NIT is not having valid Tenant Loading Prod Tenant[%s] and Notifying Clients",
                f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_id));
                strcpy_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_id);
                f_tenantid_listener_callback(f_tenant_id);
            }
        }
        else
        {
            IRIS_LOG_MIL(("[TENANT]NIT is having valid Tenantid[%s] Notifying Clients",f_tenant_id));
            f_tenantid_listener_callback(f_tenant_id);
        }
    }
    else
    {
        IRIS_LOG_ERROR(("[TENANT]TenantidChangeListener is not yet registered"));
    }
#endif
}

static char * IRIS_MPL_DATA_GetTenantTypeString(IRIS_MPL_TENANT_TYPE tenant_type)
{
    char *return_string=NULL;
    switch(tenant_type)
    {
        case IRIS_MPL_TENANT_TYPE_DEVELOPEMENT:
            return_string = "DEV_TENANT";
            break;
        case IRIS_MPL_TENANT_TYPE_INTEGRATION:
            return_string = "INTEGRATION_TENANT";
            break;
        case IRIS_MPL_TENANT_TYPE_PRODUCTION:
            return_string = "PRODUCTION_TENANT";
            break;
        default:
            return_string = "PRODUCTION_TENANT";
    }
    return return_string;
}

static char * IRIS_MPL_DATA_GetPrefixKwordFromTenantType(IRIS_MPL_TENANT_TYPE tenant_type)
{
    char *return_string=NULL;
    switch(tenant_type)
    {
        case IRIS_MPL_TENANT_TYPE_DEVELOPEMENT:
            return_string = "DEV";
            break;
        case IRIS_MPL_TENANT_TYPE_INTEGRATION:
            return_string = "INT";
            break;
        case IRIS_MPL_TENANT_TYPE_PRODUCTION:
            return_string = "PROD";
            break;
        default:
            return_string = "PROD";
    }
    return return_string;
}
static void IRIS_MPL_Set_NIT_WaitTimer(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    /* Set only if not already set as this might be called for VIDEO and AUDIO */
    if (TIMER_HANDLE_INVALID == f_nit_wait_timer_handle)
    {
        ret_stat = IRIS_IMPL_UTIL_SetTimeout(IRIS_MPL_NIT_Wait_Timer_CB,
                                       NULL,
                                       (f_nit_wait_time*IRIS_MILLI_IN_SECONDS),
                                       &f_nit_wait_timer_handle);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_UTIL_SetTimeout() FAILED status:%x", ret_stat));
        }
        else
        {
            IRIS_LOG_MIL(("[TENANT]Timer Set for %u secs Hdl:%x",f_nit_wait_time,f_nit_wait_timer_handle));
        }
    }
}

static void IRIS_MPL_Cancel_NIT_WaitTimer(void)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    if (TIMER_HANDLE_INVALID != f_nit_wait_timer_handle)
    {
        IRIS_LOG_MIL(("[TENANT]Cancelling Timer :%x",f_nit_wait_timer_handle));
        ret_stat = IRIS_IMPL_ClearTimeout(f_nit_wait_timer_handle);

        if(IRIS_IMPL_STATUS_OK != ret_stat)
        {
            IRIS_LOG_ERROR(("IRIS_IMPL_ClearTimeout() FAILED status:%x", ret_stat));
        }

        f_nit_wait_timer_handle = TIMER_HANDLE_INVALID;
    }
}

/*---------------------------------------------------------------------------*/
static void IRIS_MPL_NIT_Wait_Timer_CB(TIMER_HANDLE timer_handle,
                                                    void *p_user_data)
{
    f_nit_wait_timer_handle = TIMER_HANDLE_INVALID;
    IRIS_LOG_MIL(("[TENANT]Timer Timedout Validate Tenant and Notify"));
    IRIS_IMPL_UTIL_PostEvent(E_IRIS_IMPL_EVENT_CLASS_VALIDATE_TENANT_AND_NOTIFY, NULL,0);
}

static IRIS_MPL_TENANT_TYPE IRIS_MPL_GetTenantTypeForNIT_TenantId(char *p_tenant_id)
{
    int result = 0;

    IRIS_MPL_TENANT_TYPE return_tenant_type= IRIS_MPL_TENANT_TYPE_LAST;

    if((EOK == strcmp_s(f_tenant_info[IRIS_MPL_TENANT_TYPE_PRODUCTION].tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,p_tenant_id, &result) && (result == 0)))
    {
        return_tenant_type = IRIS_MPL_TENANT_TYPE_PRODUCTION;
    }
    else if((EOK == strcmp_s(f_tenant_info[IRIS_MPL_TENANT_TYPE_INTEGRATION].tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,p_tenant_id, &result) && (result == 0)))
    {
        return_tenant_type = IRIS_MPL_TENANT_TYPE_INTEGRATION;
    }
    else if((EOK == strcmp_s(f_tenant_info[IRIS_MPL_TENANT_TYPE_DEVELOPEMENT].tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,p_tenant_id, &result) && (result == 0)))
    {
        return_tenant_type = IRIS_MPL_TENANT_TYPE_DEVELOPEMENT;
    }
    return return_tenant_type;
}

static void IRIS_MPL_ParseAndDetectTenantIdChange(void)
{
    int result = 0;

    IRIS_LOG_MIL(("[TENANT]TenantId From NIT is[%s] ",f_NIT_shadow_tenant_id));

    /*If timer is active then */
    /*Check whether timer is active*/
    if(f_nit_wait_timer_handle != TIMER_HANDLE_INVALID)
    {

        IRIS_LOG_MIL(("[TENANT]Timer is still active"));

        /*Check whether NIT has valid tenant id*/
        if((EOK == strcmp_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
        {
            IRIS_LOG_MIL(("[TENANT]Tenant id in NIT is not valid"));
        }
        else
        {
            strcpy_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_NIT_shadow_tenant_id);
            strcpy_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,"");

            /*Update tenant id is retrieved from NIT*/
            f_isTenantFromNIT = TRUE;
        }
    }
    else
    {
        /*Timer can be inactive in below cases
         *1.Register tenant listener might not get called
         *2.May be this is second NIT update
         *3.Timer is timed out and NIT received after wait time
         */

        /*Check whether NIT has valid tenant id*/
        if((EOK == strcmp_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
        {
            IRIS_LOG_MIL(("[TENANT]Tenant id in NIT is not valid"));
        }
        else
        {
            f_isTenantFromNIT = TRUE;

            if((EOK == strcmp_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,"", &result) && (result == 0)))
            {
                strcpy_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_NIT_shadow_tenant_id);
                strcpy_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,"");
                if(NULL != f_tenantid_listener_callback)
                {
                    IRIS_LOG_MIL(("[TENANT]New Tenantid[%s] found in NIT Notifying Listener",f_tenant_id));
                    f_tenantid_listener_callback(f_tenant_id);
                }
            }
            else if((EOK == strcmp_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN ,f_NIT_shadow_tenant_id, &result) && (result == 0)))
            {
                /*If old and new tenant id is same then no need to anything just reset the shadow to be filled in next iteration*/
                strcpy_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,"");
            }
            else
            {
                /*If old and new tenant id is diff */
                strcpy_s(f_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,f_NIT_shadow_tenant_id);
                strcpy_s(f_NIT_shadow_tenant_id,IRIS_IMPL_MAX_TENANT_NAME_LEN,"");

                if(NULL != f_tenantid_listener_callback)
                {
                    IRIS_LOG_MIL(("[TENANT]New Tenantid[%s] found in NIT Notifying Listener",f_tenant_id));
                    f_tenantid_listener_callback(f_tenant_id);
                }
            }
        }
    }
}
#endif

