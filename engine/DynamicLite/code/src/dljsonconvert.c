/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite JSON Convert                           *
*  File Name           :  dljsonconvert.c                                     *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to process convert campaign list into zone*
*                         list, zone list into JSON format and then persist to*
*                         ffs.                                                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:                 $$Date:                       *
*                                                                             *
******************************************************************************/

/* Dynamic Lite Includes */
#include <time.h>

#include "dltypes.h"
#include "dljsonconvert.h"
#include "dlparser.h"
#include "dynamiclite.h"
#include "dldatabase.h"
#include "dlpersist.h"
#include "dlfile.h"
#include "dlutil.h"
#include "dllog.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLJSONCONVERT_DBG(params)
#else
    #define DL_DBG(params)
#endif

#define DL_MAX_SIZE_PER_JSON_FILE    64*1024
#define DL_IMAGE_TYPE_MAX 4
#define DL_IMAGE_TYPE_NAME_LENGTH 8
#define DL_TIME_MINUTES_PER_DAY            1440    /*time in min(24*60)*/
#define DL_TIME_MINUTES_PER_HOUR            60
#define DL_TIME_SECONDS_PER_HOUR            3600

#define DL_DVB_UNICODE_PRE     0x11

/* Unicode to UTF-8 conversion */
#define DL_ONE_OCTET_BASE          0x00    /* 0xxxxxxx */
#define DL_ONE_OCTET_MASK          0x7F    /* x1111111 */
#define DL_CONTINUING_OCTET_BASE   0x80    /* 10xxxxxx */
#define DL_CONTINUING_OCTET_MASK   0x3F    /* 00111111 */
#define DL_TWO_OCTET_BASE          0xC0    /* 110xxxxx */
#define DL_TWO_OCTET_MASK          0x1F    /* 00011111 */
#define DL_THREE_OCTET_BASE        0xE0    /* 1110xxxx */
#define DL_THREE_OCTET_MASK        0x0F    /* 00001111 */


static DL_ZONE_LIST_NODE *f_zone_list = NULL;

static BOOLEAN UpdateZoneListNode(DL_ZONE_LIST_NODE *zone_list_node);
static void AddZoneListNodeToZoneList(DL_ZONE_LIST_NODE *zone_list_node);
static DL_STATUS ConvertCampaignToZoneList(DL_CAMPAIGN *campaign, DL_CRITERIA *criteria_list);
static DL_STATUS CreateZoneList(void);
static ULONG ConvertCriteriaListToJSON(USHORT zone_id, DL_CRITERIA *criteria, DL_JSON_BUFF *json_buffer, ULONG offset);
static void ConvertZoneToJSON(DL_ZONE_NODE *zone_node, DL_JSON_BUFF *json_buffer);
static DL_STATUS ConvertZoneListToJSON(void);
static void DestroyZoneList(void);
static void DestroyCriteria(DL_CRITERIA *criteria);
static DL_STATUS CreateJsonAdsDirectory(void);
static DL_STATUS DeleteJsonAdsDirectory(void);
static DL_STATUS PersistJSONFile(ULONG zone_id, DL_JSON_BUFF *json_buffer);
static void ConvertUCS2ToUTF8(_in_ UBYTE *ucs2_str, _in_ ULONG ucs2_len, _out_ UBYTE *utf8_str, _in_out_ ULONG *utf8_len);
static DL_STATUS GetServiceLocatorFromContextExpression(UBYTE *expression, UBYTE *expression_index, DL_CRITERIA_SERVICE_NODE **head_services);
static DL_STATUS GetEventLocatorFromContextExpression(UBYTE *expression, UBYTE *expression_index, DL_CRITERIA_EVENT_NODE **head_events);
static DL_STATUS GetTimeFromContextExpression(UBYTE operator_type, USHORT time, DL_CRITERIA_TIME_NODE **head_times);
static DL_STATUS GetCriteriaFromContextExpression(_in_ DL_CAMPAIGN_CONTEXT_NODE *context_node, _out_ DL_CRITERIA **criteria_list);

DL_STATUS DLJSONCONVERT_ProcessAdsData(void)
{
    DL_STATUS status = DL_ERROR;

    /* Delete all JSON files in path <ffs://adv/>*/
    DeleteJsonAdsDirectory();
    CreateJsonAdsDirectory();

    status = CreateZoneList();
    if (DL_OK == status)
    {
        status = ConvertZoneListToJSON();
        if (DL_OK != status)
        {
            DL_ERROR_DBG(("DLCONV_ProcessAdsData: ConvertZoneListToJSON error"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLCONV_ProcessAdsData: CreateZoneList error"));
    }

    DestroyZoneList();

    return status;
}

static BOOLEAN UpdateZoneListNode(DL_ZONE_LIST_NODE *zone_list_node)
{
    BOOLEAN updated = FALSE;
    DL_CAMPAIGN_REF *campaign_ref = NULL;
    DL_ZONE_LIST_NODE *zone_list = f_zone_list;
    DL_ZONE_NODE *zone_node = NULL;

    DL_DBG(("UpdateZoneListNode: f_zone_list=%ld", f_zone_list));
    if (NULL != zone_list_node)
    {
        zone_node = &(zone_list_node->zone_node);
        while (NULL != zone_list)
        {
            if (zone_node->zone_id == zone_list->zone_node.zone_id)
            {
                DL_DBG(("UpdateZoneListNode: existing the zone_id=%ld", zone_node->zone_id ));
                /* Zone list node is existing, add campaign ref node to zone list*/
                campaign_ref = zone_list->zone_node.campaign_ref;
                if (NULL == campaign_ref)
                {
                    zone_list->zone_node.campaign_ref = zone_node->campaign_ref;
                }
                else
                {
                    while (NULL != campaign_ref->next)
                        campaign_ref = campaign_ref->next;

                    campaign_ref->next = zone_node->campaign_ref;
                }

                updated = TRUE;
                break;
            }

            zone_list = zone_list->next;
        }
    }
    else
    {
        DL_ERROR_DBG(("UpdateZoneListNode: Invalid parameter"));
    }

    return updated;
}

static void AddZoneListNodeToZoneList(DL_ZONE_LIST_NODE *zone_list_node)
{
    DL_ZONE_LIST_NODE *zone_list = f_zone_list;

    if(zone_list_node != NULL)
    {
        DL_DBG(("AddZoneListNodeToZoneList : zone list head = 0x%x",
                    f_zone_list));

        if (NULL == zone_list)
        {
            f_zone_list = zone_list_node;
        }
        else
        {
            while (NULL != zone_list->next)
                zone_list = zone_list->next;

            zone_list->next = zone_list_node;
        }
    }
    else
    {
        DL_ERROR_DBG(("AddZoneListNodeToZoneList : Invalid parameter"));
    }
}

static DL_STATUS ConvertCampaignToZoneList(DL_CAMPAIGN *campaign, DL_CRITERIA *criteria_list)
{
    DL_STATUS status = DL_ERROR;
    DL_ZONE_LIST_NODE *zone_list_node = NULL;
    DL_CAMPAIGN_REF *campaign_ref_node = NULL;
    DL_CRITERIA *criteria = NULL;
    ULONG index = 0;

    if (NULL != campaign)
    {
        criteria = criteria_list;
        status = DL_OK;
        DL_DBG(("ConvertCampaignToZoneList: campaign_id=%d, criteria_list=%ld", campaign->campaign_id, criteria_list));
        while ((NULL != criteria) && (DL_OK == status))
        {
            for (index = 0; index < criteria->zones.zone_num; index++)
            {
                 status = DLUTIL_Malloc(sizeof(DL_ZONE_LIST_NODE), (void **) &zone_list_node);
                 if ((DL_OK == status) && (NULL != zone_list_node))
                 {
                    zone_list_node->next = NULL;
                    zone_list_node->zone_node.zone_id = criteria->zones.zone[index];
                    status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_REF), (void **) &campaign_ref_node);
                    if ((DL_OK == status) && (NULL != campaign_ref_node))
                    {
                        campaign_ref_node->campaign_id = campaign->campaign_id;
                        campaign_ref_node->criteria = criteria_list;
                        campaign_ref_node->next = NULL;
                        zone_list_node->zone_node.campaign_ref = campaign_ref_node;
                        DL_DBG(("ConvertCampaignToZoneList: zone_id=%d",zone_list_node->zone_node.zone_id));

                        if (UpdateZoneListNode(zone_list_node) == TRUE)
                        {
                            /* updated campaign ref node to zone list*/
                            zone_list_node->zone_node.campaign_ref = NULL;
                            DLUTIL_Free((void **) &zone_list_node);
                        }
                        else
                        {
                            AddZoneListNodeToZoneList(zone_list_node);
                        }
                    }
                    else
                    {
                        DLUTIL_Free((void **) &zone_list_node);
                        DL_ERROR_DBG(("ConvertCampaignToZoneList: DLUTIL_Malloc(DL_CAMPAIGN_REF) error"));
                        break;
                    }
                 }
                 else
                 {
                    DL_ERROR_DBG(("ConvertCampaignToZoneList: DLUTIL_Malloc(DL_ZONE_LIST_NODE) error"));
                    break;
                 }
            }

            criteria = criteria->next;
        }
    }
    else
    {
        DL_ERROR_DBG(("ConvertCampaignToZoneList : Invalid parameter"));
    }

    return status;
}

static DL_STATUS CreateZoneList(void)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN *campaign = NULL;
    DL_CRITERIA *criteria = NULL;
    DL_CAMPAIGN_LIST_NODE *campaign_list = DLDATABASE_GetActiveCampaignList();

    /* Convert campaign list to zone list*/
    DL_DBG(("CreateZoneList: campaign_list = 0x%x", campaign_list));
    while (NULL != campaign_list)
    {
        campaign = &(campaign_list->campaign);

        /* Create criteria list for current campaign*/
        status = GetCriteriaFromContextExpression(campaign->campaign_context_node, &criteria);
        if (DL_OK == status)
        {
            status = ConvertCampaignToZoneList(campaign, criteria);
            if (DL_OK != status)
            {
                DestroyCriteria(criteria);
                DL_ERROR_DBG(("CreateZoneList : ConvertCampaignToZoneList error"));
                break;
            }
        }
        else
        {
            DestroyCriteria(criteria);
            DL_ERROR_DBG(("CreateZoneList: GetCriteriaFromContextExpression error"));
            break;
        }

        campaign_list = campaign_list->next;
    }

    DL_DBG(("CreateZoneList: status=%d",status));
    return status;
}

/*********************************JSON Sample*******************************
{
	"zone":5001,
	"campaign":[
	{
		"type":"image",
		"validTime":{
			"start":"2013-05-08 06:50:23",
			"end":"2013-05-08 15:59:59"
		},
		"campaign type":"EPG Banner",
		"duration":0,
		"separation":0,
		"fileList":[
		{
			"url":"../ads/HD HOME.png",
			"format":"png",
			"linkage":"",
			"language":"zho"
		}
		],
		"text":null,
		"criteria":[
		{
			"time":[
			{"start":960,"end":1439},
			{"start":0,"end":959}
			],
			"service":null,
			"event":null,
			"genr":[3,5,9,7,15,10,1,6,2,8,11,4]
		}
		]
	},
	{
		"type":"image",
		"validTime":{
			"start":"2013-05-03 09:26:22",
			"end":"2013-05-10 09:25:01"
		},
		"campaign type":"EPG Banner",
		"duration":0,
		"separation":0,
		"fileList":[
		{
			"url":"../ads/mainmenu_1.jpg",
			"format":"jpg",
			"linkage":"",
			"language":"mul"
		},
		{
			"url":"../ads/mainmenu_3.png",
			"format":"png",
			"linkage":"",
			"language":"mul"
		}
		],
		"text":null,
		"criteria":[
		{
			"time":[
			{"start":570,"end":600}
			],
			"service":null,
			"event":null,
			"genre":null
		}
		]
	},
	{
		"type":"image",
		"validTime":{
			"start":"2013-05-03 09:27:06",
			"end":"2013-05-10 09:26:12"
		},
		"campaign type":"EPG Banner",
		"duration":0,
		"separation":0,
		"fileList":[
		{
			"url":"../ads/mainmenu_2.png",
			"format":"png",
			"linkage":"",
			"language":"mul"
		},
		{
			"url":"../ads/mainmenu_4.png",
			"format":"png",
			"linkage":"",
			"language":"mul"
		}
		],
		"text":null,
		"criteria":[
		{
			"time":[
			{"start":570,"end":600}
			],
			"service":null,
			"event":null,
			"genre":null
		}
		]
	}
	]
}
****************************************************************************/
static void ConvertZoneToJSON(DL_ZONE_NODE *zone_node, DL_JSON_BUFF *json_buffer)
{
    ULONG offset = 0;
    DL_CAMPAIGN_REF* campaign_ref = NULL;
    DL_CAMPAIGN *campaign = NULL;
    UBYTE image_type[DL_IMAGE_TYPE_MAX][DL_IMAGE_TYPE_NAME_LENGTH] = {"iframe","png","jpg","gif"};
    struct tm time = {0};
    UBYTE image_asset_num = 0;
    UBYTE text_asset_num = 0;
    UBYTE video_asset_num = 0;
    UBYTE index = 0;
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE *src_str = NULL;
    ULONG src_str_len = 0;
    UBYTE dest_str[2*DL_MAX_TEXT_LENGTH] = {0};
    ULONG dest_str_len = 0;
    UBYTE *linkage = NULL;
    NDS_TIME local_time = {0};

    if ((NULL != zone_node) && (NULL != json_buffer))
    {
        DLUTIL_MemSet(json_buffer->file_buffer, 0, DL_MAX_SIZE_PER_JSON_FILE);
        offset += sprintf(json_buffer->file_buffer, "[{\n\t\"zone\":%ld,\n\t\"campaign\":[",zone_node->zone_id);

        campaign_ref = zone_node->campaign_ref;
        while (NULL != campaign_ref)
        {
            campaign = DLDATABASE_GetCampaignFromCampaignDatabase(campaign_ref->campaign_id);
            if (NULL != campaign)
            {
                image_asset_num = 0;
                text_asset_num = 0;
                video_asset_num = 0;
                for (index = 0; index < campaign->num_assets; index++)
                {
                    switch(campaign->asset_list[index]->dl_asset->asset_type)
                    {
                        case DL_ASSET_TYPE_IMAGE:
                            image_asset_num++;
                            break;
                        case DL_ASSET_TYPE_TEXT:
                            text_asset_num++;
                            break;
                        case DL_ASSET_TYPE_VIDEO:
                            video_asset_num++;
                            break;
                        default:
                            break;
                    }
                }

                /* campaign start*/
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t{");

                if (image_asset_num > 0)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"type\":\"image\",");
                }
                else if (text_asset_num > 0)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"type\":\"text\",");
                }
                else if (video_asset_num > 0)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"type\":\"video\",");
                }
                else
                {
                    DL_ERROR_DBG(("ConvertZoneToJSON: Invaild campaign error"));
                }

                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"validTime\":{");

                DLUTIL_MemSet((void*)&local_time, 0, sizeof(NDS_TIME));
                DLUTIL_MemCpy((void*)&local_time, (void*)&(campaign->start_time),sizeof(NDS_TIME));
                DLUTIL_AddSecondsToNdsTime(&local_time, 8*DL_TIME_SECONDS_PER_HOUR);
                APIConvertNdsTimeToAnsiTime(&local_time, &time);
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"start\":\"%04d-%02d-%02d %02d:%02d:%02d\",", \
                    (time.tm_year+1900), time.tm_mon+1, time.tm_mday, time.tm_hour, time.tm_min, time.tm_sec);

                DLUTIL_MemSet((void*)&local_time, 0, sizeof(NDS_TIME));
                DLUTIL_MemCpy((void*)&local_time, (void*)&(campaign->end_time),sizeof(NDS_TIME));
                DLUTIL_AddSecondsToNdsTime(&local_time, 8*DL_TIME_SECONDS_PER_HOUR);
                APIConvertNdsTimeToAnsiTime(&local_time, &time);
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"end\":\"%04d-%02d-%02d %02d:%02d:%02d\"", \
                    (time.tm_year+1900), time.tm_mon+1, time.tm_mday, time.tm_hour, time.tm_min, time.tm_sec);
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t},");

                if (DL_CAMPAIGN_EPG_BANNER_TYPE == campaign->campaign_type)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"campaign type\":\"EPG Banner\",");
                }
                else if (DL_CAMPAIGN_POPUP_TYPE == campaign->campaign_type)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"campaign type\":\"Popup\",");
                }
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"duration\":%ld,", campaign->popup_desc.display_duration);
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"separation\":%ld,", campaign->popup_desc.ad_repeat_time);

                if ((image_asset_num > 0) || (video_asset_num > 0))
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"fileList\":[");
                    for (index = 0; index < campaign->num_assets; index++)
                    {
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t{");

                        switch (campaign->asset_list[index]->dl_asset->asset_type)
                        {
                            case DL_ASSET_TYPE_IMAGE:
                                DLUTIL_MemCpy((void*)file_name, (void*)(campaign->asset_list[index]->dl_asset->asset.image_asset->file_name), DL_MAX_FILENAME_LENGTH);
                                break;
                            case DL_ASSET_TYPE_VIDEO:
                                DLUTIL_MemCpy((void*)file_name, (void*)(campaign->asset_list[index]->dl_asset->asset.video_asset->file_name), DL_MAX_FILENAME_LENGTH);
                                break;
                            default:
                                DL_ERROR_DBG(("ConvertZoneToJSON: Invaild campaign data"));
                                break;
                        }
                        DL_DBG(("ConvertZoneToJSON: asset real filename [%s]", file_name));

                        strcpy((char*)file_path,(char*)DL_ADS_FILE_PREFIX);
                        if (strstr(file_name,DL_FFS_SCHEMA) != NULL)
                        {
                            strcat((char*)file_path, (char*)(file_name + strlen(DL_FFS_SCHEMA)));
                        }
#ifndef FEATURE_TMPFS_SUPPORT /*ULive02376961*/
                        else if (strstr(file_name,DL_BFS_SCHEMA) != NULL)
                        {
                            if (strstr(file_name,DL_BFS_PARTITION) != NULL)
                            {
                                strcat((char*)file_path, (char*)(file_name + strlen(DL_BFS_SCHEMA) + strlen(DL_BFS_PARTITION)));
                            }
                            else
                            {
                                strcat((char*)file_path, (char*)(file_name + strlen(DL_BFS_SCHEMA)));
                            }
                        }
#else
                       else if (strstr(file_name,DL_TMPFS_SCHEMA) != NULL)
                        {
                            if (strstr(file_name,g_storage_info.path_name) != NULL)
                            {
                                strcat((char*)file_path, (char*)(file_name + strlen(DL_TMPFS_SCHEMA) + strlen(g_storage_info.path_name)));
                            }
                            else
                            {
                                strcat((char*)file_path, (char*)(file_name + strlen(DL_TMPFS_SCHEMA)));
                            }
                        }
#endif /* FEATURE_TMPFS_SUPPORT */
                        else if (strstr(file_name, DL_FILE_SCHEMA) != NULL)
                        {
                            strcat((char*)file_path, (char*)(file_name + strlen(DL_FILE_SCHEMA)));
                        }
                        else
                        {
                            strcat((char*)file_path, (char*)file_name);
                        }

                        DL_DBG(("ConvertZoneToJSON: asset result filename [%s]", file_path));
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"url\":\"%s\",",\
                            file_path);

                        if (image_asset_num > 0)
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"format\":\"%s\",",\
                                image_type[campaign->asset_list[index]->dl_asset->asset.image_asset->image_type]);
                        }
                        else
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"format\":\"stream\",");
                        }

                        /* convert linkage start*/
                        linkage = campaign->asset_list[index]->link;
                        if (*linkage == DL_LINKAGE_TYPE_DVB_URL)
                        {
                            /* skip linkage type and linkage length bytes*/
                            linkage = linkage + 2;
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"linkage\":\"dvb://%s\",",(char*)linkage);
                        }
                        else
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"linkage\":\"\",");
                        }
                        /* convert linkage end*/
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"language\":\"%s\"",(char*)(campaign->asset_list[index]->dl_asset->lang_code.lang));
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t},");
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t],");
                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"fileList\":null,");
                }

                if (text_asset_num > 0)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"text\":[");
                    for (index = 0; index < campaign->num_assets; index++)
                    {
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t{");

                        /*convert text start*/
                        {
                            src_str = campaign->asset_list[index]->dl_asset->asset.text_asset->text;
                            if (*src_str == DL_DVB_UNICODE_PRE)
                            {
                                src_str++;
                                src_str_len = 0;
                                while (0 != ((USHORT)*((USHORT*)src_str)))
                                {
                                    src_str_len++;
                                    src_str = src_str + 2;
                                }

                                src_str = campaign->asset_list[index]->dl_asset->asset.text_asset->text;
                                src_str++;
                                DLUTIL_MemSet((void *) dest_str, 0, 2*DL_MAX_TEXT_LENGTH);
                                dest_str_len = 2*DL_MAX_TEXT_LENGTH;
                                ConvertUCS2ToUTF8(src_str, src_str_len, dest_str, &dest_str_len);
                            }
                            else if (*src_str < 0x20)
                            {
                                DL_ERROR_DBG(("ConvertZoneToJSON: Invaild text charset"));
                            }
                            else
                            {
                                DLUTIL_MemSet((void *) dest_str, 0, 2*DL_MAX_TEXT_LENGTH);
                                strcpy(dest_str, src_str);
                            }

                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"text\":\"%s\",",dest_str);
                        }
                        /* convert text end*/

                        /* convert linkage start*/
                        linkage = campaign->asset_list[index]->link;
                        if (*linkage == DL_LINKAGE_TYPE_DVB_URL)
                        {
                            /* skip linkage type and linkage length bytes*/
                            linkage = linkage + 2;
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"linkage\":\"dvb://%s\",",(char*)linkage);
                        }
                        else
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"linkage\":\"\",");
                        }
                        /* convert linkage end*/
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"language\":\"%s\"",(char*)(campaign->asset_list[index]->dl_asset->lang_code.lang));
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t},");
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t],");
                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"text\":null,");
                }

                offset = ConvertCriteriaListToJSON(zone_node->zone_id, campaign_ref->criteria, json_buffer, offset);

                /* campaign end*/
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t},");
            }
            else
            {
                DL_ERROR_DBG(("ConvertZoneToJSON: DLDATABASE_GetCampaignFromCampaignDatabase(%d) error", campaign_ref->campaign_id));
            }

            campaign_ref = campaign_ref->next;
        }

        /* cover last comma*/
        offset = offset - 1;
        offset += sprintf(json_buffer->file_buffer + offset, "\n\t]\n}]");
        json_buffer->file_size = offset;
        DL_DBG(("ConvertZoneToJSON: json buffer total size[%ld]", json_buffer->file_size));
    }
    else
    {
        DL_ERROR_DBG(("ConvertZoneToJSON: Invalid parameter"));
    }
}

static ULONG ConvertCriteriaListToJSON(USHORT zone_id, DL_CRITERIA *criteria, DL_JSON_BUFF *json_buffer, ULONG offset)
{
    UBYTE index = 0;
    BOOLEAN valid_criteria = FALSE;
    DL_CRITERIA_TIME_NODE *time_node = NULL;
    DL_CRITERIA_SERVICE_NODE *service_node = NULL;
    DL_CRITERIA_EVENT_NODE *event_node = NULL;
    USHORT start_time = 0;
    USHORT end_time = 0;

    if (NULL != criteria)
    {
        /* criteria start*/
        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"criteria\":[");
        while (NULL != criteria)
        {
            valid_criteria = FALSE;
            for (index = 0; index < criteria->zones.zone_num; index++)
            {
                if (zone_id == criteria->zones.zone[index])
                {
                    /* criteria belong current zone*/
                    valid_criteria = TRUE;
                    break;
                }
            }

            if (valid_criteria == TRUE)
            {
                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t{");
                time_node = criteria->times;
                if (NULL != time_node)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"time\":[");
                    while (NULL != time_node)
                    {
                        start_time = (time_node->start + 8*DL_TIME_MINUTES_PER_HOUR)%DL_TIME_MINUTES_PER_DAY;
                        end_time = (time_node->end + 8*DL_TIME_MINUTES_PER_HOUR)%DL_TIME_MINUTES_PER_DAY;
                        if (start_time > end_time)
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t{\"start\":%d,\"end\":1440},",start_time);
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t{\"start\":0,\"end\":%d},",end_time);
                        }
                        else
                        {
                            offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t{\"start\":%d,\"end\":%d},",start_time, end_time);
                        }

                        time_node = time_node->next;
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t],");
                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"time\":null,");
                }

                service_node = criteria->services;
                if (NULL != service_node)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"service\":[");
                    while (NULL != service_node)
                    {
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t{\"onid\":%d,\"tsid\":%d,\"sid\":%d},",service_node->onid,service_node->tsid, service_node->sid);
                        service_node = service_node->next;
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t],");
                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"service\":null,");
                }

                event_node = criteria->events;
                if (NULL != event_node)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"event\":[");
                    while (NULL != event_node)
                    {
                        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t{\"onid\":%d,\"tsid\":%d,\"sid\":%d,\"eid\":%d},",event_node->onid,event_node->tsid, event_node->sid, event_node->eid);
                        event_node = event_node->next;
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t],");
                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"event\":null,");
                }

                if (criteria->genre.genre_num > 0)
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"genr\":[");
                    for (index = 0; index < criteria->genre.genre_num; index++)
                    {
                        offset += sprintf(json_buffer->file_buffer + offset, "%d,", criteria->genre.genre[index]);
                    }

                    /* cover last comma*/
                    offset = offset - 1;
                    offset += sprintf(json_buffer->file_buffer + offset, "]");

                }
                else
                {
                    offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\t\"genre\":null");
                }

                offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t},");
            }
            else
            {
                DL_DBG(("ConvertZoneToJSON: Invalid criteria"));
            }
            criteria = criteria->next;
        }

        /* criteria end : cover last comma*/
        offset = offset - 1;
        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t]");
    }
    else
    {
        offset += sprintf(json_buffer->file_buffer + offset, "\n\t\t\"criteria\":null");
    }

    return offset;
}

static DL_STATUS ConvertZoneListToJSON(void)
{
    DL_STATUS status = DL_ERROR;
    DL_JSON_BUFF json_buffer = {0};
    DL_ZONE_LIST_NODE *zone_list = f_zone_list;

    DL_DBG(("ConvertZoneListToJSON: f_zone_list = %d",f_zone_list));
    status = DLUTIL_Malloc(DL_MAX_SIZE_PER_JSON_FILE, (void**)&(json_buffer.file_buffer));
    if ((DL_OK == status) && (NULL != json_buffer.file_buffer))
    {
        while(NULL != zone_list)
        {
            ConvertZoneToJSON(&(zone_list->zone_node), &json_buffer);
            DL_DBG(("ConvertZoneListToJSON: json_buffer.file_buffer=%s",json_buffer.file_buffer));
            status = PersistJSONFile(zone_list->zone_node.zone_id, &json_buffer);
            if (DL_OK != status)
            {
            	DL_ERROR_DBG(("ConvertZoneListToJSON: PersistJSONFile error"));
                break;
            }

            zone_list = zone_list->next;
        }

        DLUTIL_Free((void**)&(json_buffer.file_buffer));
    }
    else
    {
        DL_ERROR_DBG(("ConvertZoneListToJSON : shortage of memeory"));
    }

    return status;
}

static void DestroyZoneList(void)
{
    DL_ZONE_LIST_NODE *zone_list_node = f_zone_list;
    DL_ZONE_LIST_NODE *next_zone_list_node = NULL;

    DL_CAMPAIGN_REF *campaign_ref = NULL;
    DL_CAMPAIGN_REF *next_campaign_ref = NULL;

    while (NULL != zone_list_node)
    {
        next_zone_list_node = zone_list_node->next;

        /* destroy campaign reference list in current zone list node*/
        campaign_ref = zone_list_node->zone_node.campaign_ref;
        while (NULL != campaign_ref)
        {
            next_campaign_ref = campaign_ref->next;

            DestroyCriteria(campaign_ref->criteria);
            DLUTIL_Free((void**)&campaign_ref);
            campaign_ref = next_campaign_ref;
        }

        DLUTIL_Free((void**)&zone_list_node);
        zone_list_node = next_zone_list_node;
    }

    f_zone_list = NULL;
}

static void DestroyCriteria(DL_CRITERIA *criteria)
{
    DL_CRITERIA *next_criteria = NULL;

    DL_CRITERIA_TIME_NODE *time_node = NULL;
    DL_CRITERIA_TIME_NODE *next_time_node = NULL;

    DL_CRITERIA_SERVICE_NODE *service_node = NULL;
    DL_CRITERIA_SERVICE_NODE *next_service_node = NULL;

    DL_CRITERIA_EVENT_NODE *event_node = NULL;
    DL_CRITERIA_EVENT_NODE *next_event_node = NULL;

    while (NULL != criteria)
    {
        next_criteria = criteria->next;

        time_node = criteria->times;
        while (NULL != time_node)
        {
            next_time_node = time_node->next;
            DLUTIL_Free((void**)&time_node);
            time_node = next_time_node;
        }
        criteria->times = NULL;

        service_node = criteria->services;
        while (NULL != service_node)
        {
            next_service_node = service_node->next;
            DLUTIL_Free((void**)&service_node);
            service_node = next_service_node;
        }
        criteria->services = NULL;

        event_node = criteria->events;
        while (NULL != event_node)
        {
            next_event_node = event_node->next;
            DLUTIL_Free((void**)&event_node);
            event_node = next_event_node;
        }
        criteria->events = NULL;

        DLUTIL_Free((void**)&criteria);
        criteria = next_criteria;
    }
}

static DL_STATUS CreateJsonAdsDirectory(void)
{
    DL_STATUS status = DL_ERROR;
    OFS_DIRECTORY_PARAMS dir_params = {0};
    OFS_DIRECTORY_ACTION action = CREATE_DIRECTORY;

    dir_params.create_dir.pdir_create_path = DL_FFS_ADV_SCHEMA;

    DL_DBG(("CreateJsonAdsDirectory:%s",dir_params.create_dir.pdir_create_path));
    status = DLFILE_OFSDirectoryAction(action, dir_params);

    DL_DBG(("CreateJsonAdsDirectory: status = %d", status));
    return status;
}

static DL_STATUS DeleteJsonAdsDirectory(void)
{
    DL_STATUS status = DL_ERROR;
    OFS_DIRECTORY_PARAMS dir_params = {0};
    OFS_DIRECTORY_ACTION action = REMOVE_DIRECTORY;

    dir_params.remove_dir.pdir_delete_path = DL_FFS_ADV_SCHEMA;

    DL_DBG(("DeleteJsonAdsDirectory:%s",dir_params.remove_dir.pdir_delete_path));
    status = DLFILE_OFSDirectoryAction(action, dir_params);

    DL_DBG(("DeleteJsonAdsDirectory: status = %d", status));
    return status;
}

static DL_STATUS PersistJSONFile(ULONG zone_id, DL_JSON_BUFF *json_buffer)
{
    DL_STATUS status = DL_ERROR;
    ULONG objtag = 0;
    ULONG size = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};

    if (NULL != json_buffer)
    {
        sprintf(file_name, "zone%d.adv", zone_id);
        strcpy((char*)file_path,(char*)DL_FFS_ADV_SCHEMA);
        strcat((char*)file_path,(char*)file_name);

        size = json_buffer->file_size;
        status = DLFILE_OFSOpen(file_path, &objtag, &size, "w");
        if (status == DL_OK)
        {
            status |= DLFILE_OFSWrite(objtag, (const UBYTE *)(json_buffer->file_buffer), size);
            status |= DLFILE_OFSClose(objtag);
        }
    }
    else
    {
        DL_ERROR_DBG(("PersistJSONFile: Invalid parameter"));
    }

    DL_DBG(("PersistJSONFile: status=%d",status));
    return status;
}

/***************************************************************************************
 Function name: ConvertUCS2ToUTF8
 Function description:
          COnvert UCS2 String to UTF-8 String.
 Parameters:
 _in_ UBYTE *ucs2_str: UCS2 string byte array.
 _in_ ULONG ucs2_len: character number of UCS2 string.
 _out UBYTE *utf8_str: UTF-8 string.
 _in_out_ ULONG *utf8_len:
               when used as input parameter, it indicator utf8 string max buffer length.
               when used as output parameter, it return utf8 string length.
  Return: None
 ****************************************************************************************/
static void ConvertUCS2ToUTF8(_in_ UBYTE *ucs2_str, _in_ ULONG ucs2_len, _out_ UBYTE *utf8_str, _in_out_ ULONG *utf8_len)
{
    ULONG temp_utf8_len = 0;
    USHORT ucs2 = 0;

    if ((NULL != ucs2_str) && (NULL != utf8_str) && (NULL != utf8_len))
    {
        while (ucs2_len != 0)
        {
            if (temp_utf8_len >= ((*utf8_len) - 3)) /* utf8_str overflow */
            {
                break;
            }

            DLUTIL_GetShortFromByteArray(ucs2_str, &ucs2);

            if (ucs2 <= 0x007F)   /*UCS2 characters in  range (U+0000 to U+007F) are encoded in one byte and compatible with ASCII */
            {
                utf8_str[temp_utf8_len++] = (UBYTE)ucs2;
            }
            else if (ucs2 <= 0x07FF)  /*UCS2 characters in range (U+0080 to U+07FF)  are  encoded in  two bytes */
            {
                utf8_str[temp_utf8_len++] = (UBYTE)((ucs2 >> 6) | DL_TWO_OCTET_BASE);
                utf8_str[temp_utf8_len++] = (UBYTE)((ucs2 & DL_CONTINUING_OCTET_MASK) | DL_CONTINUING_OCTET_BASE);
            }
            else    /*UCS2 characters in range (U+0800 to U+FFFF)  are encoded in  three bytes */
            {
                utf8_str[temp_utf8_len++] = (UBYTE)((ucs2 >> 12) | DL_THREE_OCTET_BASE);
                utf8_str[temp_utf8_len++] = (UBYTE)(((ucs2 >> 6)& DL_CONTINUING_OCTET_MASK) | DL_CONTINUING_OCTET_BASE);
                utf8_str[temp_utf8_len++] = (UBYTE)((ucs2 & DL_CONTINUING_OCTET_MASK) | DL_CONTINUING_OCTET_BASE);
            }
            ucs2_str = ucs2_str + 2;
            ucs2_len = ucs2_len - 1;
        }

        utf8_str[temp_utf8_len++] = (UBYTE)0x00; /* NULL termination */
        *utf8_len = temp_utf8_len;
    }
    else
    {
        DL_ERROR_DBG(("ConvertUCS2ToUTF8: Invalid parameter"));
    }
}

static DL_STATUS GetCriteriaFromContextExpression(_in_ DL_CAMPAIGN_CONTEXT_NODE *context_node, _out_ DL_CRITERIA **criteria_list)
{
    DL_STATUS status = DL_OK;
    UBYTE expression_index = 0;
    USHORT attribute_id = 0;
    USHORT short_variable_value = 0;
    UBYTE byte_variable_value = 0;
    UBYTE expression_data_type = 0;
    UBYTE zone_index = 0;
    UBYTE genre_index = 0;
    UBYTE operator_type=0;
    DL_CRITERIA *criteria = NULL;

    DL_DBG(("GetCriteriaFromContextExpression : Entry"));
    if (criteria_list != NULL)
    {
        *criteria_list = NULL;
        while ((context_node != NULL) && (status == DL_OK))
        {
            if (criteria == NULL)
            {
                status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void **) &criteria);/*Allocating memory*/
            }
            else if (criteria->next == NULL)
            {
                status = DLUTIL_Malloc(sizeof(DL_CRITERIA), (void **) &(criteria->next));/*Allocating memory*/
                criteria = criteria ->next;
            }

            if (status == DL_OK)
            {
                criteria->next = NULL;
                if (*criteria_list == NULL)
                {
                    *criteria_list = criteria;
                }
                expression_index = 0;
                zone_index = 0;
                genre_index = 0;
                short_variable_value = 0;
                byte_variable_value = 0;

                while((expression_index < context_node->exp_length) && (status == DL_OK))
                {
                    expression_data_type = context_node->expression[expression_index];
                    expression_index++;
                    DL_DBG(("GetCriteriaFromContextExpression : expression_data_type[0x%x]", expression_data_type));
                    switch(expression_data_type)
                    {
                        case DL_EXPRESSION_OPERATOR_DATA_TYPE:
                        	DL_DBG(("GetCriteriaFromContextExpression : DL_EXPRESSION_OPERATOR_DATA_TYPE"));
                            operator_type = context_node->expression[expression_index];
                            if((attribute_id == DL_CONTEXT_ATTRIBUTE_TYPE_TIME) &&
                            		((operator_type >= DL_EXPRESSION_LESSAR_THAN_OPERATOR) &&
                            				(operator_type <= DL_EXPRESSION_GREATER_THAN_EQUAL_OPERATOR)))
                            {
                                DL_DBG(("GetCriteriaFromContextExpression : operator_type[0x%x]", operator_type));
                                status = GetTimeFromContextExpression(operator_type, short_variable_value,
                                                                   &(criteria->times));
                                if(status != DL_OK)
                                {
                                    DL_ERROR_DBG(("GetCriteriaFromContextExpression: Failed to allocate memory for times. status=%d", status));
                                    break;
                                }
                            }
                            expression_index++;
                            break;

                        case DL_EXPRESSION_ATTRIBUTE_DATA_TYPE:
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index, &attribute_id);
                            DL_DBG(("GetCriteriaFromContextExpression : attribute_id[0x%x]", attribute_id));
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            break;

                        case DL_EXPRESSION_16_BIT_UNSIGNED_INT_DATA_TYPE:
                            DLUTIL_GetShortFromByteArray(context_node->expression + expression_index, &short_variable_value);
                            expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
                            switch(attribute_id)
                            {
                                case DL_CONTEXT_ATTRIBUTE_TYPE_TIME:
                                    DL_DBG(("GetCriteriaFromContextExpression : Time handled under Operator Data Type"));
                                    break;

                                case DL_CONTEXT_ATTRIBUTE_TYPE_ZONE_ID:
                                    criteria->zones.zone[zone_index] = short_variable_value;
        				            zone_index++;
                                    criteria->zones.zone_num = zone_index;
                                    break;

                                case DL_CONTEXT_ATTRIBUTE_TYPE_GENRE:
                                    criteria->genre.genre[genre_index] = (UBYTE)short_variable_value;
                                    genre_index++;
                                    criteria->genre.genre_num = genre_index;
                                    break;

                                default:
                                    DL_DBG(("GetCriteriaFromContextExpression : Unexpected Context attribute for 16_BIT_UNSIGNED_INT_DATA_TYPE"));
									status = DL_ERROR;
									break;
                            }
                            break;

                        case DL_EXPRESSION_BYTE_ARRAY_DATA_TYPE:
                            expression_index++;/*Length of the array List is not used. So incremented by UBYTE*/
                            switch(attribute_id)
                            {
                                case DL_CONTEXT_ATTRIBUTE_TYPE_SERVICE_LOC:
                                    status = GetServiceLocatorFromContextExpression(context_node->expression, &expression_index, &(criteria->services));
                                    if(status != DL_OK)
                                    {
                                        DL_ERROR_DBG(("GetCriteriaFromContextExpression : Failed to allocate memory for service. status=%d\n", status));
                                    }

                                    break;

                                case DL_CONTEXT_ATTRIBUTE_TYPE_EVENT_LOC:
                                    status = GetEventLocatorFromContextExpression(context_node->expression, &expression_index, &(criteria->events));
                                    if(status != DL_OK)
                                    {
                                        DL_ERROR_DBG(("GetCriteriaFromContextExpression : Failed to allocate memory for events. status=%d\n", status));
                                    }
                                    break;

                                default:
                                    DL_DBG(("GetCriteriaFromContextExpression : Unexpected Context attribute BYTE_ARRAY_DATA_TYPE"));
									status = DL_ERROR;
									break;
                            }
                           break;

                        case DL_EXPRESSION_8_BIT_UNSIGNED_INT_DATA_TYPE:
                        case DL_EXPRESSION_32_BIT_UNSIGNED_INT_DATA_TYPE:
                        case DL_EXPRESSION_BOOLEAN_DATA_TYPE:
                        default:
                            status = DL_ERROR;
                            DL_DBG(("GetCriteriaFromContextExpression : Expression Byte/32_Bit_Int not Handled"));
                            break;
                    }
                }
            }
            context_node = context_node->next;
        }
    }
    else
    {
        status = DL_ERROR;
    }

    DL_DBG(("GetCriteriaFromContextExpression: status[%d]",status));
    return status;
}

static DL_STATUS GetServiceLocatorFromContextExpression(UBYTE *expression, UBYTE *expression_index,
                                                              DL_CRITERIA_SERVICE_NODE **head_services)
{
    DL_STATUS status = DL_ERROR;
    DL_CRITERIA_SERVICE_NODE *services = *head_services;

    if(services == NULL)
    {
        DL_DBG(("GetServiceLocatorFromContextExpression : Allocate Memory for services"));
        status = DLUTIL_Malloc(sizeof(DL_CRITERIA_SERVICE_NODE), (void **) &services);/*Allocating memory*/
        *head_services = services;
    }
    else
    {
        while(services->next != NULL)
        	services = services->next;
        DL_DBG(("GetServiceLocatorFromContextExpression : Allocate Memory for services"));
        status = DLUTIL_Malloc(sizeof(DL_CRITERIA_SERVICE_NODE), (void **) &(services->next));/*Allocating memory*/
        services = services->next;
    }
    if(status == DL_OK)
    {
        DLUTIL_MemSet(services, 0, sizeof(DL_CRITERIA_SERVICE_NODE));/*Initialize the structure values.*/

        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                            (USHORT*)&(services->onid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                            (USHORT*)&(services->tsid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                            (USHORT*)&(services->sid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        services->next = NULL;
    }
    else
    {
        DL_ERROR_DBG(("GetServiceLocatorFromContextExpression : Failed to allocate memory for services. status=%d\n", status));
    }
    return status;
}

static DL_STATUS GetEventLocatorFromContextExpression(UBYTE *expression, UBYTE *expression_index,
                                                                                                                DL_CRITERIA_EVENT_NODE **head_events)
{
    DL_STATUS status = DL_ERROR;
    DL_CRITERIA_EVENT_NODE *events = *head_events;

    if(events == NULL)
    {
        DL_DBG(("GetEventLocatorFromContextExpression : Allocate Memory for events"));
        status = DLUTIL_Malloc(sizeof(DL_CRITERIA_EVENT_NODE), (void **) &events);/*Allocating memory*/
        *head_events = events;
    }
    else
    {
        while(events->next != NULL)
        	events = events->next;
        DL_DBG(("GetEventLocatorFromContextExpression : Allocate Memory for events"));
        status = DLUTIL_Malloc(sizeof(DL_CRITERIA_EVENT_NODE), (void **) &(events->next));/*Allocating memory*/
        events = events->next;
    }

    if(status == DL_OK)
    {
        DLUTIL_MemSet(events, 0, sizeof(DL_CRITERIA_EVENT_NODE));/*Initialize the structure values.*/

        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                    (USHORT*)&(events->onid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                        (USHORT*)&(events->tsid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                        (USHORT*)&(events->sid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        DLUTIL_GetShortFromByteArray(expression + *expression_index,
                        (USHORT*)&(events->eid));
        *expression_index += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
        events->next = NULL;
    }
    else
    {
        DL_ERROR_DBG(("GetEventLocatorFromContextExpression : Failed to allocate memory for events. status=%d\n", status));
    }
    return status;
}

static DL_STATUS GetTimeFromContextExpression(UBYTE operator_type, USHORT time,
                                                  DL_CRITERIA_TIME_NODE **head_times)
{
    DL_STATUS status = DL_ERROR;
    DL_CRITERIA_TIME_NODE *times = *head_times;

    DL_DBG(("GetTimeFromContextExpression : Entry"));
    DL_DBG(("GetTimeFromContextExpression : time[%d]",time));
    if ((time >= 0) && (time <= DL_TIME_MINUTES_PER_DAY))
    {
        if (times == NULL)
        {
            DL_DBG(("GetTimeFromContextExpression : Allocate Memory for times"));
            status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void **) &times);/*Allocating memory*/
            if (status == DL_OK)
            {
                DL_DBG(("GetTimeFromContextExpression : Newly allocated memory for times[%ld]", (ULONG) times));
                *head_times = times;
                times->start = times->end = DL_INVALID_TIME;/*Initialize the structure values.*/
                times->next = NULL;
            }
            else
            {
                DL_ERROR_DBG(("Failed to allocate memory for times. status=%d\n", status));
            }
        }
        else
        {
            while (times->next != NULL)
            {
                times = times->next;
            }

            if ((times->start != (USHORT)DL_INVALID_TIME) && (times->end != (USHORT)DL_INVALID_TIME))
            {
                DL_DBG(("GetTimeFromContextExpression : Allocate Memory for times"));
                status = DLUTIL_Malloc(sizeof(DL_CRITERIA_TIME_NODE), (void **) &(times->next));/*Allocating memory*/
                if(status == DL_OK)
                {
                    DL_DBG(("GetTimeFromContextExpression : Newly allocated memory for times[%ld]", (ULONG) times));
                    times = times->next;
                    times->start = times->end = DL_INVALID_TIME;/*Initialize the structure values.*/
                    times->next = NULL;
                }
                else
                {
                    DL_ERROR_DBG(("Failed to allocate memory for times. status=%d\n", status));
                }
            }
            else
            {
                DL_DBG(("GetTimeFromContextExpression : Already allocated memory for times[%ld]", (ULONG) times));
            }
        }

        switch(operator_type)
        {
            case DL_EXPRESSION_GREATER_THAN_OPERATOR:
            case DL_EXPRESSION_GREATER_THAN_EQUAL_OPERATOR:
                times->start = time;
                status = DL_OK;
                DL_DBG(("GetTimeFromContextExpression : start time[%d]",times->start));
                break;

            case DL_EXPRESSION_LESSAR_THAN_OPERATOR:
            case DL_EXPRESSION_LESSAR_THAN_EQUAL_OPERATOR:
                times->end = time;
                status = DL_OK;
                DL_DBG(("GetTimeFromContextExpression : End time[%d]",times->end));
                break;

            default:
                DL_ERROR_DBG(("GetTimeFromContextExpression : Invalid operator type[%d]", operator_type));
                status = DL_ERROR;
                break;
        }
        DL_DBG(("GetTimeFromContextExpression : Exit"));
    }
    return status;
}

