/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L
********************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name     :  AppEngine
*  Task/Module Name :
*  File Name        :  promoinfo.c
*  Author           :  Mohan T
*  Originated       :
*
*  Description      : Module to provide promotional information, say Promo URLs.
*
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "type.h"

#ifdef FEATURE_PROMO_EX_SUPPORT

#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apiofs.h"

#include "xtv1_037.h"

#include "memcfg.h"
#include"appevent.h"
#include "appbase.h"
#include "bmail.h"
#include "promoinfo.h"
#include "promostore.h"
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_PROMOINFO_DBG(params)
#else
    #define EPGE_DBG(params)
#endif
/*******************************************************************************/
#define PROMO_PORTAL_DELIMETER  (0x8D)
#define PROMO_RECORD_DELIMETER (0x8A)

#define CTRL_BYTE_GBL_PORTAL  0x01
#define CTRL_BYTE_PROMOLIST   0x03
#define CTRL_BYTE_SRV_PROMO   0x05
#define CTRL_BYTE_DEL_ALL_EPG_PROMO_LIST   0x83
#define CTRL_BYTE_DEL_ALL_SRV_PROMO   0x85
#define CTRL_BYTE_DEL_ALL_PROMO   0xFF

/*Time range in sec to trigger poster download[1-10 mins]*/
#define MIN_TIME 1
#define MAX_TIME 600
/*Poster download retries*/
#define MAX_POSTER_DOWNLOAD_RETRY 3
/*Maximum poster size allowed to be stored*/
#define MAX_POSTER_SIZE (40*1024)

#define FFS_SCHEMA    "file:/STB_FFS/"
#define IS_DELIMITER(ch) (ch == PROMO_RECORD_DELIMETER || ch == PROMO_PORTAL_DELIMETER || \
    ch == BMAIL_EOMP)

/***************************file scope variables********************************/
static TIMEUTIL_TIMER f_download_trigger_timer = {0, NULL, NULL};
static USHORT f_poster_dl_try_count[EPGE_MAX_NUM_PROMO_EVENT] = {0};

static PromoStatusCB f_promo_status_callback;
static BOOLEAN f_promolink_store = FALSE;
static PROMO_RECORD_TAG f_promo_tags;

/*******************************************************************************/

static USHORT RetrieveURL(_in_ UBYTE *msg, _in_ USHORT msg_len, _out_ UBYTE *url);
static STATUS RetrievePromoInfoFromBmail(_in_ UBYTE *bmail, _out_ PROMO_INFO *p_info,
    _in_ PROMO_RECORD_TAG *p_tags);

static USHORT ParseServiceSpecificPromo(_in_ UBYTE *msg, _in_ USHORT msg_len,
    _out_ PROMO_INFO *p_info);
static USHORT ParseEPGPromoListInformation(_in_ UBYTE *msg, _in_ USHORT msg_len,
    _out_ PROMO_INFO *p_info);
static STATUS AddPromoServiceURL(_in_ UBYTE *serv_specific_url,_out_ USHORT *url_list_index,
    _out_ PROMO_INFO *p_info, _in_ UBYTE num_serv);
static STATUS AddPromoService(_in_ PROMO_SERVICE *promo_serv, _in_ USHORT  url_list_index,
    _in_ UBYTE *serv_specific_url, _out_ PROMO_INFO *p_info);
static STATUS RemovePromoService(_in_ PROMO_SERVICE *promo_serv,  _out_ PROMO_INFO *p_info);
static void RemovePromoServiceURL(_in_ USHORT url_list_index, _out_ PROMO_INFO *p_info);
static void RemovePromoServiceAll(_in_out_ PROMO_INFO *p_info);
static void RemoveHomeScreenPromoAll(_in_out_ PROMO_INFO *p_info);
static void NotifyPromoInfoStatus(_in_ PROMO_NOTIFY_PAYLOAD *pl);
static STATUS GetPromoListFirstFreeIndex(_in_ PROMO_INFO *p_info, _out_  UBYTE *promo_list_index);
static STATUS GetPromoListIndex(_in_ UBYTE promo_index, _in_ PROMO_LIST_TYPE type, _in_ PROMO_INFO *p_info,
    _out_  UBYTE *promo_list_index);

static STATUS DownloadPromoPosters(TIMEUTIL_TIMER *timer);
static STATUS GetPromoListIndexFromTag(_in_ OBJ_TAG object_tag, _in_ PROMO_LIST *p_list,
    _out_ UBYTE  *p_index);
static PROMO_UPDATE_EVENT_MASK GetUpdateEventFromPromoTags(_in_ PROMO_RECORD_TAG  tag);
static STATUS StartPosterDownloadTriggerTimer(_in_ USHORT duration);
static USHORT GetRandTime(ULONG min,ULONG max);


/*******************************************************************************/

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoRegisterCallbackHandler
 *  Description   : API to register the callback function to notify the updates
 *                  on promotional information.
 *  Arguments In  : PromoInfoStatusCB *fp - callback function pointer
 *  Returns       : void
 *******************************************************************************/
void ENGAPIPromoInfoRegisterCallbackHandler(PromoStatusCB callback)
{
    EPGE_DBG(("ENGAPIPromoInfoRegisterCallbackHandler"));
    f_promo_status_callback = callback;
}

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetIPortalURL
 *  Description   : API to get the interactive portal URL. This URL is associated
 *                  with iTV key.
 *  Arguments In  : UBYTE *url - pointer to get the URL
 *                : USHORT url_max_size - max size allocated by the user for URL
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetIPortalURL(_out_ UBYTE *url, _in_ USHORT url_max_size)
{
    PROMO_INFO *p_info = NULL;
    STATUS ret = ERROR;
    USHORT max_len = 0;

    if (!url)
    {
        EPGE_ERROR_DBG(("ENGAPIPromoInfoGetIPortalURL: NULL Parameter"));
        return ret;
    }
    max_len = (url_max_size <= EPGE_MAX_PROMO_URL_LEN_STORED) ?
        url_max_size : EPGE_MAX_PROMO_URL_LEN_STORED;

    p_info = PROMOSTORE_GetStoredPromoInfo();

    if (p_info != NULL)
    {
        memcpy(url, p_info->glb_url->url, max_len);
        ret = OK;
    }

    EPGE_DBG(("ENGAPIPromoInfoGetIPortalURL: URL[%s] ", url));
    EPGE_DBG(("ENGAPIPromoInfoGetIPortalURL: return [%d]", ret));
    return ret;
}

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetServicePromoURL
 *  Description   : API to get the  portal URL of a specific service if its associated
 *                  with an URL
 *  Arguments In  : UBYTE *url - pointer to get the URL
 *                : USHORT url_max_size - max size allocated by the user for URL
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetServicePromoURL(_in_ SERVICE_REF *srv_ref, _out_ UBYTE *url, _in_ USHORT url_max_size)
{
    STATUS ret = ERROR;
    USHORT idx = 0;
    USHORT url_index = 0;
    USHORT max_len = 0;
    PROMO_INFO *p_info = PROMOSTORE_GetStoredPromoInfo();

    if (!url || !srv_ref)
    {
        EPGE_ERROR_DBG(("ENGAPIPromoInfoGetServicePromoURL: NULL Parameter"));
        return ret;
    }

    if (!p_info)
    {
        EPGE_ERROR_DBG(("ENGAPIPromoInfoGetServicePromoURL: NULL PROMO INFO"));
        return ret;
    }

    max_len = (url_max_size <= EPGE_MAX_PROMO_URL_LEN_STORED) ?
        url_max_size : EPGE_MAX_PROMO_URL_LEN_STORED;

    for (idx = 0; idx < p_info->serv_promo_header->num_stored_services; ++idx)
    {
        if ((p_info->serv_promo_info[idx].checksum & INUSE_BIT) &&
            p_info->serv_promo_info[idx].ntwk_id == srv_ref->original_network_id &&
            p_info->serv_promo_info[idx].service_id == srv_ref->service_id &&
            p_info->serv_promo_info[idx].ts_id == srv_ref->transport_stream_id)
        {
            url_index = p_info->serv_promo_info[idx].url_index;
            memcpy(url, p_info->serv_promo_url[url_index].url, max_len);
            ret = OK;
            break;
        }
    }

    EPGE_DBG(("ENGAPIPromoInfoGetServicePromoURL: URL[%s] num_serv=%d ret:%d", url,
        p_info->serv_promo_header->num_stored_services, ret));
    return ret;
}

/*******************************************************************************
 *  Function Name : ENGAPIGetEPGPromoInfo
 *  Description   : API to get the  poster Path and portal url amd
 *                  other epg promo details from promolist
 *  Arguments In  : ULONG promoIndex - epg promo index
 *                : ULONG listType - promo type
 *                : EPG_PROMO_INFO *epgPromo - epg promo info to be populated
 *  Returns       : STATUS
 *******************************************************************************/
STATUS  ENGAPIGetEPGPromoInfo(_in_ ULONG promo_index, _in_ UBYTE list_type, _out_ EPG_PROMO_INFO *epg_promo)
{
    STATUS  status    = ERROR;
    PROMO_INFO  *p_info = NULL;
    UBYTE promo_list_index = 0;
    UBYTE  file_name[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};

    if (!epg_promo)
    {
        EPGE_ERROR_DBG(("ENGAPIGetEPGPromoInfo: Invalid Parameter."));
        return status;
    }

    p_info = PROMOSTORE_GetStoredPromoInfo();
    if (p_info == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIGetEPGPromoInfo: P_INFO NULL."));
        return status;
    }

    status = GetPromoListIndex(promo_index, list_type, p_info, &promo_list_index);
    if (status == OK)
    {
        epg_promo->poster_error = POSTER_IMAGE_URL_NOT_AVAILABLE;;
        if (p_info->promo_event[promo_list_index].poster_url[0] != '\0')
        {
            status = PROMOSTORE_GetStoredPosterFile(p_info->promo_event[promo_list_index].poster_url,
                promo_index, p_info->promo_event[promo_list_index].type, file_name);

            if (status == OK)
            {
                APIStrCpy(epg_promo->poster_path, (const UBYTE *)FFS_SCHEMA);
                APIStrCat(epg_promo->poster_path, file_name);
                epg_promo->poster_error = POSTER_IMAGE_AVAILABLE;
            }
            else
            {
                status = OK;
                epg_promo->poster_error = POSTER_IMAGE_NOT_DOWNLOADED;
            }
        }
        memcpy(epg_promo->portal_url, p_info->promo_event[promo_list_index].portal_url, EPGE_MAX_PROMO_URL_LEN_STORED);
        memcpy(epg_promo->poster_url, p_info->promo_event[promo_list_index].poster_url, EPGE_MAX_PROMO_URL_LEN_STORED);
    }

    epg_promo->index = promo_index;
    epg_promo->type = list_type;

    return status;
}

/*******************************************************************************
 *  Function Name : ENGAPIPromoInfoGetEPGPromolistsize
 *  Description   : API to get the EPG Promo list size
 *  Arguments In  : _in_ ULONG listType - promo list type
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ENGAPIPromoInfoGetEPGPromoListSize(_in_ UBYTE type, _out_ ULONG* size)
{
    /* Need to check type also whenever we start supporting multiple EPG Screen Promo Type
       As of now its only one: EPG_HOME_SCREEN */
    type = type;
    *size = EPGE_MAX_NUM_PROMO_EVENT;
    EPGE_DBG(("ENGAPIPromoInfoGetEPGPromoListSize: listsize [%d]",*size));

    return OK;
}
/*******************************************************************************
 *  Function Name : PROMOINFO_Init
 *  Description   : Function to initialise the promo info. Tried start the
 *                  random timer after bootup to download the posters which is
 *                  not downloded last time.
 *  Arguments In  : void
 *  Returns       : OK - on successful initialisation
 *                  ERROR - if unsuccessful
 *******************************************************************************/
STATUS PROMOINFO_Init(void)
{
    EPGE_ENTRY_DBG((" PROMOINFO_Init "));

    /*Trigger random timer after bootup to download the posters
    which is not downloaded last time */
    StartPosterDownloadTriggerTimer(GetRandTime(MIN_TIME, MAX_TIME));

    EPGE_EXIT_DBG((" PROMOINFO_Init "));
    return OK;
}
/******************************************************************************
 *  Function Name : PROMOINFO_ProcessPromoBmail
 *  Description   :  .To parse and update the promo cache.
 *  Arguments In  : UBYTE *bmail - pointer to PromoBmail text.
 *  Returns       : OK - if Bmail text processed successfully
 *                  ERROR - if failed to parse and retrieve info.
 ******************************************************************************/
STATUS PROMOINFO_ProcessPromoBmail(_in_ UBYTE *bmail)
{
    STATUS ret = ERROR;
    PROMO_INFO *p_info = NULL;
    PROMO_RECORD_TAG p_tags = 0;

    EPGE_ENTRY_DBG((" PROMOINFO_ProcessPromoBmail "));

    p_info = PROMOSTORE_GetStoredPromoInfo();

    if (!p_info)
        return ret;

    ret = RetrievePromoInfoFromBmail(bmail, p_info, &p_tags);
    if (ret == OK)
    {
        f_promolink_store = TRUE;
        /*If we have more than one bmail then tag should be updated properly */
        f_promo_tags |= p_tags;
    }
    else
    {
        /*Not sure why the parsing failed, restoring the cache is required as
        1. we might have updated the Promo cache it might be partial as we
            don't know which parsing iteration failed.
        2. The PromoLink Bmail might have undefined format of data to be handled.
        */
        PROMOSTORE_RestorePromoCache();
    }

    EPGE_DBG(("PROMOINFO_ProcessPromoBmail: returns [%d]", ret));
    EPGE_EXIT_DBG((" PROMOINFO_ProcessPromoBmail "));
    return ret;
}

/*******************************************************************************
 *  Function Name : PROMOINFO_StorePromoInfo
 *
 *  Description   :  Function to store the updated promo info cache.
 *
 *  Arguments In  : void
 *
 *  Returns       : OK - if promo info is stored successfully
 *                  ERROR - if failed to store
 *
 *******************************************************************************/
STATUS PROMOINFO_StorePromoInfo(void)
{
    STATUS ret = ERROR;
    PROMO_INFO *p_info = NULL;
    PROMO_NOTIFY_PAYLOAD pl = {0};

    EPGE_ENTRY_DBG((" PROMOINFO_StorePromoInfo "));

    if (f_promolink_store == TRUE)
    {
        p_info = PROMOSTORE_GetStoredPromoInfo();

        if (p_info != NULL)
        {
            ret = PROMOSTORE_WritePromoInfoCache(p_info, f_promo_tags);
        }

        if (ret == OK)
        {
            pl.update = GetUpdateEventFromPromoTags(f_promo_tags);
            pl.event = PROMO_NOTIFY_APP;

            APISendSelfEvent(AP_EV_MISC_PROMO_UPDATE_EVENT, &pl, sizeof(PROMO_NOTIFY_PAYLOAD));
            f_promolink_store = FALSE;
            f_promo_tags = 0;
        }
    }

    EPGE_DBG(("PROMOINFO_StorePromoInfo: return [%d]", ret));
    EPGE_EXIT_DBG((" PROMOINFO_StorePromoInfo "));
    return ret;
}

/*******************************************************************************
 *  Function Name : PROMOINFO_Handler
 *
 *  Description   : Function to handle events posted for PromoInfo module.
 *
 *  Arguments In  : _in_ ULONG event,_in_ void *payload
 *
 *  Returns       : STATUS
 *
 *******************************************************************************/
STATUS PROMOINFO_Handler(_in_ ULONG event, _in_ void *payload)
{

    PROMO_NOTIFY_PAYLOAD *pl = (PROMO_NOTIFY_PAYLOAD *) payload;

    EPGE_DBG(("PROMOINFO_Handler: pld->event[%lu] pld->update[%lu]", pl->event,
        pl->update));

    switch (pl->event)
    {
    case PROMO_NOTIFY_APP:
        NotifyPromoInfoStatus(pl);
        break;
    default:
        break;
    }

    return OK;
}

STATUS PROMOINFO_OFSHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    UBYTE *data = NULL;
    UBYTE idx = 0;
    PROMO_INFO *p_info = NULL;
    PROMO_NOTIFY_PAYLOAD pl_notify = {0};
    PL_OFS_OBJECT_ACQUIRED *pl = (PL_OFS_OBJECT_ACQUIRED *)payload;
    #if (defined _DEBUG  || defined WIN32)
    PL_OFS_OBJECT_NOT_ACQUIRED *pl_error = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;
    #endif
    EPGE_ENTRY_DBG((" PROMOINFO_OFSHandler "));
    EPGE_DBG(("PROMOINFO_OFSHandler:: event = %d  object_tag=%d ", event,pl->object_tag));

    p_info = PROMOSTORE_GetStoredPromoInfo();
    if (pl->object_tag != 0 && OK == GetPromoListIndexFromTag(pl->object_tag,
        p_info->promo_event, &idx))
    {
        switch (event)
        {
        case EV_OFS_OBJECT_ACQUIRED:
            EPGE_DBG(("PROMOINFO_OFSHandler  EV_OFS_OBJECT_ACQUIRED"));
            if (pl->object_size <= MAX_POSTER_SIZE)
            {
                data = (UBYTE *)APIMalloc(pl->object_size);
                if (data)
                {
                    memcpy((void *)data, (void *)pl->obj_ptr, pl->object_size);
                    PROMOSTORE_AddPosterFile(&p_info->promo_event[idx], p_info->promo_event[idx].type,
                        data, pl->object_size);
                    f_poster_dl_try_count[idx] = 0;
                    APIFree(data);

                    pl_notify.update = PROMO_POSTER_ACQUIRED_MASK;
                    pl_notify.event = PROMO_NOTIFY_APP;
                    pl_notify.poster_index = p_info->promo_event[idx].index;
                    pl_notify.list_type = p_info->promo_event[idx].type;

                    APISendSelfEvent(AP_EV_MISC_PROMO_UPDATE_EVENT, &pl_notify, sizeof(PROMO_NOTIFY_PAYLOAD));
                }
            }
            else
            {
                EPGE_DBG(("PROMOINFO_OFSHandler : Poster image size [%u]bytes exceeds"
                    " MAX_POSTER_SIZE ,not saving the image to FFS", pl->object_size));
                /*To avoid image download retry*/
                f_poster_dl_try_count[idx] = 3;
            }
            break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
            EPGE_DBG(("PROMOINFO_OFSHandler  EV_OFS_OBJECT_NOT_ACQUIRED Trying [%d] "
                "time for index [%d] status:%d", f_poster_dl_try_count[idx], idx, pl_error->status));
            break;
        }

        status = APIOfsObjectClose(pl->object_tag);
        /* To download remaining posters */
        StartPosterDownloadTriggerTimer(GetRandTime(MIN_TIME, MAX_TIME));
    }
    EPGE_EXIT_DBG((" PROMOINFO_OFSHandler "));
    return status;
}

/***********************Static Functions ***************************************/
static PROMO_UPDATE_EVENT_MASK GetUpdateEventFromPromoTags(_in_ PROMO_RECORD_TAG  tag)
{
    PROMO_UPDATE_EVENT_MASK update_event_mask = PROMO_NONE_MASK;

    if ((tag & P_TAG_GLB_URL) == P_TAG_GLB_URL)
    {
        update_event_mask |= PROMO_GLOBAL_RECEIVED_MASK;
    }
    if ((tag & P_TAG_EPG_PROMO_LIST_HDR) == P_TAG_EPG_PROMO_LIST_HDR)
    {
        update_event_mask |= PROMO_LIST_RECEIVED_MASK;
    }
    if ((tag & P_TAG_SERVICE_PROMO_HDR) == P_TAG_SERVICE_PROMO_HDR)
    {
        update_event_mask |= PROMO_SERVICE_RECEIVED_MASK;
    }

    return update_event_mask;
}

static STATUS RetrievePromoInfoFromBmail(_in_ UBYTE *bmail, _out_ PROMO_INFO *p_info,
    _out_ PROMO_RECORD_TAG *p_tags)
{
    STATUS ret = ERROR;
    UBYTE *msg = bmail;
    UBYTE ctrl_byte = 0;
    USHORT bmail_index = 0;
    UBYTE *url = NULL;
    USHORT len = 0;
    USHORT p_body_iteration = 0;
    PROMO_RECORD_TAG tag = P_TAG_INVALID;

    *p_tags = P_TAG_INVALID;

    while (bmail_index < BMAIL_MAX_MSG_LEN && msg[bmail_index] != BMAIL_EOH)
    {
        bmail_index++;
    }

    if (bmail_index >= BMAIL_MAX_MSG_LEN)
    {
        EPGE_DBG(("RetrievePromoInfoFromBmail: Invalid Promo BMail"));
        return ret;
    }

    /*Skip EOH byte */
    bmail_index++;

    while (bmail_index < BMAIL_MAX_MSG_LEN && msg[bmail_index] != BMAIL_EOMP)
    {
        ctrl_byte = msg[bmail_index];

        switch (ctrl_byte)
        {
        case CTRL_BYTE_GBL_PORTAL:
            tag = P_TAG_GLB_URL;
            break;

        case CTRL_BYTE_PROMOLIST:
        case CTRL_BYTE_DEL_ALL_EPG_PROMO_LIST:
            tag = P_TAG_EPG_PROMO_LIST;
            break;

        case CTRL_BYTE_SRV_PROMO:
        case CTRL_BYTE_DEL_ALL_SRV_PROMO:
            tag = P_TAG_SERVICE_PROMO;
            break;

        case CTRL_BYTE_DEL_ALL_PROMO:
            tag = P_TAG_GLB_URL | P_TAG_EPG_PROMO_LIST | P_TAG_SERVICE_PROMO;
            break;

        default:
            tag = P_TAG_INVALID;
        }

        p_body_iteration++;
        /* Skip control byte */
        bmail_index++;
        EPGE_DBG(("RetrievePromoInfoFromBmail: Number of promo record iteration [%d]"
            " tag[0x%x]", p_body_iteration, tag));

        switch (tag)
        {
        case P_TAG_GLB_URL:
            url = (UBYTE *) APIMalloc(EPGE_MAX_PROMO_URL_LEN_STORED);
            if (url != NULL)
            {
                memset(url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
                len = RetrieveURL(&msg[bmail_index], (USHORT)(BMAIL_MAX_MSG_LEN - bmail_index), url);
                bmail_index += len; /* Skip Global URL */

                memset(p_info->glb_url->url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
                memcpy(p_info->glb_url->url, url, EPGE_MAX_PROMO_URL_LEN_STORED);
                EPGE_DBG(("P_TAG_GLB_URL: URL [%s]", p_info->glb_url->url));
                    *p_tags |= P_TAG_GLB_URL;
                APIFree(url);
            }
            break;

        case P_TAG_EPG_PROMO_LIST:
            if(CTRL_BYTE_DEL_ALL_EPG_PROMO_LIST == ctrl_byte)
            {
                RemoveHomeScreenPromoAll(p_info);
            }
            else
            {
                len = ParseEPGPromoListInformation(&msg[bmail_index],
                (USHORT) (BMAIL_MAX_MSG_LEN - bmail_index), p_info);
                bmail_index += len; /* Skip Home Screen Promo */
            }
            if ((*p_tags & P_TAG_EPG_PROMO_LIST_HDR) != P_TAG_EPG_PROMO_LIST_HDR)
            {
                *p_tags |= (P_TAG_EPG_PROMO_LIST_HDR | P_TAG_EPG_PROMO_LIST);
            }
            break;

        case P_TAG_SERVICE_PROMO:
            if (CTRL_BYTE_DEL_ALL_SRV_PROMO == ctrl_byte)
            {
                RemovePromoServiceAll(p_info);
            }
            else
            {
                len = ParseServiceSpecificPromo(&msg[bmail_index],
                    (USHORT)(BMAIL_MAX_MSG_LEN - bmail_index), p_info);
                bmail_index += len; /* Skip Service Promo */

            }
            if ((*p_tags & P_TAG_SERVICE_PROMO_HDR) != P_TAG_SERVICE_PROMO_HDR)
            {
                *p_tags |= (P_TAG_SERVICE_PROMO_HDR | P_TAG_SERVICE_PROMO | P_TAG_SERVICE_PROMO_URL);
            }
            break;

        case P_TAG_GLB_URL | P_TAG_EPG_PROMO_LIST | P_TAG_SERVICE_PROMO:
            {
                /*Removing all service specific info*/
                RemovePromoServiceAll(p_info);
                /*Removing all home screen promo info*/
                RemoveHomeScreenPromoAll(p_info);
                /*Clearing the global url*/
                memset(p_info->glb_url->url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
                *p_tags |= (P_TAG_GLB_URL | P_TAG_SERVICE_PROMO_HDR | P_TAG_SERVICE_PROMO |
                    P_TAG_SERVICE_PROMO_URL | P_TAG_EPG_PROMO_LIST_HDR | P_TAG_EPG_PROMO_LIST);
            }
            break;
        default:
            EPGE_DBG(("RetrievePromoInfoFromBmail:Undefined Promo Type."));
            break;
        }
        if ((*p_tags & P_TAG_FILE_HDR) != P_TAG_FILE_HDR)
        {
            *p_tags |= P_TAG_FILE_HDR;
        }

        /* we have already parsed till this PROMO_RECORD_DELIMETER, adding
           below condition for failsafe incase PROMO_RECORD_DELIMETER is not
           found in this Bmail or unhandled type of promo info. */
        while ((bmail_index < BMAIL_MAX_MSG_LEN) &&
                (msg[bmail_index] != PROMO_RECORD_DELIMETER))
        {
            bmail_index++;
        }

        /* An iteration of Promo Bmail Body is parsed and we are supposed to
           point at PROMO_RECORD_DELIMETER byte, increment the index here to
           fetch next byte. */
        if (msg[bmail_index] == PROMO_RECORD_DELIMETER)
        {
            bmail_index++;
            ret = OK;
        }
        else
        {
            break;
        }
    }

    if ((*p_tags & P_TAG_EPG_PROMO_LIST) == P_TAG_EPG_PROMO_LIST)
    {
        /*Poster D/L will happen using random time function*/
        StartPosterDownloadTriggerTimer(GetRandTime(MIN_TIME, MAX_TIME));
    }

    EPGE_DBG(("RetrievePromoInfoFromBmail: returns [%d]", ret));
    return ret;
}

static STATUS DownloadPromoPosters(TIMEUTIL_TIMER *timer)
{
    STATUS status = OK;
    USHORT idx = 0;
    UBYTE file_name[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};
    PROMO_INFO *p_info = NULL;
    PROMO_LIST *p_event = NULL;

    p_info = PROMOSTORE_GetStoredPromoInfo();

    if (p_info == NULL)
        return OK;

    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        p_event = &p_info->promo_event[idx];

        if (((p_info->promo_event[idx].checksum & INUSE_BIT) == INUSE_BIT) &&
            (p_info->promo_event[idx].poster_url[0] != '\0') &&
            (PROMOSTORE_GetStoredPosterFile(p_event->poster_url, p_event->index,
                p_event->type, file_name) != OK))
        {
            EPGE_DBG(("DownloadPromoPosters Retry Count:%d", f_poster_dl_try_count[idx]));
            if (f_poster_dl_try_count[idx] < MAX_POSTER_DOWNLOAD_RETRY)
            {
                status = APIOfsObjectOpen(p_event->poster_url, (UBYTE *)"r",
                    0, &p_event->file_tag);
                /*incrementing the d/l trial count */
                f_poster_dl_try_count[idx] += 1;
                EPGE_DBG(("DownloadPromoPosters : APIOfsObjectOpen status = %d tag = %d  URL=[%s]",status,
                    p_info->promo_event[idx].file_tag, p_info->promo_event[idx].poster_url));
                /* the next poster download will start after downloding the present one*/
                break;

            }
            else
            {
                EPGE_DBG(("DownloadPromoPosters : Retries over for index[%d]", idx));
            }

        }
    }

    return OK;
}

static STATUS GetPromoListIndexFromTag(_in_ OBJ_TAG object_tag, _in_ PROMO_LIST *p_list,
    _out_ UBYTE *p_index)
{
    UBYTE list_index = 0;
    STATUS status = ERROR;

    for (list_index = 0; list_index < EPGE_MAX_NUM_PROMO_EVENT; list_index++)
    {
        if (p_list[list_index].file_tag == object_tag)
        {
            *p_index = list_index;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetPromoListIndexFromTag:: status = %d *p_index=%d", status , *p_index));
    return status;
}

static USHORT ParseEPGPromoListInformation(_in_ UBYTE *msg, _in_ USHORT msg_len,
    _out_ PROMO_INFO *p_info)
{
    STATUS status = OK;
    STATUS promo_exist = ERROR;
    USHORT bmail_index = 0;
    UBYTE promo_index = 0;
    UBYTE portal_URL[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};
    UBYTE poster_URL[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};
    UBYTE promo_list_index = 0;
    PROMO_LIST *promo_event = NULL;
    USHORT url_len = 0;

    EPGE_ENTRY_DBG(("ParseEPGPromoListInformation"));

    if (msg[bmail_index] != PROMO_PORTAL_DELIMETER)
    {
        promo_index = msg[bmail_index++];

        url_len = RetrieveURL(&msg[bmail_index], (USHORT)(msg_len - bmail_index), portal_URL);
        EPGE_DBG(("ParseEPGPromoListInformation:: Portel URL [%d]: [%s]", promo_index, portal_URL));
        bmail_index += url_len;
        if (msg[bmail_index] == PROMO_PORTAL_DELIMETER)
        {
            bmail_index++;
        }
        else
        {
            while (bmail_index < msg_len && msg[bmail_index] != PROMO_PORTAL_DELIMETER && msg[bmail_index] != PROMO_RECORD_DELIMETER)
            {
                bmail_index++;
            }

            if ( bmail_index < msg_len && msg[bmail_index] == PROMO_PORTAL_DELIMETER)
            {
                bmail_index++;  /* Skip portal Delimeter */
            }
            else if (bmail_index < msg_len && msg[bmail_index] == PROMO_RECORD_DELIMETER)
            {
                /*aviod skipping record delimitter*/
            }
            else
            {
                bmail_index = 0;
                status = ERROR;
            }

        }
    }
    else
    {
        status = ERROR;
    }

    if (OK == status)
    {
        url_len = RetrieveURL(&msg[bmail_index], (USHORT)(msg_len - bmail_index), poster_URL);
        EPGE_DBG(("ParseEPGPromoListInformation:: Poster URL [%d]: [%s]", promo_index, poster_URL));
        bmail_index += url_len;
        if (msg[bmail_index] != PROMO_RECORD_DELIMETER)
        {
             /*if URL length > EPGE_MAX_PROMO_URL_LEN_STORED we need to skip the URL bytes
               after EPGE_MAX_PROMO_URL_LEN_STORED since URL needs to truncated to
               EPGE_MAX_PROMO_URL_LEN_STORED*/
            while (bmail_index < msg_len && msg[bmail_index] != PROMO_RECORD_DELIMETER)
            {
                bmail_index++;
            }

            if ( bmail_index < msg_len && msg[bmail_index] == PROMO_RECORD_DELIMETER)
            {
               /*Skipping of record delimiter is doing in outer function RetrievePromoInfoFromBmail()
                 So this skipping can be avoided*/
                /*bmail_index++;*/  /* Skip Record Delimeter */
            }
            else
            {
                 bmail_index = 0;
                 status = ERROR;
            }
        }
    }

    /* Hard coding PROMO_LIST_TYPE_HOME_SCREEN, since supporting only one type of EPG Promo */
    promo_exist = GetPromoListIndex(promo_index, PROMO_LIST_TYPE_HOME_SCREEN, p_info, &promo_list_index);

    if (OK == status && portal_URL[0] != '\0')
    {
        status = GetPromoListIndex(promo_index, PROMO_LIST_TYPE_HOME_SCREEN, p_info, &promo_list_index);

        /* EPG Promo for $promo_index is already available */
        if (promo_exist == OK)
        {
            promo_event = &p_info->promo_event[promo_list_index];
            if (promo_event->poster_url[0] != '\0')
            {
                  PROMOSTORE_RemovePosterFile(promo_event->poster_url, promo_event->index,promo_event->type);
            }
        }
        else
        {
            status = GetPromoListFirstFreeIndex(p_info, &promo_list_index);
            p_info->event_header->num_stored_events++;
        }

        if (status == OK)
        {
            promo_event = &p_info->promo_event[promo_list_index];

            promo_event->checksum = INUSE_BIT;
            promo_event->index = promo_index;
            promo_event->type = PROMO_LIST_TYPE_HOME_SCREEN;
            promo_event->file_tag = 0;
            memset(promo_event->portal_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
            memcpy(promo_event->portal_url, portal_URL, EPGE_MAX_PROMO_URL_LEN_STORED);
            memset(promo_event->poster_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
            memcpy(promo_event->poster_url, poster_URL, EPGE_MAX_PROMO_URL_LEN_STORED);

        }
        else
        {
            EPGE_ERROR_DBG(("ParseEPGPromoListInformation::Promo List full"));
        }
    }
    /* Remove the EPG Promo if already exist */
    else if (promo_exist == OK && portal_URL[0] == '\0')
    {
        promo_event = &p_info->promo_event[promo_list_index];
        if (promo_event->poster_url[0] != '\0')
        {
            PROMOSTORE_RemovePosterFile(promo_event->poster_url, promo_event->index,
                promo_event->type);
        }

        promo_event->checksum = 0;
        promo_event->index = 0;
        promo_event->type = 0;
        promo_event->file_tag = 0;
        memset(promo_event->portal_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
        memset(promo_event->poster_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);

        p_info->event_header->num_stored_events--;
    }
    else if (promo_exist == OK)/*if PROMO_PORTAL_DELIMETER is not present,then portal url should get updated*/
    {
        status = GetPromoListIndex(promo_index, PROMO_LIST_TYPE_HOME_SCREEN, p_info, &promo_list_index);
        promo_event = &p_info->promo_event[promo_list_index];
        if (promo_event->poster_url[0] != '\0')
        {
            PROMOSTORE_RemovePosterFile(promo_event->poster_url, promo_event->index,
                promo_event->type);
        }
        if (status == OK)
        {
            promo_event->checksum = INUSE_BIT;
            promo_event->index = promo_index;
            promo_event->type = PROMO_LIST_TYPE_HOME_SCREEN;
            promo_event->file_tag = 0;
            memset(promo_event->portal_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
            memcpy(promo_event->portal_url, portal_URL, EPGE_MAX_PROMO_URL_LEN_STORED);
            memset(promo_event->poster_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
            memcpy(promo_event->poster_url, poster_URL, EPGE_MAX_PROMO_URL_LEN_STORED);

        }
        else
        {
            EPGE_ERROR_DBG(("ParseEPGPromoListInformation::Promo List full"));
        }
    }

    f_poster_dl_try_count[promo_list_index] = 0;

    EPGE_EXIT_DBG(("ParseEPGPromoListInformation"));
    return bmail_index;
}

static STATUS GetPromoListFirstFreeIndex(_in_ PROMO_INFO *p_info, _out_  UBYTE *promo_list_index)
{
    STATUS status = ERROR;
    UBYTE idx = 0;

    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        if ((p_info->promo_event[idx].checksum & INUSE_BIT) != INUSE_BIT)
            break;
    }

    if (idx < EPGE_MAX_NUM_PROMO_EVENT)
    {
        *promo_list_index = idx;
        status = OK;
    }
    EPGE_DBG(("GetPromoListFirstFreeIndex : promo_list_index = [%d]  status = [%d]",
            *promo_list_index, status));
    return status;
}

static STATUS GetPromoListIndex(_in_ UBYTE promo_index, _in_ PROMO_LIST_TYPE type,
 _in_ PROMO_INFO *p_info, _out_  UBYTE *promo_list_index)
{
    STATUS status = ERROR;
    UBYTE idx = 0;

    if ((promo_index == 0) || (promo_index >  EPGE_MAX_NUM_PROMO_EVENT))
    {
        status = ERROR;
        return status;
    }
    /*Looping through the promo_event to find out the exact array index
      for given promo_index*/
    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        if ((p_info->promo_event[idx].checksum & INUSE_BIT) == INUSE_BIT)
        {
            if (p_info->promo_event[idx].index == promo_index &&
                p_info->promo_event[idx].type == type)
            {
                break;
            }
        }
    }

    if (idx < EPGE_MAX_NUM_PROMO_EVENT)
    {
        *promo_list_index = idx;
        status = OK;
    }
    else
    {
        /*if promo_index not found means promo_event @ that index is empty*/
        status = GetPromoListFirstFreeIndex(p_info, promo_list_index);
    }
    EPGE_DBG(("GetPromoListIndex : promo_list_index = [%d]  status = [%d]",
            *promo_list_index, status));
    return status;
}

static USHORT ParseServiceSpecificPromo(_in_ UBYTE *msg, _in_ USHORT msg_len,
    _out_ PROMO_INFO *p_info)
{
    STATUS status = ERROR;
    USHORT bmail_index = 0;
    UBYTE  num_services = 0;
    SHORT loop_index = 0;
    BOOLEAN add_promo = FALSE;
    USHORT url_index = 0;
    PROMO_SERVICE  promo_serv = {0};
    USHORT url_list_index = 0;
    UBYTE url[EPGE_MAX_PROMO_URL_LEN_STORED] = {0};
    USHORT url_len = 0;

    EPGE_ENTRY_DBG(("ParseServiceSpecificPromo"));

    if (msg[bmail_index] == PROMO_RECORD_DELIMETER)
        return ++bmail_index;   /* Skip Delimeter and return record length */

    num_services = msg[bmail_index++];

    if (num_services == 0)
    {
        while (bmail_index < msg_len && msg[bmail_index] != PROMO_RECORD_DELIMETER)
        {
            bmail_index++;
        }

        if (bmail_index < msg_len && msg[bmail_index] == PROMO_RECORD_DELIMETER )
            bmail_index++;  /* Skip Record Delimeter */
        return bmail_index;
    }

    url_index = bmail_index + (num_services * sizeof(PROMO_SERVICE));
    url_len = RetrieveURL(&msg[url_index], (USHORT)(msg_len - url_index), url);
    url_index += url_len;
    if (msg[url_index] != PROMO_RECORD_DELIMETER)
    {
        /*if URL length > EPGE_MAX_PROMO_URL_LEN_STORED we need to skip the URL bytes
          after EPGE_MAX_PROMO_URL_LEN_STORED since URL needs to truncated to
          EPGE_MAX_PROMO_URL_LEN_STORED*/
        while (url_index < msg_len && msg[url_index] != PROMO_RECORD_DELIMETER)
        {
            url_index++;
        }

        if (url_index < msg_len && msg[url_index] == PROMO_RECORD_DELIMETER)
        {
             /*Skipping of record delimiter is doing in outer function RetrievePromoInfoFromBmail()
               So this skipping can be avoided*/
            /*url_index++;*/  /* Skip Record Delimeter */
        }
    }
    if (url_len)
    {
        add_promo = TRUE;
        status = AddPromoServiceURL(url, &url_list_index, p_info, num_services);
        if (status == ERROR)
        {
            url_list_index = ERROR;
        }
    }
    else
    {
        add_promo = FALSE;
    }

    loop_index = num_services;

    while (loop_index > 0)
    {
        promo_serv.nw_id = (USHORT)(msg[bmail_index] << 8) | msg[bmail_index + 1];
        bmail_index += sizeof(USHORT);
        promo_serv.ts_id = (USHORT)(msg[bmail_index] << 8) | msg[bmail_index + 1];
        bmail_index += sizeof(USHORT);
        promo_serv.srv_id = (USHORT)(msg[bmail_index] << 8) | msg[bmail_index + 1];
        bmail_index += sizeof(USHORT);

        if (add_promo == TRUE)
            AddPromoService(&promo_serv, url_list_index, url, p_info);
        else
            RemovePromoService(&promo_serv, p_info);
        loop_index--;
    }

    EPGE_DBG(("ParseServiceSpecificPromo : bmail_index = [%d]",
        bmail_index));
    return url_index;
}

static STATUS RemovePromoService(_in_ PROMO_SERVICE *promo_serv,  _out_ PROMO_INFO *p_info)
{
    STATUS status = ERROR;
    USHORT list_index = 0;
    USHORT url_index = 0;
    USHORT num_services = p_info->serv_promo_header->num_stored_services;
    BOOLEAN found = FALSE;

    for (list_index = 0; list_index < num_services; list_index++)
    {
        if (p_info->serv_promo_info[list_index].ntwk_id == promo_serv->nw_id &&
            p_info->serv_promo_info[list_index].service_id  == promo_serv->srv_id &&
            p_info->serv_promo_info[list_index].ts_id == promo_serv->ts_id &&
            ((p_info->serv_promo_info[list_index].checksum & INUSE_BIT) == INUSE_BIT))
        {
            found = TRUE;
            break;
        }
    }

    /* Copy the last service promo to the current one which needs to be removed
     * Remove the url from url list if usage count reaches 0 */
    if (TRUE == found)
    {
        url_index = p_info->serv_promo_info[list_index].url_index;

        if (p_info->serv_promo_url[url_index].usage_services == 1)
            RemovePromoServiceURL(url_index, p_info);
        else
            (p_info->serv_promo_url[url_index].usage_services)--;

        if (list_index != (num_services-1))
        {
            memmove(&p_info->serv_promo_info[list_index], &p_info->serv_promo_info[num_services-1],
                sizeof(SERVICE_PROMO));
        }
        (p_info->serv_promo_header->num_stored_services)--;
        memset(&p_info->serv_promo_info[num_services-1], 0, sizeof(SERVICE_PROMO));
    }
    else
    {
        EPGE_DBG(("RemovePromoService:: Service Promo not found "));
    }

    return status;
}

static void RemovePromoServiceURL(_in_ USHORT url_list_index, _out_ PROMO_INFO *p_info)
{
    p_info->serv_promo_url[url_list_index].checksum = 0;
    p_info->serv_promo_url[url_list_index].usage_services = 0;
    memset(p_info->serv_promo_url[url_list_index].url, 0,EPGE_MAX_PROMO_URL_LEN_STORED);
    --p_info->serv_promo_header->num_stored_urls;
}

static void RemovePromoServiceAll(_in_out_ PROMO_INFO *p_info)
{
    USHORT idx = 0;
    p_info->serv_promo_header->num_stored_services = 0;
    p_info->serv_promo_header->num_stored_urls = 0;

    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_SERVICE; idx++)
    {
        p_info->serv_promo_url[idx].checksum = 0;
        p_info->serv_promo_url[idx].usage_services = 0;
        memset(p_info->serv_promo_url[idx].url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
    }
    memset(p_info->serv_promo_info, 0, sizeof(SERVICE_PROMO) * EPGE_MAX_NUM_PROMO_SERVICE);
    EPGE_DBG(("RemovePromoServiceAll: Success"));
}

static void RemoveHomeScreenPromoAll(_in_out_ PROMO_INFO *p_info)
{
    USHORT idx = 0;

    for (idx = 0; idx < EPGE_MAX_NUM_PROMO_EVENT; idx++)
    {
        /*Removing each poster files from flash*/
        PROMOSTORE_RemovePosterFile(p_info->promo_event[idx].poster_url,
            p_info->promo_event[idx].index, p_info->promo_event[idx].type);
        p_info->promo_event[idx].checksum = 0;
        p_info->promo_event[idx].file_tag = 0;
        p_info->promo_event[idx].index = 0;
        p_info->promo_event[idx].type = 0;

        memset(p_info->promo_event[idx].portal_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
        memset(p_info->promo_event[idx].poster_url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
    }
    p_info->event_header->num_stored_events = 0;

    EPGE_DBG(("RemoveHomeScreenPromoAll: Success."));
}

static STATUS AddPromoServiceURL(_in_ UBYTE *serv_specific_url,_out_ USHORT *url_list_index,
    _out_ PROMO_INFO *p_info, _in_ UBYTE num_serv)
{
    STATUS status = OK;
    USHORT list_index = 0;
    USHORT free_slot = 0;
    USHORT urls_found = 0;
    USHORT num_urls = p_info->serv_promo_header->num_stored_urls;
    BOOLEAN is_same = FALSE;
    /*Traversing through the url array to find the given url*/
    for (list_index = 0; (urls_found < num_urls) && (list_index < EPGE_MAX_NUM_PROMO_SERV_URLS); list_index++)
    {
        if ((p_info->serv_promo_url[list_index].checksum & INUSE_BIT) == INUSE_BIT)
        {
            urls_found++;
            APIStrCmp(p_info->serv_promo_url[list_index].url,serv_specific_url, &is_same);
            if (TRUE == is_same)
            {
                 break;
            }
        }
    }

    if (is_same)/*if url found ,copy the url index to free_slot */
    {
        free_slot = list_index;
    }
    else
    {   /*if url not found get the free slot in the array*/
        for (list_index = 0; list_index < EPGE_MAX_NUM_PROMO_SERV_URLS; list_index++)
        {
            if ((p_info->serv_promo_url[list_index].checksum & INUSE_BIT) == 0)
            {
                free_slot = list_index;
                break;
            }
        }
        /*Add the new url to the free slot*/
        EPGE_DBG((" AddPromoServiceURL :: list_index = %d ", list_index));
        if (list_index < EPGE_MAX_NUM_PROMO_SERV_URLS)
        {
            memset(p_info->serv_promo_url[free_slot].url, 0, EPGE_MAX_PROMO_URL_LEN_STORED);
            memcpy(p_info->serv_promo_url[free_slot].url, serv_specific_url, EPGE_MAX_PROMO_URL_LEN_STORED);
            p_info->serv_promo_url[free_slot].checksum |= INUSE_BIT;
            p_info->serv_promo_header->num_stored_urls++;
        }
        else
        {
            status = ERROR;
        }
    }

    if (OK == status)
    {
        *url_list_index = free_slot;
    }

    return status;
}

static STATUS AddPromoService(_in_ PROMO_SERVICE *promo_serv, _in_ USHORT  url_list_index,
    _in_ UBYTE *serv_specific_url,_out_ PROMO_INFO *p_info)
{
    STATUS status = ERROR;
    BOOLEAN found = FALSE;
    USHORT list_index = 0;
    USHORT free_slot = 0;
    USHORT num_services = p_info->serv_promo_header->num_stored_services;
    USHORT url_index = 0;

    EPGE_DBG(("AddPromoService:: num_services=%d  max_promo_services = %d",
        num_services,EPGE_MAX_NUM_PROMO_SERVICE));
    /*Traversing through the  service array to find the given service*/
    for (list_index = 0; list_index < num_services; list_index++)
    {
        if (((p_info->serv_promo_info[list_index].checksum & INUSE_BIT) == INUSE_BIT) &&
            p_info->serv_promo_info[list_index].ntwk_id == promo_serv->nw_id &&
            p_info->serv_promo_info[list_index].service_id  == promo_serv->srv_id &&
            p_info->serv_promo_info[list_index].ts_id == promo_serv->ts_id)
        {
            found = TRUE;
            break;
        }
    }
    free_slot = list_index;
    if (free_slot < EPGE_MAX_NUM_PROMO_SERVICE)
    {
        /*geting the url index for the service*/
        url_index = p_info->serv_promo_info[free_slot].url_index;

        EPGE_DBG(("AddPromoService:: free_slot=%d   found = %d",free_slot,found));
        if  (found == FALSE)/*if service not found add the service details*/
        {
            p_info->serv_promo_info[free_slot].ntwk_id = promo_serv->nw_id;
            p_info->serv_promo_info[free_slot].service_id = promo_serv->srv_id;
            p_info->serv_promo_info[free_slot].ts_id = promo_serv->ts_id;
            p_info->serv_promo_info[free_slot].checksum |= INUSE_BIT;
            (p_info->serv_promo_header->num_stored_services)++;
            p_info->serv_promo_url[url_list_index].usage_services++;

            EPGE_DBG(("AddPromoService:: nw_id=%d   srv_id = %d ts_id = %d", promo_serv->nw_id,
                promo_serv->srv_id, promo_serv->ts_id));
            p_info->serv_promo_info[free_slot].url_index = url_list_index;
            status = OK;
        }
        else if (url_list_index == ERROR)/*URL not added to URL array*/
        {
            /*Add the new url to the free slot*/
            EPGE_DBG((" Adding new url to list_index = %d ", list_index));
            if (url_index < EPGE_MAX_NUM_PROMO_SERV_URLS)
            {
                RemovePromoServiceURL(url_index,p_info);
                status = AddPromoServiceURL(serv_specific_url, &url_list_index, p_info, 0);
                p_info->serv_promo_url[url_list_index].usage_services++;
                p_info->serv_promo_info[free_slot].url_index = url_list_index;
            }
            else
            {
                status = ERROR;
            }
        }
        else if (url_index != url_list_index)/*Service existing , update the url details of service*/
        {
            p_info->serv_promo_url[url_list_index].usage_services++;

            if (p_info->serv_promo_url[url_index].usage_services > 1)
            {
                p_info->serv_promo_url[url_index].usage_services--;
            }
            else if (p_info->serv_promo_url[url_index].usage_services == 1)
            {
                RemovePromoServiceURL(url_index, p_info);
            }
            p_info->serv_promo_info[free_slot].url_index = url_list_index;
            status = OK;
        }

    }
    else
    {
        if (url_list_index == ERROR)/*URL not added to URL array*/
        {
             EPGE_DBG((" URL and Service List Full "));
             status = ERROR;
        }
        else
        {
             /* Service list is full but URL has been added */
             if (!p_info->serv_promo_url[url_list_index].usage_services)
             {
                 RemovePromoServiceURL(url_list_index, p_info);
                 status = OK;
             }
        }

        EPGE_DBG(("AddPromoService:: Promo Service list full "));
    }

    return status;
}

static USHORT RetrieveURL(_in_ UBYTE *msg, _in_ USHORT msg_len, _out_ UBYTE *url)
{
    USHORT max_len = 0;
    USHORT url_len = 0;

    max_len = (msg_len <= EPGE_MAX_PROMO_URL_LEN_STORED) ?
        msg_len : EPGE_MAX_PROMO_URL_LEN_STORED;

    while (url_len < max_len && !IS_DELIMITER(msg[url_len]))
    {
        url[url_len] = msg[url_len];
        url_len++;
    }

    EPGE_DBG(("RetrieveURL: length[%d]", url_len));

    return url_len;
}

static void NotifyPromoInfoStatus(_in_ PROMO_NOTIFY_PAYLOAD *pl)
{
    if (f_promo_status_callback)
    {
        EPGE_DBG(("NotifyPromoInfoStatus: update[%d]", pl->update));
        f_promo_status_callback(pl->update, pl->poster_index, pl->list_type);
    }
}

static STATUS StartPosterDownloadTriggerTimer(_in_ USHORT duration)
{
    STATUS status = ERROR;

    EPGE_DBG(("StartPosterDownloadTriggerTimer: time_duration: %u", duration));
    /*Clear the timer before starting each download*/
    TIMEUTIL_ClearTimer(&f_download_trigger_timer);
    f_download_trigger_timer.delay = duration;
    f_download_trigger_timer.timer_proc = DownloadPromoPosters;
    f_download_trigger_timer.userdata = NULL;
    status = TIMEUTIL_SetTimer(&f_download_trigger_timer);

    EPGE_DBG(("StartPosterDownloadTriggerTimer: Return status: %u", status));
    return status;
}

static USHORT GetRandTime(ULONG min,ULONG max)
{
    USHORT randtime = 0;

    srand(time(NULL));
    randtime = (rand()%(max-min)+min);
    EPGE_DBG(("Poster Download will start in %u secs", randtime));

    return randtime;
}
#endif /*FEATURE_PROMO_EX_SUPPORT*/

