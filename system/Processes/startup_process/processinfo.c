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
*  Project Name        :  Process information
*  Task/Module Name    :
*  File Name           :  processinfo.c
*  Author              :
*  Originated          :
*
*  Description         : Populate the configured process information from
*                        process .cfg file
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
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "process.h"
#include "processhndl.h"


/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Structure
 ****************************************************************************/

typedef struct _ST_PROC_EXEC_INFO_
{
    uint32_t            proc_id;
    uint8_t             *exec_name;
    uint8_t             *privilege_name;
    uint32_t            timeout;
    uint8_t             *jail_root_path;
}ST_PROC_EXEC_INFO;

/*****************************************************************************
 Global variables
 ****************************************************************************/
ST_PROC_STATIC_INFO  f_st_proc_info;

#if defined(PROC_EXEC_INFO_DETAILS)
static ST_PROC_EXEC_INFO f_proc_exec_config_details[] = PROC_EXEC_INFO_DETAILS;
#else
#error Project should define executable in defines.mk
#endif /* PROC_EXEC_INFO_DETAILS */

/*****************************************************************************
 External variables
 ****************************************************************************/
extern DIAG_LOG_uiSegmentId_t g_STARTUP_segment;

/*******************************************************************************
 *  Function Name : StartUp_PopulateProcessInfo
 *  Description   : Populate the process info from process.cfg file
 *                  This function can include in all the process.
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void StartUp_PopulateProcessInfo(void)
{
    ST_PROCESS_INFO     *proc_info;
    ST_PROCESS_INFO     *tmpproc_info;
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;

    uint32_t            bufferlen;
    uint32_t            keyvalue;
    int32_t             count = 0;
    int32_t             execinfo_count = 0, noofargs_count = 0, noofdepservices_count = 0;
    char                key[4*MAX_IPC_NAME_LENGTH];
    char                section[4*MAX_IPC_NAME_LENGTH];
    char                value[2*MAX_IPC_NAME_LENGTH + 4];
    char                dupstr[2*MAX_IPC_NAME_LENGTH + 4];
    char                jailrootpath[MAX_IPC_NAME_LENGTH + 4] = {0,};
    char                *strdelim = ",", *strparse = NULL;

    STARTUP_DBG_FN_ENTRY("StartUp_PopulateProcessInfo");

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            STARTUP_DBG_ERROR(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            return;
        }

        /* Read number of process info configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              PROCESS_INFO_CONFIG_SECTION_ID,
                                              "NUMBER_OF_PROCESS",
                                              &keyvalue);
        if ((SYSTEMCONFIG_STATUS_OK != status) || (keyvalue > MAX_NUM_PROCESSES))
        {
            /* If user's priority is valid */
            STARTUP_DBG_ERROR(("Can't Read Number of process configured \n"));
            break;
        }

        f_st_proc_info.NoOfProcInfo = keyvalue;

        STARTUP_DBG_INFO(("%d Number of process configured in process configuration file\n", f_st_proc_info.NoOfProcInfo ));

        for( count=0; count < f_st_proc_info.NoOfProcInfo; count++ )
        {
            proc_info = malloc(sizeof(ST_PROCESS_INFO));
            if(proc_info)
            {
                memset(proc_info, 0x00, sizeof(ST_PROCESS_INFO));

                /* Get process name */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "PROCESS_%d_NAME", count );
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file,(const char *)PROCESS_INFO_CONFIG_SECTION_ID,
                    (const char *)key, &bufferlen,(char *)proc_info->proc_name);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_NAME process name \n"));
                    break;
                }

                snprintf(section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", proc_info->proc_name);

                /* Get process type */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_TYPE", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &keyvalue);

                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ process type Key: %s Section : %s \n", key, section ));
                    break;
                }

                proc_info->proc_type = keyvalue;

                /* Get process ID number */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ID", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &keyvalue);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_IDKey: %s Section : %s \n", key, section ));
                    break;
                }

                proc_info->process_id = keyvalue;

                /* Get process executable name */
                execinfo_count = 0;

                while( execinfo_count < (sizeof(f_proc_exec_config_details)/sizeof(ST_PROC_EXEC_INFO)) )
                {
                    if(f_proc_exec_config_details[execinfo_count].proc_id==proc_info->process_id)
                    {
                        strncpy((char *)proc_info->exec_name,(char *)f_proc_exec_config_details[execinfo_count].exec_name,MAX_IPC_NAME_LENGTH);
                        proc_info->timeout = f_proc_exec_config_details[execinfo_count].timeout;
                        /* if timeout value is not configured as compilation option, then set default timeout as 5ms */
                        if(proc_info->timeout==0)
                            proc_info->timeout = 5000;
                        if(f_proc_exec_config_details[execinfo_count].jail_root_path != NULL)
                        {
                            STARTUP_DBG_INFO(("----------------JAIL Path %s",f_proc_exec_config_details[execinfo_count].jail_root_path));
                            strncpy((char *)jailrootpath, (char *)f_proc_exec_config_details[execinfo_count].jail_root_path, MAX_IPC_NAME_LENGTH);
                        }
                        break;
                    }
                    execinfo_count++;
                }

                /* Get process path name */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_PATH", proc_info->proc_name );
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
                    (const char *)key, &bufferlen, (char *)proc_info->proc_path );
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ proc path Key: %s Section : %s \n", key, section ));
                    break;
                }

                /* Get Optional process dependent services */
                snprintf(key, 2*MAX_IPC_NAME_LENGTH, "%s_PROCESS_DEPENDENT_SERVICES", proc_info->proc_name );
                bufferlen = MAX_NO_OF_DEP_SERVICES * MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
                    (const char *)key, &bufferlen, value);
                if( SYSTEMCONFIG_STATUS_OK == status)
                {
                    STARTUP_DBG_INFO(("Read _PROCESS_DEPENDENT_SERVICES proc path[%d] : %s\n", bufferlen, proc_info->dep_services));
                    noofdepservices_count = 0;
                    strncpy(dupstr, value, MAX_NO_OF_DEP_SERVICES*MAX_IPC_NAME_LENGTH);
                    strparse = strtok(dupstr, strdelim);
                    while((strparse != NULL) && (noofdepservices_count < MAX_NO_OF_DEP_SERVICES))
                    {
                       strncpy((char *)proc_info->dep_services[noofdepservices_count], strparse, MAX_IPC_NAME_LENGTH);
                       STARTUP_DBG_INFO(("Process Dependent Services [%d]  => %s", noofdepservices_count, proc_info->dep_services[noofdepservices_count]));
                       noofdepservices_count++;
                       strparse = strtok(NULL, strdelim);
                    }
                    proc_info->no_of_dep_services = noofdepservices_count;
                }

                /* Get Optional process specific arguments */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ARGS", proc_info->proc_name );
                bufferlen = 2 * MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
                    (const char *)key, &bufferlen, value);
                if( SYSTEMCONFIG_STATUS_OK == status)
                {
                    STARTUP_DBG_ERROR(("Read PROCESS_ARGS proc path[%d] : %s\n", bufferlen, proc_info->proc_args));
                    noofargs_count = 0;
                    strncpy(dupstr, value, 2*MAX_IPC_NAME_LENGTH);
                    strparse = strtok(dupstr, strdelim);
                    while((strparse != NULL) && (noofargs_count < MAX_NO_OF_PROCESS_ARGS))
                    {
                       strncpy((char *)proc_info->proc_args[noofargs_count], strparse, MAX_IPC_NAME_LENGTH);
                       STARTUP_DBG_INFO(("Process Args [%d]  => %s", noofargs_count, proc_info->proc_args[noofargs_count]));
                       noofargs_count++;
                       strparse = strtok(NULL, strdelim);
                    }
                    proc_info->no_of_args = noofargs_count;
                }

                /* Get Optional crash log path/file name */
                snprintf (key, 2 * MAX_IPC_NAME_LENGTH, "%s_CRASH_LOG_PATH", proc_info->proc_name);
                bufferlen = 2 * MAX_IPC_NAME_LENGTH;

                status = SYSTEMCONFIG_GetStringValue (cfg_file, (const char *)section,
                        (const char *)key, &bufferlen, value);

                if (SYSTEMCONFIG_STATUS_OK == status)
                {
                    strncpy ((char*)proc_info->crash_log_path, value, 2 * MAX_IPC_NAME_LENGTH);
                    STARTUP_DBG_INFO(("Read _CRASH_LOG_PATH proc path[%d] : %s\n", bufferlen, proc_info->crash_log_path));
                }

                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_SERVER_COMP_NAME", proc_info->proc_name );
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
                    (const char *)key, &bufferlen, (char *)proc_info->server_comp);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ server component name Key: %s Section : %s \n", key, section ));
                    break;
                }

                /* Get process start time */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_START_TIME", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &keyvalue);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ start time Key: %s Section : %s \n", key, section ));
                    break;
                }

                proc_info->start_time = keyvalue;

                /* if process type is APPLICATION read the content and engine type */
                if(proc_info->proc_type == PROCESS_TYPE_APPLICATION)
                {
                    /* Get Engine Type */
                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ENGINE_TYPE", proc_info->proc_name );
                    status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                        (const char *)key, &keyvalue);

                    if( SYSTEMCONFIG_STATUS_OK != status)
                    {
                        STARTUP_DBG_ERROR(("Can't Read PROCESS_ engine type Key: %s Section : %s \n", key, section ));
                        break;
                    }
                    proc_info->engine_type = keyvalue;

                    /* Get Content Type */
                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONTENT_TYPE", proc_info->proc_name );
                    status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                        (const char *)key, &keyvalue);

                    if( SYSTEMCONFIG_STATUS_OK != status)
                    {
                        STARTUP_DBG_ERROR(("Can't Read PROCESS_ content type Key: %s Section : %s \n", key, section ));
                        break;
                    }
                    proc_info->content_type = keyvalue;

                    /* Get process instance Type */
                    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_INSTANCE", proc_info->proc_name );
                    status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                        (const char *)key, &keyvalue);

                    if( SYSTEMCONFIG_STATUS_OK != status)
                    {
                        STARTUP_DBG_ERROR(("Can't Read PROCESS_ instance type Key: %s Section : %s \n", key, section ));
                        break;
                    }
                    proc_info->proc_instance = keyvalue;
                }

                /* Get process server version */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_SERVER_VERSION", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &proc_info->server_version);

                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ server version Key: %s Section : %s \n", key, section ));
                    break;
                }

                /* Get dependency process ID */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_NOTIFY", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &keyvalue);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_NOTIFY Key: %s Section : %s \n", key, section ));
                    break;
                }

                proc_info->notify_procid = keyvalue;

                /* Get process exit action */
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_ON_EXIT", proc_info->proc_name );
                status = SYSTEMCONFIG_GetIntegerValue( cfg_file, (const char *)section,
                    (const char *)key, &keyvalue);
                if( SYSTEMCONFIG_STATUS_OK != status)
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ON_EXIT Key: %s Section : %s \n", key, section ));
                    break;
                }
                proc_info->procexit_action = keyvalue;

                /* Get process root directory for jailing, if the value is not
                   mentioned for a process, then it jailing is disabled for the
                   process */
#ifdef ENABLE_PI_IMAGE_BUILD
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_JAIL_ROOT_FOR_ROOTFS", proc_info->proc_name );
#else
                snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_JAIL_ROOT_FOR_NFS", proc_info->proc_name );
#endif /* ENABLE_PI_IMAGE_BUILD */
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)section,
                    (const char *)key, &bufferlen, value);

                memset(proc_info->proc_jail_root, 0, (2*MAX_IPC_NAME_LENGTH) * sizeof(uint8_t));
                if (SYSTEMCONFIG_STATUS_OK == status)
                {
                    strncpy((char *)proc_info->proc_jail_root, value, MAX_IPC_NAME_LENGTH);
                    if(jailrootpath[0] != 0) /* Override with defines.mk file value */
                    {
                       strncat((char *)proc_info->proc_jail_root, (char *)jailrootpath, MAX_IPC_NAME_LENGTH-1);
                       jailrootpath[0] = 0;
                    }
                    else
                       strncat((char *)proc_info->proc_jail_root, (char *)BROWSER_ROOT_PATH_NAME, MAX_IPC_NAME_LENGTH-1);
                }
                else if (SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND == status)
                {
                    /* Process need not to run in Jail if the *_PROCESS_JAIL_ROOT configuration is not found */
                    STARTUP_DBG_INFO(("Jail Root Path is not enabled for proc : %s \n", proc_info->proc_name));
                    status = SYSTEMCONFIG_STATUS_OK;
                }
                else
                {
                    STARTUP_DBG_ERROR(("Can't Read PROCESS_ proc path Key: %s Section : %s \n", key, section ));
                    break;
                }

                STARTUP_DBG_INFO(("Process Name              => %s",proc_info->proc_name));
                STARTUP_DBG_INFO(("Process Executable Name   => %s",proc_info->exec_name));
                STARTUP_DBG_INFO(("Process path Name         => %s",proc_info->proc_path));
                STARTUP_DBG_INFO(("Process No Of Args        => %d",proc_info->no_of_args));
                STARTUP_DBG_INFO(("Process No Of dep services=> %d",proc_info->no_of_dep_services));
                STARTUP_DBG_INFO(("Process server comp Name  => %s",proc_info->server_comp));
                STARTUP_DBG_INFO(("Process StartTime         => %s",(proc_info->start_time==1)?"ON_BOOTUP":"ON_REQUEST"));
                STARTUP_DBG_INFO(("Process Server Version    => %d",proc_info->server_version));
                STARTUP_DBG_INFO(("Process ID                => %d",proc_info->process_id));
                STARTUP_DBG_INFO(("Process Notify ID         => %d",proc_info->notify_procid));
                STARTUP_DBG_INFO(("Process Type              => %d",proc_info->proc_type));
                STARTUP_DBG_INFO(("Process Engine            => %d",proc_info->engine_type));
                STARTUP_DBG_INFO(("Process Content type      => %d",proc_info->content_type));
                STARTUP_DBG_INFO(("Process Instance Type     => %s",(proc_info->proc_instance==0)?"SINGLE":"MULTI"));
                STARTUP_DBG_INFO(("Process Exit Action       => %d", proc_info->procexit_action));
                STARTUP_DBG_INFO(("Process Monitor Timeout   => %d", proc_info->timeout));
                STARTUP_DBG_INFO(("Process Jail Root Path    => %s", proc_info->proc_jail_root));

                proc_info->next = NULL;

                if( f_st_proc_info.procinfo == NULL )
                {
                    f_st_proc_info.procinfo = proc_info;
                }
                else
                {
                    tmpproc_info = f_st_proc_info.procinfo;

                    while(tmpproc_info->next)
                    {
                        tmpproc_info = tmpproc_info->next;
                    }

                    tmpproc_info->next = proc_info;
                }
            }
            else
            {
                STARTUP_DBG_ERROR(("Memory allocation failed for proc info population"));
                break;
            }
        }

        /* If anything faiulre, free the allocated resource */
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            if( count >= 0 )
            {
                proc_info = f_st_proc_info.procinfo;
                while(proc_info)
                {
                    tmpproc_info = proc_info->next;
                    free(proc_info);
                    proc_info = tmpproc_info;
                }
            }
        }
    } while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    STARTUP_DBG_FN_EXIT("StartUp_PopulateProcessInfo");

    return;
}

/*******************************************************************************
 *  Function Name : StartUp_GetPrivilegeConfiguration
 *  Description   : Return the privilege configurtaion of the given process ID
 *  Parameters    : none
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
void StartUp_GetPrivilegeConfiguration( uint32_t proc_id, char **tagname )
{
    int32_t             execinfo_count = 0;

    STARTUP_DBG_FN_ENTRY("StartUp_GetPrivilegeConfiguration");

    while( execinfo_count < (sizeof(f_proc_exec_config_details)/sizeof(ST_PROC_EXEC_INFO)) )
    {
        if(f_proc_exec_config_details[execinfo_count].proc_id==proc_id)
        {
            *tagname = (char*)f_proc_exec_config_details[execinfo_count].privilege_name;
            STARTUP_DBG_INFO(("Process Privilege configuration buffer is returned %s", *tagname?*tagname:"NULL"));
            break;
        }
        execinfo_count++;
    }

    STARTUP_DBG_FN_EXIT("StartUp_GetPrivilegeConfiguration");

    return;
}

