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
*  Task/Module Name    : NSM Process
*  File Name           : nsm_utils.c
*  Author              : Abhay
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Abhay     $$Date:   Nov 23 2015 $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdint.h>
#include <errno.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <fcntl.h>

 /* General includes */
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_common.h"
#include "diag_log.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "tms.h"
#include "nsm.h"
#include "process.h"
#include "nsm_utils.h"


/*****************************************************************************
 Defines
 ****************************************************************************/
#define MAX_LINE_READ_LEN   256
#define MAX_BUFFER_ALLOC    (MAX_LINE_READ_LEN * 20)

/*****************************************************************************
 Global static variables
 ****************************************************************************/
extern uint8_t f_nsm_logging_id;
NS_PROC_INFO  ns_proc_info = {"","",{""}};
static const char *PROSODYCTL_CMDS_Strings[] =
{
    "adduser",
    "deluser",
    "start",
    "stop",
    "restart",
    "reload",
    "status"
};

/*****************************************************************************
 Function definition
 ****************************************************************************/

static NSM_STATUS NSM_UpdateConfigFile(FILE *fileptr, const int8_t *str_to_search, const int8_t *str_to_replace)
{
    int32_t file_len =0, read_pos = 0, write_pos = 0, bytes_left_in_file = 0;
    int16_t line_len = 0, ref_str_len = 0, no_of_bytes = 0;
    char line[MAX_LINE_READ_LEN] = {0, }, left_data_in_file[MAX_BUFFER_ALLOC] = {0, };
    char *str_ptr;

    NSM_DBG_FN_ENTRY("NSM_UpdateConfigFile");
    if((fileptr == NULL) || (str_to_search == NULL) || (str_to_replace == NULL))
    {
       NSM_DBG_ERROR(("NSM_UpdateConfigFile: Wrong Parameter"));
       return NSM_STATUS_INVALID_PARAMETER;
    }

    /* Get the file length */
    fseek(fileptr, 0, SEEK_END);
    file_len = ftell(fileptr);
    fseek(fileptr, 0, SEEK_SET);

    while(!feof(fileptr))
    {
        read_pos = ftell(fileptr);
        if( fgets( line, MAX_LINE_READ_LEN, fileptr ) == NULL )
        {
            break;
        }
        /* Search for the given string */
        str_ptr = strstr((const char *)line, (const char *)str_to_search);
        if(str_ptr != NULL)
        {
            /* If localhost is there, skip it */
            str_ptr = strstr((const char *)line, (const char *)NSM_PROSODY_VIRTUALHOST_LOCALHOST_STRING_KEY);
            if(str_ptr != NULL)
            {
               continue;
            }
            write_pos = ftell(fileptr);
            bytes_left_in_file = file_len - write_pos;
            if(bytes_left_in_file > MAX_BUFFER_ALLOC)
            {
                bytes_left_in_file = MAX_BUFFER_ALLOC;
            }
            bytes_left_in_file = fread(left_data_in_file, sizeof(int8_t), bytes_left_in_file, fileptr);
            fseek(fileptr, read_pos, SEEK_SET);
            fwrite(str_to_replace, sizeof(int8_t), strlen((const char *)str_to_replace),fileptr);
            NSM_DBG_INFO(("NSM_UpdateConfigFile: Got [%s] string - writing [%s]",str_to_search, str_to_replace));
            /* Write the left out content of the file */
            fwrite(left_data_in_file, sizeof(int8_t), bytes_left_in_file, fileptr);
            /* If the IP address is smaller than the reference IP address given; we need to overwrite the file with empty string, so that
                    there are no residual left in the end */
            line_len = strlen((const char *)line);
            ref_str_len= strlen((const char *)str_to_replace);
            if(line_len > ref_str_len)
            {
                no_of_bytes = line_len - ref_str_len;
                NSM_DBG_INFO(("NSM_UpdateConfigFile: line_len [%d] - ref_str_len [%d]",line_len, ref_str_len));
                do
                {
                    fwrite(" ", sizeof(int8_t), sizeof(int8_t), fileptr);
                    no_of_bytes--;
                }while(no_of_bytes);
            }
            return NSM_STATUS_OK;
        }
    }
    NSM_DBG_WARN(("NSM_UpdateConfigFile: Search string missing in File [%s]",str_to_search));
    return NSM_STATUS_OK;
}

NSM_STATUS NSM_UpdateProsodyConfigFile(NSM_PROSODY_CONFIG_FILE_UPDATE key, uint8_t *ip_str)
{
    FILE *fp_src = NULL;
    char  complete_str[MAX_LINE_READ_LEN] = {0, };
    NSM_STATUS status = NSM_STATUS_INVALID_PARAMETER;

    NSM_DBG_FN_ENTRY("NSM_UpdateProsodyConfigFile");
    if(ip_str != NULL)
    {
        NSM_DBG_INFO(("NSM_UpdateProsodyConfigFile: key [%d] string [%s]",key, ip_str));
        fp_src = fopen(PROSODY_CFG_DST_FILE,"r+");
        if (fp_src != NULL)
        {
           switch(key)
           {
             case NSM_UPDATE_ADMIN:
                snprintf(complete_str, MAX_LINE_READ_LEN, "admins = {\"%s\"}\n", ip_str);
                status = NSM_UpdateConfigFile(fp_src, (const int8_t *)NSM_PROSODY_ADMIN_STRING_KEY, (const int8_t *)complete_str);
                break;
             case NSM_UPDATE_VIRTUALHOST:
                snprintf(complete_str, MAX_LINE_READ_LEN, "VirtualHost \"%s\"\n", ip_str);
                status = NSM_UpdateConfigFile(fp_src, (const int8_t *)NSM_PROSODY_VIRTUALHOST_STRING_KEY, (const int8_t *)complete_str);
                break;
             case NSM_UPDATE_PUBSUB_COMPONENT:
                snprintf(complete_str, MAX_LINE_READ_LEN, "Component \"pubsub.%s\" \"pubsub\"\n", ip_str);
                status = NSM_UpdateConfigFile(fp_src, (const int8_t *)NSM_PROSODY_PUBSUB_COMPONENT_STRING_KEY, (const int8_t *)complete_str);
                break;
             default:
               NSM_DBG_ERROR(("NSM_UpdateProsodyConfigFile: wrong Enum - [%d]",key));
               break;
           }
           fclose (fp_src);
        }
        else
        {
           NSM_DBG_ERROR(("NSM_UpdateProsodyConfigFile: Failed to open the source prosody file for reading - [%s]",PROSODY_CFG_DST_FILE));
           status = NSM_STATUS_UNABLE_TO_OPEN_CONFIG_FILE;
        }
    }
    else
    {
        NSM_DBG_ERROR(("NSM_UpdateProsodyConfigFile: NULL string for search"));
    }
    if (status == NSM_STATUS_OK)
    {
        status = NSM_Prosodyctl_Cmd(NSM_CMD_RELOAD, NULL);
    }
    NSM_DBG_FN_EXIT("NSM_UpdateProsodyConfigFile");
    return status;
}

NSM_STATUS NSM_Get_Prosody_ProcessInfo(void)
{
    SYSTEMCONFIG_HANDLE process_cfg_file;
    SYSTEM_STATUS       status = NSM_STATUS_INVALID_PARAMETER;
    char                value[4*MAX_IPC_NAME_LENGTH] = {0,};
    char                dupstr[4*MAX_IPC_NAME_LENGTH];
    char                *strdelim = ",", *strparse = NULL;
    uint32_t            bufferlen = 0, noofargs_count = 0;

    NSM_DBG_FN_ENTRY("NSM_Get_Prosody_ProcessInfo");

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &process_cfg_file);

    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        NSM_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
        return NSM_STATUS_UNABLE_TO_OPEN_CONFIG_FILE;
    }
	do {
     bufferlen = MAX_NS_PROC_NAME_LEN;
     status = SYSTEMCONFIG_GetStringValue( process_cfg_file,NS_PROCESS_INFO_CONFIG_SECTION_ID,
                                          NS_PROCESS_PATH_KEY_ID, &bufferlen,(char *)ns_proc_info.ns_proc_path);
     if( SYSTEMCONFIG_STATUS_OK != status)
     {
        NSM_DBG_ERROR(("Can't Read NS_PROCESS_PATH_KEY_ID [%s] name \n",NS_PROCESS_PATH_KEY_ID));
        status = NSM_STATUS_CONFIG_FILE_PARSE_ERROR;
        break;
     }
     /* Get  process specific arguments */
     bufferlen = 4 * MAX_NS_PROC_NAME_LEN;
     status = SYSTEMCONFIG_GetStringValue( process_cfg_file, NS_PROCESS_INFO_CONFIG_SECTION_ID,
                                          NS_PROCESS_ARGS_KEY_ID, &bufferlen, value);
     if( SYSTEMCONFIG_STATUS_OK == status)
     {
       noofargs_count = 0;
       memset(dupstr, 0x00, sizeof(dupstr));
       strncpy(dupstr, value, bufferlen);
       strparse = strtok(dupstr, strdelim);
       while((strparse != NULL) && (noofargs_count < MAX_NO_OF_PROCESS_ARGS))
       {
           strncpy((char *)ns_proc_info.ns_proc_args[noofargs_count], strparse, MAX_NS_PROC_NAME_LEN);
           NSM_DBG_INFO(("Process Args [%d]  => %s", noofargs_count, ns_proc_info.ns_proc_args[noofargs_count]));
           noofargs_count++;
           strparse = strtok(NULL, strdelim);
       }
       ns_proc_info.ns_no_of_args = noofargs_count;
       snprintf(ns_proc_info.ns_exec_name, MAX_NS_PROC_NAME_LEN, "%s", ns_proc_info.ns_proc_args[0]);
       status = NSM_STATUS_OK;
     }
     NSM_DBG_INFO(("Process Name              => %s",ns_proc_info.ns_proc_path));
     NSM_DBG_INFO(("Process Executable Name   => %s",ns_proc_info.ns_exec_name));
     NSM_DBG_INFO(("Process No Of Args        => %d",ns_proc_info.ns_no_of_args));
    }while(0);

    (void)SYSTEMCONFIG_CloseFile( process_cfg_file );
    NSM_DBG_FN_EXIT("NSM_Get_Prosody_ProcessInfo");
    return status;
}

NSM_STATUS NSM_Prosodyctl_Cmd(NSM_PROSODYCTL_CMDS prosody_cmd, NSM_PROSODYCTL_CMD_PARAMS *logininfo)
{
    NSM_STATUS ret_status    = NSM_STATUS_OK;
    pid_t cpid               = 0;
    int ret                  = -1;
    char tempstr[MAX_LINE_READ_LEN] = {0};
    char *ns_env[] = {NSM_PROSODY_LIB_PATH, NSM_PROSODY_LUA_CPATH, NSM_PROSODY_LUA_CFGDIR, NSM_PROSODY_LUA_DATADIR, (char *)0 };

    NSM_DBG_FN_ENTRY("NSM_Run_NS_Process");
    if((ns_proc_info.ns_proc_path != NULL) && (ns_proc_info.ns_exec_name != NULL) && (ns_proc_info.ns_no_of_args != 0))
    {
        NSM_DBG_INFO(("Proc path name[%s], exec name [%s] Cmd [%d]",ns_proc_info.ns_proc_path,ns_proc_info.ns_exec_name, prosody_cmd));
        cpid = fork();
        if (cpid < 0)
        {
            NSM_DBG_ERROR(("NSM_XMPP_SERVER_CreateXMPPAccount::fork failed errno %d",errno));
            ret_status = NSM_STATUS_UNABLE_TO_RUN_XMPP_SERVER;
        }
        else if(cpid == 0)
        {
#ifndef DISABLE_JAILING_FEATURE
            snprintf(tempstr, MAX_LINE_READ_LEN, "%s/%s", NSM_PROSODY_ROOT_PATH, ns_proc_info.ns_proc_args[3]);
#else
            snprintf(tempstr, MAX_LINE_READ_LEN, "%s", ns_proc_info.ns_proc_args[3]);
#endif
            ret = chdir(tempstr);
            NSM_DBG_INFO(("NSM_XMPP_SERVER_CreateXMPPAccount::chdir[%s], ret %d, errno[%d]", tempstr, ret, errno));
#ifndef DISABLE_JAILING_FEATURE
            snprintf(tempstr, MAX_NS_PROC_NAME_LEN, "%s%s", ns_proc_info.ns_proc_path, ns_proc_info.ns_proc_args[0]);
#else
            snprintf(tempstr, MAX_NS_PROC_NAME_LEN, "%s", ns_proc_info.ns_proc_args[0]);
#endif
            NSM_DBG_INFO(("NSM_XMPP_SERVER_CreateXMPPAccount::execl[%s], Exec name [%s]", tempstr, ns_proc_info.ns_exec_name));
            switch(prosody_cmd)
            {
               case NSM_CMD_ADDUSER:
                   if((logininfo->jabber_id != NULL) && (logininfo->password != NULL))
                   {
                        NSM_DBG_INFO(("NSM_XMPP_SERVER_CreateXMPPAccount Cmd[%s], Jabber Id[%s] Pass [%s] DeviceType {%d]", PROSODYCTL_CMDS_Strings[prosody_cmd], logininfo->jabber_id, logininfo->password,logininfo->device_type));
                        if (logininfo->device_type == DEVICE_TYPE_STB)
                        {
                             /* Update the prosody configuration file also*/
                             ret_status  = NSM_UpdateProsodyConfigFile(NSM_UPDATE_ADMIN, (uint8_t *)logininfo->jabber_id);
                             NSM_DBG_INFO(("NSM_UpdateProsodyConfigFile::NSM_UPDATE_ADMIN ret[%d]",ret_status));
                        }

                        ret = execle(tempstr, ns_proc_info.ns_exec_name, NSM_PROSODY_PROSODYCTL_STRING, PROSODYCTL_CMDS_Strings[prosody_cmd], logininfo->jabber_id, logininfo->password, NULL, ns_env);
                   }
                   break;
               case NSM_CMD_DELUSER:
                   if(logininfo->jabber_id != NULL)
                   {
                        ret = execle(tempstr, ns_proc_info.ns_exec_name, NSM_PROSODY_PROSODYCTL_STRING, PROSODYCTL_CMDS_Strings[prosody_cmd], logininfo->jabber_id, NULL, ns_env);
                   }
                   break;
               case NSM_CMD_START:
               case NSM_CMD_STOP:
               case NSM_CMD_RESTART:
               case NSM_CMD_RELOAD:
               case NSM_CMD_STATUS:
				   ret = execle(tempstr, ns_proc_info.ns_exec_name, NSM_PROSODY_PROSODYCTL_STRING, PROSODYCTL_CMDS_Strings[prosody_cmd], NULL, ns_env);
				   break;
               default:
                   break;
            }

            NSM_DBG_INFO(("NSM_XMPP_SERVER_CreateXMPPAccount::execle:ret[%d],errno[%d]",ret, errno));
        }
        else
        {
            NSM_DBG_INFO(("Prosody process::"));
            wait(&ret);	/* wait till the child process exits */
            NSM_DBG_INFO(("Prosody process:: I Did Wait For You %d",ret));
        }
    }
    else
    {
       ret_status = NSM_STATUS_NS_PROCESS_INFO_NOT_PARSED;
    }
    NSM_DBG_FN_EXIT("NSM_XMPP_SERVER_CreateXMPPAccount");
    return ret_status;
}

static NSM_STATUS NSM_Delete_Files_In_Folder(char *folderNameWithFullPath)
{
    DIR *root_dir = NULL;
    struct dirent *dirent_root = NULL;
    struct stat mystat;
    int return_status = 0;
    NSM_STATUS nsm_ret_status = NSM_STATUS_OK;
    char filepath[FILE_PATH_BUFFER_LEN] = {0,};

    NSM_DBG_FN_ENTRY("NSM_Delete_Files_In_Folder");

    /* Open the accounts folder and delete all the accounts one by one */
    if ((root_dir = opendir(folderNameWithFullPath)) != NULL)
    {
       while ((dirent_root = readdir(root_dir)) != NULL)
       {
          /* Check for the folder name length. */
          if((strlen(dirent_root->d_name) + strlen(folderNameWithFullPath) + 1U) > FILE_PATH_BUFFER_LEN)
                  /* (size of filename) + (sizeof path name) + (null terminator) */
          {
            NSM_DBG_ERROR(("NSM_Delete_Files_In_Folder: Trying to delete a %s/%s, but filename too long, skipping",folderNameWithFullPath,dirent_root->d_name));
            nsm_ret_status = NSM_STATUS_UNABLE_TO_DELETE_ACCOUNT_FOLDER;
            break;
          }
          else
          {
            sprintf(filepath, "%s/%s", folderNameWithFullPath, dirent_root->d_name);
            if (stat(filepath, &mystat) == 0)
            {
               if (S_ISREG(mystat.st_mode))
               {
                  /* Delete all the account files */
                  return_status = unlink(filepath);
                  NSM_DBG_INFO(("NSM_Delete_Files_In_Folder: Got Account details - Delete It :%s", filepath));
                  if(return_status != 0)
                  {
                    NSM_DBG_INFO(("NSM_Delete_Files_In_Folder: File Delete Error Details Return %d Errno %d", return_status, errno));
                    nsm_ret_status = NSM_STATUS_UNABLE_TO_DELETE_ACCOUNT_FOLDER;
                    break;
                  }
               }
            }
          }
       }
       if(nsm_ret_status != NSM_STATUS_UNABLE_TO_DELETE_ACCOUNT_FOLDER)
       {
          /* Delete the account folder also as all the file contents are deleted in the above iteration */
          return_status = rmdir(folderNameWithFullPath);
          NSM_DBG_INFO(("NSM_Delete_Files_In_Folder rmdir[%s] Return %d Errno %d",folderNameWithFullPath,return_status, errno));
        }
     closedir(root_dir);
   }
   NSM_DBG_FN_EXIT("NSM_Delete_Files_In_Folder");
   return nsm_ret_status;
}

NSM_STATUS NSM_DeleteAccountFolder(void)
{
    DIR *dir_root = NULL, *dir_level1 = NULL;
    struct dirent *dirent_root = NULL, *dirent_level1 = NULL;
    char rootpath[FILE_PATH_BUFFER_LEN] = { 0,}, accountfolderpath[FILE_PATH_BUFFER_LEN] = {0,};
    struct stat mystat;
    int return_status = 0;
    NSM_STATUS nsm_ret_status = NSM_STATUS_OK;

    NSM_DBG_FN_ENTRY("NSM_DeleteAccountFolder");

    if ((dir_root = opendir(XMPPSERVER_DATA_PATH)) != NULL)
    {
      while ((dirent_root = readdir(dir_root)) != NULL)
      {
         /* Check for the folder name length. If we cannot store till accounts folder no point of continuing */
         if((strlen(dirent_root->d_name) + strlen(XMPPSERVER_DATA_PATH) + strlen(XMPPSERVER_ACCOUNT_FOLDER_NAME) + 1U) >
           FILE_PATH_BUFFER_LEN) /* (size of filename) + (sizeof path name) + (account foldername) + (null terminator) */
         {
            NSM_DBG_ERROR(("Trying to delete a %s/%s/%s, but filename too long, skipping",XMPPSERVER_DATA_PATH,XMPPSERVER_ACCOUNT_FOLDER_NAME,dirent_root->d_name));
         }
         else
         {
            sprintf(rootpath, "%s/%s", XMPPSERVER_DATA_PATH, dirent_root->d_name);
            NSM_DBG_INFO(("NSM_DeleteAccountFolder: rootpath :%s", rootpath));
            if (stat(rootpath, &mystat) == 0)
            {
               /* Got the Folder; skip hidden and default folders */
               if (S_ISDIR(mystat.st_mode) && (strcmp(dirent_root->d_name, XMPPSERVER_DEFAULT1_FOLDER_NAME))
                    && (strcmp(dirent_root->d_name, XMPPSERVER_DEFAULT2_FOLDER_NAME)) && (strcmp(dirent_root->d_name, XMPPSERVER_LOCALHOST_FOLDER_NAME)))
               {
                  /* Go through all the folders in this path. example accounts, offline, private, etc. */
                  if ((dir_level1 = opendir(rootpath))!=NULL)
                  {
                     while ((dirent_level1 = readdir(dir_level1)) != NULL)
                     {
                         /* Check for the folder name length. If we cannot store till accounts folder no point of continuing */
                         if((strlen(dirent_level1->d_name) + strlen(rootpath) + 1U) >  FILE_PATH_BUFFER_LEN)
                             /* (size of filename) + (sizeof path name) + (null terminator) */
                         {
                              NSM_DBG_ERROR(("Trying to delete a %s/%s, but filename too long, skipping",rootpath, dirent_level1->d_name));
                         }
                         else
                         {
                            /* Got the directory, Delete all the files present here, skip the default folders */
                            sprintf(accountfolderpath, "%s/%s", rootpath, dirent_level1->d_name);
                            if ((strcmp(dirent_level1->d_name, XMPPSERVER_DEFAULT1_FOLDER_NAME))
                                && (strcmp(dirent_level1->d_name, XMPPSERVER_DEFAULT2_FOLDER_NAME)))
                            {
                                NSM_DBG_INFO(("NSM_DeleteAccountFolder: Got root Folder - Call Delete Function :%s", accountfolderpath));
                                nsm_ret_status = NSM_Delete_Files_In_Folder(accountfolderpath);
                            }
                         }
                     }
                     if(nsm_ret_status != NSM_STATUS_UNABLE_TO_DELETE_ACCOUNT_FOLDER)
                     {
                        /* Delete the domain name folder as all the file contents are deleted in the above iteration */
                        return_status = rmdir(rootpath);
                        NSM_DBG_INFO(("NSM_DeleteAccountFolder rmdir[%s] Return %d Errno %d",rootpath,return_status, errno));
                     }
                     closedir(dir_level1);
                  }
               }
            }
         }
      }
      closedir(dir_root);
    }

    NSM_DBG_FN_EXIT("NSM_DeleteAccountFolder");
    return nsm_ret_status;
}

static NSM_STATUS NSM_CreateACopyOfFile(const char *srcfilepath, const char *dstfilepath)
{
    int fd_srcfile = -1, fd_destfile = -1;
    char buf[NSM_BUFFER_SIZE];
    ssize_t size_read;
    NSM_STATUS status = NSM_STATUS_OK;
    uint32_t file_open_write_flag = ((uint32_t)O_WRONLY | (uint32_t)O_CREAT);
    /* Permissions are given to User as well as group for reading & writing */
    mode_t mode = ((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IRGRP  | (uint32_t)S_IWGRP);

    NSM_DBG_FN_ENTRY("NSM_CreateACopyOfFile");

    /* get fd for source file */
    if ( (fd_srcfile = open( srcfilepath, O_RDONLY )) == -1 )
    {
        NSM_DBG_ERROR(("Source[%s] open failed errno[%d]", srcfilepath, errno));
        status = NSM_STATUS_UNABLE_TO_READ_SRC_FILE;
    }
    /* get fd for destination file */
    else if ( (fd_destfile = open ( dstfilepath, file_open_write_flag, mode )) == -1 )
    {
        NSM_DBG_ERROR(("Dest[%s] open failed errno[%d]", dstfilepath, errno));
        /* on error close the source file fd */
        (void) close(fd_srcfile);
        fd_srcfile = -1;
        status = NSM_STATUS_UNABLE_TO_CREATE_DST_FILE;
    }
    else
    {
        /* read data in chunk from the source file */
        while((size_read = read ( fd_srcfile, buf, sizeof(buf))) > 0 )
        {
            char *write_ptr = buf;
            ssize_t written_size;

            do {
                 /* write the data read to the dest file */
                 written_size = write( fd_destfile, write_ptr, size_read );

                 /* update the write ptr and reduce the size read with the data written */
                 if (written_size >= 0)
                 {
                    size_read -= written_size;
                    write_ptr += written_size;
                 }
                 else
                 {
                    /* on error while write return error */
                    NSM_DBG_ERROR(("Write of file [%s] failed errno[%d]", dstfilepath, errno));
                    status = NSM_STATUS_UNABLE_TO_CREATE_DST_FILE;
                    break;
                 }
                 /* continue till all data read are wrttien */
               } while (size_read > 0);

            if ( status == NSM_STATUS_UNABLE_TO_CREATE_DST_FILE )
            {
                break;
            }
        }
        if ( size_read < 0 )
        {
            status = NSM_STATUS_UNABLE_TO_READ_SRC_FILE;
            NSM_DBG_ERROR(("Read of file [%s] failed errno[%d]", srcfilepath, errno));
        }
    }
    /* close the source file handle */
    if (fd_srcfile != -1)
    {
       (void) close ( fd_srcfile );
    }
    /* close the destination file handle */
    if ( fd_destfile != -1 )
    {
       (void) close ( fd_destfile );
    }
    NSM_DBG_FN_EXIT("NSM_CreateACopyOfFile");
    return status;
}

NSM_STATUS NSM_CopyConfigFiles(void)
{
   NSM_STATUS ret_status = NSM_STATUS_OK;
   struct stat stat_info = {0};
   /* Permissions are given to User as well as group for reading & writing */
   mode_t mode = ((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IRGRP  | (uint32_t)S_IWGRP);
   #ifdef FEATURE_PROCESS_PRIVILEGE
   uid_t owner = 0; /* root */
   gid_t group = 10000; /* NDS_MW */
   #endif /* FEATURE_PROCESS_PRIVILEGE */

   NSM_DBG_FN_ENTRY("NSM_CopyConfigFiles");

   if(stat(PROSODY_CFG_DST_FOLDER, &stat_info) == -1)
   {
      if(mkdir(PROSODY_CFG_DST_FOLDER, mode) != -1)
      {
         NSM_DBG_INFO(("NSM_CopyConfigFiles: Folder [%s] created", PROSODY_CFG_DST_FOLDER));
         ret_status = NSM_STATUS_OK;
         chmod(PROSODY_CFG_DST_FOLDER, 00770);
         #ifdef FEATURE_PROCESS_PRIVILEGE
         chown(PROSODY_CFG_DST_FOLDER, owner, group);
         #endif /* FEATURE_PROCESS_PRIVILEGE */
      }
      else
      {
          NSM_DBG_ERROR(("Folder[%s] creation failed errno[%d]", PROSODY_CFG_DST_FOLDER, errno));
          ret_status = NSM_STATUS_UNABLE_TO_CREATE_DST_FILE;
      }
   }
   else
   {
       NSM_DBG_INFO(("NSM_CopyConfigFiles Dst[%s] Folder Exists]",PROSODY_CFG_DST_FOLDER));
       ret_status |= NSM_STATUS_FILE_FOLDER_EXISTS;
   }

   if(stat(PROSODY_CFG_DST_FILE, &stat_info) == -1)
   {
       ret_status |= NSM_CreateACopyOfFile(PROSODY_CFG_SRC_FILE, PROSODY_CFG_DST_FILE);
       chmod(PROSODY_CFG_SRC_FILE, 00660);
       #ifdef FEATURE_PROCESS_PRIVILEGE
       chown(PROSODY_CFG_DST_FILE, owner, group);
       #endif /* FEATURE_PROCESS_PRIVILEGE */
       NSM_DBG_INFO(("NSM_CreateACopyOfFile Return Status %d",ret_status));
   }
   else
   {
       NSM_DBG_INFO(("NSM_CopyConfigFiles Dst[%s] File Exists]",PROSODY_CFG_DST_FILE));
       ret_status |= NSM_STATUS_FILE_FOLDER_EXISTS;
   }

   NSM_DBG_FN_EXIT("NSM_CopyConfigFiles");
   return ret_status;
}

