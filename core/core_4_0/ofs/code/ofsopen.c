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
*  File Name           :    OfsOpen.c
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    OFS object open function
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.34  $$Author:   bharathirajak  $$Date:   Jul 08 2005 19:00:48  $
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include <errno.h>


/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "cmi_cmm.h"
#include "file.h"
#include "rtc.h"
#include "dsmevent.h"
#ifdef SAM_USED
#include "sam.h"
#endif
#ifdef HTTPC_USED
#include "ip_util.h"
#endif
#include "ofs.h"
#include "ffs.h"
#include "bfs.h"
#include "ofsevent.h"
#ifdef HTTPC_USED
#include "httpcevt.h"
#endif
#include "ofs_int.h"
#include "ofslinuxfsutil.h"
#include "ofserr.h"
#include "coretask.h"
#include "httpc.h"
#include "strlib.h"
#include "coredbg.h"
#include "hditype.h"

#define OFS_OBJ_PROP_TIMEOUT        (200)
#define NSA_SIGNATURE_LENGTH        (12) /* Including NULL terminator */
#define NSA_SIGNATURE               "NDS-ARCHIVE"
#define NSA_ARCHIVE_EXTENSION       ".nsa"
#define NSA_MASTER_HEADER_SIZE      (32) /* Fixed size for Initial version */
#define NSA_BASE_HEX                (16)
#define NSA_CHECKSUM_VERFICATION_ENABLED (1)

#ifdef BFS_USED
#define SKIPPED_BFS_SCHEME_LENGTH 6
#endif
/* the list of valid schemes */
static const SCHEME_LIST scheme_list [] =
{
  {FILE_SCHEME,     FILE_SCHEME_TAG_LEN,    (UBYTE *)FILE_SCHEME_TAG},
  {DSMCC_SCHEME,    DSMCC_SCHEME_TAG_LEN,   (UBYTE *)DSMCC_SCHEME_TAG},
  {HTTP_SCHEME,     HTTP_SCHEME_TAG_LEN,    (UBYTE *)HTTP_SCHEME_TAG},
  {HTTPS_SCHEME,    HTTPS_SCHEME_TAG_LEN,   (UBYTE *)HTTPS_SCHEME_TAG},
  #if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG1},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG2},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG3},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG4},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG5},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG6},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG7},
  {USBFS_SCHEME,    USBFS_SCHEME_TAG_LEN,   (UBYTE *)USBFS_SCHEME_TAG8},
  {LINUX_FS_SCHEME,  LINUX_FS_SCHEME_TAG_LEN,(UBYTE *)LINUX_FS_SCHEME_TAG}, /*YM:*/
  #endif
  {ARCHIVE_SCHEME,  ARCHIVE_SCHEME_TAG_LEN, (UBYTE *)ARCHIVE_SCHEME_TAG},
  {FFS_SCHEME,      FFS_SCHEME_TAG_LEN,     (UBYTE *)FFS_SCHEME_TAG},
#ifdef BFS_USED
  {BFS_SCHEME,      BFS_SCHEME_TAG_LEN,     (UBYTE *)BFS_SCHEME_TAG},
#endif /* BFS_USED */
#ifdef SAM_USED
  {HDD_SCHEME,      HDD_SCHEME_TAG_LEN,     (UBYTE *)HDD_SCHEME_TAG},
#endif
  /* add new schemes above this line */
  {NO_SCHEME,       0,                      NULL}
};


#ifdef HTTPC_USED
#ifndef OFS_HTTP_DEFAULT_CACHE_LIFETIME      /* this define is project configurable if not defined 5 mins will be used*/
#define OFS_HTTP_DEFAULT_CACHE_LIFETIME     (5 * 60) /* how long a cache item remains up-to-date (seconds) */
#endif
#endif

/*Local Functions*/
static STATUS OfsRequestOpenObject(const UBYTE *object_name, UBYTE *open_mode,  ULONG object_size,
    OBJ_TAG *p_object_tag, SEND_EVENT_TYPE send_event_type, OFS_CLIENT send_event);
static STATUS OpenFileObject(UBYTE *cache_filename, UBYTE *open_mode, ULONG *object_size, USHORT indx, UBYTE **file_base, BOOLEAN sync_post);
static STATUS OpenDsmccObject(OFS_PL_OPEN_OBJECT *object, UBYTE *cache_filename, USHORT indx);
#ifdef HTTPC_USED
static STATUS OpenHttpObject(OFS_PL_OPEN_OBJECT *object, UBYTE *cache_filename, USHORT indx);
#endif /* HTTPC_USED */

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
static BOOLEAN IsIPAddressAcquiredForAnyInterface(NW_DEV_TYPE *nw_dev_type);
#endif

static STATUS OpenArchiveObject(UBYTE *obj_name, USHORT indx);
static STATUS OfsOpenSourceArchive(OBJ_TAG object_tag, UBYTE **source_archive_obj);
static void OfsGetArchiveObjTag(UBYTE **obj_name, OBJ_TAG *object_tag);
static STATUS OfsGetArchiveType(OFS_PL_OBJECT_PROPERTY *ofs_pl_obj);

static STATUS ReadArchiveMasterHeader(UBYTE *source_archive_obj, OFS_ARCHIVE_INFORMATION *archive_obj_info);
static STATUS ReadArchiveInformation(OBJ_TAG obj_tag, UBYTE *source_archive_obj, OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info);
static STATUS UnArchiveSourceAndFindObject(UBYTE *obj_full_name, UBYTE *src_obj_ptr, UBYTE **obj_data, ULONG *obj_size);
static ULONG RetrieveULONGFromBuffer(UBYTE *buf);
static USHORT RetrieveUSHORTFromBuffer(UBYTE *buf);
/* Now, using the crc32() from GFX module. Can be changed to get it from ZLIB module. But, dependency has to be specified */
extern ULONG crc32(ULONG crc, const UBYTE *buf, ULONG len);
extern BOOLEAN IsIpAddressAcquired(void);

static STATUS OFS_OpenFFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                      OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag);
#ifdef BFS_USED
static STATUS OFS_OpenBFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       USHORT indx,OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag);

static STATUS ConvertOFStoBFSOpenMode(OBJECT_LIST *object_entry, UBYTE *open_mode,
                                BFS_FILE_MODE_SUPPORTED *requested_mode);
#endif /* #ifdef BFS_USED */
#ifdef SAM_USED
static STATUS OFS_OpenHDDObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag);
static STATUS ConvertOFStoHDDOpenMode(OBJECT_LIST *object_entry, UBYTE *open_mode,
                                LONG *hdd_open_mode);
#endif

#ifdef LINUX_FS_ENABLE
static STATUS ConvertOFSModeToLinuxfsMode(OBJECT_LIST *object_entry, UBYTE *app_mode, ULONG *flag, ULONG *mode);
static STATUS OFS_OpenTMPFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag);
#endif /* LINUX_FS_ENABLE */


#ifdef HTTPC_USED
static BOOLEAN IsHttpLoObject(UBYTE *object_name);
#endif

static STATUS OfsCopyObjectProperties(OFS_OBJ_PROPERTY *to_obj_prop,OFS_OBJ_PROPERTY *from_obj_prop);
static STATUS OfsFreeObjectProperties(OFS_OBJ_PROPERTY *from_obj_prop);

/*******************************************************************************
 *
 *  Function Name : OfsFindschemeType
 *  Description   : find the scheme type from the object string
 *
 *  Parameters    : object_name     the object path and scheme
 *                  scheme          The type of scheme
 *                  scheme_len      len of scheme string
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsFindSchemeType (const UBYTE *object_name, UBYTE *scheme, UBYTE *scheme_len)
{
  int count;
  size_t i;
  BOOLEAN found;

  found = FALSE;
  count = 0;

  /* look through all the schemes in the list */
  while ( scheme_list[count].scheme_type != NO_SCHEME && found == FALSE)
  {
    found = TRUE;  /* assume scheme matched until proven otherwise */

    /* compare the beginning of the string to the defined scheme prefix */
    for (i=0;((i < scheme_list[count].len)&&(found == TRUE)); i++)
    {
      if ( tolower (object_name[i]) != scheme_list[count].scheme_name[i])
      {
        found = FALSE;
        count++;  /* move to next scheme */
      }
    }
  }

  if (found == TRUE )
  {
    *scheme = scheme_list[count].scheme_type;
    *scheme_len = (UBYTE)scheme_list[count].len;
  }
  else
  {
    *scheme = NO_SCHEME;
    *scheme_len = 0;
    OfsError(OFS_SCHEME_NOT_SUPPORTED);
  }
}

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
/*******************************************************************************
 *
 *  Function Name : OfsObjectErrorResponseRead
 *  Description   : This is called to send the ERROR RESPONSE acquired event to the
 *                  client when the error response acquired completely.
 *
 *  Parameters    : indx       indx of object in the object_tag_list
 *                  obj_ptr    pointer to object data in memory
 *                  obj_size   size of object (bytes)
 *                  status     OFS status code
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsObjectErrorResponseRead(USHORT indx, UBYTE *obj_ptr, ULONG obj_size,
                                STATUS error_acq_status)
{
  PL_OFS_ERROR_RESPONSE_ACQUIRED pl;
  USHORT next_index;

  /*
     Note that there may be several object acquisitions chained together:
     we need to report back on each of them, however, do not send events for items
     already flagged processed as the were probably file opens which failed.
  */

  while (indx != NO_LINK)
  {
    next_index = g_ofs_data.object_tag_list[indx].link;

    /*If a client is awaiting acknowledgment that this object has arrived*/
    /*
     * the following comparison dereferences send_event by
     * addressing the client_ev_queue member of the OFS_CLIENT union.
     * Both members (OS_EVENT* and OFSFNCLBK) are pointers (occupying 32 bits)
     * thus the comparison made is equally valid for both member types.
     * Interpretation of the send_event_type should not be implied by the use
     * of client_ev_queue to dereference send_event.
     */
    if ((g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
        && (g_ofs_data.object_tag_list[indx].state != OBJ_STATE_PROCESSED))
    {
      /* send message to client */
      pl.object_tag  = OFS_INDEX_TO_TAG(indx);
      pl.obj_ptr = obj_ptr;
      pl.object_size = obj_size;
      pl.status = error_acq_status;

      OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                           EV_OFS_ERROR_RESPONSE_ACQUIRED,
                           &pl,
                           sizeof(PL_OFS_ERROR_RESPONSE_ACQUIRED));
    }
    else
    {
      /* Either a preload object or acquisition cancelled/failed - clean up */
      OfsFreeObjectTag(indx);
    }

    g_ofs_data.object_tag_list[indx].state = OBJ_STATE_PROCESSED;
    indx = next_index;
  }
}

/*******************************************************************************
 *
 *  Function Name : OfsOpenSucceeded
 *  Description   : This is called to send the success event to the client when
 *                  the open completes (only required if not preloading object).
 *                  If more than one outstanding Open request for this object,
 *                  events will be generated for all of them.
 *
 *  Parameters    : indx       indx of object in the object_tag_list
 *                  obj_ptr    pointer to object data in memory
 *                  obj_size   size of object (bytes)
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsOpenSucceeded(USHORT indx, UBYTE *obj_ptr, ULONG obj_size)
{
  PL_OFS_OBJECT_ACQUIRED pl;
  USHORT next_index;

  /*
     Note that there may be several object acquisitions chained together:
     we need to report back on each of them, however, do not send events for items
     already flagged processed as the were probably file opens which failed.
  */

  while (indx != NO_LINK)
  {
    next_index = g_ofs_data.object_tag_list[indx].link;

    /*If a client is awaiting acknowledgment that this object has arrived*/
    /*
     * the following comparison dereferences send_event by
     * addressing the client_ev_queue member of the OFS_CLIENT union.
     * Both members (OS_EVENT* and OFSFNCLBK) are pointers (occupying 32 bits)
     * thus the comparison made is equally valid for both member types.
     * Interpretation of the send_event_type should not be implied by the use
     * of client_ev_queue to dereference send_event.
     */
    if ((g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
        && (g_ofs_data.object_tag_list[indx].state != OBJ_STATE_PROCESSED))
    {
      /* send message to client */
      pl.object_tag  = OFS_INDEX_TO_TAG(indx);
      pl.obj_ptr = obj_ptr;
      pl.object_size = obj_size;

      OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
               "OfsOpenSucceeded",
               "Object acquired of size %d ", pl.object_size));

      OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                           EV_OFS_OBJECT_ACQUIRED,
                           &pl,
                           sizeof(PL_OFS_OBJECT_ACQUIRED));
    }
    else
    {
      /* Either a preload object or acquisition cancelled/failed - clean up */
      OfsFreeObjectTag(indx);
    }

    g_ofs_data.object_tag_list[indx].state = OBJ_STATE_PROCESSED;
    indx = next_index;
  }
}

/*******************************************************************************
 *
 *  Function Name : OfsOpenChainedFailed
 *  Description   : This is called to send the failure status to the client when
 *                  the open fails (only required if not preloading object).
 *
 *
 *  Parameters    : indx       indx of object in the object_tag_list
 *                  status     the status to report to the client
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsOpenChainedFileFailed(USHORT indx, STATUS status)
{
    PL_OFS_OBJECT_NOT_ACQUIRED error_pld;
    UBYTE *p_newURL;

    /*
        Send the client an event to tell it the open failed (if not a preload), this
        does not affect other objects in the chain.
    */

    if (g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
    {
        /* send message to the client */
        error_pld.object_tag = OFS_INDEX_TO_TAG(indx);
        error_pld.status = status;
        error_pld.additional_info = NULL;
        if ((status == ERR_OFS_OBJECT_MOVED) ||
            (status == ERR_OFS_OBJECT_REDIRECTED))
        {
            if (g_ofs_data.object_tag_list[indx].add_info_tag != NULL)
            {
                if (CMIMemoryLock(g_ofs_data.object_tag_list[indx].add_info_tag, (void**)&p_newURL) == OK)
                {
                    error_pld.additional_info = p_newURL;
                }
            }
        }
        OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                                EV_OFS_OBJECT_NOT_ACQUIRED,
                                &error_pld,
                                sizeof(error_pld));
    }

    g_ofs_data.object_tag_list[indx].state = OBJ_STATE_PROCESSED;
}

/*******************************************************************************
 *
 *  Function Name : OfsOpenFailed
 *  Description   : This is called to send the failure status to the client when
 *                  the open fails (only required if not preloading object).
 *                  If more than one outstanding Open request for this object,
 *                  events will be generated for all of them.
 *
 *  Parameters    : indx       indx of object in the object_tag_list
 *                  status     the status to report to the client
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void OfsOpenFailed(USHORT indx, STATUS status)
{
  PL_OFS_OBJECT_NOT_ACQUIRED error_pld;
  USHORT next_index;
  UBYTE *p_newURL;

  /* Send the client an event to tell it the open failed */

  /* Note that there may be several object acquisitions chained together:
     we need to report back on each of them  */

  while (indx != NO_LINK)
  {
    g_ofs_data.object_tag_list[indx].state = OBJ_STATE_PROCESSED;
    next_index = g_ofs_data.object_tag_list[indx].link;

    /*If a client is awaiting acknowledgment that this object has arrived*/
    if (g_ofs_data.object_tag_list[indx].send_event.send_event.client_ev_queue != NULL)
    {
      /* send message to the client */
      error_pld.object_tag = OFS_INDEX_TO_TAG(indx);
      error_pld.status = status;
      error_pld.additional_info = NULL;
      if ((status == ERR_OFS_OBJECT_MOVED) ||
          (status == ERR_OFS_OBJECT_REDIRECTED))
      {
        if (g_ofs_data.object_tag_list[indx].add_info_tag != NULL)
        {
          if (CMIMemoryLock(g_ofs_data.object_tag_list[indx].add_info_tag, (void**)&p_newURL) == OK)
          {
            error_pld.additional_info = p_newURL;
          }
        }
      }
      OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                           EV_OFS_OBJECT_NOT_ACQUIRED,
                           &error_pld,
                           sizeof(error_pld));

      OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
               "OfsOpenFailed",
               "ERROR - status =  %d ", error_pld.status));

    }
    else
    {
      /* Either a preload object or acquisition cancelled - clean up */
      OfsFreeObjectTag(indx);
    }

    indx = next_index;
  }
}

/*******************************************************************************
 *
 *  Function Name : OfsObjectAcqCloseSucceeded
 *  Description   : This is called to send the event to the client when
 *                  the client calls Abort.
 *                  If more than one outstanding Open request for this object,
 *                  events will be generated for all of them.
 *
 *  Parameters    : index       index of object in the object_tag_list
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void OfsObjectAcqCloseSucceeded(USHORT indx)
{

  PL_OFS_OBJECT_CLOSE_SUCCESS obj_close_success_pld;
  USHORT next_index;

  /* Send the client an event to tell it the open failed */

  /* Note that there may be several object acquisitions chained together:
     we need to report back on each of them  */

  while (indx != NO_LINK)
  {
      g_ofs_data.object_tag_list[indx].state = OBJ_STATE_PROCESSED;
      next_index = g_ofs_data.object_tag_list[indx].link;

      /* send message to the client */
      obj_close_success_pld.object_tag = OFS_INDEX_TO_TAG(indx);

      if (g_ofs_data.object_tag_list[indx].extra_obj_info.close_notification_required == TRUE)
      {
            OfsSendEventToClient(&g_ofs_data.object_tag_list[indx].send_event,
                           EV_OFS_OBJECT_CLOSE_SUCCESS,
                           &obj_close_success_pld,
                           sizeof(obj_close_success_pld));
      }
      /* Either a preload object or acquisition cancelled - clean up */
      OfsFreeObjectTag(indx);

      indx = next_index;
  }

}

/*******************************************************************************
 *
 *  Function Name : OfsRequestOpenObject
 *  Description   : Open object via the OFS. If OK returned, EV_OBJECT_ACQUIRED
 *                  or EV_OBJECT_NOT_ACQUIRED will be sent to the client, else
 *                  no event will be sent.
 *
 *                  This function is called only from OFSOpenObject() and
 *                  OFSOpen().
 *
 *                  It is unsafe to perform cache or file manager calls in this
 *                  context, so an event is sent to the OFS task to complete the
 *                  operation
 *
 *  Parameters    : object_name         the name of the object
 *                  open_mode           The way to open the object
 *                  object_size         The size of the object
 *                  object_tag          (output) points to a reference to the object
 *                  send_event_type     the type of response to use send_event for
 *                  send_event          Event queue or callback function pointer
 *                                      to post response on
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED etc
 *
 ******************************************************************************/
static STATUS OfsRequestOpenObject(const UBYTE *object_name, UBYTE *open_mode,  ULONG object_size,
               OBJ_TAG *p_object_tag, SEND_EVENT_TYPE send_event_type, OFS_CLIENT send_event)
{
    STATUS                  status              = OK;
    size_t                  len;
    OFS_PL_OPEN_OBJECT      payload             = {NULL};
    OBJECT_LIST             *object_entry       = NULL;
    USHORT                  indx                = 0;
    OBJ_TAG                 tmp_object_tag;

    /* find the length of the name string */
    len = strlen((char*)object_name);

    /* if len of string not too long*/
    if (len <= MAX_PATH_LEN)
    {
        /* find free object tag (this updates the APP's variable thru' ptr) */
        status = FindFreeObjectTag(&tmp_object_tag);

        if (status == OK)
        {
            status = OfsObjTagToIndex(tmp_object_tag, &indx);

            if(status == OK)
            {
                object_entry = &(g_ofs_data.object_tag_list[indx]);

                object_entry->state = OBJ_STATE_CHECKING;
                object_entry->cache_index = OFS_CACHE_INVALID_INDEX;      /* default */


                /* Get the Cache Filename built in a dynamic buffer */
                status = OfsCacheNameBuild(object_name,
                                           &object_entry->cache_filename,
                                           &object_entry->scheme);

                if (status != OK)
                {
                    /* CQ988816 */
                    /* In order to support previous code flow(before STBFS
                    implementation - CQ972520), we are updating scheme of object
                    with ALLOCATED_SCHEME incase of invalid scheme */
                    object_entry->scheme = (UBYTE)ALLOCATED_SCHEME;
                }

                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "OfsRequestOpenObject",
                         "Opening file name %s, mode %s",object_entry->cache_filename,open_mode));

                switch (object_entry->scheme)
                {
                    case FFS_SCHEME:
                    {
                        status = OFS_OpenFFSObject(object_entry, object_size, open_mode,
                                                              tmp_object_tag, p_object_tag);
                    }
                    break;

#ifdef BFS_USED
                    case BFS_SCHEME:
                    {
                        if(strlen((const char *)object_entry->cache_filename) < BFS_MAX_FILE_NAME_LEN)
                        {
                            status = OFS_OpenBFSObject(object_entry, object_size, open_mode,
                                                       indx, tmp_object_tag, p_object_tag);
                        }
                        else
                        {
                            status = ERR_OFS_INVALID_PARAMETER;     /* CQ 1109865*/
                        }
                    }
                    break;
#endif /* BFS_USED */
#ifdef SAM_USED
                    /*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
                    case HDD_SCHEME:
                    {
                        status = OFS_OpenHDDObject(object_entry, object_size, open_mode,
                                                          tmp_object_tag, p_object_tag);
                    }
                    break;
#endif

#ifdef LINUX_FS_ENABLE
                    /* TMPFS support for EPG Ads */
                    case LINUX_FS_SCHEME:
                    {
                        status = OFS_OpenTMPFSObject(object_entry, object_size, open_mode,
                                                          tmp_object_tag, p_object_tag);
                    }
                    break;
#endif

                    default:
                    {
                        /* Copy the object_name to a dynamic buffer for passing to OFS task */
                        payload.object_name = (UBYTE*)APIPseudoMalloc(len + 1);

                        if (payload.object_name)
                        {
                            *p_object_tag = tmp_object_tag;

                            strcpy((char *)payload.object_name, (char *)object_name);

                            payload.client.send_event_type    = send_event_type;
                            payload.client.send_event         = send_event;
                            payload.object_tag                = *p_object_tag;
                            payload.object_size               = object_size;
                            payload.model.http_model.type     = OFS_HTTP_VALIDATION_NONE; /* Initialising so as to avoid garbage values */
                            memcpy(payload.open_mode, open_mode, OFS_OPEN_MODE_LENGTH);

                            /* Post request to OFS task to actually open the object */
                            if(OS_NO_ERR != OSQEasyPost(&payload,
                                        sizeof(OFS_PL_OPEN_OBJECT),
                                        OFS_EV_QUEUE,
                                        DUMMY_TASK,
                                        OFS_TASK,
                                        OFS_EV_OPEN_OBJECT))
                            {
                                status = ERR_OFS_UNSPECIFIED;
                                APIPseudoFree(payload.object_name);

                                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                       "OfsRequestOpenObject",
                                       "OFS_EV_OPEN_OBJECT Freeing object_name "));

                                OfsError(OFS_FILE_OBJECT_OPEN_ERROR);
                            }
                            else
                            {
                                /* This event is processed by OfsRequestOpenObject() */
                                status = OK;
                            }
                        }
                        else
                        {
                            status = OFS_DYNAMIC_MEMORY_FAILURE;
                            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                                       "OfsRequestOpenObject",
                                       "ERROR - OFS_DYNAMIC_MEMORY_FAILURE "));
                        }
                    }
                    break;
                }
                if(status != OK)
                {
                    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                               "OfsRequestOpenObject",
                               "ERROR - Free the Object Tag, returns status = %d, indx %d", status, indx));
                    /* free the ofs object tag incase of any failure. */
                    OfsFreeObjectTag(indx);
                }
            }
            else
            {
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                         "OfsRequestOpenObject",
                         "ERROR - OFS_INVALID_OBJ_TAG"));

                OfsError(OFS_INVALID_OBJ_TAG);
                /* NB. This should never happen. If it does, we must not attempt to clean
                            up the object_tag_list and we cannot send an event back to the client
                            because we don't know who he is!
                            */
                status = ERR_OFS_INVALID_OBJECT_TAG;
            }
        }
        else
        {
            /*Since find free object tag is failed, initiatil it to NULL*/
            p_object_tag = NULL;

            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                     "OfsRequestOpenObject",
                     "ERROR - FindFreeObjectTag() returns status =  %d ", status));
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OfsRequestOpenObject",
                 "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }
    return status;
}

#ifdef LINUX_FS_ENABLE

/* TMPFS support for EPG Ads */
/*******************************************************************************
 *
 *  Function Name : OFS_OpenHDDObject
 *  Description      :
 *  Parameters      : [IN] object_entry
 *                           [IN] open_mode
 *                           [IN] tmp_object_tag
 *                           [OUT] p_object_tag
 *  Changes         :
 *  Returns           : status
 *
 ******************************************************************************/
static STATUS OFS_OpenTMPFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag)
{
    STATUS status = NOT_OK;
    ULONG mode = 0;
    ULONG count = 0;
    ULONG flag = 0;
    int tmpfs_handle = 0;

    if( ConvertOFSModeToLinuxfsMode(object_entry, open_mode, &flag, &mode) == OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
               "OFS_OpenTMPFSObject",
               "TMPFS open file: %s ", object_entry->cache_filename));

        tmpfs_handle = open((const char *)object_entry->cache_filename, flag, mode);

        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
               "OFS_OpenTMPFSObject",
               "TMPFS open file: tmpfs_handle: %d ", tmpfs_handle));

        if(tmpfs_handle >= 0)
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                   "OFS_OpenTMPFSObject",
                   "TMPFS open success!! "));
            object_entry->off_set = (ULONG)0;
            object_entry->fileID = (ULONG)tmpfs_handle;
            *p_object_tag = tmp_object_tag;
            status = OK;
        }
        else
        {
            *p_object_tag = 0;

            /* An error occurred, the reason is in errno */
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                       "OFS_OpenTMPFSObject","Opening/Creating TMPFS object Failed opening file '%s': %s",
                       object_entry->cache_filename, strerror(errno)));
        }
    }
    else
    {
        status = ERR_OFS_INVALID_PARAMETER;
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OFS_OpenTMPFSObject ","Error - Wrong input mode"));
    }

    return status;
}

static STATUS ConvertOFSModeToLinuxfsMode(OBJECT_LIST *object_entry, UBYTE *app_mode, ULONG *flag, ULONG *mode)
{

/*  FLAGS Required for LinuxFS -
    ------------------------
    O_RDONLY
    O_WRONLY
    O_RDWR
    O_APPEND
    O_ASYNC
    O_CREAT
    O_DIRECT
    O_EXCL
    O_TRUNC

    MODE for LinuxFS -
    --------------
    S_IRWXU
    S_IRUSR
    S_IWUSR
    S_IXUSR
    S_IRWXG
    S_IRGRP
    S_IWGRP
    S_IXGRP
*/

    STATUS status = NOT_OK;
    status = OFSConvertOFSModeToLinuxfsMode(app_mode, flag, mode);

    if(OK == status)
    {
        if((OK == strcmp((const char*)app_mode,"r+")) ||
            (OK == strcmp((const char*)app_mode,"a+")))
        {
            object_entry->object_open_mode = (UBYTE)OFS_RDWR;
        }
        else if(OK == strcmp((const char*)app_mode,"w+"))
        {
            object_entry->object_open_mode = (UBYTE)(OFS_RDWR | OFS_CREATE);
        }
        else if (*app_mode == 'r')
        {
            object_entry->object_open_mode = (UBYTE)OFS_RDONLY;
        }
        else if ((*app_mode == 'w') || (app_mode == "a"))
        {
            object_entry->object_open_mode = (UBYTE)OFS_WRONLY;
        }
        else
        {
            status = ERR_OFS_INVALID_PARAMETER;

            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                   "ConvertOFSModeToLinuxfsMode",
                   "open_mode %s is not correct ", *app_mode));
        }
    }
    /* TBD: To support rest of the flags & modes as shown in the comment */

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
           "ConvertOFSModeToLinuxfsMode",
           "open_mode %d flag: %d ", *mode, *flag ));

    return status;
}
#endif /* LINUX_FS_ENABLE */

#ifdef SAM_USED
/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *
 *  Function Name : OFS_OpenHDDObject
 *  Description      :
 *  Parameters      : [IN] object_entry
 *                           [IN] open_mode
 *                           [IN] tmp_object_tag
 *                           [OUT] p_object_tag
 *  Changes         :
 *  Returns           : status
 *
 ******************************************************************************/
static STATUS OFS_OpenHDDObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag)
{
    STATUS status = OK;
    SAM_STATUS hdd_err = SAM_ERROR;
    LONG hdd_handle = 0;
    LONG hdd_open_mode = 0;
    XI64 file_size = {{0,0}};
    LONG sam_client_id = 0;
    USHORT skip_client_id = 0U;
    UBYTE *  file_name = NULL;

    file_size.DontUseIt[0] = (LONG)object_size;

    /* Convert the OFS open mode to appropriate HDD open mode */
    status = ConvertOFStoHDDOpenMode(object_entry, open_mode, &hdd_open_mode);
    if(status == OK)
    {
        sam_client_id = OfsGetSAMClientID(object_entry->cache_filename, &skip_client_id);
        if(sam_client_id)
        {
            /* get exact directory name which is present after client id */
            file_name = object_entry->cache_filename + skip_client_id;

            hdd_err = SAM_Open(sam_client_id,(BYTE *)file_name, hdd_open_mode, &file_size, &hdd_handle);
            status = Ofs_ConvertHDDtoOFSErr(hdd_err);

            if(OK == status)
            {
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                       "OFS_OpenHDDObject",
                       "SAM open success!! "));
                /*hdd_handle (not returned to application. Stored in OFS
                    and instead an OFS object_tag is passed)*/
                object_entry->off_set = (ULONG)0;
                object_entry->fileID = (ULONG)hdd_handle;
                object_entry->user_tag = sam_client_id;
                *p_object_tag = tmp_object_tag;
            }
            else
            {
                *p_object_tag = 0;
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                           "OFS_OpenHDDObject",
                           "Opening/Creating HDD object Failed %x ",status));
            }
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "Invalid client id:%u filename:%s",sam_client_id, object_entry->cache_filename));
            status = ERR_OFS_SAM_INVALID_CLIENT;
        }
    }

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : OFS_FFSOpenObject
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS OFS_OpenFFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                      OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag)
{
    STATUS          status;
    FFS_ERROR       ffs_err;
    OPEN_MODE       ffs_open_mode       = O_NONE;
    ULONG           file_id             = 0;

    if(OK == strcmp((const char *)open_mode,"r"))
    {
        ffs_open_mode = O_RDONLY;
        object_entry->object_open_mode = (UBYTE)OFS_RDONLY;
        ffs_err = COREFFS_Open(object_entry->cache_filename,
                          (OPEN_MODE)ffs_open_mode,
                          object_size,
                          FALSE,
                          &file_id,
                          0);
    }
    else if(OK == strcmp((const char *)open_mode,"w"))
        {
        ffs_open_mode = O_WRONLY;
        ffs_err = COREFFS_Open(object_entry->cache_filename,
                          (OPEN_MODE)ffs_open_mode,
                          object_size,
                          TRUE,
                          &file_id,
                          0);
        /* whenever we open a existing file with "w" in FFS/JFFS, COREFFS_Open( )
         * will give us FFS_ERR_FILE_EXISTS.This is success case. In this time,
         * again we should open a file with create = FALSE and give the handle to
         * client. if we are not handling this case, then file open fail for the
         * existing file with "w" mode */
        if (ffs_err == FFS_ERR_FILE_EXISTS)
        {
            ffs_err = COREFFS_Open(object_entry->cache_filename,
                              (OPEN_MODE)ffs_open_mode,
                              object_size,
                              FALSE,
                              &file_id,
                              0);
        }
        object_entry->object_open_mode = (UBYTE)OFS_WRONLY;
    }
    else if(OK == strcmp((const char *)open_mode,"r+"))
    {
        ffs_open_mode = O_RDWR;
        ffs_err = COREFFS_Open(object_entry->cache_filename,
                          (OPEN_MODE)ffs_open_mode,
                          object_size,
                          FALSE,
                          &file_id,
                          0);
        object_entry->object_open_mode = (UBYTE)OFS_RDWR;
    }
    else if(OK == strcmp((const char *)open_mode,"w+"))
    {
        ffs_open_mode = O_RDWR;
        object_entry->object_open_mode = (UBYTE)(OFS_RDWR | OFS_CREATE);
        ffs_err = COREFFS_Open(object_entry->cache_filename,
                          (OPEN_MODE)ffs_open_mode,
                          object_size,
                          TRUE,
                          &file_id,
                          0);
        /* whenever we open a existing file with "w" in FFS/JFFS, COREFFS_Open( )
         * will give us FFS_ERR_FILE_EXISTS.This is success case. In this time,
         * again we should open a file with create = FALSE and give the handle to
         * client. if we are not handling this case, then file open fail for the
         * existing file with "w" mode */
        if (ffs_err == FFS_ERR_FILE_EXISTS)
        {
            ffs_err = COREFFS_Open(object_entry->cache_filename,
                              (OPEN_MODE)ffs_open_mode,
                              object_size,
                              FALSE,
                              &file_id,
                              0);
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                   "OfsRequestOpenObject",
                   "open_mode %s is not correct ", *open_mode));

        ffs_err = FFS_ERR_OPEN_MODE;
    }
    status = Ofs_ConvertFFStoOFSErr(ffs_err);

    if((STATUS)OK == status)
    {
        /*file_id (not returned to application. Stored in OFS
        and instead an OFS object_tag is passed)*/
        object_entry->off_set = (ULONG)0;          /* default */
        object_entry->fileID = (ULONG)file_id;
        *p_object_tag = tmp_object_tag;
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                   "OfsRequestOpenObject",
                   "Opening/Creating FFS object Failed "));
    }
    return status;
}

#ifdef BFS_USED

/*******************************************************************************
 *
 *  Function Name : OFS_OpenBFSObject
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS OFS_OpenBFSObject(OBJECT_LIST *object_entry, ULONG object_size, UBYTE *open_mode,
                                       USHORT indx,OBJ_TAG tmp_object_tag, OBJ_TAG *p_object_tag)
{
    STATUS                  status              = OK;
    BFS_PARTITION_TYPE      bfs_partition_type  = BFS_PARTITION_INVALID;
    BFS_FILE_MODE_SUPPORTED requested_mode      = UNALLOCATED;
    BFS_FILE_INFO           *bfs_file_info      = NULL;
    BFS_FILE                *bfs_fp = NULL;

    /* Convert the OFS open mode to appropriate FBFS open mode */
    status = ConvertOFStoBFSOpenMode(object_entry, open_mode, &requested_mode);

    if (status == OK)
    {
        /*Identify partition to make sure if the request is for proper partition*/
        bfs_partition_type = BFS_Identify_Partition((const char *)object_entry->cache_filename);
        if(BFS_PARTITION_A == bfs_partition_type)
        {
            /*BFS Partition A is supposed to be used internally by core only
              Core will call BFS_API_OPEN directly to use this partition*/
            status = ERR_OFS_ACCESS_FORBIDDEN;
        }
        else
        {

            /* Only BFS Partition B is applicable for OFS as of now (Refer : BFS_Identify_Partition).*/
            bfs_fp = BFS_API_Open((const char *)object_entry->cache_filename, requested_mode);

            if(bfs_fp != NULL)
            {
                /*BFS_API_Open will return file pointer if it is sucess; so store the info in global OFS data*/
                g_ofs_data.object_tag_list[indx].file_tag.ram_tag = bfs_fp;
                bfs_file_info = ((BFS_FILE_INFO*)bfs_fp);
                g_ofs_data.object_tag_list[indx].off_set = bfs_file_info->offset;

                *p_object_tag = tmp_object_tag;
            }
            else
            {
                /*BFS_API_Open will return NULL in case of faliure; so update the status with proper value*/
                status = Ofs_GetLastBFSErrStatus(g_ofs_data.object_tag_list[indx].cache_filename);

                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                           "OfsRequestOpenObject",
                           "Opening/Creating BFS object Failed status=%d", status));
            }
        }
    }

    return status;
}

#endif /*#ifdef BFS_USED*/

#ifdef SAM_USED
/*CQ 1127800:OFS support for SAM for thumbnail caching into the HDD*/
/*******************************************************************************
 *
 *  Function Name : ConvertOFStoHDDOpenMode
 *  Description      :
 *  Parameters     : [IN] object_entry: OFS object entry
 *                          [IN] open_mode : OFS open mode
 *                          [OUT] hdd_open_mode : HDD open mode
 *  Changes         :
 *  Returns           : OK, ERR_OFS_INVALID_PARAMETER
 *
 ******************************************************************************/
static STATUS ConvertOFStoHDDOpenMode(OBJECT_LIST *object_entry, UBYTE *open_mode,
                                LONG *hdd_open_mode)
{
    STATUS status = OK;

    if(0 == strcmp((const char *)open_mode,"r"))
    {
        *hdd_open_mode = SAM_MODE_RD_ONLY;
        object_entry->object_open_mode = (UBYTE)OFS_RDONLY;
    }
    else if(0 == strcmp((const char *)open_mode,"w"))
    {
        *hdd_open_mode = (SAM_MODE_WR_ONLY | SAM_MODE_CREATE);

        object_entry->object_open_mode = (UBYTE)OFS_WRONLY;
    }
    else if(0 == strcmp((const char *)open_mode,"r+"))
    {

        *hdd_open_mode = SAM_MODE_RDWR;
        object_entry->object_open_mode = (UBYTE)OFS_RDWR;
    }
    else if(0 == strcmp((const char *)open_mode,"w+"))
    {

        *hdd_open_mode = (SAM_MODE_RDWR | SAM_MODE_CREATE);
        object_entry->object_open_mode = (UBYTE)(OFS_RDWR | OFS_CREATE);
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                   "ConvertOFStoHDDOpenMode",
                   "open_mode %s is not correct ", *open_mode));

        status = ERR_OFS_INVALID_PARAMETER;
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : ConvertOFStoBFSOpenMode
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED etc
 *
 ******************************************************************************/
#ifdef BFS_USED
static STATUS ConvertOFStoBFSOpenMode(OBJECT_LIST *object_entry, UBYTE *open_mode,
                                BFS_FILE_MODE_SUPPORTED *requested_mode)
{
    STATUS status = OK;

    if(OK == strcmp((const char*)open_mode,"r"))
    {
        *requested_mode   = READONLY;
        object_entry->object_open_mode = (UBYTE)OFS_RDONLY;
    }
    else if(OK == strcmp((const char*)open_mode,"w"))
    {
        *requested_mode   = WRITEONLY;
        object_entry->object_open_mode = (UBYTE)OFS_WRONLY;
    }
    else if(OK == strcmp((const char*)open_mode,"r+"))
    {

        *requested_mode   = READ_WRITE_ONLY;
        object_entry->object_open_mode = (UBYTE)OFS_RDWR;
    }
    else if(OK == strcmp((const char *)open_mode,"w+"))
    {
        *requested_mode   = READWRITE_WRITE_FROM_BEGINNING;
        object_entry->object_open_mode = (UBYTE)(OFS_RDWR | OFS_CREATE);
    }
    else
    {
        status = ERR_OFS_INVALID_PARAMETER;

        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
               "OfsRequestOpenObject",
               "open_mode %s is not correct ", *open_mode));
    }

    return status;
}

#endif /* #ifdef BFS_USED */

/*******************************************************************************
 *
 *  Function Name : OfsValidateObject
 *  Description   : validates object via the OFS. If OK returned, EV_OBJECT_ACQUIRED
 *                  or EV_OBJECT_NOT_ACQUIRED will be sent to the client, else
 *                  no event will be sent.
 *
 *                  This function is called only from APIOfsValidateObject().
 *
 *
 *  Parameters    : object_name         the name of the object
 *                  mode                Object validation property.
 *                  p_obj_tag          (output) points to a reference to the object
 *                  fn_callback         Event queue or callback function pointer
 *                                      to post response on
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED etc
 *
 ******************************************************************************/
STATUS OfsValidateObject(const UBYTE *object_name, OFS_VALIDATION_MODEL model,
                         OBJ_TAG *p_obj_tag,  OFSFNCLBK fn_callback)
{
    STATUS             status = OK;
    size_t             len;
    OFS_PL_OPEN_OBJECT payload = {NULL};
    BYTE open_mode[OFS_OPEN_MODE_LENGTH] = {0};

    strcpy((char*)open_mode,"r");

    payload.model.http_model.type = OFS_HTTP_VALIDATION_NONE; /* Initialising so as to avoid garbage values */

    /* find the length of the name string */
    len = strlen((char*)object_name);

    /* if len of string not too long*/
    if (len <= MAX_PATH_LEN)
    {
        /* Copy the object_name to a dynamic buffer for passing to OFS task */
        payload.object_name = (UBYTE*)APIPseudoMalloc(len + 1);

        if (payload.object_name)
        {
            strcpy((char *)payload.object_name, (char *)object_name);

            /* find free object tag (NB. this updates the API's variable thru' ptr) */
            status = FindFreeObjectTag(p_obj_tag);

            if (status == OK)
            {
                payload.client.send_event_type = FN_CALLBACK;

                if(fn_callback != NULL)
                {
                    payload.client.send_event.client_callback_fn = fn_callback;
                }
                else
                {
                    payload.client.send_event.client_callback_fn = OfsApplCallbackFn;
                }

                payload.object_tag = *p_obj_tag;
                memcpy(payload.open_mode, open_mode, OFS_OPEN_MODE_LENGTH);
                payload.object_size = 0; /* Used only for files opend in write mode */
                payload.model= model;
                /* Post request to OFS task to actually open the object */

                OSQEasyPost(&payload,
                sizeof(OFS_PL_OPEN_OBJECT),
                OFS_EV_QUEUE,
                DUMMY_TASK,
                OFS_TASK,
                OFS_EV_OPEN_OBJECT);
                /* This event is processed by OfsActionOpenObject() */
            }
            else
            {
                OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OfsValidateObject",
                "ERROR - FindFreeObjectTag() returns status =  %d ", status));

                /* FindFreeObjectTag failed - free the object_name buffer */
                APIPseudoFree(payload.object_name);
            }
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
            "OfsValidateObject",
            "ERROR - OFS_DYNAMIC_MEMORY_FAILURE "));

            OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
        "OfsValidateObject",
        "ERROR - OFS_PATH_LEN_TOO_LONG "));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSCreateObjectTag
 *  Description   : Validates the client and creates object tag
 *  Paramters     : OBJ_TAG *p_object_tag
 *                  OFSFNCLBK SendClientEv
 * Returns        : status
 ******************************************************************************/
STATUS OFSCreateObjectTag(OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
    STATUS  status = ERROR;
    UBYTE indx;

#ifdef HTTPC_USED
    if (p_object_tag != NULL)
    {
        status = OfsIsValidClient(SendClientEv, &indx);

        if (OK == status)
        {
            status = FindFreeObjectTag(p_object_tag);
            if (OK != status)
            {
                OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                         "OFSCreateObjectTag",
                         "ERROR - FindFreeObjectTag() returns status =  %d ",
                         status));
            }
        }
        else
        {
           OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "OFSCreateObjectTag",
                    "ERROR - OfsIsValidClient() returns status =  %d ",
                    status));
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSCreateObjectTag",
                 "ERROR - Supplied Object Tag is NULL "));
    }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSSetObjectProperty
 *  Description   : Sets object specific properties as passed by client.
 *  Parameters    : OBJ_TAG object_tag,
 *                  OFS_OBJ_PROPERTY *obj_property
 *  Returns       : status
 ******************************************************************************/
STATUS OFSSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_OBJECT_PROPERTY payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload = {0};

    payload.object_tag = object_tag;
    payload.obj_property = obj_property;

    if (NULL != payload.obj_property)
    {
    /* CQ854981:
     * Configured SYNC post function to work in blocking mode. So, the calling
     * clients (FLM/EPGE) will be blocked at this function, till the SYNC function
     * returns Success / Failure status. Earlier this function has max of 2 sec
     * time-out value. These changes are added to minimize the UN-SPECIFIED
     * error message display at the User Interface (EPG). */

        status = OSQEasyPostSyncTimeout(&payload,
                                        sizeof(payload),
                                        OFS_EV_QUEUE,
                                        OSGetTaskID(),
                                        OFS_TASK,
                                        OFS_EV_SET_OBJECT_PROPERTY,
                                        &return_event,
                                        &return_payload,
                                        sizeof(return_payload),
                                        0);
        if(OK == status)
        {
            status = return_payload.status;
        }
    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSSetObjectProperty",
                 "Returning Un-Specified error...[status:%d - Internal error:%d]",
                 status, return_payload.status));
    }

    return status;
}

/* ULive01729534 */
/*******************************************************************************
 *
 *  Function Name : OfsCopyObjectProperties
 *  Description   : Copies the given .OFS_OBJ_PROPERTY, deep copy done.
 *  Parameters    : OFS_OBJ_PROPERTY *to_obj_prop,
 *                  OFS_OBJ_PROPERTY *from_obj_prop
 *  Returns       : status
 ******************************************************************************/
static STATUS OfsCopyObjectProperties(OFS_OBJ_PROPERTY *to_obj_prop, OFS_OBJ_PROPERTY *from_obj_prop)
{
    STATUS status = ERROR;

    if((NULL != to_obj_prop) && (NULL != from_obj_prop))
    {
        memset(to_obj_prop, 0, sizeof(OFS_OBJ_PROPERTY));

        to_obj_prop->type = from_obj_prop->type;

        /* In case of the below, we need to take a deep copy of the headers */
        /* PLEASE NOTE : OFS_SOCKET_PARAMS also has a pointer, but currently not used, so not copied */
        switch(from_obj_prop->type)
        {
            case OFS_HTTP_HEADER_ENTRY:
            case OFS_HTTP_HEADER_ENTRY_EX:
            {
                if((from_obj_prop->property.one_header_entry.entry != NULL) &&
                   (from_obj_prop->property.one_header_entry.entry_length > 0))
                {
                    to_obj_prop->property.one_header_entry.entry
                    = APIPseudoMalloc(from_obj_prop->property.one_header_entry.entry_length);

                    if(to_obj_prop->property.one_header_entry.entry != NULL)
                    {
                        memcpy(to_obj_prop->property.one_header_entry.entry,
                               from_obj_prop->property.one_header_entry.entry,
                               from_obj_prop->property.one_header_entry.entry_length);

                        to_obj_prop->property.one_header_entry.entry_length =
                        from_obj_prop->property.one_header_entry.entry_length;

                        /* Setting the status to OK here as value may not be given */
                        status = OK;

                        /* Lets copy the values now, if we are here, it means entry was present and successfully copied above */
                        if((from_obj_prop->property.one_header_entry.value != NULL) &&
                           (from_obj_prop->property.one_header_entry.value_length != NULL) &&
                           (*(from_obj_prop->property.one_header_entry.value_length) > 0))
                        {
                            to_obj_prop->property.one_header_entry.value
                            = APIPseudoMalloc(*(from_obj_prop->property.one_header_entry.value_length));

                            to_obj_prop->property.one_header_entry.value_length
                            = APIPseudoMalloc(sizeof(ULONG));

                            if((to_obj_prop->property.one_header_entry.value != NULL) &&
                               (to_obj_prop->property.one_header_entry.value_length != NULL))
                            {
                                memcpy(to_obj_prop->property.one_header_entry.value,
                                       from_obj_prop->property.one_header_entry.value,
                                       *(from_obj_prop->property.one_header_entry.value_length));

                                *(to_obj_prop->property.one_header_entry.value_length)
                                = *(from_obj_prop->property.one_header_entry.value_length);
                            }
                            else
                            {
                                APIPseudoFree(to_obj_prop->property.one_header_entry.entry);
                                to_obj_prop->property.one_header_entry.entry = NULL;
                                to_obj_prop->property.one_header_entry.entry_length = 0;

                                if(to_obj_prop->property.one_header_entry.value != NULL)
                                {
                                    APIPseudoFree(to_obj_prop->property.one_header_entry.value);
                                    to_obj_prop->property.one_header_entry.value = NULL;
                                }

                                if(to_obj_prop->property.one_header_entry.value_length != NULL)
                                {
                                    APIPseudoFree(to_obj_prop->property.one_header_entry.value_length);
                                    to_obj_prop->property.one_header_entry.value_length = NULL;
                                }

                                status = ERROR;
                            }
                        }
                    }
                }
                break;
            }

            case OFS_HTTP_HEADER_FULL:
            {
                if((from_obj_prop->property.full_http_header.header_full != NULL) &&
                   (from_obj_prop->property.full_http_header.full_header_length != NULL) &&
                   (*(from_obj_prop->property.full_http_header.full_header_length) > 0))
                {
                    to_obj_prop->property.full_http_header.header_full
                    = APIPseudoMalloc(*(from_obj_prop->property.full_http_header.full_header_length));

                    to_obj_prop->property.full_http_header.full_header_length
                    = APIPseudoMalloc(sizeof(ULONG));

                    if((to_obj_prop->property.full_http_header.header_full != NULL) &&
                       (to_obj_prop->property.full_http_header.full_header_length != NULL))
                    {
                        memcpy(to_obj_prop->property.full_http_header.header_full,
                               from_obj_prop->property.full_http_header.header_full,
                               *(from_obj_prop->property.full_http_header.full_header_length));

                        *(to_obj_prop->property.full_http_header.full_header_length) =
                        *(from_obj_prop->property.full_http_header.full_header_length);
                        status = OK;
                    }
                    else
                    {
                        if(to_obj_prop->property.full_http_header.header_full != NULL)
                        {
                            APIPseudoFree(to_obj_prop->property.full_http_header.header_full);
                            to_obj_prop->property.full_http_header.header_full = NULL;
                        }

                        if(to_obj_prop->property.full_http_header.full_header_length != NULL)
                        {
                            APIPseudoFree(to_obj_prop->property.full_http_header.full_header_length);
                            to_obj_prop->property.full_http_header.full_header_length = NULL;
                        }
                    }
                }

                break;
            }

            default:
            {
                memcpy(to_obj_prop, from_obj_prop, sizeof(OFS_OBJ_PROPERTY));
                status = OK;
                break;
            }
        }
    }

    return status;
}


/* ULive01729534 */
/*******************************************************************************
 *
 *  Function Name : OfsFreeObjectProperties
 *  Description   : for the given object_property, completely frees it.
 *  Parameters    : OFS_OBJ_PROPERTY *from_obj_prop
 *  Returns       : status
 ******************************************************************************/
static STATUS OfsFreeObjectProperties(OFS_OBJ_PROPERTY *from_obj_prop)
{

    STATUS status = OK;

    if( NULL != from_obj_prop )
    {

/*PLEASE NOTE : OFS_SOCKET_PARAMS also has a pointer, but currently not used, so not being freed */
        switch(from_obj_prop->type)
        {
            case OFS_HTTP_HEADER_ENTRY:
            case OFS_HTTP_HEADER_ENTRY_EX:
            {

                if(from_obj_prop->property.one_header_entry.entry != NULL)
                {
                    APIPseudoFree(from_obj_prop->property.one_header_entry.entry);
                }

                if(from_obj_prop->property.one_header_entry.value != NULL)
                {
                    APIPseudoFree(from_obj_prop->property.one_header_entry.value);
                }

                if(from_obj_prop->property.one_header_entry.value_length!= NULL)
                {
                    APIPseudoFree(from_obj_prop->property.one_header_entry.value_length);
                }

                break;


            }
            case OFS_HTTP_HEADER_FULL:
            {

                if(from_obj_prop->property.full_http_header.header_full != NULL)
                {
                    APIPseudoFree(from_obj_prop->property.full_http_header.header_full);
                }

                if(from_obj_prop->property.full_http_header.full_header_length!= NULL)
                {
                    APIPseudoFree(from_obj_prop->property.full_http_header.full_header_length);
                }
                break;

            }
            default :
            {
                break;
            }
        }

        APIPseudoFree(from_obj_prop);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSSetObjectPropertyAsync
 *  Description   : Sets object specific properties as passed by client.
 *  Parameters    : OBJ_TAG object_tag,
 *                  OFS_OBJ_PROPERTY *obj_property
 *  Returns       : status
 ******************************************************************************/
STATUS OFSSetObjectPropertyAsync(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_OBJECT_PROPERTY payload;

    payload.object_tag = object_tag;
    payload.obj_property = APIPseudoMalloc(sizeof(OFS_OBJ_PROPERTY));

    /* ULive01729534 */
    if(NULL != payload.obj_property)
    {
        if(OK == OfsCopyObjectProperties(payload.obj_property, obj_property))
        {
            status = OSQEasyPost(&payload,
                                 sizeof(payload),
                                 OFS_EV_QUEUE,
                                 OSGetTaskID(),
                                 OFS_TASK,
                                 OFS_EV_SET_OBJECT_PROPERTY_ASYNC);

            if(status != OK)
            {
                /* do the clean-up in failure */
                OfsFreeObjectProperties(payload.obj_property);

                OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                         "OFSSetObjectPropertyAsync",
                         "Returning Un-Specified error status = %d",
                         status));
            }
        }
        else
        {
            APIPseudoFree(payload.obj_property);
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "OFSSetObjectPropertyAsync",
                    "OfsCopyObjectProperties FAILED status = %d",
                    status));
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OFSSetObjectPropertyAsync",
                "APIPseudoMalloc FAILED status = %d",
                status));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OFSGetObjectProperty
 *  Description   : Gets object specific properties as requested by client.
 *  Parameters    : OBJ_TAG object_tag,
 *                  OFS_OBJ_PROPERTY *obj_property
 *  Returns       : status
 ******************************************************************************/
STATUS OFSGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_PL_OBJECT_PROPERTY payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    payload.object_tag = object_tag;
    payload.obj_property = obj_property;

    if (NULL != payload.obj_property)
    {
        if (OSQEasyPostSyncTimeout(&payload,
                            sizeof(payload),
                            OFS_EV_QUEUE,
                            OSGetTaskID(),
                            OFS_TASK,
                            OFS_EV_GET_OBJECT_PROPERTY,
                            &return_event,
                            &return_payload,
                            sizeof(return_payload),
                            OFS_OBJ_PROP_TIMEOUT) == OK )
        {
            status = return_payload.status;
        }
    }
    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSGetObjectProperty",
                 "ERROR -  status = %d ", status));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSSetClientProperty
 *  Description   : Sets client specific properties as requested by client.
 *  Parameters    : OFS_CLIENT_PROPERTY *client_property,
 *                  OFSFNCLBK SendClientEv
 *  Returns       : status
 ******************************************************************************/
STATUS OFSSetClientProperty(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv)
{
    STATUS  status = ERROR;
    OFS_PL_CLIENT_PROPERTY payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    if ((NULL != client_property) && (NULL != SendClientEv))
    {
        payload.client_property = client_property;
        payload.SendClientEv = SendClientEv;

        if (OSQEasyPostSync(&payload,
                            sizeof(payload),
                            OFS_EV_QUEUE,
                            OSGetTaskID(),
                            OFS_TASK,
                            OFS_EV_SET_CLIENT_PROPERTY,
                            &return_event,
                            &return_payload,
                            sizeof(return_payload)) == OK )
        {
            status = return_payload.status;
        }

    }

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSSetClientProperty",
                 "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : OfsActionSetObjectProperty
 *  Description   : Handler for OFS_EV_SET_OBJECT_PROPERTY and OFS_EV_SET_OBJECT_PROPERTY_ASYNC
 *                  event posted by OFSSetObjectProperty and OFSSetObjectPropertyAsync.
 *
 *  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Changes       : current_session
 *  Returns       : void but reponds via mailbox to OFSSetObjectProperty
 ******************************************************************************/
void OfsActionSetObjectProperty(int event, void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    STATUS  status = ERROR;
    USHORT indx;
    OFS_PL_OBJECT_PROPERTY *pl_set_obj_property = payload;
    OFS_PL_SYNC_RETURN return_payload;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  
    USHORT counter = 0;
#endif

    status = OfsObjTagToIndex(pl_set_obj_property->object_tag, &indx);

    if (OK == status)
    {
        switch(pl_set_obj_property->obj_property->type)
        {
#ifdef HTTPC_USED
            case OFS_HTTP_HEADER_ENTRY:
            case OFS_HTTP_HEADER_FULL:
            case OFS_HTTP_HEADER_ENTRY_EX:
                /* CQ 962911 : If object is closed before opened we are not freeing memory
                   so we are setting the scheme type here so memory is freed when object is closed
                   in OfsActionCloseObject() */
                g_ofs_data.object_tag_list[indx].scheme = HTTP_SCHEME;
                status = OfsAddHttpRequestHeader(pl_set_obj_property->object_tag,
                                                 pl_set_obj_property->obj_property);
                break;
/* CQ 954931 - Changes to support Non-TS http streaming*/

            case OFS_HTTP_HEAD_REQUEST:
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_head_req = TRUE;
                break;
            case OFS_HTTP_RESPONSE_HEADER_REQUIRED:
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_response_hdr_req = TRUE;
                break;
            case OFS_CLOSE_NOTIFICATION_REQUIRED:
                g_ofs_data.object_tag_list[indx].extra_obj_info.close_notification_required = TRUE;
                break;


            case OFS_HTTP_RESPONSE_INFO:
                /* When set last chunk of data during an error condition will be given to MS */
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_last_chunk_required = TRUE;
                break;
#endif
            case OFS_OBJECT_TIMEOUT:
                g_ofs_data.object_tag_list[indx].extra_obj_info.obj_acquisition_timeout = pl_set_obj_property->obj_property->property.obj_timeout.timeout;
                break;

            case OFS_OBJECT_EXTRA_INFO:
                g_ofs_data.object_tag_list[indx].extra_obj_info.client_provides_memory = pl_set_obj_property->obj_property->property.obj_extra_info.client_provides_memory;
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_acq_priority = pl_set_obj_property->obj_property->property.obj_extra_info.obj_acq_priority;
                break;

            case OFS_OBJECT_CACHING_PRIORITY:
                g_ofs_data.object_tag_list[indx].extra_obj_info.obj_cache_priority = pl_set_obj_property->obj_property->property.caching_priority.caching_priority;
                break;

            case OFS_SOURCE_OBJECT_TAG:
                g_ofs_data.object_tag_list[indx].source_obj_tag = pl_set_obj_property->obj_property->property.source_obj_tag;
                break;

#ifdef HTTPC_USED
/* CQ784007-Enhancement for HTTP redirection support.*/
            case OFS_HTTP_AUTO_REDIRECTION_SUPPORT:
                g_ofs_data.object_tag_list[indx].extra_obj_info.redirection_prop.num_redirects = pl_set_obj_property->obj_property->property.ofs_http_redirection_prop.num_redirects;
                break;
/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
            case OFS_OBJECT_DOWNLOAD_PRIORITY:
                g_ofs_data.object_tag_list[indx].extra_obj_info.ofs_download_priority
                                       =  pl_set_obj_property->obj_property->property.obj_download_priority.download_priority;
                break;
#endif /*HTTPC_USED*/

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
            case OFS_HTTP_ERROR_RESPONSE_REQUIRED:
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_error_resp_required = TRUE;
                break;

/*CQ1146554- */
            case OFS_SOCKET_PARAMS:
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_is_streaming_data =
                              pl_set_obj_property->obj_property->property.ofs_http_socket_params.is_streaming_data;
                break;

            case OFS_OBJECT_ALIGNED_MEMORY_REQUIRED:
                 g_ofs_data.object_tag_list[indx].extra_obj_info.obj_memory_alignment =
							pl_set_obj_property->obj_property->property.ofs_object_memory_alignment_params.memory_alignement;
		 break;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
            case OFS_SOCKET_BINDING_PREFERENCE:
                for(counter = 0; counter < MAX_NUM_COEXISTING_INTERFACES ; counter ++)
                {                    
                    g_ofs_data.object_tag_list[indx].extra_obj_info.http_interface_preference.nw_pref[counter] = pl_set_obj_property->obj_property->property.ofs_http_interface_preference.nw_pref[counter];                                       
                }                 
                break;
#endif                 

            default:
                status = NOT_OK;
                break;
        }
    }

    return_payload.status = status;

    if (return_payload.status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsActionSetObjectProperty",
                 "(%s)ERROR - for setting property - %d status = %d ",
                 ((event == OFS_EV_SET_OBJECT_PROPERTY)?"SYNC":"ASYNC"),
                 pl_set_obj_property->obj_property->type,
                 return_payload.status));
    }

/* Post back the reply only incase of SYNC Set Object Property */
    if(event == OFS_EV_SET_OBJECT_PROPERTY)
    {
        OSSyncResponse( &return_payload, sizeof(return_payload), mailbox, OFS_TASK,
                        0, OFS_EV_SYNC_RETURN, mailbox_count);
    }
    else if(event == OFS_EV_SET_OBJECT_PROPERTY_ASYNC)
    {
/* ULive01729534 */
/* Incase of OFS_EV_SET_OBJECT_PROPERTY_ASYNC, we would have allocated memory
   in OFSSetObjectPropertyAsync(), lets free that now */
        OfsFreeObjectProperties(pl_set_obj_property->obj_property);
    }
    else
    {
        /* MISRA */
    }

}

/*******************************************************************************
 *  Function Name : OfsActionGetObjectProperty
 *  Description   : Handler for OFS_EV_GET_OBJECT_PROPERTY event posted by
 *                  OFSGetObjectProperty.
 *
 *  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Changes       : current_session
 *  Returns       : void but reponds via mailbox to OFSGetObjectProperty
 ******************************************************************************/
void OfsActionGetObjectProperty(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    STATUS  status = ERROR;
    OFS_PL_OBJECT_PROPERTY *pl_get_obj_property = payload;
    OFS_PL_SYNC_RETURN return_payload;

    switch(pl_get_obj_property->obj_property->type)
    {
#ifdef HTTPC_USED
        case OFS_HTTP_HEADER_ENTRY:
            status = OfsGetHttpResponseHeaderEntry(pl_get_obj_property->object_tag,
                                                   pl_get_obj_property->obj_property);
            break;

        case OFS_HTTP_HEADER_FULL:
            status = OfsGetHttpResponseHeaderFull(pl_get_obj_property->object_tag,
                                                  pl_get_obj_property->obj_property);
            break;

        /* CQ 962911 : Used to query the HTTP response code from the response header */
        case OFS_HTTP_RESPONSE_CODE:
            status = OfsGetHttpResponseCode(pl_get_obj_property->object_tag,
                                            pl_get_obj_property->obj_property);
            break;
#endif
        case OFS_OBJECT_IS_ARCHIVE:
              status = OfsGetArchiveType(pl_get_obj_property);
            break;

        default:
            status = NOT_OK;
            break;
    }

    return_payload.status = status;

    if (return_payload.status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsActionGetObjectProperty",
                 "ERROR - return_payload.status = %d ",
                 return_payload.status));
    }

    OSSyncResponse(&return_payload,
                   sizeof(return_payload),
                   mailbox,
                   OFS_TASK,
                   0,
                   OFS_EV_SYNC_RETURN,
                   mailbox_count);
}

#ifdef HTTPC_USED
/*******************************************************************************
 *  Function Name : OfsActionSetClientProperty
 *  Description   : Handler for OFS_EV_SET_CLIENT_PROPERTY event posted by
 *                  OFSSetClientProperty.
 *
 *  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Changes       : current_session
 *  Returns       : void but reponds via mailbox to OFSSetClientProperty
 ******************************************************************************/
void OfsActionSetClientProperty(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    STATUS  status = ERROR;
    OFS_PL_CLIENT_PROPERTY *pl_set_client_property = payload;
    OFS_PL_SYNC_RETURN return_payload;

    status = OfsSetClientSpecificProp(pl_set_client_property->client_property,
                                      pl_set_client_property->SendClientEv);

    return_payload.status = status;

    if (return_payload.status != OK)
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OfsActionSetClientProperty",
                 "ERROR - return_payload.status = %d ",
                 return_payload.status));
    }

    OSSyncResponse(&return_payload,
                   sizeof(return_payload),
                   mailbox,
                   OFS_TASK,
                   0,
                   OFS_EV_SYNC_RETURN,
                   mailbox_count);
}

#endif


/*******************************************************************************
 *
 *  Function Name : OFSOpenObjectEx
 *  Description   : Open object via the OFS. If OK returned, EV_OBJECT_ACQUIRED
 *                  or EV_OBJECT_NOT_ACQUIRED will be sent to the client, else
 *                  no event will be sent.
 *
 *                  It is unsafe to perform cache or file manager calls in this
 *                  context, so an event is sent to the OFS task to complete the
 *                  operation
 *
 *  Parameters    : object_name         the name of the object
 *                  open_mode           The way to open the object
 *                  object_size         The size of the object
 *                  object_tag          (input) object tag
 *                  fn_callback         Callback function pointer to send
 *                                      response on
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OFSOpenObjectEx(const UBYTE *object_name,
                       UBYTE *open_mode,
                       ULONG object_size,
                       OBJ_TAG object_tag,
                       OFSFNCLBK fn_callback)
{
    STATUS status = OK;
    size_t len = 0;
    OFS_PL_OPEN_OBJECT payload;
    OFS_CLIENT send_event;
    USHORT indx;

    send_event.client_callback_fn = fn_callback;

    status = OfsObjTagToIndex(object_tag, &indx);

    if (OK == status)
    {
        /* find the length of the name string */
        len = strlen((char*)object_name);
    }

    /* if len of string not too long*/
    if ((OK == status) && (len <= MAX_PATH_LEN))
    {
        /* Copy the object_name to a dynamic buffer for passing to OFS task */
        payload.object_name = (UBYTE*)APIPseudoMalloc(len + 1);

        if (payload.object_name)
        {
            strcpy((char *)payload.object_name, (char *)object_name);
            payload.client.send_event_type = FN_CALLBACK;
            payload.client.send_event = send_event;
            payload.object_tag = object_tag;
            memcpy(payload.open_mode, open_mode, OFS_OPEN_MODE_LENGTH);
            payload.object_size = object_size;
            payload.model.http_model.type = OFS_HTTP_VALIDATION_NONE;

            /* Post request to OFS task to actually open the object */
            OSQEasyPost(&payload,
                        sizeof(OFS_PL_OPEN_OBJECT),
                        OFS_EV_QUEUE,
                        DUMMY_TASK,
                        OFS_TASK,
                        OFS_EV_OPEN_OBJECT);

            /* This event is processed by OfsActionOpenObject() */
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "OFSOpenObjectEx",
                     "ERROR - OFS_DYNAMIC_MEMORY_FAILURE"));

            OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
        }
    }
    else if (OK == status)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "OFSOpenObjectEx",
                 "ERROR - OFS_PATH_LEN_TOO_LONG"));

        OfsError(OFS_PATH_LEN_TOO_LONG);
        status = ERR_OFS_UNSPECIFIED;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSOpenObject
 *  Description   : Open object via the OFS. If OK returned, EV_OBJECT_ACQUIRED
 *                  or EV_OBJECT_NOT_ACQUIRED will be sent to the client, else
 *                  no event will be sent.
 *
 *                  It is unsafe to perform cache or file manager calls in this
 *                  context, so an event is sent to the OFS task to complete the
 *                  operation
 *
 *  Parameters    : object_name         the name of the object
 *                  open_mode           The way to open the object
 *                  object_size         The size of the object
 *                  object_tag          (output) points to a reference to the object
 *                  fn_callback         Callback function pointer to send
 *                                      response on
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED etc
 *
 ******************************************************************************/
STATUS OFSOpenObject(const UBYTE *object_name, UBYTE *open_mode,  ULONG object_size,
               OBJ_TAG *p_object_tag, OFSFNCLBK fn_callback)
{
    OFS_CLIENT client;

    client.client_callback_fn = fn_callback;

    return(OfsRequestOpenObject(object_name, open_mode, object_size, p_object_tag, FN_CALLBACK,
    client));
}


/*******************************************************************************
 *
 *  Function Name : OFSOpen
 *  Description   : Open object via the OFS. If OK returned, EV_OBJECT_ACQUIRED
 *                  or EV_OBJECT_NOT_ACQUIRED will be sent to the client, else
 *                  no event will be sent.
 *
 *                  This function is called only from APIOfsObjectOpen() and
 *                  APIOfsObjectPreload() in the context of the calling App.
 *
 *                  It is unsafe to perform cache or file manager calls in this
 *                  context, so an event is sent to the OFS task to complete the
 *                  operation
 *
 *  Parameters    : object_name         the name of the object
 *                  open_mode           The way to open the object
 *                  object_size         The size of the object
 *                  object_tag          (output) points to a reference to the object
 *                  client_ev_queue     Event queue to post response on
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED etc
 *
 ******************************************************************************/
STATUS OFSOpen(const UBYTE *object_name, UBYTE *open_mode,  ULONG object_size,
               OBJ_TAG *p_object_tag, OS_EVENT *client_ev_queue)
{
    OFS_CLIENT  client;
    USHORT      count = 0;
    UBYTE       request_open_mode[3] = {'\0'};        /* open mode can be "w"/"r"/"w+"/"r+"
                                               for that purpose array length 3 is enough */
    client.client_ev_queue = client_ev_queue;

    /* Converting all the open mode to lower case  */
    for (count = 0; (open_mode[count] != '\0') && (count < 3); count++)
    {
        request_open_mode[count] = tolower(open_mode[count]);
    }

    return(OfsRequestOpenObject(object_name,
                                request_open_mode,
                                object_size,
                                p_object_tag,
                                EV_QUEUE,
                                client));
}

/*******************************************************************************
 *
 *  Function Name : OFSOpenSync
 *  Description   : Open object via the OFS. If OK returned, object size
 *                  and file data pointer will be returned synchornously.
 *
 *                  This function is called only from APIOfsObjectOpenSync()
 *                  in the context of the calling App.
 *
 *
 *  Parameters    : object_name         the name of the object
 *                  open_mode           The way to open the object
 *                  object_size         The size of the object shall be returned on success.
 *                  object_tag          (output) points to a reference to the object
 *                  file_base           pointer to the file data
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED, ERR_OFS_NO_INTERNAL_RESOURCE, ERR_OFS_INVALID_SCHEME
 *                  ERR_OFS_OBJ_NOT_FOUND ,
 ******************************************************************************/
STATUS OFSOpenSync(const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *object_size,
               OBJ_TAG *p_object_tag)
{
  STATUS             status = OK;
  size_t             len;
  USHORT             indx = 0;
  OFS_PL_OPEN_OBJECT_SYNC pld;
  OFS_PL_SYNC_RETURN ret_pl;
  ULONG return_event;


  len = strlen((const char *)object_name);

  /* if len of string not too long*/
  if (len <= MAX_PATH_LEN)
  {

    /* Copy the object_name to a dynamic buffer for passing to OFS task */
    pld.object_name = (UBYTE*)APIPseudoMalloc(len + 1);

    if (pld.object_name)
    {
      strcpy((char *)pld.object_name, (char *)object_name);
      /* find free object tag (NB. this updates the APP's variable thru' ptr) */
      status = FindFreeObjectTag(p_object_tag);

      if (status == OK)
      {
           pld.object_tag = *p_object_tag;
           memcpy(pld.open_mode, open_mode, OFS_OPEN_MODE_LENGTH);
           pld.object_size = object_size;
           pld.file_base = file_base;

           /* Post request to OFS task to actually open the object synchronously*/
           if((status = OSQEasyPostSyncTimeout(&pld,
                        sizeof(OFS_PL_OPEN_OBJECT),
                        OFS_EV_QUEUE,
                        DUMMY_TASK,
                        OFS_TASK,
                        OFS_EV_OPEN_OBJECT_SYNC,
                        &return_event,
                        &ret_pl,
                        sizeof(ret_pl),
                        OS_NO_TIMEOUT)) == OK)
           /* This event is processed by OfsActionOpenObjectSync() */
           {
             status = ret_pl.status;
           }
           else
           {
               /* Posting failed free the tag and objectname here. */
               OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "OFSOpenSync",
                       "ERROR - OSQEasyPostSyncTimeout() FAILED "));
               APIPseudoFree(pld.object_name);
           }
           if(status != OK)
           {
               OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "OFSOpenSync",
                       "ERROR -FAILED to open file,Free the object Tag!"));
               OfsObjTagToIndex(pld.object_tag, &indx);
               OfsFreeObjectTag(indx);
           }
      }
      else
      {
          OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OFSOpenSync",
                  "ERROR - FindFreeObjectTag() returns status =  %d ", status));

          /* FindFreeObjectTag failed - free the object_name buffer */
          APIPseudoFree(pld.object_name);
      }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OFSOpenSync",
                "ERROR - OFS_DYNAMIC_MEMORY_FAILURE "));

        OfsError(OFS_DYNAMIC_MEMORY_FAILURE);
        status = ERR_OFS_NO_INTERNAL_RESOURCE;
    }
  }
  else
  {
      OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "OFSOpenSync",
              "ERROR - OFS_PATH_LEN_TOO_LONG "));

      OfsError(OFS_PATH_LEN_TOO_LONG);
      status = ERR_OFS_UNSPECIFIED;
  }

  return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsActionOpenObjectSync
 *  Description   : Handles the event OFS_EV_OPEN_OBJECT_SYNC within the context of
 *                  the OFS task, sent in the App context from OFSOpenSync().
 *
 *  Parameters    : payload          the OFS_EV_OPEN_OBJECT payload contains
 *                  object_name      in a PseudoMalloc'd buffer (we free it)
 *                  object_tag       identifies allocated object list entry
 *                  open_mode[2]     "r"
 *                  object_size      valid for open_mode "w" only
 *                  file_base        pointer to the file data.
 *  Changes       :
 *  Returns       : OFS_PL_OPEN_OBJECT_SYNC_RETURN
 *
 ******************************************************************************/

void OfsActionOpenObjectSync(OFS_PL_OPEN_OBJECT_SYNC *payload,  OS_EVENT *mailbox, USHORT mailbox_count)
{
  USHORT       indx;
  STATUS       status = ERR_OFS_UNSPECIFIED;
  OBJECT_LIST  *object_entry;
  OFS_PL_SYNC_RETURN return_payload;
  OBJ_TAG p_object_tag_dummy = 0;

  status = OfsObjTagToIndex(payload->object_tag, &indx);

  if (status == OK)
  {
    object_entry = &g_ofs_data.object_tag_list[indx];
    object_entry->state = OBJ_STATE_CHECKING;
    object_entry->cache_index = OFS_CACHE_INVALID_INDEX;      /* default */

    /* Get the Cache Filename built in a dynamic buffer */
    status = OfsCacheNameBuild(payload->object_name,
                               &object_entry->cache_filename,
                               &object_entry->scheme);

    if (status != OK)
    {
      OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
              "OfsActionOpenObjectSync",
              "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

      OfsError(OFS_BUILD_CACHE_NAME_FAILED);
    }
    else
    {
        switch (object_entry->scheme)
        {
            case FILE_SCHEME:
                status = OpenFileObject(object_entry->cache_filename,
                                        payload->open_mode,
                                        payload->object_size,
                                        indx,
                                        payload->file_base,
                                        TRUE);
                break;

            case FFS_SCHEME:
            {
                status = OFS_OpenFFSObject(object_entry, *payload->object_size, payload->open_mode,
                                                      payload->object_tag, &p_object_tag_dummy);

                /* For FFS,BFS and HDD scheme we will not be able to get file pointer.
                   File data can be accessed only through read and write calls */
                *payload->file_base = NULL;
            }
            break;

#ifdef BFS_USED
            case BFS_SCHEME:
            {
                if(strlen((const char *)object_entry->cache_filename) < BFS_MAX_FILE_NAME_LEN)
                {
                    status = OFS_OpenBFSObject(object_entry, *payload->object_size, payload->open_mode,
                                               indx, payload->object_tag, &p_object_tag_dummy);

                    /* For FFS,BFS and HDD scheme we will not be able to get file pointer.
                       File data can be accessed only through read and write calls */
                    *payload->file_base = NULL;
                }
                else
                {
                    status = ERR_OFS_INVALID_PARAMETER;
                }
            }
            break;
#endif /* BFS_USED */
#ifdef SAM_USED
            case HDD_SCHEME:
            {
                status = OFS_OpenHDDObject(object_entry, *payload->object_size, payload->open_mode,
                                           payload->object_tag, &p_object_tag_dummy);

                /* For FFS,BFS and HDD scheme we will not be able to get file pointer.
                   File data can be accessed only through read and write calls */
                *payload->file_base = NULL;
            }
            break;
#endif

#ifdef LINUX_FS_ENABLE
            /* TMPFS support for EPG Ads */
            case LINUX_FS_SCHEME:
            {
                status = OFS_OpenTMPFSObject(object_entry, *payload->object_size, payload->open_mode,
                                           payload->object_tag, &p_object_tag_dummy);

                /* For FFS,BFS and HDD scheme we will not be able to get file pointer.
                   File data can be accessed only through read and write calls */
                *payload->file_base = NULL;
            }
            break;
#endif /* LINUX_FS_ENABLE */


            default:
                status = ERR_OFS_INVALID_SCHEME;

                OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "OfsActionOpenObjectSync",
                      "ERROR - ERR_OFS_INVALID_SCHEME"));

                OfsError(OFS_SCHEME_NOT_SUPPORTED);
                break;
        } /* End of switch */
    }
  }
  else
  {
      OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
              "OfsActionOpenObject",
              "ERROR - OFS_INVALID_OBJ_TAG"));

      OfsError(OFS_INVALID_OBJ_TAG);
    /* NB. This should never happen. If it does, we must not attempt to clean
           up the object_tag_list and we cannot send an event back to the client
           because we don't know who he is!
    */
  }

  /* Release the dynamic object_name string in ALL cases */
  APIPseudoFree(payload->object_name);

  if (mailbox)
  {
      return_payload.status = status;
      OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK, 0, OFS_EV_SYNC_RETURN, mailbox_count);
  }

  return;
}


/*******************************************************************************
 *
 *  Function Name : OfsActionOpenObject
 *  Description   : Handles the event OFS_EV_OPEN_OBJECT within the context of
 *                  the OFS task, sent in the App context from OFSOpen().
 *
 *  Parameters    : payload             the OFS_EV_OPEN_OBJECT payload contains
 *                  object_name      in a PseudoMalloc'd buffer (we free it)
 *                  object_tag       identifies allocated object list entry
 *                  open_mode[2]     "r" or "w"
 *                  object_size      valid for open_mode "w" only
 *                  client_ev_queue  event queue to post response on
 *  Changes       :
 *  Returns       : none
 *
 ******************************************************************************/

void OfsActionOpenObject(OFS_PL_OPEN_OBJECT *payload)
{
    USHORT        indx;
    STATUS        status = ERR_OFS_UNSPECIFIED;
    OBJECT_LIST   *object_entry;

    status = OfsObjTagToIndex(payload->object_tag, &indx);

    if (status == OK)
    {
        object_entry = &g_ofs_data.object_tag_list[indx];
        object_entry->send_event = payload->client;
        object_entry->state = OBJ_STATE_CHECKING;
        object_entry->cache_index = OFS_CACHE_INVALID_INDEX;      /* default */

        /* CQ1138092: Memory Leak found here */
        if(NULL == object_entry->cache_filename)
        {
            /* Get the Cache Filename built in a dynamic buffer */
            status = OfsCacheNameBuild(payload->object_name,
                                   &object_entry->cache_filename,
                                   &object_entry->scheme);
        }

        if((status == OK) && (object_entry->scheme != HTTP_SCHEME) && object_entry->extra_obj_info.obj_memory_alignment)
	{
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                     "OfsActionOpenObject",
                     "ERROR - OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER - property obj_memory_alignment is applicable to http scheme only"));

			status = ERR_OFS_INVALID_REQ;
            OfsError(OFS_FILE_OBJECT_OPEN_INVALID_PARAMETER);
	}

        if (status != OK)
        {
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                     "OfsActionOpenObject",
                     "ERROR - OFS_BUILD_CACHE_NAME_FAILED"));

            OfsError(OFS_BUILD_CACHE_NAME_FAILED);
        }
        else
        {
            switch (object_entry->scheme)
            {
                case FILE_SCHEME:
                    status = OpenFileObject(object_entry->cache_filename,
                                            payload->open_mode,
                                            &payload->object_size,
                                            indx,
                                            NULL,
                                            FALSE);
                  break;

                case DSMCC_SCHEME:
                    status = OpenDsmccObject(payload,
                                             object_entry->cache_filename,
                                             indx);
                  break;

#ifdef HTTPC_USED
                case HTTP_SCHEME:
                case HTTPS_SCHEME:
                   status = OpenHttpObject(payload ,
                                           object_entry->cache_filename,
                                           indx);
                  break;
#endif /* HTTPC_USED */

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
                case USBFS_SCHEME:
                case LINUX_FS_SCHEME:
                    status = OfsOpenUsbfsObject(object_entry->cache_filename,
                                            payload->open_mode,
                                            payload->object_size,
                                            indx);
                  break;
#endif
                case ARCHIVE_SCHEME:
                    status = OpenArchiveObject(payload->object_name, indx);
                    break;

                default:
                    status = ERR_OFS_INVALID_SCHEME;

                    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "OfsActionOpenObject",
                             "ERROR - ERR_OFS_INVALID_SCHEME"));

                    OfsError(OFS_SCHEME_NOT_SUPPORTED);
                    break;
            } /* End of switch */
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "OfsActionOpenObject",
                 "ERROR - OFS_INVALID_OBJ_TAG"));

        OfsError(OFS_INVALID_OBJ_TAG);
        /* NB. This should never happen. If it does, we must not attempt to clean
               up the object_tag_list and we cannot send an event back to the client
               because we don't know who he is!
        */
    }

    /* Release the dynamic object_name string in ALL cases */
    APIPseudoFree(payload->object_name);

    if (status != OK && status != ERR_OFS_INVALID_OBJECT_TAG && status != OFS_CHUNK_ARRIVED)
    {
        /* Send EV_OFS_OBJECT_NOT_ACQUIRED event back to the App */
        OfsOpenFailed(indx, status);
    }
}

/*******************************************************************************
 *
 *  Function Name : OpenFileObject
 *  Description   : Open an object resident in the FM
 *
 *  Parameters    :
 *                  cache_filename      the name of the object
 *                  open_mode           read 'r' or write 'w'
 *                  object_size         object size (valid only if 'w' mode)
 *                  indx                indx of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OpenFileObject(UBYTE *cache_filename, UBYTE *open_mode, ULONG *object_size, USHORT indx, UBYTE **file_base, BOOLEAN sync_post)
{
  STATUS status = OK;
   /* open file object and notify client if successful or not */
  status = OfsOpenFromFM(&cache_filename[FILE_SCHEME_TAG_LEN],
                         open_mode,
                         object_size,
                         indx,
                         file_base,
                         sync_post);

  /* If there is an error opening the file then ERR_OFS_OBJ_NOT_FOUND */
  /* event has already sent in OfsOpenFromFM() so return OK */
  /* This prevents it being sent again by OfsActionOpenObject() */
  /* This matches the behavoiur of the DSMCC and HTTP schemes */
  if(sync_post == FALSE)
  {
    /* Always return OK if asynchornous request*/
    status = OK;
  }
  return (status);
}

/*******************************************************************************
 *
 *  Function Name : OpenDsmccObject
 *  Description   : Open an object from the DSMCC carousel
 *
 *  Parameters    :
 *                  object_name         the name of the object
 *                  open_mode           read 'r'
 *                  indx                indx of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OpenDsmccObject(OFS_PL_OPEN_OBJECT *object, UBYTE *cache_filename, USHORT indx)
{
  STATUS      status = OK;
  ULONG       live_version;
  OFS_CACHE_VALIDITY cache_validity;
  USHORT      cache_index = OFS_CACHE_INVALID_INDEX;
  USHORT      srch_index;
  BOOLEAN     use_cached_object = FALSE; /* default means we have to use DSMCC */

/********************* Determine whether we can use cached object *************************/

  /* Determine if object is in cache and if so, lock it */
  if (OfsCacheLock(cache_filename, &cache_index) == OK)
  {
    /* It's there, and we've locked it! Determine whether we need to check if it is up-to-date */
    (void)OfsCacheGetValidity(cache_index, &cache_validity);

    /*If object is potentially out of date*/
    if (!(cache_validity.dsmcc.status & OFS_CACHE_ENTRY_UP_TO_DATE))
    {
      /*Determine the version number of this object in the carousel*/
      if (OfsEnquireDsmccObjectVersion(&cache_filename[DSMCC_SCHEME_TAG_LEN + 1], &live_version) == OK)
      {
        /*If object up-to-date*/
        if (cache_validity.dsmcc.version == live_version)
        {
          use_cached_object = TRUE;

          /*Update cache records to indicate this object now upto date*/
          cache_validity.dsmcc.status |= OFS_CACHE_ENTRY_UP_TO_DATE;
          OfsCacheSetValidity(cache_index, &cache_validity);
        }
        else /*Object out of date*/
        {
          /*If we cannot remove cached old version of object then we will have
            to use old cached version this time*/
          (void)OfsCacheUnlock(cache_index);
          if (OfsCacheRemoveObject(cache_index) != OK)
          {
            OfsCacheLock(cache_filename, &cache_index); /* re-lock it */
            use_cached_object = TRUE;
          }
        }
      }
      else
      {
         /*Problem in getting version number from carousel, assume object is out-of-date */

        /*If we cannot remove cached old version of object then we will have
          to use old cached version this time*/
        (void)OfsCacheUnlock(cache_index);
        if (OfsCacheRemoveObject(cache_index) != OK)
        {
          OfsCacheLock(cache_filename, &cache_index); /* re-lock it */
          use_cached_object = TRUE;
        }
      }
    }
    else /*Object in cache and up-to-date*/
    {
      use_cached_object = TRUE;
    }
  }

/* Save indx to locked cache file (if any) for unlocking in OfsClose */
  g_ofs_data.object_tag_list[indx].cache_index = cache_index;

/******************** Use cached object or acquire from dsmcc carousel ********************/

  if (use_cached_object == TRUE)
  {
    /* get object from cache and notify client*/
    status = OfsOpenFromFM(cache_filename, object->open_mode, NULL, indx, NULL, FALSE);

    if (status != OK)
    {
      /*Object should be accessable in cache but is not*/
      OfsError(OFS_CACHE_RECORD_ERROR);
      /* Attempt to recover from this error condition */
      (void)OfsCacheUnlock(cache_index);
      (void)OfsCacheRemoveObject(cache_index);
      cache_index = OFS_CACHE_INVALID_INDEX;
      use_cached_object = FALSE;
    }
  }

  if (use_cached_object == FALSE)
  {
    /* If we are already checking (another instance of) this object, simply
       link the entries together */

    for (srch_index = 0; srch_index < NO_OF_OBJECT_HANDLES; srch_index++)
    {
      if (srch_index != indx &&
          g_ofs_data.object_tag_list[srch_index].scheme == g_ofs_data.object_tag_list[indx].scheme &&
          g_ofs_data.object_tag_list[srch_index].state == OBJ_STATE_CHECKING &&
          strcmp((char *)g_ofs_data.object_tag_list[srch_index].cache_filename,
                 (char *)g_ofs_data.object_tag_list[indx].cache_filename) == 0)
      {
        /* Found another live entry for the same object, chain to it */
        g_ofs_data.object_tag_list[indx].link = g_ofs_data.object_tag_list[srch_index].link;
        g_ofs_data.object_tag_list[srch_index].link = indx;
        break;
      }
    }

    if(g_ofs_data.object_tag_list[indx].source_obj_tag != 0)
    {
       status = OpenArchiveObject(object->object_name, indx);
    }
    else if (srch_index == NO_OF_OBJECT_HANDLES)  /* ie. not found */
    {
      /*Schedule acquisition of object from DSMCC carousel*/
      status = OfsDsmccAcquireNamedObject((UBYTE *)&cache_filename[DSMCC_SCHEME_TAG_LEN + 1], OFS_INDEX_TO_TAG(indx));
    }

    /* if we fail, return error code */
    if (status != OK)
    {
      status = ERR_OFS_UNSPECIFIED;
      OfsError(OFS_DSMCC_OBJECT_OPEN_ERROR);
    }
  }

  return (status);
}


#ifdef HTTPC_USED
static BOOLEAN IsHttpLoObject(UBYTE *object_name)
{
    BOOLEAN isLoPlayer = FALSE;
    UBYTE string[HTTP_LO_LENGTH+ 1] = "\0";

    if(object_name != NULL)
    {
        strncpy((char *)string, (char *)object_name, HTTP_LO_LENGTH + 1);
        string[HTTP_LO_LENGTH] = '\0';
        if (strcmp((char*)string, HTTP_LO_IDENTIFIDER) == 0)
        {
            isLoPlayer = TRUE;
        }
    }
    return isLoPlayer;
}

/*******************************************************************************
 *
 *  Function Name : OpenHttpObject
 *  Description   : Open an object from HTTP
 *                  Http or https requests are handled in the same way.
 *                  Any http(s) response with a zero last modified value is treated
 *                  as non-cacheable, and the caching facility is used only for
 *                  holding the response data returned.
 *
 *  Parameters    :
 *                  object_name         the name of the object passed from API
 *                  cache_filename      the converted name for cache enquiries
 *                  indx                indx of object in object_tag_list
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS OpenHttpObject(OFS_PL_OPEN_OBJECT *object,
                             UBYTE *cache_filename,
                             USHORT indx)
{
    STATUS      status = OK, http_hdr_cache_status = NOT_OK;
    NDS_TIME    nds_time;
    TIME_STAMP  current_time;
    OFS_CACHE_VALIDITY cache_validity = {{0}};
    USHORT      cache_index = OFS_CACHE_INVALID_INDEX;
    USHORT      srch_index = NO_OF_OBJECT_HANDLES; /* no acquisitions in progress */
    BOOLEAN     use_cached_object = FALSE; /* default means we have to use HTTP */
    BOOLEAN     security_scheme = FALSE;   /* default to non secure HTTP */
    HTTP_EXTRA_PARAMS extra_params;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT     
    USHORT counter;
#endif

    /* removing pc-lint warning */
    memset(&extra_params,0,sizeof(HTTP_EXTRA_PARAMS));

    /* Determine if object is in cache and if so, lock it
    To get the last modified time from the server by posting an HEAD request */
    if (OfsCacheLock(cache_filename, &cache_index) != OK
        || object->model.http_model.type != OFS_HTTP_VALIDATION_NONE)
    {
        /* not resident in cache (or has a last_modified timestamp of zero) */
        cache_validity.http.last_modified = (TIME_STAMP)0;
    }
    else
    {
        /* The entry has a last_modified timestamp, and we've locked it! */
        /* Check here for an acquisition in progress for the same object. Any
        cached entry for this object must be considered invalid until the
        HTTP READ request has completed. */
        for (srch_index = 0; srch_index < NO_OF_OBJECT_HANDLES; srch_index++)
        {
            if (srch_index != indx &&
                g_ofs_data.object_tag_list[srch_index].scheme == g_ofs_data.object_tag_list[indx].scheme &&
                g_ofs_data.object_tag_list[srch_index].state <= OBJ_STATE_PROCESSED)
            {
                if (g_ofs_data.object_tag_list[srch_index].cache_filename != NULL)
                {
                    if (strcmp((char *)g_ofs_data.object_tag_list[srch_index].cache_filename,
                    (char *)g_ofs_data.object_tag_list[indx].cache_filename) == 0)
                    {
                        /* do fresh request for the aligned memory, don't read from cache and don't cache */
                        if(g_ofs_data.object_tag_list[srch_index].extra_obj_info.obj_memory_alignment)
                        {
                            cache_index = OFS_CACHE_INVALID_INDEX;
                            break;
                        }
                        else if (g_ofs_data.object_tag_list[srch_index].state == OBJ_STATE_CHECKING)
                        {
                            break;
                        }
                    }
                }
            }
        }

        if(g_ofs_data.object_tag_list[indx].extra_obj_info.obj_memory_alignment)
        {
            cache_index = OFS_CACHE_INVALID_INDEX;
        }

        if(cache_index != OFS_CACHE_INVALID_INDEX)
        {
            if (srch_index != NO_OF_OBJECT_HANDLES)
            {
                /* Found another live entry for the same cached object, chain to it */
                g_ofs_data.object_tag_list[indx].link = g_ofs_data.object_tag_list[srch_index].link;
                g_ofs_data.object_tag_list[srch_index].link = indx;
                /* change state to avoid trying to cancel the HTTP acquisition for this link */
                g_ofs_data.object_tag_list[indx].state = OBJ_STATE_LINKED;
                /* increment the CMI memory lock count for the linked acquisition */
                (void)OfsCacheIncMemoryLock(cache_index);
            }
            else
            {
                /* We need to check if the cached entry is up-to-date */
                (void)OfsCacheGetValidity(cache_index, &cache_validity);

                /* Get the current time as a TIME_STAMP for comparison */
                if (GetUtcNdsCurrentTime(&nds_time) == OK)  /* time n/a if never tuned to a TS */
                {
                    current_time = ConvertNdsTimeToTimeStamp(&nds_time);

                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "OpenHttpObject",
                            "current time = %lu cache_lifetime = %lu last_checked+default_time = %lu",
                            current_time,
                            cache_validity.http.cache_lifetime,
                            cache_validity.http.last_checked + OFS_HTTP_DEFAULT_CACHE_LIFETIME));

#ifndef CORE_IP_DISABLE_CACHE_CALC_FROM_HTTP_SERVER_RESPONSE
                    /* Check for cache life expiry */
                    if(current_time <= cache_validity.http.cache_lifetime)
                    {
                        /* Cache entry is up-to-date enough to re-use without checking */
                        use_cached_object = TRUE;
                    }
#endif /*CORE_IP_DISABLE_CACHE_CALC_FROM_HTTP_SERVER_RESPONSE*/

                    if (current_time <= (cache_validity.http.last_checked + OFS_HTTP_DEFAULT_CACHE_LIFETIME))
                    {
                        /* Cache entry is up-to-date enough to re-use without checking */
                        use_cached_object = TRUE;
                    }
                }

                /* If the object is in use, we will have to use old cached version this time */
                if ((use_cached_object == FALSE) &&
                    (OfsCacheGetLockCount(cache_index) > 1))
                {
                    use_cached_object = TRUE;
                }

                OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "OpenHttpObject",
                        "use_cached_object = %s ",
                        use_cached_object==TRUE?"TRUE":"FALSE"));
            }
        }
    }

    /* Save indx to locked cache file (if any) for unlocking in OfsClose */
    g_ofs_data.object_tag_list[indx].cache_index = cache_index;

    if (srch_index == NO_OF_OBJECT_HANDLES)
    {
        if (use_cached_object == TRUE)
        {
            if (g_ofs_data.object_tag_list[indx].extra_obj_info.obj_cache_priority == OFS_OBJ_CACHING_PRIORITY_HIGH)
            {
                (void)OfsMoveObjectToHighCache(cache_index);
            }
            status = OfsCacheRead(cache_index, indx);

            if (status != OK)
            {
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                        "OpenHttpObject",
                        "ERROR - OFS_CACHE_RECORD_ERROR"));

                /*Object should be accessable in cache but is not*/
                OfsError(OFS_CACHE_RECORD_ERROR);
            }
        }
        else
        {
            g_ofs_data.object_tag_list[indx].extra_obj_info.validation_obj = object->model.http_model;
            /* Schedule acquisition of object from HTTP task passing the full URL */
            if (g_ofs_data.object_tag_list[indx].scheme == HTTPS_SCHEME)
            {
                security_scheme = TRUE;
            }

            /* Copy the extra parameters */
            extra_params.http_acq_priority = g_ofs_data.object_tag_list[indx].extra_obj_info.http_acq_priority;
            extra_params.http_response_hdr_req = g_ofs_data.object_tag_list[indx].extra_obj_info.http_response_hdr_req;
            extra_params.obj_acquisition_timeout = g_ofs_data.object_tag_list[indx].extra_obj_info.obj_acquisition_timeout;
            extra_params.client_provides_memory = g_ofs_data.object_tag_list[indx].extra_obj_info.client_provides_memory;
            extra_params.validation_obj = object->model.http_model; /* Properties to be validated for the object */
            extra_params.http_last_chunk_required = g_ofs_data.object_tag_list[indx].extra_obj_info.http_last_chunk_required;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
            for (counter = 0; counter < MAX_NUM_COEXISTING_INTERFACES ; counter++)
            {
                extra_params.http_interface_preference.nw_pref[counter] = g_ofs_data.object_tag_list[indx].extra_obj_info.http_interface_preference.nw_pref[counter];                
            }
#endif

            /*CQ1146554-*/
            extra_params.http_is_streaming_data = g_ofs_data.object_tag_list[indx].extra_obj_info.http_is_streaming_data;

            /* CQ 982743 - HTTP prioritization required for Streaming and Background data */
            switch(g_ofs_data.object_tag_list[indx].extra_obj_info.ofs_download_priority)
            {
                case OFS_OBJ_DOWNLOAD_PRIORITY_LOW:
                {
                    extra_params.http_download_priority = HTTP_PRIORITY_LOW;
                }
                break;

                case OFS_OBJ_DOWNLOAD_PRIORITY_MEDIUM:
                {
                    extra_params.http_download_priority = HTTP_PRIORITY_MEDIUM;
                }
                break;

                case OFS_OBJ_DOWNLOAD_PRIORITY_HIGH:
                {
                    extra_params.http_download_priority = HTTP_PRIORITY_HIGH;
                }
                break;

                default:
                {
                    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                            "OpenHttpObject",
                            "ERROR - invalid ofs priority. setting default http priority to HIGH"));

                    extra_params.http_download_priority = HTTP_PRIORITY_HIGH;
                }
                break;
            }

            /* CQ 1000971 - HTTP error status response handling in core HTTP client */
            extra_params.http_error_resp_required = g_ofs_data.object_tag_list[indx].extra_obj_info.http_error_resp_required;

            /* CQ784007 - Enhancement for HTTP redirection support.*/
            extra_params.redirection_prop.num_redirects = g_ofs_data.object_tag_list[indx].extra_obj_info.redirection_prop.num_redirects;

            /* by default, http client will do SGW if HTTP_SGW_USED is defined */
            extra_params.enable_sgw_processing = TRUE;

            /*Get the actual value */
            OFSGetClientSpecificProp(OFS_CLIENT_PROPERTY_TYPE_SGW,
            &extra_params.enable_sgw_processing,
            g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn);

            http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                              HTTP_HEADER_TYPE_FULL,
                              &extra_params.http_std_or_full_hdr_size,
                              &extra_params.http_std_or_full_hdr_tag);

            if(http_hdr_cache_status != OK)
            {
                http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                                                                            HTTP_HEADER_TYPE_ENTRY_STD_HTTP,
                                                                            &extra_params.http_std_or_full_hdr_size,
                                                                            &extra_params.http_std_or_full_hdr_tag);

                if(OK == http_hdr_cache_status)
                {
                    extra_params.header_type_bitmask = HTTP_HEADER_TYPE_ENTRY_STD_HTTP;
                }

                http_hdr_cache_status = OfsGetHeaderInfoFromHttpHeaderCache(OFS_INDEX_TO_TAG(indx),
                                                                            HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP,
                                                                            &extra_params.http_client_proprietary_hdr_size,
                                                                            &extra_params.http_client_proprietary_hdr_tag);

                if(OK == http_hdr_cache_status)
                {
                    extra_params.header_type_bitmask |= HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP;
                }
            }
            else
            {
                extra_params.header_type_bitmask = HTTP_HEADER_TYPE_FULL;
            }

            if(g_ofs_data.object_tag_list[indx].source_obj_tag != 0)
            {
                status = OpenArchiveObject(object->object_name, indx);
            }
/* CQ 954931 - Changes to support Non-TS http streaming*/
            else if(TRUE == g_ofs_data.object_tag_list[indx].extra_obj_info.http_head_req)
            {
                    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "OpenHttpObject",
                            "making HEADER request"));
#ifdef ENABLE_IP_MPF_SUPPORT
                //TODO: Need to implement for IP Multi Process Env.
                if(1)
#else
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if (IsIPAddressAcquiredForAnyInterface(extra_params.http_interface_preference.nw_pref))
#else
                if(TRUE == IsIpAddressAcquired())
#endif
#endif
                {
                    status = HTTAcquireHeaderObject(g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn,
                                                    (UBYTE *)object->object_name,
                                                    object->model.http_model,
                                                    OFS_INDEX_TO_TAG(indx),
                                                    security_scheme,
                                                    &extra_params);
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "OpenHttpObject",
                            "IsIpAddressAcquired() returned false"));

                    status = ERR_OFS_IP_NETWORK_DOWN;
                }

            }

            else if(g_ofs_data.object_tag_list[indx].extra_obj_info.validation_obj.type != OFS_HTTP_VALIDATION_NONE)
            {
                if(OFS_HTTP_VALIDATION_LAST_MODIFIED_TIME == g_ofs_data.object_tag_list[indx].extra_obj_info.validation_obj.type )
                {
#ifdef ENABLE_IP_MPF_SUPPORT
                    //TODO: Need to implement for IP Multi Process Env.
                    if(1)
#else
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                    if (IsIPAddressAcquiredForAnyInterface(extra_params.http_interface_preference.nw_pref))
#else
                    if(TRUE == IsIpAddressAcquired())
#endif
#endif
                    {
                        status = HTTAcquireHeaderObject(g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn,
                                                        (UBYTE *)object->object_name,
                                                        object->model.http_model,
                                                        OFS_INDEX_TO_TAG(indx),
                                                        security_scheme,
                                                        &extra_params);
                    }
                    else
                    {
                        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "OpenHttpObject",
                                "IsIpAddressAcquired() returned false"));

                        status = ERR_OFS_IP_NETWORK_DOWN;
                    }
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "OpenHttpObject",
                            " OFS_HTTP_VALIDATION_ENTITY_TAG is not supported "));
                }
            }
            else
            {
#ifdef ENABLE_IP_MPF_SUPPORT
                //TODO: Need to implement for IP Multi Process Env.
                if(IsHttpLoObject((UBYTE *)object->object_name))
#else
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if(IsHttpLoObject((UBYTE *)object->object_name) || (TRUE == IsIPAddressAcquiredForAnyInterface(extra_params.http_interface_preference.nw_pref)))

#else
                if(IsHttpLoObject((UBYTE *)object->object_name) || (TRUE == IsIpAddressAcquired()))
#endif
#endif
                {
                    if(FN_CALLBACK == g_ofs_data.object_tag_list[indx].send_event.send_event_type)
                    {
                        status = HTTAcquireObject(g_ofs_data.object_tag_list[indx].send_event.send_event.client_callback_fn,
                                                  (UBYTE *)object->object_name,
                                                  cache_validity.http.last_modified,
                                                  OFS_INDEX_TO_TAG(indx),
                                                  security_scheme,
                                                  &extra_params);
                    }
                    else
                    {
                        status = HTTAcquireObject(OfsApplCallbackFn,
                                                  (UBYTE *)object->object_name,
                                                  cache_validity.http.last_modified,
                                                  OFS_INDEX_TO_TAG(indx),
                                                  security_scheme,
                                                  &extra_params);
                    }
                }
                else
                {
                    OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "OpenHttpObject",
                            "IsIpAddressAcquired returned false, and player type is not http loopback"));
                    status = ERR_OFS_IP_NETWORK_DOWN;
                }
            }
            /********** CQ755370 *********/
            /* If there was an error in OFS context itself, lets decrement the lock count */
            /* and invalidate the entry in the g_ofs_data related to this request */

            if( (cache_index != OFS_CACHE_INVALID_INDEX) &&   /* There is an entry in cache and validity expired */
                (status != OK) )                              /* We tried requesting HTTP, but there was some error */
            {
                OfsCacheDecrementLockCount(cache_index);
                g_ofs_data.object_tag_list[indx].cache_index = OFS_CACHE_INVALID_INDEX;
            }
        }
    }

    /* If we fail, return error code */
    if ( (status != OK) && (status != ERR_OFS_IP_NETWORK_DOWN) )
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "OpenHttpObject",
                "ERROR - ERR_OFS_UNSPECIFIED"));

        status = ERR_OFS_UNSPECIFIED;
        OfsError(OFS_HTTP_OBJECT_OPEN_ERROR);
    }

    return (status);
}
#endif /* HTTPC_USED */

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
/*******************************************************************************
 *
 *  Function Name : IsIPAddressAcquiredForAnyInterface
 *  Description   : Finds the status of acquired ip address, as per any of the requested interface
 *  Context       : Called from OFS context, when clients of HTTPC wants to sendrequest to the server.
 *
 *  Parameters    : NW_DEV_TYPE    The Network Device Type
 *  Changes       :
 *  Returns       : TRUE or FALSE
 *
 ******************************************************************************/
static BOOLEAN IsIPAddressAcquiredForAnyInterface(NW_DEV_TYPE *nw_dev_type)
{
    STATUS status = FALSE;
    UBYTE i =0;

    if ((IsCoexistenceEnabled()== TRUE) && (IsBindPreferenceSet(nw_dev_type)== TRUE))
    {
        for (i=0 ; i< MAX_NUM_COEXISTING_INTERFACES ; i++)
        {
            if ((nw_dev_type[i] != INVALID_DEV ) && (IsIpAddressAcquiredForInterface(nw_dev_type[i]) == TRUE))
            {
                status = TRUE;
                break;
            }
        }
    }

    else
    {
        status = IsIpAddressAcquired();
    }

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : FindFreeObjectTag
 *  Description   : find a free object tag
 *  Context       : May be called in ANY context (typically called from the API
 *                  in APP context)
 *                  Interacts with OfsFreeObjectTag()
 *
 *  Parameters    : object_tag      The object tag
 *  Changes       :
 *  Returns       : OK, ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/
STATUS FindFreeObjectTag(OBJ_TAG *object_tag)
{
    STATUS status = ERR_OFS_NO_INTERNAL_RESOURCE;
    USHORT indx;
    USHORT end_indx = g_ofs_data.object_pos;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
     USHORT counter;
#endif

    /* loop through all of the available object tag slots starting from the last allocated */
    for (indx = (end_indx + 1); indx != end_indx; indx++)
    {
        /* check for roll over */
        if (indx >= NO_OF_OBJECT_HANDLES)
        indx = 0;

        OSEnterCritical();          /* ENSURE LIST UPDATE IS SINGLE-THREADED */
        /* if a free entry found stop */
        if (g_ofs_data.object_tag_list[indx].scheme == NO_SCHEME)
        {
            /* update the tag entry */
            g_ofs_data.object_pos = (UBYTE)indx;

            /* set the scheme to allocated so we don't reallocate it */
            g_ofs_data.object_tag_list[indx].scheme = (UBYTE)ALLOCATED_SCHEME;
            OSExitCritical();

            /* initialise other fields in the entry */
            g_ofs_data.object_tag_list[indx].cache_index = OFS_CACHE_INVALID_INDEX;
            g_ofs_data.object_tag_list[indx].file_tag.ram_tag = NULL;
            g_ofs_data.object_tag_list[indx].state = OBJ_STATE_NEW;
            g_ofs_data.object_tag_list[indx].link = NO_LINK;
            g_ofs_data.object_tag_list[indx].add_info_tag = NULL;
            g_ofs_data.object_tag_list[indx].cache_filename = NULL;    /* CQ1138092 */
            memset((void *)&g_ofs_data.object_tag_list[indx].extra_obj_info, 0x00, sizeof(OFS_EXTRA_OBJ_INFO));
            
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
             for (counter=0; counter < MAX_NUM_COEXISTING_INTERFACES; counter++)
            {
                g_ofs_data.object_tag_list[indx].extra_obj_info.http_interface_preference.nw_pref[counter] = INVALID_DEV;
            }
#endif             
            g_ofs_data.object_tag_list[indx].extra_obj_info.ofs_download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_HIGH;
            /*CQ1146554-*/
            g_ofs_data.object_tag_list[indx].extra_obj_info.http_is_streaming_data = FALSE;

            g_ofs_data.object_tag_list[indx].extra_obj_info.obj_memory_alignment = 0;
            /* return the tag */
            *object_tag = OFS_INDEX_TO_TAG(indx);
            status = OK;
            break; /* out of for-loop */
        }

        OSExitCritical();
    } /* end for-loop */

    if (status != OK)
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
        "FindFreeObjectTag",
        "status = ERR_OFS_NO_INTERNAL_RESOURCE"));

        OfsError(OFS_NO_FREE_OBJ_TAGS);
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsFreeObjectTag
 *  Description   : Free the object records
 *  Context       : May be called in ANY context (typically called from OFS
 *                  context)
 *                  Interacts with FindFreeObjectTag()
 *
 *  Parameters    : indx
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
void OfsFreeObjectTag(USHORT indx)
{
    /* If we have the file open, close it; in case of BFS Schema we dont allocate
       memory to ram_tag; so no need to free it. It is taken care in BFS_API_CLOSE() */
    if (
#ifdef BFS_USED
        (g_ofs_data.object_tag_list[indx].scheme != BFS_SCHEME) &&
#endif
        (g_ofs_data.object_tag_list[indx].file_tag.ram_tag)
        )
    {
        FMClose(&g_ofs_data.object_tag_list[indx].file_tag);
    }

    /* If we have the cache entry locked, unlock it */
    if (g_ofs_data.object_tag_list[indx].cache_index != OFS_CACHE_INVALID_INDEX)
    {
        (void)OfsCacheUnlock(g_ofs_data.object_tag_list[indx].cache_index);
        if ((g_ofs_data.object_tag_list[indx].scheme == HTTP_SCHEME) ||
            (g_ofs_data.object_tag_list[indx].scheme == HTTPS_SCHEME))
        {
            /* Unlock the CMI Memory block */
            (void)OfsCacheMemoryUnlock(g_ofs_data.object_tag_list[indx].cache_index);

            /* ULive01149729 - CLONE of 1131052: [PTM][LIVE]: AV freez observed on ABR service
               in time shift viewing [Kept for overnight] */
            if(g_ofs_data.object_tag_list[indx].object_type_tag != NULL)
            {
                CMIMemoryRelease(&g_ofs_data.object_tag_list[indx].object_type_tag);
                g_ofs_data.object_tag_list[indx].object_type_tag = NULL;
            }

            /* CQ 1000971 - HTTP error status response handling in core HTTP client */
            if ((TRUE == g_ofs_data.object_tag_list[indx].extra_obj_info.http_error_resp_required) &&
                (TRUE == g_ofs_data.object_tag_list[indx].ofs_cache_not_required))
            {
                OfsCacheRemoveObject(g_ofs_data.object_tag_list[indx].cache_index);
            }
        }
        g_ofs_data.object_tag_list[indx].cache_index = OFS_CACHE_INVALID_INDEX;
    }

    /* If we have a cache filename buffer, free it */
    if (g_ofs_data.object_tag_list[indx].cache_filename != NULL)
    {
        APIPseudoFree(g_ofs_data.object_tag_list[indx].cache_filename);
        g_ofs_data.object_tag_list[indx].cache_filename = NULL;
    }

    /* free any locked memory */
    if (g_ofs_data.object_tag_list[indx].add_info_tag != NULL)
    {
        CMIMemoryRelease(&g_ofs_data.object_tag_list[indx].add_info_tag);
    }

    g_ofs_data.object_tag_list[indx].source_obj_tag = 0;

    g_ofs_data.object_tag_list[indx].user_tag = 0;

    OSEnterCritical();          /* ENSURE LIST UPDATE IS SINGLE-THREADED */

    /* This action will mark the entry as free - so it may be picked up by
     FindFreeObjectTag() running in a different context */
    g_ofs_data.object_tag_list[indx].scheme = NO_SCHEME;
    g_ofs_data.object_tag_list[indx].source_obj_tag = 0;

    OSExitCritical();
}

/*******************************************************************************
 *
 *  Function Name : OpenArchiveObject
 *  Description   : Open archive object
 *
 *  Parameters      obj_name           Content name in the Archive
 *                  indx               Indx of the archive content in OFS list
 *
 *  Changes       :  1) Get the archive based on the scheme
 *                   2) Unarchive & find the archive content
 *  Returns       : Status
 *
 ******************************************************************************/
static STATUS OpenArchiveObject(UBYTE *obj_name, USHORT indx)
{
    STATUS status = NOT_OK;
    OBJ_TAG object_tag = 0;
    ULONG obj_size;
    UBYTE *source_archive_obj = NULL, *obj_ptr = NULL;
    OBJECT_LIST  *object_entry;

    object_entry = &g_ofs_data.object_tag_list[indx];

    switch(object_entry->scheme)
    {

#ifdef HTTPC_USED
       case HTTP_SCHEME:
       case HTTPS_SCHEME:
          /* If source obj tag is set */
          object_tag = object_entry->source_obj_tag;
          status = OK;
          break;
#endif /* HTTPC_USED */

       case DSMCC_SCHEME:
          /* If source obj tag is set */
          object_tag = object_entry->source_obj_tag;
          status = OK;
          break;

       case ARCHIVE_SCHEME:
          /* Get Archive object tag based on the object name */
          OfsGetArchiveObjTag(&obj_name, &object_tag);
          status = OK;
          break;

       case FILE_SCHEME:
       case USBFS_SCHEME:
           status = ERR_OFS_SCHEME_NOT_AVAILABLE;
           break;

       default:
           status = ERR_OFS_INVALID_SCHEME;
           break;
    }

    if(OK == status)
    {
       /* Open the source archive based on the scheme */
       status = OfsOpenSourceArchive(object_tag, &source_archive_obj);

       if(OK == status)
       {
            /*UnArchive and Find the object*/
            if((status = UnArchiveSourceAndFindObject(obj_name,
                                             source_archive_obj,
                                             &obj_ptr,
                                             &obj_size)) != OK)
            {
                NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                          "OpenArchiveObject", "UnArchiveSourceAndFindObject failed to find the file"));
            }
            else
            {
                /* Finally, we got it.... */
                OfsOpenSucceeded(indx, obj_ptr, obj_size);
            }
       }
    }

    if(OK != status)
    {
        /* Oopss, failed.... */
        OfsOpenFailed(indx, ERR_OFS_OBJ_NOT_FOUND);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetArchiveInformation
 *  Description   : Read info for Archive
 *
 *  Parameters      indx               indx in cache
 *                  archive_obj_info   the NSA Archive Object information
 *
 *  Changes       :  1) Get the archive based on the scheme
 *                   2) Read the archive information based on the app request
 *  Returns       : Status
 *
 ******************************************************************************/
STATUS OfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    STATUS status = NOT_OK;
    UBYTE *source_archive_obj = NULL;

    status = OfsOpenSourceArchive(ofs_archive_info_req->object_tag, &source_archive_obj);

    /* If archive object is found */
    if(OK == status)
    {
         /* Read the archive information from the source object tag. */
         status = ReadArchiveInformation(ofs_archive_info_req->object_tag,
                                        source_archive_obj,
                                        ofs_archive_info_req,
                                        archive_obj_info);
         NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                   "OfsGetArchiveInformation",
                   "ReadArchiveInformation() returned with status = %d", status));
         /* CQ 268896 - close the file after opening for reading */
         status = OfsCloseSourceArchive(ofs_archive_info_req->object_tag, source_archive_obj);
         NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                   "OfsGetArchiveInformation",
                   "OfsCloseSourceArchive() returned with status = %d", status));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OfsOpenSourceArchive
 *  Description   : Open the source Archive object
 *
 *  Parameters      obj_tag              Object tag for the source archive
 *                  source_archive_obj   Reference for the archive obj data
 *
 *  Changes       :  1) Get the archive based on the scheme
 *                   2) Read the archive information based on the app request
 *  Returns       : Status
 *
 ******************************************************************************/
static STATUS OfsOpenSourceArchive(OBJ_TAG object_tag, UBYTE **source_archive_obj)
{
    USHORT indx;
    STATUS status = NOT_OK;
    OBJECT_LIST  *object_entry;

    status = OfsObjTagToIndex(object_tag, &indx);

    /* If archive object is found */
    if(OK == status)
    {
       object_entry = &g_ofs_data.object_tag_list[indx];

       switch(object_entry->scheme)
       {

#ifdef HTTPC_USED
           case HTTP_SCHEME:
           case HTTPS_SCHEME:
               /* HTTP source archive object should be in cache. Retrieve from Cache. */
               status = OfsCacheRetrieveEntryInCache(object_entry->cache_index, source_archive_obj);
               break;
#endif /* HTTPC_USED */

           case DSMCC_SCHEME:
               /* Retrieve the reference of source archive object from FM */
              status = OfsOpenSourceArchiveFromFM(object_entry->cache_filename, (UBYTE *)"r", 0, indx, source_archive_obj);
              break;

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

       NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
             "OfsOpenSourceArchive",
             "ofs_scheme = %d cache_entry_status = %d", object_entry->scheme, status));

     }
     else
     {
         status = ERR_OFS_INVALID_OBJECT_TAG;
         NSA_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "OfsOpenSourceArchive",
              "ERROR - OfsObjTagToIndex() failed "));
     }

     return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsGetArchiveObjTag
 *  Description   : Get archive object tag
 *
 *  Parameters      obj_name             Object name with the archive locator
 *                                       eg. (""archive://0F500009/Skins.nsa/file1.png")
 *                  object_tag           Tag for the source archive
 *
 *  Changes       :  1) Get the archive based on the scheme
 *                   2) Read the archive information based on the app request
 *  Returns       : Status
 *
 ******************************************************************************/
static void OfsGetArchiveObjTag(UBYTE **obj_name, OBJ_TAG *object_tag)
{
   UBYTE *obj_url;
   UBYTE root_locator_url[OFS_NSA_MAX_ROOT_LOCATOR_URL_LENGTH] = { 0 };
   UBYTE indx = 0;

   obj_url = *obj_name;
   obj_url += ARCHIVE_SCHEME_TAG_LEN + 2; /* ("archive://") */
   /* Get the Tag in the form of a String */
   while(( *obj_url != '/' ) && ( *obj_url != '\0' ) && (indx < OFS_NSA_MAX_ROOT_LOCATOR_URL_LENGTH))
   {
      root_locator_url[indx++] = *obj_url;
      obj_url++;
   }

   obj_url++;
   *obj_name = obj_url;

   /* Convert the string to ULONG with base-16 */
   *object_tag = strtoul((const char *)root_locator_url, 0, NSA_BASE_HEX);

   NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
              "OfsGetArchiveObjTag",
              "object tag = 0x%x", *object_tag));

   /* If object tag is invalid, it should fail in OfsOpenSourceArchive. So, nothing to be returned from here */

}


/*******************************************************************************
 *
 *  Function Name : OfsGetArchiveType
 *  Description   : Get the type of Archive
 *
 *  Parameters      ofs_pl_obj           Payload of APIOfsGetObjectProperty
 *                                       which will take archive type
 *
 *  Changes       :  1) Open the source Archive
 *                   2) Read Archive Master Header
 *                   3) If Success, then fill archive type. Else, type is invalid
 *  Returns       : Status OK - if archive header is found
 *
 ******************************************************************************/
static STATUS OfsGetArchiveType(OFS_PL_OBJECT_PROPERTY *ofs_pl_obj)
{
    STATUS status = NOT_OK;
    USHORT obj_index = 0;
    UBYTE *source_archive_obj = NULL;
    OFS_ARCHIVE_INFORMATION   ofs_archive_info = { 0 };

    /* Fill the default values here */
    ofs_pl_obj->obj_property->property.ofs_archive_obj_prop.is_archive = FALSE;
    ofs_pl_obj->obj_property->property.ofs_archive_obj_prop.ofs_archive_type = OFS_ARCHIVE_TYPE_INVALID;

    status = OfsObjTagToIndex(ofs_pl_obj->object_tag, &obj_index); /*Return OK if it is a valid OFS tag*/
    if(status == OK)
    {
        /* Open the source archive object */
        if((status = (OfsOpenSourceArchive(ofs_pl_obj->object_tag, &source_archive_obj))) == OK)
        {
            /* Read the Master header in the archive */
            if( (status = (ReadArchiveMasterHeader(source_archive_obj, &ofs_archive_info))) == OK)
            {
                ofs_pl_obj->obj_property->property.ofs_archive_obj_prop.is_archive = TRUE;
                ofs_pl_obj->obj_property->property.ofs_archive_obj_prop.ofs_archive_type = OFS_ARCHIVE_TYPE_NDS_SIMPLE_ARCHIVE;
            }
            /* CQ 268896 - close the file after opening for reading */
            status = OfsCloseSourceArchive(ofs_pl_obj->object_tag, source_archive_obj);
        }
        if (ERR_OFS_INVALID_OBJECT_TAG != status)
        {
            status = OK;
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ReadArchiveMasterHeader
 *  Description   : Read Master header of Archive
 *
 *  Parameters      ofs_pl_obj           Payload of APIOfsGetObjectProperty
 *                                       which will take archive type
 *
 *  Changes       :  1) Open the source Archive
 *                   2) Read Archive Master Header
 *                   3) If Success, then fill archive type. Else, type is invalid
 *  Returns       : Status OK - if archive header is found
 *
 ******************************************************************************/
static STATUS ReadArchiveMasterHeader(UBYTE *source_archive_obj, OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    STATUS status = NOT_OK;
    ULONG  checksum, crc_value;
    UBYTE  master_header_data[NSA_MASTER_HEADER_SIZE] = {0};

    do
    {
        archive_obj_info->nsa_archive_version = (UBYTE) *source_archive_obj;
        master_header_data[0] = *source_archive_obj;
        source_archive_obj ++;

        /*Checksum for master header block*/
        checksum = RetrieveULONGFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(ULONG);

        /* append the remaining master header bytes after checksum to master header data */
        memcpy(&master_header_data[1], source_archive_obj, (NSA_MASTER_HEADER_SIZE - (sizeof(ULONG) + sizeof(UBYTE))));

        /* Checksum to be calculated for Master file header block including 1byte of version
        before checksum and remaining bytes after it excluding [Checksum (4)] */
        crc_value = 0;
        if((crc_value = (crc32(crc_value, master_header_data, (NSA_MASTER_HEADER_SIZE - sizeof(ULONG))) != checksum)))
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "ReadArchiveMasterHeader", "Master File header CRC [%08x] failed - Checksum [%08x]. Invalid/Corrupted Archive!!", crc_value, checksum));
            break;
        }

        /* Read NDS Simple Archive Signature */
        if(strncmp((const char *)source_archive_obj, NSA_SIGNATURE, NSA_SIGNATURE_LENGTH) != 0)
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "ReadArchiveMasterHeader", "NSA Signature failed. Invalid Archive!!"));
            break;
        }

        status = OK; /* Succeeded to find the Master Header */

        source_archive_obj += NSA_SIGNATURE_LENGTH;

        /* Metadata Identifier - only used in XTV. */
        archive_obj_info->metadata_identifier = RetrieveUSHORTFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(USHORT);

        /* First file header offset */
        source_archive_obj += sizeof(ULONG);

        /* Skip Data Block Alignment. This is to ensure following file data length is aligned with this. Only used in XTV */
        source_archive_obj += sizeof(USHORT);

        /* Number of Files in Archive. */
        archive_obj_info->total_num_of_files = RetrieveULONGFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(ULONG);

        archive_obj_info->flags = (UBYTE) *source_archive_obj;
        source_archive_obj += sizeof(UBYTE);

        archive_obj_info->reserved = RetrieveUSHORTFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(USHORT);
    } while(FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ReadArchiveInformation
 *  Description   :  1) Read the Master Header and copy the info
 *                   2) Based on the num_of_files requested, fill the File Header info
 *                   3) If *nsa_file_info is NULL, total num of files will be copied
 *                   4) All attributes of File header will be filled.
 *                   5) content_url will be copied for the requested content_url_length
 *                   6) if content_url is NULL, content_url_length alone will be copied
 *  Parameters    : obj_tag - Object tag
                   source_archive_obj - Reference of NSA Archive Object
                   ofs_archive_info_req - Request info from App
                   archive_obj_info - Archive Info filled based on the request
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS ReadArchiveInformation( OBJ_TAG obj_tag,
                                        UBYTE *source_archive_obj,
                                        OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req,
                                        OFS_ARCHIVE_INFORMATION *archive_obj_info)
{
    STATUS   status = NOT_OK;
    UBYTE    *file_header_start, *content_url, *file_hdr_data;
    UBYTE    locator_url[12] = {0};
    USHORT   file_name_len, content_url_len, root_locator_url_len;
    ULONG    file_header_size,
             checksum, crc_value, file_index;
    ULONG    flags, reserved, req_file_index;

    do
    {

        if((status = ReadArchiveMasterHeader(source_archive_obj, archive_obj_info)) != OK)
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "ReadArchiveMasterHeader", "Error reading Master header. Invalid Archive!!"));
            break;
        }

        status = OK; /* Succeeded to find the Master Header */

        /* First file header offset */
        source_archive_obj += NSA_MASTER_HEADER_SIZE;

        /* Form the root locator url */
        snprintf((char *)locator_url,sizeof(locator_url),"%08X", (unsigned int)obj_tag);
        strcpy((char *)archive_obj_info->root_locator_url, ARCHIVE_SCHEME_TAG);
        strcat((char *)archive_obj_info->root_locator_url, (const char *)locator_url);
        root_locator_url_len = (USHORT)strlen((const char *)archive_obj_info->root_locator_url);

        /* If the request is not for File headers, break. */
        if((NULL == archive_obj_info->nsa_file_info) ||
          (0 == ofs_archive_info_req->num_of_files) ||
          (ofs_archive_info_req->start_index >= archive_obj_info->total_num_of_files))
        {
            NSA_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "ReadArchiveInformation", "nsa_file_info is NULL OR request is invalid"));
            break;
        }

        req_file_index = 0;
        file_index = ofs_archive_info_req->start_index;

        do
        {
             /* Next file offset */
             file_header_start = source_archive_obj;

            /* file_hdr_data contains bytes which are considered for checksum which include first
                byte of file header size and remaining bytes after checksum field */
             file_header_size = RetrieveULONGFromBuffer(source_archive_obj);
             if((file_hdr_data = APIPseudoMalloc(file_header_size)) == NULL)
             {
                 NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                             "ReadArchiveInformation", "Checksum enabled. But, failed to allocate mem for CRC data!!"));
                 break;
             }
               /* copying first byte of file header size */
             memset(file_hdr_data, 0, sizeof(file_header_size));
             memcpy(file_hdr_data, source_archive_obj, sizeof(ULONG));

             source_archive_obj += sizeof(ULONG);

             checksum = RetrieveULONGFromBuffer(source_archive_obj);
             source_archive_obj += sizeof(ULONG);
            /* appending remaining bytes after checksum field to file_hdr_data to calculate checksum */
             memcpy((file_hdr_data + sizeof(ULONG)), source_archive_obj, (file_header_size - (2* sizeof(ULONG))));

             /*
              * 1) Do checksum verification here - if checksum_enabled==TRUE
              * 2) If checksum verification failed, no need to procced
              */
             crc_value = 0;
             if((crc_value = crc32(crc_value, file_hdr_data, (file_header_size - sizeof(ULONG) ))) != checksum)
             {
                  APIPseudoFree(file_hdr_data);
                  NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "ReadArchiveInformation", "Data block CRC failed. Corrupted Archive!!"));
                  status = NOT_OK; /* If CRC32 failed */
                  break;
             }
             APIPseudoFree(file_hdr_data);

             /* First file header offset */
             source_archive_obj += sizeof(ULONG);

             source_archive_obj += sizeof(ULONG); /* Skip Obj_data_size */

             flags = RetrieveULONGFromBuffer(source_archive_obj);
             source_archive_obj += sizeof(ULONG);

             reserved = RetrieveULONGFromBuffer(source_archive_obj);
             source_archive_obj += sizeof(ULONG);

             file_name_len = RetrieveUSHORTFromBuffer(source_archive_obj);
             source_archive_obj += sizeof(USHORT);

             if((file_index >= ofs_archive_info_req->start_index) &&
               (req_file_index < ofs_archive_info_req->num_of_files))
             {
                 archive_obj_info->nsa_file_info[req_file_index].index = file_index;
                 archive_obj_info->nsa_file_info[req_file_index].flags = flags;
                 archive_obj_info->nsa_file_info[req_file_index].reserved = reserved;

                 content_url = (UBYTE *) archive_obj_info->nsa_file_info[req_file_index].content_url;

                 /* "archive://FBDCAE01/file1.ext" */
                 content_url_len = root_locator_url_len + 1 /*For slash ('/') char */ + file_name_len + 1 /* for NULL char */;

                 if((content_url != NULL)
                   && (content_url_len <= archive_obj_info->nsa_file_info[req_file_index].content_url_length))
                 {
                     archive_obj_info->nsa_file_info[req_file_index].content_url_length = content_url_len;
                     strcpy((char *)content_url, (const char *)archive_obj_info->root_locator_url);
                     strcat((char *)content_url,"/");
                     strncat((char *)content_url, (const char *)source_archive_obj, file_name_len);
                     content_url[content_url_len - 1] = '\0'; /* filename doesn't include NULL char */
                 }
                 else
                 {
                   archive_obj_info->nsa_file_info[req_file_index].content_url_length = content_url_len;
                 }

                 req_file_index ++;

                 if(req_file_index == ofs_archive_info_req->num_of_files)
                 {
                    /* Request is served & completed. */
                    break;
                 }
             }

             /* Skip Meta data and Padding bytes. */

             file_index++;
             source_archive_obj = file_header_start + file_header_size; /*Check the next record*/
        }while(file_index < archive_obj_info->total_num_of_files);

    }while(FALSE);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UnArchiveSourceAndFindObject
 *  Description   : Parse & Find the requested file from the Archive
 *                  a) Find out the requested file name belongs to .nsa. If it doesn't, return.
 *                  b) Parse the archive
 *                      1) Ignore archive version
 *                      2) Read checksum for Master file header block. If verified, proceed.
 *                      3) Verify the signature for NSA Archive -> "NDS-ARCHIVE".
 *                      4) If checksum_verification enabled, verify the checksum for each data block, and then proceed
 *                      5) Match the filename for the requested file
 *                      6) Return the file_data_ptr and file_data_size - if found.
 *
 *  Parameters    :
 *                  obj_full_name       object cache name
 *                  source_archive_obj  reference to source object data
 *                  obj_data            current obj_data - if found
 *                  obj_size            Object size
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

static STATUS UnArchiveSourceAndFindObject(UBYTE *obj_full_name, UBYTE *source_archive_obj, UBYTE **obj_data, ULONG *obj_size)
{
    STATUS  status = NOT_OK;
    UBYTE   master_header_data[NSA_MASTER_HEADER_SIZE] = {0};
    USHORT  file_name_length;
    UBYTE   *source_obj_base, *file_header_start, *file_hdr_data;
    UBYTE   checksum_required_flag;
    ULONG   current_file_data_offset, file_header_size, obj_data_size,
            num_of_files, checksum, crc_value;

    do
    {
        /* No need to check the extension here. Scheme type of archive / NSA Signature / CRC check were already validated. */

        source_obj_base = source_archive_obj;
        /* Start parsing the data */

        /* Time being, skip Archive version */
        master_header_data[0] = *source_archive_obj;
        source_archive_obj ++;

        /*Checksum for master header block*/
        checksum = RetrieveULONGFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(ULONG);

        memcpy(&master_header_data[1], source_archive_obj, (NSA_MASTER_HEADER_SIZE - (sizeof(ULONG) + sizeof(UBYTE))));
        /* Checksum to be calculated for Master file header block excluding [Version (1) + Checksum (4)] */
        crc_value = 0;
        if((crc_value = crc32(crc_value, master_header_data, (NSA_MASTER_HEADER_SIZE - 4 ))) != checksum)
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "UnArchiveSourceAndFindObject", "Master File header CRC [%08x] failed - Checksum [%08x]. Invalid/Corrupted Archive!!", crc_value, checksum));
            break;
        }

        /* Read NDS Simple Archive Signature */
        if(strncmp((const char *)source_archive_obj, NSA_SIGNATURE, NSA_SIGNATURE_LENGTH) != 0)
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "UnArchiveSourceAndFindObject", "NSA Signature failed. Invalid Archive!!"));
            break;
        }

        source_archive_obj += NSA_SIGNATURE_LENGTH;

        /* Skip Metadata Identifier now. Only used in XTV. */
        source_archive_obj += sizeof(USHORT);

        /* First file header offset */
        current_file_data_offset = RetrieveULONGFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(ULONG);
        file_header_start = source_archive_obj + current_file_data_offset; /* Used for direct jump to first file header */

        /* Skip Data Block Alignment. This is to ensure following file data length is aligned with this. Only used in XTV */
        source_archive_obj += sizeof(USHORT);

        /* Number of Files in Archive. */
        num_of_files = RetrieveULONGFromBuffer(source_archive_obj);
        source_archive_obj += sizeof(ULONG);
        /* Safe check - before proceeding */
        if(0 == num_of_files)
        {
            NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "UnArchiveSourceAndFindObject", "No files in Archive... Corrupted??"));
            break;
        }

        checksum_required_flag = *source_archive_obj;
        source_archive_obj += 3; /* Jump Flag(1) & Reserved(2) */

        do
        {
            /* Next file offset */
            file_header_start = source_archive_obj;

            file_header_size = RetrieveULONGFromBuffer(source_archive_obj);
            if((file_hdr_data = APIPseudoMalloc(file_header_size)) == NULL)
            {
                NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "UnArchiveSourceAndFindObject", "Checksum enabled. But, failed to allocate mem for CRC data!!"));
                break;
            }
            memset(file_hdr_data, 0, sizeof(file_header_size));
            memcpy(file_hdr_data, source_archive_obj, sizeof(ULONG));
            source_archive_obj += sizeof(ULONG);

            checksum = RetrieveULONGFromBuffer(source_archive_obj);
            source_archive_obj += sizeof(ULONG);

            memcpy((file_hdr_data + sizeof(ULONG)), source_archive_obj, (file_header_size - (2* sizeof(ULONG))));
            /*
             * 1) Do checksum verification here - if checksum_enabled==TRUE
             * 2) If checksum verification failed, no need to procced
             */
            crc_value = 0;
            if((crc_value = crc32(crc_value, file_hdr_data, (file_header_size - sizeof(ULONG) ))) != checksum)
            {
                APIPseudoFree(file_hdr_data);
                NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "UnArchiveSourceAndFindObject", "File Data header CRC failed. Corrupted Archive!!"));
                break;
            }

            APIPseudoFree(file_hdr_data);
            current_file_data_offset = RetrieveULONGFromBuffer(source_archive_obj);
            source_archive_obj += sizeof(ULONG);

            obj_data_size = RetrieveULONGFromBuffer(source_archive_obj);

            source_archive_obj += (3 * sizeof(ULONG)); /* Jump to file name  - Obj_data_size(4) + Flags(4) + Reserved(4)*/

            file_name_length = RetrieveUSHORTFromBuffer(source_archive_obj);
            source_archive_obj += sizeof(USHORT);

            file_name_length -= 1;/*To ignore the '\0' characters*/

            /*
             * Check the requested filename is matching.
             * Note: file_name_length includes NULL as well
             */
            if((strlen((const char *)obj_full_name) == file_name_length) &&
                (strncmp((const char *)source_archive_obj, (const char *)obj_full_name, file_name_length)== 0))
            {
                /* Object found */
                NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "UnArchiveSourceAndFindObject", "Obj found"));

                if(checksum_required_flag == NSA_CHECKSUM_VERFICATION_ENABLED)
                {
                    checksum = RetrieveULONGFromBuffer(source_obj_base + current_file_data_offset);

                    crc_value = 0;

                    if((crc_value = crc32(crc_value, (source_obj_base + current_file_data_offset + sizeof(ULONG)), obj_data_size)) != checksum)
                    {
                        NSA_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                    "UnArchiveSourceAndFindObject", "File Data block CRC failed. Corrupted Archive!!"));
                        break;
                    }
                    else
                    {
                        *obj_data = source_obj_base + current_file_data_offset + sizeof(ULONG);
                        *obj_size = obj_data_size;
                    }
                }
                else
                {
                    *obj_data = source_obj_base + current_file_data_offset;
                    *obj_size = obj_data_size;
                }

                status = OK;
                break;
            }
            else
            {
                NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "UnArchiveSourceAndFindObject", "Trying next..."));
            }

            /* Skip Meta data and Padding bytes. */

            num_of_files --;
            source_archive_obj = file_header_start + file_header_size; /*Check the next record*/
        }while(num_of_files != 0);

        if(OK != status)
        {
            NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "UnArchiveSourceAndFindObject", "Object NOT found!!!"));
        }
    }while (FALSE);

    NSA_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "UnArchiveSourceAndFindObject", "returned=%d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : RetrieveULONGFromBuffer
 *  Description   : Read ULONG from the given buffer. We don't need the existing function,
 *                  as that always need bits_processed - which is not mandatory here.
 *
 *  Parameters    : UBYTE *buf
 *  Changes       :
 *  Returns       : ULONG value
 *
 ******************************************************************************/
static ULONG RetrieveULONGFromBuffer(UBYTE *buf)
{
    return (ULONG) (((ULONG)buf[0] << 24) |((ULONG)buf[1] << 16) |
            ((ULONG)buf[2] << 8) |buf[3]);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveUSHORTFromBuffer
 *  Description   : Read USHORT from the given buffer. We don't need the existing function,
 *                 as that always need bits_processed - which is not mandatory here.
 *
 *  Parameters    : UBYTE *buf
 *  Changes       :
 *  Returns       : USHORT value
 *
 ******************************************************************************/
static USHORT RetrieveUSHORTFromBuffer(UBYTE *buf)
{
    return (ULONG) (((ULONG)buf[0] << 8) |buf[1]);
}


/*******************************************************************************
 *
 *  Function Name : OfsObjectSync
 *  Description   : If the file to be sync'ed is of HDD scheme, this function
 *                  calls SAM_Flush() so that all changes are commited or
 *                  flushed to the disk.
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag           : obj tag of the file
 *  Changes       :
 *  Returns       : various STATUS like OK, ERR_OFS_OBJ_NOT_FOUND,
 *                  OFS_SCHEME_NOT_SUPPORTED
 *
 ******************************************************************************/
STATUS OfsObjectSync(OBJ_TAG object_tag)
{
    STATUS              status      = NOT_OK;
    USHORT              indx        = 0;
    OBJECT_LIST         *object_entry;

    /* validate object tag */
    status = OfsObjTagToIndex(object_tag, &indx);
    if (status == OK)
    {
        object_entry = &g_ofs_data.object_tag_list[indx];

        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsObjectSync",
            "OfsObjTagToIndex - status - 0x%X indx=%d", status,indx));

        switch (object_entry->scheme)
        {
#ifdef SAM_USED
            case HDD_SCHEME:
            {
                status = SAM_Flush(
                                g_ofs_data.object_tag_list[indx].user_tag,
                                (LONG)(g_ofs_data.object_tag_list[indx].fileID));

                status = Ofs_ConvertHDDtoOFSErr(status);
            }
            break;
#endif
            default:
                status = ERR_OFS_INVALID_SCHEME;
                OfsError(OFS_SCHEME_NOT_SUPPORTED);
            break;
        }
    }
    else
    {
        status = ERR_OFS_OBJ_NOT_FOUND;
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OfsObjectSync", "Error - Wrong Input, status - 0x%X", status));
    }

    return status;
}

/* End of File */

