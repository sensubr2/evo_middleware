/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  User WishList Module                                *
*  File Name           :  WishList.C                                          *
*  Author              :  Sunil Kumar r                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Wishlist                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.17  $$Author:  sunilkumarr $$Date:  Apr 05 2012 14:54:06  $ *
*                                                                             *
******************************************************************************/
/* standard library */
#include "string.h"
#include "stdio.h"
/* Core Includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apievent.h"
#include "apisienq.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "onsim.h"
#include "applog.h"
#include "xtvsim.h"
#include "wishlist.h"

/* Temporarily added, but will be changed later in main*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_WISHLIST_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/****************Static Functions**********************************/

static STATUS UpdateWishListToNvram(_in_ WISH_LIST_ITEM *wish_list_item, _in_ USHORT wl_len);

static STATUS RemoveWishListItemsFromNVRAM(_in_ WISH_LIST_ITEM *wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT wl_len);

static STATUS AddWishListItemsToNVRAM(_in_ WISH_LIST_ITEM *wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT wl_len);

static USHORT UpdateWishListContentIdToNVRAM(_in_ WISH_LIST_ITEM wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT start_index);

/****************External Functions ******************************/

STATUS ENGAPIWishListGetListSize(_out_ USHORT *list_size)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)] = {{0}};
    USHORT wl_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT count = 0;

    EPGE_ENTRY_DBG((" ENGAPIWishListGetListSize "));

    if (list_size == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIWishListGetListSize: NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIWishListGetListSize"));
        return ERROR;
    }

    *list_size = 0;

    status = STORAGE_GetWishList(nv_wish_list);
    EPGE_DBG(("ENGAPIWishListGetListSize: STORAGE_GetWishListSize()"
        "Returned status [%d]", status));

    if (status == OK)
    {
        for (wl_index = 0; wl_index < wl_size; wl_index++)
        {
            EPGE_DBG(("STORAGE_GetWishListSize: %d. ContentIdentifier String: [%s]",
                wl_index, nv_wish_list[wl_index].content_identifier));
            if (nv_wish_list[wl_index].content_identifier[0] != 0)
            {
                count++;
            }
        }
        *list_size = count;
    }

    EPGE_DBG((" ENGAPIWishListGetListSize: STORAGE_GetWishListSize: "
        "status [%d] list size [%d]", status, *list_size));
    EPGE_EXIT_DBG(("ENGAPIWishListGetListSize"));

    return status;
}

STATUS ENGAPIWishListGetList(_out_ WISH_LIST_ITEM *wish_list_item)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)] = {{0}};
    USHORT wl_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT wl_uri_len = EPGE_NV_MAX_LOCATOR_URI_LENGTH;
    USHORT idx = 0;

    EPGE_ENTRY_DBG(("ENGAPIWishListGetList()"));

    if (wish_list_item == NULL)
    {
        EPGE_ERROR_DBG(("ENGAPIWishListGetList: NULL Input Parameter"));
        EPGE_EXIT_DBG(("ENGAPIWishListGetList"));
        return ERROR;
    }
    /* Get the Wish List items stored in NVRAM into NVRAM_WISH_LIST structure */
    status = STORAGE_GetWishList(nv_wish_list);
    EPGE_DBG(("ENGAPIWishListGetList: STORAGE_GetWishList() status [%d]",
        status));

    if (status == OK)
    {
        for (wl_index = 0; wl_index < wl_size; wl_index++)
        {
            EPGE_DBG(("ENGAPIWishListGetList(): STORAGE_GetWishListSize:"
                " wl_list[%d].content_identifier:[%s]",
                wl_index, nv_wish_list[wl_index].content_identifier));

            if (nv_wish_list[wl_index].content_identifier[0] != 0)
            {
                memcpy(wish_list_item[idx].content_identifier,
                    nv_wish_list[wl_index].content_identifier,
                    wl_uri_len);
                idx++;
            }
        }
    }
    EPGE_DBG((" ENGAPIWishListGetList: status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIWishListGetList"));

    return status;
}

STATUS ENGAPIWishListGetLocatorTypes(_out_ LOCATOR_TYPE *loc_type_array, _in_ USHORT loc_size)
{
    STATUS status = ERROR;
    USHORT wl_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT idx = 0;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)] = {{0}};
    LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;


    EPGE_ENTRY_DBG(("ENGAPIWishListGetLocatorTypes"));

    if (loc_type_array == NULL)
    {
        EPGE_DBG(("ENGAPIWishListGetLocatorTypes: Invalid parameters passed."));
        EPGE_EXIT_DBG(("ENGAPIWishListGetLocatorTypes"));
        return status;
    }
    /* Get the Wish List contents stored in NVRAM into NVRAM_WISH_LIST structure */
    status = STORAGE_GetWishList(nv_wish_list);
    EPGE_DBG(("ENGAPIWishListGetLocatorTypes: STORAGE_GetWishList() status [%d]",
        status));

    if (status == OK)
    {
        for (wl_index = 0; wl_index < wl_size; wl_index++)
        {
            EPGE_DBG(("ENGAPIWishListGetLocatorTypes(): STORAGE_GetWishListSize:"
                " wl_list[%d].content_identifier:[%s]",
                wl_index, nv_wish_list[wl_index].content_identifier));

            if ((nv_wish_list[wl_index].content_identifier[0] != 0) &&
                (idx < loc_size))
            {
                status = APPBASE_GetLocatorTypeFromCU(nv_wish_list[wl_index].content_identifier, &loc_type);
                loc_type_array[idx] = loc_type;
                EPGE_DBG(("ENGAPIWishListGetLocatorTypes: loc_types[%d]: [%d] ",
                    idx, loc_type_array[idx]));
                idx++;
            }
        }
    }

    EPGE_DBG(("ENGAPIWishListGetLocatorTypes: status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPIWishListGetLocatorTypes"));
    return status;
}

STATUS ENGAPIWishListSetList(_in_ WISH_LIST_ITEM *wish_list_item, _in_ USHORT wl_size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIWishListSetList "));

    if (wish_list_item != NULL)
    {
        status = UpdateWishListToNvram(wish_list_item, wl_size);
        EPGE_DBG(("ENGAPIWishListSetList: UpdateWishListToNvram() status [%d]",
            status));
    }
    else
    {
        EPGE_DBG(("ENGAPIWishListSetList: wish_list_ITEM: is NULL"));
    }

    EPGE_DBG(("ENGAPIWishListSetList: Return status: %d", status));
    EPGE_EXIT_DBG(("ENGAPIWishListSetList "));

    return status;
}

STATUS ENGAPIWishListRemoveAll(void)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)]= {{0}};

    EPGE_ENTRY_DBG(("ENGAPIWishListRemoveAll "));

    status = STORAGE_PutWishList (nv_wish_list);

    EPGE_DBG(("ENGAPIWishListRemoveAll: Return status: %d", status));
    EPGE_EXIT_DBG(("ENGAPIWishListRemoveAll "));

    return status;
}

static STATUS UpdateWishListToNvram(_in_ WISH_LIST_ITEM *wish_list_item,
    _in_ USHORT wl_len)
{
    STATUS status = ERROR;
    NVRAM_WISH_LIST_ITEM nv_wish_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_WISH_LIST_SIZE)]= {{0}};

    status = STORAGE_GetWishList(nv_wish_list);
    EPGE_DBG(("ENGAPIWishListSetList: STORAGE_GetWishList() status [%d]",
        status));

    if (OK == status)
    {
        /* Here wish list item stored in NVRAM is checked against the wish list item present in the wish_list.
           If any item present in NVRAM but not in wish_list, then remove that item from NVRAM
           and If item present in both NVRAM and WishList, then reset the item in wish_list to 0 */
        status = RemoveWishListItemsFromNVRAM(wish_list_item, nv_wish_list, wl_len);
        EPGE_DBG(("UpdateWishListToNvram: RemoveWishListItemsFromNVRAM Return status: %d",status));

        /* Store the remaining items in wish_list in NVRAM, as already present
           items are set to 0 in wish_list on previous function call */
        status |= AddWishListItemsToNVRAM(wish_list_item, nv_wish_list, wl_len);
        EPGE_DBG(("UpdateWishListToNvram: AddWishListItemsToNVRAM Return status: %d",status));
    }

    return status;
}

static STATUS RemoveWishListItemsFromNVRAM(_in_ WISH_LIST_ITEM *wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT wl_len)
{
    STATUS status = OK;
    USHORT wl_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT nv_index = 0;
    BOOLEAN is_present = TRUE;

    EPGE_DBG(("RemoveWishListItemsFromNVRAM():wl_len[%d]", wl_len));

    for (nv_index = 0; nv_index < wl_size; nv_index++)
    {
        is_present = FALSE;
        if (nv_wish_list[nv_index].content_identifier[0] == 0)
        {
            /* skip this iteration since item is empty in NVRAM */
            EPGE_DBG(("RemoveWishListItemsFromNVRAM():skip this iteration"
                "since item at [%d] is empty in NVRAM", nv_index));
            continue;
        }
        EPGE_DBG(("RemoveWishListItemsFromNVRAM():NV ContentIdentifier[%d]:%s",
            nv_index,nv_wish_list[nv_index].content_identifier));

        for (wl_index = 0; wl_index < wl_len; wl_index++)
        {
            EPGE_DBG(("RemoveWishListItemsFromNVRAM():WL ContentIdentifier[%d]:%s",
                wl_index,wish_list_item[wl_index].content_identifier));

            if (wish_list_item[wl_index].content_identifier[0] == 0)
            {
                /* skip this iteration since item is empty in wish_list */
                EPGE_DBG(("RemoveWishListItemsFromNVRAM():skip this iteration"
                    "since item at [%d] is empty in WISHLIST", wl_index));
                continue;
            }

            if (strncmp((char *)nv_wish_list[nv_index].content_identifier,
                    (char *)wish_list_item[wl_index].content_identifier,
                    EPGE_NV_MAX_LOCATOR_URI_LENGTH) == 0)
            {
                EPGE_DBG(("RemoveWishListItemsFromNVRAM():WL ContentIdentifier[%d]:%s is Already"
                    "present in NVRAM",wl_index,wish_list_item[wl_index].content_identifier));
                is_present = TRUE;
                /* Set the content id of WishList item at wl_index to 0,
                  if the content id is already present in NVRAM */
                memset(wish_list_item[wl_index].content_identifier, 0, EPGE_NV_MAX_LOCATOR_URI_LENGTH);
                break;
            }
        }
        if (!is_present)
        {
            EPGE_DBG(("RemoveWishListItemsFromNVRAM():NV ContentIdentifier[%d]:%s is not in WL"
                "So Remove from NVRAM",nv_index,nv_wish_list[nv_index].content_identifier));

            /* Set the content id of NVRAM_WISH_LIST structure at nv_index to 0,
              if the content id is not present in WISH_LIST structure */
            memset(nv_wish_list[nv_index].content_identifier, 0, EPGE_NV_MAX_LOCATOR_URI_LENGTH);

            STORAGE_PutWishListItem (&nv_wish_list[nv_index], nv_index);
        }
    }

    return status;
}

static STATUS AddWishListItemsToNVRAM(_in_ WISH_LIST_ITEM *wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT wl_len)
{
    STATUS status = OK;
    USHORT wl_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT start_index = 0;
    USHORT found_at = 0;

    EPGE_DBG(("AddWishListItemsToNVRAM():wl_len[%d]", wl_len));

    for (wl_index = 0; wl_index < wl_len; wl_index++)
    {
        if (wish_list_item[wl_index].content_identifier[0] != 0)
        {
            found_at = UpdateWishListContentIdToNVRAM(
                        wish_list_item[wl_index], nv_wish_list, start_index);
            EPGE_DBG(("AddWishListItemsToNVRAM():Empty item in NVRAM foundAt[%d]",
               found_at));
            if (found_at < wl_size)
            {
                start_index = found_at;
            }
            else
            {
                EPGE_DBG(("AddWishListItemsToNVRAM: <exceeds the wish list size>"));
                status = ERROR;
                break;
            }
        }
    }
    return status;
}

static USHORT UpdateWishListContentIdToNVRAM(_in_ WISH_LIST_ITEM wish_list_item,
    _in_ NVRAM_WISH_LIST_ITEM *nv_wish_list, _in_ USHORT start_index)
{
    USHORT nv_index = 0;
    USHORT wl_size = EPGE_NV_MAX_WISH_LIST_SIZE;
    USHORT wl_uri_len = EPGE_NV_MAX_LOCATOR_URI_LENGTH;
    STATUS status = ERROR;

    EPGE_DBG(("UpdateWishListContentIdToNVRAM() start_index[%d]",
        start_index));

    for (nv_index = start_index; nv_index < wl_size; nv_index++)
    {
        if (nv_wish_list[nv_index].content_identifier[0] == 0)
        {
            EPGE_DBG(("UpdateWishListContentIdToNVRAM() <empty item found at %d>", nv_index));
            memcpy(nv_wish_list[nv_index].content_identifier,
                wish_list_item.content_identifier, wl_uri_len);
            EPGE_DBG(("UpdateWishListContentIdToNVRAM():NVRAM: content_identifier[%d]:%s",
                nv_index,nv_wish_list[nv_index].content_identifier));

            status = STORAGE_PutWishListItem (&nv_wish_list[nv_index], nv_index);
            EPGE_DBG(("UpdateWishListContentIdToNVRAM: STORAGE_PutWishListItem"
                "Return status: %d", status));
            break;
        }
    }
    return nv_index;
}

