/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * provision_init.h
  * ============================
  *
  * @Author - Anto Pradiph
  * @Created date - 18-02-2021
  *
  * @brief This file contains the the declarations for provision init module
  */

#ifndef PROV_MGR_INIT_H
#define PROV_MGR_INIT_H


#define PROVISION_MAX_THREAD_NAME_LENGTH         (50)
#define PROVISION_CONFIG_FILE                    "/NDS/config/provision.cfg"

#define PROVISION_CFG_FILE_SECTION_THREAD        "SYSTEMUTIL_THREAD"
#define PROVISION_CFG_FILE_SECTION_MEM           "PROVISION_MEM_POOL"
#define PROVISION_CFG_FILE_SECTION_TIMER         "PROVISION_TIMER"
#define PROVISION_CFG_FILE_SECTION_SERVER_INO    "SERVER_INFO"
#define PROVISION_CFG_FILE_SECTION_MISC_CONFIG   "PROVISION_MISC_CONFIG"
#define PROVISION_CFG_FILE_SECTION_APP_TO_PROV   "APP_TO_PROV_NAME"


#define PROVISION_CFG_FILE_THREAD_NAME           "PROVISION_TASK_NAME"
#define PROVISION_MEM_POOL_NAME                  "PROVISION_MEM"
#define PROVISION_CFG_FILE_MEM_POOL_SIZE         "PROVISION_MEM_POOL_SIZE"
#define PROVISION_CFG_FILE_PROV_URL              "PROVISION_URL"
#define PROVISION_CFG_FILE_CA_CERT_PATH          "PROVISION_CA_CERT_PATH"

#define PROVISION_MAX_URL_LENGTH                 (128)
#define PROVISION_MAX_CA_CERT_PATH_LENGTH        (128)

#define INSRT_FILE_LINE __FILE__,(long)__LINE__ /* Added to avoid warning in debug */

#define DEFAULT_CA_FILE_PATH                                "/NDS/config/SGRoot_Cert.pem"
#define DEFAULT_PROV_TRIGGER_TIMER_VALUE                    (30*60*1000)    /* 30 MINUTES */
#define DEFAULT_PROV_TRIGGER_RETRY_TIMER_VALUE              (180*60*1000)   /* 3 HOURS */
#define DEFAULT_XPROV_ASYNC_CB_TIMER_VALUE                  (500)           /* 500 MSEC */
#define DEFAULT_GET_DRM_RETRY_COUNT_MAX                     (3)
#define DEFAULT_SEND_PROV_STAT_TO_SRVR_RETRY_COUNT_MAX      (3)
#define DEFAULT_XPROV_LIB_THREAD_PRIORITY                   (50)
#define MAX_APP_TO_PROV_NAME_MAPPING                        (10)
#define MAX_APP_NAME_SIZE_FOR_PROVISIONING                  (64)

typedef struct _app_to_prov_name_mapping
{
    UBYTE app_name[MAX_APP_NAME_SIZE_FOR_PROVISIONING];
    UBYTE prov_name[XPROV_NAME_SIZE];
}APP_TO_PROV_NAME_MAPPING;

typedef struct _provision_config
{
    size_t mem_pool_size;
    UBYTE thread_name[PROVISION_MAX_THREAD_NAME_LENGTH];
    ULONG provision_trigger_timeout;
    ULONG provision_retry_timeout;
    ULONG xprov_async_cb_timeout;
    ULONG get_drm_retry_count_max;
    ULONG prov_stat_to_srvr_retry_count_max;
    UBYTE url[PROVISION_MAX_URL_LENGTH];
    UBYTE ca_cert_path[PROVISION_MAX_CA_CERT_PATH_LENGTH];
    ULONG xprov_lib_thread_priority;
    UBYTE app_to_prov_count;
    APP_TO_PROV_NAME_MAPPING app_prov_mapping[MAX_APP_TO_PROV_NAME_MAPPING];
}PROVISION_CONFIG;

typedef ULONG  PROVISION_HANDLE;

/**
 * @brief   Provision_Init invokes the initialization of sub modules
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_Init(void);


/**
 * @brief   Provision_Term releases the resources acquired
 *          during init for graceful termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_Term(void);


/**
 * @brief   Provision_GetEventQueue returns the pointer to the event
 *          queue created for Provision module
 * @param   none
 *
 * @return  pointer to the system itc queue
 */
SYSTEMITC_API_QUEUE* Provision_GetEventQueue(void);

/**
 * @brief   Provision_GetConfigutation returns the pointer to the
 *          configuration created for Provision module
 *
 * @param   none
 *
 * @return  pointer to the provision configuration
 */
PROVISION_CONFIG* Provision_GetConfigutation(void);


/**
 * @brief   Provision_GetProvNameByAppName returns the
 *          prov_name mapped to requested app_name
 *
 * @param   app_name and prov_name
 *
 * @return  PROVISION_STATUS_SUCCESS on success or PROVISION_STATUS_FAILED on failure.
 */
PROVISION_STATUS Provision_GetProvNameByAppName(uint8_t* app_name, uint8_t* prov_name);


/**
 * @brief   Provision_AllocateMem - wrapper for memman allocate API
 *
 * @param   size of memory to be allocated
 *
 * @return  pointer to the allocated memory on success
 *          NULL on failure
 */
void* Provision_AllocateMem(uint32_t size_to_allocate);

/**
 * @brief   Provision_FreeMem - wrapper for memman free API
 *
 * @param   pointer to be freed
 *
 * @return  SYSTEM_STATUS_OK  on Success
 *          SYSTEM_STATUS_NOT_OK  on failure.
 */
SYSTEM_STATUS Provision_FreeMem(void *provision_alloc_ptr);

/**
 * @brief   Provision_ReallocateMem - wrapper for memman re-allocate API
 *
 * @param   pointer to the previously allocated memory
 *          size of memory to be re-allocated
 *
 * @return  pointer to the newly allocated memory on success
 *          NULL on failure
 */
void *Provision_ReallocateMem(void* old_ptr, uint32_t size_to_allocate);

#endif /*PROV_MGR_INIT_H */
