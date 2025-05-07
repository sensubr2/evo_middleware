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
*  File Name           :    OfsRead.c
*  Author              :    Yvonne Mendonsa
*  Originated          :
*
*  Description         :    OFS object read function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.34  $$Author:   yvonnem  $$Date:   Jul 08 2005 19:00:48  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <ctype.h>
#include <errno.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/*API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "api_ffs.h"
#include "apirtc.h"

/*Intermodule includes */
#include "file.h"
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "rtc.h"
#include "dsmevent.h"
#include "ofs.h"
#include "ffs.h"
#include "ofsevent.h"
#include "httpcevt.h"
#include "httpc.h"
#ifdef SAM_USED
#include "sam.h"
#endif

/*Intramodule includes */
#ifdef HTTPC_USED
  #include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofserr.h"
#include "coretask.h"
#include "coredbg.h"

#ifdef BFS_USED
#include "bfs.h"
#endif


/*******************************************************************************
 *
 *  Function Name : OfsReadSendSuccessNotification
 *  Description   : This is called to notify client of the success
 *                  of the read operation.
 *
 *  Parameters    : USHORT indx     : indx of object in the object_tag_list
 *                  UBYTE *buffer   : pointer to buffer containing data that is read.
 *                  LONG bytes_read : number of bytes succesfully read.
 *                  STATUS status   : return status of the read operation.
 *
 *  Returns       : void
 *
 ******************************************************************************/
void OfsReadSendSuccessNotification(USHORT indx, UBYTE *buffer, LONG bytes_read , STATUS status)
{
      PL_OFS_CHUNK_ACQUIRED pl;

      /* send message to client */
      pl.object_tag  = OFS_INDEX_TO_TAG(indx);
      pl.chunk_start_address = buffer;
      pl.chunk_size = (ULONG)bytes_read;
      pl.flag = (ULONG)status;

       if (g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
       {
            OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                               EV_OFS_CHUNK_ACQUIRED,
                               &pl,
                               sizeof(PL_OFS_CHUNK_ACQUIRED));
       }

       OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "OfsReadSuccessNotification",
                   "Object_tag = 0x%X , Length of bytes read %lu, status = 0x%X ",pl.object_tag,pl.chunk_size,status));

}

/*******************************************************************************
 *
 *  Function Name : OfsReadSendFailNotification
 *  Description   : This is called to notify client of the failure
 *                  of the read operation.
 *
 *  Parameters    : USHORT indx  :  indx of object in the object_tag_list
 *                  STATUS status : return status of the read operation.
 *
 *  Returns       : void
 *
 ******************************************************************************/
void OfsReadSendFailNotification(USHORT indx, STATUS status)
{
      PL_OFS_OBJECT_NOT_ACQUIRED pl;

      /* send message to client */
      pl.object_tag  = OFS_INDEX_TO_TAG(indx);
      pl.status = status;

       if (g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
       {
            OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                               EV_OFS_OBJECT_NOT_ACQUIRED,
                               &pl,
                               sizeof(PL_OFS_OBJECT_NOT_ACQUIRED));
       }

       OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "OfsReadFailNotification",
                   "Object_tag = 0x%X , status = 0x%X ",pl.object_tag,status));

}

/*******************************************************************************
 *
 *  Function Name    : OFSReadObject
 *  Description      : Posts event to http stack for reading data into the buffer.
 *
 *  Parameters       : OBJ_TAG p_object_tag, char * buffer, ULONG length
 *  Changes          :
 *  Returns          : status
 *
 ******************************************************************************/
STATUS OFSReadObject(OBJ_TAG p_object_tag, UBYTE* buffer, ULONG bytes_to_read, ULONG *bytes_read, BOOLEAN sync_flag)
{
    STATUS              status = ERROR;
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
    OFS_PL_READ_OBJECT  payload;
#endif
    USHORT              indx;
    FFS_ERROR           ffs_err;
    ULONG               length = bytes_to_read;
#ifdef BFS_USED
    LONG                bfs_bytes_read_cout = 0;
#endif /* #ifdef BFS_USED */
#ifdef SAM_USED
    SAM_STATUS          hdd_err = SAM_ERROR;
#endif

    /* check the Object tag is valid */
    status = OfsObjTagToIndex(p_object_tag, &indx);

    if (status != OK)
    {
        OfsError(OFS_INVALID_OBJ_TAG);
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "OFSReadObject",
                 "scheme = %u ",g_ofs_data.object_tag_list[indx].scheme));

        switch (g_ofs_data.object_tag_list[indx].scheme)
        {
            case HTTP_SCHEME:
#ifdef HTTPC_USED
                if((buffer != NULL) && (length > 0))
                {
                    if(sync_flag == FALSE)
                    {
                        HTTReadObject(p_object_tag,
                            buffer,
                            length,
                            TRUE);
                        status = OK;
                    }
                    else
                    {
                        /* To be implemented in future */
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
#endif
            break;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
            case USBFS_SCHEME:
                if(sync_flag == FALSE)
                {
                    payload.object_tag = p_object_tag;
                    payload.buffer = buffer;
                    payload.length = length;
                    /* Post request to OFS task to actually read the object */
                    OSQEasyPost(&payload,
                                sizeof(OFS_PL_READ_OBJECT),
                                OFS_EV_QUEUE,
                                DUMMY_TASK,
                                OFS_TASK,
                                OFS_EV_READ_OBJECT);
                    /* This event is processed by OfsActionReadObject() */
                    status = OK;
                }
                else
                {
                    /* To be implemented in future */
                    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                }
                break;
#endif

#ifdef LINUX_FS_ENABLE
            case LINUX_FS_SCHEME:
                if ((sync_flag == TRUE) && (length > 0))
                {
                    *bytes_read = read(g_ofs_data.object_tag_list[indx].fileID, (void *)buffer, length);
                    if(*bytes_read == 0)
                    {
                        status = ERR_OFS_UNSPECIFIED;
                        /* An error occurred, the reason is in errno */
                        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                 "OFSReadObject",
                                 "ERROR - TMPFS read return ERROR : %s", strerror(errno)));
                    }
                    else
                    {
                        status = OK;
                    }
                }
                else
                {
                    /* To be implemented in future */
                    status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                }
                break;
#endif

            case FFS_SCHEME:
                {
                    if(sync_flag == TRUE)
                    {
                        ffs_err = COREFFS_Read(g_ofs_data.object_tag_list[indx].fileID,
                                              g_ofs_data.object_tag_list[indx].off_set,
                                              buffer,
                                              &length);

                        status = Ofs_ConvertFFStoOFSErr(ffs_err);

                        *bytes_read = length;

                        if(status != OK)
                        {
                            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                     "COREFFS_Read",
                                     "ERROR - COREFFS_Read return status = %d",status));
                        }
                        else
                        {
                            /* COREFFS_Read will modify 'bytes_to_read' with the actual data read.
                                                  this will happen only if COREFFS_Read returns OK.
                                                  SO we need to store this value to globle DB */
                            g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + *bytes_read;
                        }
                    }
                    else
                    {
                        /* To be implemented in future */
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
            break;

#ifdef BFS_USED
            case BFS_SCHEME:
                {
                    if(sync_flag == TRUE)
                    {
                        bfs_bytes_read_cout = BFS_API_Read(buffer,
                                                           length,
                                                           ((BFS_FILE*)(g_ofs_data.object_tag_list[indx].file_tag.ram_tag)));

                        /*In case of APIOfsReadObjectEx we need to return the count of sucessfully read bytes*/
                        *bytes_read = bfs_bytes_read_cout;

                        /*Success Case: number of bytes of data that is read.
                        Failure Case: 0(zero)*/
                        if (bfs_bytes_read_cout != 0)
                        {
                            status = OK;
                            /* we need to store off_set value to globle DB */
                            g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + bfs_bytes_read_cout;
                        }
                        else
                        {
                            status = Ofs_GetLastBFSErrStatus(g_ofs_data.object_tag_list[indx].cache_filename);

                            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                       "OfsActionCloseObject",
                                       "COREFFS_Close Failed status = %d",status ));
                        }
                    }
                    else
                    {
                        /* To be implemented in future */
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
                       hdd_err = SAM_Read(g_ofs_data.object_tag_list[indx].user_tag,
                                          (LONG)(g_ofs_data.object_tag_list[indx].fileID),
                                          (BYTE *)buffer,
                                          (LONG)length,
                                          (LONG *)bytes_read);

                       status = Ofs_ConvertHDDtoOFSErr(hdd_err);

                       if(status != OK)
                       {
                           OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "OFSReadObject",
                                    "ERROR - SAM_Read return status = %d",status));
                       }
                       else
                       {
                           /* store this value to globle DB */
                           g_ofs_data.object_tag_list[indx].off_set = g_ofs_data.object_tag_list[indx].off_set + *bytes_read;
                       }
                   }
                   else
                   {
                       /* To be implemented in future */
                       status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                       OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                     "OFSReadObject",
                                     "ERROR - SAM_Read return status = %d",status));
                   }
               }
            break;
#endif
            case FILE_SCHEME:
                {
                    if (sync_flag == TRUE)
                    {
                        status = OfsConvertFileStatus(FMRead((void *) buffer,
                                                      bytes_to_read,
                                                      &g_ofs_data.object_tag_list[indx].file_tag,
                                                      bytes_read));
                    }
                    else
                    {
                        /* To be implemented in future */
                        status = ERR_OFS_FEATURE_NOT_SUPPORTED;
                    }
                }
                break;

            default:
                status = ERR_OFS_SCHEME_NOT_AVAILABLE;
            break;
        }
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : OfsActionReadObject
 *  Description   : Handles the event OFS_EV_READ_OBJECT within the context of
 *                  the OFS task, sent in the App context from OFSRead().
 *
 *  Parameters    : IN:
 *                      OFS_PL_READ_OBJECT *payload : payload containing the
 *                  object tag, length of bytes to be read and and allocated
 *                  buffer to be filled with the bytes read.
 *
 ******************************************************************************/

void OfsActionReadObject(OFS_PL_READ_OBJECT *payload)
{
      USHORT       indx;
      STATUS       status = ERR_OFS_UNSPECIFIED;
      LONG          bytes_read = 0;

      status = OfsObjTagToIndex(payload->object_tag, &indx);

      if (status != OK)
      {

        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "OfsActionReadObject",
                 "ERROR - OFS_INVALID_OBJ_TAG"));

        OfsError(OFS_INVALID_OBJ_TAG);

      }
      else
      {

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))

        status = OfsReadUsbfsObject(payload->object_tag, payload->buffer, payload->length,&bytes_read);

#endif

      }

      if ((status == OFS_CHUNK_ARRIVED) || (status == OFS_FINAL_CHUNK_ARRIVED))
      {
        /*Notify client of the success of the read operation*/
          OfsReadSendSuccessNotification(indx,payload->buffer,bytes_read,status);
      }
      else
      {
        /*Notify client of the failure of the read operation*/
         OfsReadSendFailNotification(indx,status);

      }

}

