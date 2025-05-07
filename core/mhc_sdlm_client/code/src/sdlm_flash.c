/*****************************************************************************
*  Copyright (c) 2020       : SYNAMEDIA TECHNOLOGIES
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  Project Name        :SDLM CLIENT
*  Task/Module Name    :SDLM FLASH
*  File Name           :sdlm_flash.c
*  Author              :Balaguru.R
*  Originated          :19/10/2020
*  Description         :MHC_SDLM interactions with Flash to manage CMAF packages
*                       in Flash filesystem(linux based extX file systems)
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
/* directory includes */
#include <dirent.h>
#include <ftw.h>
#include <fnmatch.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemutil_thread.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* General Includes */
#include "type.h"
#include "device.h"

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
#include "sdlm_log.h"

#include "sdlm_flash.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#define PKG_EXTENSION_CRX        ".crx"
#define MAX_FLASH_PATH_SZ        (128) /* max length of path string in flash partition */
#define MAX_PACKAGE_ID_SZ        (128)
#define EXTx_PATH_SAPERATOR      '/'
#define MAX_INSTALLERS           (10)
#define MAX_FLASH_IMAGE_NAME_LENGTH    (32U)

typedef struct _dir_list
{
    char *crx[MAX_INSTALLERS];
    uint32_t count;
} dir_list;

static dir_list installer_list = { .count = 0 };

static uint32_t f_processedFactoryPackages =0;
static uint32_t f_numAvailablePackages = 0;

#define LIST_DELETE(list, idx)      free((list)->crx[idx]); (list)->crx[idx] = NULL;
#define LIST_APPEND(list, v)        (list)->crx[(list)->count++] = strdup(v)

/*!
 *  \brief  find files with specific pattern in the given directory
 */
static SDLM_INT_STATUS findFilesInDirectory(const char * pathToDirectory);

/*!
 *  \brief  Get the basename from a path in EXTx fs
 *          Ex  getBasename("/tmp/cmaf/blink.crx", '/') => blink.crx
 */
static char * getBasename(char *file_path, char path_saperator);

/*!
 *  \brief  Get the filename for path in EXTx fs without extension
 *          Ex : getFilename("/tmp/XTVfs/blink.crx", '/') => blink
 *               getFilename("blink.crx") => blink
 */
static char * getFilename(char *file_path, char path_saperator, char *file_name);

/*!
 *  \brief  Create Application Info, given the packageId
 *          editorial_name is used here to avoid malloc
 */
static bool createAppInfo(char *packageId, char *url, APPLICATION_INFO *app_info,
                          APP_EDITORIAL_NAME *editorial_name);
/*!
 *  \brief Filters the files found by nftw and process only files found in given path
 *          skipping files located in sub directory
 */
static int nftwCallback(const char *fpath, const struct stat *m_stat, int typeflag, struct FTW *ftwbuf);

/*!
 *  \brief  Initilaize on bootup
 *          Retrieve directory listing, and notify vsCVT for each installer
 */
SDLM_INT_STATUS SDLM_FLASH_Init(void)
{

    static bool sdlmFlashBootUpInit = false;
    SDLM_INT_STATUS flash_status = SDLM_INT_STATUS_OK;
    SDLM_IP_DOWNLOAD_CFG *p_cfg_info = NULL;
    SDLM_FACTORY_PACKAGE_LIST  *sdlm_package_list = NULL;
     uint32_t pkgIndex = 0;
    char *crx_path = NULL;
    char dest_path[MAX_FLASH_PATH_SZ] = {0};
    APPLICATION_INFO app_info = { 0 };
    uint32_t index = 0;
    char file_name[MAX_PACKAGE_ID_SZ] = { 0 };
    APP_EDITORIAL_NAME editorial_name = { 0 };
    char *packageId = NULL;
    char *cvt_msg = NULL;
    SDLM_CFG_ALL_INFO* sdlmConfig;
    uint8_t* flash_package_path;
    char *crxBaseName = NULL;
    bool crxValidFile= false;
    int   str_operation_ret_status = EOK;
    size_t factoryImageLength =0;

    SDLM_DECLARE_FUNCTION("SDLM_FLASH_Init");
    do {

        if (sdlmFlashBootUpInit)
        {
            SDLM_LOG_ERROR(("Bootup Flash Init done already"));
            break;
        }

        SDLM_CFG_RetrieveAllInfo(&sdlmConfig);
        flash_package_path = sdlmConfig->sdlm_flash_package_path;

        SDLM_LOG_INFO(("SDLM Flash Path: %s", flash_package_path));
        /* find files in directory */
        if (SDLM_INT_STATUS_OK != findFilesInDirectory(flash_package_path))
        {
            /* This means there are no files under /OTT/Downloads - so the installation has already happened */
            /* FIXME should we check if /OTT/Apps/BundledApps/csp.sqsh exists for sanity check ?*/
            SDLM_API_Update_App_Installation_Complete(SDLM_APP_INSTALLATION_STATUS_OK);
            flash_status = SDLM_INT_STATUS_NOT_OK;
            sdlmFlashBootUpInit = true;/* make sdlmFlashBootUpInit = true to inform we are done with init*/
            SDLM_LOG_ERROR(("findFilesInDirectory failed"));
            break;
        }

        /* cycle through the list of files present in flash partition and send appropriate vsCVT messages */
        while (installer_list.count)
        {
            index = --installer_list.count;
            crx_path = installer_list.crx[index];
            if(EOK != memset_s (&app_info,sizeof(app_info), 0x00, sizeof(app_info)))
            {
                SDLM_LOG_ERROR(("memset failed"));
            }

            if (!crx_path)
            {
                SDLM_LOG_ERROR(("Dir listing is empty (null) @ %d", index));
                continue;
            }
            //check if the obtained file is valid and is in approved list
            SDLM_CFG_RetrieveFactoryPackageDetails(&sdlm_package_list);
            crxBaseName = getBasename(crx_path, EXTx_PATH_SAPERATOR);
            SDLM_LOG_INFO(("CRX File obtained file name by parsing = %s", crxBaseName));
            crxValidFile = false;
            for(pkgIndex = 0; pkgIndex < sdlm_package_list->numAvailablePackages;pkgIndex++)
            {
                SDLM_LOG_INFO(("CRX File obtained file name by reading sdlm.cfg = %s", sdlm_package_list->factoryPackages[pkgIndex].factoryPackageName));
                factoryImageLength = strnlen_s(sdlm_package_list->factoryPackages[pkgIndex].factoryPackageName,MAX_FLASH_IMAGE_NAME_LENGTH);
                if (ERR_IS_OK(strncmp_s((const char *)sdlm_package_list->factoryPackages[pkgIndex].factoryPackageName,
                     factoryImageLength,(const char *)crxBaseName,factoryImageLength,&str_operation_ret_status)) && (str_operation_ret_status==0))
                {
                   SDLM_LOG_INFO((" CRX File retrived is  valid, obtained file name = %s", crxBaseName));
                   crxValidFile = true;
                }
            }
            if(crxValidFile == false)
            {
               SDLM_LOG_ERROR(("CRX File retrived is not valid, obtained file name = %s", crxBaseName));
                continue;
            }
            sprintf(dest_path, "%s/%s", flash_package_path, crxBaseName);
            SDLM_LOG_INFO(("CRX File Path: %s", crx_path));
            /* clean-up entry */
            LIST_DELETE(&installer_list, index);

            packageId = getFilename(dest_path, EXTx_PATH_SAPERATOR, file_name);
            if (!packageId)
            {
                SDLM_LOG_ERROR(("getFilename failed for %s", dest_path));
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
                f_numAvailablePackages++;
                SDLM_LOG_INFO(("Incrementing the whitelisted packages current count %d\n",f_numAvailablePackages));
                SDLM_FreeCallback( cvt_msg );
                cvt_msg = NULL;
            }

        }
        if(f_numAvailablePackages == 0)
        {
            /* this is the case where all the packages were found to be of different names/not whitelisted */
            SDLM_LOG_INFO(("Sending SDLM_API_Update_App_Installation_Complete as no whitelisted packages were found\n"));
            SDLM_API_Update_App_Installation_Complete(SDLM_APP_INSTALLATION_STATUS_OK);
        }

        sdlmFlashBootUpInit = true;
    } while (false);

    SDLM_LOG_INFO(("flash_status = %d sdlmFlashBootUpInit = %d", flash_status, sdlmFlashBootUpInit));
    return flash_status;

}

/*!
 *  \brief  Updates processed packages
 *          If all available packages are processed, emit app install complete signal to sdlm sevice
 */
 SDLM_INT_STATUS SDLM_FLASH_Update_Packages_Processed(void)
{
   SDLM_INT_STATUS sdlm_status=SDLM_INT_STATUS_OK;
   f_processedFactoryPackages++;
   SDLM_LOG_INFO((" Processedpackages = %d NumofAvailablepackages = %d", f_processedFactoryPackages, f_numAvailablePackages));
   if(f_processedFactoryPackages == f_numAvailablePackages)
   {
      SDLM_LOG_INFO(("Emitting App install complete Signal"));
      SDLM_API_Update_App_Installation_Complete(SDLM_APP_INSTALLATION_STATUS_OK);
   }

   return sdlm_status;
}

static int nftwCallback(const char *fpath, const struct stat *m_stat, int typeflag, struct FTW *ftwbuf)
{
    int ret_value = OK;
    char *ptr;
    int str_operation_ret_status = EOK;

    SDLM_DECLARE_FUNCTION("nftwCallback");

    /* skip files located in sub-directories */
    if( ftwbuf && ftwbuf->level == 1 && typeflag == FTW_F)
    {
        if (EOK != strlastchar_s((char *)fpath,(rsize_t)strnlen_s(fpath,(size_t)PATH_MAX),(char )'.',&ptr))
        {
            SDLM_LOG_ERROR(("strlastchar_s is failed "));
        }
        if(ptr != NULL)
        {
            /* match the pattern with each file found and extract the matching files
               add the files found to the installer list */

            if(ERR_IS_OK(strcmp_s((char*)PKG_EXTENSION_CRX, (rsize_t)PATH_MAX,
            (const char *) ptr, &str_operation_ret_status)) && (str_operation_ret_status==0))
            {
                SDLM_LOG_INFO(("Found installer (%s) ",fpath));
                LIST_APPEND(&installer_list, fpath);
                ret_value = OK;
            }
            else
            {
                SDLM_LOG_ERROR(("Error in finding installer(%s) errno = %d error = %s",PKG_EXTENSION_CRX,errno,strerror(errno) ));
            }
        }
    }
    return ret_value;
}

static SDLM_INT_STATUS findFilesInDirectory(const char * pathToDirectory)
{
    SDLM_INT_STATUS sdlm_status=SDLM_INT_STATUS_OK;
    int ret_status;

    SDLM_DECLARE_FUNCTION("findFilesInDirectory");

    /*calling nftw to cycle through files in the given path */
    ret_status = nftw((char *)pathToDirectory, nftwCallback, 1, 0);
    if(installer_list.count == 0)
    {
        sdlm_status = SDLM_INT_STATUS_NOT_OK;
        SDLM_LOG_ERROR(("error in finding files in dir errno = %d error = %s",errno,strerror(errno)));
    }
    return sdlm_status;
}

/*!
 *  \brief  Get the basename for path in EXTx fs
 *               getBasename("/tmp/XTVfs/blink.crx", '/') => blink.crx
 */
static char * getBasename(char *file_path, char path_saperator)
{
    char * name;

    if (EOK != strlastchar_s(file_path,(rsize_t)strnlen_s(file_path,(size_t)PATH_MAX),path_saperator,&name))
    {
        SDLM_LOG_ERROR(("strlastchar_s is failed "));
    }

    if (name)
        name++;
    else
        name = file_path;

    return name;
}

/*!
 *  \brief  Get the filename for path in EXTx fs without extension
 *          Ex : getFilename("/tmp/XTVfs/blink.crx", '/') => blink
 *               getFilename("blink.crx") => blink
 */
static char * getFilename(char *file_path, char path_saperator, char *file_name)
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

        base_name = getBasename(file_path, path_saperator);

        if (!strnlen_s(base_name,(size_t)PATH_MAX))
        {
            break;
        }

       if (EOK != strlastchar_s(base_name,(rsize_t)strnlen_s(base_name,(size_t)PATH_MAX),(char)'.' ,&dot))
        {
            SDLM_LOG_ERROR(("strlastchar_s is failed "));
        }

        if (!dot)
        {
            break;
        }

        if(EOK != strncpy_s(file_name,(rsize_t )MAX_PACKAGE_ID_SZ, base_name, (size_t)(dot - base_name)))
        {
            dest = NULL;
        }
        else
        {
            dest = file_name;
        }
    } while (false);

    return dest;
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
    app_info->signallingData.transportData.protocol = TRANSPORT_PROTOCOL_FLASH;
    app_info->signallingData.transportData.URI = (UBYTE *)url;
    app_info->action = APP_PACKAGE_ACTION_INSTALL;
    app_info->storageData.location = APP_STORAGE_LOCATION_FLASH;
    app_info->downloadType = (UBYTE *)TYPE_BACKGROUND;
    app_info->editorialData.numNameInfos = 1;
    editorial_name->name = (UBYTE *) basename(url);
    app_info->editorialData.names = editorial_name;

    /* TODO: version is made as dummy, is it ok ? */
    /* dummy, we  don't perfrom version check */
    app_info->version = (UBYTE *)"1.0";
    app_info->dependsData.platformVersion = (UBYTE *)"1.0";

    app_info->appID = (UBYTE *) packageId;
    /* 3rd party apps is of type application: */
    app_info->softwareType = (UBYTE *) TYPE_APPLICATION;

    return true;
}

