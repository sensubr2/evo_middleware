/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cisco NSM(Notification server Manager)
*  Task/Module Name    : NSM Component
*  File Name           : nsm.h
*  Author              : Abhay/Surendra
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendra/Abhay     $$Date:   Aug 03 2015 $
*
******************************************************************************/
#ifndef NSM_H_
#define NSM_H_

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/
#define NSM_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define NSM_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_nsm_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define NSM_DBG_INFO(x)      do {DIAG_LOG_INFO(f_nsm_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define NSM_DBG_WARN(x)      do {DIAG_LOG_WARN(f_nsm_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define NSM_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_nsm_logging_id,x);} while (0)    /**<  Macro for error logging */
#define NSM_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_nsm_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define NSM_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_nsm_logging_id) /**< Macro for function entry logging */
#define NSM_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_nsm_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define NSM_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_nsm_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define NSM_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_nsm_logging_id,x);} while (0)     /**<  Macro for Info logging */

#define MAX_XMPP_CREDEITIAL_LENGTH  100

typedef enum _NSM_IPC_FUNC_ID
{
    NSM_IPC_FUNC_ID_CREATE_ACCOUNT,
    NSM_IPC_FUNC_ID_DELETE_ACCOUNT,
    NSM_IPC_FUNC_ID_UPDATE_DOMAIN_INFO,
    NSM_IPC_FUNC_ID_END /* NSM_IPC_FUNC_ID_END */
    /* Add above the NSM_IPC_FUNC_ID_END ONLY */
}NSM_IPC_FUNC_ID;

typedef struct _XMPP_ACCOUNT_INFO
{
    UBYTE jabber_id[MAX_XMPP_CREDEITIAL_LENGTH];
    UBYTE password[MAX_XMPP_CREDEITIAL_LENGTH];
}XMPP_ACCOUNT_INFO;

typedef enum _NSM_STATUS_
{
    NSM_STATUS_OK,
    NSM_STATUS_UNABLE_TO_OPEN_CONFIG_FILE,
    NSM_STATUS_CONFIG_FILE_PARSE_ERROR,
    NSM_STATUS_INVALID_PARAMETER,
    NSM_STATUS_UNABLE_TO_RUN_XMPP_SERVER,
    NSM_STATUS_UNABLE_TO_DELETE_ACCOUNT_FOLDER,
    NSM_STATUS_NS_PROCESS_INFO_NOT_PARSED,
    NSM_STATUS_UNABLE_TO_READ_SRC_FILE,
    NSM_STATUS_UNABLE_TO_CREATE_DST_FILE,
    NSM_STATUS_FILE_FOLDER_EXISTS,
    NSM_STATUS_ERROR
}NSM_STATUS;

/******************************************** Server Interfaces**********************************************/
SYSTEM_STATUS NSM_SERVER_IPCInit(void);

/******************************************** Client Interfaces**********************************************/
SYSTEM_STATUS NSM_CLIENT_IPCInit(void);

SYSTEM_STATUS NSM_IPCCLIENTTerm(void);
SYSTEM_STATUS NSM_CreateXMPPAccount (XMPP_ACCOUNT_INFO *account_info, TMS_CLIENT_DEVICE_TYPE device_type);
SYSTEM_STATUS NSM_DeleteXMPPAccount (XMPP_ACCOUNT_INFO *account_info);
SYSTEM_STATUS NSM_UpdateXMPPDomainInfo(uint8_t *ip_str);

#ifdef __cplusplus
};
#endif
#endif /* NSM_H_ */
