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
*  Project Name        : Cisco NSM(Notification server Manager) Component
*  Task/Module Name    : NSM Component
*  File Name           : nsm_utils.h
*  Author              : Abhay
*  Originated          :
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Abhay     $$Date:   Dec 04 2015 $
*
******************************************************************************/

#ifndef NSM_UTILS_H_
#define NSM_UTILS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define  MAX_NS_PROC_NAME_LEN         32
typedef struct _NS_PROC_INFO
{
    char          ns_proc_path[MAX_NS_PROC_NAME_LEN];
    char          ns_exec_name[MAX_NS_PROC_NAME_LEN];
    char          ns_proc_args[MAX_NO_OF_PROCESS_ARGS][MAX_NS_PROC_NAME_LEN];
    uint8_t       ns_no_of_args;
}NS_PROC_INFO;

typedef struct _NSM_PROSODYCTL_CMD_PARAMS_
{
    char  jabber_id[MAX_XMPP_CREDEITIAL_LENGTH];
    char  password[MAX_XMPP_CREDEITIAL_LENGTH];
    TMS_CLIENT_DEVICE_TYPE device_type;
}NSM_PROSODYCTL_CMD_PARAMS;

#define NS_PROCESS_INFO_CONFIG_SECTION_ID     "NS_PROCESS_CONFIG"
#define NS_PROCESS_PATH_KEY_ID                "NS_PROCESS_PATH"
#define NS_PROCESS_ARGS_KEY_ID                "NS_PROCESS_ARGS"

#define PROCESS_CONFIG_FILE_NAME              "process.cfg"

/* Change the "PROSODYCTL_CMDS_Strings" also if this enum is changed */
typedef enum _NSM_PROSODYCTL_CMDS
{
    NSM_CMD_ADDUSER,
    NSM_CMD_DELUSER,
    NSM_CMD_START,
    NSM_CMD_STOP,
    NSM_CMD_RESTART,
    NSM_CMD_RELOAD,
    NSM_CMD_STATUS
}NSM_PROSODYCTL_CMDS;

#define NSM_PROSODY_ADMIN_STRING_KEY               "admins = {"
#define NSM_PROSODY_VIRTUALHOST_STRING_KEY         "VirtualHost \""
#define NSM_PROSODY_PUBSUB_COMPONENT_STRING_KEY    "Component \"pubsub"
#define NSM_PROSODY_VIRTUALHOST_LOCALHOST_STRING_KEY  "localhost"
#ifndef DISABLE_JAILING_FEATURE
#define NSM_PROSODY_LIB_PATH                  "LD_LIBRARY_PATH=/NDS/lib:/NDS/ns_root/libs:${LD_LIBRARY_PATH}" /* Is used only for NFS image */
#else
#define NSM_PROSODY_LIB_PATH                  "LD_LIBRARY_PATH=/NDS/lib:/NDS/libs:${LD_LIBRARY_PATH}" /* Is used only for NFS image */
#endif

#ifndef DISABLE_JAILING_FEATURE
#define NSM_PROSODY_LUA_CPATH                 "LUA_CPATH=/NDS/ns_root/libs/?.so"
#else
#define NSM_PROSODY_LUA_CPATH                 "LUA_CPATH=/NDS/libs/?.so"
#endif

#ifndef NSM_PROSODY_LUA_CFGDIR
#define NSM_PROSODY_LUA_CFGDIR                "PROSODY_CFGDIR=/mnt/flash/XMPPData"
#endif
#ifndef NSM_PROSODY_LUA_DATADIR
#define NSM_PROSODY_LUA_DATADIR               "PROSODY_DATADIR=/mnt/flash/XMPPData"
#endif
#define NSM_PROSODY_PROSODYCTL_STRING         "prosodyctl"

#define NSM_PROSODY_ROOT_PATH                 "/NDS/ns_root"

#define FILE_PATH_BUFFER_LEN             256U

#ifndef XMPPSERVER_DATA_PATH
#define XMPPSERVER_DATA_PATH             "/mnt/flash/XMPPData"
#endif

#define XMPPSERVER_ACCOUNT_FOLDER_NAME   "accounts"
#define XMPPSERVER_LOCALHOST_FOLDER_NAME "localhost"
#define XMPPSERVER_DEFAULT1_FOLDER_NAME  "."
#define XMPPSERVER_DEFAULT2_FOLDER_NAME  ".."

#define NSM_BUFFER_SIZE                  1024U
#ifndef DISABLE_JAILING_FEATURE
#define PROSODY_CFG_SRC_FILE             "/NDS/ns_root/xmppserver/prosody.cfg.lua"
#else
#define PROSODY_CFG_SRC_FILE             "/NDS/xmppserver/prosody.cfg.lua"
#endif
#ifndef PROSODY_CFG_DST_FILE
#define PROSODY_CFG_DST_FILE             "/mnt/flash/XMPPData/prosody.cfg.lua"
#endif
#ifndef PROSODY_CFG_DST_FOLDER
#define PROSODY_CFG_DST_FOLDER           "/mnt/flash/XMPPData"
#endif

typedef enum _NSM_PROSODY_CONFIG_FILE_UPDATE
{
    NSM_UPDATE_ADMIN,
    NSM_UPDATE_VIRTUALHOST,
    NSM_UPDATE_PUBSUB_COMPONENT
}NSM_PROSODY_CONFIG_FILE_UPDATE;

NSM_STATUS NSM_UpdateProsodyConfigFile(NSM_PROSODY_CONFIG_FILE_UPDATE key, uint8_t *ip_str);
NSM_STATUS NSM_Get_Prosody_ProcessInfo(void);
NSM_STATUS NSM_Prosodyctl_Cmd(NSM_PROSODYCTL_CMDS prosody_cmd, NSM_PROSODYCTL_CMD_PARAMS *logininfo);
NSM_STATUS NSM_DeleteAccountFolder(void);
NSM_STATUS NSM_CopyConfigFiles(void);


#ifdef __cplusplus
};
#endif

#endif /* NSM_UTILS_H_ */
