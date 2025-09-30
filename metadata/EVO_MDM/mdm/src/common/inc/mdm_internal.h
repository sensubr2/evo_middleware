/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Internal MDM Defines
*  File Name            : mdm_internal.h
*  Author               : Pooja S
*  Originated           : 22/09/11
*
*  Description          :  Internal MDM Defines
*
*******************************************************************************/
#ifndef __INC_MDM_INTERNAL__
#define __INC_MDM_INTERNAL__

/*! \file mdm_internal.h
 *  \brief  Internal header file for MDM component. It provides all the
 *          exposed data structures and interfaces from mdm.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*lint -e717*/ /* To remove do...while(false); PC lint Warning */
/*lint -e830*/ /* To remove PC warning for the Function which got called
                 from other Modules(CMCs) */

/******************************************************************************
##############################################################
#                                 Defines of MDM.                             #
##############################################################
******************************************************************************/

#define MDM_MAX_POOL_NAME_LEN         (4U)

#define MDM_CONFIG_FILE               "mdm.cfg"

/* Component Name for Diag Logs */
#define MDM_COMPONENT_NAME           ("MDME")
#define MDM_NON_ONDEMAND_FEATURE     ("MDM_NON_ONDEMAND_FEATURE")
#define MDM_FEATURE_CONFIG           ("MDM_FEATURE_CONFIG")
#define MDM_RICHUI_ENABLED           ("MDM_RICHUI_ENABLED")
#define MDM_MRDVR_ENABLED            ("MDM_MRDVR_ENABLED")
#define MDM_PCDB_ENABLED             ("MDM_PCDB_ENABLED")
#define MDM_CACHE_ENABLED            ("MDM_CACHE_ENABLED")
#define MDM_SUBSCRIBER_TYPE          ("MDM_SUBSCRIBER_TYPE")
#define MDM_ADD_SUFFIX_IN_QUERY      ("MDM_ADD_SUFFIX_IN_QUERY")

/*!
 * Memmory Pool for max requests
 */
#define MDM_MEM_POOL                 ("MDM_POOL")
#define MDM_MEM_POOL_NAME            ("MDM_MEM_POOL_NAME")
#define MDM_MEM_POOL_SIZE            ("MDM_MEM_POOL_SIZE")


#define MDM_UTIL_SECTION_THREAD      ("SYSTEMUTIL_THREAD")
#define MDM_THREAD_NAME              ("MDM_THREAD_NAME")

/*
 * Defines for bootup dir deletion
 */
#define MDM_COMMON_CSN_FEATURE_CONFIG   ("MDM_COMMON_FEATURE_CONFIG")
#define MDM_DEL_DIR_ON_BOOTUP           ("MDM_COMMON_DELDIR_ON_BOOTUP")
#define MDM_COMMON_STORAGE_PATH_HDD     ("hdd")
#define MDM_DELDIR_MAX_PATH_LENGTH      (50)
#define MDM_ROOT_DIRECTORY_PATH         (".")

#if (! (defined (ENABLE_FEATURE_EXT2_SUPPORT) || (defined (ENABLE_FEATURE_EXTx_SUPPORT))))
#define URL_SLASH_CHAR        ("\\")
#else
#define URL_SLASH_CHAR       ("/")
#endif

#define URL_SLASH_CHAR_LINUXFS       ("/")

#define MDM_IF_LOCK()   SYSTEMUTIL_THR_MutexLock(&g_mdm_if_mutex)
#define MDM_IF_UNLOCK() SYSTEMUTIL_THR_MutexUnlock(&g_mdm_if_mutex)
/*Default project will be going without subscriber ID added in query*/
#define MDM_DEFAULT_ADD_SUFFIX_IN_QUERY       (0)

#define MDM_INVALID_SUBSCRIBER_TYPE       (-1)

/*!
 *  \brief  Requested operations was successful.
 *          Except this value, all the other return values are warning
 *          or error.
 */
#define MDM_INT_STATUS_OK                           (0x00000000U)
/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define MDM_INT_STATUS_NOT_OK                       (0x00000001U)
/*!
 *  \brief  There was an unknown error occurred while executing the request.
 */
#define MDM_INT_STATUS_MAX_REQUESTS_REACHED         (0x00000002U)
/*!
 *  \brief  There is an invalid parameter passed to the function.
 */
#define MDM_INT_STATUS_INVALID_PARAM                (0x00000003U)

/*!
 *  \brief  For ERR_OFS_SOCKET_CONNECTION_ERROR, sending TIMEOUT status
 *          to Controller Task to retry for same Object.
 */
#define MDM_INT_STATUS_OBJECT_TIMEOUT               (0x00000004U)

#define MDM_INT_STATUS_CLIENT_MAX_CLIENTS_CREATED   (0x00000005U)

#define MDM_INT_STATUS_DB_READ_OVER                 (0x00000006U)

#define MDM_INT_STATUS_SLOT_ALREADY_EXISTS          (0x00000007U)

#define MDM_INT_STATUS_STORAGE_INACTIVE             (0x00000008U)

#define MDM_INT_STATUS_SOURCE_INACTIVE              (0x00000009U)

#define MDM_INT_STATUS_NON_UPDATABLE_RECORD_DELETED (0x0000000AU)

#define MDM_MAX_CONFIG_LENGTH     (25)
#define MDM_MAX_PAYLOAD_SIZE      (255)
#define MDM_TASK_PEND_FOREVER     (SYSTEMITC_API_PEND_FOREVER)
#define MDM_TASK_PEND_10_MS        10

#define MDM_BITS_IN_UINT          (32)

typedef uint32_t MDM_INT_STATUS;

#define MDM_TNL_MAX_SUFFIX_URL_LENGTH              (32)

#define MDM_MAX_SERVER_PATH_LENGTH                 (256)

/******************************************************************************
##############################################################
#                                 Enum of MDM.                             #
##############################################################
******************************************************************************/

typedef enum _MDM_FEATURE_SUPPORTED_
{
    MDM_FEATURE_START               = 0x00U,
    MDM_FEATURE_THUMBNAIL           = 0x01U,
    MDM_FEATURE_CHANNEL_LOGO        = 0x02U,
    MDM_FEATURE_RICHUI              = 0x04U,
    MDM_FEATURE_MRDVR               = 0x08U,
    MDM_FEATURE_PCDB                = 0x10U,
    MDM_FEATURE_CACHE               = 0x20U,
    MDM_FEATURE_END                 = 0xFFU
}MDM_FEATURE_SUPPORTED;

/******************************************************************************
##############################################################
#                                 Structures of MDM.                             #
##############################################################
******************************************************************************/


typedef struct _MDM_DB_THUMBNAIL_INFO_
{
    char *          asset_id;
    uint32_t        image_type;
    char *          current_url;
    char *          prev_url;
}MDM_DB_THUMBNAIL_INFO;

typedef struct _MDM_DVB_TRIPLET_
{
    uint16_t    orginal_network_id;
    uint16_t    transport_stream_id;
    uint16_t    service_id;
}MDM_DVB_TRIPLET;

typedef enum _MDM_INT_SOURCE_STATUS_
{
    MDM_INT_SOURCE_STATUS_START           = 0U, /*!<  Undefined value      */
    MDM_INT_SOURCE_STATUS_INACTIVE        = 1U, /*!<  SOURCE disconnected  */
    MDM_INT_SOURCE_STATUS_ACTIVE          = 2U, /*!<  SOURCE connected     */
    MDM_INT_SOURCE_STATUS_LAST            = 64U /*!<  Last value           */
} MDM_INT_SOURCE_STATUS;

/******************************************************************************
##############################################################
*                               Extern variable                              *
##############################################################
******************************************************************************/
/* Add MDM internal variables to be externed accross the files */

extern SYSTEMUTIL_THR_Mutex_t   g_mdm_if_mutex;


//#define MDM_MEM_STATISTICS

#ifndef MDM_MEM_STATISTICS
MDM_INT_STATUS MDM_CTRL_AllocateMemory(
                                    uint32_t  size_to_allocate,
                                    void **   mdm_alloc_ptr);

#else

#define MDM_CTRL_AllocateMemory(size_to_allocate,mdm_alloc_ptr) \
        MDM_CTRL_AllocateMemory_Dbg(size_to_allocate,mdm_alloc_ptr,__FILE__,__LINE__)

MDM_INT_STATUS MDM_CTRL_AllocateMemory_Dbg(
                        uint32_t  size_to_allocate,
                        void **   mdm_alloc_ptr,
                        uint8_t*  filename,
                        uint32_t  line_no);

#endif

MDM_INT_STATUS MDM_CTRL_FreeMemory(void * mdm_alloc_ptr);


/******************************************************************************
##############################################################
#                                 Prototypes of MDM.                             #
##############################################################
******************************************************************************/

MDM_INT_STATUS MDM_RMD_OndemandAgentInit(uint32_t feature_enabled_mask);

MDM_INT_STATUS MDM_RMD_ProcessMsg(
                                uint32_t    event,
                                void *      event_payload,
                                uint32_t    payload_size);

/*****************************************************************************
 *  Function Name : MDM_CLIENT_Common_IsSuffixReq
 *****************************************************************************/
 /*!
 *  \brief             This function is to get the flag wether suffix is required to
 *                     add in Query which is defined in mdm.cfg.
 *
 *  \param[in]         none
 *
 *  \return            TRUE/FALSE
 *  *
 *****************************************************************************/

bool MDM_CLIENT_Common_IsSuffixReq(void);
int32_t MDM_CLIENT_Common_GetSubscriberType(void);

void MDM_TNL_AddParamToURI(uint8_t* url);
/* =============== MDM Storage Engine Prototypes ===============*/

MDM_INT_STATUS MDM_CTRL_CreateMutex(void);

MDM_INT_STATUS MDM_CTRL_CreateRMDMutex(void);

MDM_INT_STATUS MDM_CTRL_LockRMDRequestInfoMutex(void);

MDM_INT_STATUS MDM_CTRL_UnlockRMDRequestInfoMutex(void);

MDM_INT_STATUS MDM_CTRL_SetInitStatus(void);

MDM_INT_STATUS MDM_CTRL_CreateMemPool(void);

MDM_INT_STATUS MDM_CTRL_CreateTask(void);

MDM_INT_STATUS MDM_LISTENER_Init(void);

#ifdef __cplusplus
}
#endif




#endif /*! __INC_MDM_INTERNAL__ */

