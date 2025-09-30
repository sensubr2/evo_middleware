/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider Memory manager
*  Task/Module Name    : DP
*  File Name           : dp_mem.h
*  Author              : Naveen
*  Originated          : 22-Apr-2015
*
*  Description         :

******************************************************************************/
#ifndef DP_MEM_H_
#define DP_MEM_H_

#ifdef __cplusplus
extern  "C"
{
#endif

#define CONFIG_FILE                             "vwss.cfg"
#define DP_CONFIG_FILE                          "dpa.cfg"

/* content path in the request */
#define DP_GET_CONTENT_REQUEST_CMD_PREFIX       "/cmdc/content"

/* Default config values in case it's not part of dpa.cfg file */
#define DP_DEFAULT_BROADCASTER_NAME             "cisco"
#define DP_MAX_BROADCASTER_NAME_LEN             (32U)
#define DP_DEFAULT_CONTENT_RESULT_COUNT         (30U)
#define DP_DEFAULT_SERVICE_RESULT_COUNT         (30U)
#define DP_DEFAULT_PPS_RESULT_COUNT             (30U)

/* Default config values - restriction on query parameters
   Note: these values are not part of dpa.cfg file */
#define DP_MAX_SERVICELIST_PARAM_IN_QUERY       (15U)
#define DP_MAX_INSTANCELIST_PARAM_IN_QUERY      (15U)
#define DP_MAX_CONTENT_IDS_SUPPORTED            (15U)

/* contendId & contentInstanceId stored as opaque string */
#define DP_MAX_CONTENT_ID_LENGTH                (64)
#define DP_MAX_CONTENT_INSTANCE_ID_LENGTH       (64)

/*To validate integer value like count, skipIndex, genre, type*/
#define DP_MAX_INTEGER_PARAM_VALUE_LENGTH       (3)
#define DP_MAX_INTEGER_RANGE_PARAM_VALUE        (255)


/*!
 * Structure to hold config parameters
 * read from vwss config file
 */
typedef struct _dp_legacy_generic_config_params
{
    uint32_t    default_content_res_count;
    uint32_t    default_service_res_count;
    uint32_t    default_pps_res_count;
    uint32_t    broadcaster_name_len;
    char        broadcaster_name[DP_MAX_BROADCASTER_NAME_LEN];
} DP_LEGACY_GENERIC_CONFIG_PARAM;

/* external reference variables */
extern THREADPOOL_API_POOLHANDLE g_dp_threadpool_handle;
extern DP_LEGACY_GENERIC_CONFIG_PARAM dp_legacy_generic_config;

/******************************************************************************
 *  Function Name : DPA_CFG_ThreadPoolInit
 *****************************************************************************/
 /*!
 *  \brief          This function is used to init the threadpool.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_CFG_ThreadPoolInit(void);

/******************************************************************************
 *  Function Name : DPA_CFG_MemPoolInit
 *****************************************************************************/
 /*!
 *  \brief          This function is used to create a memory pool.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_CFG_MemPoolInit(void);

/******************************************************************************
 *  Function Name : DPA_CFG_MemPoolDestroy
 *****************************************************************************/
 /*!
 *  \brief          This function is used to destroy memory pool created.
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_CFG_MemPoolDestroy(void);


/******************************************************************************
 *  Function Name : DPA_CFG_ClientConfigInit
 *****************************************************************************/
 /*!
 *  \brief          This function is used to extract client configurations
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/


SYSTEM_STATUS DPA_CFG_ClientConfigInit(void);


/******************************************************************************
 *  Function Name : DPA_Malloc
 *****************************************************************************/
 /*!
 *  \brief          This function used alloc memory from memory pool
 *
 *  \param[IN]      size of memory needed
 *
 *  \param[OUT]     None
 *
 *  \return         allocated pointer
 *
 *  \pre            None
 *
 *  \post           None
 *
 *****************************************************************************/
void * DPA_Malloc(size_t size);

/******************************************************************************
 *  Function Name : DPA_Free
 *****************************************************************************/
 /*!
 *  \brief          This function used to free the allocated memory from the
 *                  memory pool
 *
 *  \param[IN]      allocated pointer
 *
 *  \param[OUT]     None
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
void DPA_Free(void * pointer);

#ifdef __cplusplus
}
#endif

#endif /*DP_MEM_H_*/

