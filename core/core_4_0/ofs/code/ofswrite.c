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
*  File Name           :    OFSWrite.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS write function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.7  $$Author:   DuplockP  $$Date:   Nov 15 2002 11:40:20  $
*
******************************************************************************/
#include <errno.h>

#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apirtc.h"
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
#include "ffs.h"
#include "ofsevent.h"
#include "dsmevent.h"
#include "apievent.h"
#include "apixdbg.h"

#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"
#include "coredbg.h"
#include "coretask.h"

#ifdef BFS_USED
#include "bfs.h"
#endif

/*******************************************************************************
 *  Function Name    : OfsWriteSendNotifcation
 *  Description      : This is called to notify client of the success or failure
 *                     of the write operation.
 *    Parameters     : IN:
 *                        USHORT index           : identifier to object tag of the file.
 *                        ULONG bytes_written  : number of bytes actually written
 *                        STATUS status           : indication of successs or failure of write
 *                                                                      operation.
 ******************************************************************************/
void OfsWriteSendNotifcation(USHORT index, ULONG bytes_written , STATUS status)
{
    PL_OFS_WRITE_OBJ pl;

    /* send message to client */
    pl.object_tag  = OFS_INDEX_TO_TAG(index);
    pl.bytes_written = bytes_written;
    pl.status = status;

     if (g_ofs_data.object_tag_list[index].send_event.send_event.client_ev_queue != NULL)
     {
           OfsSendEventToClient(&g_ofs_data.object_tag_list[index].send_event,
                             EV_OFS_OBJECT_WRITE,
                             &pl,
                             sizeof(PL_OFS_WRITE_OBJ));
     }

     OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "OfsWriteNotification",
             "Length of bytes written %lu, status = 0x%X ", pl.bytes_written,status));

}

/*******************************************************************************
 *
 *  Function Name    : OfsActionWriteObject
 *  Description      : Handles the event OFS_EV_WRITE_OBJECT within the context of
 *                     the OFS task, sent in the App context from OFSWrite().
 *
 ******************************************************************************/

void OfsActionWriteObject(OFS_PL_WRITE_OBJECT *payload)
{
    USHORT       index;
    STATUS       status = ERR_OFS_UNSPECIFIED;

    status = OfsObjTagToIndex(payload->object_tag, &index);

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
               "OfsActionWriteObject",
               "ERROR - OFS_INVALID_OBJ_TAG"));

        /*Notify Application of the success or failure of the write operation*/
        OfsWriteSendNotifcation(index,payload->length,status);
    }
    else
    {
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
        status = OfsWriteUsbObject(payload->object_tag, payload->buffer,payload->length);
#endif
    }
}

/*******************************************************************************
 *
 *  Function Name : OFSWRite
 *  Description      : ofs object write function
 *
 *  Parameters     : object_tag  A referance to the object
 *                          buffer        Where the data is
 *                          size           The data size
 *  Changes         :
 *  Returns           : STATUS
 *
 ******************************************************************************/
STATUS OFSWrite (OBJ_TAG object_tag,
                   void *buffer,
                   ULONG bytes_to_write,
                   ULONG *bytes_written,
                   BOOLEAN sync_flag)

{
    STATUS              status;
    USHORT              indx;
    ULONG               len = 0;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    OFS_PL_WRITE_OBJECT payload;
#endif
    FFS_ERROR           ffs_err;
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
#endif
#ifdef BFS_USED
    LONG                bfs_bytes_written_cout = 0;
#endif /* #ifdef BFS_USED */

    /* validate object tag  and finding the schema*/
    status = OfsObjTagToIndex(object_tag, &indx);

    if (status == OK)
    {
        /* switch on scheme */
        switch (g_ofs_data.object_tag_list[indx].scheme)
        {
            case FILE_SCHEME:
                if(sync_flag == FALSE)
                {
                    /* write to file */
                    status = FMWrite (buffer, bytes_to_write, &g_ofs_data.object_tag_list[indx].file_tag, &len);

                    /* convert the returned status to ofs status */
                    status = OfsConvertFileStatus (status);
                    if (status == OK)
                    {
                        bytes_to_write = len;
                    }
                }
                else
                {
                    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                }
                break;

            case DSMCC_SCHEME:
                /* Can't write to the DSMCC */
                OfsError(OFS_DSMCC_OBJECT_WRITE);
                status = ERR_OFS_INVALID_REQ;
                break;

            case HTTP_SCHEME:
                /* Can't write to the HTTP */
                OfsError(OFS_HTTP_OBJECT_WRITE);
                status = ERR_OFS_INVALID_REQ;
                break;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
            case USBFS_SCHEME:
                if(sync_flag == FALSE)
                {
                    payload.object_tag = object_tag;
                    payload.buffer = (UBYTE *) buffer;
                    payload.length = bytes_to_write;
                    /* Post request to OFS task to write to the object */
                    OSQEasyPost(&payload,
                                sizeof(OFS_PL_WRITE_OBJECT),
                                OFS_EV_QUEUE,
                                DUMMY_TASK,
                                OFS_TASK,
                                OFS_EV_WRITE_OBJECT);
                    /* This event is processed by OfsActionWriteObject() */
                }
                else
                {
                    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                }
                break;

            case LINUX_FS_SCHEME:
                if(sync_flag == TRUE)
                {
                    *bytes_written = write(g_ofs_data.object_tag_list[indx].fileID,(UBYTE *)buffer , bytes_to_write);
                    if(*bytes_written <= 0)
                    {
                        *bytes_written = 0;
                        status = ERR_OFS_UNSPECIFIED;
                        /* An error occurred, the reason is in errno */
                        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                 "OFSWriteObject",
                                 "ERROR - TMPFS write return ERROR : %s", strerror(errno)));
                    }
                }
                else
                {
                    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                }
                break;
#endif
            case FFS_SCHEME:
                {
                    if(sync_flag == TRUE)
                    {
                        ffs_err = COREFFS_Write(g_ofs_data.object_tag_list[indx].fileID,
                                               g_ofs_data.object_tag_list[indx].off_set,
                                               (UBYTE *)buffer,
                                               bytes_to_write,
                                               0);

                        status = Ofs_ConvertFFStoOFSErr(ffs_err);

                        if(status != OK)
                        {
                            *bytes_written = 0;
                            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                     "OFSWrite",
                                     "ERROR - COREFFS_Write return status = %d",status));
                        }
                        else
                        {
                            /* we need to store off_set value to globle DB */
                            g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + bytes_to_write;
                            *bytes_written = bytes_to_write;
                        }

                    }
                    else
                    {
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
                break;
#ifdef BFS_USED
            case BFS_SCHEME:
                {

                    if(sync_flag == TRUE)
                    {
                        bfs_bytes_written_cout = BFS_API_Write(buffer,
                                                               bytes_to_write,
                                                               (g_ofs_data.object_tag_list[indx].file_tag.ram_tag));

                        if(bfs_bytes_written_cout > 0)
                        {
                            status = OK;

                            *bytes_written = bfs_bytes_written_cout;

                            /* we need to store off_set value to globle DB */
                            g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + bfs_bytes_written_cout;
                        }
                        else
                        {
                            status = Ofs_GetLastBFSErrStatus(g_ofs_data.object_tag_list[indx].cache_filename);

                            *bytes_written = 0;
                            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                     "OFSWrite",
                                     "ERROR - COREFFS_Write failed= %d",status ));
                        }
                    }
                    else
                    {
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
                break;
#endif /* #ifdef BFS_USED */
#ifdef SAM_USED
            /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
            case HDD_SCHEME:
                {
                    if(sync_flag == TRUE)
                    {
                        hdd_err = SAM_Write(g_ofs_data.object_tag_list[indx].user_tag,
                                           (LONG)g_ofs_data.object_tag_list[indx].fileID,
                                           (BYTE *)buffer,
                                           (LONG)bytes_to_write,
                                           (LONG *)bytes_written);

                        status = Ofs_ConvertHDDtoOFSErr(hdd_err);

                        if(status != OK)
                        {
                            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                     "OFSWrite",
                                     "ERROR - SAM_Write return status = %d",status));
                        }
                        else
                        {
                            /* store this value to globle DB */
                            g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + *bytes_written;
                        }
                    }
                    else
                    {
                        /* To be implemented in future */
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
            break;
#endif
            default:
                /*Not expected to come here*/
                status = ERR_OFS_INVALID_SCHEME;
                OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
        }
    }
    return (status);
}

