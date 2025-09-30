/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : Startup Process
* Task/Module Name :
* File Name        : st_process_jail.c
* Author           : Saravanan KR
* Description      : Jail the un-trusted process
*
***********************************************************************/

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
#include <string.h>
#include <err.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/mount.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemalarm.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */

#include "process.h"
#include "processhndl.h"
#include "st_process_jail.h"
#include "apiipc.h"

#define MAX_DEVICE_PATH_LENGTH                       (128)
#define MAX_SECTION_NAME_LENGTH                      (50)
#define PROCESS_JAIL_RESOURCE_COUNT_SECTION_ID       "RESOURCE_COUNT"
#define PROCESS_JAIL_DEFAULT_MODE_SECTION_ID         "DEFAULT_MODE"
#define JAIL_CMD_BUFFER_LEN    (256)
#define JAIL_CFG_FILE_NAME_LEN (24)
#define MAX_PERMISSION_MODE_LENGTH             (5)

/*****************************************************************************
 Enums
 ****************************************************************************/
typedef enum _JAIL_MOUNT_TYPE_
{
    MOUNT_TYPE_MOUNT,
    MOUNT_TYPE_LINK,
    MOUNT_TYPE_CREATE,
    MOUNT_TYPE_NONE
}JAIL_MOUNT_TYPE;


typedef enum _RESOURCE_TYPE_
{
    RESOURCE_TYPE_DEVICE,
    RESOURCE_TYPE_FILE,
    RESOURCE_TYPE_DIRECTORY,
    RESOURCE_TYPE_NONE
}RESOURCE_TYPE;

/*****************************************************************************
 Structure
 ****************************************************************************/
typedef struct _RESOURCE_
{
    RESOURCE_TYPE type;
    char src_path[MAX_DEVICE_PATH_LENGTH];
    char dst_path[MAX_DEVICE_PATH_LENGTH];
    JAIL_MOUNT_TYPE nfs_mount_type;
    JAIL_MOUNT_TYPE rootfs_mount_type;
    int permission;
    int owner_id;
    int group_id;
}RESOURCE;

typedef struct _RESOURCE_LIST_
{
    uint32_t num_of_device;
    uint32_t num_of_file;
    uint32_t num_of_directory;
    RESOURCE* resource_list;
}RESOURCE_LIST;

extern DIAG_LOG_uiSegmentId_t g_STARTUP_segment;

static RESOURCE_LIST f_resources_to_jail;

static int MakeDirPath(char* path, int mode, int owner_id, int group_id);
static int LinkToJailDirectory(RESOURCE* resource, char* jail_root);
static int CreateEmptyFileToMount(char* file_path);
static int MountToJailDirectory(RESOURCE* resource, char* jail_root);
static int ChangeDirToJailRoot(char* dir_name, char* root_path);
static int CreateJailResource(RESOURCE* resource, char* jail_root);
static void GetConfigFileName(const char* proc_name, char* cfg_file);
static void PopulateProcessJailConfig(const char* cfg_file_name);
static SYSTEM_STATUS ReadResourceInfo(SYSTEMCONFIG_HANDLE cfg_file_handle, char* section, RESOURCE* resource);
#ifdef ENABLE_PI_IMAGE_BUILD
static void CreateJailForRootFsMount(char* jail_root);
#else
static void CreateJailForNFSMount(char* jail_root);
#endif /* ENABLE_PI_IMAGE_BUILD */

pid_t StartUp_SpawnInJail(ST_PROCESS_INFO *procinfo, char *args[])
{
    char cfg_file_name[JAIL_CFG_FILE_NAME_LEN];
    int ret;
    pid_t cpid;
    mode_t default_umask = umask(0);

    STARTUP_DBG_FN_ENTRY("StartUp_SpawnInJail");

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
    GetConfigFileName((const char*)procinfo->proc_name, cfg_file_name);
#else
    GetConfigFileName(procinfo->proc_name, cfg_file_name);
#endif
    PopulateProcessJailConfig(cfg_file_name);

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
#ifdef ENABLE_PI_IMAGE_BUILD
    CreateJailForRootFsMount((char*)procinfo->proc_jail_root);
#else
    CreateJailForNFSMount((char*)procinfo->proc_jail_root);
#endif /* ENABLE_PI_IMAGE_BUILD */
#else
#ifdef ENABLE_PI_IMAGE_BUILD
    CreateJailForRootFsMount(procinfo->proc_jail_root);
#else
    CreateJailForNFSMount(procinfo->proc_jail_root);
#endif /* ENABLE_PI_IMAGE_BUILD */
#endif /* ENABLE_LP64_SUPPORT */

    // restore default mask
    umask(default_umask);

    cpid = fork();

    if (cpid < 0)
    {
        STARTUP_DBG_ERROR(("fork failed."));
    }

    if (cpid == 0)
    {
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
      if (ChangeDirToJailRoot(args[3], (char*)procinfo->proc_jail_root) == 0)
#else
      if (ChangeDirToJailRoot(args[3], procinfo->proc_jail_root) == 0)
#endif	  	
      {
         STARTUP_DBG_INFO(("**** Spawing Process. %s ****", args[0]));
         ret = execvp(args[0], args);
         STARTUP_DBG_INFO(("After execvp Ret:%d, errno:%d - %s", ret, errno, strerror(errno)));
      }
    }

    STARTUP_DBG_FN_EXIT(cpid);
    return cpid;
}

#ifdef ENABLE_PI_IMAGE_BUILD
static void CreateJailForRootFsMount(char* jail_root)
{
    int len = 0;
    int idx = 0;

    len = f_resources_to_jail.num_of_device + f_resources_to_jail.num_of_directory + f_resources_to_jail.num_of_file;

    for (idx = 0; idx < len; idx++)
    {
        if (f_resources_to_jail.resource_list[idx].rootfs_mount_type == MOUNT_TYPE_LINK)
        {
            LinkToJailDirectory(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else if (f_resources_to_jail.resource_list[idx].rootfs_mount_type == MOUNT_TYPE_MOUNT)
        {
            MountToJailDirectory(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else if (f_resources_to_jail.resource_list[idx].rootfs_mount_type == MOUNT_TYPE_CREATE)
        {
            CreateJailResource(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else
        {
            STARTUP_DBG_ERROR(("Invalid Device link type [%d]", f_resources_to_jail.resource_list[idx].rootfs_mount_type));
        }
    }
}
#else
static void CreateJailForNFSMount(char* jail_root)
{
    int len = 0;
    int idx = 0;

    STARTUP_DBG_FN_ENTRY("CreateJailForNFSMount");
	
    len = f_resources_to_jail.num_of_device + f_resources_to_jail.num_of_directory + f_resources_to_jail.num_of_file;

    for (idx = 0; idx < len; idx++)
    {
        if (f_resources_to_jail.resource_list[idx].nfs_mount_type == MOUNT_TYPE_LINK)
        {
            LinkToJailDirectory(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else if (f_resources_to_jail.resource_list[idx].nfs_mount_type == MOUNT_TYPE_MOUNT)
        {
            MountToJailDirectory(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else if (f_resources_to_jail.resource_list[idx].nfs_mount_type == MOUNT_TYPE_CREATE)
        {
            CreateJailResource(&f_resources_to_jail.resource_list[idx], jail_root);
        }
        else
        {
            STARTUP_DBG_ERROR(("Invalid Device link type [%d]", f_resources_to_jail.resource_list[idx].nfs_mount_type));
        }
    }
}
#endif /* ENABLE_PI_IMAGE_BUILD */

static void GetConfigFileName(const char* proc_name, char* cfg_file)
{
    int i = 0;
    while(proc_name[i])
    {
        cfg_file[i] = tolower(proc_name[i]);
        i++;
    }
    cfg_file[i] = '\0';
    strcat(cfg_file, "_jail.cfg");
}

static SYSTEM_STATUS ReadResourceInfo(SYSTEMCONFIG_HANDLE cfg_file_handle, char* section, RESOURCE* resource)
{
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    uint32_t            keyvalue = 0;
    uint32_t            bufferlen = MAX_DEVICE_PATH_LENGTH;
    char                str_permission[MAX_PERMISSION_MODE_LENGTH] = {0};
    
    STARTUP_DBG_FN_ENTRY("ReadResourceInfo"); 
    status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                              section,
                                              "SRC_PATH",
                                              &bufferlen,
                                              &resource->src_path[0]);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        STARTUP_DBG_ERROR(("Can't Read Device Source path"));
        return status;
    }

    bufferlen = MAX_DEVICE_PATH_LENGTH;
    status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                              section,
                                              "DST_PATH",
                                              &bufferlen,
                                              &resource->dst_path[0]);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        STARTUP_DBG_ERROR(("Can't Read Device Destination path"));
        return status;
    }
    
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              section,
                                              "NFS_MOUNT_TYPE",
                                              &keyvalue);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        STARTUP_DBG_ERROR(("Can't Read nfs mount type"));
        return status;
    }

    resource->nfs_mount_type = keyvalue;

    status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              section,
                                              "ROOTFS_MOUNT_TYPE",
                                              &keyvalue);
    if ((SYSTEMCONFIG_STATUS_OK != status))
    {
        STARTUP_DBG_ERROR(("Can't Read rootfs mount type"));
        return status;
    }

    resource->rootfs_mount_type = keyvalue;

    bufferlen = MAX_PERMISSION_MODE_LENGTH;

    status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                              section,
                                              "PERMISSION",
                                              &bufferlen,
                                              str_permission);
    if (SYSTEMCONFIG_STATUS_OK == status)
    {
        resource->permission = strtol(str_permission, NULL, 8);
    }
    else if (SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND == status)
    {
        bufferlen = MAX_PERMISSION_MODE_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                  PROCESS_JAIL_DEFAULT_MODE_SECTION_ID,
                                                  "DEFAULT_PERMISSION",
                                                  &bufferlen,
                                                  str_permission);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("Can't Read Permission Value"));
            return status;
        }
        resource->permission = strtol(str_permission, NULL, 8);
    }
    else
    {
        STARTUP_DBG_ERROR(("Can't Read Permission Value"));
        return status;
    }

    status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              section,
                                              "OWNER_ID",
                                              &keyvalue);
    if (SYSTEMCONFIG_STATUS_OK == status)
    {
        resource->owner_id = keyvalue;
    }
    else if (SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND == status)
    {
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                  PROCESS_JAIL_DEFAULT_MODE_SECTION_ID,
                                                  "DEFAULT_OWNER_ID",
                                                  &keyvalue);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("Can't Read Owner ID Value"));
            return status;
        }
        resource->owner_id = keyvalue;
    }
    else
    {
        STARTUP_DBG_ERROR(("Can't Read Owner ID Value"));
        return status;
    }

    status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              section,
                                              "GROUP_ID",
                                              &keyvalue);
    if (SYSTEMCONFIG_STATUS_OK == status)
    {
        resource->group_id = keyvalue;
    }
    else if (SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND == status)
    {
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                  PROCESS_JAIL_DEFAULT_MODE_SECTION_ID,
                                                  "DEFAULT_GROUP_ID",
                                                  &keyvalue);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("Can't Read Group ID Value"));
            return status;
        }
        resource->group_id = keyvalue;
    }
    else
    {
        STARTUP_DBG_ERROR(("Can't Read Group ID Value"));
        return status;
    }
    
    return status;
}

static void PopulateProcessJailConfig(const char* cfg_file_name)
{
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file_handle;
    char                section[MAX_SECTION_NAME_LENGTH];
    uint32_t            keyvalue;
    uint32_t            resource_count = 0;
    int32_t             count = 0;

    STARTUP_DBG_FN_ENTRY("PopulateProcessJailConfig");
    do
    {
        status = SYSTEMCONFIG_OpenFile(cfg_file_name, &cfg_file_handle);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("Can't Open %s configuration file", cfg_file_name));
            return;
        }
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              PROCESS_JAIL_RESOURCE_COUNT_SECTION_ID,
                                              "DEVICE_COUNT",
                                              &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK != status))
        {
            STARTUP_DBG_ERROR(("Can't Read Device Count from %s", cfg_file_name));
            break;
        }

        f_resources_to_jail.num_of_device = keyvalue;
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              PROCESS_JAIL_RESOURCE_COUNT_SECTION_ID,
                                              "FILE_COUNT",
                                              &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK != status))
        {
            STARTUP_DBG_ERROR(("Can't Read File Count from %s", cfg_file_name));
            break;
        }
        f_resources_to_jail.num_of_file = keyvalue;
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                              PROCESS_JAIL_RESOURCE_COUNT_SECTION_ID,
                                              "DIRECTORY_COUNT",
                                              &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK != status))
        {
            STARTUP_DBG_ERROR(("Can't Read Directory Count from %s", cfg_file_name));
            break;
        }
        f_resources_to_jail.num_of_directory = keyvalue;
        f_resources_to_jail.resource_list = malloc(sizeof(RESOURCE) * (f_resources_to_jail.num_of_device +
                                             f_resources_to_jail.num_of_file + f_resources_to_jail.num_of_directory));
        if(f_resources_to_jail.resource_list)
        {
            for(count=0; count < f_resources_to_jail.num_of_directory; count++)
            {
                snprintf(section, MAX_SECTION_NAME_LENGTH, "DIRECTORY_%d", count);
                f_resources_to_jail.resource_list[resource_count].type = RESOURCE_TYPE_DIRECTORY;
                status = ReadResourceInfo(cfg_file_handle, section, &f_resources_to_jail.resource_list[resource_count]);

                if ((SYSTEMCONFIG_STATUS_OK != status))
                {
                    STARTUP_DBG_ERROR(("Can't Read config info of %s", section));
                    break;
                }
                resource_count++;
            }
            for(count=0; count < f_resources_to_jail.num_of_device; count++)
            {
                snprintf(section, MAX_SECTION_NAME_LENGTH, "DEVICE_%d", count);
                f_resources_to_jail.resource_list[resource_count].type = RESOURCE_TYPE_DEVICE;
                status = ReadResourceInfo(cfg_file_handle, section, &f_resources_to_jail.resource_list[resource_count]);

                if ((SYSTEMCONFIG_STATUS_OK != status))
                {
                    STARTUP_DBG_ERROR(("Can't Read config info of %s", section));
                    break;
                }
                resource_count++;
            }
            for(count=0; count < f_resources_to_jail.num_of_file; count++)
            {
                snprintf(section, MAX_SECTION_NAME_LENGTH, "FILE_%d", count);
                f_resources_to_jail.resource_list[resource_count].type = RESOURCE_TYPE_FILE;
                status = ReadResourceInfo(cfg_file_handle, section, &f_resources_to_jail.resource_list[resource_count]);

                if ((SYSTEMCONFIG_STATUS_OK != status))
                {
                    STARTUP_DBG_ERROR(("Can't Read config info of %s", section));
                    break;
                }
                resource_count++;
            }
        }
        else
        {
            STARTUP_DBG_ERROR(("Can't Allocate memory for resource list"));
        }

        if ((SYSTEMCONFIG_STATUS_OK != status))
        {
            STARTUP_DBG_ERROR(("Can't Read process jail config info from %s successfully", cfg_file_name));
            if(f_resources_to_jail.resource_list)
            {
                free(f_resources_to_jail.resource_list);
            }
        }
    } while(FALSE);
}

static int MakeDirPath(char* path, int mode, int owner_id, int group_id)
{
    int slash_count = 0;
    char check_path[JAIL_CMD_BUFFER_LEN];
    int ret = 0;
    int fd;
 
    STARTUP_DBG_FN_ENTRY("MakeDirPath"); 
    do
    {
        slash_count++;
        if ((path[slash_count] == '/') || (path[slash_count] == '\0'))
        {
            strncpy(check_path, path, slash_count);
            check_path[slash_count] = '\0';

            fd = open(check_path, O_RDONLY);
            if (fd < 0)
            {
                ret = mkdir(check_path, mode);
                chown (check_path, owner_id, group_id);
            }
            else
            {
                STARTUP_DBG_INFO(("Dir [%s] already exists", check_path));
                close(fd);
            }
            /* TODO; Check if the path is dir or file */
        }
    } while ((ret == 0) && (path[slash_count] != '\0'));

    return ret;
}

static int LinkToJailDirectory(RESOURCE* resource, char* jail_root)
{
    char command[JAIL_CMD_BUFFER_LEN] = {0};
    char* resource_path = resource->dst_path;
 /* For fixing Warning Type - [-Wconversion] */
#ifdef ENABLE_LP64_SUPPORT
    size_t len = strlen(resource_path);
#else
    int len = strlen(resource_path);
#endif
    int ret = 0;

    STARTUP_DBG_FN_ENTRY("LinkToJailDirectory");
    /* Hard links cannot be created for directories */
    if ((resource->type == RESOURCE_TYPE_FILE) || (resource->type == RESOURCE_TYPE_DEVICE))
    {
        while ((resource_path[len] != '/') && (len >= 0))
        {
            len--;
        }
        memset(command, 0, JAIL_CMD_BUFFER_LEN);
        strcpy(command, jail_root);
        strncat(command, resource_path, len);
        STARTUP_DBG_INFO(("Making Dir for path[%s]", command));
        ret = MakeDirPath(command, resource->permission, resource->owner_id, resource->group_id);
        if (ret == 0)
        {
            memset(command, 0, JAIL_CMD_BUFFER_LEN);
            strcpy(command, jail_root);
            strcat(command, resource->dst_path);
            ret = link(resource->src_path, command);
            STARTUP_DBG_INFO(("Creating Link from [%s] to [%s] errno[%d]", resource->src_path, command, (ret==-1)? errno : ret));
            ret = chmod(command, resource->permission);
            STARTUP_DBG_INFO(("Changing Permission to [%s] Mode in Oct<%o> errno[%d]", command, resource->permission, (ret==-1)? errno : ret ));
            ret = chown(command, resource->owner_id, resource->group_id);
            STARTUP_DBG_INFO(("Changing Owner Permission to [%s] Owner Id<%d> Group Id<%d> errno[%d]", command, resource->owner_id, resource->group_id, (ret==-1)? errno : ret ));
        }
        else
        {
            STARTUP_DBG_ERROR(("Creating directory failed for path [%s]!!!", command));
        }
    }
    else
    {
        STARTUP_DBG_FATAL(("Hard link is not supported for directory: %s", resource->src_path));
        ret = -1;
    }

    return ret;
}

static int CreateEmptyFileToMount(char* file_path)
{
    int ret = -1;
    FILE* file_ptr = NULL;
    int fd;
    
    STARTUP_DBG_FN_ENTRY("CreateEmptyFileToMount"); 
    fd = open(file_path, O_RDONLY);
    if (fd < 0)
    {
        file_ptr = fopen(file_path, "w");
        if (NULL != file_ptr)
        {
            fclose(file_ptr);
            ret = 0;
        }
    }
    else
    {
        STARTUP_DBG_INFO(("File [%s] already exists", file_path));
        close(fd);
        ret = 0;
    }
    return ret;
}

static int MountToJailDirectory(RESOURCE* resource, char* jail_root)
{
    char command[JAIL_CMD_BUFFER_LEN] = {0};
    char* resource_path = resource->dst_path;
 /* For fixing Warning Type - [-Wconversion] */
#ifdef ENABLE_LP64_SUPPORT
    size_t len = strlen(resource_path);
#else
    int len = strlen(resource_path);
#endif
    int ret = -1;

    STARTUP_DBG_FN_ENTRY("MountToJailDirectory");
    if ((resource->type == RESOURCE_TYPE_FILE) || (resource->type == RESOURCE_TYPE_DEVICE))
    {
        while ((resource_path[len] != '/') && (len >= 0))
        {
            len--;
        }
    }
    memset(command, 0, JAIL_CMD_BUFFER_LEN);
    strcpy(command, jail_root);
    strncat(command, resource_path, len);
    STARTUP_DBG_INFO(("Making Dir for path[%s]", command));
    ret = MakeDirPath(command, resource->permission, resource->owner_id, resource->group_id);

    if ((resource->type == RESOURCE_TYPE_FILE) || (resource->type == RESOURCE_TYPE_DEVICE))
    {
        memset(command, 0, JAIL_CMD_BUFFER_LEN);
        strcpy(command, jail_root);
        strcat(command, resource_path);
        STARTUP_DBG_INFO(("Create empty file to mount[%s]", command));
        ret = CreateEmptyFileToMount(command);
    }

    if(ret == 0)
    {
        memset(command, 0, JAIL_CMD_BUFFER_LEN);
        strcpy(command, jail_root);
        strcat(command, resource->dst_path);
        ret = mount(resource->src_path, command, NULL, MS_BIND, NULL);
        STARTUP_DBG_INFO(("Mounting src[%s] dst[%s] errno[%d]", resource->src_path, command, (ret==-1)? errno : ret));
        ret = chmod(command, resource->permission);
        STARTUP_DBG_INFO(("Changing Permission to [%s] Mode in Oct<%o> errno[%d]", command, resource->permission, (ret==-1)? errno : ret ));
        ret = chown(command, resource->owner_id, resource->group_id);
        STARTUP_DBG_INFO(("Changing Owner Permission to [%s] Owner Id<%d> Group Id<%d> errno[%d]", command, resource->owner_id, resource->group_id, (ret==-1)? errno : ret ));
    }

    return ret;
}

static int CreateJailResource(RESOURCE* resource, char* jail_root)
{
    char command[JAIL_CMD_BUFFER_LEN] = {0};
    char* resource_path = resource->dst_path;
 /* For fixing Warning Type - [-Wconversion] */
#ifdef ENABLE_LP64_SUPPORT
    size_t len = strlen(resource_path);
#else
    int len = strlen(resource_path);
#endif
    int ret = -1;

    STARTUP_DBG_FN_ENTRY("CreateJailResource");
    if ((resource->type == RESOURCE_TYPE_FILE) || (resource->type == RESOURCE_TYPE_DEVICE))
    {
        while ((resource_path[len] != '/') && (len >= 0))
        {
            len--;
        }
    }

    memset(command, 0, JAIL_CMD_BUFFER_LEN);
    strcpy(command, jail_root);
    strncat(command, resource_path, len);
    STARTUP_DBG_INFO(("Making Dir for path[%s]", command));
    ret = MakeDirPath(command, resource->permission, resource->owner_id, resource->group_id);

    if ((resource->type == RESOURCE_TYPE_FILE) || (resource->type == RESOURCE_TYPE_DEVICE))
    {
        memset(command, 0, JAIL_CMD_BUFFER_LEN);
        strcpy(command, jail_root);
        strcat(command, resource_path);
        STARTUP_DBG_INFO(("Create empty file to mount[%s]", command));
        CreateEmptyFileToMount(command);
    }

    STARTUP_DBG_INFO(("Creating src[%s] dst[%s] Mode <%d> errno[%d]", resource->src_path, command, resource->permission, (ret==-1)? errno : ret));

    return ret;
}

static int ChangeDirToJailRoot(char* dir_name, char* jail_root_path)
{
    int ret = -1;
    char* exe_path = &dir_name[1];

    STARTUP_DBG_FN_ENTRY("ChangeDirToJailRoot");
    if(chdir(jail_root_path) == -1)
    {
        STARTUP_DBG_FATAL(("chdir(%s) failed - %s", jail_root_path, strerror (errno)));
    }
    else if (chroot(jail_root_path) == -1)
    {
        STARTUP_DBG_FATAL(("chroot(%s) failed - %s", jail_root_path, strerror (errno)));
    }
    else if(chdir(exe_path) == -1)
    {
        STARTUP_DBG_FATAL(("chdir(%s) failed - %s", exe_path, strerror (errno)));
    }
    else
    {
        ret = 0;
        STARTUP_DBG_INFO(("chroot(%s) is success", jail_root_path));
    }

    return ret;
}

