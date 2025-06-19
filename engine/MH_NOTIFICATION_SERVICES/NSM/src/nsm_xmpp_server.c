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
*  File Name           : nsm_xmpp_server.c
*  Author              : Abhay/Surendra
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendra/Abhay     $$Date:   Aug 03 2015 $
*
******************************************************************************/


/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/un.h>
#include <fcntl.h>
#include <signal.h>
#include <netdb.h>
#include <sys/reboot.h>

#include "type.h"
#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "process.h"
#include "tms.h"
#include "nsm.h"
#include "nsm_utils.h"
#include "nsm_xmpp_server.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Structure and Enums
 ****************************************************************************/

 /*****************************************************************************
 Global static variables
 ****************************************************************************/
extern uint8_t f_nsm_logging_id;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/

 /*****************************************************************************
 Function Defintion
 ****************************************************************************/
NSM_STATUS NSM_XMPP_SERVER_CreateXMPPAccount(XMPP_ACCOUNT_INFO *account_info, TMS_CLIENT_DEVICE_TYPE device_type)
{
    NSM_STATUS ret_status   = NSM_STATUS_ERROR;
    NSM_PROSODYCTL_CMD_PARAMS prosodyctl_command;

    NSM_DBG_FN_ENTRY("NSM_XMPP_SERVER_CreateXMPPAccount");
    if(account_info != NULL)
    {
       if((account_info->jabber_id != NULL) && (account_info->password != NULL))
       {
           prosodyctl_command.device_type = device_type;
           strncpy(prosodyctl_command.jabber_id, (char *)account_info->jabber_id, MAX_XMPP_CREDEITIAL_LENGTH);
           strncpy(prosodyctl_command.password, (char *)account_info->password, MAX_XMPP_CREDEITIAL_LENGTH);
           NSM_DBG_INFO(("NSM_XMPP_SERVER_CreateXMPPAccount JabberID[%s] Password [%s] Device Type [%d]",prosodyctl_command.jabber_id,prosodyctl_command.password, prosodyctl_command.device_type));
           ret_status = NSM_Prosodyctl_Cmd(NSM_CMD_ADDUSER, &prosodyctl_command);
       }
       else
       {
           ret_status = NSM_STATUS_INVALID_PARAMETER;
           NSM_DBG_ERROR(("NSM_XMPP_SERVER_CreateXMPPAccount - Invalid Parameter"));
       }
    }
    else
    {
       ret_status = NSM_STATUS_INVALID_PARAMETER;
       NSM_DBG_ERROR(("NSM_XMPP_SERVER_CreateXMPPAccount - Invalid Parameter"));
    }
    NSM_DBG_FN_EXIT("NSM_XMPP_SERVER_CreateXMPPAccount");
    return ret_status;
}

NSM_STATUS NSM_XMPP_SERVER_DeleteXMPPAccount(XMPP_ACCOUNT_INFO *account_info)
{
    NSM_STATUS ret_status   = NSM_STATUS_ERROR;
    NSM_PROSODYCTL_CMD_PARAMS prosodyctl_command;

    NSM_DBG_FN_ENTRY("NSM_XMPP_SERVER_DeleteXMPPAccount");
    if(account_info != NULL)
    {
       if(account_info->jabber_id != NULL)
       {
           strncpy(prosodyctl_command.jabber_id, (char *)account_info->jabber_id, MAX_XMPP_CREDEITIAL_LENGTH);
           NSM_DBG_INFO(("NSM_XMPP_SERVER_DeleteXMPPAccount JabberID[%s] ",prosodyctl_command.jabber_id));
           ret_status = NSM_Prosodyctl_Cmd(NSM_CMD_DELUSER, &prosodyctl_command);
       }
       else
       {
           ret_status = NSM_STATUS_INVALID_PARAMETER;
           NSM_DBG_ERROR(("NSM_XMPP_SERVER_DeleteXMPPAccount - Invalid Parameter"));
       }
    }
    else
    {
       ret_status = NSM_STATUS_INVALID_PARAMETER;
       NSM_DBG_ERROR(("NSM_XMPP_SERVER_DeleteXMPPAccount - Invalid Parameter"));
    }
    NSM_DBG_FN_EXIT("NSM_XMPP_SERVER_DeleteXMPPAccount");
    return ret_status;
}

NSM_STATUS NSM_XMPP_SERVER_UpdateDomainInfo(uint8_t *ip_str)
{
    NSM_STATUS ret_status   = NSM_STATUS_ERROR;

    NSM_DBG_FN_ENTRY("NSM_XMPP_SERVER_UpdateDomainInfo");
    if(ip_str != NULL)
    {
       /* Delete all accounts which were created earlier */
       NSM_DeleteAccountFolder();
       ret_status = NSM_UpdateProsodyConfigFile(NSM_UPDATE_VIRTUALHOST, ip_str);
       ret_status |= NSM_UpdateProsodyConfigFile(NSM_UPDATE_PUBSUB_COMPONENT, ip_str);
       NSM_DBG_INFO(("NSM_XMPP_SERVER_UpdateDomainInfo IP[%s], Return status[%d]",ip_str,ret_status));
    }
    else
    {
       ret_status = NSM_STATUS_INVALID_PARAMETER;
       NSM_DBG_ERROR(("NSM_XMPP_SERVER_UpdateDomainInfo - Invalid Parameter"));
    }
    NSM_DBG_FN_EXIT("NSM_XMPP_SERVER_UpdateDomainInfo");
    return ret_status;
}
