/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Startup Process
*  Task/Module Name    :
*  File Name           :  process.h
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

#ifndef _PROCESS_CFG_H_
#define _PROCESS_CFG_H_

/*****************************************************************************
 Include
 ****************************************************************************/

/*****************************************************************************
 defines
 ****************************************************************************/
#define MAX_NUM_PROCESSES               10

#define DONT_CARE                       0

#define ON_STARTUP                      0
#define ON_BOOTUP                       1
#define ON_REQUEST                      2
#define ON_BOOTUP_DELAY                 3

#define REBOOT                          1
#define RESTART                         2

#define IPCUTIL_CONFIG_FILENAME                (char *)"ipc.cfg"
#define IPCUTIL_CLIENT_THREAD_CONFIG          "IPCUTIL_CLIENT_THREAD_CONFIG"

#define PROCESS_CONFIG_FILE_NAME              "process.cfg"
#define PROCESS_INFO_CONFIG_SECTION_ID        "PROCESS_INFO"

#define STARTUP_PROCESS_CONFIG_SECTION_ID     "STARTUP_PROCESS_CONFIG"
#define STARTUP_PROCESS_NAME_KEY_ID           "STARTUP_PROCESS_NAME"
#define STARTUP_PROCESS_INTF_KEY_ID           "STARTUP_SERVER_INTERFACE"

#define MW_PROCESS_CONFIG_SECTION_ID          "MW_PROCESS_CONFIG"
#define MW_PROCESS_NAME_KEY_ID                "MW_PROCESS_NAME"
#define MW_PROCESS_APP_ENG_INTF_KEY_ID        "MW_SERVER_APP_ENG_INTERFACE"

#ifdef VERIFIER_AS_SEPARATE_PROCESS
#define MW_PROCESS_CASM_T002_INF_KEY_ID           "MW_SERVER_CASM_T002_INTERFACE"
#define MW_PROCESS_CASM_T008_INF_KEY_ID           "MW_SERVER_CASM_T008_INTERFACE"
#define MW_PROCESS_CASM_T009_INF_KEY_ID           "MW_SERVER_CASM_T009_INTERFACE"
#define MW_PROCESS_CASM_T044_INF_KEY_ID           "MW_SERVER_CASM_T044_INTERFACE"
#define MW_PROCESS_CASM_T060_INF_KEY_ID           "MW_SERVER_CASM_T060_INTERFACE"
#ifdef FEATURE_MASTER_SLAVE
#define MW_PROCESS_DRV_T582_INF_KEY_ID           "MW_SERVER_DRV_T582_INTERFACE"
#endif
#define MW_PROCESS_MDI_XT058_INF_KEY_ID            "MW_SERVER_MDI_XT058_INTERFACE"
#define MW_PROCESS_RECTL_INF_KEY_ID                   "MW_SERVER_RECTL_INTERFACE"
#define MW_PROCESS_IENGINE_T309_INF_KEY_ID       "MW_SERVER_IENGINE_T309_INTERFACE"
#define MW_PROCESS_OFS_INF_KEY_ID                        "MW_SERVER_OFS_INTERFACE"
#define MW_PROCESS_AMS_INF_KEY_ID                       "MW_SERVER_AMS_INTERFACE"
#endif /* VERIFIER_AS_SEPARATE_PROCESS */

#define BROWSER_PROCESS_CONFIG_SECTION_ID     "BROWSER_PROCESS_CONFIG"
#define BROWSER_PROCESS_NAME_KEY_ID           "BROWSER_PROCESS_NAME"

#define NETFLIX_PROCESS_CONFIG_SECTION_ID     "NETFLIX_PROCESS_CONFIG"
#define NETFLIX_PROCESS_NAME_KEY_ID           "NETFLIX_PROCESS_NAME"

#define COBALT_PROCESS_CONFIG_SECTION_ID     "COBALT_PROCESS_CONFIG"
#define COBALT_PROCESS_NAME_KEY_ID           "COBALT_PROCESS_NAME"

#define QT_PROCESS_CONFIG_SECTION_ID          "QT_PROCESS_CONFIG"
#define QT_PROCESS_NAME_KEY_ID                "QT_PROCESS_NAME"

#define DCTAP_PROCESS_CONFIG_SECTION_ID       "DCTAP_PROCESS_CONFIG"
#define DCTAP_PROCESS_NAME_KEY_ID             "DCTAP_PROCESS_NAME"

#define NSCLIENT_PROCESS_CONFIG_SECTION_ID    "NSCLIENT_PROCESS_CONFIG"
#define NSCLIENT_PROCESS_NAME_KEY_ID          "NSCLIENT_PROCESS_NAME"

#define CMAF_PROCESS_CONFIG_SECTION_ID       "CMAF_PROCESS_CONFIG"
#define CMAF_PROCESS_NAME_KEY_ID             "CMAF_PROCESS_NAME"

#define NSM_PROCESS_CONFIG_SECTION_ID         "NSM_PROCESS_CONFIG"
#define NSM_PROCESS_NAME_KEY_ID               "NSM_PROCESS_NAME"
#define NSM_PROCESS_COMP_NAME_KEY_ID          "NSM_SERVER_COMP_NAME"
#define NSM_PROCESS_INTF_KEY_ID               "NSM_SERVER_INTERFACE"
#define NSM_PROCESS_SERVER_VERSION_KEY_ID     "NSM_SERVER_VERSION"

#define PROCESS_MONITOR_CONFIG_TIME_KEY_ID      "PROCESS_MONITOR_TIME"
#define PROCESS_MONITOR_CONFIG_EXIT_CYCLE_ID    "PROCESS_MONITOR_EXIT_CYCLE"
#define PROCESS_MONITOR_SOCKET_ADDR_KEY_ID      "PROCESS_MONITOR_SOCKET_ADDR_START"
#define PROCESS_IPC_WRAPPER_CONFIG_SECTION_ID   "IPC_WRAPPER_CONFIG"

#define RF4CEAPP_PROCESS_CONFIG_SECTION_ID          "RF4CEAPP_PROCESS_CONFIG"
#define RF4CEAPP_PROCESS_NAME_KEY_ID                "RF4CEAPP_PROCESS_NAME"

#ifdef VERIFIER_AS_SEPARATE_PROCESS
#define VERIFIER_PROCESS_NAME_KEY_ID                            "VERIFIER_PROCESS_NAME"
#define VERIFIER_PROCESS_CONFIG_SECTION_ID                 "VERIFIER_PROCESS_CONFIG"
#define VERIFIER_PROCESS_CASM_T002_INF_KEY_ID           "VERIFIER_SERVER_CASM_T002_INTERFACE"
#define VERIFIER_PROCESS_CASM_T008_INF_KEY_ID           "VERIFIER_SERVER_CASM_T008_INTERFACE"
#define VERIFIER_PROCESS_CASM_T009_INF_KEY_ID           "VERIFIER_SERVER_CASM_T009_INTERFACE"
#define VERIFIER_PROCESS_CASM_T044_INF_KEY_ID           "VERIFIER_SERVER_CASM_T044_INTERFACE"
#define VERIFIER_PROCESS_CASM_T060_INF_KEY_ID           "VERIFIER_SERVER_CASM_T060_INTERFACE"
#ifdef FEATURE_MASTER_SLAVE
#define VERIFIER_PROCESS_DRV_T582_INF_KEY_ID           "VERIFIER_SERVER_DRV_T582_INTERFACE"
#endif
#define VERIFIER_PROCESS_MDI_XT058_INF_KEY_ID            "VERIFIER_SERVER_MDI_XT058_INTERFACE"
#define VERIFIER_PROCESS_RECTL_INF_KEY_ID                    "VERIFIER_SERVER_RECTL_INTERFACE"
#define VERIFIER_PROCESS_IENGINE_T309_INF_KEY_ID       "VERIFIER_SERVER_IENGINE_T309_INTERFACE"
#define VERIFIER_PROCESS_OFS_INF_KEY_ID                        "VERIFIER_SERVER_OFS_INTERFACE"
#define VERIFIER_PROCESS_AMS_INF_KEY_ID                       "VERIFIER_SERVER_AMS_INTERFACE"
#define VERIFIER_PROCESS_VR_CONTROL_SERVER_INTF_KEY_ID  "VERIFIER_SERVER_VR_CONTROL_SERVER_INTERFACE"
#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_BUILD_MW_AS_SO)
#define VERIFIER_PROCESS_ANDROID_ARGV {"mor_VR_EVOLUTION", "VERIFIER", "NULL", "/NDS/bin", "NULL"}
#endif /*ENABLE_ANDROID_SUPPORT & ENABLE_BUILD_MW_AS_SO*/
#endif /* VERIFIER_AS_SEPARATE_PROCESS */


#define BT_PROCESS_CONFIG_SECTION_ID          "BT_PROCESS_CONFIG"
#define BT_PROCESS_NAME_KEY_ID                "BT_PROCESS_NAME"
#define BT_SERVER_COMP_NAME_ID                "BT_SERVER_COMP_NAME"
#define BT_PROCESS_MW_INTF_KEY_ID             "BT_SERVER_MW_INTERFACE"
#define BT_SERVER_COMP_INDEX_ID               "BT_SERVER_COMP_NAME_INDEX"

#define FFV_PROCESS_CONFIG_SECTION_ID          "FFV_PROCESS_CONFIG"
#define FFV_PROCESS_NAME_KEY_ID                "FFV_PROCESS_NAME"
#define FFV_SERVER_COMP_NAME_ID                "FFV_SERVER_COMP_NAME"
#define FFV_PROCESS_MW_INTF_KEY_ID             "FFV_SERVER_MW_INTERFACE"
#define FFV_SERVER_COMP_INDEX_ID               "FFV_SERVER_COMP_NAME_INDEX"



#define PROCESS_MONITOR_SOCKET_ADDR_DEFAULT_VALUE    5001

#define PROCESS_MONITOR_SOCKET_ADDRESS        "127.0.0.1"
#define BROWSER_ROOT_PATH_NAME                "browser_root" /*Max length should not exceed (MAX_IPC_NAME_LENGTH-1) */

#define PROCESS_ON_SINGLE_INSTANCE      0
#define PROCESS_ON_MULTI_INSTANCE       1

#define MAX_NO_OF_PROCESS_ARGS  4 /* Maximum number of Process arguments that can be passed from process.cfg file */
#define MAX_NO_OF_DEP_SERVICES  4 /* Maximum number of dependent services that can be passed from process.cfg file */

/*****************************************************************************
 Enumeration
 ****************************************************************************/
typedef enum
{
    PROCESS_TYPE_STARTUP = 0,
    PROCESS_TYPE_SYSTEM,
    PROCESS_TYPE_APPLICATION,
    PROCESS_TYPE_BACKGROUND,
    PROCESS_TYPE_THIRDPARTY
} proctype_t;

typedef enum _tag_process_comm
{
    PROCESS_REQUEST = 0x1000,
    PROCESS_RESPONSE= 0x1001,
    PROCESS_NOTIFICATION   =0x1002
} proccomm_t;

typedef enum
{
    PROCESS_EXIT_SIGNAL_ACTION_IGNORE,
    PROCESS_EXIT_SIGNAL_ACTION_REBOOT,
    PROCESS_EXIT_SIGNAL_ACTION_NOTIFY,
} procexitact_t;


/*****************************************************************************
 Structure
 ****************************************************************************/
typedef struct ST_PROCESS_INFO_
{
    uint8_t                 proc_name[MAX_IPC_NAME_LENGTH];
    uint8_t                 proc_path[MAX_IPC_NAME_LENGTH];
    uint8_t                 crash_log_path[2 * MAX_IPC_NAME_LENGTH];
    uint8_t                 exec_name[MAX_IPC_NAME_LENGTH];
    uint8_t                 server_comp[MAX_IPC_NAME_LENGTH];
    uint8_t                 proc_jail_root[2*MAX_IPC_NAME_LENGTH];
    uint8_t                 proc_args[MAX_NO_OF_PROCESS_ARGS][MAX_IPC_NAME_LENGTH];
    uint8_t                 dep_services[MAX_NO_OF_DEP_SERVICES][MAX_IPC_NAME_LENGTH];
    uint8_t                 no_of_args;
    uint8_t                 no_of_dep_services;
    uint8_t                 start_time;
    uint8_t                 proc_type;
    uint16_t                engine_type;
    uint16_t                content_type;
    uint8_t                 proc_instance;
    uint32_t                server_version;
    uint32_t                process_id;
    uint32_t                notify_procid;
    uint32_t                procexit_action;
    uint32_t                timeout;
    struct ST_PROCESS_INFO_ *next;
} ST_PROCESS_INFO;

typedef struct
{
    uint8_t             NoOfProcInfo;
    ST_PROCESS_INFO     *procinfo;
}ST_PROC_STATIC_INFO;

#endif /* _PROCESS_CFG_H_ */

