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
*  File Name           :    OfsClose.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS object close function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.13  $$Author:   SudiptoR  $$Date:   Jan 22 2007 18:52:12  $
*
******************************************************************************/
/* ANSI includes */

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

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#ifdef SAM_USED
#include "sam.h"
#endif
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "coredbg.h"

#ifdef BFS_USED
#include "bfs.h"
#endif /* #if BFS_USED */

/*******************************************************************************
 *
 *  Function Name : OFSClose
 *  Description   : Called only from APIOfsClose() in the context of the APP, to
 *                  close an open object.
 *                  Simply sends a OFS_EV_CLOSE_OBJECT event to the OFS task
 *                  to do the work.
 *
 *  Parameters    : object_tag      The reference to the object to be closed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSClose(OBJ_TAG object_tag)
{
    OFS_PL_CLOSE_OBJECT payload;
    USHORT              indx;
    STATUS              status;
    FFS_ERROR           ffs_err;
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
#endif
#ifdef LINUX_FS_ENABLE
    ULONG               posix_return_status = 0;
#endif /* LINUX_FS_ENABLE */


    /* check the Object tag is valid */
    status = OfsObjTagToIndex(object_tag, &indx);

    if (status != OK)
    {
        OfsError(OFS_INVALID_OBJ_TAG);
    }
    else
    {
        /* switch on scheme */
        switch (g_ofs_data.object_tag_list[indx].scheme)
        {
            case FFS_SCHEME:
                {
                    ffs_err = COREFFS_Close(g_ofs_data.object_tag_list[indx].fileID);
                    status = Ofs_ConvertFFStoOFSErr(ffs_err);

                    if (status == OK)
                    {
                        /* Free the object records since the object is closed */
                        OfsFreeObjectTag(indx);
                    }
                    else
                    {
                         OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                   "OFSClose",
                                   "OFSClose Failed status = %d",status ));
                    }
                }
            break;
#ifdef BFS_USED
            case BFS_SCHEME:
                {
                    status = BFS_API_Close((void*)(g_ofs_data.object_tag_list[indx].file_tag.ram_tag));
                    if (status == OK)
                    {
                        /* Free the object records since the object is closed */
                        OfsFreeObjectTag(indx);
                    }
                    else
                    {
                        /*BFS_API_Close will return -1 in case of faliure; so update the status with proper value*/
                        status = Ofs_GetLastBFSErrStatus(g_ofs_data.object_tag_list[indx].cache_filename);

                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                   "OFSClose",
                                   "OFSClose Failed status = %d",status ));
                    }
                }
            break;
#endif
#ifdef SAM_USED
            /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
            case HDD_SCHEME:
                {
                    hdd_err = SAM_Close(g_ofs_data.object_tag_list[indx].user_tag, (LONG)g_ofs_data.object_tag_list[indx].fileID);
                    status = Ofs_ConvertHDDtoOFSErr(hdd_err);

                    if (status == OK)
                    {
                        /* Free the object records since the object is closed */
                        OfsFreeObjectTag(indx);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                   "OFSClose",
                                   "SAM close failed status = %d",status ));
                    }
                }
            break;
#endif

#ifdef LINUX_FS_ENABLE
            /* TMPFS support for EPG ADS */
            case LINUX_FS_SCHEME:
                {
                    posix_return_status = (ULONG)close((int)g_ofs_data.object_tag_list[indx].fileID);
                    if(posix_return_status == 0)
                    {
                        status = OK;
                        /* Free the object records since the object is closed */
                        OfsFreeObjectTag(indx);
                    }
                    else
                    {
                        status = NOT_OK;
                        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                   "OFSClose",
                                   "closed failed for TMPFS file handle: %d",
                                    g_ofs_data.object_tag_list[indx].fileID ));
                    }
                }
            break;
#endif /* LINUX_FS_ENABLE */

            /*ULive01749669*/
            case ALLOCATED_SCHEME :
                {
                    OfsFreeObjectTag(indx);
                }
            break;
            default:
                payload.object_tag = object_tag;
                /* Post request to OFS task to actually close the object */
                OSQEasyPost(&payload,
                            sizeof(OFS_PL_CLOSE_OBJECT),
                            OFS_EV_QUEUE,
                            DUMMY_TASK,
                            OFS_TASK,
                            OFS_EV_CLOSE_OBJECT);
                /* This event is processed by OfsActionCloseObject() */
            break;
        }
    }
    return status;
}
/*******************************************************************************
 *
 *  Function Name : OFSSuspend
 *  Description   : Called only from APIOfsSuspendDownload() in the context of the FLM, to
 *                  pause an open object.
 *                  Simply sends a EV_OFS_OBJECT_DOWNLOAD_SUSPEND event to FLM task
 *                  to do the work.
 *
 *  Parameters    : object_tag      The reference to the object to be closed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSSuspend(OBJ_TAG object_tag)
{
    STATUS status = OK;
    OFS_PL_HTTP_SUSPEND_OBJECT http_suspend_obj_payload = {0};

    http_suspend_obj_payload.object_tag = object_tag;
    status = OfsActionSuspendObject(&http_suspend_obj_payload);
    return status;
}
/*******************************************************************************
 *
 *  Function Name : OfsActionCloseObject
 *  Description   : Called in the context of the OFS task to process a
 *                  OFS_EV_CLOSE_OBJECT event sent by the APP from OfsClose().
 *
 *  Parameters    : payload       containing...
 *                  object_tag  ...the reference to the object to be closed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsActionCloseObject(OFS_PL_CLOSE_OBJECT *payload)
{
    USHORT  indx;
    STATUS  status;
#ifdef HTTPC_USED
    OBJ_TAG object_tag;
#endif  /* HTTPC_USED */


    status = OfsObjTagToIndex(payload->object_tag, &indx);

    if (status == OK)
    {
        /* switch on scheme */
        switch (g_ofs_data.object_tag_list[indx].scheme)
        {
            case FILE_SCHEME:
                /* Free tag resources, close file, unlock cache */
                OfsFreeObjectTag((USHORT)indx);
            break;

            case DSMCC_SCHEME:
                /* close dsmcc object*/
                status = OfsDsmccCloseObject(indx);
                /*status already converted*/
                /* Free tag resources, close file, unlock cache */
                OfsFreeObjectTag((USHORT)indx);
            break;

#ifdef HTTPC_USED
            case HTTP_SCHEME:
            case HTTPS_SCHEME:
                status = OfsHttpCloseObject(indx);
                /* we must wait for the HTTP response message before freeing
                            the object tag and unlocking memory if the object is in use */
                if (status != ERR_OFS_OBJ_IN_USE)
                {
                    if(g_ofs_data.object_tag_list[indx].object_type_tag != NULL)
                    {
                        CMIMemoryRelease(&(g_ofs_data.object_tag_list[indx].object_type_tag));

                        /* ULive01149729 - CLONE of 1131052: [PTM][LIVE]: AV freez
                                            observed on ABR service
                           in time shift viewing [Kept for overnight] */
                        g_ofs_data.object_tag_list[indx].object_type_tag = NULL;
                    }

                    /* Free the http header cache only if we did not cache the obj successfully */
                    if(g_ofs_data.object_tag_list[indx].cache_index == OFS_CACHE_INVALID_INDEX)
                    {
                        object_tag = OFS_INDEX_TO_TAG(indx);

                        OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP);
                        OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_STD_HTTP);

                        OfsCacheFreeHttpHeaderEntry(object_tag);
                    }

                    /* Free tag resources, unlock cache */
                    OfsFreeObjectTag((USHORT)indx);
                }
                else if(g_ofs_data.object_tag_list[indx].cache_index == OFS_CACHE_INVALID_INDEX)
                {
                    object_tag = OFS_INDEX_TO_TAG(indx);

                    OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP);
                    OfsCacheFreeHttpHeaderMemory(object_tag, HTTP_HEADER_TYPE_ENTRY_STD_HTTP);

                    OfsCacheFreeHttpHeaderEntry(object_tag);
                }
            break;
#endif  /* HTTPC_USED */

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
            case USBFS_SCHEME:
                /* Free tag resources, close file, unlock cache */
                status = OfsCloseUsbfsObject(indx);
                OfsFreeObjectTag((USHORT)indx);
            break;
#endif
            case ARCHIVE_SCHEME:
                /* Free tag resources, close file, unlock cache */
                OfsFreeObjectTag(indx);
            break;

            default:
                OfsError(OFS_SCHEME_NOT_SUPPORTED);
                status = ERR_OFS_INVALID_SCHEME;
            break;
        }
    }
    /* Do nothing with the status value */
}

/*******************************************************************************
 *
 *  Function Name : OfsCloseSourceArchive
 *  Description   : Close the source Archive object
 *
 *  Parameters      obj_tag              Object tag for the source archive
 *                  source_archive_obj   Reference for the archive obj data
 *
 *  Changes       :  Closes the archive that was opened
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS OfsCloseSourceArchive(OBJ_TAG object_tag, UBYTE *source_archive_obj)
{
    USHORT indx = 0;
    STATUS status = NOT_OK;
    OBJECT_LIST *object_entry = NULL;

    status = OfsObjTagToIndex(object_tag, &indx);

    /* If archive object is found */
    if(OK == status)
    {
        object_entry = &g_ofs_data.object_tag_list[indx];

        switch(object_entry->scheme)
        {
            case DSMCC_SCHEME:
                /* Retrieve the reference of source archive object from FM */
                status = OfsCloseSourceArchiveFromFM(object_entry->cache_filename, indx);
                break;

#ifdef HTTPC_USED
            case HTTP_SCHEME:
            case HTTPS_SCHEME:
                /* HTTP source archive object should be in cache. Retrieve from Cache. */
                status = OfsCacheMemoryUnlock(object_entry->cache_index);
                break;
#endif /* HTTPC_USED */
            case ARCHIVE_SCHEME:
                /* Archive scheme is core internal scheme. Cannot exist in downloadable objects */
            case FILE_SCHEME:
            case USBFS_SCHEME:
                status = ERR_OFS_SCHEME_NOT_AVAILABLE;
                break;

            default:
                status = ERR_OFS_INVALID_SCHEME;
                break;
        }

        NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,"OfsCloseSourceArchive",
             "ofs_scheme = %d cache_entry_status = %d", object_entry->scheme, status));

    }
    else
    {
        status = ERR_OFS_INVALID_OBJECT_TAG;
        NSA_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"OfsCloseSourceArchive",
              "ERROR - OfsObjTagToIndex() failed "));
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : OfsActionSuspendObject
 *  Description   : Called in the context of the OFS task to process a
 *                  OFS_EV_HTTP_SUSPEND_OBJECT event sent by the APP from OFSSuspend().
 *
 *  Parameters    : payload       containing...
 *                  object_tag  ...the reference to the object to be closed
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OfsActionSuspendObject(OFS_PL_HTTP_SUSPEND_OBJECT *payload)
{
    USHORT  indx;
    STATUS  status = NOT_OK;

    OFS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
               "OfsActionSuspendObject",
               "OfsActionSuspendObject entry " ));

    status = OfsObjTagToIndex(payload->object_tag, &indx);

    if (status == OK)
    {
        /* switch on scheme */
        switch (g_ofs_data.object_tag_list[indx].scheme)
        {
#ifdef HTTPC_USED
            case HTTP_SCHEME:
            case HTTPS_SCHEME:

                status = OfsHttpSuspendObject(indx);

                OFS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                           "OfsActionSuspendObject",
                           "OfsHttpSuspendObject  status = %d",status ));

            break;
#endif /*HTTPC_USED*/
            default:
                status = NOT_OK;

                OFS_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                           "OfsActionSuspendObject",
                           "OfsHttpSuspendObject Invalid scheme . status = %d",status ));
            break;
        }
    }

    return status ;
}
