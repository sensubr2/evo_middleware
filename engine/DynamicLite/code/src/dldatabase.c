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
*  Task/Module Name    :  Database                                            *
*  File Name           :  dldatabase.c                                        *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author: pranayj         $$Date:                       *
*                                                                             *
******************************************************************************/
#include <string.h>

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlparser.h"
#include "dlutil.h"
#include "dlfile.h"
#include "dynamiclite.h"
#include "dlpersist.h"
#include "dldatabase.h"
#include "dllog.h"

#if (defined _DEBUG  || defined WIN32)
    #define DL_DBG(params)  DL_DLDATABSE_DBG(params)
#else
    #define DL_DBG(params)
#endif

#ifdef FEATURE_TMPFS_SUPPORT
/* Added for TMPFS */
extern DL_STORAGE_INFO_CONFIG g_storage_info;
#endif /* FEATURE_TMPFS_SUPPORT */


#define MINIMUM(A,B) ((A<B)?A:B)
#define ACTIVE_CAMPAIGN_DB_HEAD (f_dl_database[f_active_db_type].campaign_database_head)
#define ACTIVE_TEMPLATE_DB_HEAD (f_dl_database[f_active_db_type].template_database_head)
#define ACTIVE_VIDEO_ASSET_DB_HEAD (f_dl_database[f_active_db_type].video_asset_database_head)
#define ACTIVE_IMAGE_ASSET_DB_HEAD (f_dl_database[f_active_db_type].image_asset_database_head)
#define ACTIVE_TEXT_ASSET_DB_HEAD (f_dl_database[f_active_db_type].text_asset_database_head)

#define GET_FIRST_NIBBLE_OF_SHORT(x)            ((x)>>12)
#define GET_LAST_THREE_NIBBLES_OF_SHORT(x)      ((x)&0x0fff)

typedef struct _DL_DATABASE
{
    DL_CAMPAIGN_LIST_NODE   *campaign_database_head;
    DL_TEMPLATE_LIST_NODE   *template_database_head;
    DL_ASSET_LIST_NODE      *video_asset_database_head;
    DL_ASSET_LIST_NODE      *image_asset_database_head;
    DL_ASSET_LIST_NODE      *text_asset_database_head;
}DL_DATABASE;

extern USHORT g_iframe_zone_id;
/*------------------------ Static Variables ----------------------*/

static DL_DATABASE f_dl_database[DL_DATABASE_MAX] = {NULL, NULL, NULL,NULL, NULL};
static DL_DB_TYPE f_active_db_type = DL_DATABASE_TYPE_INVALID;
static DL_APPLICABLE_PROFILES f_valid_profiles = {DL_INVALID_PROFILE_ID};

static UBYTE f_adlist_count = 0;
static DL_CAMPAIGN_ZONE_PAIR_INFO *f_zone_camp_pair_info = NULL;

/*------------------------ Static Functions ----------------------*/
static BOOLEAN isNewZone(USHORT zone_id);
static ULONG GetLastShownCampaignForGivenZone(USHORT zone_id);
static void UpdateZoneCampaignPairList(USHORT zone_id, ULONG campaign_id);

static DL_CAMPAIGN* GetNextCampaignToBeShown(_in_ USHORT zone_id);

static DL_CAMPAIGN* GetNextCampaignToBeShownInList(_in_ USHORT zone_id);

static DL_STATUS GetNextAssetToBeShown(_in_ DL_CAMPAIGN* campaign,_out_ LONG *ad_repeat_time,_out_ DL_AD_ASSET_INFO* asset_info);

static void GetApplicableCampaignsList(_in_ USHORT zone_id,
                                            _out_ DL_CAMPAIGN** applicable_campaigns_list,
                                            _out_ UBYTE* num_applicable_campaigns);

static void RemoveShownCampaignsFromCampaignsList(_in_out_ DL_CAMPAIGN** applicable_campaigns_list,
                                                        _in_out_ UBYTE* num_applicable_campaigns);

static UBYTE GetAcuqiredAssetCount(_in_ DL_CAMPAIGN* campaign);

static BOOLEAN IsAssetAcquired(_in_ DL_CAMPAIGN_ASSET_INFO *campaign_asset_info, DL_ASSET_FETCH_STATUS fetch_status);

static BOOLEAN IsCampaignValid(_in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                _in_ NDS_TIME *campaign_start_time,_in_ NDS_TIME *campaign_end_time);

static BOOLEAN IsCampaignApplicable(_in_ DL_CAMPAIGN* campaign,_in_ DL_CONTEXT_ATTRIBUTE *context_attribute);

static void ResetAllShowedCampaigns(_in_ DL_CAMPAIGN** campaign_list,UBYTE num_of_campaigns);

static DL_CAMPAIGN* FindCampaignWithMinimumAssetsShown(_in_ DL_CAMPAIGN** applicable_campaigns_list,
                                                                    UBYTE num_of_campaigns);

static void GetSTBContextAttribute(DL_CONTEXT_ATTRIBUTE *context_attribute);

static DL_STATUS PopulateAssetInfo(DL_CAMPAIGN_ASSET_INFO *campaign_asset_info, DL_AD_ASSET_INFO* asset_info);

static UBYTE GetAssetIndexToBeShown(DL_CAMPAIGN* campaign);

static DL_STATUS createAdAssetList(USHORT zone_id,DL_CAMPAIGN* campaign,DL_AD_ASSET_LIST* ad_asset_list);

static ULONG getTemplateInstanceID(UBYTE* link);

static DL_STATUS createTemplateURI(DL_TEMPLATE* dl_tempalte, UBYTE linkage_type, UBYTE* link);

static BOOLEAN IsCampaignPersistable(_in_ DL_CAMPAIGN_LIST_NODE* campaign,
                                          _out_ USHORT *campaign_length,
                                          _out_ UBYTE **start_address );


/*------------------------ Function Definations ----------------------*/

/**************************************** CAMPAIGN DATABASE **********************************************/

DL_CAMPAIGN_LIST_NODE *DLDATABASE_CreateTempCampaignNode(void)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN_LIST_NODE* new_campaign_node = NULL;

    status = DLUTIL_Malloc(sizeof(DL_CAMPAIGN_LIST_NODE), (void **)&new_campaign_node);
    if(status != DL_OK)
    {
        DL_ERROR_DBG(("CreateTempCampaignNode() : Memory_Alloc Failed"));
    }

    return new_campaign_node;
}

void DLDATABASE_DeleteCampaignNode(DL_CAMPAIGN_LIST_NODE** campaign_node)
{
    UBYTE asset_iterator;
    DL_CAMPAIGN_CONTEXT_NODE* contex_node = NULL;
    DL_CAMPAIGN_CONTEXT_NODE* temp_contex_node = NULL;
    DL_CAMPAIGN* campaign = NULL;

    if ((campaign_node != NULL)&&(*campaign_node != NULL))
    {
        campaign = &((DL_CAMPAIGN_LIST_NODE*)(*campaign_node))->campaign;

        for (asset_iterator = 0; asset_iterator < campaign->num_assets; asset_iterator++)
        {
            campaign->asset_list[asset_iterator]->dl_asset->num_references--;
            if (campaign->asset_list[asset_iterator]->dl_asset->num_references == 0)
            {
                DL_DBG(("DLDATABASE_DeleteCampaignNode : deleting unused asset : asset_id = 0x%x",
                                                campaign->asset_list[asset_iterator]->dl_asset->asset_id));
                DLDATABASE_RemoveAssetNodeFromAssetDatabase(campaign->asset_list[asset_iterator]->dl_asset);
            }
            DLUTIL_Free((void**)&(campaign->asset_list[asset_iterator]));
        }
        DLUTIL_Free((void**)&(campaign->asset_list));
        contex_node = campaign->campaign_context_node;

        while(contex_node != NULL)
        {
            temp_contex_node = contex_node->next;
            DLUTIL_Free((void**)&contex_node);
            contex_node = temp_contex_node;
        }
        DLUTIL_Free((void**)(campaign_node));
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_DeleteCampaignNode : Invalid parameters"));
    }
}

void DLDATABASE_AddCampaignNodeToCampaignDatabase(DL_CAMPAIGN_LIST_NODE* campaign_node)
{
    DL_CAMPAIGN_LIST_NODE* campaign_list = ACTIVE_CAMPAIGN_DB_HEAD;

    if(campaign_node != NULL)
    {
        DL_DBG(("DLDATABASE_AddCampaignNodeToCampaignDatabase : campaign database head = 0x%x",
                    ACTIVE_CAMPAIGN_DB_HEAD));

        if (NULL == campaign_list)
        {
            ACTIVE_CAMPAIGN_DB_HEAD = campaign_node;
        }
        else
        {
            while (NULL != campaign_list->next)
                campaign_list = campaign_list->next;

            campaign_node->next = NULL;
            campaign_list->next = campaign_node;
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_AddCampaignNodeToCampaignDatabase : Invalid parameters"));
    }
}

DL_CAMPAIGN *DLDATABASE_GetCampaignFromCampaignDatabase(ULONG campaign_id)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CAMPAIGN* campaign = NULL;

    while(campaign_node != NULL)
    {
        if(campaign_node->campaign.campaign_id == campaign_id)
        {
            campaign = &campaign_node->campaign;
            DL_DBG(("DLDATABASE_GetCampaignNodeFromCampaignDatabase : campaign found = 0x%x",campaign_node));
            break;
        }
        campaign_node = campaign_node->next;
    }

    if(campaign_node == NULL)
    {
        DL_ERROR_DBG(("DLDATABASE_GetCampaignNodeFromCampaignDatabase : campaign not found "));
    }

    return campaign;
}

void DLDATABASE_RemoveCampaignNodeFromCampaignDatabase(DL_CAMPAIGN_LIST_NODE** node)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CAMPAIGN_LIST_NODE* prev_campaign_node = NULL;

    if((node != NULL)&&(*node != NULL))
    {
        while(campaign_node != NULL)
        {
            if(campaign_node == *node)
            {
                if(campaign_node == ACTIVE_CAMPAIGN_DB_HEAD)
                {
                    DL_DBG(("DLDATABASE_RemoveCampaignNodeFromCampaignDatabase : first node in the campaign database"));
                    ACTIVE_CAMPAIGN_DB_HEAD =
                                (ACTIVE_CAMPAIGN_DB_HEAD)->next;
                }
                else
                {
                    prev_campaign_node->next = campaign_node->next;
                }
                DLDATABASE_DeleteCampaignNode(node);
                break;
            }

            prev_campaign_node = campaign_node;
            campaign_node = campaign_node->next;
        }

        if(ACTIVE_CAMPAIGN_DB_HEAD == NULL)
        {
            DL_DBG(("DLDATABASE_RemoveCampaignNodeFromCampaignDatabase : campaign database empty"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_RemoveCampaignNodeFromCampaignDatabase : Invalid parameters"));
    }
}

void DLDATABASE_MakeCampaignDatabaseInvalid(void)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    UBYTE asset_index = 0;

    /* Mark all campaigns in database as invalid */
    while(campaign_node != NULL)
    {
        campaign_node->campaign.is_campaign_valid = FALSE;
        for (asset_index = 0; asset_index < campaign_node->campaign.num_assets;asset_index++)
        {
            campaign_node->campaign.asset_list[asset_index]->dl_template = NULL;
        }
        campaign_node = campaign_node->next;
    }
}

void DLDATABASE_RemoveInvalidNodesFromCampaignDatabase(void)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CAMPAIGN_LIST_NODE* next_campaign_node = NULL;

    while(campaign_node != NULL)
    {
        if(campaign_node->campaign.is_campaign_valid == FALSE)
        {
            DL_DBG(("DLDATABASE_RemoveInvalidNodesFromCampaignDatabase : Invalid Campaign Found : ID = 0x%x",
                        campaign_node->campaign.campaign_id));
            next_campaign_node = campaign_node->next;
            DLDATABASE_RemoveCampaignNodeFromCampaignDatabase(&campaign_node);
            campaign_node = next_campaign_node;
        }
        else
        {
            campaign_node = campaign_node->next;
        }
    }
}

/**************************************** Template DATABASE **********************************************/

DL_TEMPLATE_LIST_NODE *DLDATABASE_CreateTempTemplateNode(void)
{
    DL_STATUS status = DL_ERROR;
    DL_TEMPLATE_LIST_NODE* new_template_node = NULL;

    status = DLUTIL_Malloc(sizeof(DL_TEMPLATE_LIST_NODE), (void **)&new_template_node);
    if(status != DL_OK)
    {
        DL_ERROR_DBG(("CreateTempTemplateNode() : Memory_Alloc Failed, status =%d",status));
    }

    return new_template_node;
}

void DLDATABASE_DeleteTemplateNode(DL_TEMPLATE_LIST_NODE** template_node)
{
    UBYTE asset_iterator = 0;
    DL_TEMPLATE* dl_template = NULL;

    if ((template_node != NULL)&&(*template_node != NULL))
    {
        dl_template = &((DL_TEMPLATE_LIST_NODE*)(*template_node))->dl_template;

        for (asset_iterator = 0; asset_iterator < dl_template->num_assets; asset_iterator++)
        {
            dl_template->asset_list[asset_iterator]->num_references--;
            if (dl_template->asset_list[asset_iterator]->num_references == 0)
            {
                DL_DBG(("DLDATABASE_DeleteTemplateNode : deleting unused asset : asset_id = 0x%x",
                                                dl_template->asset_list[asset_iterator]->asset_id));
                DLDATABASE_RemoveAssetNodeFromAssetDatabase(dl_template->asset_list[asset_iterator]);
            }
        }
        DLUTIL_Free((void**)&(dl_template->asset_list));
        DLUTIL_Free((void**)(template_node));
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_DeleteTemplateNode : Invalid parameters"));
    }
}

void DLDATABASE_AddTemplateNodeToTemplateDatabase(DL_TEMPLATE_LIST_NODE* template_node)
{
    if(template_node != NULL)
    {
        /* Add node in the beginning */
        DL_DBG(("DLDATABASE_AddTemplateNodeToTemplateDatabase : tempalte database head = 0x%x",
                    ACTIVE_TEMPLATE_DB_HEAD));

        template_node->next = ACTIVE_TEMPLATE_DB_HEAD;
        ACTIVE_TEMPLATE_DB_HEAD = template_node;
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_AddTemplateNodeToTemplateDatabase : Invalid parameters"));
    }
}

DL_TEMPLATE *DLDATABASE_GetTemplateFromTemplateDatabase(ULONG template_instance_id)
{
    DL_TEMPLATE_LIST_NODE* template_node = ACTIVE_TEMPLATE_DB_HEAD;
    DL_TEMPLATE* dl_template = NULL;

    while(template_node != NULL)
    {
        if((template_node->dl_template.template_instance_id == template_instance_id) && (template_node->dl_template.is_template_valid))
        {
            dl_template = &template_node->dl_template;
            DL_DBG(("DLDATABASE_GetTemplateFromTemplateDatabase : template found = 0x%x",dl_template));
            break;
        }
        template_node = template_node->next;
    }

    if(template_node == NULL)
    {
        DL_ERROR_DBG(("DLDATABASE_GetTemplateFromTemplateDatabase : template not found "));
    }

    return dl_template;
}

void DLDATABASE_RemoveTemplateNodeFromTemplateDatabase(DL_TEMPLATE_LIST_NODE** node)
{
    DL_TEMPLATE_LIST_NODE* template_node = ACTIVE_TEMPLATE_DB_HEAD;
    DL_TEMPLATE_LIST_NODE* prev_template_node = NULL;

    if((node != NULL)&&(*node != NULL))
    {
        while(template_node != NULL)
        {
            if(template_node == *node)
            {
                if(template_node == ACTIVE_TEMPLATE_DB_HEAD)
                {
                    DL_DBG(("DLDATABASE_RemoveTemplateNodeFromTemplateDatabase : first node in the template database"));
                    ACTIVE_TEMPLATE_DB_HEAD = (ACTIVE_TEMPLATE_DB_HEAD)->next;
                }
                else
                {
                    prev_template_node->next = template_node->next;
                }
                DLDATABASE_DeleteTemplateNode(node);
                break;
            }

            prev_template_node = template_node;
            template_node = template_node->next;
        }

        if(ACTIVE_TEMPLATE_DB_HEAD == NULL)
        {
            DL_DBG(("DLDATABASE_RemoveTemplateNodeFromTemplateDatabase : template database empty"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_RemoveTemplateNodeFromTemplateDatabase : Invalid parameters"));
    }
}

void DLDATABASE_MakeTemplateDatabaseInvalid(void)
{
    DL_TEMPLATE_LIST_NODE* template_node = ACTIVE_TEMPLATE_DB_HEAD;

    /* Mark all campaigns in database as invalid */
    while(template_node != NULL)
    {
        template_node->dl_template.is_template_valid = FALSE;
        template_node = template_node->next;
    }
}

void DLDATABASE_RemoveInvalidNodesFromTemplateDatabase(void)
{
    DL_TEMPLATE_LIST_NODE* template_node = ACTIVE_TEMPLATE_DB_HEAD;
    DL_TEMPLATE_LIST_NODE* next_template_node = NULL;

    while(template_node != NULL)
    {
        if(template_node->dl_template.is_template_valid == FALSE)
        {
            DL_DBG(("DLDATABASE_RemoveInvalidNodesFromTemplateDatabase : Invalid Template Found : ID = 0x%x",
                        template_node->dl_template.template_instance_id));
            next_template_node = template_node->next;
            DLDATABASE_RemoveTemplateNodeFromTemplateDatabase(&template_node);
            template_node = next_template_node;
        }
        else
        {
            template_node = template_node->next;
        }
    }
}

/**************************************** ASSET DATABASE **********************************************/

DL_ASSET_LIST_NODE *DLDATABASE_CreateTempAssetNode(ULONG asset_type)
{
    DL_STATUS status = DL_ERROR;
    DL_ASSET_LIST_NODE* new_asset_node = NULL;

    status = DLUTIL_Malloc(sizeof(DL_ASSET_LIST_NODE), (void **)&new_asset_node);

    if(asset_type == DL_ASSET_TYPE_IMAGE)
    {
        status |= DLUTIL_Malloc(sizeof(DL_IMAGE_ASSET), (void **)&(new_asset_node->asset.asset.image_asset));
    }
    else if(asset_type == DL_ASSET_TYPE_TEXT)
    {
        status |= DLUTIL_Malloc(sizeof(DL_TEXT_ASSET), (void **)&(new_asset_node->asset.asset.text_asset));
    }
    else if (asset_type == DL_ASSET_TYPE_VIDEO)
    {
        status |= DLUTIL_Malloc(sizeof(DL_VIDEO_ASSET), (void **)&(new_asset_node->asset.asset.video_asset));
    }

    if(status == DL_OK)
    {
        new_asset_node->asset.asset_type = asset_type;
        new_asset_node->asset.asset_id = DL_INVALID_ASSET_ID;
        new_asset_node->asset.fetch_status = DL_ASSET_FETCH_STATUS_NOT_ACQUIRED;
        new_asset_node->asset.num_references = 0;
        new_asset_node->next = NULL;
    }
    else
    {
        DLUTIL_Free((void **)&(new_asset_node->asset.asset.image_asset));
        DLUTIL_Free((void**)&new_asset_node);
    }
    return new_asset_node;
}

void DLDATABASE_DeleteAssetNode(DL_ASSET_LIST_NODE** asset_node)
{
    DL_ASSET_FETCH_STATUS fetch_status = DL_ASSET_FETCH_STATUS_NOT_ACQUIRED;
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};

    if((asset_node != NULL)&&(*asset_node != NULL))
    {
        fetch_status = ((DL_ASSET_LIST_NODE*)(*asset_node))->asset.fetch_status;

        switch(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset_type)
        {
            case DL_ASSET_TYPE_VIDEO:
                if (fetch_status == DL_ASSET_FETCH_STATUS_ACQUIRED)
                {
#ifndef FEATURE_TMPFS_SUPPORT /*ULive02376961*/
                    strcpy((char*)file_name,(char *)DL_BFS_SCHEMA);
                    strcat((char*)file_name,(char *)DL_BFS_PARTITION);
#else
                    strcpy((char*)file_name,(char *)DL_TMPFS_SCHEMA);
                    strcat((char*)file_name,(char *)g_storage_info.path_name);
#endif /* FEATURE_TMPFS_SUPPORT */
                    strncat((char*)file_name,
                        (char*)(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.video_asset->file_name),
                        (((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.video_asset->file_name_length));
                    DLFILE_OFSDelete(file_name);
                }
                else if (fetch_status == DL_ASSET_FETCH_STATUS_PERSISTED)
                {
                    if (f_active_db_type == DL_DATABASE_TYPE_RESIDENT)
                        strcpy((char*)file_name,(char *)DL_FILE_SCHEMA);
                    else
                        strcpy((char*)file_name,(char *)DL_FFS_SCHEMA);

                    strncat((char*)file_name,
                        (char*)(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.video_asset->file_name),
                        (((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.video_asset->file_name_length));
                    DLPERSIST_DeleteFile(file_name);
                }

                DLUTIL_Free((void **)&(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.video_asset));
                break;

            case DL_ASSET_TYPE_IMAGE:
                if (fetch_status == DL_ASSET_FETCH_STATUS_ACQUIRED)
                {
#ifndef FEATURE_TMPFS_SUPPORT /*ULive02376961*/
                    strcpy((char*)file_name,(char *)DL_BFS_SCHEMA);
                    strcat((char*)file_name,(char *)DL_BFS_PARTITION);
#else
                    strcpy((char*)file_name,(char *)DL_TMPFS_SCHEMA);
                    strcat((char*)file_name,(char *)g_storage_info.path_name);
#endif
                    strncat((char*)file_name,
                        (char*)(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.image_asset->file_name),
                        (((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.image_asset->file_name_length));
                    DLFILE_OFSDelete(file_name);
                }
                else if (fetch_status == DL_ASSET_FETCH_STATUS_PERSISTED)
                {
                    if (f_active_db_type == DL_DATABASE_TYPE_NETWORK)
                        strcpy((char*)file_name,(char *)DL_FFS_SCHEMA);

                    strncat((char*)file_name,
                        (char*)(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.image_asset->file_name),
                        (((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.image_asset->file_name_length));
                    DLPERSIST_DeleteFile(file_name);
                }

                DLUTIL_Free((void **)&(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.image_asset));
                break;

            case DL_ASSET_TYPE_TEXT:
                DLUTIL_Free((void **)&(((DL_ASSET_LIST_NODE*)(*asset_node))->asset.asset.text_asset));
                break;

            default:
                DL_DBG(("DLDATABASE_DeleteAssetNode : Invalid asset type"));
                break;
        }
        DLUTIL_Free((void **)asset_node);
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_DeleteAssetNode : Invalid parameters"));
    }

}

void DLDATABASE_AddAssetNodeToAssetDatabase(DL_ASSET_LIST_NODE* asset_node)
{
    if(asset_node != NULL)
    {
        /* Add node in the beginning of the corresponding asset database */
        switch(asset_node->asset.asset_type)
        {
            case DL_ASSET_TYPE_VIDEO:
                DL_DBG(("DLDATABASE_AddAssetNodeToAssetDatabase : Video asset database head = 0x%x",
                        ACTIVE_VIDEO_ASSET_DB_HEAD));
                asset_node->next = ACTIVE_VIDEO_ASSET_DB_HEAD;
                ACTIVE_VIDEO_ASSET_DB_HEAD = asset_node;
                break;

            case DL_ASSET_TYPE_IMAGE:
                DL_DBG(("DLDATABASE_AddAssetNodeToAssetDatabase : Image asset database head = 0x%x",
                        ACTIVE_IMAGE_ASSET_DB_HEAD));
                asset_node->next = ACTIVE_IMAGE_ASSET_DB_HEAD;
                ACTIVE_IMAGE_ASSET_DB_HEAD = asset_node;
                break;

            case DL_ASSET_TYPE_TEXT:
                DL_DBG(("DLDATABASE_AddAssetNodeToAssetDatabase : Text asset database head = 0x%x",
                        ACTIVE_TEXT_ASSET_DB_HEAD));
                asset_node->next = ACTIVE_TEXT_ASSET_DB_HEAD;
                ACTIVE_TEXT_ASSET_DB_HEAD = asset_node;
                break;

            default:
                DL_DBG(("DLDATABASE_AddAssetNodeToAssetDatabase : Invalid asset type"));
                break;
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_AddAssetNodeToAssetDatabase : Invalid parameters"));
    }

}

DL_ASSET *DLDATABASE_GetAssetFromAssetDatabase(ULONG asset_id)
{
    DL_ASSET_LIST_NODE* temp_asset_node = NULL;
    DL_ASSET_LIST_NODE* asset_database_head = NULL;
    DL_ASSET *asset = NULL;
    ULONG asset_type = DL_ASSET_TYPE_VIDEO;

    while (asset_type <= DL_ASSET_TYPE_TEXT)
    {
        switch(asset_type)
        {
            case DL_ASSET_TYPE_VIDEO:
                asset_database_head = ACTIVE_VIDEO_ASSET_DB_HEAD;
                break;

            case DL_ASSET_TYPE_IMAGE:
                asset_database_head = ACTIVE_IMAGE_ASSET_DB_HEAD;
                break;

            case DL_ASSET_TYPE_TEXT:
                asset_database_head = ACTIVE_TEXT_ASSET_DB_HEAD;
                break;

            default:
                DL_ERROR_DBG(("DLDATABASE_GetAssetNodeFromAssetDatabase : Invalid asset type"));
                break;
        }

        if (asset_database_head != NULL)
        {
            temp_asset_node = asset_database_head;
            while(temp_asset_node != NULL)
            {
                if(temp_asset_node->asset.asset_id == asset_id)
                {
                    asset = &temp_asset_node->asset;
                    DL_DBG(("DLDATABASE_GetAssetNodeFromAssetDatabase : Asset Found"));
                    break;
                }
                temp_asset_node = temp_asset_node->next;
            }
        }

        if (NULL != asset)
        {
            break;
        }

        asset_type++;
    }

    return asset;
}

void DLDATABASE_RemoveAssetNodeFromAssetDatabase(DL_ASSET* asset)
{
    DL_ASSET_LIST_NODE* temp_asset_node = NULL;
    DL_ASSET_LIST_NODE* prev_asset_node = NULL;
    DL_ASSET_LIST_NODE** asset_database_head = NULL;

    if(asset != NULL)
    {
        switch(asset->asset_type)
        {
            case DL_ASSET_TYPE_VIDEO:
                DL_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Asset type Video"));
                asset_database_head = &(ACTIVE_VIDEO_ASSET_DB_HEAD);
                break;

            case DL_ASSET_TYPE_IMAGE:
                DL_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Asset type Image"));
                asset_database_head = &(ACTIVE_IMAGE_ASSET_DB_HEAD);
                break;

            case DL_ASSET_TYPE_TEXT:
                DL_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Asset type Text"));
                asset_database_head = &(ACTIVE_TEXT_ASSET_DB_HEAD);
                break;

            default:
                DL_ERROR_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Invalid asset type"));
                break;
        }

        if (asset_database_head != NULL)
        {
            temp_asset_node = *asset_database_head;
            while(temp_asset_node != NULL)
            {
                if(temp_asset_node->asset.asset_id == asset->asset_id)
                {
                    if(temp_asset_node == *asset_database_head)
                    {
                        *asset_database_head = ((DL_ASSET_LIST_NODE*)(*asset_database_head))->next;
                    }
                    else
                    {
                        prev_asset_node->next = temp_asset_node->next;
                    }
                    DLDATABASE_DeleteAssetNode(&temp_asset_node);
                    break;
                }

                prev_asset_node = temp_asset_node;
                temp_asset_node = temp_asset_node->next;
            }
        }
        else
        {
            DL_ERROR_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Asset Database Empty"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_RemoveAssetNodeFromAssetDatabase : Invalid parameters"));
    }

}

DL_ASSET *DLDATABASE_GetAdAssetByFetchStatus(DL_ASSET_TYPE asset_type, DL_ASSET_FETCH_STATUS fetch_status)
{
    DL_ASSET_LIST_NODE* asset_node = NULL;
    DL_ASSET *asset = NULL;

    switch (asset_type)
    {
        case DL_ASSET_TYPE_VIDEO:
            DL_DBG(("DLDATABASE_GetAdAssetByFetchStatus : Asset type Video"));
            asset_node = ACTIVE_VIDEO_ASSET_DB_HEAD;
            break;

        case DL_ASSET_TYPE_IMAGE:
            DL_DBG(("DLDATABASE_GetAdAssetByFetchStatus : Asset type Image"));
            asset_node = ACTIVE_IMAGE_ASSET_DB_HEAD;
            break;

        case DL_ASSET_TYPE_TEXT:
            DL_DBG(("DLDATABASE_GetAdAssetByFetchStatus : Asset type Text"));
            asset_node = ACTIVE_TEXT_ASSET_DB_HEAD;
            break;

        default:
            DL_ERROR_DBG(("DLDATABASE_GetAdAssetByFetchStatus : Invalid asset type"));
            break;
    }

    while (asset_node != NULL)
    {
        if ((asset_node->asset.asset_type == asset_type) \
            && ((asset_node->asset.fetch_status & fetch_status) == asset_node->asset.fetch_status))
        {
            asset = &asset_node->asset;
            DL_DBG(("DLDATABASE_GetAdAssetByFetchStatus : Asset Found"));
            break;
        }
        asset_node = asset_node->next;
    }

    return asset;
}

DL_ASSET *DLDATABASE_GetPersistableImageAsset(DL_IMAGE_TYPE image_type, DL_ASSET_FETCH_STATUS fetch_status)
{
    DL_ASSET_LIST_NODE* asset_node = NULL;
    DL_ASSET *asset = NULL;

    asset_node = ACTIVE_IMAGE_ASSET_DB_HEAD;

    while(asset_node != NULL)
    {
        if (((image_type == DL_IMAGE_TYPE_ALL) ||
            (asset_node->asset.asset.image_asset->image_type == image_type)) &&
            (asset_node->asset.asset.image_asset->is_persistable == TRUE) &&
            ((asset_node->asset.fetch_status & fetch_status) == asset_node->asset.fetch_status))
        {
            asset = &asset_node->asset;
            DL_DBG(("DLDATABASE_GetPersistableImageAsset : Asset Found"));
            break;
        }
        asset_node = asset_node->next;
    }

    return asset;
}

DL_STATUS DLDATABASE_UpdateAssetInfo(ULONG asset_id, DL_ASSET_FETCH_STATUS fetch_status,
                                                    UBYTE *storage_path)
{
    DL_STATUS status = DL_ERROR;
    DL_ASSET *asset = NULL;

    /* Get the Asset for given Asset ID from Asset Database */
    asset = DLDATABASE_GetAssetFromAssetDatabase(asset_id);
    if (asset != NULL)
    {
       /* Update fetch_status for that asset and copy the path in database */
        asset->fetch_status = fetch_status;

        if (storage_path != NULL)
        {
                    if (asset->asset_type == DL_ASSET_TYPE_VIDEO)
                    {
                asset->asset.video_asset->file_name = storage_path;
                    }
                    else if (asset->asset_type == DL_ASSET_TYPE_IMAGE)
                    {
                asset->asset.image_asset->file_name = storage_path;
            }
        }

        status = DL_OK;
    }

    DL_DBG(("DLDATABASE_UpdateAssetInfo : status = [%d]",status));
    return status;
}

DL_ASSET *DLDATABASE_GetPersistableAsset(_in_ DL_ASSET_TYPE asset_type, _in_ DL_ASSET_FETCH_STATUS fetch_status)
{
    DL_ASSET_LIST_NODE* asset_node = NULL;
    DL_ASSET *asset = NULL;

    if( asset_type == DL_ASSET_TYPE_VIDEO)
    {
        asset_node = ACTIVE_VIDEO_ASSET_DB_HEAD;
    }
    else if( asset_type == DL_ASSET_TYPE_IMAGE)
    {
        asset_node = ACTIVE_IMAGE_ASSET_DB_HEAD;
    }
    else
    {
        asset_node = NULL;
    }

    while(asset_node != NULL)
    {
        if (((asset_node->asset.fetch_status & fetch_status) == asset_node->asset.fetch_status) || \
            (DL_ASSET_FETCH_STATUS_ALL == fetch_status))
        {
            if ((asset_type == DL_ASSET_TYPE_VIDEO) && (NULL != asset_node->asset.asset.video_asset))
            {
                if (asset_node->asset.asset.video_asset->is_persistable == TRUE)
                {
                    asset = &asset_node->asset;
                    DL_DBG(("DLDATABASE_GetPersistableAsset : Video Asset Found"));
                    break;
                }
            }
            else if ((asset_type == DL_ASSET_TYPE_IMAGE) && (NULL != asset_node->asset.asset.image_asset))
            {
                if (asset_node->asset.asset.image_asset->is_persistable == TRUE)
                {
                    asset = &asset_node->asset;
                    DL_DBG(("DLDATABASE_GetPersistableAsset : Image Asset Found"));
                    break;
                }
            }
        }
        asset_node = asset_node->next;
    }

    return asset;
}


/**************************************** PROFILE DATABASE **********************************************/

DL_STATUS DLDATABASE_AddProfileToDatabase(_in_ USHORT profile_id)
{
    DL_STATUS status = DL_ERROR;
    UBYTE profile_index = 0;

    if (profile_id == DL_INVALID_PROFILE_ID)
        return DL_ERROR;

    for (profile_index = 0;
        ((profile_index < DL_MAX_APPLICABLE_PROFILES) &&
            (f_valid_profiles.profile_id[profile_index] != DL_INVALID_PROFILE_ID));
        profile_index++);
    {
        status = DL_OK;
        f_valid_profiles.profile_id[profile_index] = profile_id;
        DL_DBG(("DLDATABASE_AddProfileToDatabase : Profile ID [0x%x] Added",profile_id));
    }
    return status;
}

BOOLEAN DLDATABASE_IsProfileApplicable(ULONG profile_id)
{
    BOOLEAN is_applicable = FALSE;
    UBYTE profile_index = 0;

    for (profile_index = 0;
        ((profile_index < DL_MAX_APPLICABLE_PROFILES) &&
            (f_valid_profiles.profile_id[profile_index] != DL_INVALID_PROFILE_ID));
        profile_index++)
    {
        if(f_valid_profiles.profile_id[profile_index] == profile_id)
        {
            is_applicable = TRUE;
            DL_DBG(("DLDATABASE_IsProfileApplicable : Profile ID Valid"));
        }
    }

    return is_applicable;
}

void DLDATABASE_ResetProfileDatabase(void)
{
    UBYTE profile_index = 0;

    for (profile_index = 0; profile_index < DL_MAX_APPLICABLE_PROFILES; profile_index++)
    {
        f_valid_profiles.profile_id[profile_index] = DL_INVALID_PROFILE_ID;
    }
    DL_DBG(("DLDATABASE_ResetProfileDatabase"));
}

/**************************************** DATABASE SEARCH **********************************************/
DL_STATUS DLDATABASE_GetAdAsset(_in_ USHORT zone_id,_out_ DL_AD_ASSET_INFO* asset_info, _out_ LONG *ad_repeat_time)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN *campaign = NULL;

    DL_DBG(("DLDATABASE_GetAdAsset : zone_id = %d ", zone_id));

    if (asset_info != NULL)
    {
        /* Find a valid asset to be shown in the requested zone */
        campaign = GetNextCampaignToBeShown(zone_id);
        if(campaign != NULL)
        {
            asset_info->zone_id = zone_id;
            status = GetNextAssetToBeShown(campaign, ad_repeat_time, asset_info);
            if (status != DL_OK)
            {
                DL_DBG(("DLDATABASE_GetAdAsset: No asset availabe for zone_id ID = 0x%x",zone_id));
            }
         }
         else
        {
            DL_DBG(("DLDATABASE_GetAdAsset: No campaigns availabe for zone_id ID = 0x%x",zone_id));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_GetAdAsset: Invalid parameters"));
    }

    DL_DBG(("DLDATABASE_GetAdAsset: status[0x%x]", status));
    return status;
}

DL_STATUS DLDATABASE_GetAdAssetByAssetID(_in_ ULONG asset_id,_out_ DL_AD_ASSET_INFO* asset_info)
{
    DL_STATUS status = DL_ERROR;
    DL_ASSET *dl_asset = NULL;

    if(asset_info != NULL)
    {
        DL_DBG(("DLDATABASE_GetAdAssetByAssetID: Asset ID = 0x%x",asset_id));

         dl_asset = DLDATABASE_GetAssetFromAssetDatabase(asset_id);
        if (dl_asset != NULL)
        {
            asset_info->asset_type =dl_asset->asset_type;
            asset_info->asset_id = dl_asset->asset_id;

            if (dl_asset->fetch_status == DL_ASSET_FETCH_STATUS_ACQUIRED)
            {

#ifndef FEATURE_TMPFS_SUPPORT /*ULive02376961*/
                strcpy((char*)asset_info->asset_data.image_asset_path,(char *)DL_BFS_SCHEMA);
                strcat((char*)asset_info->asset_data.image_asset_path,(char *)DL_BFS_PARTITION);
#else
                strcpy((char*)asset_info->asset_data.image_asset_path,(char *)DL_TMPFS_SCHEMA);
                strcat((char*)asset_info->asset_data.image_asset_path,(char *)g_storage_info.path_name);
#endif /* FEATURE_TMPFS_SUPPORT */

            }
            if (dl_asset->fetch_status == DL_ASSET_FETCH_STATUS_PERSISTED)
            {
                if (f_active_db_type == DL_DATABASE_TYPE_RESIDENT)
                    strcpy((char*)asset_info->asset_data.image_asset_path,(char *)DL_FILE_SCHEMA);
                else
                    strcpy((char*)asset_info->asset_data.image_asset_path,(char *)DL_FFS_SCHEMA);
            }

            if (asset_info->asset_type == DL_ASSET_TYPE_IMAGE)
            {
                strncat((char *)asset_info->asset_data.image_asset_path,
                    (char *)dl_asset->asset.image_asset->file_name,
                    dl_asset->asset.image_asset->file_name_length);
                DL_DBG(("DLDATABASE_GetAdAssetByAssetID:image_asset_path [%s]",asset_info->asset_data.image_asset_path));
            }
            else if (asset_info->asset_type == DL_ASSET_TYPE_TEXT)
            {
                DLUTIL_MemCpy(asset_info->asset_data.text_asset_data,
                            dl_asset->asset.text_asset->text,dl_asset->asset.text_asset->text_length);
                DL_DBG(("DLDATABASE_GetAdAssetByAssetID: text_asset_data [%s]",asset_info->asset_data.text_asset_data));
            }
            else if (asset_info->asset_type == DL_ASSET_TYPE_VIDEO)
            {
                strncat((char *)asset_info->asset_data.video_asset_path,
                    (char *)dl_asset->asset.video_asset->file_name,
                    dl_asset->asset.video_asset->file_name_length);
                DL_DBG(("DLDATABASE_GetAdAssetByAssetID:video_asset_path [%s]",asset_info->asset_data.video_asset_path));
            }
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG(("DLDATABASE_GetAdAssetByAssetID: Asset not found"));
        }
    }
    else
    {
        DL_ERROR_DBG(("DLDATABASE_GetAdAssetByAssetID: Invalid parameters"));
    }
    return status;
}

void DLDATABASE_GetNextPopupAdAsset(_in_ USHORT zone_id, _out_ LONG *ad_repeat_time)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CONTEXT_ATTRIBUTE context_attribute = {{0}};
    NDS_TIME *notify_time = NULL;
    NDS_TIME current_time = {0},
             playout_end_time = {0},
             playout_start_time = {0};
    LONG diff = DL_INVALID_TIME;
    DL_STATUS status = DL_ERROR;
    USHORT time_offset = 0;
    BOOLEAN found = FALSE;

    DL_ENTRY_DBG(("DLDATABASE_GetNextPopupAdAsset()"));
    if (ad_repeat_time != NULL)
    {
        DL_DBG(("DLDATABASE_GetNextPopupAdAsset : zone_id [0x%x] ad_repeat_time[0x%x]",zone_id,*ad_repeat_time));

        DLUTIL_GetCurrentTime(&current_time);

        while(campaign_node != NULL)
        {
            if (campaign_node->campaign.campaign_type == DL_CAMPAIGN_POPUP_TYPE)
            {
                status = DLPARSER_GetContextAttributeValue(campaign_node->campaign.campaign_context_node,&context_attribute,DL_CONTEXT_ATTRIBUTE_TYPE_ALL,&found);

                if ((status == DL_OK) && (zone_id == context_attribute.zone_id))
                {
                    /* Current ICMS: Context exp. playout start followed by end Time */
                    playout_end_time.mutc = context_attribute.nds_time.mutc;
                    status = DLPARSER_GetContextAttributeValue(campaign_node->campaign.campaign_context_node,&context_attribute,DL_CONTEXT_ATTRIBUTE_TYPE_TIME,&found);

                    if ((status == DL_OK) && (found))
                    {
                        playout_start_time.mutc = context_attribute.nds_time.mutc;

                        /* Process time is based on Ad started or Not */
                        if (DLUTIL_TimeDiff(&campaign_node->campaign.start_time, &current_time) > 0)
                        {
                            notify_time = &campaign_node->campaign.start_time;
                            time_offset = 0;
                        }
                        else
                        {
                             /* Repeat time added to avoid message flow. i.e.,If asset not acquired */
                            notify_time = &current_time;
                            time_offset = campaign_node->campaign.popup_desc.ad_repeat_time * DL_SECONDS_PER_MINUTE;
                        }

                        /* Check the Playout time */
                        if ((notify_time->mutc >= playout_start_time.mutc) &&
                            (notify_time->mutc < playout_end_time.mutc))
                        {
                            /* Playout:11.00-13.00 Validate:12.00 */
                            context_attribute.nds_time.mjd = notify_time->mjd;
                            context_attribute.nds_time.mutc = notify_time->mutc + time_offset;
                        }
                        else
                        {
                            context_attribute.nds_time.mjd = (playout_start_time.mutc > notify_time->mutc) ?
                                                                notify_time->mjd : notify_time->mjd+1;
                        }

                        if (IsCampaignValid(&context_attribute,&campaign_node->campaign.start_time,&campaign_node->campaign.end_time))
                        {
                            diff = DLUTIL_TimeDiff(&context_attribute.nds_time, &current_time);
                            DL_DBG(("DLDATABASE_GetNextPopupAdAsset: Ad mutc[0x%x] current_mutc[0x%x] ad_repeat_time[0x%x] diff[0x%x] time_offset[%d]",
                                    context_attribute.nds_time.mutc,current_time.mutc,*ad_repeat_time,diff,time_offset));

                            if ((ULONG)*ad_repeat_time > (ULONG)diff)
                            {
                                *ad_repeat_time = diff; /* In Seconds */
                            }
                        }
                    }
                    else
                    {
                        DL_ERROR_DBG(("DLDATABASE_GetNextPopupAdAsset : Playout Time Status[%d]",status));
                    }
                }
                else
                {
                    DL_ERROR_DBG(("DLDATABASE_GetNextPopupAdAsset : Status[%d] Req_zone_id[0x%x] cmp_zone_id[0x%x]",
                                    status,zone_id,context_attribute.zone_id));
                }
            }
            campaign_node = campaign_node->next;
        }
        DL_DBG(("DLDATABASE_GetNextPopupAdAsset(): *ad_repeat_time[0x%x]", *ad_repeat_time));
    }

    DL_EXIT_DBG(("DLDATABASE_GetNextPopupAdAsset()"));
}

static void UpdateZoneCampaignPairList(USHORT zone_id, ULONG campaign_id)
{
    DL_STATUS status    = DL_ERROR;
    BOOLEAN is_new_zone = FALSE;
    DL_CAMPAIGN_ZONE_PAIR_INFO *zone_camp_pair_info = NULL;
    UBYTE zone_index = 0;

    DL_ENTRY_DBG(("UpdateZoneCampaignPairList()"));
    DL_DBG(("UpdateZoneCampaignPairList(): zone_id[%d] campaign_id[%d]", zone_id, campaign_id));

    is_new_zone = isNewZone(zone_id);
    DL_DBG(("UpdateZoneCampaignPairList(): is_new_zone[%d]", is_new_zone));

    if(TRUE == is_new_zone)
    {
        /* reallocating the memory */
        status = DLUTIL_Realloc((void **)&zone_camp_pair_info, (void *) f_zone_camp_pair_info, sizeof(DL_CAMPAIGN_ZONE_PAIR_INFO) * (f_adlist_count + 1));
        DL_DBG(("UpdateZoneCampaignPairList() DLUTIL_Realloc: status[0x%x]", status));

        if(DL_OK == status)
        {
            /* assigning local pointer to global pointer */
            f_zone_camp_pair_info = zone_camp_pair_info;
            /* update the node info */
            f_zone_camp_pair_info[f_adlist_count].zone_id     = zone_id;
            f_zone_camp_pair_info[f_adlist_count].campaign_id = campaign_id;
            /* increament the node count */
            f_adlist_count++;
        }
    }
    else
    {
        /* 
         * Node in the list for the given zone id is already present,
         * find the index and update the campaign id 
        */
        for(zone_index = 0;zone_index < f_adlist_count;zone_index++)
        {
            if(zone_id == f_zone_camp_pair_info[zone_index].zone_id)
            {
                /* update the node info */
                f_zone_camp_pair_info[zone_index].campaign_id = campaign_id;
                DL_DBG(("UpdateZoneCampaignPairList(): zone_index[%d], campaign_id[%d]", zone_index, campaign_id));
                break;
            }
        }
    }

    DL_EXIT_DBG(("UpdateZoneCampaignPairList()"));
}

static BOOLEAN isNewZone(USHORT zone_id)
{
    BOOLEAN is_new_zone = TRUE;
    UBYTE index_i = 0;

    DL_ENTRY_DBG(("isNewZone()"));
    DL_DBG(("isNewZone(): f_adlist_count[%d], zone_id[%d]", f_adlist_count, zone_id));

    for(index_i = 0;index_i < f_adlist_count; index_i++)
    {
        if(f_zone_camp_pair_info[index_i].zone_id == zone_id)
        {
            is_new_zone = FALSE;
            break;
        }
    }
    DL_EXIT_DBG(("isNewZone()"));
    return is_new_zone;
}

static ULONG GetLastShownCampaignForGivenZone(USHORT zone_id)
{
    ULONG campaign_id = DL_INVALID_CAMPAIGN_ID;
    UBYTE index_x     = 0;

    DL_ENTRY_DBG(("GetLastShownCampaignForGivenZone()"));
    DL_DBG(("GetLastShownCampaignForGivenZone(): f_adlist_count[%d], zone_id[%d]", f_adlist_count, zone_id));

    for(index_x = 0; index_x < f_adlist_count; index_x++)
    {
        DL_DBG(("GetLastShownCampaignForGivenZone(): f_zone_camp_pair_info[%d].zone_id[%d]", index_x, f_zone_camp_pair_info[index_x].zone_id));
        if(zone_id == f_zone_camp_pair_info[index_x].zone_id)
        {
            campaign_id = f_zone_camp_pair_info[index_x].campaign_id;
            break;
        }
    }

    DL_DBG(("GetLastShownCampaignForGivenZone(): campaign_id[%d]", campaign_id));
    DL_EXIT_DBG(("GetLastShownCampaignForGivenZone()"));
    return campaign_id;
}

BOOLEAN DLDATABASE_IsCampaignAvailalbe(_in_ USHORT zone_id)
{
    BOOLEAN is_campaign_available = FALSE;
    DL_CAMPAIGN* applicable_campaigns_list[DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE] = {NULL};
    UBYTE num_applicable_campaigns = 0;

    GetApplicableCampaignsList(zone_id,applicable_campaigns_list,&num_applicable_campaigns);

    if(num_applicable_campaigns > 0)
    {
     is_campaign_available = TRUE;
    }

    DL_DBG(("DLDATABASE_IsCampaignAvailalbe : is_campaign_available = %d , zone_id = %d",
	 is_campaign_available, zone_id));

    return is_campaign_available;
}

ULONG DLDATABASE_GetNumOfAdAssets(_in_ USHORT zone_id)
{
    DL_CAMPAIGN *campaign = NULL;
    ULONG num_ads = 0;

    campaign = GetNextCampaignToBeShownInList(zone_id);

    if(campaign != NULL)
    {
        num_ads = GetAcuqiredAssetCount(campaign);
        UpdateZoneCampaignPairList(zone_id, campaign->campaign_id);
    }
    else
    {
        /* If campaign is NULL then no need to create the entry in the f_zone_camp_pair_info list */
        DL_DBG(("DLDATABASE_GetNumOfAdAssets: campaign is NULL"));
    }

    return num_ads;
}

DL_STATUS DLDATABASE_GetAdAssetList(_in_ USHORT zone_id, _in_out_ DL_AD_ASSET_LIST* asset_list)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN *campaign = NULL;   
    UBYTE zone_index = 0;
    ULONG campaign_to_show = DL_INVALID_CAMPAIGN_ID;

    DL_ENTRY_DBG(("DLDATABASE_GetAdAssetList()"));

    campaign_to_show = GetLastShownCampaignForGivenZone(zone_id);

    if(campaign_to_show != DL_INVALID_CAMPAIGN_ID)
    {
        campaign = DLDATABASE_GetCampaignFromCampaignDatabase(campaign_to_show);
        if(campaign != NULL) 
        {
            status = createAdAssetList(zone_id,campaign,asset_list);
        }
    }

    DL_DBG(("DLDATABASE_GetAdAssetList(): status[0x%x]", status));
    DL_EXIT_DBG(("DLDATABASE_GetAdAssetList()"));
    return status;
}

DL_STATUS DLDATABASE_SetAdAssetShowed(_in_ ULONG campaign_id,_in_ ULONG asset_id)
{
    DL_STATUS status = DL_ERROR;
    UBYTE asset_index = 0;
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;

    while(campaign_node != NULL)
    {
        if(campaign_node->campaign.campaign_id == campaign_id)
        {
            for(asset_index = 0; asset_index < campaign_node->campaign.num_assets;asset_index++)
            {
                if(asset_id == campaign_node->campaign.asset_list[asset_index]->dl_asset->asset_id)
                {
                    campaign_node->campaign.asset_list[asset_index]->is_showed = TRUE;
                    status = DL_OK;
                    break;
                }
            }
            break;
        }
        campaign_node = campaign_node->next;
    }
    return status;
}

void DLDATABASE_MakeAssetsPersistableByZoneID(_in_ USHORT zone_id)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CONTEXT_ATTRIBUTE context_attribute = {{0}};
    BOOLEAN found = FALSE;
    UBYTE asset_index = 0;

    while(campaign_node != NULL)
    {
        found = FALSE;
        status = DLPARSER_GetContextAttributeValue(campaign_node->campaign.campaign_context_node,&context_attribute,DL_CONTEXT_ATTRIBUTE_TYPE_ZONE_ID,&found);
        if ((status == DL_OK) && (found == TRUE) && (zone_id == context_attribute.zone_id))
        {
            for(asset_index = 0; asset_index < campaign_node->campaign.num_assets; asset_index++)
            {
                if(campaign_node->campaign.asset_list[asset_index]->dl_asset->asset_type == DL_ASSET_TYPE_IMAGE)
                {
                    campaign_node->campaign.asset_list[asset_index]->dl_asset->asset.image_asset->is_persistable = TRUE;
                    DL_DBG(("DLDATABASE_MakeAssetsPersistableByZoneID :: zone_id = 0x%x \t asset_id = 0x%x",zone_id,campaign_node->campaign.asset_list[asset_index]->dl_asset->asset_id));
                    if(DLPERSIST_GetPersistedIFrameAssetID() == campaign_node->campaign.asset_list[asset_index]->dl_asset->asset_id)
                    {
                        DLDATABASE_UpdateAssetInfo(campaign_node->campaign.asset_list[asset_index]->dl_asset->asset_id,DL_ASSET_FETCH_STATUS_PERSISTED, DL_LEGACY_FFS_IFRAME_URL);
                    }
                }
            }
        }
        campaign_node = campaign_node->next;
    }
}

void DLDATABASE_SetActiveAdDataBaseType(DL_DB_TYPE dl_db_type)
{
    if (dl_db_type < DL_DATABASE_MAX)
    {
        f_active_db_type = dl_db_type;
    }
    DL_DBG(("DLDATABASE_SetActiveAdDataBaseType :: Given db_type[%d] ",dl_db_type));
}

DL_DB_TYPE DLDATABASE_GetActiveAdDataBaseType(void)
{
    DL_DBG(("DLDATABASE_GetActiveAdDataBaseType :: active_db_type[%d] ",f_active_db_type));
    return f_active_db_type;
}

DL_STATUS DLDATABASE_UpdateResidentImageAssetInfo(DL_ASSET_FETCH_STATUS fetch_status)
{
    DL_STATUS dl_status = DL_ERROR;
    DL_ASSET_LIST_NODE *asset_node = ACTIVE_IMAGE_ASSET_DB_HEAD;
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};

    DL_DBG(("DLDATABASE_UpdateResidentImageAssetInfo fetch_status [%d]", fetch_status));
    if (f_active_db_type == DL_DATABASE_TYPE_RESIDENT)
    {
        while (asset_node != NULL)
        {
            if(strstr((char *)asset_node->asset.asset.image_asset->file_name, DL_FILE_SCHEMA) == NULL)
            {
               dl_status = DLDATABASE_UpdateAssetInfo(asset_node->asset.asset_id,
                                    fetch_status, NULL);
            }
            asset_node = asset_node->next;
        }
    }
    DL_DBG(("DLDATABASE_UpdateResidentImageAssetInfo dl_status [%d]", dl_status));
    return dl_status;
}

void DLDATABASE_UpdateTemplateInfoInCampaignDatabase(void)
{
    DL_STATUS status = DL_ERROR;
    DL_TEMPLATE_LIST_NODE* template_node = ACTIVE_TEMPLATE_DB_HEAD;
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    ULONG template_instance_id = 0;
    UBYTE asset_index = 0;

    while (campaign_node !=NULL)
    {
        for (asset_index = 0; asset_index < campaign_node->campaign.num_assets;asset_index++)
        {
            template_node = ACTIVE_TEMPLATE_DB_HEAD;
            while (template_node !=NULL)
            {
                template_instance_id = getTemplateInstanceID(campaign_node->campaign.asset_list[asset_index]->link);
                if (template_node->dl_template.template_instance_id == template_instance_id)
                {
                    DL_DBG(("DLDATABASE_UpdateTemplateInfoInCampaignDatabase : matching template_instance_id %d found", template_instance_id));
                    campaign_node->campaign.asset_list[asset_index]->dl_template = &template_node->dl_template;
                    break;
                }
            template_node = template_node->next;
            }
        }
    campaign_node = campaign_node->next;
    asset_index = 0;
    }
}

static BOOLEAN IsCampaignPersistable(_in_ DL_CAMPAIGN_LIST_NODE* campaign,
                                          _out_ USHORT *campaign_length,
                                          _out_ UBYTE **start_address )
{
    DL_ASSET_TYPE asset_type = DL_ASSET_TYPE_VIDEO;
    USHORT short_data = 0;
    BOOLEAN  persist_campaign=FALSE;

    if(campaign->campaign.asset_list != NULL)
    {
         asset_type = campaign->campaign.asset_list[0]->dl_asset->asset_type;
          if (asset_type == DL_ASSET_TYPE_VIDEO)
          {
              persist_campaign = campaign->campaign.asset_list[0]->dl_asset->asset.video_asset->is_persistable;
          }
          else if (asset_type == DL_ASSET_TYPE_IMAGE)
          {
              persist_campaign = campaign->campaign.asset_list[0]->dl_asset->asset.image_asset->is_persistable;
          }
         
          if (persist_campaign == TRUE)
          {
              DLUTIL_GetShortFromByteArray(campaign->campaign.start_address,&short_data);
              *campaign_length = GET_LAST_THREE_NIBBLES_OF_SHORT(short_data);
              *campaign_length += DL_16_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
              *start_address =campaign->campaign.start_address;
          }
          
    }
    return persist_campaign;
}



DL_STATUS DLDATABASE_PopulatePersistableCampaign(const UBYTE *campaign_data, ULONG campaign_size,
        UBYTE **applicable_campaign_data, ULONG *applicable_campaign_size)
{
    DL_STATUS status = DL_ERROR;
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_ASSET_TYPE asset_type = DL_ASSET_TYPE_VIDEO;
    BOOLEAN persist_campaign = FALSE;
    USHORT campaign_length = 0;
    USHORT short_data = 0;
    UBYTE *start_address=0;

    *applicable_campaign_size = DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;

    if((campaign_data != NULL) && (applicable_campaign_data != NULL) && (applicable_campaign_size != NULL))
    {
        while(campaign_node != NULL)
        {
            persist_campaign = IsCampaignPersistable(campaign_node,&campaign_length,&start_address);
            if (persist_campaign == TRUE)
            {
                *applicable_campaign_size += campaign_length;
            }
           campaign_node = campaign_node->next;
        }

        status = DLUTIL_Malloc(*applicable_campaign_size, (void**)applicable_campaign_data);

        if((DL_OK == status) && (*applicable_campaign_data != NULL))
        {
            DLUTIL_PutCampaignLengthToByteArray((*applicable_campaign_data), *applicable_campaign_size - DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES);
            *applicable_campaign_size = DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES;
            campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;

            while(campaign_node != NULL)
            {
                 persist_campaign=IsCampaignPersistable(campaign_node,&campaign_length,&start_address);
                 if (persist_campaign == TRUE)
                {
                     DLUTIL_MemCpy((*applicable_campaign_data + (*applicable_campaign_size)),
                            start_address,campaign_length);
                    *applicable_campaign_size += campaign_length;
                 }
                 campaign_node = campaign_node->next;
            }
        }
    }

    return status;
}

static DL_CAMPAIGN* GetNextCampaignToBeShownInList(_in_ USHORT zone_id)
{
    DL_CAMPAIGN* applicable_campaigns_list[DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE] = {NULL};
    UBYTE num_applicable_campaigns = 0;
    UBYTE applicable_campaign_index = 0;
    UBYTE asset_index = 0;
    DL_CAMPAIGN* campaign = NULL;
    ULONG last_shown_campaign = DL_INVALID_CAMPAIGN_ID;

    DL_DBG(("GetNextCampaignToBeShownInList for zone_id [0x%x]",zone_id));

    GetApplicableCampaignsList(zone_id,applicable_campaigns_list,&num_applicable_campaigns);

    if(num_applicable_campaigns == 0)
    {
        DL_ERROR_DBG(("GetNextCampaignToBeShownInList : No applicable campaigns for zone_id [0x%x]",zone_id));
    }
    else
    {
        last_shown_campaign = GetLastShownCampaignForGivenZone(zone_id);
        DL_DBG(("GetNextCampaignToBeShownInList last_shown_campaign [%d]", last_shown_campaign));

        for(applicable_campaign_index = 0; (applicable_campaign_index < num_applicable_campaigns); applicable_campaign_index++)
        {
            if(applicable_campaigns_list[applicable_campaign_index] != NULL)
            {
                if(last_shown_campaign == applicable_campaigns_list[applicable_campaign_index]->campaign_id)
                {
                    applicable_campaign_index++;
                    break;
                }
            }
        }

        if(applicable_campaign_index >= num_applicable_campaigns)
        {
            applicable_campaign_index = 0;
        }

        campaign = applicable_campaigns_list[applicable_campaign_index];

        /* Resetting the is_showed flag to FALSE for every asset if all assets are shown */
        if(GetAssetIndexToBeShown(campaign) >= campaign->num_assets)
        {
            for(asset_index = 0; asset_index < campaign->num_assets; asset_index++)
            {
                campaign->asset_list[asset_index]->is_showed = FALSE;
            }
        }
    }
    return campaign;
}

static DL_CAMPAIGN* GetNextCampaignToBeShown(_in_ USHORT zone_id)
{
    DL_CAMPAIGN* applicable_campaigns_list[DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE] = {NULL};
    UBYTE num_applicable_campaigns = 0;
    DL_CAMPAIGN* campaign = NULL;

    DL_DBG(("GetNextCampaignToBeShown for zone_id [0x%x]",zone_id));

    GetApplicableCampaignsList(zone_id,applicable_campaigns_list,&num_applicable_campaigns);

    if(num_applicable_campaigns == 0)
    {
        DL_ERROR_DBG(("GetNextCampaignToBeShown : No applicable campaigns for zone_id [0x%x]",zone_id));
    }
    else
    {
        RemoveShownCampaignsFromCampaignsList(applicable_campaigns_list,&num_applicable_campaigns);
        campaign = FindCampaignWithMinimumAssetsShown(applicable_campaigns_list,num_applicable_campaigns);
    }

    return campaign;
}

static DL_STATUS GetNextAssetToBeShown(_in_ DL_CAMPAIGN* campaign,_out_ LONG *ad_repeat_time,_out_ DL_AD_ASSET_INFO* asset_info)
{
    DL_STATUS status =DL_ERROR;
    UBYTE asset_index = 0;

    if((campaign != NULL) && (asset_info != NULL))
    {
        DL_DBG(("GetNextAssetToBeShown for campaign_id [0x%x]",campaign->campaign_id));

        asset_index = GetAssetIndexToBeShown(campaign);

        if(asset_index < campaign->num_assets)
        {
            /*Asset Found */
            asset_info->campaign_id = campaign->campaign_id;
            status = PopulateAssetInfo(campaign->asset_list[asset_index],asset_info);
            if(status == DL_OK)
            {
                campaign->asset_list[asset_index]->is_showed = TRUE;

                /* Popup Ad seperation */
                if ((campaign->campaign_type == DL_CAMPAIGN_POPUP_TYPE) && (NULL != ad_repeat_time))
                {
                    *ad_repeat_time = campaign->popup_desc.ad_repeat_time * DL_SECONDS_PER_MINUTE;
                    asset_info->duration = campaign->popup_desc.display_duration;
                    DL_DBG(("GetNextAssetToBeShown : *ad_repeat_time[0x%x] duration[%d]",*ad_repeat_time,asset_info->duration));
                }
                DL_DBG(("GetNextAssetToBeShown : Asset Found asset_id = [0x%x]",asset_info->asset_id));
            }
            else
            {
                DL_ERROR_DBG(("GetNextAssetToBeShown : PopulateAssetInfo Failed"));
            }
        }
        else
        {
            DL_DBG(("GetNextAssetToBeShown : All the assets are shown for this campaign"));
        }
    }

    return status;
}

static UBYTE GetAssetIndexToBeShown(DL_CAMPAIGN* campaign)
{
    UBYTE asset_index = 0;
     while(asset_index < campaign->num_assets)
     {
        if(IsAssetAcquired(campaign->asset_list[asset_index],(DL_ASSET_FETCH_STATUS_ACQUIRED|DL_ASSET_FETCH_STATUS_PERSISTED)) && 
           (campaign->asset_list[asset_index]->is_showed == FALSE))
        {
            break;
        }
        asset_index++;
     }
     return asset_index;
}

static void GetApplicableCampaignsList(_in_ USHORT zone_id,_out_ DL_CAMPAIGN** applicable_campaigns_list,
    _out_ UBYTE* num_applicable_campaigns)
{
    DL_CAMPAIGN_LIST_NODE* campaign_node = ACTIVE_CAMPAIGN_DB_HEAD;
    DL_CONTEXT_ATTRIBUTE context_attribute = {{0}};
    UBYTE applicable_campaign_index = 0;

    DL_DBG(("GetApplicableCampaignsList for zone_id [0x%x]",zone_id));

    if((applicable_campaigns_list != NULL)&& (num_applicable_campaigns != NULL))
    {
        context_attribute.zone_id = zone_id;
        GetSTBContextAttribute(&context_attribute);

        while((campaign_node != NULL) && (applicable_campaign_index < DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE))
        {
            DL_DBG(("GetApplicableCampaignsList : campaign ID [0x%x]",campaign_node->campaign.campaign_id));

            DL_DBG(("GetApplicableCampaignsList : campaign_start_time MJD[0x%x] MUTC[0x%x]",
                    campaign_node->campaign.start_time.mjd,campaign_node->campaign.start_time.mutc));
            DL_DBG(("GetApplicableCampaignsList : campaign_end_time   MJD[0x%x] MUTC[0x%x]",
                campaign_node->campaign.end_time.mjd,campaign_node->campaign.end_time.mutc));

            if (IsCampaignValid(&context_attribute,&campaign_node->campaign.start_time,&campaign_node->campaign.end_time) &&
                (GetAcuqiredAssetCount(&campaign_node->campaign) > 0) &&
                IsCampaignApplicable(&campaign_node->campaign,&context_attribute))
            {
                applicable_campaigns_list[applicable_campaign_index] = &campaign_node->campaign;
                applicable_campaign_index++;
                DL_DBG(("GetApplicableCampaignsList campaign added : campaign ID [0x%x]",campaign_node->campaign.campaign_id));
            }
            else
            {
                DL_DBG(("GetApplicableCampaignsList campaign not applicable for the current zone"));
            }
            campaign_node = campaign_node->next;
        }
        *num_applicable_campaigns = applicable_campaign_index;
    }
    else
    {
        DL_DBG(("GetApplicableCampaignsList : Invalid Parameters"));
    }
}

static void RemoveShownCampaignsFromCampaignsList(_in_out_ DL_CAMPAIGN** applicable_campaigns_list,_in_out_ UBYTE* num_applicable_campaigns)
{
    DL_CAMPAIGN* temp_campaign_list[DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE] = {NULL};
    UBYTE applicable_campaign_index = 0;
    UBYTE temp_campaign_index = 0;

    if((applicable_campaigns_list != NULL)&&(num_applicable_campaigns != NULL)&&(*num_applicable_campaigns > 0))
    {
        for(applicable_campaign_index = 0; (applicable_campaign_index < *num_applicable_campaigns); applicable_campaign_index++)
        {
            if(applicable_campaigns_list[applicable_campaign_index] != NULL)
            {
                if(GetAssetIndexToBeShown(applicable_campaigns_list[applicable_campaign_index]) < applicable_campaigns_list[applicable_campaign_index]->num_assets)
                {
                    /* Copy unshowed campaigns to temporary list */
                    temp_campaign_list[temp_campaign_index] = applicable_campaigns_list[applicable_campaign_index];
                    temp_campaign_index++;
                }
            }
        }

        if(temp_campaign_index == 0)
        {
            /* Nothing in Temporary Campaigns list - All Campaigns are shown */
            /* Don't remove all - Reset all campaigns in Applicable Campaign List instead */
            ResetAllShowedCampaigns(applicable_campaigns_list,*num_applicable_campaigns);
        }
        else
        {
            /* Copy Temporary Campaign list to Applicable Campaign List */
            *num_applicable_campaigns = temp_campaign_index;
            for(applicable_campaign_index = 0; applicable_campaign_index < DL_MAX_APPLICABLE_CAMPAIGNS_PER_ZONE; applicable_campaign_index++)
            {
                applicable_campaigns_list[applicable_campaign_index] = temp_campaign_list[applicable_campaign_index];
            }
        }
    }
    else
    {
        DL_DBG(("RemoveShownCampaignsFromCampaignsList : Invalid Parameters"));
    }
}

BOOLEAN IsAssetAcquired(_in_ DL_CAMPAIGN_ASSET_INFO *campaign_asset_info, DL_ASSET_FETCH_STATUS fetch_status)
{
    BOOLEAN is_acquired = FALSE;
    UBYTE template_asset_index = 0;
    DL_ASSET *dl_asset = NULL;
    UBYTE acquired_template_asset_count = 0;

    if(campaign_asset_info != NULL)
    {
        if (((dl_asset = campaign_asset_info->dl_asset) != NULL) && (dl_asset->fetch_status & fetch_status))
        {
            if(campaign_asset_info->dl_template != NULL)
            {
                acquired_template_asset_count = 0;
                for(template_asset_index = 0;template_asset_index < campaign_asset_info->dl_template->num_assets; template_asset_index++)
                {
                    if((campaign_asset_info->dl_template->asset_list != NULL) && (campaign_asset_info->dl_template->asset_list[template_asset_index]->fetch_status & fetch_status))
                    {
                        acquired_template_asset_count++;
                    }
                }

                if(acquired_template_asset_count == campaign_asset_info->dl_template->num_assets)
                {
                    is_acquired = TRUE;
                    DL_DBG(("IsAssetAcquired : TRUE"));
                }
            }
            else
            {
                is_acquired = TRUE;
                DL_DBG(("IsAssetAcquired : dl_template NULL, so mark IsAssetAcquired : TRUE"));
            }
        }
        else
        {
            DL_DBG(("IsAssetAcquired : FALSE"));
        }
    }
    else
    {
        DL_DBG(("IsAssetAcquired : Invalid Parameters"));
    }

    return is_acquired;
}

static UBYTE GetAcuqiredAssetCount(_in_ DL_CAMPAIGN* campaign)
{
    UBYTE num_assets=0;
    UBYTE asset_index = 0;

    if(campaign != NULL && campaign->asset_list != NULL)
    {
        for(asset_index = 0; asset_index < campaign->num_assets; asset_index++)
        {
            if(IsAssetAcquired(campaign->asset_list[asset_index],(DL_ASSET_FETCH_STATUS_ACQUIRED|DL_ASSET_FETCH_STATUS_PERSISTED)))
            {
                num_assets++;
            }
        }
    }
    return num_assets;
}

static BOOLEAN IsCampaignValid(_in_ DL_CONTEXT_ATTRIBUTE *context_attribute,
                                _in_ NDS_TIME *campaign_start_time,_in_ NDS_TIME *campaign_end_time)
{
    NDS_TIME nds_time = {0};
    BOOLEAN isvalid = FALSE;

    if((context_attribute != NULL) && (campaign_start_time != NULL) && (campaign_end_time != NULL))
    {
        if (DLUTIL_GetCurrentTime(&nds_time) != DL_OK)
        {
            /* TDT may not be available always while getting ad info for persisted Ads at boot up...
                    hence skipping validation for Ads at boot up */
            isvalid = TRUE;
            DL_DBG(("IsCampaignValid : TRUE"));
        }
        else if((DLUTIL_TimeDiff(&context_attribute->nds_time,campaign_start_time) >= 0) &&
            (DLUTIL_TimeDiff(&context_attribute->nds_time,campaign_end_time) < 0))
        {
            isvalid = TRUE;
            DL_DBG(("IsCampaignValid : TRUE"));
        }
        else
        {
            DL_DBG(("IsCampaignValid : FALSE"));
        }
    }
    else
    {
       DL_ERROR_DBG(("IsCampaignValid : Invalid Parameters"));
    }

   return isvalid;
}

static BOOLEAN IsCampaignApplicable(_in_ DL_CAMPAIGN* campaign,_in_ DL_CONTEXT_ATTRIBUTE *context_attribute)
{
    DL_CAMPAIGN_CONTEXT_NODE* context_node = NULL;
    BOOLEAN is_campaign_applicable = FALSE;

    if((campaign != NULL) && (context_attribute != NULL))
    {
        context_node = (DL_CAMPAIGN_CONTEXT_NODE*)campaign->campaign_context_node;
        while(context_node != NULL)
        {
            DLPARSER_EvaluateContextExpression(context_node,context_attribute,&is_campaign_applicable);

            if(is_campaign_applicable == TRUE)
            {
                DL_DBG(("IsCampaignApplicable : TRUE"));
                break;
            }
            context_node = context_node->next;
        }
        if(is_campaign_applicable == FALSE)
        {
            DL_DBG(("IsCampaignApplicable : FALSE"));
        }
    }
    else
    {
        DL_ERROR_DBG(("IsCampaignApplicable : Invalid Input parameters "));
    }

    return is_campaign_applicable;
}


static void ResetAllShowedCampaigns(_in_ DL_CAMPAIGN** campaign_list,UBYTE num_of_campaigns)
{
    UBYTE campaign_index = 0;
    UBYTE asset_index = 0;

    for(campaign_index = 0; campaign_index < num_of_campaigns; campaign_index++)
    {
        for(asset_index = 0; asset_index < campaign_list[campaign_index]->num_assets; asset_index++)
        {
            campaign_list[campaign_index]->asset_list[asset_index]->is_showed = FALSE;
        }
    }
}

static DL_CAMPAIGN* FindCampaignWithMinimumAssetsShown(_in_ DL_CAMPAIGN** applicable_campaigns_list,UBYTE num_of_campaigns)
{
    UBYTE applicable_campaign_index = 0;
    UBYTE num_asset_shown = 0;
    UBYTE minimum_asset_shown = 0xFF;
    UBYTE asset_index = 0;
    DL_CAMPAIGN* campaign = NULL;

    for(applicable_campaign_index = 0;applicable_campaign_index < num_of_campaigns;applicable_campaign_index++)
    {
        if(applicable_campaigns_list[applicable_campaign_index] != NULL)
        {
            num_asset_shown = 0;
            for(asset_index = 0; asset_index < applicable_campaigns_list[applicable_campaign_index]->num_assets;asset_index++)
            {
                if(applicable_campaigns_list[applicable_campaign_index]->asset_list[asset_index]->is_showed == TRUE)
                {
                    num_asset_shown++;
                }
            }

            if(minimum_asset_shown > num_asset_shown)
            {
                minimum_asset_shown = num_asset_shown;
                campaign = applicable_campaigns_list[applicable_campaign_index];
            }
        }
    }
    return campaign;
}

static void GetSTBContextAttribute(DL_CONTEXT_ATTRIBUTE *context_attribute)
{
    /* Below API's status depends on stream. Don't check status */
    DLUTIL_GetCurrentDecoderLocator(&context_attribute->srv_loc);
    DLUTIL_GetCurrentEventLocator(&context_attribute->evt_loc);
    DLUTIL_GetCurrentTime (&context_attribute->nds_time);
    DLUTIL_GetEventGenre  (&context_attribute->evt_loc, &context_attribute->event_genre);
    DLUTIL_GetServiceGenre(&context_attribute->srv_loc,
                           &context_attribute->num_of_srv_genre,
                           context_attribute->srv_genre_list);

    DL_DBG(("GetSTBContextAttribute : current_serviceID[0x%x] TSID[0x%x] NWID[0x%x] Event_ID[0x%x] Genre[%d]",
                context_attribute->srv_loc.loc.srv_ref.service_id,
                context_attribute->srv_loc.loc.srv_ref.transport_stream_id,
                context_attribute->srv_loc.loc.srv_ref.original_network_id,
                context_attribute->evt_loc.loc.evt_ref.event_id,
                context_attribute->event_genre));

    DL_DBG(("GetSTBContextAttribute : current_time MJD[0x%x] MUTC[0x%x]",
                context_attribute->nds_time.mjd,
                context_attribute->nds_time.mutc));
}

static DL_STATUS PopulateAssetInfo(DL_CAMPAIGN_ASSET_INFO *campaign_asset_info,DL_AD_ASSET_INFO* asset_info)
{
    DL_STATUS status = DL_ERROR;
    UBYTE link[DL_MAX_LINKAGE_LENGTH] = {0};
    UBYTE * asset_path=NULL;

    if((campaign_asset_info != NULL) && (asset_info != NULL))
    {
        asset_info->asset_type = campaign_asset_info->dl_asset->asset_type;
        asset_info->asset_id = campaign_asset_info->dl_asset->asset_id;

        /* Copy the valid Link */
        if (campaign_asset_info->dl_template != NULL)
        {
            DLUTIL_MemSet(link, 0x0, DL_MAX_LINKAGE_LENGTH);
            status = createTemplateURI(campaign_asset_info->dl_template, campaign_asset_info->link[0], link);
            DLUTIL_MemCpy(asset_info->link, link, DL_MAX_LINKAGE_LENGTH);
        }
        else if (campaign_asset_info->link_length != 0 && campaign_asset_info->link != NULL)
        {
            DLUTIL_MemCpy(asset_info->link, campaign_asset_info->link, campaign_asset_info->link_length);
        }


        DL_DBG(("PopulateAssetInfo Link [%s]",asset_info->link));


        if (asset_info->asset_type != DL_ASSET_TYPE_TEXT)
        {
            if (asset_info->asset_type == DL_ASSET_TYPE_IMAGE )
            {
                asset_path= asset_info->asset_data.image_asset_path;
            
            } else  if (asset_info->asset_type == DL_ASSET_TYPE_VIDEO )
            {
                asset_path= asset_info->asset_data.video_asset_path;
            }
       
            if (campaign_asset_info->dl_asset->fetch_status == DL_ASSET_FETCH_STATUS_ACQUIRED)
            {

               
#ifndef FEATURE_TMPFS_SUPPORT  /*ULive02376961*/
                strcpy((char*)asset_path,(char *)DL_BFS_SCHEMA);
                strcat((char*)asset_path,(char *)DL_BFS_PARTITION);
#else
                strcpy((char*)asset_path,(char *)DL_TMPFS_SCHEMA);
                strcat((char*)asset_path,(char *)g_storage_info.path_name);

#endif /* FEATURE_TMPFS_SUPPORT */
            }
            if (campaign_asset_info->dl_asset->fetch_status == DL_ASSET_FETCH_STATUS_PERSISTED)
            {
                if (f_active_db_type == DL_DATABASE_TYPE_RESIDENT)
                {
                   strcpy((char*)asset_path,(char *)DL_FILE_SCHEMA);
                }
                else
                {
                   strcpy((char*)asset_path,(char *)DL_FFS_SCHEMA);
                  
                }
            }
         }

        if (asset_info->asset_type == DL_ASSET_TYPE_IMAGE)
        {
            strncat((char *)asset_info->asset_data.image_asset_path,
                (char *)campaign_asset_info->dl_asset->asset.image_asset->file_name,
                campaign_asset_info->dl_asset->asset.image_asset->file_name_length);
            DL_DBG(("PopulateAssetInfo:image_asset_path [%s]",asset_info->asset_data.image_asset_path));
        }
        else if (asset_info->asset_type == DL_ASSET_TYPE_TEXT)
        {
            DLUTIL_MemCpy(asset_info->asset_data.text_asset_data,
                campaign_asset_info->dl_asset->asset.text_asset->text,
                campaign_asset_info->dl_asset->asset.text_asset->text_length);
            DL_DBG(("PopulateAssetInfo: text_asset_data [%s]",asset_info->asset_data.text_asset_data));
        }
        else if (asset_info->asset_type == DL_ASSET_TYPE_VIDEO)
        {
            strncat((char *)asset_info->asset_data.video_asset_path,
                (char *)campaign_asset_info->dl_asset->asset.video_asset->file_name,
                campaign_asset_info->dl_asset->asset.video_asset->file_name_length);
            DL_DBG(("PopulateAssetInfo:video_asset_path [%s]",asset_info->asset_data.video_asset_path));
        }
        DL_DBG(("PopulateAssetInfo: Asset ID = 0x%x",campaign_asset_info->dl_asset->asset_id));
        status = DL_OK;
    }
    return status;
}

static DL_STATUS createAdAssetList(USHORT zone_id,DL_CAMPAIGN* campaign,DL_AD_ASSET_LIST* ad_asset_list)
{
    DL_STATUS status =DL_ERROR;
    ULONG current_asset_index = 0;
    ULONG ad_asset_count_showed = 0;
    ULONG ad_asset_count_not_showed = 0;
    ULONG ad_asset_list_index = 0;
    ULONG showed_asset_list_index = 0;
    ULONG total_ad_asset_count = ad_asset_list->ad_asset_list_size;
    DL_AD_ASSET_LIST showed_ad_asset_list  = {0};

    status = DLUTIL_Malloc(total_ad_asset_count * sizeof(DL_AD_ASSET_INFO), (void**)&showed_ad_asset_list.ad_asset_info);
    if(status == DL_OK)
    {
        while(((ad_asset_count_showed + ad_asset_count_not_showed) < total_ad_asset_count) &&
            (current_asset_index < campaign->num_assets))
        {
            if(campaign->asset_list[current_asset_index]->is_showed == TRUE)
            {
                showed_ad_asset_list.ad_asset_info[ad_asset_count_showed].zone_id = zone_id;
                showed_ad_asset_list.ad_asset_info[ad_asset_count_showed].campaign_id = campaign->campaign_id;
                PopulateAssetInfo(campaign->asset_list[current_asset_index],&showed_ad_asset_list.ad_asset_info[ad_asset_count_showed]);
                ad_asset_count_showed++;
            }
            else if(IsAssetAcquired(campaign->asset_list[current_asset_index],(DL_ASSET_FETCH_STATUS_ACQUIRED|DL_ASSET_FETCH_STATUS_PERSISTED)))
            {
                ad_asset_list->ad_asset_info[ad_asset_count_not_showed].zone_id = zone_id;
                ad_asset_list->ad_asset_info[ad_asset_count_not_showed].campaign_id = campaign->campaign_id;
                PopulateAssetInfo(campaign->asset_list[current_asset_index],&ad_asset_list->ad_asset_info[ad_asset_count_not_showed]);
                if(ad_asset_count_not_showed == 0)
                {
                    campaign->asset_list[current_asset_index]->is_showed = TRUE;
                }
                ad_asset_count_not_showed++;
            }
            current_asset_index++;
        }

        if(ad_asset_count_showed > 0)
        {
            for(ad_asset_list_index = ad_asset_count_not_showed,showed_asset_list_index = 0;
                (ad_asset_list_index < total_ad_asset_count) && (showed_asset_list_index < ad_asset_count_showed);
                ad_asset_list_index++,showed_asset_list_index++)
            {
                ad_asset_list->ad_asset_info[ad_asset_list_index] = showed_ad_asset_list.ad_asset_info[showed_asset_list_index];
            }
        }

#ifdef _DEBUG
        for(ad_asset_list_index =0; ad_asset_list_index< total_ad_asset_count; ad_asset_list_index++)
        {
            if(ad_asset_list->ad_asset_info[ad_asset_list_index].asset_type == DL_ASSET_TYPE_IMAGE)
            {
                DL_DBG(("List Index[%d] image_asset_path :: %s",ad_asset_list_index,ad_asset_list->ad_asset_info[ad_asset_list_index].asset_data.image_asset_path));
            }
        }
#endif
        DLUTIL_Free((void**)&showed_ad_asset_list.ad_asset_info);
    }
    return status;
}


static ULONG getTemplateInstanceID(UBYTE* link)
{
    ULONG template_id = 0;

    if(link != NULL)
    {
        if (strstr(link,"template://") != NULL)
        {
            template_id = atoi(link + strlen("template://") + 2);
        }
    }

    DL_DBG(("getTemplateInstanceID : template_id = %d", template_id));
    return template_id;
}

static DL_STATUS createTemplateURI(DL_TEMPLATE* dl_tempalte, UBYTE linkage_type, UBYTE* link)
{
    DL_STATUS status = DL_ERROR;
    UBYTE offset = 2;/*1 byte for linkage type and 1 byte for length*/
    UBYTE asset_index = 0;

    DL_DBG(("createTemplateURI : linkage_type = %d", linkage_type));

    if ((dl_tempalte != NULL) && (link !=NULL))
    {
        link[0] =  linkage_type/*linkage type from campaign linkage descriptor link*/;
        strcpy(link+offset,"template://");
        offset += strlen("template://");

        DL_DBG(("createTemplateURI : dl_tempalte->template_id = %d, dl_tempalte->num_assets = %d",
            dl_tempalte->template_id, dl_tempalte->num_assets));

        offset += sprintf(link+offset, "%lu", dl_tempalte->template_id);

        for (asset_index = 0; asset_index < dl_tempalte->num_assets;asset_index++)
        {
            offset += sprintf(link+offset,":");
            offset += sprintf(link+offset, "%lu", dl_tempalte->asset_list[asset_index]->asset_id);
            /*update link url length in second byte*/
            link[1] = offset-2;
        }
        status = DL_OK;
    }
    return status;
}

#ifdef FEATURE_NGBH_SUPPORT
DL_CAMPAIGN_LIST_NODE *DLDATABASE_GetActiveCampaignList(void)
{
    return ACTIVE_CAMPAIGN_DB_HEAD;
}
#endif

