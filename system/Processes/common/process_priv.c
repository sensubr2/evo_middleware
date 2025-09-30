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
*  File Name           :  main.c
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

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdint.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <pwd.h>

#include "type.h"
#include "errno.h"
#include "xprivs.h"
#ifdef MIGRATE_OWNER
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "safe_types.h"
#include "safe_lib.h"
#include "safec_str_lib.h"
#include "process.h"
#endif /* MIGRATE_OWNER */
/*****************************************************************************
 Defines
 ****************************************************************************/
#define PROCESS_DBG_INFO(x)
#define PROCESS_DBG_ERROR(x)

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
void APIProcessSetPrivilege(char *tagname);

#ifdef MIGRATE_OWNER

#define USER_MIGRATE_CONFIG_FILE_NAME "usermigrate.cfg"
#define MIGRATE_CONFIG_CONFIG_SECTION_ID "MIGRATE_CONFIG"
#define MAX_NO_OF_PORT_ARGS (4)

void APIProcessMigrateOwner(char *tagname);

static void ProcessOwnFiles(char * username, uid_t pw_uid, gid_t pw_gid)
{
    char *str_parsed = NULL;
    char *context = NULL;
    char key[4*MAX_IPC_NAME_LENGTH];
    char value[MAX_NO_OF_PORT_ARGS*MAX_IPC_NAME_LENGTH];
    uint32_t bufferlen = 0;
    rsize_t filelist_size = 0;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;

    status = SYSTEMCONFIG_OpenFile(USER_MIGRATE_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        PROCESS_DBG_ERROR(("Can't Open %s configuration file \n", USER_MIGRATE_CONFIG_FILE_NAME));
        return;
    }

    /*Get filenames whose ownership needs to be migrated*/
    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PORT_FILES", username );
    bufferlen = MAX_NO_OF_PORT_ARGS * MAX_IPC_NAME_LENGTH;
    status = SYSTEMCONFIG_GetStringValue( cfg_file,(const char *)MIGRATE_CONFIG_CONFIG_SECTION_ID,
            (const char *)key, &bufferlen,(char *)value);

    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        PROCESS_DBG_ERROR(("Can't Read PORT_FILES \n"));
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
        return;
    }
    filelist_size = bufferlen + 1;
    str_parsed = strtok_s ( value, &filelist_size, ",", &context );
    while ( str_parsed != NULL )
    {
        if ( -1
                == ( chown ( str_parsed,
                                pw_uid,
                                pw_gid ) ) )
        {
            perror ( "chown" );
            PROCESS_DBG_INFO(( "chown failed: %s -> %d:%d\n", str_parsed, pw_uid, pw_gid ));
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            return;

        }
        else
        {
            PROCESS_DBG_INFO(( "chown success: %s -> %d:%d\n", str_parsed, pw_uid, pw_gid ));
        }
        str_parsed = strtok_s ( NULL, &filelist_size, ",", &context );
    }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);
    return;
}
/*******************************************************************************
 *  Function Name : APIProcessMigrateOwner
 *  Description   : Changes ownership of the files based on the given privilege
 *                  configuration string read from process.cfg
 *  Parameters    : [in] tagname - Privilege string configured in process.cfg
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void APIProcessMigrateOwner(char *tagname)
{
    /* Handle user permission porting of persistent files */
    /* Get the user name of the process*/
    char *username_end;
    char user_name [ MAX_IPC_NAME_LENGTH ];

    if ( !tagname  )
        return;

    /* Get the user name */
    username_end = strstr ( tagname, "," );
    strncpy_s ( user_name, MAX_IPC_NAME_LENGTH, tagname, ( username_end - tagname ) );
    user_name [ username_end - tagname ] = '\0';
    username_end++;
    PROCESS_DBG_INFO (( "tagname user_name = %s\n", user_name )) ;

    struct passwd *pwd1 = NULL;
    if ( NULL != ( pwd1 = getpwnam ( user_name ) ) )
    {
        /* Change ownership of the listed files */
       PROCESS_DBG_INFO(( "uid = %d: gid=%d\n", pwd1->pw_uid, pwd1->pw_gid ));
       ProcessOwnFiles(user_name, pwd1->pw_uid, pwd1->pw_gid);
    }
    else
    {
        perror ( "getpwnam" );
    }
    return;
}
#endif /*MIGRATE_OWNER*/
/*******************************************************************************
 *  Function Name : APIProcessSetPrivilege
 *  Description   : Set the process restriction based on the given privilege
 *                  configuration string read from process.cfg
 *  Parameters    : [in] tagname - Privilege string configured in process.cfg
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void APIProcessSetPrivilege(char *tagname)
{
    int32_t ret;
    ULONG   privileges;
    char    user_name[32];
    char    group_name[32];
    char    privilege_name[4*32];
    char    *username_end;
    char    *groupname_end;
    char    *tmpprivilege;
    char    *tmpprivilege_end;

    if(!tagname)
        return;

    /* Get the user name */
    username_end = strstr(tagname, "," );
 /* For fixing Warning Type - [-Wtraditional-conversion] */
#ifdef ENABLE_LP64_SUPPORT
    strncpy( user_name, tagname, (size_t)(username_end - tagname));
#else
    strncpy( user_name, tagname, (username_end - tagname));
#endif
    user_name[(username_end - tagname)] = '\0';

    username_end++;
    groupname_end = strstr(username_end, "," );
#ifdef ENABLE_LP64_SUPPORT
    strncpy( group_name, username_end, (size_t)(groupname_end - username_end));
#else
    strncpy( group_name, username_end, (groupname_end - username_end));
#endif
    group_name[(groupname_end - username_end)] = '\0';

    groupname_end++;

    strcpy( privilege_name, groupname_end);

    PROCESS_DBG_INFO(("User Name         : %s ", user_name));
    PROCESS_DBG_INFO(("Group Name        : %s ", group_name));
    PROCESS_DBG_INFO(("Privilegae value  : %s ", privilege_name));

    /* based on the privilage name get the privilage value */
    tmpprivilege = privilege_name;
    privileges = 0;
    while(tmpprivilege)
    {
        tmpprivilege_end = strstr(tmpprivilege, "|");
        PROCESS_DBG_INFO(("Privilegae value  : %s ", tmpprivilege_end));

        if( !(strncmp(tmpprivilege, "NETWORK", strlen("NETWORK"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_NETWORK set"));
            privileges |= XPRIV_CAP_NETWORK;
        }
        else if( !(strncmp(tmpprivilege, "DISK", strlen("DISK"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_DISK set"));
            privileges |= XPRIV_CAP_DISK;
        }
        else if( !(strncmp(tmpprivilege, "TIME", strlen("TIME"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_TIME set"));
            privileges |= XPRIV_CAP_TIME;
        }
        else if( !(strncmp(tmpprivilege, "SCHEDULING", strlen("SCHEDULING"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_SCHEDULING set"));
            privileges |= XPRIV_CAP_SCHEDULING;
        }
        else if( !(strncmp(tmpprivilege, "USB", strlen("USB"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_USB set"));
            privileges |= XPRIV_CAP_USB;
        }
        else if( !(strncmp(tmpprivilege, "POWER", strlen("POWER"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_POWER set"));
            privileges |= XPRIV_CAP_POWER;
        }
#if 0
        else if( !(strncmp(tmpprivilege, "CHROOT", strlen("CHROOT"))) )
        {
            PROCESS_DBG_INFO(("Privilegae value  : XPRIV_CAP_CHROOT set"));
            privileges |= XPRIV_CAP_CHROOT; /* 0x00000020 */
        }
#endif /* 0 */

        if(tmpprivilege_end)
        {
            tmpprivilege = tmpprivilege_end+1;
        }
        else
        {
            break;
        }
    }
    PROCESS_DBG_INFO(("Privilage Value   : 0x%X ",privileges ));

    ret = xprivs_switch_user((const char*)user_name, (const char*)group_name);
    if (ret != 0)
    {
        PROCESS_DBG_ERROR(("StartUp_SetPrivilege: user switch failed reason %d", errno));
    }
    else
    {
        PROCESS_DBG_INFO(("StartUp_SetPrivilege: xprivs_switch_user success user name %s", user_name ));
    }

    ret = xprivs_set_privileges(privileges);
    if (ret != 0)
    {
        PROCESS_DBG_ERROR(("StartUp_SetPrivilege: set privilege failed reason %d", errno));
    }
    else
    {
        PROCESS_DBG_INFO(("StartUp_SetPrivilege: xprivs_set_privileges success" ));
    }
}

