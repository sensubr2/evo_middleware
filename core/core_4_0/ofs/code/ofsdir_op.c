/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :    Object Filing System
*  Task/Module Name     :    OFS
*  File Name            :    ofsseek.c
*  Author               :    Arvind S
*  Originated           :
*  Description          :
*
******************************************************************************/

/*ANSI includes */
/*lint -e553 -e601 -e10 -e148 -e830 -e38 -e49 */
/*lint -e547 -e19 -e101 -e132 -e40 -e39 -e631 -e452 */

#include <string.h>
#include <stdio.h>

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */
#include "hditype.h"

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef SAM_USED
#include "sam.h"
#endif
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "bfs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "coredbg.h"
#include "xtvtypes.h"
/*Intramodule includes */
#include "httpcevt.h"
#include "ofs_int.h"
#include "ofserr.h"
#include "xtvfsapi.h"

/*lint +e553 +e601 +e10 +e148 +e830 +e38 +e49 */
/*lint +e547 +e19 +e101 +e132 +e40 +e39 +e631 +e452 */

extern FFS_ERROR COREFFS_CreateDirectory(UBYTE *dir_name);

/*******************************************************************************
 *
 *  Function Name : OfsCreateDirectory
 *  Description   : Creates a directory in the USB mass storage device in the
 *                  path provided as input.
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath        : Absolute path to where the directory
 *                                        must be created.
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsCreateDirectory(UBYTE *object_name)
{
    STATUS              status = NOT_OK;
    UBYTE               scheme;
    UBYTE               *dirname = NULL;
    ULONG               len = 0;
    FFS_ERROR           ffs_err;
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
    LONG                sam_client_id = 0U;
    USHORT              skip_client_id = 0U;
#endif
    char *filename_start = NULL;

    /* find the length of the name string */
    len = (int)strlen ((char*)object_name);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(object_name,
                                   &dirname,
                                   &scheme);
        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsCreateDirectory",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
              case LINUX_FS_SCHEME:        
               {

            /*For linux fs the path name is of the form  "linuxfs://tmp/tmpfs. This path name need to be converted 
            to standard linux format : "/tmp/tmpfs"*/
                filename_start = (char *)strstr(object_name, FS_IDENTIFIER);
                if(filename_start)
                {
                    /* File system identifier is available in db_name*/
                    filename_start += strlen(FS_IDENTIFIER) - 1;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                    status = (STATUS)mkdir((const char *)filename_start, 0777);
#else
                    status = FEATURE_NOT_SUPPORTED;
#endif
                }
                else
                {

                 OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "OfsCreateDirectory",
                       "ERROR - File name does not have file system identifier"));

                }

                }
                break;

                case USBFS_SCHEME:
                {
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                    status = USBFS_Create_Dir(object_name);
#else
                    status = FEATURE_NOT_SUPPORTED;
#endif

                }
                break;

                case FFS_SCHEME:
                    ffs_err = COREFFS_CreateDirectory(dirname);
                    status = Ofs_ConvertFFStoOFSErr(ffs_err);
                break;
#ifdef SAM_USED
                /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                case HDD_SCHEME:
                    sam_client_id = OfsGetSAMClientID(dirname, &skip_client_id);
                    if(sam_client_id)
                    {
                        /* Create directory in SAM, skip the 'client_id' while passing name to SAM */
                        hdd_err = SAM_MkDir(sam_client_id, (BYTE *)(dirname + skip_client_id));
                        status = Ofs_ConvertHDDtoOFSErr(hdd_err);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u dirname:%s",sam_client_id, dirname));
                        status = ERR_OFS_SAM_INVALID_CLIENT;
                    }
                break;
#endif
                default:
                    status = ERR_OFS_INVALID_SCHEME;
                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != dirname)
            {
                APIPseudoFree(dirname);     /* free the memory allocated for dirname */
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsCreateDirectory",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsRemoveDirectory
 *  Description   : Removes a directory (or dir tree)in the USB mass
 *                  storage device in the path provided as input.
 *                  The directory should not be in use.
 *                  If the directory contains subdirs, files etc. the entire tree
 *                  with all contents will be removed.
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath    : Absolute path of the directory
 *                                    to be removed.
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsRemoveDirectory(UBYTE *object_name)
{
    STATUS status = NOT_OK;
    UBYTE               scheme;
    UBYTE               *dirname = NULL;
    ULONG               len = 0;
    FFS_ERROR           ffs_err;
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
    LONG                sam_client_id = 0U;
    USHORT              skip_client_id = 0U;
#endif
   char *filename_start = NULL;
    

    /* find the length of the name string */
    len = (int)strlen ((char*)object_name);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(object_name,
                                   &dirname,
                                   &scheme);

        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsCreateDirectory",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
             case LINUX_FS_SCHEME:        
               {

            /*For linux fs the path name is of the form  "linuxfs://tmp/tmpfs. This path name need to be converted 
            to standard linux format : "/tmp/tmpfs"*/
                filename_start = (char *)strstr(object_name, FS_IDENTIFIER);
                if(filename_start)
                {
                    /* File system identifier is available in db_name*/
                filename_start += strlen(FS_IDENTIFIER) - 1;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                status =  (STATUS)rmdir((const char *)filename_start);
#else
                status = FEATURE_NOT_SUPPORTED;
#endif
                }
                else
                {

                 OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "OfsCreateDirectory",
                       "ERROR - File name does not have file system identifier"));

                }

                }
                break;
                case USBFS_SCHEME:
                {
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                    status = USBFS_Remove_Dir(object_name);
#else
                    status = FEATURE_NOT_SUPPORTED;
#endif
                }
                break;
                case FFS_SCHEME:
                    ffs_err = (FFS_ERROR)COREFFS_DeleteDirectory(dirname);
                    status = Ofs_ConvertFFStoOFSErr(ffs_err);
                break;
#ifdef SAM_USED
                /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                case HDD_SCHEME:
                    sam_client_id = OfsGetSAMClientID(dirname, &skip_client_id);
                    if(sam_client_id)
                    {
                        /* Delete directory from SAM, skip the 'client_id' while passing name to SAM */
                        hdd_err = SAM_RmDir(sam_client_id, (BYTE *)(dirname + skip_client_id));
                        status = Ofs_ConvertHDDtoOFSErr(hdd_err);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u dirname:%s",sam_client_id, dirname));
                        status = ERR_OFS_SAM_INVALID_CLIENT;
                    }
                break;
#endif
                default:
                    status = ERR_OFS_INVALID_SCHEME;
                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != dirname)
            {
                APIPseudoFree(dirname);     /* free the memory allocated for dirname */
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsCreateDirectory",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}


/*******************************************************************************
*
*  Function Name : OfsIsDirectoryExists
*  Description   : check a directory (or dir tree)in the USB mass
*                  storage device in the path provided as input.
*                  
 *  Parameters    :INPUT:
*
*                  UBYTE *pPath    : Absolute path of the directory
*                                    to be check.
*
*                  OUTPUT:
*
*                   BOOLEAN  is_dir : return status 
*  Returns       : STATUS
*
******************************************************************************/

STATUS OfsIsDirectoryExists(UBYTE *object_name, BOOLEAN *is_dir)
{
        STATUS      status = NOT_OK;
        UBYTE       scheme;
        UBYTE       *dirname = NULL;
        ULONG       len = 0;
        
#ifdef SAM_USED
        SAM_STATUS  hdd_err = SAM_ERROR;
        ULONG       sam_client_id = 0U;
        USHORT      skip_client_id = 0U;
#endif

        *is_dir = FALSE;

        /* find the length of the name string */
        len = (int)strlen ((char*)object_name);
    
        /* if len of string not too long*/
        if (len < MAX_PATH_LEN)
        {
            /* Get the Cache dirname built in a dynamic buffer */
            status = OfsCacheNameBuild(object_name,
                                       &dirname,
                                       &scheme);
            if (status != OK)
            {
                OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "OfsIsDirectory",
                       "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));
    
                OfsError(OFS_BUILD_CACHE_NAME_FAILED);
            }
            else
            {
                switch (scheme)
                {
#ifdef SAM_USED
                    /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                    case HDD_SCHEME:
                        sam_client_id = OfsGetSAMClientID(dirname, &skip_client_id);
                        if(sam_client_id)
                        {
                            /* check directory from SAM, skip the 'client_id' while passing name to SAM */
                            hdd_err = SAM_IsDir(sam_client_id, (BYTE *)(dirname + skip_client_id), is_dir);
                            status = Ofs_ConvertHDDtoOFSErr(hdd_err);
                        }
                        else
                        {
                            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u dirname:%s",sam_client_id, dirname));
                            status = ERR_OFS_SAM_INVALID_CLIENT;
                        }
                    break;
#endif
                    default:
                        status = ERR_OFS_INVALID_SCHEME;
                        OfsError(OFS_SCHEME_NOT_SUPPORTED);
                    break;
                }
                if(NULL != dirname)
                {
                    APIPseudoFree(dirname);     /* free the memory allocated for dirname */
                }
            }
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "OfsIsDirectory",
                     "ERROR - OFS_PATH_LEN_TOO_LONG "));
    
            OfsError(OFS_PATH_LEN_TOO_LONG);
            status = ERR_OFS_UNSPECIFIED;
        }
        return status;
}


/*******************************************************************************
 *
 *  Function Name : OfsRemoveDirectoryWithCallback
 *  Description   : Removes a directory (or dir tree)in the USB mass
 *                  storage device in the path provided as input.
 *                  The directory should not be in use.
 *                  If the directory contains subdirs, files etc. the entire tree
 *                  with all contents will be removed.
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath    : Absolute path of the directory
 *                                    to be removed.
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsRemoveDirectoryWithCallback(UBYTE *object_name, void *pCallbackFn, void *payload)
{
    STATUS      status = NOT_OK;
    UBYTE       scheme;
    UBYTE       *dirname = NULL;
    ULONG       len = 0;
#ifdef SAM_USED
    SAM_STATUS  hdd_err = SAM_ERROR;
    ULONG       sam_client_id = 0U;
    USHORT      skip_client_id = 0U;
#endif

    /* find the length of the name string */
    len = (int)strlen ((char*)object_name);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(object_name,
                                   &dirname,
                                   &scheme);
        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsRemoveDirectoryWithCallback",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
#ifdef SAM_USED
                /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                case HDD_SCHEME:
                    sam_client_id = OfsGetSAMClientID(dirname, &skip_client_id);
                    if(sam_client_id)
                    {
                        /* Delete directory from SAM, skip the 'client_id' while passing name to SAM */
                        hdd_err = SAM_RmDirAsync(sam_client_id, (BYTE *)(dirname + skip_client_id), (Sam_RmDirCb)pCallbackFn, (SAMRmDirPL *) payload);
                        status = Ofs_ConvertHDDtoOFSErr(hdd_err);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u dirname:%s",sam_client_id, dirname));
                        status = ERR_OFS_SAM_INVALID_CLIENT;
                    }
                break;
#endif
                default:
                    status = ERR_OFS_INVALID_SCHEME;
                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
            }
            if(NULL != dirname)
            {
                APIPseudoFree(dirname);     /* free the memory allocated for dirname */
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsRemoveDirectoryWithCallback",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsRenameDirectory
 *  Description   : Cuurently not supported
 *
 ******************************************************************************/

STATUS OfsRenameDirectory(UBYTE *psrc, UBYTE *pdest)
{
    STATUS status = NOT_OK;
    UBYTE               scheme;
    UBYTE               *dirname = NULL;
    ULONG               len = 0;

    /* find the length of the name string */
    len = (int)strlen ((char*)psrc);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(psrc,
                                   &dirname,
                                   &scheme);
        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsCreateDirectory",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
                case USBFS_SCHEME:
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                    status = USBFS_Rename_Dir(psrc, pdest);
#else
                    status = FEATURE_NOT_SUPPORTED;
#endif
                break;

                default:
                    status = FEATURE_NOT_SUPPORTED;
                    OfsError(FEATURE_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != dirname)
            {
                APIPseudoFree(dirname);
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsCreateDirectory",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsChangeDirectoryMode
 *  Description   : Change mode of the directory to one of the folloeing given
 *                  as input:
 *                      READ_ONLY
 *                      READ_WRITE
 *
 *  Parameters    :INPUT:
 *
 *                  UBYTE *pPath            : Absolute path of the directory
 *                  OFS_FILESYS_MODE action : directory mode to be set
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OfsChangeDirectoryMode(UBYTE *pPath, OFS_FILESYS_MODE action)
{
    STATUS              status = NOT_OK;
    UBYTE               scheme;
    UBYTE               *dirname = NULL;
    ULONG               len = 0;

    /* find the length of the name string */
    len = (int)strlen ((char*)pPath);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache dirname built in a dynamic buffer */
        status = OfsCacheNameBuild(pPath,
                                   &dirname,
                                   &scheme);
        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                   "OfsCreateDirectory",
                   "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (scheme)
            {
                case USBFS_SCHEME:
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                    status = USBFS_Change_Dir(pPath, action);
#else
                    status = FEATURE_NOT_SUPPORTED;
#endif
                break;

                default:
                    status = FEATURE_NOT_SUPPORTED;
                    OfsError(FEATURE_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != dirname)
            {
                APIPseudoFree(dirname);
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsCreateDirectory",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}

