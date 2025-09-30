/*****************************************************************************
 *  Copyright (c) 2013  : Cisco
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Metadata Aggregator
 *  Task/Module Name    :  UMS DM HN Plugin
 *  File Name           :  ums_dm_hn_items.c
 *  Author              :  Madhusudhan N
 *
 *  Description: This file has the implementation of the Item types registered for HN container
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "apitype.h"
#include "api_upnp.h"

#include "system_common.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_common.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"

#include "ma_db_api.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_hn.h"
#include "ums_dm_root_cont.h"
#include "ums_dm_hn_cont_cbs.h"
#include "ums_dm_hn_items.h"
#include "ums_dm_hn_items_cb.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

static STATUS Ums_Dm_Hn_Reg_Audio_Item_type(const UMS_String item_prefix,
                                            uint32_t *item_type);

static STATUS Ums_Dm_Hn_Reg_Video_Item_type(const UMS_String item_prefix,
                                            uint32_t *item_type);

static bool Ums_Dm_Is_Req_Item_prop(UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id);

static UMS_DM_HN_ITEM_TYPE_MAP f_item_type_reg_handlers[] =
{
    { MA_DB_CDS_AUDIO_ITEM,  (const UMS_String)UMS_DM_HN_AUDIO_ITEM_PREFIX,
      Ums_Dm_Hn_Reg_Audio_Item_type , UMS_CDS_INVALID_ITEM_TYPE},

    { MA_DB_CDS_VIDEO_ITEM,  (const UMS_String) UMS_DM_HN_VIDEO_ITEM_PREFIX,
      Ums_Dm_Hn_Reg_Video_Item_type, UMS_CDS_INVALID_ITEM_TYPE},
};

static UMS_DM_HN_ITEM_PROP_TABLE_ENTRY f_audio_item_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        MA_DB_PROPERTY_TITLE,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        MA_DB_PROPERTY_CLASS,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res */
        PROP_INDEX_RES,
        MA_DB_PROPERTY_RES,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res@duration */
        PROP_INDEX_RES_DURATION,
        MA_DB_PROPERTY_RES_DURATION,
        Ums_Dm_Hn_Item_ReadDurationCB
    },
    {
        /* res@protocolInfo */
        PROP_INDEX_RES_PROTOCOL_INFO,
        MA_DB_PROPERTY_RES_PROTOCOL_INFO,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res@bitrate */
        PROP_INDEX_RES_BITRATE,
        MA_DB_PROPERTY_RES_BITRATE,
        Ums_Dm_Hn_Item_ReadLongCB
    },
    {
        /* upnp:albumArtURI */
        PROP_INDEX_ALBUM_ART_URI,
        MA_DB_PROPERTY_ALBUM_ART_URI,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:genre */
        PROP_INDEX_UPNP_GENRE,
        MA_DB_PROPERTY_UPNP_GENRE,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* dc:description */
        PROP_INDEX_DESCRIPTION,
        MA_DB_PROPERTY_DESCRIPTION,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:longDescription */
        PROP_INDEX_LONG_DESCRIPTION,
        MA_DB_PROPERTY_LONG_DESCRIPTION,
        Ums_Dm_Hn_Item_ReadStringCB
    }
};

static UMS_DM_HN_ITEM_PROP_TABLE_ENTRY f_video_item_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        MA_DB_PROPERTY_TITLE,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        MA_DB_PROPERTY_CLASS,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res */
        PROP_INDEX_RES,
        MA_DB_PROPERTY_RES,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res@duration */
        PROP_INDEX_RES_DURATION,
        MA_DB_PROPERTY_RES_DURATION,
        Ums_Dm_Hn_Item_ReadDurationCB
    },
    {
        /* res@protocolInfo */
        PROP_INDEX_RES_PROTOCOL_INFO,
        MA_DB_PROPERTY_RES_PROTOCOL_INFO,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* res@bitrate */
        PROP_INDEX_RES_BITRATE,
        MA_DB_PROPERTY_RES_BITRATE,
        Ums_Dm_Hn_Item_ReadLongCB
    },
    {
        /* upnp:rating */
        PROP_INDEX_RATING,
        MA_DB_PROPERTY_RATING,
        Ums_Dm_Hn_Item_ReadLongCB
    },
    {
        /* upnp:genre */
        PROP_INDEX_UPNP_GENRE,
        MA_DB_PROPERTY_UPNP_GENRE,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* dc:description */
        PROP_INDEX_DESCRIPTION,
        MA_DB_PROPERTY_DESCRIPTION,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:longDescription */
        PROP_INDEX_LONG_DESCRIPTION,
        MA_DB_PROPERTY_LONG_DESCRIPTION,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:director */
        PROP_INDEX_DIRECTOR,
        MA_DB_PROPERTY_DIRECTOR,
        Ums_Dm_Hn_Item_ReadStringCB
    },
    {
        /* upnp:actor */
        PROP_INDEX_ACTOR,
        MA_DB_PROPERTY_ACTOR,
        Ums_Dm_Hn_Item_ReadStringCB
    }
};

static STATUS Ums_Dm_Hn_Reg_Item_Props(UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_table,
                                       USHORT max_size,
                                       uint32_t item_type)
{
    USHORT indx = 0;
    struct UMS_CDS_PropertyCbs property_cbs = {Ums_Dm_Hn_Item_GetNumInst, NULL, NULL, NULL};
    const struct UMS_CDS_Container_Props *prop_instance = NULL;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    bool req_property = false;
    STATUS status = NOT_OK;

    for(indx = 0; indx < max_size; indx++)
    {
        prop_instance = UMS_DM_GetGlobalPropertyInstance(prop_table[indx].global_table_prop_id);

        if(NULL != prop_instance)
        {
            req_property = Ums_Dm_Is_Req_Item_prop(prop_table[indx].global_table_prop_id);
            property_cbs.read_prop_cb = prop_table[indx].read_prop_cb;

            if(prop_instance->enabled & UMS_DM_HN_BMASK)
            {
                sys_status = UMS_CDS_RegisterItemProp(item_type,
                                                      prop_instance->ums_property_id,
                                                      req_property,
                                                      &(prop_table[indx]),
                                                      &property_cbs);
                if(sys_status != UMS_CDS_STATUS_OK)
                {
                    UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                                   "UMS_CDS_RegisterItemProp failed for prop_instance->ums_property_id = %lu",
                                   prop_instance->ums_property_id));
                    break;
                }
            }
        }
    }

    status = ((sys_status == UMS_CDS_STATUS_OK)? OK: NOT_OK);
    return status;

}

static STATUS Ums_Dm_Hn_Reg_Audio_Item_type(const UMS_String item_prefix,
                                            uint32_t *item_type)
{
    SYSTEM_STATUS sys_status;
    const struct UMS_CDS_ItemCbs item_cbs = {NULL};
    UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_table = f_audio_item_props;
    USHORT max_size = ARRAY_SIZE(f_audio_item_props);
    STATUS status = NOT_OK;;

    sys_status = UMS_CDS_RegisterItemType(item_prefix, &item_cbs, item_type);

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        status = Ums_Dm_Hn_Reg_Item_Props(prop_table, max_size, *item_type);
    }

    return status;
}

static STATUS Ums_Dm_Hn_Reg_Video_Item_type(const UMS_String item_prefix,
                                            uint32_t *item_type)
{
    SYSTEM_STATUS sys_status;
    const struct UMS_CDS_ItemCbs item_cbs = {NULL};
    UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_table = f_video_item_props;
    USHORT max_size = ARRAY_SIZE(f_video_item_props);
    STATUS status = NOT_OK;

    sys_status = UMS_CDS_RegisterItemType(item_prefix, &item_cbs, item_type);

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        status = Ums_Dm_Hn_Reg_Item_Props(prop_table, max_size, *item_type);
    }

    return status;
}

static bool Ums_Dm_Is_Req_Item_prop(UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id)
{
    bool is_req = false;

    switch(global_table_prop_id)
    {
        case PROP_INDEX_TITLE:
        case PROP_INDEX_CLASS:
        {
            is_req = true;
        }
        break;

        default:
        break;
    }
    return is_req;
}

STATUS Ums_Dm_Hn_Register_Item_Types()
{
    STATUS status = NOT_OK;
    UBYTE max_size = ARRAY_SIZE(f_item_type_reg_handlers);
    UMS_DM_HN_ITEM_TYPE_MAP *item_reg_hdlr_list = f_item_type_reg_handlers;
    UBYTE indx = 0;

    for(indx = 0; indx <max_size; indx++)
    {
        if(NULL != item_reg_hdlr_list[indx].reg_handler)
        {
            status = item_reg_hdlr_list[indx].reg_handler(item_reg_hdlr_list[indx].item_prefix,
                                                          &(item_reg_hdlr_list[indx].item_type));
            if(status != OK)
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                               "Item type registration failed for Item prefix = %s",item_reg_hdlr_list[indx].item_prefix));
                break;
            }
        }
    }

    return status;
}

ULONG Ums_Dm_Hn_Get_Ums_Item_type(MA_DB_OBJECT_TYPE db_obj_type)
{
    UBYTE max_size = ARRAY_SIZE(f_item_type_reg_handlers);
    UMS_DM_HN_ITEM_TYPE_MAP *item_reg_hdlr_list = f_item_type_reg_handlers;
    UBYTE indx = 0;
    ULONG ums_item_type = UMS_CDS_INVALID_ITEM_TYPE;

    for(indx = 0; indx <max_size; indx++)
    {
        if(item_reg_hdlr_list[indx].db_obj_type == db_obj_type)
        {
            ums_item_type = item_reg_hdlr_list[indx].item_type;
            break;
        }
    }

    return ums_item_type;
}

