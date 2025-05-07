/*******************************************************************************
*           Copyright (c) 2023       : Synamedia                              *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in Synamedia pvt Ltd        *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file cloud_logger_client_interanl.h
*   \brief  Internal header file for cloud logger client  component. It has
*           all the data structures and functions of cloud logger client that 
*           can be used inside of cloud logger client
*
*   \module name cloud_logger_client
*   \author : Krishna Kishore
*
*******************************************************************************/

#ifndef _CLOUD_LOGGER_CLIENT_INTERNAL
#define _CLOUD_LOGGER_CLIENT_INTERNAL

/*! @file cloud_logger_client-internal.h
*  @brief  Internal header file for cloud logger.
*
*  It provides all the internal data structures and interfaces of cloud logger client.
*/

/*check if the compiler is of C++*/
#ifdef __cplusplus
extern "C" {
#endif

/* Cloud Logger Client Memory Pool configuration parameters */
#define CLOUD_LOGGING_MEM_POOL_NAME            ("CLOUD_LOGGING_POOL")
#define CLOUD_LOGGING_MEM_POOL_FLAG            (0u)
#define CLOUD_LOGGING_MEM_POOL_SIZE            (10u*1024u)     /* 10 KB */

/* Cloud Logger Client name registered with NWS */
#define CLOUD_LOGGING_CLIENT_NAME   ("CLLOG")

/* EMM sub-action type */
typedef enum _CLOUD_LOGGING_EMM_SUB_ACTION_TYPE
{
    CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_SEND_LOG_TO_CLOUD = (0x01),
    CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_CONTROL = (0x02),
    CLOUD_LOGGING_EMM_SUB_ACTION_TYPE_LOG_LEVEL_CONTROL = (0x03)
} CLOUD_LOGGING_EMM_SUB_ACTION_TYPE;

/* Send Log to Cloud EMM payload */
typedef struct _CLOUD_LOGGING_EMM_LOG_TO_CLOUD_PARAMS
{
    ULONG report_before_time;
}CLOUD_LOGGING_EMM_LOG_TO_CLOUD_PARAMS;

/* Bit position for each of the control fields */
typedef enum _CLOUD_LOGGING_CONTROL_FIELDS
{
    CLOUD_LOGGING_CONTROL_TIME_TO_LIVE                       = (0x001), /*0000 0000 0001 */
    CLOUD_LOGGING_CONTROL_LOGGING_ENABLED                    = (0x002), /*0000 0000 0010 */
    CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_ENABLED          = (0x004), /*0000 0000 0100 */
    CLOUD_LOGGING_CONTROL_PERIODIC_LOG_PUSH_INTERVAL         = (0x008), /*0000 0000 1000 */
    CLOUD_LOGGING_CONTROL_PERSISTENCE_ENABLED                = (0x010), /*0000 0001 0000 */
    CLOUD_LOGGING_CONTROL_CRASH_REPORTING_ENABLED            = (0x020), /*0000 0010 0000 */
    CLOUD_LOGGING_CONTROL_HANG_REPORTING_ENABLED             = (0x040), /*0000 0100 0000 */
    CLOUD_LOGGING_CONTROL_SCENARIO_FAILURE_REPORTING_ENABLED = (0x080), /*0000 1000 0000 */
    CLOUD_LOGGING_CONTROL_SCENARIO_FLAGS                     = (0x100), /*0001 0000 0000 */
    CLOUD_LOGGING_CONTROL_AUTO_FAILURE_DETECTION_INTERVAL    = (0x200)  /*0010 0000 0000 */
}CLOUD_LOGGING_CONTROL_FIELDS;

/* Log Control Parameters EMM payload */
typedef struct _CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS
{
    ULONG time_to_live;
    UBYTE logging_enabled; /* upto this its mandatary payload from. Below ones are optional fields */
    UBYTE periodic_log_push_enabled;
    ULONG periodic_log_push_interval;
    UBYTE persistence_enabled;
    UBYTE crash_reporting_enabled;
    UBYTE hang_reporting_enabled;
    UBYTE scenario_failure_reporting_enabled;
    ULONG scenario_flags;
    ULONG auto_failure_detection_interval;
    ULONG fields_updated; /* Bit mask for fields updated through payload received, not part of EMM payload. */
}CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS;

/* Log Level Control Parameters EMM payload */
typedef struct _CLOUD_LOGGING_EMM_LOG_LEVEL_CONTROL_PARAMS
{
    ULONG reserved;
}CLOUD_LOGGING_EMM_LOG_LEVEL_CONTROL_PARAMS;

/* Full EMM payload */
typedef struct _CLOUD_LOGGING_EMM_PAYLOAD
{
  CLOUD_LOGGING_EMM_SUB_ACTION_TYPE sub_action_type;
  union {
  CLOUD_LOGGING_EMM_LOG_TO_CLOUD_PARAMS log_to_cloud_params;
  CLOUD_LOGGING_EMM_LOG_CONTROL_PARAMS   log_control_params;
  CLOUD_LOGGING_EMM_LOG_LEVEL_CONTROL_PARAMS log_level_control_params;
  }cloud_logging_emm_data;
}CLOUD_LOGGING_EMM_PAYLOAD;

/******************************************************************************
*  Function Name : ClougloggerClient_Malloc
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [IN] size, the size of memory to be allocated
*  @return   void * pointer to the Memory allocated
******************************************************************************/
void *ClougloggerClient_Malloc(uint32_t size);

/******************************************************************************
*  Function Name : CloudloggerClient_Free
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [IN] ptr, the pointer of memory to be freed
*  @return    SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS CloudloggerClient_Free(void *ptr);

/******************************************************************************
*  Function Name : CloudloggerClient_CtxInfo
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [OUT] msg, the Info message
*  @return    int
******************************************************************************/
int CloudloggerClient_CtxInfo(char *msg);

/******************************************************************************
*  Function Name : CloudloggerClient_CtxError
*****************************************************************************/
/*!
*  @brief    This function is registered as callback function for SYSTEMUTIL_CTX_ContextCreate
*  @param:   [OUT] msg, the error message
*  @return    int
******************************************************************************/
int CloudloggerClient_CtxError(char *msg);


#ifdef __cplusplus /*check if the compiler is of C++*/
}
#endif

#endif /* CLOUD_LOGGER_CLIENT_INTERNAL */

