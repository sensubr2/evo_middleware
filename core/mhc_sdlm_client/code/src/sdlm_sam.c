/*****************************************************************************
*  Copyright (c) 2018       : CISCO VIDEO TECHNOLOGIES
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CVTIPL without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHC SDLM SAM
*  Task/Module Name    :SDLM SAM
*  File Name           :sdlm_sam.c
*  Author              :SHRKAMAT
*  Originated          :2/02/2018
*
*  Description         :MHC_SDLM interactions with SAM to manage CMAF packages
*                       in XTVfs
*
******************************************************************************/


/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
/* For basename, see : https://linux.die.net/man/3/basename */
#include <libgen.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemutil_thread.h"

/* General Includes */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xtvfsapi.h"

#include "sam.h"
#include "apitype.h"
#include "apimhc.h"
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_appinfo.h"
#include "sdlm_vsCVT.h"
#include "sdlm_dbus_init.h"
#include "sdlm_cc_internal.h"
#include "sdlm_mhch_if.h"
#include "sdlm_mhch_int.h"
#include "sdlm_module_handler.h"
#include "sdlm_memman.h"
#include "sdlm_sam.h"
#include "sdlm_log.h"

const char *cmaf_installers_root = {"/tmp/cmaf_dl_apps"};
const char *cmaf_xtvfs_root = {"cmaf"};

#define CMAF_SAM_CLIENT_ID (17)

// buffer chunk for file writes to & from XTVfs
#define SAM_BUFFER_CHUNK_SZ      (1 * 1024 * 1024)
#define PKG_EXTENSION_CRX        ".crx"
#define PKG_EXTENSION_ZIP        ".zip"
#define MAX_PACKAGE_ID_SZ        (8 + 1)                /* restriction from xtvfs (8.3 format), +1 for null term */
#define MAX_PACKAGE_INSTALLER_NAME_SZ      (8 + 3)      /* restriction from xtvfs (8.3 format), +1 for null term */
#define MAX_SAM_PATH_SZ          (128)                  /* max length of path string in SAM partition */

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#define XFS_PATH_SAPERATOR       '/'
#else
#define XFS_PATH_SAPERATOR       '\\'
#endif

#define TMPFS_PATH_SAPERATOR     '/'
#define SAFE_FCLOSE(fp)                 if ((fp)) \
                                            fclose((fp))
#define SAFE_SAM_CLOSE(id, hndl)        if (SAM_INVALID_FILE_HANDLE != (hndl)) \
                                            SAM_Close((id),(hndl))

#define MAX_INSTALLERS                  (10)

typedef struct _dir_list
{
    char *crx[MAX_INSTALLERS];
    uint32_t count;
} dir_list_t;

#define LIST_DELETE(list, idx)      free((list)->crx[idx]); (list)->crx[idx] = NULL;
#define LIST_APPEND(list, v)        (list)->crx[(list)->count++] = strdup(v)

/*!
 *  \brief  Copy a file from SAM to tmpfs
 */
SDLM_INT_STATUS SDLM_SAM_CopyFile_from_sam(char *src_file, char *dest_file);

/*!
 *  \brief  Copy a file from tmpfs to SAM
 */
SDLM_INT_STATUS SDLM_SAM_CopyFile_to_sam(char *src_file, char *dest_file);

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
static int SamLnxfsEnumerateClbk( SAMSTAT *pstat);
#else
static int SamXtvfsEnumerateClbk(char* path, xtvfsStatusObject *pstat);
#endif

/*!
 *  \brief  Get the basename for path in XTVfs
 *          Ex : xfs_basename(\sam\cmaf\blink.crx, '\\') => blink.crx
 *               xfs_filename("/tmp/XTVfs/blink.crx", '/') => blink.crx
 */
static char * xfs_basename(char *file_path, char path_saperator);

/*!
 *  \brief  Get the filename for path in XTVfs without extension
 *          Ex : xfs_filename("\sam\cmaf\blink.crx", '\\') => blink
 *               xfs_filename("/tmp/XTVfs/blink.crx", '/') => blink
 *               xfs_filename("blink.crx") => blink
 */
static char * xfs_filename(char *file_path, char path_saperator, char *file_name);

/*!
 *  \brief  Callback function to get Command Entering Mode notification from XTV
 */
static XSTATUS XTVModeChangedClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data);

/*!
 *  \brief  Create Application Info, given the packageId
 *          editorial_name is used here to avoid malloc
 */
static bool createAppInfo(char *packageId, char *url, APPLICATION_INFO *app_info,
                          APP_EDITORIAL_NAME *editorial_name);

/*!
 *  \brief  Walks  through the directory tree that is located under the directory src_dir,
 *          and calls pxtvenumcb() once for each entry in the tree
 */
static SDLM_INT_STATUS SDLM_SAM_FileTreeWalk(const char * src_dir);

/*!
 *  \brief  get package extension, given the path
 */
static char * get_package_extension(char *packageUrl);

/*!
 *  \brief  Noitfies a vscvt msg with SDLM IP download info as configured in sdlm.cfg
 */
static void handleSdlmIPDownloadCfg (void);


dir_list_t installer_list = { .count = 0 };

/* Current hdd mode */
int32_t g_xfs_hdd_mode = XFS_HDD_MODE_NONE;

/* xdev handle, to register with xtv for mode change */
static XDEVMAN_USER_HANDLE  f_sdlm_xdev_handle;

/*!
 *  \brief  Initialize
 */
void SDLM_SAM_Init(void)
{
    XSTATUS xstatus = 0;
    XINIT_COMMAND_FUNCS     command_function      = {0};

    SDLM_DECLARE_FUNCTION("SDLM_SAM_Init");

    /* XTVfs is not accessible over bootup (PVR 2 setp init) */
    /* SAM does not provide any call back for it's client on ready */
    /* XTV provides mode notifications */
    /* Registering the Enter mode callback function to get the Entering mode notification like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
    command_function.entering_mode_func = XTVModeChangedClBk;

    /*Registering NULL because Engine has nothing to do in stop device function*/
    command_function.stop_device_activity_func= NULL;
    xstatus |= XINIT_RegisterCommandFuncs((XCHAR *) "MHC_SDLM", command_function, CMAF_SAM_CLIENT_ID, &f_sdlm_xdev_handle);

    SDLM_LOG_INFO(("XINIT_RegisterCommandFuncs xstatus = %d", xstatus));
}

/*!
 *  \brief  Get current hdd mode
 */
int32_t SDLM_SAM_getHddMode(void)
{
    SDLM_DECLARE_FUNCTION("SDLM_SAM_getHddMode");
    SDLM_LOG_INFO(("GET hdd_mode = %d", g_xfs_hdd_mode));
    return g_xfs_hdd_mode;
}

/*!
 *  \brief  Set current hdd mode
 */
void SDLM_SAM_setHddMode(int32_t mode)
{
    SDLM_DECLARE_FUNCTION("SDLM_SAM_setHddMode");
    SDLM_LOG_INFO(("SET hdd_mode = %d", mode));
    g_xfs_hdd_mode = mode;
}

/*!
 *  \brief  Callback function to get Command Entering Mode notification from XTV
 */
static XSTATUS XTVModeChangedClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data)
{
    SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD payload = {0};

    SDLM_DECLARE_FUNCTION("XTVModeChangedClBk");

    payload.mode        = mode;
    payload.user_data   = user_data;

    SDLM_LOG_INFO(("XTVModeChangedClBk:mode[%d] ", mode));

    SDLM_PostEventToSDLMTask(SDLM_CC_MHCH_EV_XTV_MODE_CHANGED, &payload,
                             sizeof(SDLM_MHCH_XTV_MODE_CHANGED_PAYLOAD));

    return XSTATUS_OK;
}

/*!
 *  \brief  Initilaize in PVR mode
 *          Retrieve directory listing, and notify vsCVT for each installer
 */
SDLM_INT_STATUS SDLM_SAM_PvrModeInit(void)
{
    SDLM_INT_STATUS sdlm_status = SDLM_INT_STATUS_NOT_OK;
    static bool sdlmBootUpInit = false;
    int32_t index = 0;
    SAM_STATUS sam_status = SAM_ERROR;
    char dest_path[MAX_SAM_PATH_SZ] = {0};
    char *crx_path = NULL;
    APPLICATION_INFO app_info = { 0 };
    char file_name[MAX_PACKAGE_ID_SZ] = { 0 };
    APP_EDITORIAL_NAME editorial_name = { 0 };
    char *packageId = NULL;
    char *cvt_msg = NULL;
    SDLM_IP_DOWNLOAD_CFG *p_cfg_info = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_SAM_PvrModeInit");

    do {
        if (!SAM_IsInitialised()) {
            SDLM_LOG_ERROR(("SAM Not IsInitialised"));
            break;
        }

        if (sdlmBootUpInit)
        {
            SDLM_LOG_ERROR(("Bootup Init id done already"));
            break;
        }

        if( (0 != mkdir(cmaf_installers_root, SDLM_DIRECTORY_PERMISSIONS)) &&
            (errno != EEXIST ))
        {
            SDLM_LOG_ERROR(("mkdir for dir:%s returns with errno: %d, %s", cmaf_installers_root, errno, strerror(errno)));
            break;
        }

        if( 0 != chmod(cmaf_installers_root, SDLM_CHMOD_PERMISSIONS) )
        {
            SDLM_LOG_ERROR(("chmod for dir:%s returns with errno: %d, %s", cmaf_installers_root, errno, strerror(errno)));
            break;
        }

        sam_status = SAM_MkDir(CMAF_SAM_CLIENT_ID, (XCHAR *)cmaf_xtvfs_root);

        if ((SAM_ALREADY_EXIST != sam_status) && (SAM_OK != sam_status))
        {
            SDLM_LOG_INFO(("SAM_mkdir sam_status 0x%x", sam_status));
            break;
        }

        /* wrap SAM_ALREADY_EXIST to SAM_OK */
        sam_status = SAM_OK;

        if (SDLM_INT_STATUS_OK != SDLM_SAM_FileTreeWalk(cmaf_xtvfs_root))
        {
            SDLM_LOG_ERROR(("SDLM_SAM_FileTreeWalk failed"));
            break;
        }

        SDLM_CFG_RetrieveIPDownloadInfo(&p_cfg_info);

        if ( NULL == p_cfg_info )
        {
            SDLM_LOG_INFO(("failed in SDLM_CFG_RetrieveIPDownloadInfo as null output "));
            break;
        }

        while (installer_list.count)
        {
            index = --installer_list.count;
            crx_path = installer_list.crx[index];
            memset (&app_info, 0x00, sizeof(app_info));

            if (!crx_path)
            {
                SDLM_LOG_ERROR(("Dir listing is empty (null) @ %d", index));
                continue;
            }

            sprintf (dest_path, "%s/%s", cmaf_installers_root, xfs_basename(crx_path, XFS_PATH_SAPERATOR));
            sdlm_status = SDLM_SAM_CopyFile_from_sam(crx_path, dest_path);

            /* clean-up entry */
            LIST_DELETE(&installer_list, index);

            if (SDLM_INT_STATUS_OK != sdlm_status)
            {
                SDLM_LOG_ERROR(("Failed to SDLM_SAM_CopyFile_from_sam status = %d", sdlm_status));
                continue;
            }

            packageId = xfs_filename(dest_path, TMPFS_PATH_SAPERATOR, file_name);

            if (!packageId)
            {
                SDLM_LOG_ERROR(("xfs_filename failed for %s", dest_path));
                continue;
            }

            if (!createAppInfo(packageId, dest_path, &app_info, &editorial_name))
            {
                SDLM_LOG_ERROR(("Failed to create AppInfor for %s", dest_path));
                continue;
            }

            cvt_msg = SDLM_Create_vsCVTJSONMsg(&app_info);
            SDLM_LOG_INFO(("Notifying for appId[%s] ", app_info.appID));

            /* Notify vscvt msg */
            if ( cvt_msg != NULL )
            {
                MHC_SDLM_CLIENT_NotifyVsCVT(cvt_msg);

                SDLM_FreeCallback( cvt_msg );
                cvt_msg = NULL;
            }

        }

        /* Notify SDLM IP Download info only when HDD is ready, as this
           packages are meant to be installed in Hard disk */
        handleSdlmIPDownloadCfg();

        sdlmBootUpInit = true;
    } while (false);

    SDLM_LOG_INFO(("sam_status = %d sdlmBootUpInit = %d", sam_status, sdlmBootUpInit));
    return (sam_status == SAM_OK ? SDLM_INT_STATUS_OK : SDLM_INT_STATUS_NOT_OK);
}

/*!
 *  \brief  Get the basename for path in XTVfs
 *          Ex : xfs_basename(\sam\cmaf\blink.crx, '\\') => blink.crx
 *               xfs_filename("/tmp/XTVfs/blink.crx", '/') => blink.crx
 */
static char * xfs_basename(char *file_path, char path_saperator)
{
    char * name = strrchr(file_path, path_saperator);
    if (name)
        name++;
    else
        name = file_path;
    return name;
}

/*!
 *  \brief  Get the filename for path in XTVfs without extension
 *          Ex : xfs_filename("\sam\cmaf\blink.crx", '\\') => blink
 *               xfs_filename("/tmp/XTVfs/blink.crx", '/') => blink
 *               xfs_filename("blink.crx") => blink
 */
static char * xfs_filename(char *file_path, char path_saperator, char *file_name)
{
    char *dest = NULL;
    char *base_name = NULL;
    char *dot = NULL;

    SDLM_DECLARE_FUNCTION("xfs_filename");

    do
    {
        if (!file_path || !file_name)
        {
            SDLM_LOG_ERROR(("Invalid args file_path (%s), file_name (%s)", file_path, file_name));
            break;
        }

        base_name = xfs_basename(file_path, path_saperator);

        if (!strlen(base_name))
        {
            break;
        }

        dot = strrchr (base_name, '.');

        if (!dot)
        {
            break;
        }

        dest = strncpy(file_name, base_name, dot - base_name);
    } while (false);

    return dest;
}

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
/*!
 *  \brief  Append to dir list, sam callback for enumerate with ext fs
 */
static int SamLnxfsEnumerateClbk( SAMSTAT *pstat)
{
    int client_id = 0;
    char src_path[MAX_SAM_PATH_SZ] = {0};

    SDLM_DECLARE_FUNCTION("SamLnxfsEnumerateClbk");
    SDLM_LOG_FN_ENTRY();

    if (!pstat)
    {
        SDLM_LOG_ERROR(("Invalid params pstat = %p", pstat));
        /* 0 to continue */
        return 0;
    }

    sscanf(pstat->path, "/mnt/db/sam/%d/%s", &client_id, src_path);
    strcat(src_path, "/");
    strcat(src_path, pstat->filename);

    SDLM_LOG_INFO(("Found installer @(%s/%s), sam dir (%s)",
                   pstat->path, pstat->filename, src_path));

    LIST_APPEND(&installer_list, src_path);

    return 0;
}
#else
/*!
 *  \brief  Append to dir list, sam callback for enumerate with xtvfs
 */
static int SamXtvfsEnumerateClbk(char* path, xtvfsStatusObject *pstat)
{
    int client_id = 0;
    char src_path[MAX_SAM_PATH_SZ] = {0};

    SDLM_DECLARE_FUNCTION("SamXtvfsEnumerateClbk");
    SDLM_LOG_FN_ENTRY();

    if (!path || !pstat)
    {
        SDLM_LOG_ERROR(("Invalid params path = %s, pstat = %p", path, pstat));
        /* 0 to continue */
        return 0;
    }

    sscanf(path, "A:\\SAM\\%d\\%s", &client_id, src_path);

    SDLM_LOG_INFO(("Found installer @(%s), sam dir (%s)", path, src_path));

    LIST_APPEND(&installer_list, src_path);

    return 0;
}
#endif

/*!
 *  \brief  Walks  through the directory tree that is located under the directory src_dir,
 *          and calls pxtvenumcb() once for each entry in the tree
 */
static SDLM_INT_STATUS SDLM_SAM_FileTreeWalk(const char * src_dir)
{
    SAM_STATUS      sam_status = SAM_ERROR;
    char src_root[MAX_SAM_PATH_SZ] = {0};

    SDLM_DECLARE_FUNCTION("SDLM_SAM_FileTreeWalk");
    SDLM_LOG_FN_ENTRY();

    if (!src_dir)
    {
        SDLM_LOG_ERROR(("Invalid params src_dir = %p pxtvenumcb = %p", src_dir));
        return SDLM_INT_STATUS_INVALID_PARAMETER;
    }

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    sprintf (src_root, "/mnt/db/sam/%x/%s", CMAF_SAM_CLIENT_ID, src_dir);
    sam_status =
        Sam_EnumerateEx(CMAF_SAM_CLIENT_ID, (XCHAR *) src_root, SAM_MATCH_FILES,
                        (XCHAR *) "*", 2, SamLnxfsEnumerateClbk);
#else
    sprintf (src_root, "A:\\SAM\\%x\\%s", CMAF_SAM_CLIENT_ID, src_dir);
    sam_status =
        SAM_Enumerate(CMAF_SAM_CLIENT_ID, (XCHAR *)src_root, SAM_MATCH_FILES,
                      (XCHAR*) "*", 2, ILLEGAL_CONTEXT, SamXtvfsEnumerateClbk );
#endif

    SDLM_LOG_INFO(("sam_status = %x, src_root = (%s)", sam_status, src_root));
    return (sam_status == SAM_OK) ? SDLM_INT_STATUS_OK : SDLM_INT_STATUS_NOT_OK;
}

/*!
 *  \brief  get package extension, given the path
 */
static char * get_package_extension(char *packageUrl)
{
    return strrchr(packageUrl, '.');
}
/*!
 *  \brief  Handles SDLM_CC_MHCH_EV_BACKUP_INSTALLER to Backbup installer to SAM
 */
SDLM_INT_STATUS SDLM_SAM_HandleBackupInstallerEvent(char *packageUrl)
{
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("SDLM_SAM_HandleBackupInstallerEvent");
    SDLM_LOG_FN_ENTRY();

#ifdef XTVSER_FEATURE_SAM
    status = SDLM_SAM_BackupInstaller((char *)packageUrl);
    SDLM_LOG_INFO(("backupInstaller returns status: %d", status));
#else
    status = SDLM_API_STATUS_OK;
#endif

    status = SDLM_MHCH_RemoveFileOrDir((const char*)packageUrl, false);

    SDLM_LOG_FN_EXIT(status);
    return status;

}

/*!
 *  \brief  Backbup installer to SAM
 */
SDLM_INT_STATUS SDLM_SAM_BackupInstaller(char *packageUrl)
{
    char *package = NULL;
    char *ext = NULL;
    char dest_path[MAX_SAM_PATH_SZ] = { 0 };
    SDLM_INT_STATUS status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("SDLM_SAM_BackupInstaller");
    SDLM_LOG_FN_ENTRY();

    do {
        ext = get_package_extension(packageUrl);

        if (strncmp(ext, PKG_EXTENSION_CRX, strlen(PKG_EXTENSION_CRX))
            && strncmp(ext, PKG_EXTENSION_ZIP, strlen(PKG_EXTENSION_ZIP)))
        {
            SDLM_LOG_ERROR(("Installer is not package %s", packageUrl));
            break;
        }

        package = basename(packageUrl);

        if (!package || strlen(package) <= strlen(ext))
        {
            SDLM_LOG_ERROR(("Failed to extract %s file name from path %s", package, packageUrl));
            break;
        }

        if (strlen(package) > MAX_PACKAGE_INSTALLER_NAME_SZ)
        {
            SDLM_LOG_ERROR(("Package name too long to be stored in SAM %s", package));
            break;
        }

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        sprintf(dest_path, "%s/%s", cmaf_xtvfs_root, package);
#else
        sprintf(dest_path, "%s\\%s", cmaf_xtvfs_root, package);
#endif

        /* If there is old installer backed up, it should be deleted (upgrade usecase) */
        /* Alternatively we do SAM_Open with mode = SAM_MODE_TRUNCATE, i,e Erase the contents of the file upon open */
        status = SDLM_SAM_CopyFile_to_sam(packageUrl, dest_path);
    } while (false);

    SDLM_LOG_FN_EXIT(status);
    return status;
}

/*!
 *  \brief  Backbup installer to SAM, this call is exposed over DBus
 */
SDLM_INT_STATUS SDLM_SAM_DeleteInstaller(char *packageUrl)
{
    /* packageUrl is aready null checked @ caller place */
    char *package = basename(packageUrl);
    char dest_path[MAX_SAM_PATH_SZ] = {0};
    SAM_STATUS sam_status = SAM_ERROR;

    SDLM_DECLARE_FUNCTION("SDLM_SAM_DeleteInstaller");
    SDLM_LOG_FN_ENTRY();

    do {
        if (!package || !strlen(package))
        {
            SDLM_LOG_ERROR(("Invalid package url packageUrl = %s, package = %s", packageUrl, package));
            break;
        }

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        sprintf(dest_path, "%s/%s", cmaf_xtvfs_root, package);
#else
        sprintf(dest_path, "%s\\%s", cmaf_xtvfs_root, package);
#endif

        sam_status = SAM_Delete(CMAF_SAM_CLIENT_ID, (XCHAR *)dest_path);
    } while (false);

    SDLM_LOG_INFO(("url (%s) delete (%s)", packageUrl, dest_path));

    SDLM_LOG_FN_EXIT(sam_status);
    return (sam_status == SAM_OK) ? SDLM_INT_STATUS_OK : SDLM_INT_STATUS_NOT_OK;
}

/*!
 *  \brief  Copy a file from tmpfs to SAM
 */
SDLM_INT_STATUS SDLM_SAM_CopyFile_to_sam(char *src_file, char *dest_file)
{
    uint32_t total = 0;
    int32_t read_count = 0;
    char *buffer = NULL;
    SAM_STATUS  sam_status;
    XI64 fileSize;
    XLONG sam_handle = SAM_INVALID_FILE_HANDLE;
    FILE *fp = NULL;
    XLONG write_count = 0;

    SDLM_DECLARE_FUNCTION("SDLM_SAM_CopyFile_to_sam");
    SDLM_LOG_FN_ENTRY();

    do {
        buffer = malloc (SAM_BUFFER_CHUNK_SZ);

        if (!buffer)
        {
            SDLM_LOG_ERROR(("Failed to allocate = %d bytes", SAM_BUFFER_CHUNK_SZ));
            break;
        }

        /* 01. Open source file */
        fp = fopen(src_file, "r");
        if (!fp)
        {
            sam_status = SAM_ERROR;
            SDLM_LOG_ERROR(("Failed to Open src_file = %s", src_file));
            break;
        }

        /* 02. Open source file */
        sam_status = SAM_Open(CMAF_SAM_CLIENT_ID, (XCHAR *)dest_file,
                              (SAM_MODE_DFS | SAM_MODE_CREATE | SAM_MODE_WR_ONLY | SAM_MODE_TRUNCATE),
                              &fileSize, &sam_handle);
        if (SAM_OK != sam_status)
        {
            SDLM_LOG_ERROR(("Failed to Open dest_file = %s, sam_status = %d", dest_file, sam_status));
            break;
        }

        while (true)
        {
            /* 03. Read chunk */
            read_count = fread(buffer, 1, SAM_BUFFER_CHUNK_SZ, fp);
            total += read_count;

            /* 05. Read all data from file EOF reached */
            if (!read_count && feof(fp))
            {
                sam_status = SAM_OK;
                SDLM_LOG_INFO(("Done reading RAM file"));
                break;
            }

            if (!read_count && ferror(fp))
            {
                sam_status = SAM_ERROR;
                SDLM_LOG_ERROR(("Failed to read to RAM file"));
                break;
            }

            /* 04. Write chunk */
            sam_status =
                SAM_Write(CMAF_SAM_CLIENT_ID, sam_handle, (XCHAR *) buffer, read_count, &write_count);

            if (SAM_OK != sam_status)
            {
                SDLM_LOG_ERROR(("Failed to write to sam file sam_status = 0x%x, bytes_to_write = %d bytes_written = %d",
                           sam_status, read_count, write_count));
                break;
            }
        }
        SDLM_LOG_INFO(("Wrote %d bytes to [%s]", total, dest_file));
    } while (false);

    /* 06. clean up */
    if (buffer)
    {
        free (buffer);
    }
    SAFE_FCLOSE(fp);
    SAFE_SAM_CLOSE(CMAF_SAM_CLIENT_ID, sam_handle);

    SDLM_LOG_FN_EXIT(sam_status);
    return (sam_status == SAM_OK ? SDLM_INT_STATUS_OK : SDLM_INT_STATUS_NOT_OK);
}

/*!
 *  \brief  Copy a file from SAM to tmpfs
 */
SDLM_INT_STATUS SDLM_SAM_CopyFile_from_sam(char *src_file, char *dest_file)
{
    XLONG bytes_read = 0;
    char *buffer = NULL;
    SAM_STATUS  sam_status;
    XI64 fileSize;
    XLONG sam_handle = 0;
    FILE *fp = NULL;

    SDLM_DECLARE_FUNCTION("SDLM_SAM_CopyFile_from_sam");
    SDLM_LOG_FN_ENTRY();

    do {
        if (!buffer)
        {
            buffer = malloc (SAM_BUFFER_CHUNK_SZ);

            if (!buffer)
            {
                SDLM_LOG_ERROR(("Failed to allocate = %d bytes", SAM_BUFFER_CHUNK_SZ));
                break;
            }
        }

        bytes_read = 0;

        sam_status =
            SAM_Open(CMAF_SAM_CLIENT_ID, (XCHAR *)src_file, SAM_MODE_RD_ONLY, &fileSize, &sam_handle);
        if (SAM_OK != sam_status)
        {
            SDLM_LOG_ERROR(("Failed to Open src_file = %s", src_file));
            break;
        }

        fp = fopen(dest_file, "w");

        if (!fp)
        {
            sam_status = SAM_ERROR;
            SDLM_LOG_ERROR(("Failed to Open dest_file = %s", dest_file));
            break;
        }

        while (true)
        {
            sam_status =
                SAM_Read(CMAF_SAM_CLIENT_ID, sam_handle, (XCHAR *) buffer, SAM_BUFFER_CHUNK_SZ, &bytes_read);

            if (!bytes_read && (SAM_EOF == sam_status))
            {
                sam_status = SAM_OK;
                break;
            }
            else if (!bytes_read && (SAM_OK != sam_status))
            {
                SDLM_LOG_ERROR(("Failed to read xtvfs file sam_status = 0x%x", sam_status));
                break;
            }
            else if (!bytes_read && (SAM_OK == sam_status))
            {
                /* bug in SAM XTVfs mode, on read complete EOF is not returned, but bytes_read=0 & status SAM_OK */
                SDLM_LOG_ERROR(("SAM does not report EOF in XTVfs only mode"));
                break;
            }
            else
            {
                SDLM_LOG_INFO(("SAM bytes read = %d, sam_status = %d", bytes_read, sam_status));
            }

            if (!fwrite(buffer, bytes_read, 1, fp))
            {
                sam_status = SAM_ERROR;
                SDLM_LOG_ERROR(("Failed to write to RAM file bytes = %d, errno = %d errmsg = %s", bytes_read, errno, strerror(errno)));
                break;
            }

            SDLM_LOG_INFO(("Wrote %d bytes to %s", bytes_read, dest_file));
        }
    } while (false);

    if (buffer)
        free (buffer);
    SAFE_FCLOSE(fp);
    SAFE_SAM_CLOSE(CMAF_SAM_CLIENT_ID, sam_handle);

    SDLM_LOG_INFO(("SDLM_SAM_CopyFile_from_sam (%s) (%s) sam_status = %x", src_file, dest_file, sam_status));

    return (sam_status == SAM_OK ? SDLM_INT_STATUS_OK : SDLM_INT_STATUS_NOT_OK);
}

/*!
 *  \brief  Create Application Info, given the packageId
 *          editorial_name is used here to avoid malloc
 */
static bool createAppInfo(char *packageId, char *url, APPLICATION_INFO *app_info, APP_EDITORIAL_NAME *editorial_name)
{
    SDLM_DECLARE_FUNCTION("createAppInfo");

    if (!packageId || !url || !app_info)
    {
        SDLM_LOG_ERROR(("Invalid arg packageId(%p) url(%p) app_info(%p)", packageId, url, app_info));
        return false;
    }
    app_info->signallingData.transportData.protocol = TRANSPORT_PROTOCOL_HDD;
    app_info->signallingData.transportData.URI = (UBYTE *)url;
    app_info->action = APP_PACKAGE_ACTION_INSTALL;
    app_info->storageData.location = APP_STORAGE_LOCATION_DISK;
    app_info->downloadType = (UBYTE *)TYPE_BACKGROUND;
    app_info->editorialData.numNameInfos = 1;
    editorial_name->name = (UBYTE *) basename(url);
    app_info->editorialData.names = editorial_name;

    /* dummy, we  don't perfrom version check */
    app_info->version = (UBYTE *)"1.0";
    app_info->dependsData.platformVersion = (UBYTE *)"1.0";

    app_info->appID = (UBYTE *) packageId;
    app_info->softwareType = (UBYTE *) TYPE_APPLICATION;

    return true;
}

static void handleSdlmIPDownloadCfg(void)
{
    SDLM_IP_DOWNLOAD_CFG      *p_cfg_info = NULL;
    APPLICATION_INFO app_info = { 0 };
    APP_EDITORIAL_NAME editorial_name = { 0 };
    char *cvt_msg = NULL;
    bool ip_notified = false;

    SDLM_DECLARE_FUNCTION("handleSdlmIPDownloadCfg");

    do
    {
        SDLM_CFG_RetrieveIPDownloadInfo(&p_cfg_info);
        if ( NULL == p_cfg_info )
        {
            SDLM_LOG_INFO(("failed in SDLM_CFG_RetrieveIPDownloadInfo as null output "));
            break;
        }

        if ( false == p_cfg_info->enable_ip_download )
        {
            SDLM_LOG_INFO(("In sdlm.cfg, set SDLM_ENABLE_IP_DOWNLOAD as true to enable IP Download"));
            break;
        }

        app_info.signallingData.transportData.protocol = TRANSPORT_PROTOCOL_HTTP;
        app_info.signallingData.transportData.URI = (UBYTE *)p_cfg_info->package_url;
        app_info.action = APP_PACKAGE_ACTION_INSTALL;
        app_info.storageData.location = APP_STORAGE_LOCATION_DISK;
        app_info.downloadType = (UBYTE *)TYPE_BACKGROUND;
        app_info.editorialData.numNameInfos = 1;
        editorial_name.name = (UBYTE *) basename((char *)p_cfg_info->package_url);
        app_info.editorialData.names = &editorial_name;

        app_info.version = (UBYTE *)p_cfg_info->package_version;
        /* dummy version which can pass platform version check in sdlm_service */
        /* proper version: @@MH Core@ObjectVer@CI.28.29.03@REF_BCM7346_LNUX_02@release@Jul 16 2015 14:17:13@*/
        app_info.dependsData.platformVersion = (UBYTE *)"@@@@@@@@";

        app_info.appID = (UBYTE *)  p_cfg_info->package_id;
        app_info.softwareType = (UBYTE *) TYPE_APPLICATION;


        cvt_msg = SDLM_Create_vsCVTJSONMsg(&app_info);
        SDLM_LOG_INFO(("Notifying for appId[%s] ", app_info.appID));

        /* Notify vscvt msg */
        if ( cvt_msg != NULL )
        {
            MHC_SDLM_CLIENT_NotifyVsCVT(cvt_msg);

            SDLM_FreeCallback( cvt_msg );
            cvt_msg = NULL;
        }
        ip_notified = true;
        SDLM_LOG_INFO(("SDLM IP Notifcation done"));

    } while ( 0 );
    SDLM_LOG_INFO(("SDLM IP Download exiting with ip_notified: %d ",ip_notified));
}

