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
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsRemov.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OBR object remove function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.8  $$Author:   DuplockP  $$Date:   Nov 15 2002 11:38:52  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apirtc.h"
#include "apixdbg.h"

#include "coredbg.h"

#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#ifdef SAM_USED
#include "sam.h"
#endif
#include "ofs.h"
#include "ffs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
#include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"

#ifdef BFS_USED
#include "bfs.h"
#endif


/*******************************************************************************
 *
 *  Function Name : OFSRemove
 *  Description   : remove an object from a stream
 *
 *  Parameters    :
 *                  object_name         The name of the object to remove
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSRemove (const UBYTE *object_name)
{
    STATUS              status = ERR_OFS_UNSPECIFIED;
    int                 len;
    UBYTE               scheme;
    UBYTE               *filename = NULL;
    FFS_ERROR           ffs_err;
#ifdef BFS_USED
    BFS_PARTITION_TYPE  bfs_partition_type = BFS_PARTITION_INVALID;
#endif /* #ifdef BFS_USED */
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
    BOOLEAN             obj_open_status = FALSE;
    LONG                sam_client_id = 0;
    USHORT              skip_client_id = 0U;
#endif


    /* find the length of the name string */
    len = (int)strlen ((char*)object_name);

    /* if len of string not too long*/
    if (len < MAX_PATH_LEN)
    {
        /* Get the Cache Filename built in a dynamic buffer */
        status = OfsCacheNameBuild(object_name,
                                   &filename,
                                   &scheme);

        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                     "OFSRemove",
                     "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "OFSRemove",
                     "Removing file name %s",filename));


            switch (scheme)
            {
                case FILE_SCHEME:
                    /* pass in the path and file name not including the scheme */
                    status = FMRemove (&object_name[FILE_SCHEME_TAG_LEN]);

                    /* convert the returned status to ofs status */
                    status = OfsConvertFileStatus (status);
                break;

                case DSMCC_SCHEME:
                    /* no object remove in dsmcc*/
                    OfsError(OFS_DSMCC_OBJECT_REMOVE);
                    status = ERR_OFS_INVALID_REQ;
                break;

                case HTTP_SCHEME:
                    /* no object to remove in http so OK */
                    OfsError(OFS_HTTP_OBJECT_REMOVE);
                    status = ERR_OFS_INVALID_REQ;
                break;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                case USBFS_SCHEME:
                case LINUX_FS_SCHEME:
                    status = OfsRemoveUsbfsObject(filename);
                break;
#endif
                case ARCHIVE_SCHEME:
                    status = ERR_OFS_INVALID_REQ; /*content in the archive cannot be removed */
                break;

                case FFS_SCHEME:
                    /* Get the Cache Filename built in a dynamic buffer */
                    ffs_err = COREFFS_Delete(filename);
                    status = Ofs_ConvertFFStoOFSErr(ffs_err);
                break;

#ifdef BFS_USED
            case BFS_SCHEME:
                /*Identify partition to make sure if the request is for proper partition*/
                bfs_partition_type = BFS_Identify_Partition((const char *)filename);
                if(BFS_PARTITION_A == bfs_partition_type)
                {
                    status = ERR_OFS_ACCESS_FORBIDDEN;
                }
                else
                {
                    status = BFS_API_Delete((char *)filename);
                    if(status != OK)
                    {
                        /*BFS_API_Seek will return -1 if it failed; so update the status with proper value*/
                        status = Ofs_GetLastBFSErrStatus(filename);
                    }
                }
                break;
#endif /* BFS_USED */
#ifdef SAM_USED
                /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                case HDD_SCHEME:
                    obj_open_status = IsOfsObjOpen(filename);
                    if(obj_open_status == TRUE)
                    {
                        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "OFSRemove",
                             "File %s In Use ERROR",filename));
                        status = ERR_OFS_OBJ_IN_USE;
                    }
                    else
                    {
                        sam_client_id = OfsGetSAMClientID(filename, &skip_client_id);
                        if(sam_client_id)
                        {
                            /* Delete file from SAM, skip the 'client_id' while passing name to SAM */
                            hdd_err = SAM_Delete(sam_client_id, (BYTE *)(filename+skip_client_id));
                            status = Ofs_ConvertHDDtoOFSErr(hdd_err);
                        }
                        else
                        {
                            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u filename:%s",sam_client_id, filename));
                            status = ERR_OFS_SAM_INVALID_CLIENT;
                        }
                    }
                break;
#endif
                default:
                    status = ERR_OFS_INVALID_OBJECT_TAG;
                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
            }
            /* CQ1138092: Memory Leak found here */
            if(NULL != filename)
            {
                APIPseudoFree(filename);
            }
        }
    }
    return (status);
}


