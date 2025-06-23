/*
Copyright (c) NDS Limited 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef TMS_H_
#define TMS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef TMS_COMP_ID
#define TMS_COMP_ID 104   /*To be verified*/
#endif

#define TMS_IF_ID     (1)

#define TMS_STATUS_OK  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_NONE,   0))
#define TMS_STATUS_NOT_OK  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_SEVERE, 1))
#define TMS_STATUS_NOT_INITIALIZED  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_SEVERE, 2))
#define TMS_STATUS_INVALID_INPUT  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_SEVERE, 3))
#define TMS_STATUS_USER_LIMIT_REACHED  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_SEVERE, 4))
#define TMS_STATUS_PARAMETER_NOT_INITIALIZED  (SYSTEM_MAKE_COMPONENT_STATUS(TMS_COMP_ID, TMS_IF_ID, SEVERITY_SEVERE, 5))



/*****************************************************************************
 Defines
 ****************************************************************************/
#define TMS_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define TMS_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_tms_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define TMS_DBG_INFO(x)      do {DIAG_LOG_INFO(f_tms_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define TMS_DBG_WARN(x)      do {DIAG_LOG_WARN(f_tms_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define TMS_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_tms_logging_id,x);} while (0)    /**<  Macro for error logging */
#define TMS_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_tms_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define TMS_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_tms_logging_id) /**< Macro for function entry logging */
#define TMS_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_tms_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define TMS_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_tms_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define TMS_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_tms_logging_id,x);} while (0)     /**<  Macro for Info logging */

#define TMS_LOGIN_NAME_MAX_SIZE 100
#define TMS_PASSWORD_MAX_SIZE 100

#define TMS_MAX_ACCOUNT_LIST_SIZE 20

#define TMS_MAX_HOST_ID_RANGE 10000
#define TMS_INVALID_HOST_ID (TMS_MAX_HOST_ID_RANGE+1)

typedef struct _tms_client_account_info
{
	unsigned char login_id [TMS_LOGIN_NAME_MAX_SIZE];
	unsigned char password [TMS_PASSWORD_MAX_SIZE];
}TMS_CLIENT_ACCOUNT_INFO;


typedef enum tms_client_device_type {
    DEVICE_TYPE_NONE,
    DEVICE_TYPE_STB
} TMS_CLIENT_DEVICE_TYPE;


SYSTEM_STATUS TMS_Init(void);
SYSTEM_STATUS TMS_CreateAccount(TMS_CLIENT_DEVICE_TYPE Device_type, TMS_CLIENT_ACCOUNT_INFO * client_account);
void TMS_GetHostId(uint16_t * tms_host_id);


#ifdef __cplusplus
};
#endif

#endif /* TMS_H_ */


