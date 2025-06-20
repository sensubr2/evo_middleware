/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  one way Recommendation    main                      *
*  File Name           :  recommendations.c                                   *
*  Author              :  Smitha B S                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         : One way recommendation Interfaces                    *
*                                                                             *
*******************************************************************************
 *
******************************************************************************/

#include <string.h>

/* General includes */
#include "systemstring.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemlocator.h"
#include <nds/xstd.h>
#include "systemtime.h"

/*Recommendations Includes */
#include "owrparser.h"
#include "recommendations.h"
#include "owrdatabase.h"

/* Core Includes */
#include "apixdbg.h"

/* Xtv Include */
#include "xtv1_037.h"
#include "device.h"

/* Core Include */
#include "apirtc.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicagen.h"
#include "apiinit.h"
#include "api_ffs.h"
#include "appevent.h"
#include "apievent.h"
#include "apitype.h"
#include "apiusrio.h"
#include "apigui.h"
#include "apiofs.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "content_util.h"
#include "apiofs.h"

/* Engine Include */
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "stream.h"
#include "parental.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "dltypes.h"
#include "dynamiclite.h"

/* For Logger */
#include "appenglog.h"
#include "mhcclient.h"
#include "setypes.h"
#include "seinit.h"

#ifdef FEATURE_ENC
#include "apimdm.h"
#endif
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_ONEWAY_RECOMMENDATIONS_DBG(params)
#else
    #define EPGE_DBG(params)  
#endif

#ifdef RE_DEBUG_BUILD
#undef EPGE_DBG
#define EPGE_DBG(params)                printf params;printf("\n")
#undef EPGE_ERROR_DBG
#define EPGE_ERROR_DBG(params)          printf params;printf("\n")
#endif

#define OWR_RESIDENT_SWIMLANE_FILE_PATH "file:/Swimlane.json"
/** CLIENT NAME is used to register the appengine with Stat Engine to get the notifications*/
#define SE_OWR_CLIENT_NAME "OWR"

static SE_CLIENT_HANDLE f_se_client_handle;


extern STATUS CLIENT_GetRecommendationMHCAppInfo(_out_ void *app_info);

/************************ static functions**************************************************************/
static void SetState(OWR_STATE owr_state);
static STATUS CreateRecommendationDatabase(OWR_DB_TYPE db_type);
static STATUS GetResidentRecommendationMetaData(OWR_SWIMLANE_MODULE *swimlane_module);
static STATUS GetRecommendationMetaData(OWR_SWIMLANE_MODULE *swimlane_module);
static BOOLEAN CompareLanguage(ISO639 language1, ISO639 language2);
static void GetCurrentLanguage(ISO639* lang);
static STATUS OWR_StartRecommendationDataAcquisition(void);
static STATUS OWR_MHCCLIENT_EventHandler( _in_ ULONG  event, _in_ void *payload);
static STATUS HandleAcquisitionInit(ULONG  event, void *payload);
static STATUS HandleVersionChanged(ULONG event, void *payload);
static STATUS HandleMHCModuleAcquire(ULONG event, void *payload);
static STATUS AcquireOWRData(void);
static STATUS RegisterCallback(void);
static void ProcessSECallback(SE_CLIENT_HANDLE handle, ULONG event, void *payload);

/* *********************Global Variables **************************************************************/

static OWR_INFO f_owr_info = {0};

static OWR_SWIMLANE_ITEM_LIST f_swimlane_item_list_cache = {0};

/***********************External **************************************************************/

STATUS OWR_Init(void)
{   
    STATUS status = ERROR;
    
    EPGE_DBG(("OWR_Init: is called"));

    /* Set the OWR state to Init */
    SetState(OWR_STATE_INIT);

    status = RegisterCallback();

    EPGE_DBG(("OWR_Init ... Done status = [%d] ",status));
    return status;
}

STATUS OWR_StartAcquisition(void)
{   
    STATUS status = ERROR;
    
    EPGE_DBG(("OWR_StartAcquisition: is called"));
   
    GetCurrentLanguage(&f_owr_info.current_language);
    ENGAPIVideoguardGetZipCode(f_owr_info.zip_code);
    
    status = CreateRecommendationDatabase(OWR_DATABASE_TYPE_RESIDENT);

    status |= OWR_StartRecommendationDataAcquisition();

    SetState(OWR_STATE_READY);  

    EPGE_DBG(("OWR_StartAcquisition ... Done status = [%d] ",status));
    return status;
}

STATUS OWR_HandleUpdate(OWR_UPDATE_TYPE update_type)
{   
    STATUS status = ERROR;
    BOOLEAN update_flag = FALSE;
    UBYTE zip_code[OWR_MAX_ZIP_CODE_SIZE];
    ULONG payload      = (ULONG)update_type;

    EPGE_DBG(("OWR_HandleUpdate update_type[%d] state[%d]",update_type,f_owr_info.owr_state));

    if (f_owr_info.owr_state == OWR_STATE_READY)
    {   
        switch(update_type)
        {
            case OWR_UPDATE_TYPE_STANDBY:
            case OWR_UPDATE_TYPE_RECOMMENDATION_METADATA:   
            case OWR_UPDATE_TYPE_VIEWING_PATTERN:
            case OWR_UPDATE_TYPE_SUBSCRIPTION_INFO:
            case OWR_UPDATE_TYPE_NIT:
                update_flag = TRUE;
                break;
                
            case OWR_UPDATE_TYPE_ZIPCODE:
                status = ENGAPIVideoguardGetZipCode(zip_code);
                if(status == OK) 
                {               
                    if(memcmp(&zip_code,&f_owr_info.zip_code,OWR_MAX_ZIP_CODE_SIZE) != 0)
                    {
                        APPBASE_MemCpy(&f_owr_info.zip_code, &zip_code, OWR_MAX_ZIP_CODE_SIZE);
                        update_flag = TRUE;
                    }
                }
                break;
                
            default:    
                update_flag = FALSE;
                break;
        }
        
        if(update_flag == TRUE)
        {
            GetCurrentLanguage(&f_owr_info.current_language);
            APISendSelfEvent(AP_EV_MISC_RECOMMENDATION_UPDATE_EVENT, (void *)&payload, sizeof(payload));
        }
        else
        {
            status = OK;
        }
    }
    
    EPGE_DBG(("OWR_HandleUpdate ... state = [%d] status = [%d] update_flag = [%d]",f_owr_info.owr_state,status,update_flag));
    return status;
}

void OWRSetEPGLangauge(ISO639* language)
{
    EPGE_DBG(("OWRSetEPGLangauge"));

    if (NULL != language)
    {
         memcpy((void*)&f_owr_info.current_language, (const void*)language, sizeof(ISO639));
         EPGE_DBG(("OWRSetEPGLangauge  lang[%c%c%c]",
                                f_owr_info.current_language.lang[0], f_owr_info.current_language.lang[1], f_owr_info.current_language.lang[2]));
      
    }
    EPGE_DBG(("OWRSetEPGLangauge"));
}

BOOLEAN ENGAPIIsMinPosterPercentageDownloadedForOWR(void)
{
    BOOLEAN min_posters_dwnlded = TRUE;
#ifdef FEATURE_ENC
    OWR_POSTERS_DOWNLOAD_PROGRESS_INFO dwnld_progress_info = {0};
    USHORT min_dwld_posters = 0;
    USHORT pass_percentage = 0;

    if (CLIENT_GetMinPosterDownloadPercentageForOWR(&pass_percentage) == OK)
    {
        OWRDATABASE_GetPostersDownloadProgressInfo(&dwnld_progress_info);

        EPGE_DBG(("ENGAPIOWRGetNumberofSwimlanes no_of_posters_downloaded %d total_poster_items %d pass_percentage %d",
            dwnld_progress_info.posters_downloaded, dwnld_progress_info.total_posters_requested, pass_percentage));

        if (dwnld_progress_info.total_posters_requested != 0)
        {
            min_dwld_posters = (dwnld_progress_info.total_posters_requested < 4)?
                dwnld_progress_info.total_posters_requested:(pass_percentage*dwnld_progress_info.total_posters_requested)/100;

            EPGE_DBG(("ENGAPIOWRGetNumberofSwimlanes : min_dwld_posters  = %d", min_dwld_posters));

            if (dwnld_progress_info.posters_downloaded < min_dwld_posters)
            {
                EPGE_DBG(("ENGAPIOWRGetNumberofSwimlanes :Insufficient posters downloaded "));
                min_posters_dwnlded =FALSE;
            }
        }
    }
#endif

    return min_posters_dwnlded;
}

ULONG ENGAPIOWRGetNumberofSwimlanes(void)
{
    ULONG count =0;

    EPGE_DBG(("ENGAPIOWRGetNumberofSwimlanes owr_state = %d", f_owr_info.owr_state));

    if(f_owr_info.owr_state == OWR_STATE_READY)
    {
        OWRDATABASE_SetActiveAdDataBaseType(OWR_DATABASE_TYPE_NETWORK);
        count = OWRDATABASE_GetNumberOfSwimlanes();
        if(count == 0)
        {
            OWRDATABASE_SetActiveAdDataBaseType(OWR_DATABASE_TYPE_RESIDENT);
            count=OWRDATABASE_GetNumberOfSwimlanes();
        }
    }
    EPGE_DBG(("ENGAPIOWRGetNumberofSwimlanes count  = [%d]",count));

   return count;
}

STATUS ENGAPIOWRGetSwimlaneList(OWR_SWIMLANE_LIST *swimlane_list)
{
    STATUS status = ERROR;
    ULONG loop=0,title_count=0;
    OWR_SWIMLANE_LIST_NODE* temp_swimlane_node = NULL;
    OWR_SWIMLANE *temp_swimlane ={0};
    ISO639 default_lang= {{'e','n','g'}};

    EPGE_DBG(("ENGAPIOWRGetSwimlaneList "));

    if(swimlane_list != NULL)
    {
          temp_swimlane_node= OWRDATABASE_GetSwimlaneList();

           while(temp_swimlane_node != NULL && loop<=swimlane_list->swimlane_list_size )
            {
                   status = ERROR;
                   temp_swimlane = &temp_swimlane_node->swimlane;

                  if((temp_swimlane->type == OWR_SWIMLANE_TYPE_RECOMMENDATION) ||
                   (temp_swimlane->type == OWR_SWIMLANE_TYPE_PROMOTION && DLAPIIsCampaignAvailalbe(temp_swimlane->swimlane_id) == TRUE))
                  {

                   swimlane_list->swimlane_info[loop].id=temp_swimlane->swimlane_id;
                   swimlane_list->swimlane_info[loop].type=temp_swimlane->type;

                   for(title_count=0;title_count <temp_swimlane->title_count;title_count++)
                   {
                           if(CompareLanguage(f_owr_info.current_language, temp_swimlane->title_list[title_count].langauge))
                           {
                                 strcpy((char*)&swimlane_list->swimlane_info[loop].title,(char*)temp_swimlane->title_list[title_count].title);
                                 APPBASE_MemCpy(swimlane_list->swimlane_info[loop].lang_code.lang,&temp_swimlane->title_list[title_count].langauge,sizeof(ISO639));
                                 status =OK;
                                 break;
                           }  
                    }

                    if(status !=OK)
                    {
                           for(title_count=0;title_count <temp_swimlane->title_count;title_count++)
                           {
                                 if(CompareLanguage(default_lang, temp_swimlane->title_list[title_count].langauge))
                                 {
                                       strcpy((char*)&swimlane_list->swimlane_info[loop].title,(char*)temp_swimlane->title_list[title_count].title);
                                       APPBASE_MemCpy(swimlane_list->swimlane_info[loop].lang_code.lang,&temp_swimlane->title_list[title_count].langauge,sizeof(ISO639));
                                       status =OK;
                                       break;
                                 }  
                          }

                          if(status!=OK)
                          {
                                   title_count=0;
                                   strcpy((char*)&swimlane_list->swimlane_info[loop].title,(char*)temp_swimlane->title_list[title_count].title);
                                   APPBASE_MemCpy(swimlane_list->swimlane_info[loop].lang_code.lang,&temp_swimlane->title_list[title_count].langauge,sizeof(ISO639));
                                   status =OK;
                          }

                    }

                   EPGE_DBG(("order is %d ",temp_swimlane->order));
                   EPGE_DBG(("ENGAPIOWRGetSwimlaneList loop  = [%d] swimlaneid  is %d swimlane_list->swimlane_info[loop].type is %d",loop,swimlane_list->swimlane_info[loop].id,swimlane_list->swimlane_info[loop].type));
                   EPGE_DBG(("ENGAPIOWRGetSwimlaneList loop  = [%d] title %s",loop,swimlane_list->swimlane_info[loop].title));
                   EPGE_DBG(("ENGAPIOWRGetSwimlaneData lang  = [%c%c%c]  title is %s type is %d",swimlane_list->swimlane_info[loop].lang_code.lang[0],swimlane_list->swimlane_info[loop].lang_code.lang[1],swimlane_list->swimlane_info[loop].lang_code.lang[2],
                                                     swimlane_list->swimlane_info[loop].title,swimlane_list->swimlane_info[loop].type));

                             loop++;
                     }
                  temp_swimlane_node = temp_swimlane_node->next;
            }

           swimlane_list->swimlane_list_size =loop;

    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOWRGetSwimlaneList invalid input parameters status is %d",status));
    }

    EPGE_DBG(("ENGAPIOWRGetSwimlaneList  status is %d swimlane_list->swimlane_list_size is %d ",status,swimlane_list->swimlane_list_size ));
    return status;
}

STATUS ENGAPIOWRCreateSwimlaneItemList(OWR_SWIMLANE_ITEM_LIST *swimlane_item_list)
{
    STATUS status = ERROR;
    ULONG item_index = 0,swimlane_item_index = 0 ;
    OWR_SWIMLANE_ITEM *temp_swimlane_item ={0};
    OWR_SWIMLANE *temp_swimlane =NULL;
#ifdef FEATURE_ENC
    API_MDM_POSTER_INFO  poster_info;
    API_MDM_POSTER_PATH_INFO path_info;
#endif
    EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList is  swimlane_item_list->swimlane_id %d",swimlane_item_list->swimlane_id));

     if(swimlane_item_list != NULL)
     {
              if(f_swimlane_item_list_cache.swimlane_id != swimlane_item_list->swimlane_id)
              {
                     f_swimlane_item_list_cache.swimlane_id = swimlane_item_list->swimlane_id;
                     temp_swimlane = OWRDATABASE_GetSwimlane((ULONG)swimlane_item_list->swimlane_id);

                     if(temp_swimlane != NULL)           
                     {
                            EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList is  temp_swimlane->type %d",temp_swimlane->type));

                            if(temp_swimlane->type == OWR_SWIMLANE_TYPE_PROMOTION)
                            {
                                   DL_AD_ASSET_LIST asset_list = {0};
                                   asset_list.ad_asset_list_size = DLAPIGetNumOfAdAssets(swimlane_item_list->swimlane_id);
                                   EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList:DLAPIGetNumOfAdAssets asset_list.ad_asset_list_size %d",asset_list.ad_asset_list_size));

                                   if(asset_list.ad_asset_list_size >0)
                                   {
                                      status = APPBASE_Malloc((sizeof(DL_AD_ASSET_INFO) *  asset_list.ad_asset_list_size),(void **)&asset_list.ad_asset_info);
                                      if(status==0)
                                      {
                                          status = DLAPIGetAdAssetList(swimlane_item_list->swimlane_id,&asset_list);
                                          if(status==OK )
                                          {
                                                  status = APPBASE_Malloc((sizeof(SWIMLANE_ITEM_INFO)*asset_list.ad_asset_list_size),(void **)&f_swimlane_item_list_cache.swimlane_item_info);
                                                  if(status==OK)
                                                 {
                                                        while(item_index < asset_list.ad_asset_list_size)
                                                        {
                                                               DL_AD_ASSET_INFO *temp_ad_info = &asset_list.ad_asset_info[item_index];
                                                                if(temp_ad_info != NULL)
                                                                {
                                                                    DLAPISetAdDisplayStatus(temp_ad_info,DL_ASSET_DISPLAY_STATUS_FINISHED);
                                                                    f_swimlane_item_list_cache.swimlane_item_info[item_index].id=temp_ad_info->asset_id;
                                                                    f_swimlane_item_list_cache.swimlane_item_info[item_index].type=OWR_SWIMLANE_ITEM_TYPE_PROMOTION;
                                                                    f_swimlane_item_list_cache.swimlane_item_info[item_index].campaign_id=temp_ad_info->campaign_id;
                                                                    f_swimlane_item_list_cache.swimlane_item_info[item_index].zone_id=temp_ad_info->zone_id;
                                                                    f_swimlane_item_list_cache.swimlane_item_info[item_index].asset_id=temp_ad_info->asset_id;
                                                                    
                                                                    strcpy((char*)f_swimlane_item_list_cache.swimlane_item_info[item_index].link,(char*)temp_ad_info->link);
                                                                    APPBASE_MemCpy(f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path,temp_ad_info->asset_data.image_asset_path,OWR_MAX_FILENAME_LENGTH);   
                                                                    
                                                                    EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList loop  = [%d] swimlaneitemid  is %d",item_index,f_swimlane_item_list_cache.swimlane_item_info[item_index].id));
                                                                    EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList   swimlaneitem[item_index].link is %s type is %d f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path is %s",f_swimlane_item_list_cache.swimlane_item_info[item_index].link,f_swimlane_item_list_cache.swimlane_item_info[item_index].type,f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path));
                                                                }
                                                                item_index++;
                                                         }
                                                  }
                                                  else
                                                  {
                                                      EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList is  swimlane_item_info malloc is failed status %d",status));
                                                  }
                                                  f_swimlane_item_list_cache.swimlane_item_list_size = item_index;

                                           }
                                           else
                                           {
                                               EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList is  DLAPIGetAdAssetList is failed status %d asset_list.ad_asset_list_size  is %d",status,asset_list.ad_asset_list_size ));
                                           }
                                           APPBASE_Free((void**)&asset_list.ad_asset_info);
               
                                         }
                                        else
                                        {
                                            EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList is  ad_asset_info malloc is failed status %d",status));
                                        }
                                   }
                                   else
                                   {
                                         EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList is  DLAPIGetNumOfAdAssets is failed asset_list.ad_asset_list_size  is %d",asset_list.ad_asset_list_size ));
                                   }
                            }
                            else
                            {               
                                status = APPBASE_Malloc((sizeof(SWIMLANE_ITEM_INFO)*(temp_swimlane->num_valid_swimlane_items)),(void **)&f_swimlane_item_list_cache.swimlane_item_info);
                                if (status==OK)
                                {
                                    while (swimlane_item_index < temp_swimlane->total_swimlane_items)
                                    {
                                         temp_swimlane_item = temp_swimlane->item_list[swimlane_item_index];
                                         if (temp_swimlane_item != NULL)
                                         {
                                             f_swimlane_item_list_cache.swimlane_item_info[item_index].id=temp_swimlane_item->id;
                                             f_swimlane_item_list_cache.swimlane_item_info[item_index].type=temp_swimlane_item->type;
                                             APPBASE_MemCpy(f_swimlane_item_list_cache.swimlane_item_info[item_index].link,temp_swimlane_item->link,OWR_MAX_FILENAME_LENGTH);

                                             EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList srclink=%s\tdestlink=%s\n",temp_swimlane_item->link,f_swimlane_item_list_cache.swimlane_item_info[item_index].link));
                                             APPBASE_MemCpy(&(f_swimlane_item_list_cache.swimlane_item_info[item_index].locator),&( temp_swimlane_item->locator),sizeof(LOCATOR));
#ifdef FEATURE_ENC
                                            if (temp_swimlane_item->poster_module_id !=0)
                                            {
                                                poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
                                                poster_info.type.module_id = temp_swimlane_item->poster_module_id;              
                                            }
                                            else
                                            {
                                                poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_SERVICE_REF;
                                                APPBASE_GetServiceReferenceFromLocator(&temp_swimlane_item->locator,&poster_info.type.service_ref);
                                            }       

                                            if (APIMDMGetPosterStoragePath(&poster_info,&path_info) == OK)
                                            {
                                                APPBASE_MemCpy(f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path,path_info.path, OWR_MAX_FILENAME_LENGTH);  
                                            }
                                            EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList item_index  = [%d] swimlaneid  is %d f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path is %s",item_index,f_swimlane_item_list_cache.swimlane_item_info[item_index].id,f_swimlane_item_list_cache.swimlane_item_info[item_index].image_path));
#endif
                                            EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList   swimlaneitem[item_index].link is %s type is %d f_swimlane_item_list_cache.swimlane_item_info[item_index].locator is [%d,%d,%d] locator type is %d",f_swimlane_item_list_cache.swimlane_item_info[item_index].link,f_swimlane_item_list_cache.swimlane_item_info[item_index].type,
                                            f_swimlane_item_list_cache.swimlane_item_info[item_index].locator.loc.srv_ref.service_id,f_swimlane_item_list_cache.swimlane_item_info[item_index].locator.loc.srv_ref.transport_stream_id,f_swimlane_item_list_cache.swimlane_item_info[item_index].locator.loc.srv_ref.original_network_id,f_swimlane_item_list_cache.swimlane_item_info[item_index].locator.loc_type));
                                            item_index++;
                                         }
                                         swimlane_item_index++;
                                    }
                                    f_swimlane_item_list_cache.swimlane_item_list_size = item_index;
                                }
                                else
                                {
                                    EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList malloc failed swimlane_item_list->swimlane_id %d",  swimlane_item_list->swimlane_id));
            
                                }
                            }           
                     }
                     else
                     {
                         EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList  NO matching swimlane with id  swimlane_item_list->swimlane_id %d",swimlane_item_list->swimlane_id));
         
                     }
              }
              else
              {
                 status=OK;
              }

              if(status==OK)
              {
                  APPBASE_MemCpy(swimlane_item_list,&f_swimlane_item_list_cache,sizeof(OWR_SWIMLANE_ITEM_LIST));
              }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOWRCreateSwimlaneItemList invalid input parameters status is %d f_swimlane_item_list_cache.swimlane_item_list_size is %d",status,f_swimlane_item_list_cache.swimlane_item_list_size));
    }

    EPGE_DBG(("ENGAPIOWRCreateSwimlaneItemList EXIT  swimlane_item_list->swimlane_id %d item_index is %d",swimlane_item_list->swimlane_id,item_index));
    return status;
}

void ENGAPIOWRDestroySwimlaneItemList(ULONG swimlane_id)
{
    EPGE_DBG(("ENGAPIOWRDestroySwimlaneItemList swimlaneid is %d ",swimlane_id));

    if(f_swimlane_item_list_cache.swimlane_id == swimlane_id)
    {
        f_swimlane_item_list_cache.swimlane_id = 0;
        f_swimlane_item_list_cache.swimlane_item_list_size = 0;
        APPBASE_Free((void**)&f_swimlane_item_list_cache.swimlane_item_info);
    }

}

STATUS ENGAPIGetFilteredMostViewedGenres(_in_ UBYTE filter_genre_value,
          _in_ UBYTE include_filter_genre_value, _in_out_ UBYTE *num_items, _out_ UBYTE *genre_list)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIGetFilteredMostViewedGenres"));

    if (genre_list != NULL && num_items != NULL)
    {
        EPGE_DBG(("ENGAPIGetFilteredMostViewedGenres filterGenreValue = %d numItems=%d",filter_genre_value,*num_items));
        status = OWRPARSER_GetMostViewedGenre(filter_genre_value, include_filter_genre_value, num_items, genre_list);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGetFilteredMostViewedGenres invalid input parameters status is %d",status));
    }

    return status;
}

/*------------------------ static Function Definations ----------------------*/
STATUS OWR_HandleRecommendationUpdate(void *payload)
{
    STATUS status = ERROR;
    UBYTE db_type = OWR_DATABASE_TYPE_RESIDENT;
    OWR_UPDATE_TYPE update_type = *((OWR_UPDATE_TYPE *)payload);

    EPGE_DBG(("OWR_HandleRecommendationUpdate, update_type = %d",update_type));
    if (f_owr_info.owr_state == OWR_STATE_READY)
    {
        SetState(OWR_STATE_BUSY); 
        status = OK;

        for (; db_type < OWR_DATABASE_MAX; db_type++)
        {
            status |= CreateRecommendationDatabase(db_type);
        }
        SetState(OWR_STATE_READY);
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
        OWRDATABASE_CreateOWRRCItemsCache(update_type);
#endif
    }
    EPGE_DBG(("OWR_HandleRecommendationUpdate, status = [%d]",status));
    return status;
}

static STATUS CreateRecommendationDatabase(OWR_DB_TYPE owr_db_type)
{
    STATUS           status = ERROR;
    OWR_SWIMLANE_MODULE   swimlane_module  = {0};

    if(owr_db_type > OWR_DATABASE_TYPE_INVALID && owr_db_type < OWR_DATABASE_MAX)
    {
        if(owr_db_type == OWR_DATABASE_TYPE_RESIDENT)
        {
            strcpy((char*)swimlane_module.module_name, (char*)OWR_RESIDENT_SWIMLANE_FILE_PATH);
            status = GetResidentRecommendationMetaData(&swimlane_module);
            EPGE_DBG(("CreateRecommendationDatabase : OWR_DATABASE_TYPE_RESIDENT status = [%d]",status));            
        }
        else if(owr_db_type == OWR_DATABASE_TYPE_NETWORK)
        {
        
#ifdef FEATURE_TMPFS_SUPPORT
            strcpy((char*)swimlane_module.module_name,(char *)APPENG_MHC_TMPFS_SCHEMA);
            strcat((char*)swimlane_module.module_name,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH);
#else   
            strcpy((char*)swimlane_module.module_name,(char *)APPENG_MHC_BFS_SCHEMA);
            strcat((char*)swimlane_module.module_name,(char *)APPENG_MHC_BFS_PARTITION);
#endif
        
            strcat((char *)swimlane_module.module_name,(char *)f_owr_info.current_module.module_name);
            status = GetRecommendationMetaData(&swimlane_module);
            EPGE_DBG(("CreateRecommendationDatabase : OWR_DATABASE_TYPE_NETWORK status = [%d]",status));
        }

        if (status == OK)
        {
           OWRDATABASE_SetActiveAdDataBaseType(owr_db_type);
           EPGE_DBG(("CreateRecommendaitonDatabase swimlane_module->module_size is %d", swimlane_module.module_size));
       
           status = OWRPARSER_ProcessSwimlaneManifest(swimlane_module.module_data,swimlane_module.module_size);
           EPGE_DBG(("CreateRecommendaitonDatabase :parseModule :  status = [%d]", status));
        }

        if ((owr_db_type == OWR_DATABASE_TYPE_NETWORK) && (NULL != swimlane_module.module_data))
        {
            APIFree(swimlane_module.module_data);
            swimlane_module.module_data = NULL;
        }
    }
   return status;      
}

static STATUS GetResidentRecommendationMetaData(OWR_SWIMLANE_MODULE *swimlane_module)
{
    STATUS status                        = OK;

    if(swimlane_module != NULL)
    {
            status = APPBASE_OFSOpenSync((UBYTE *)swimlane_module->module_name, &swimlane_module->module_handle,
                                            &(swimlane_module->module_size), (UBYTE *)"r",
                                          &(swimlane_module->module_data));
            if (status == OK)
           {
              APPBASE_OFSClose(swimlane_module->module_handle);
           }
          else if (status == ERR_OFS_OBJ_NOT_FOUND)
           {
               status = OK;
           }
       
    }

    EPGE_DBG(("GetResidentRecommendationMetaData :  status = [%d] swimlane_module->module_size is %d",status,swimlane_module->module_size));
    return status;
}

static STATUS GetRecommendationMetaData(OWR_SWIMLANE_MODULE *swimlane_module)
{
    STATUS status                        = OK;

    if(swimlane_module != NULL)
    {
        status = APPBASE_OFSOpen(swimlane_module->module_name,&swimlane_module->module_handle,
                        &(swimlane_module->module_size),(UBYTE *)"r");
        if (OK == status)
        {
            swimlane_module->module_data = APIMalloc(swimlane_module->module_size);
            if (swimlane_module->module_data != NULL)
            {
                status |= APPBASE_OFSRead(swimlane_module->module_handle,swimlane_module->module_data,&swimlane_module->module_size);
            }
            else
            {
               status = ERROR;  
               EPGE_ERROR_DBG(("GetRecommendationMetaData : Malloc Failed size[%u]",swimlane_module->module_size));
            }
            status |= APPBASE_OFSClose(swimlane_module->module_handle);
        }       
    }

    EPGE_DBG(("GetResidentRecommendationMetaData :  status = [%d] swimlane_module->module_size is %d",status,swimlane_module->module_size));
    return status;
}

static BOOLEAN CompareLanguage(_in_ ISO639 language1, _in_ ISO639 language2)
{
    ULONG  counter = 0;
    BOOLEAN is_same = TRUE;

    EPGE_DBG(("CompareLanguage()"));

    for (counter = 0; counter < sizeof(ISO639); counter++)
    {
        if (language1.lang[counter] != language2.lang[counter])
        {
            is_same = FALSE;
            break;
        }
    }

   EPGE_DBG(("CompareLanguage :: comparison result = %d",is_same));
   return is_same;
}

static void GetCurrentLanguage(_out_ ISO639* lang)
{
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    if (lang != NULL)
    {
        if (OK == STORAGE_API_GetGeneralSettings(&general_settings))
        {
            memcpy((void*)lang, (const void*)&general_settings.box_language, sizeof(ISO639));
            EPGE_DBG(("GetCurrentLanguage : STORAGE_API_GetGeneralSettings lang[%c%c%c]",
                                lang->lang[0], lang->lang[1], lang->lang[2]));
        }
        else
        {
            EPGE_ERROR_DBG(("GetCurrentLanguage : STORAGE_API_GetGeneralSettings Failed"));
        }
    }
}

static void SetState(OWR_STATE owr_state)
{
    if (f_owr_info.owr_state != owr_state)
    {
        switch(owr_state)
        {
              case OWR_STATE_INIT:
              f_owr_info.owr_state = owr_state;
              break;
  
              case OWR_STATE_BUSY:
              if (f_owr_info.owr_state != OWR_STATE_INIT)
              {
                f_owr_info.owr_state = owr_state;
              }
              break;

             case OWR_STATE_READY:
              f_owr_info.owr_state = owr_state;
              break;
        }

    }

    EPGE_DBG(("SetState : owr_state = [%d]", owr_state));
}

/*Registering the Callback function with SDBM to get the event notifications*/
static STATUS RegisterCallback(void)
{
    STATUS status = ERROR;
    SE_CLIENT_PARAMS client_params = {{0}};

    client_params.callback = (SE_CALLBACKFUNC)ProcessSECallback ;
    strcpy((char*)client_params.name, (const char*) SE_OWR_CLIENT_NAME) ;

    status = SEINIT_AddClient(&client_params, &f_se_client_handle);
    EPGE_DBG(("RegisterCallback::status[%d] ", status));

    return status;
}

/** Processing the SE event and do selfposting to appengine**/
static void ProcessSECallback(SE_CLIENT_HANDLE handle, ULONG event, void *payload)
{
    EPGE_DBG(("ProcessSECallback:event[%ld]",event));

    switch (event)
    {
        case EVENT_SE_VIEWING_PATTERN_READY:
            if(f_owr_info.owr_state == OWR_STATE_INIT)
            {
                APISendSelfEvent(AP_EV_MISC_RECOMMENDATION_START_EVENT, (void *)&payload, sizeof(payload));
            }
            else
            {
                OWR_HandleUpdate(OWR_UPDATE_TYPE_VIEWING_PATTERN);
            }
            break;

        case EVENT_SE_VIEWING_PATTERN_UPDATED:          
            OWR_HandleUpdate(OWR_UPDATE_TYPE_VIEWING_PATTERN);
            break;

        default:
            EPGE_DBG(("ProcessSECallback :: Default::event[%ld]",event));
            break;
     }

}

/************************************************ MHC Client START**********************************************************/
static STATUS OWR_StartRecommendationDataAcquisition(void)
{
    STATUS status = ERROR;
    
    APPENG_MHC_APP_INFO mhc_info = {0};

    status = CLIENT_GetRecommendationMHCAppInfo(&mhc_info);

    if (status == OK)
    {
        mhc_info.listener = (APPENG_MHC_CLIENT_LISTENER)OWR_MHCCLIENT_EventHandler;
        status = MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_RECOMMENDATION,&mhc_info);
        
        if (status == OK)
        {
            status = MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_RECOMMENDATION);
        }
    }

    return status;
}

static STATUS OWR_MHCCLIENT_EventHandler( _in_ ULONG  event, _in_ void *payload)
{
    STATUS status = ERROR;
    
     switch(event) {

         case AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED:
             status = HandleAcquisitionInit(event,payload);
             break;
    
         case AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED:
             status = HandleVersionChanged(event,payload);
             break;
    
         case AP_EV_MHC_CLIENT_MODULE_ACQUIRE:
             status = HandleMHCModuleAcquire(event,payload);
             break;      
     }
     
     return status;

}

static STATUS HandleAcquisitionInit(ULONG  event, void *payload)
{   
    STATUS status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;
    
    EPGE_DBG(("HandleAcquisitionInit, event = [0x%x]",event));
    if((session_payload != NULL) && (session_payload->request_status == TRUE))
    {
        EPGE_DBG(("HandleAcquisitionInit : request_status [%d] client_id = [0x%x]",
                                session_payload->request_status,session_payload->client_id));

        status = AcquireOWRData();  
        EPGE_DBG(("HandleAcquisitionInit AcquireOWRData status is %d ",status));
    }
    else
    {
        SetState(OWR_STATE_READY);
        status = OK;
    }

    EPGE_DBG(("HandleAcquisitionInit, status = [%d]",status));
    EPGE_EXIT_DBG(("HandleAcquisitionInit"));

    return status;
}

static STATUS HandleVersionChanged(ULONG event, void *payload)
{
    STATUS status = ERROR;
    
    EPGE_ENTRY_DBG(("HandleVersionChanged"));

    status = AcquireOWRData();

    EPGE_EXIT_DBG(("HandleVersionChanged"));
    return status;
}

static STATUS HandleMHCModuleAcquire(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;
    
    EPGE_DBG(("HandleMHCModuleAcquire"));

    if(module_payload != NULL)
    {
        if(module_payload->handle == f_owr_info.current_module.module_handle)
        {
            if (module_payload->request_status == TRUE && module_payload->data != NULL)
            {
                status = OWR_HandleUpdate(OWR_UPDATE_TYPE_RECOMMENDATION_METADATA);
                MHCCLIENT_DeleteModule(APPENG_MHC_CLIENT_RECOMMENDATION,module_payload->handle);
            }
            else
            {
                EPGE_ERROR_DBG(("HandleMHCModuleAcquire Module Acquisition Failed for module name: %s",
                                f_owr_info.current_module.module_name));
                AcquireOWRData();
            }

        }
    }

    EPGE_EXIT_DBG(("HandleMHCModuleAcquire"));
    return status;
}

static STATUS AcquireOWRData(void)
{
    STATUS status = ERROR;
    USHORT total_module_info_count = 0;
    APPENG_MHC_MODULE_INFO mhc_module_info = {0};
    OWR_SWIMLANE_MODULE   swimlane_module  = {0};

    EPGE_ENTRY_DBG(("AcquireOWRData"));

    /* Get the module info all the modules */
    status = MHCCLIENT_GetModuleInfo(APPENG_MHC_CLIENT_RECOMMENDATION, 0, 1,
                        &total_module_info_count, &mhc_module_info);
    if (status == OK)
    {
#ifdef FEATURE_TMPFS_SUPPORT
        strcpy((char*)swimlane_module.module_name,(char *)APPENG_MHC_TMPFS_SCHEMA);
        strcat((char*)swimlane_module.module_name,(char *)APPENG_MHC_DEFAULT_TMPFS_PATH);
#else   
        strcpy((char*)swimlane_module.module_name,(char *)APPENG_MHC_BFS_SCHEMA);
        strcat((char*)swimlane_module.module_name,(char *)APPENG_MHC_BFS_PARTITION);
#endif
        strcat((char *)swimlane_module.module_name,(char *)f_owr_info.current_module.module_name);
        APPBASE_OFSDelete(swimlane_module.module_name);
        memset(&f_owr_info.current_module,0,sizeof(OWR_SWIMLANE_MODULE));

        strcpy((char*)f_owr_info.current_module.module_name,(char*)mhc_module_info.module_name);

        EPGE_DBG(("AcquireOWRData module_name =%s\tsize=%d\tversion=%d",mhc_module_info.module_name,mhc_module_info.size,mhc_module_info.version));
        status = MHCCLIENT_AcquireModule(APPENG_MHC_CLIENT_RECOMMENDATION,
                                            f_owr_info.current_module.module_name,
                                             &f_owr_info.current_module.module_handle);
    }

    EPGE_EXIT_DBG(("AcquireOWRData status is %d",status));
    return status;
}


void OWR_GetDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    OWR_POSTERS_DOWNLOAD_PROGRESS_INFO dwnld_progress_info = {0};

    OWR_DB_TYPE db_type = OWRDATABASE_GetActiveAdDataBaseType();
    if (OWR_DATABASE_TYPE_INVALID != db_type)
    {
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size, "no_swimlanes %d\n", ENGAPIOWRGetNumberofSwimlanes());
        OWRDATABASE_GetPostersDownloadProgressInfo(&dwnld_progress_info);
        snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size, "Posters downloaded %d/%d\n",
            dwnld_progress_info.posters_downloaded, dwnld_progress_info.total_posters_requested);
    }

    return;
}
/************************************************ MHC Client END  **********************************************************/

