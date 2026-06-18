/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                              *
*  Project Name             :  AppEngine                                       *
*  Task/Module Name         : Parser interface for Recommendation engine Module*
*  File Name                :  owrparser.c                                     *
*  Author                   :  Smitha B S                                      *
*  Originated               :                                                  *
*                                                                              *
*  Description              :   Parser interface for Recommendation engine Module*
*                                                                                *
*******************************************************************************
*                                                                                *
*  Last Modification  (Ref. PVCS for Modification History)                       *
*  -------------------------------------------------------                       * 
*                                                                                *
******************************************************************************/
/* General Includes */


#include <time.h>
#include "type.h"
#include "device.h"

#include<stdio.h> 
#include <string.h> 

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apicagen.h"
#include "apisvm.h"
#include "appevent.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisienq.h"
#include "apigui.h"
#include "locator.h"

/*One way Recommendations Includes */
#include "owrparser.h"
#include "recommendations.h"
#include "owrdatabase.h"
/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* System util includes for JSON functionalities */
#include "systemutil_ctx.h"
#include "systemutil_json.h"

/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "seinit.h"

#include "sdbm.h"
#include "memcfg.h"

#include "caservicemapping.h"
#include "appbase.h"
#include "dvbsim.h"

/* For Logger */
#include "appenglog.h"

#define MEM_ALLOC_FN                APIMalloc
#define MEM_FREE_FN                 APIFree

static SYSTEMUTIL_CTX_Context  recommendations_sysutil_context = NULL;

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

extern SDBM_CLIENT_HANDLE SDBMAdapter_GetHandle(void);
extern STATUS CLIENT_GetOWRDVBServiceFilterMask(_out_ ULONG *servicemask);

/*------------------------ Static Declarations ----------------------*/

static ULONG f_MVGIndex=0;
static OWR_PARSER_INFO f_owr_parser_info;


static STATUS GetMVCChannelList(void);
static STATUS GetMVGChannelList(void);
static STATUS GetRCGenreList(void);
static STATUS HandleAttributePreprocess(OWR_EXPRESSION_OPERAND* operand1,OWR_EXPRESSION_OPERAND* operand2);
static STATUS preprocessAttribute(OWR_EXPRESSION_OPERAND* attr_operand,OWR_EXPRESSION_OPERAND* operand);
static STATUS EvaluateExpression(UBYTE *expression ,BOOLEAN *is_valid, UBYTE exp_length);
static void GetApplicableService( OWR_EXPRESSION_OPERAND * attr_operand,  OWR_PARSER_INFO *parser_info , OWR_EXPRESSION_OPERAND * operand);
static ULONG GetApplicableGenre(OWR_PARSER_INFO *parser_info, OWR_EXPRESSION_OPERAND* operand);

static STATUS PushExpressionOperand(OWR_EXPRESSION_STACK *expression_stack,
                                               OWR_EXPRESSION_OPERAND* operand);
static STATUS PopExpressionOperand(OWR_EXPRESSION_STACK *expression_stack,
                                            OWR_EXPRESSION_OPERAND* operand);
static STATUS PerformOperation(OWR_EXPRESSION_STACK *expression_stack, UBYTE operator);
static STATUS ParserInit(void);
static STATUS ParserUnInit(void);
static BOOLEAN ProcessMVGItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item);
static BOOLEAN ProcessRecommendationChannelItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item);
static BOOLEAN ProcessMVCItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item);
static STATUS ProcessSwimlane(SYSTEMUTIL_JSON_Item root_obj , ULONG data_length, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node);
static STATUS ProcessSwimlaneData(SYSTEMUTIL_JSON_Item root_obj , ULONG data_length, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node);
static STATUS DecodeStringParam( SYSTEMUTIL_JSON_Item   json_object,  const char  *name,  UBYTE **string_param);
static STATUS ParseSwimlaneManifest( UBYTE* file_data,  ULONG file_size);
static BOOLEAN ProcessTarget(SYSTEMUTIL_JSON_Item   root_obj, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node);
static STATUS ProcessSwimlaneItemData( SYSTEMUTIL_JSON_Item   root_obj , OWR_SWIMLANE_LIST_NODE*  new_swimlane_node,OWR_SWIMLANE_ITEM*** swimlane_item_list);
static STATUS DecodeIntegerParam(SYSTEMUTIL_JSON_Item  json_object,const char *name,ULONG *integer_param);
static STATUS UpdateLink(SERVICE_REF *service_ref, UBYTE *link);
static STATUS ValidateChanSub( LOCATOR *service_locator,BOOLEAN *is_subscribed, OWR_SWIMLANE_SUBSCRIPTION_STATUS sub_status);
static void  UpdateMVGSwimlaneTitle( UBYTE *title);
static STATUS getRandomIndexList(USHORT *random_index_list, USHORT max_index);

/*********************************External******************************/
STATUS OWRPARSER_ProcessSwimlaneManifest( UBYTE* file_data,  ULONG file_size)
{
     STATUS status = ERROR;
     if((file_data != NULL)&&(file_size != 0))
     {
          status = ParserInit();
          EPGE_DBG(("OWRPARSER_ProcessSwimlaneManifest file size is %d, status = %d", file_size, status));
     
          if(status == OK)
          {
                OWRDATABASE_MakeSwimlaneDatabaseInvalid();
                OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase();

                OWRDATABASE_MakeSwimlaneItemDatabaseInvalid();
                status = ParseSwimlaneManifest(file_data,file_size);
                EPGE_DBG(("OWRPARSER_ProcessSwimlaneManifest :parseModule :  status = [%d]", status));
                OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount();
                EPGE_DBG(("OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount "));
                OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase();
          }
        
          status = ParserUnInit();
     }
     return status;
}

void OWRPARSER_GetDiagnosticsData(UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    UBYTE index =0;

   snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"%d",
                       f_owr_parser_info.mvc_chan_list.count);
    for(index=0;index<f_owr_parser_info.mvc_chan_list.count;index++)
    {
         snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"-%d",
                       f_owr_parser_info.mvc_chan_list.service_ref[index].service_id);
    
    }
  snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"\n%d",
                       OWR_MAX_MVG_GENRE);
    for(index=0;index<OWR_MAX_MVG_GENRE;index++)
    {
          snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"-%d %d",
                   f_owr_parser_info.mvg_chan_list[index].genre.genre_list[0],f_owr_parser_info.mvg_chan_list[index].genre.genre_list[1]);
    
    }

  snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"\n%d",
                        f_owr_parser_info.rc_genre_list.genre_count);
    for(index=0;index<f_owr_parser_info.rc_genre_list.genre_count;index++)
    {
          snprintf((char*)(diaginfo_buffer+strlen((char*)diaginfo_buffer)),buffer_size,"-%d",
                  f_owr_parser_info.rc_genre_list.rc_genre [index]);
    
    }

}

STATUS OWRPARSER_GetMostViewedGenre(UBYTE   genre_value, UBYTE include_filter_genre_value,
               UBYTE *genre_count, UBYTE *mvg_genre_list)
{
    STATUS status = ERROR;
    USHORT start_index = 0;
    USHORT num_items = 0;
    SE_SERVICE_GENRE_RECORD *se_genre_list = NULL;
    SE_LIST_PARAM se_list_param = {0,0,0,0,0};
    USHORT counter_max_mv_genre = 0;
    UBYTE counter = 0;

    EPGE_DBG(("OWRPARSER_GetMostViewedGenre: called include_filter_genre_value = %d",include_filter_genre_value));

    se_list_param.list_type = (include_filter_genre_value == TRUE)?MOST_VIEWED_SERVICE_GENRE_HIERARCHY:MOST_VIEWED_SERVICE_GENRE;
    se_list_param.sort_order = DESCENDING;
    se_list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
    se_list_param.filter = NON_RADIO_CHANNELS;
    num_items = OWR_MAX_MVG_GENRE_COMBINATION;

    EPGE_DBG(("OWRPARSER_GetMostViewedGenre:num_items is %d genre_value:%d genre_count:%d",num_items,genre_value,*genre_count));

    se_genre_list = (SE_SERVICE_GENRE_RECORD *)APIMalloc(OWR_MAX_MVG_GENRE_COMBINATION * sizeof(SE_SERVICE_GENRE_RECORD));

    if (NULL != se_genre_list)
    {
        APPBASE_MemSet (se_genre_list, 0, OWR_MAX_MVG_GENRE_COMBINATION * sizeof(SE_SERVICE_GENRE_RECORD));

        status = SEQUERYAPI_GetList(&se_list_param, start_index, &num_items, (void*)se_genre_list);

        EPGE_DBG(("OWRPARSER_GetMostViewedGenre: SEQUERYAPI_GetList() returns status [%d] and num_items [%d] ", status, num_items));

        if(status == OK)
        {
            for( counter_max_mv_genre = 0; counter_max_mv_genre < num_items &&  counter < *genre_count ; counter_max_mv_genre++ )
            {
                /*If include_filter_genre_value is true,
                  give the most viewed SubGenres were genre values equal or greater then passed genre_value*/
                if(include_filter_genre_value == TRUE && ( se_genre_list[counter_max_mv_genre].srv_genres[0] >= genre_value ) )
                {
                    /* LANGUAGE CASE */
                    EPGE_DBG(("OWRPARSER_GetMostViewedGenre genre = %d sub_genre = %d",
                        se_genre_list[counter_max_mv_genre].srv_genres[0],se_genre_list[counter_max_mv_genre].srv_genres[1]));

                    mvg_genre_list[counter] = se_genre_list[counter_max_mv_genre].srv_genres[1];
                    counter ++;
                }
                /*If include_filter_genre_value is false, give most viewed Genres other than input genre value */
                else if (include_filter_genre_value == FALSE && ( se_genre_list[counter_max_mv_genre].srv_genres[0] < genre_value ) )
                {
                    /* CATEGORY CASE */
                    EPGE_DBG(("OWRPARSER_GetMostViewedGenre genre = %d", se_genre_list[counter_max_mv_genre].srv_genres[0]));
                    mvg_genre_list[counter] = se_genre_list[counter_max_mv_genre].srv_genres[0];
                    counter ++;
                }
            }
        }
        *genre_count = counter;
        APIFree(se_genre_list);
        se_genre_list = NULL;
    }

    return status;
}

/*******************************Static Functions****************************************************************/

static STATUS ParseSwimlaneManifest( UBYTE* file_data,  ULONG file_size)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item    root_obj = NULL;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    USHORT total_swimlane;   
    USHORT swimlane_index;
    OWR_SWIMLANE_LIST_NODE*  new_swimlane_node = NULL;

    if((file_data != NULL)&&(file_size != 0))
    {
        EPGE_DBG(("ParseSwimlaneManifest file_size is %d",file_size));

        if (NULL == recommendations_sysutil_context)
        {
            /* Create once and don't destory */
            SYSTEMUTIL_CTX_ContextCreate(&recommendations_sysutil_context,
            (SYSTEMUTIL_CTX_AllocMemFunc)MEM_ALLOC_FN,
            (SYSTEMUTIL_CTX_FreeMemFunc) MEM_FREE_FN,
            NULL,
            NULL);
        }
        
        if(recommendations_sysutil_context !=NULL)
        {
            root_obj = SYSTEMUTIL_JSON_Parse((const char*)file_data,recommendations_sysutil_context);
            if (NULL != root_obj)
            {
                json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "swimlanes");
                if (NULL != json_obj)
                {        
                    get_type = SYSTEMUTIL_JSON_Item_GetType(json_obj);
                    if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
                    {
                        EPGE_DBG(("ParseSwimlaneManifest:Got a swimlane  array object !"));

                        total_swimlane = SYSTEMUTIL_JSON_Array_GetSize(json_obj);
                        EPGE_DBG(("ParseSwimlaneManifest: totalswimlane[%d] ", total_swimlane));

                        if(total_swimlane > 0)
                        {
                            for(swimlane_index = 0; swimlane_index < total_swimlane; swimlane_index++)
                            {
                                new_swimlane_node = OWRDATABASE_CreateTempSwimlaneNode();
                                if(new_swimlane_node != NULL)
                                {
                                    array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj, swimlane_index);
                                    
                                    status = ProcessSwimlane(array_obj,file_size,new_swimlane_node);
                                    EPGE_DBG(("ParseSwimlaneManifest : ProcessSwimlane status %d",status));
                                    if(status == OK)
                                    {
                                        OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase(new_swimlane_node);
                                    }
                                    else
                                    {
                                        OWRDATABASE_DeleteSwimlaneNode(&new_swimlane_node);
                                    }
                                }
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("ParseSwimlaneManifest no swimlanes found"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ParseSwimlaneManifest:swimlane is not a ARRAY object !"));  
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ParseSwimlaneManifest matching is not found for swimlanes"));
                }
                SYSTEMUTIL_JSON_Item_Delete(root_obj);
                root_obj = NULL;
            }
            else
            {
                 EPGE_ERROR_DBG(("ParseSwimlaneManifest Parsing of jason root obj failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ParseSwimlaneManifest  recommendations_sysutil_context is failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ParseSwimlaneManifest : Invalid Input parameters file_data[0x%x], file_size[%d]",file_data,file_size));
    }
    
    EPGE_DBG(("ParseSwimlaneManifest : status = [%d]",status));
    return status;
}

static STATUS ParserUnInit(void)
{
    STATUS status = OK;

    f_MVGIndex = 0;
  
    EPGE_DBG(("ParserUnInit : status = [%d]",status));
    return status;
}

static STATUS ParserInit(void)
{
    STATUS status = ERROR;
    
    f_MVGIndex = 0;
    APPBASE_MemSet((void *)&f_owr_parser_info, 0,sizeof(OWR_PARSER_INFO));
    status = ENGAPIVideoguardGetZipCode(f_owr_parser_info.zip_code);
  
    if (status != OK)
    {
        APPBASE_MemSet((void *)&f_owr_parser_info.zip_code, 0,OWR_MAX_ZIP_CODE_SIZE);
        EPGE_ERROR_DBG(("ParserInit : Not able to Read Zip Code from Card"));
    }
    else
    {
         EPGE_DBG(("ParserInit : f_owr_parser_info.zip_code [%c%c%c%c%c%c%c%c]",
                    f_owr_parser_info.zip_code[0],f_owr_parser_info.zip_code[1],
                    f_owr_parser_info.zip_code[2],f_owr_parser_info.zip_code[3],
                    f_owr_parser_info.zip_code[4],f_owr_parser_info.zip_code[5],
                    f_owr_parser_info.zip_code[6],f_owr_parser_info.zip_code[7]));
    }

    status  |= GetMVCChannelList();
    status  |= GetMVGChannelList();
    status  |= GetRCGenreList();

    EPGE_DBG(("ParserInit : status = [%d]",status));
    return status;
}

static STATUS GetRCGenreList(void)
{
    STATUS status=ERROR;
    USHORT start_index = 0;
    USHORT num_items = 0;
    SE_SERVICE_GENRE_RECORD se_genre_list[OWR_MAX_MVG_SERVICES] = {{{0},0,0}};
    SE_LIST_PARAM se_list_param = {0,0,0,0,0};
    USHORT genre_count = 0;

    EPGE_DBG(("GetRCGenreList: called"));

    se_list_param.list_type = MOST_VIEWED_SERVICE_GENRE;
    se_list_param.sort_order = DESCENDING;
    se_list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
    se_list_param.filter = NON_RADIO_CHANNELS;
    start_index = 0;
    num_items=OWR_MAX_RC_GENRE;

    EPGE_DBG(("GetRCGenreList:num_items is %d ",num_items));

    status = SEQUERYAPI_GetList(&se_list_param, start_index, &num_items, (void*)se_genre_list);
    EPGE_DBG(("GetRCGenreList: SEQUERYAPI_GetList() returns status [%d] and num_items [%d] ", status, num_items));

    if (status == OK)
    {
         EPGE_DBG(("GetRCGenreList: Sorted Service List: "));
          for (genre_count = 0; genre_count < num_items; genre_count++)
         {
 
             f_owr_parser_info.rc_genre_list.rc_genre [genre_count] = se_genre_list[genre_count].srv_genres[0];
             EPGE_DBG(("GetRCGenreList:genre_count %d. Indiviual genre: [%d]",genre_count+1, f_owr_parser_info.rc_genre_list.rc_genre [genre_count]));
 
         }
         f_owr_parser_info.rc_genre_list.genre_count = genre_count;
     }
    else
    {
        EPGE_ERROR_DBG(("GetRCGenreList: SEQUERYAPI_GetList() is failed status is %d",status));
    }

    EPGE_DBG(("GetRCGenreList() returns status [%d] and f_owr_parser_info.genre_count  [%d]", status,  f_owr_parser_info.rc_genre_list.genre_count  ));
    return status;
}

static STATUS  GetMVGChannelList(void)
{
    SDBM_FILTERED_LIST filtered_list = {0};
    EPG_SERVICE_LIST_FILTER filter = {0};
    DVB_SERVICE_INFO serv_info ={0};
    LIST_SORT_CRITERIA sort_criteria;
    USHORT *cache_index = NULL;

    USHORT index,chan_index=0,random_index = 0;
    STATUS status = ERROR;
    USHORT start_index = 0;
    USHORT num_items = 0,size=0;
    SE_SERVICE_GENRE_RECORD *se_genre_list = NULL;
    SE_LIST_PARAM se_list_param = {0,0,0,0,0};
    USHORT genre_count = 0;
    USHORT *random_index_list = NULL;

    EPGE_DBG(("GetMVGChannelList: called"));

    se_list_param.list_type = MOST_VIEWED_SERVICE_GENRE_HIERARCHY;
    se_list_param.sort_order = DESCENDING;
    se_list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
    se_list_param.filter = NON_RADIO_CHANNELS;
    start_index = 0;
    num_items = OWR_MAX_MVG_GENRE;

    EPGE_DBG(("GetMVGChannelList:num_items is %d ",num_items));

    se_genre_list = (SE_SERVICE_GENRE_RECORD *)APIMalloc(OWR_MAX_MVG_SERVICES * sizeof(SE_SERVICE_GENRE_RECORD));
    if (NULL != se_genre_list)
    {
        APPBASE_MemSet (se_genre_list,0,OWR_MAX_MVG_SERVICES);
        status = SEQUERYAPI_GetList(&se_list_param, start_index, &num_items, (void*)se_genre_list);
        EPGE_DBG(("GetMVGChannelList: SEQUERYAPI_GetList() returns status [%d] and num_items [%d] ", status, num_items));

        if(status == OK)
        {
            for (genre_count = 0; genre_count < OWR_MAX_MVG_GENRE && genre_count < num_items; genre_count++)
            {
                cache_index = (USHORT *)APIMalloc(OWR_MAX_MVG_SERVICES * sizeof(USHORT));
                if (NULL != cache_index)
                {
                    APPBASE_MemSet (cache_index,0,OWR_MAX_MVG_SERVICES);
                    filtered_list.cache_index = cache_index;
                    filtered_list.num_services = OWR_MAX_MVG_SERVICES;

                    CLIENT_GetOWRDVBServiceFilterMask(&filter.serv_type_mask);
                    EPGE_DBG(("GetMVGChannelList:CLIENT_GetDVBServiceFilterMask status is %d filter.serv_type_mask is %x",status,filter.serv_type_mask));

                    f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list_size = 0;
                    for(size = 0;size < MAX_GENRE_HIERARCHY;size++)
                    {
                        f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[size] = 0;
                        if(se_genre_list[genre_count].srv_genres[size]!= 0)
                        {
                            f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[size]=se_genre_list[genre_count].srv_genres[size];
                            f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list_size++;
                        }
                    }
                    APPBASE_MemSet(&(filter.service_genre_info),0,sizeof(DVB_SERVICE_GENRE_INFO));
                    APPBASE_MemCpy(&(filter.service_genre_info),&(f_owr_parser_info.mvg_chan_list[genre_count].genre),sizeof(DVB_SERVICE_GENRE_INFO));
                    EPGE_DBG(("GetMVGChannelList:filter.service_genre_info.genre_list_size is %d   filter.service_genre_info.genre_list[0] is %d  filter.service_genre_info.genre_list[1] is %d",filter.service_genre_info.genre_list_size, filter.service_genre_info.genre_list[0], filter.service_genre_info.genre_list[1]));
                    EPGE_DBG(("GetMVGChannelList:f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list_size is %d  f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[0] is %d  f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[1] is %d",f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list_size, f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[0],f_owr_parser_info.mvg_chan_list[genre_count].genre.genre_list[1]));

                    if(filter.service_genre_info.genre_list_size != 0)
                    {
                        filter.service_genre_info.exclude=FALSE;
                        filter.service_genre_info.match_all=TRUE;
                        filter.filter_mask = DVB_SERVICE_FILTER_MASK_SERVICE_CATEGORY | DVB_SERVICE_FILTER_MASK_SERVICE_TYPE;//0x41;

                        sort_criteria.type=LIST_SORT_TYPE_CHANNEL_NUMBER;
                        sort_criteria.order=LIST_SORT_ORDER_ASCENDING;

                        status=SDBM_API_CreateFilteredList ((SDBM_CLIENT_HANDLE)SDBMAdapter_GetHandle(),&filtered_list, &filter, &sort_criteria, SDBM_BATDB);
                        EPGE_DBG(("\r\n Maximum number of filtered services %d status is %d    filter.filter_mask is %x", filtered_list.num_services,status,filter.filter_mask));
                        random_index_list = (USHORT *)APIMalloc(OWR_MAX_MVG_SERVICES * sizeof(USHORT));
                        if (NULL != random_index_list)
                        {
                            APPBASE_MemSet (random_index_list,0,OWR_MAX_MVG_SERVICES);
                            getRandomIndexList(random_index_list,filtered_list.num_services);

                            for (index = 0,chan_index = 0;index < filtered_list.num_services; index++)
                            {
                                random_index = random_index_list[index];

                                EPGE_DBG( ("\r\n Filtered BAT Index at random_index: %d is %d genre_count is %d",random_index, filtered_list.cache_index[random_index],genre_count));
                                status=SDBM_API_GetDvbServiceInfoByIndex(&serv_info,filtered_list.cache_index[random_index], SDBM_BATDB);

                                if(status == OK)
                                {
                                    EPGE_DBG(("SDBM_API_GetDvbServiceInfoByIndex pseudo channel number is %d",serv_info.pseudo_ch));

                                    f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].service_id = (USHORT) serv_info.serv_ref.service_id;
                                    f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].transport_stream_id = (USHORT) serv_info.serv_ref.transport_stream_id;
                                    f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].original_network_id = (USHORT) serv_info.serv_ref.original_network_id;

                                    EPGE_DBG(("GetMVGChannelList index %d. Svc Ref: [%d, %d, %d]",chan_index,f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].service_id,
                                    f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].transport_stream_id,
                                    f_owr_parser_info.mvg_chan_list[genre_count].service_ref[chan_index].original_network_id));
                                    chan_index++;
                                }
                            }
                            f_owr_parser_info.mvg_chan_list[genre_count].count = chan_index;
                            EPGE_DBG(("f_owr_parser_info.mvg_list.count is %d",f_owr_parser_info.mvg_chan_list[genre_count].count));
                            APIFree(random_index_list);
                            random_index_list = NULL;
                        }
                        else
                        {
                            status = ERROR;
                            EPGE_ERROR_DBG(("GetMVGChannelList: malloc of random_index_list() is failed returns status [%d] ", status));
                        }
                    }
                    APIFree(cache_index);
                    cache_index = NULL;
                    APPBASE_MemSet (&filtered_list,0,sizeof(SDBM_FILTERED_LIST));
                }
                else
                {
                    status = ERROR;
                    EPGE_ERROR_DBG(("GetMVGChannelList: malloc of cache_index() is failed returns status [%d] ", status));
                }
            }
            APIFree(se_genre_list);
            se_genre_list = NULL;
        }
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("GetMVGChannelList: malloc of se_genre_list() is failed returns status [%d] ", status));
    }

    EPGE_DBG(("GetMVGChannelList : return status = [%d]",status));
    return status;
}

static STATUS getRandomIndexList(USHORT *random_index_list, USHORT max_index)
{
    STATUS status = ERROR;
    ULONG curr_time_long = 0,curr_day_date = 0;
    ANSI_TIME curr_time_ansi_tm = {0};
    UBYTE refresh_duraiton = MVG_REFRESH_WINDOW;
    USHORT index = 0,temp_index=0, random_value = 0, list_increment_counter = 0;

    EPGE_DBG(("getRandomIndexList refresh_duraiton=%d \t max_index=%d",refresh_duraiton,max_index));

    if(random_index_list!=NULL)
    {
        memset(random_index_list,0,sizeof(USHORT)*OWR_MAX_MVG_SERVICES);
      
        status = ENGAPIAppBaseGetCurrentLocalTimeAsLong(&curr_time_long);            

        status |= ENGAPIAppBaseConvertAnsiTimeToAnsiTM(curr_time_long,&curr_time_ansi_tm);                  

        if((status == OK) && (refresh_duraiton > 0) && (max_index > 0))
        {
            /*
                Get the increment counter value based on the current date and refresh duraiton.
                Incremnet counter values changes after every refresh duration.
                i.e. if the refresh duration is 3 days, then increment counter value changes on the dates 1,4,7,10... etc.
            */
            curr_day_date = curr_time_ansi_tm.tm_mday;
            list_increment_counter = (curr_day_date / refresh_duraiton);
            if(curr_day_date % refresh_duraiton)        
            {
                list_increment_counter += 1;        
            }

            /*
                Get the non repeating random indexes using the increment counter 
            */
            while(index < max_index)
            {
                random_value = random_value + list_increment_counter;
                if(random_value > max_index)
                {
                    random_value %= max_index;
                    if(random_value == 0)
                    {
                        random_value = max_index;
                    }
                }
            
                for(temp_index=0;temp_index<index;temp_index++)
                {
                    if(random_index_list[temp_index]==random_value-1)            
                    {
                        break;
                    }
                }

                if(temp_index==index)
                {
                    random_index_list[index] = random_value-1;
                    EPGE_DBG(("random_index_list[%d] is %d",index,random_index_list[index]));
                    index++;
                }
                else
                {
                    random_value--;
                }
            }           
        }
        else
        {
            while(index < max_index)
            {
                random_index_list[index] = index;
                index++;
            }
            status = OK;
        }
    }
    return status;
}

static STATUS GetMVCChannelList(void)
{
    STATUS status = ERROR;
    SE_LIST_PARAM se_list_param = {0,0,0,0,0};
    USHORT start_index = 0;
    USHORT num_items = 0;
    USHORT mvc_count = 0,owr_mvc_count = 0;
    SE_SERVICE_RECORD se_svc_list[OWR_MAX_MVC_SERVICES] = {{{0},0,0,0}};
    BOOLEAN ch_found = FALSE;
    LOCATOR locator = {0};
    USHORT srv_index = 0;
    SERVICE_TYPE service_type = 0;
    SERVICE_TYPE_MASK service_mask = SERV_TYPE_MASK_UNKNOWN;
    ULONG serv_type_mask = 0;

    se_list_param.list_type = FAOURITE_CHANNEL;
    se_list_param.sort_order = DESCENDING;
    se_list_param.sort_type = SE_LIST_SORT_TYPE_RANK;
    se_list_param.filter = NON_RADIO_CHANNELS;

    start_index = 0;
    num_items = OWR_MAX_MVC_SERVICES;

    EPGE_DBG(("GetMVCChannelList:num_items is %d ",num_items));

    status = SEQUERYAPI_GetList(&se_list_param, start_index, &num_items, (void*)se_svc_list);
    EPGE_DBG(("GetMVCChannelList: SEQUERYAPI_GetList() returns status [%d] and num_items [%d] ", status, num_items));

    if ((status == OK) && ( f_owr_parser_info.mvc_chan_list.service_ref != NULL))
    {
        EPGE_DBG(("GetMVCChannelList: Sorted Service List: "));

        for (mvc_count = 0,owr_mvc_count=0; ((mvc_count < OWR_MAX_MVC_SERVICES )&& (mvc_count < num_items)); mvc_count++)
        {
            locator.loc_type=LOCATOR_TYPE_DVB_SERVICE;
            APPBASE_MemCpy(&(locator.loc.srv_ref),&se_svc_list[mvc_count].serv_ref,sizeof(SERVICE_REF));
            status = SDBM_API_IsServiceRefIsInDb((SDBM_CLIENT_HANDLE)SDBMAdapter_GetHandle(),&locator,&ch_found,&srv_index,SDBM_BATDB);

            if((status == OK) && (ch_found == TRUE))
            {
                ENGAPIDvbSimGetServiceType(&locator,&service_type);
                service_mask = DVBSIM_ServTypeMaskFromServType(service_type);
                CLIENT_GetOWRDVBServiceFilterMask(&serv_type_mask);
                EPGE_DBG(("GetMVCChannelList:CLIENT_GetOWRDVBServiceFilterMask serv_type_mask is %x",serv_type_mask));
                EPGE_DBG(("GetMVCChannelList: service_mask = [0x%x] service_type is [0x%x] ",service_mask,service_type));

                if ((service_mask & serv_type_mask) == service_mask)
                {
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].service_id =
                    (USHORT) se_svc_list[mvc_count].serv_ref.service_id;
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].transport_stream_id =
                    (USHORT) se_svc_list[mvc_count].serv_ref.transport_stream_id;
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].original_network_id =
                    (USHORT) se_svc_list[mvc_count].serv_ref.original_network_id;

                    EPGE_DBG(("GetMVCChannelList:mvc_count %d. owr_mvc_count %d. Svc Ref: [%d, %d, %d]",
                    mvc_count, owr_mvc_count,
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].service_id,
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].transport_stream_id,
                    f_owr_parser_info.mvc_chan_list.service_ref[owr_mvc_count].original_network_id));
                    owr_mvc_count++;
                }
            }
        }
        f_owr_parser_info.mvc_chan_list.count = owr_mvc_count;
     }
    else
    {
        EPGE_ERROR_DBG(("GetMVCChannelList: No Memory!mvc_svc_list is NULL. :("));
        status = ERROR;
    }

    EPGE_DBG(("GetMVCChannelList() returns status [%d] and  f_owr_parser_info.mvc_chan_list.count  [%d]", status,  f_owr_parser_info.mvc_chan_list.count ));
    return status;
}

static STATUS DecodeIntegerParam(SYSTEMUTIL_JSON_Item  json_object,
                                                              const char            *name,
                                                              ULONG                *integer_param)
{
    STATUS status = ERROR;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, name);

    if (json_object != NULL)
    {
        status = OK;
        *integer_param = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_object);
    }

    EPGE_DBG(("DecodeIntegerParam: status[%d]", status));
    return status;
}

static STATUS DecodeStringParam( SYSTEMUTIL_JSON_Item   json_object,
                                                              const char             *name,
                                                              UBYTE                 **string_param)
{
    STATUS  status = ERROR;
    UBYTE   *json_string = NULL;
    USHORT  str_len = 0;

    json_object = SYSTEMUTIL_JSON_Object_GetItem(json_object, name);

    if (json_object != NULL)
    {
        json_string = (UBYTE *)SYSTEMUTIL_JSON_Item_GetString(json_object);

        if (NULL != json_string)
        {
            EPGE_DBG(("DecodeStringParam: json_string[%s]", json_string));
            APIStrLen(json_string, &str_len);
            *string_param = APIMalloc(str_len * sizeof(UBYTE)); 
              if (NULL != *string_param)
              {
                  status = OK;
                  APIStrnCpy(*string_param, json_string, str_len);
                  EPGE_DBG(("DecodeStringParam: name[%s] *string_param[%s] len[%d]",name, *string_param, str_len));
              }
        }

    }
    else
    {
        EPGE_ERROR_DBG(("DecodeStringParam: tag[%s] not present", name));
    }

    EPGE_DBG(("DecodeStringParam: status[%d]", status));
    return status;
}

static STATUS ProcessSwimlane(SYSTEMUTIL_JSON_Item root_obj , ULONG data_length, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node)
{
    STATUS status = ERROR;
   
    if((root_obj != NULL) && (data_length != 0) && (new_swimlane_node != NULL))
    {
        EPGE_DBG(("ProcessSwimlane:called root_obj is %d ",root_obj));

        status = ProcessSwimlaneData(root_obj,data_length,new_swimlane_node);
        if(status == OK)
        {
            if(new_swimlane_node->swimlane.type == OWR_SWIMLANE_TYPE_PROMOTION) 
            {
                EPGE_DBG(("ProcessSwimlane : swimlane is valid"));
                new_swimlane_node->swimlane.is_swimlane_valid = TRUE;
                status=OK;
            }
            else
            {
                status = ProcessSwimlaneItemData(root_obj,new_swimlane_node,&new_swimlane_node->swimlane.item_list);

                if(new_swimlane_node->swimlane.num_valid_swimlane_items > 0)
                {                                                     
                    EPGE_DBG(("ProcessSwimlane : swimlane is valid new_swimlane_node->swimlane.num_valid_swimlane_items is %d",new_swimlane_node->swimlane.num_valid_swimlane_items));
                    new_swimlane_node->swimlane.is_swimlane_valid = TRUE;
                    status = OK;
                }
                else
                {
                    EPGE_DBG(("ProcessSwimlane : NO matching swimlane items in the given swimlane"));
                    status = ERROR;
                }
            }
        }
        else
        {   
            EPGE_ERROR_DBG(("ProcessSwimlane : ProcessSwimlaneData status is %d", status));
        }
    }
    else
    {   
        EPGE_ERROR_DBG(("ProcessSwimlane : Invalid Input parameters "));
    }
    
    EPGE_DBG(("ProcessSwimlane : exit status is %d",status));
    return status;
}

static STATUS ProcessSwimlaneData(SYSTEMUTIL_JSON_Item root_obj , ULONG data_length, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    UBYTE title_index;
    OWR_SWIMLANE_TYPE swimlane_type;
    UBYTE *temp_lang = NULL; 
    UBYTE *temp_title = NULL;  
    BOOLEAN is_valid = FALSE;

    if((root_obj != NULL) && (data_length != 0) && (new_swimlane_node != NULL))
    {
        EPGE_DBG(("ProcessSwimlaneData:called root_obj is %d ",root_obj));

        json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "type");
        if (json_obj != NULL)
        {
            swimlane_type = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
            EPGE_DBG(("ProcessSwimlaneData :swimlanetype is %d", swimlane_type));
            
            if(swimlane_type > OWR_SWIMLANE_TYPE_INVALID && swimlane_type < OWR_SWIMLANE_TYPE_MAX)
            {    
                is_valid = ProcessTarget(root_obj,new_swimlane_node);
                EPGE_DBG(("ProcessSwimlaneData:is_valid is %d",is_valid));
                if(is_valid == TRUE)
                {
                    new_swimlane_node->swimlane.type=swimlane_type;
                    EPGE_DBG(("ProcessSwimlaneData type is %d \n", new_swimlane_node->swimlane.type));

                    json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj,"id");
                    if(NULL != json_obj)
                    {
                        new_swimlane_node->swimlane.swimlane_id = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
                        EPGE_DBG(("swimlaneid is %d",new_swimlane_node->swimlane.swimlane_id ));
                        
                        json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj,"version");
                        if(NULL != json_obj)
                        {
                            new_swimlane_node->swimlane.version= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
                            EPGE_DBG(("ProcessSwimlaneData version is %d",new_swimlane_node->swimlane.version));

                            json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj,"order");
                            if(NULL != json_obj)
                            {     
                                   new_swimlane_node->swimlane.order= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
                                   EPGE_DBG(("order is %d \n", new_swimlane_node->swimlane.order));
                                   if(new_swimlane_node->swimlane.order != 0)
                                  {
                                      json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "names");
                                      if (NULL != json_obj)
                                      {
                                          get_type = SYSTEMUTIL_JSON_Item_GetType(json_obj);
                                          if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
                                          {
                                              EPGE_DBG(("ProcessSwimlaneData:names is a service array"));
      
                                              new_swimlane_node->swimlane.title_count= SYSTEMUTIL_JSON_Array_GetSize(json_obj);
                                              EPGE_DBG(("ProcessSwimlaneData: swimtitlecount[%d] ", new_swimlane_node->swimlane.title_count));
      
                                              if (new_swimlane_node->swimlane.title_count > 0)
                                              {
                                                  status= APPBASE_Malloc(new_swimlane_node->swimlane.title_count *sizeof(OWR_SWIMLANE_TITLE_LIST),(void **)&new_swimlane_node->swimlane.title_list);
                                                  if (NULL != new_swimlane_node->swimlane.title_list)
                                                  {
                                                      for (title_index = 0; title_index <  new_swimlane_node->swimlane.title_count; title_index ++)
                                                      {
                                                          array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj, title_index);
      
                                                          status |= DecodeStringParam(array_obj,"title",&temp_title);
                                                          strcpy((char*)&new_swimlane_node->swimlane.title_list[title_index].title,(char*) temp_title);
                                                          UpdateMVGSwimlaneTitle(new_swimlane_node->swimlane.title_list[title_index].title);
      
                                                          status |= DecodeStringParam(array_obj,"lang",&temp_lang);
                                                          strcpy((char*)&new_swimlane_node->swimlane.title_list[title_index].langauge,(char*) temp_lang) ; 
      
                                                          EPGE_DBG(("ProcessSwimlaneData, language = [%c%c%c]",
                                                          new_swimlane_node->swimlane.title_list[title_index].langauge.lang[0],new_swimlane_node->swimlane.title_list[title_index].langauge.lang[1],new_swimlane_node->swimlane.title_list[title_index].langauge.lang[2]));
                                                          EPGE_DBG(("ProcessSwimlaneData:title_index is %d swimlane.title_list[title_index].title is %s temp_lang is %s",title_index,new_swimlane_node->swimlane.title_list[title_index].title,temp_lang));

                                                          if (NULL != temp_title)
                                                          {
                                                              APIFree(temp_title);
                                                              temp_title = NULL;
                                                          }

                                                          if (NULL != temp_lang)
                                                          {
                                                              APIFree(temp_lang);
                                                              temp_lang = NULL;
                                                          }
                                                      }
                                                  }
                                                  else
                                                  {
                                                      EPGE_ERROR_DBG(("ProcessSwimlaneData: Failed to allocate memory for title list"));
                                                  }
                                              }
                                              else
                                              {
                                                  EPGE_DBG(("ProcessSwimlaneData : NO title found for swimlanes %d",__LINE__));
                                              }
                                          }
                                          else
                                          {
                                              EPGE_ERROR_DBG(("ProcessSwimlaneData:names not a ARRAY Service Root object !"));
                                          }
                                      }
                                     else
                                     {
                                         EPGE_ERROR_DBG(("json_obj is null for names"));
                                     }
                                }
                               else
                               {
                                  EPGE_ERROR_DBG(("order is Zero"));
                               }
                            }
                            else
                            {
                                EPGE_ERROR_DBG(("json_obj is null for order"));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("json_obj is null for type"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("json_obj is null for id"));
                    }
                }               
                else
                {
                    EPGE_ERROR_DBG(("ProcessSWIMLANEData : Invalid target "));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ProcessSWIMLANEData : Invalid swimlane type swimlanetype = %d",swimlane_type));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("json_obj is null for type"));
        }           
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessSWIMLANEData : Invalid Input parameters "));
    }

    EPGE_DBG(("ProcessSwimlaneData : exit status is %d",status));
    return status;
}
                      
static STATUS ProcessSwimlaneItemData( SYSTEMUTIL_JSON_Item   root_obj , OWR_SWIMLANE_LIST_NODE*  new_swimlane_node,OWR_SWIMLANE_ITEM*** swimlane_item_list)
{
    STATUS status = ERROR;
    OWR_SWIMLANE_ITEM_LIST_NODE* new_item_node  = NULL;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item    json_obj = NULL;
    SYSTEMUTIL_JSON_Item    item_HS = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    OWR_SWIMLANE_ITEM_TYPE swimlane_item_type = 0;
    USHORT loop;
    USHORT max_swimlane_item_count = 0;
    BOOLEAN is_valid = FALSE, item_in_db = FALSE;
    ULONG item_index = 0;

    EPGE_DBG(("ProcessSwimlaneItemData "));

    if((root_obj != NULL)  && (new_swimlane_node != NULL) && (swimlane_item_list !=NULL))
    {
 
        json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "maxTile2display");
        if (json_obj != NULL)
        {
            max_swimlane_item_count = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(json_obj);
            EPGE_DBG(("ProcessSwimlaneItemData :max_swimlane_item_count is %d", max_swimlane_item_count));

            if(max_swimlane_item_count > 0)
           {
               json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "tiles");
               if (NULL != json_obj)
               {
                   get_type = SYSTEMUTIL_JSON_Item_GetType(json_obj);
                   if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
                   {
                       EPGE_DBG(("ProcessSwimlaneItemData:tiles is a service array"));
                       new_swimlane_node->swimlane.total_swimlane_items = SYSTEMUTIL_JSON_Array_GetSize(json_obj);
                       
                       EPGE_DBG(("ProcessSwimlaneItemData: tempswimlaneitems[%d] ", new_swimlane_node->swimlane.total_swimlane_items));
                       if(new_swimlane_node->swimlane.total_swimlane_items > 0)
                       {
                           status = APPBASE_Malloc((new_swimlane_node->swimlane.total_swimlane_items*( sizeof(OWR_SWIMLANE_ITEM *))), (void**)(swimlane_item_list));
                           if(status == OK)
                           {
                              for (loop = 0; loop <new_swimlane_node->swimlane.total_swimlane_items; loop ++)
                               {
                                   array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj, loop);
                                   status    = DecodeIntegerParam(array_obj,"tileType",(ULONG *)&swimlane_item_type);
                                   EPGE_DBG(("ProcessSwimlaneData:loop is %d swimlaneitemtype is %d status is %d ",loop,swimlane_item_type,status));
   
                                   if(status == OK)
                                   {
                                       new_item_node = OWRDATABASE_CreateTempSwimlaneItemNode();
                                       if(new_item_node != NULL)
                                       {
                                           item_HS = SYSTEMUTIL_JSON_Object_GetItem(array_obj, "id");
                                           if (item_HS != NULL)
                                           {
                                               new_item_node->asset.id= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
                                               EPGE_DBG(("ProcessSwimlaneData id is %d",  new_item_node->asset.id));
   
                                               item_HS = SYSTEMUTIL_JSON_Object_GetItem(array_obj, "tileType");
                                               if (item_HS != NULL)
                                               {
                                                   new_item_node->asset.type = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
                                                   EPGE_DBG(("ProcessSwimlaneData type is %d ", new_item_node->asset.type));
   
                                                   item_HS = SYSTEMUTIL_JSON_Object_GetItem(array_obj, "posterModuleId");
                                                   if (item_HS != NULL)
                                                   {
                                                       new_item_node->asset.poster_module_id= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
                                                       EPGE_DBG(("ProcessSwimlaneData posterModuleId is %d ",  new_item_node->asset.poster_module_id));
                                                   }
                                                   else
                                                   {
                                                       EPGE_ERROR_DBG(("default posterModuleId"));
                                                       new_item_node->asset.poster_module_id =0;
                                                   }
   
                                                   item_HS = SYSTEMUTIL_JSON_Object_GetItem(array_obj, "additionalPosterModuleId");
                                                   if (item_HS != NULL)
                                                   {
                                                       new_item_node->asset.additional_poster_module_id= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
                                                       EPGE_DBG(("ProcessSwimlaneData additionalPosterModuleId is %d ",  new_item_node->asset.additional_poster_module_id));
                                                   }
                                                   else
                                                   {
                                                       EPGE_ERROR_DBG(("default additionalPosterModuleId"));
                                                       new_item_node->asset.additional_poster_module_id = 0;
                                                   }
   
                                                   item_HS = SYSTEMUTIL_JSON_Object_GetItem(array_obj, "order");
                                                   if (item_HS != NULL)
                                                   {
                                                       new_item_node->asset.order = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
                                                       EPGE_DBG(("ProcessSwimlaneData order is %d ",   new_item_node->asset.order));
                                                      if(new_item_node->asset.order  != 0)
                                                      {
                                                           if(swimlane_item_type ==OWR_SWIMLANE_ITEM_TYPE_MVC)  
                                                           {
                                                               is_valid=ProcessMVCItems(array_obj ,&new_item_node->asset);
                                                           }
                                                           else if (swimlane_item_type == OWR_SWIMLANE_ITEM_TYPE_MVG )
                                                           {
                                                               is_valid=ProcessMVGItems(array_obj ,&new_item_node->asset);
                                                           }
                                                           else if (swimlane_item_type == OWR_SWIMLANE_ITEM_TYPE_RECOMMENDATION_CHANNEL )
                                                           {
                                                               is_valid=ProcessRecommendationChannelItems(array_obj ,&new_item_node->asset);
                                                           }
                                                       }
                                                       else
                                                       {
                                                          is_valid = FALSE;
                                                       }
   
                                                       if((is_valid == TRUE) && (new_item_node->asset.order <= new_swimlane_node->swimlane.total_swimlane_items))
                                                       {
                                                            new_item_node->asset.is_swimlane_item_valid = TRUE;
                                                            item_index =new_item_node->asset.order - 1;
                                                            (*swimlane_item_list)[item_index] = &(new_item_node->asset);
                                                            EPGE_DBG((" Valid Swimlane Item... swimlane_item_type is %d item_index is %d ",swimlane_item_type,item_index));
                                                       } 
                                                       else
                                                       {
                                                           EPGE_DBG(("ProcessSwimlaneItemData : Invalid item with swimlane type    = %d line no %d", swimlane_item_type,__LINE__));
                                                       }
                                                   }
                                                   else
                                                   {
                                                       EPGE_ERROR_DBG(("json_obj is null for order"));
                                                   }
                                               }
                                               else
                                               {
                                                   EPGE_ERROR_DBG(("json_obj is null for tiletype"));
                                               }
                                           }
                                           else
                                           {
                                               EPGE_ERROR_DBG(("json_obj is null for id"));
                                           }
                                           
                                           if(new_item_node->asset.is_swimlane_item_valid == TRUE)
                                           {
                                               OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase(new_item_node);
                                           }
                                           else
                                           {
                                               EPGE_DBG(("ProcessSwimlaneItemData :Deleting swimlaneitem node\n "));
                                               OWRDATABASE_DeleteSwimlaneItemNode(&new_item_node,item_in_db);
                                           }
                                       }
                                       else
                                       {
                                           EPGE_ERROR_DBG(("ProcessSwimlaneItemData : Unable to allocate memory for new item "));
                                       }
                                   }
                               }
                              
                                for (loop = 0; loop <new_swimlane_node->swimlane.total_swimlane_items; loop ++)
                                {
                                    if((*swimlane_item_list)[loop]!=NULL)
                                    {
                                        if(new_swimlane_node->swimlane.num_valid_swimlane_items < max_swimlane_item_count)
                                        {                                   
                                            new_swimlane_node->swimlane.num_valid_swimlane_items++;
                                        }                                   
                                        else
                                        {
                                            ((*swimlane_item_list)[loop])->is_swimlane_item_valid = FALSE;
                                            (*swimlane_item_list)[loop] = NULL;
                                        }
                                    }                                   
                                }
                              
                           }
                           else
                           {
                               EPGE_ERROR_DBG(("ProcessSwimlaneItemData : Unable to allocate memory for swimlane_item_list "));
                           }
                       }
                       else
                       {
                           EPGE_ERROR_DBG(("ProcessSwimlaneItemData:No swimlane items"));
                       }
                   }
                   else
                   {
                       EPGE_ERROR_DBG(("ProcessSwimlaneItemData:tiles not a ARRAY Service Root object !"));
                   }
               }           
               else
               {
                   EPGE_ERROR_DBG(("json_obj is null for tiles"));
               }
            }
           else
           {
              EPGE_ERROR_DBG(("maxTile2display is zero"));
           }
        }           
        else
        {
            EPGE_ERROR_DBG(("json_obj is null for maxTile2display"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ProcessSwimlaneItemData : Invalid Input parameters  "));
    }
                          
    return status;
}

static BOOLEAN ProcessMVGItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item item_HS = NULL;
    USHORT index,mvg_index,list_index;
    BOOLEAN is_exist=FALSE,is_chan_valid=TRUE,item_filled = FALSE;
    LOCATOR ca_sub ={0};
    UBYTE genre_priority = 0,genre_index =0; 
     
    EPGE_DBG(("ProcessMVGItems: called  \n"));

    list_index = f_MVGIndex%OWR_MAX_MVG_GENRE;

    if (NULL != root_obj)
    {
        EPGE_DBG(("ProcessMVGItems mvglistcount  is %d f_MVGIndex genre is %d",f_owr_parser_info.mvg_chan_list[list_index].count,list_index));
        item_HS = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "subscriptionFilter");

        if (item_HS != NULL)
        {
            owr_item->subscription_status= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
            EPGE_DBG(("ProcessMVGItems subscription_status is %d", owr_item->subscription_status));
        }
        else
        {
            owr_item->subscription_status = OWR_SWIMLANE_ITEM_ALL;   
            EPGE_DBG(("ProcessMVGItems subscriptionFilter is not present"));
        }

        item_HS = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "tileGenrePriority");

        if (item_HS != NULL)
        {
            genre_priority = (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
            EPGE_DBG(("ProcessMVGItems from jason file genre_index is %d", genre_priority));
            if(genre_priority != 0) 
            {
                genre_index = genre_priority -1;
                list_index = genre_index%OWR_MAX_MVG_GENRE;
            }
        }


        for(mvg_index = 0;mvg_index<OWR_MAX_MVG_GENRE;mvg_index++)
        {
            EPGE_DBG(("ProcessMVGItems applicable genre_index is %d", list_index));

            for(index = 0;index<f_owr_parser_info.mvg_chan_list[list_index].count; index++)
            {
                if(( owr_item->subscription_status == OWR_SWIMLANE_ITEM_SUBSCRIBED ) || (owr_item->subscription_status == OWR_SWIMLANE_ITEM_UNSUBSCRIBED) )
                {
                    ca_sub.loc_type=LOCATOR_TYPE_DVB_SERVICE;
                    APPBASE_MemCpy(&(ca_sub.loc.srv_ref),&(f_owr_parser_info.mvg_chan_list[list_index].service_ref[index]),sizeof(SERVICE_REF));
                    EPGE_DBG(("ProcessMVGItems :: chan sub  status is %d Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",owr_item->subscription_status,ca_sub.loc_type,ca_sub.loc.srv_ref.service_id,ca_sub.loc.srv_ref.transport_stream_id,ca_sub.loc.srv_ref.original_network_id));

                    status= ValidateChanSub(&ca_sub,&is_chan_valid,owr_item->subscription_status);
                    EPGE_DBG(("ProcessMVGItems is_chan_valid  is %d owr_item->subscription_status is %d status is %d",is_chan_valid,owr_item->subscription_status,status)); 
                }

                if(is_chan_valid ==TRUE)
                {
                    is_exist = OWRDATABASE_CheckIfSwimlaneitemExists(&f_owr_parser_info.mvg_chan_list[list_index].service_ref[index]);  
                    EPGE_DBG(("ProcessMVGItems is_valid  is %d ",is_exist));

                    if(is_exist ==FALSE)
                    {
                        owr_item->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        APPBASE_MemCpy(&(owr_item->locator.loc.srv_ref),&(f_owr_parser_info.mvg_chan_list[list_index].service_ref[index]),sizeof(SERVICE_REF));
                        EPGE_DBG(("ProcessMVGItems :: Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",owr_item->locator.loc_type,owr_item->locator.loc.srv_ref.service_id,owr_item->locator.loc.srv_ref.transport_stream_id,owr_item->locator.loc.srv_ref.original_network_id));

                        status = UpdateLink(&(owr_item->locator.loc.srv_ref), (UBYTE*)&(owr_item->link));
                        if(status == OK)
                        {
                            EPGE_DBG((" ProcessMVGItems owr_item->link size is %d and link is %s", owr_item->link[1],owr_item->link));
                            item_filled = TRUE;
                        }                                            
                        EPGE_DBG(("f_MVGIndex is %d  status is %d item_filled is %d",(list_index),status,item_filled));                                                        
                        break;
                    }
                }
            }

            if(genre_priority == 0) 
            {
                f_MVGIndex++;          
            }
            else
            {
                break;
            }

            if(item_filled == TRUE)
            {
                break;
            }
            else 
            {
                list_index = f_MVGIndex%OWR_MAX_MVG_GENRE;
            }
        }
    }

    EPGE_DBG(("ProcessMVGItems exit status is %d item_filled is %d",status,item_filled));
    return item_filled;
}


static BOOLEAN ProcessMVCItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item item_HS = NULL;
    USHORT index;
    BOOLEAN is_exist=FALSE,is_chan_valid=TRUE,item_filled = FALSE;
    LOCATOR ca_sub ={0};

    EPGE_DBG(("ProcessMVCItems: called  \n"));

    if (NULL != root_obj)
    {
        EPGE_DBG(("ProcessMVCItems f_owr_parser_info.mvc_chan_list.count  is %d ",f_owr_parser_info.mvc_chan_list.count));
        item_HS = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "subscriptionFilter");

        if (item_HS != NULL)
        {
            owr_item->subscription_status= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
            EPGE_DBG(("ProcessMVCItems subscription_status is %d", owr_item->subscription_status));
        }
        else
        {
            owr_item->subscription_status = OWR_SWIMLANE_ITEM_ALL;   
            EPGE_DBG(("ProcessMVCItems subscriptionFilter is not present"));
        }

        for(index = 0;index<f_owr_parser_info.mvc_chan_list.count; index++)
        {
            if(( owr_item->subscription_status == OWR_SWIMLANE_ITEM_SUBSCRIBED ) || (owr_item->subscription_status == OWR_SWIMLANE_ITEM_UNSUBSCRIBED) )
            {
                ca_sub.loc_type=LOCATOR_TYPE_DVB_SERVICE;
                APPBASE_MemCpy(&(ca_sub.loc.srv_ref),&(f_owr_parser_info.mvc_chan_list.service_ref[index]),sizeof(SERVICE_REF));
                EPGE_DBG(("ProcessMVCItems :: chan sub status is %d Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",owr_item->subscription_status,ca_sub.loc_type,ca_sub.loc.srv_ref.service_id,ca_sub.loc.srv_ref.transport_stream_id,ca_sub.loc.srv_ref.original_network_id));

                status= ValidateChanSub(&ca_sub,&is_chan_valid,owr_item->subscription_status);
                EPGE_DBG(("ProcessMVCItems is_chan_valid  is %d owr_item->subscription_status is %d status is %d",is_chan_valid,owr_item->subscription_status,status)); 

            }

            if(is_chan_valid ==TRUE)
            {
                is_exist = OWRDATABASE_CheckIfSwimlaneitemExists(&f_owr_parser_info.mvc_chan_list.service_ref[index]);  
                EPGE_DBG(("ProcessMVCItems is_valid  is %d ",is_exist));

                if(is_exist ==FALSE)
                {
                    owr_item->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                    APPBASE_MemCpy(&(owr_item->locator.loc.srv_ref),&(f_owr_parser_info.mvc_chan_list.service_ref[index]),sizeof(SERVICE_REF));
                    EPGE_DBG(("ProcessMVCItems :: Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",owr_item->locator.loc_type,owr_item->locator.loc.srv_ref.service_id,owr_item->locator.loc.srv_ref.transport_stream_id,owr_item->locator.loc.srv_ref.original_network_id));

                    status = UpdateLink(&(owr_item->locator.loc.srv_ref), (UBYTE*)&(owr_item->link));
                    if(status == OK)
                    {
                        item_filled = TRUE;
                        EPGE_DBG((" ProcessMVCItems owr_item->link size is %d and link is %s", owr_item->link[1],owr_item->link));
                    }
                    break;
                }
            }
        }
    }

    EPGE_DBG(("ProcessMVCItems exit status is %d item_filled is %d",status,item_filled));

    return item_filled;
}

static BOOLEAN ProcessRecommendationChannelItems( SYSTEMUTIL_JSON_Item   root_obj,  OWR_SWIMLANE_ITEM *owr_item)
{
    STATUS status = ERROR;
    SYSTEMUTIL_JSON_Item json_obj = NULL;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item item_HS = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    ULONG loop;
    USHORT num_filters = 0;
    UBYTE *expression_str = NULL;
    UBYTE len=0;
    BOOLEAN is_valid = FALSE,is_exist=FALSE;
    UBYTE *service_uri = NULL;
    BOOLEAN item_filled = FALSE;
    BOOLEAN serv_found = FALSE;
    USHORT serv_index = 0;
    SERVICE_TYPE        service_type                = 0;
    SERVICE_TYPE_MASK   service_mask                = SERV_TYPE_MASK_UNKNOWN;
    ULONG serv_type_mask =0;
    
    EPGE_DBG(("ProcessRecommendationChannelItems: called  \n"));
    
    json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "filters");
    if (NULL != json_obj)
    {
        get_type = SYSTEMUTIL_JSON_Item_GetType(json_obj);

        if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            EPGE_DBG(("ProcessRecommendationChannelItems:filters is a service array"));

            num_filters= SYSTEMUTIL_JSON_Array_GetSize(json_obj);
            EPGE_DBG(("ProcessRecommendationChannelItems: num_filters[%d] ", num_filters));

            if(num_filters > 0)
            {
                for(loop = 0;loop<num_filters;loop++)
                {   
                    array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj, loop);
    
                    status = DecodeStringParam(array_obj,"criteria",&expression_str);
    
                    if((NULL != expression_str) && (status == OK ))
                    {
                        len = strlen((const char*)expression_str);      
                        EPGE_DBG(("ProcessRecommendationChannelItems:loop is %d target is %s len is %d",loop,expression_str,len));
                        status = EvaluateExpression(expression_str,&is_valid, len);
                        EPGE_DBG(("ProcessRecommendationChannelItems:EvaluateExpression status  is %d is_valid is %d",status,is_valid ));
                        APIFree(expression_str);
                        expression_str = NULL;
                        if((status == OK) && (is_valid == TRUE))
                        {
                            break;
                        }
                    }
                }
            }
            else
            {
                EPGE_DBG(("ProcessRecommendationChannelItems:No Filters  num_filters is %d",num_filters));
                status = OK;
                is_valid = TRUE; 
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessRecommendationChannelItems:filters not a ARRAY Service Root object !"));
        }
    }
    else
    {
        EPGE_DBG(("ProcessRecommendationChannelItems: Filters not present"));
        status = OK;
        is_valid = TRUE;
    }

    if((status==OK) && (is_valid == TRUE))
    {
        item_HS = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "subscriptionFilter");
        if (item_HS != NULL)
        {
            owr_item->subscription_status= (ULONG)SYSTEMUTIL_JSON_Item_GetUInt32(item_HS);
        }
        else
        {
            owr_item->subscription_status = OWR_SWIMLANE_ITEM_ALL;   
            EPGE_DBG(("ProcessRecommendationChannelItems subscriptionFilter is not present"));
        }
        EPGE_DBG(("ProcessRecommendationChannelItems subscription status  is %d", owr_item->subscription_status));

        status = DecodeStringParam(root_obj,"Uri",&service_uri);
       if((NULL != service_uri) && (status == OK ))
       {
            len = strlen((const char*)service_uri);      
            EPGE_DBG(("ProcessRecommendationChannelItems:service_uri is %s len is %d",service_uri,len));
       }

        owr_item->locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        status = ENGAPIAppBaseGetDvbServiceTripletFromServiceURI(service_uri, &(owr_item->locator.loc.srv_ref));
        if(NULL != service_uri)
        {
            APIFree(service_uri);
            service_uri = NULL;
        }
        if(status == OK)
        {
            status = DVBSIM_CheckIfServRefIsInTable(&(owr_item->locator), &serv_found, &serv_index);
            EPGE_DBG(("ProcessRecommendationChannelItems:serv_found is %d",serv_found));
            if((status == OK)  && (serv_found == TRUE))
            {
                 ENGAPIDvbSimGetServiceType(&(owr_item->locator),&service_type);
                 service_mask = DVBSIM_ServTypeMaskFromServType(service_type);
                 CLIENT_GetOWRDVBServiceFilterMask(&serv_type_mask);
                 EPGE_DBG(("ProcessRecommendationChannelItems:CLIENT_GetDVBServiceFilterMask status is %d serv_type_mask is %x",status,serv_type_mask));
                 EPGE_DBG(("ProcessRecommendationChannelItems: service_mask = [0x%x] service_type is [0x%x] ",service_mask,service_type));

                if ((service_mask & serv_type_mask) == service_mask)
                {
                   if(( owr_item->subscription_status == OWR_SWIMLANE_ITEM_SUBSCRIBED ) || (owr_item->subscription_status == OWR_SWIMLANE_ITEM_UNSUBSCRIBED) )
                   {
                       EPGE_DBG(("ProcessRecommendationChannelItems :: subscription status is %d Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",owr_item->subscription_status,owr_item->locator.loc_type,owr_item->locator.loc.srv_ref.service_id,owr_item->locator.loc.srv_ref.transport_stream_id,owr_item->locator.loc.srv_ref.original_network_id));
                       status= ValidateChanSub(&owr_item->locator,&is_valid,owr_item->subscription_status);
                       EPGE_DBG(("ProcessRecommendationChannelItems is_valid  is %d owr_item->subscription_status is %d status is %d",is_valid,owr_item->subscription_status,status)); 
                   }
   
                   if(is_valid == TRUE)
                   {
                       
                       is_exist = OWRDATABASE_CheckIfSwimlaneitemExists(&owr_item->locator.loc.srv_ref);  
                       EPGE_DBG(("ProcessRecommendationChannelItems :: Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d is_exist is %d",owr_item->locator.loc_type,owr_item->locator.loc.srv_ref.service_id,owr_item->locator.loc.srv_ref.transport_stream_id,owr_item->locator.loc.srv_ref.original_network_id,is_exist));
   
                       if(is_exist ==FALSE)
                       {
                           status = UpdateLink(&(owr_item->locator.loc.srv_ref), (UBYTE*)&(owr_item->link));
                           if(status == OK)
                           {
                               EPGE_DBG((" ProcessRecommendationChannelItems owr_item->link size is %d and link is %s", owr_item->link[1],owr_item->link));
                               item_filled = TRUE;
                           }
                       }
                       
                   }
                }
            }
        }
    }

    if(is_valid == FALSE)
    {
        status = ERROR;
    }

    EPGE_DBG(("ProcessRecommendationChannelItems exit status is %d item_filled is %d ",status,item_filled));
    return item_filled;
}
static STATUS ValidateChanSub( LOCATOR *service_locator,BOOLEAN *is_chan_valid, OWR_SWIMLANE_SUBSCRIPTION_STATUS sub_status)
{
    STATUS status = ERROR;
    SERVICE_SUBSCRIPTION_STATUS subscription_status;

    if (service_locator != NULL)
    {
        *is_chan_valid= FALSE;
        EPGE_DBG(("ValidateChanSub ::service_locator Locator type=%d\tsid=%d\ttsid=%d\tnwid=%d",service_locator->loc_type,service_locator->loc.srv_ref.service_id,service_locator->loc.srv_ref.transport_stream_id,service_locator->loc.srv_ref.original_network_id));
        status=CASERVICEMAPPING_GetServiceCAStatus(service_locator,&subscription_status);
        EPGE_DBG(("ValidateChanSub is_subscribed is %d status is %d sub_status is %d",subscription_status,status,sub_status));

        if(status == OK)
        {
         
           if((SERVICE_SUBSCRIPTION_STATUS) sub_status == SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED)
           {
             if((subscription_status == SERVICE_SUBSCRIPTION_STATUS_UNKNOWN)||
                (subscription_status == SERVICE_SUBSCRIPTION_STATUS_AUTHORIZED)||
                (subscription_status == SERVICE_SUBSCRIPTION_STATUS_FREE))
             {
                  *is_chan_valid= TRUE;
             }
           }
           else if((SERVICE_SUBSCRIPTION_STATUS) sub_status == SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED)
            {
             if((subscription_status == SERVICE_SUBSCRIPTION_STATUS_UNAUTHORIZED))
              {
                  *is_chan_valid= TRUE;
              }
            }
        }
        else
        {
            *is_chan_valid=FALSE;
        }
    }
    else
    {
        *is_chan_valid = FALSE;
    }

    EPGE_DBG(("ValidateChanSub is_chan_valid  is %d is_subscribed is %d status is %d",*is_chan_valid, subscription_status,status)); 
    return status;
}

static void  UpdateMVGSwimlaneTitle( UBYTE *title)
{
    ULONG genre =0,len=0;
    UBYTE genre_title[255]={0},temp[255]={0};
    UBYTE pattern = '%';
    UBYTE *start = NULL,*end= NULL;

    if(title !=NULL)
    {
        EPGE_DBG(("UpdateMVGSwimlaneTitle title is %s ",title));

        if ((start = (UBYTE*)strchr((const char *) title, pattern )) )
        {         
            if(start != title)
            {
                strncpy((char*)temp,(const char *)title,start-title);
            }
            start += 1;
            if((end = (UBYTE*)strchr((const char *) start, pattern ) ))
            {
                len = end-start;
                if(len > 0)
                {
                    genre = APPBASE_ConvertStringToInt(start,0,len,16);
                    end +=1;
                    EPGE_DBG(("genre is %d ",genre));
                    genre--;
                    if((genre <3) && (f_owr_parser_info.mvg_chan_list[genre].genre.genre_list_size !=0)) 
                    {
                        EPGE_DBG(("GetMVGChannelList:f_owr_parser_info.mvg_chan_list[genre].genre.genre_list_size is %d  f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[0] is %d  f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[1] is %d genre is %d",f_owr_parser_info.mvg_chan_list[genre].genre.genre_list_size, f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[0],f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[1],genre));
                        if(f_owr_parser_info.mvg_chan_list[genre].genre.genre_list_size ==1)
                        {
                            sprintf ((char*)genre_title, "%s%d%s", "%",(int)f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[0],"%");
                        }
                        else if(f_owr_parser_info.mvg_chan_list[genre].genre.genre_list_size ==2)
                        {
                            sprintf ((char*)genre_title, "%s%d%s%d%s", "%",(int)f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[0],"%",(int)f_owr_parser_info.mvg_chan_list[genre].genre.genre_list[1],"%");
                        }
                        EPGE_DBG(("genre_title is %s",genre_title));

                        strcat((char*)temp,(const char *)genre_title);
                        strcat((char*)temp,(const char *)end);
                        EPGE_DBG(("temp is %s",temp));

                        memset(title,0,strlen((const char *)title));
                        strcpy((char*)title,(const char *)temp);
                        EPGE_DBG(("title is %s",title));

                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("NO genre info is not exist"));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("pattern not found"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("pattern not found"));
        }           
    }
    else
    {
        EPGE_ERROR_DBG(("Invalid input parametsrs"));
    }        
}

static STATUS UpdateLink(SERVICE_REF *service_ref,  UBYTE *link)
{
    STATUS status = ERROR;

    link[0]=0x3;  //Action to be taken
    status = ENGAPIAppBaseGetServiceURIFromDvbServiceTriplet(service_ref,&link[2]);

    if(status == OK)
    {
        link[1]=strlen((const char*)&link[2]);
        EPGE_DBG((" UpdateLink link size is %d and link is %s", link[1],link));
        status = OK;
    }

    EPGE_DBG(("UpdateLink exit status is %d",status));
    return status;

}
static BOOLEAN ProcessTarget(SYSTEMUTIL_JSON_Item   root_obj, OWR_SWIMLANE_LIST_NODE*  new_swimlane_node)
{
    STATUS status = OK;
    SYSTEMUTIL_JSON_Item json_obj = NULL;
    SYSTEMUTIL_JSON_Item    array_obj = NULL;
    SYSTEMUTIL_JSON_Item_Type get_type;
    ULONG loop;
    USHORT num_targets = 0;
    UBYTE *expression_str = NULL;
    BOOLEAN is_valid = FALSE;
    UBYTE len = 0;
  
     json_obj = SYSTEMUTIL_JSON_Object_GetItem(root_obj, "targets");
     if (NULL != json_obj)
     {
        get_type = SYSTEMUTIL_JSON_Item_GetType(json_obj);
        if (get_type == SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            EPGE_DBG(("ProcessTarget:targets is a service array"));
            num_targets= SYSTEMUTIL_JSON_Array_GetSize(json_obj);
            EPGE_DBG(("ProcessTarget: num_targets[%d] ", num_targets));
            
            if (num_targets > 0)
            {
                for (loop = 0; loop <  num_targets; loop ++)
                {
                    array_obj = SYSTEMUTIL_JSON_Array_GetItem(json_obj, loop);
            
                    status = DecodeStringParam(array_obj,"target",&expression_str);
                    if((NULL != expression_str) && (status == OK ))
                    {
                        len = strlen((const char*)expression_str);      
                        EPGE_DBG(("ProcessTarget:loop is %d target is %s len is %d",loop,expression_str,len));
            
                        status = EvaluateExpression(expression_str,&is_valid, len);
                        EPGE_DBG(("EvaluateExpression status  is %d is_valid is %d",status,is_valid ));
                        APIFree(expression_str);
                        expression_str = NULL;
                        if((status==OK) && (is_valid == TRUE))
                        {
                            new_swimlane_node->swimlane.is_swimlane_targetted = TRUE;
                            EPGE_DBG(("ProcessTarget new_swimlane_node->swimlane.is_swimlane_targetted  is %d ",new_swimlane_node->swimlane.is_swimlane_targetted ));
                            break;
                        }
                    }
                }
            }
            else
            {
                EPGE_DBG(("ProcessTarget : no targets found %d",num_targets));
                is_valid = TRUE;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ProcessTarget:targets not a ARRAY Service Root object !"));
        } 
    }
    else
    {
        EPGE_DBG(("ProcessTarget matching is not found for targets"));
        is_valid = TRUE;                                   
    }
 
    EPGE_DBG(("ProcessTarget : exit is_valid is %d",is_valid));
    return is_valid;        
}

static STATUS PushExpressionOperand(_in_ OWR_EXPRESSION_STACK *expression_stack,
                                               _in_ OWR_EXPRESSION_OPERAND* operand)
{
    STATUS status = ERROR;

    if (expression_stack->top == (OWR_MAX_EXPRESSION_STACK_SIZE - 1))
    {
        EPGE_DBG(("PushExpressionOperand : Stack Overflow"));
    }
    else
    {
        expression_stack->top++;
        expression_stack->value[expression_stack->top] = *operand;
        status = OK;
    }

   EPGE_DBG(("PushExpressionOperand : status is %d",status));

    return status;
}

static STATUS PopExpressionOperand(_in_ OWR_EXPRESSION_STACK *expression_stack,
                                            _out_ OWR_EXPRESSION_OPERAND* operand)
{
    STATUS status = ERROR;

    if(expression_stack->top < 0)
    {
        EPGE_ERROR_DBG(("PopExpressionOperand : Stack Underflow"));
    }
    else
    {
        *operand = expression_stack->value[expression_stack->top];
        expression_stack->top--;
        status = OK;
    }
    return status;
}
static STATUS PerformOperation(_in_ OWR_EXPRESSION_STACK *expression_stack, _in_ UBYTE operator)

{
    STATUS status = ERROR;
    OWR_EXPRESSION_OPERAND operand1,operand2,result;
    UBYTE byte_array_iterator = 0;

    result.data_type = OWR_EXPRESSION_RESULT_DATA_TYPE;
    result.operand_type = OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE;
    result.data.ulong_value = 0;
    
    status = PopExpressionOperand(expression_stack,&operand1);
    status |= PopExpressionOperand(expression_stack,&operand2); 
    EPGE_DBG(("PerformOperation:operand1.data_type is %d status is %d operand2.data_type is %d operator is %d",operand1.data_type,status,operand2.data_type,operator));

    if(status == OK)
    {
        status = HandleAttributePreprocess(&operand1,&operand2);
    }

    if(status == OK)
    {
        switch (operator)
        {
            case OWR_EXPRESSION_EQUAL_OPERATOR:
                
                if(operand1.operand_type == operand2.operand_type)
                {
                    if(operand1.operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE)
                    {
                         EPGE_DBG(("PerformOperation:OWR_EXPRESSION_EQUAL_OPERATOR operand1.data.ulong_value is %d operand2.data.ulong_value is %d",operand1.data.ulong_value,operand2.data.ulong_value));
                         if(operand1.data.ulong_value == operand2.data.ulong_value)
                         {
                              result.data.ulong_value = 1;
                         }
                    }
                    else if((operand1.operand_type == OWR_OPERAND_BYTE_ARRAY_DATA_TYPE) &&
                            (operand1.data.byte_array[0] == operand2.data.byte_array[0]))
                    {
                         EPGE_DBG(("PerformOperation:OWR_EXPRESSION_EQUAL_OPERATOR operand1.data_type is %d operand1.wild_char_support is %d operand1.data.byte_array[0] is %d",operand1.data_type,operand1.wild_char_support,operand1.data.byte_array[0]));
                         result.data.ulong_value = 1;

                        /* For operands with wild card support */
                        if(operand1.wild_char_support || operand2.wild_char_support)
                        {
                             for(byte_array_iterator = 1;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                             {
                                   EPGE_DBG(("PerformOperation:OWR_EXPRESSION_EQUAL_OPERATOR wild char PerformOperation : [EQ] Operand1 <%d> Operand2 <%d>", 
                                   operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));

                                   if((operand1.data.byte_array[byte_array_iterator] != '*') && 
                                      (operand2.data.byte_array[byte_array_iterator] != '*') && 
                                      (operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator]))
                                   {
                                       result.data.ulong_value = 0;
                                       break;
                                   }
                              }
                        }
                        else
                        {
                             for(byte_array_iterator = 1;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                             {                       
                                  EPGE_DBG(("PerformOperation :OWR_EXPRESSION_EQUAL_OPERATOR  no wild char [EQ] Operand1 <%d> Operand2 <%d>", 
                                  operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));

                                  if(operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator])
                                 {
                                      result.data.ulong_value = 0;
                                      break;
                                  }
                             }
                        }
                    }
                }
                break;

            case OWR_EXPRESSION_NOT_EQUAL_OPERATOR:

                if(operand1.operand_type == operand2.operand_type)
                {
                     if(operand1.operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE)
                     {
                          EPGE_DBG(("PerformOperation:OWR_EXPRESSION_NOT_EQUAL_OPERATOR operand1.data.ulong_value is %d operand2.data.ulong_value is %d",operand1.data.ulong_value,operand2.data.ulong_value));
                          if(operand1.data.ulong_value != operand2.data.ulong_value)
                          {
                              result.data.ulong_value = 1;
                          }
                     }
                     else if(operand1.operand_type == OWR_OPERAND_BYTE_ARRAY_DATA_TYPE)
                     {
                        /* For operands with wild card support */
                          if(operand1.wild_char_support || operand2.wild_char_support)
                         {
                              for(byte_array_iterator = 0;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                              {
                                   EPGE_DBG(("PerformOperation :OWR_EXPRESSION_NOT_EQUAL_OPERATOR  wild char [Not-EQ] Operand1 <%d> Operand2 <%d>", 
                                   operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));

                                   if((operand1.data.byte_array[byte_array_iterator] != '*') && 
                                      (operand2.data.byte_array[byte_array_iterator] != '*') && 
                                      (operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator]))
                                   {                        
                                        result.data.ulong_value = 1;
                                        break;
                                    }
                              }
                          }
                          else
                          {   
                               for(byte_array_iterator = 0;byte_array_iterator <= operand1.data.byte_array[0];byte_array_iterator++)
                               {                       
                                    EPGE_DBG(("PerformOperation :OWR_EXPRESSION_NOT_EQUAL_OPERATOR  No wild char [Not-EQ] Operand1 <%d> Operand2 <%d>", 
                                    operand1.data.byte_array[byte_array_iterator], operand2.data.byte_array[byte_array_iterator]));
      
                                     if(operand1.data.byte_array[byte_array_iterator] != operand2.data.byte_array[byte_array_iterator])
                                     {                        
                                         result.data.ulong_value = 1;
                                         break;
                                      }
                                }
                           }
                      }
                }
                break;

            case OWR_EXPRESSION_AND_OPERATOR:

                if(operand1.operand_type == operand2.operand_type)
                {
                    if(operand1.operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE)
                    {
                         EPGE_DBG(("PerformOperation:OWR_EXPRESSION_AND_OPERATOR:operand1.data.ulong_value is %d operand2.data.ulong_value is %d",operand1.data.ulong_value,operand2.data.ulong_value));
                         if(operand1.data.ulong_value && operand2.data.ulong_value)
                         {
                              result.data.ulong_value = 1;
                          }
                     }
                }
                break;

            case OWR_EXPRESSION_OR_OPERATOR:

                if(operand1.operand_type == operand2.operand_type)
                {
                    if(operand1.operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE)
                    {
                         EPGE_DBG(("PerformOperation:OWR_EXPRESSION_OR_OPERATOR:operand1.data.ulong_value is %d operand2.data.ulong_value is %d",operand1.data.ulong_value,operand2.data.ulong_value));
                         if(operand1.data.ulong_value || operand2.data.ulong_value)
                         {
                             result.data.ulong_value = 1;
                         }
                     }
                }
                break;

            default:
                EPGE_DBG(("PerformOperation : Wrong Operator"));
                break;
        }
    }

    if (status == OK)
    {
        status = PushExpressionOperand( expression_stack, &result);
    }

    EPGE_DBG(("PerformOperation : result[%d] operator[%d] status[%d]", result.data.ulong_value, operator, status));
    return status;
}

static STATUS preprocessAttribute(OWR_EXPRESSION_OPERAND* attr_operand,OWR_EXPRESSION_OPERAND* operand)
{
    STATUS status = OK;
    OWR_PARSER_INFO *parser_info = &f_owr_parser_info;

    EPGE_DBG(("preprocessAttribute:called"));

    switch(attr_operand->attribute_type)
    {
        case OWR_ATTRIBUTE_TYPE_ZIP_CODE:

             attr_operand->operand_type = OWR_OPERAND_BYTE_ARRAY_DATA_TYPE;
             attr_operand->data.byte_array[0] = OWR_MAX_ZIP_CODE_SIZE;
             attr_operand->wild_char_support = TRUE;
             
             APPBASE_MemCpy(&attr_operand->data.byte_array[1],&parser_info->zip_code,OWR_MAX_ZIP_CODE_SIZE);
             EPGE_DBG(("preprocessAttribute: : Box  ZIP_CODE [%c%c%c%c%c%c%c%c]",
                   attr_operand->data.byte_array[1],attr_operand->data.byte_array[2],
                   attr_operand->data.byte_array[3],attr_operand->data.byte_array[4],
                   attr_operand->data.byte_array[5],attr_operand->data.byte_array[6],
                   attr_operand->data.byte_array[7],attr_operand->data.byte_array[8]));
             break;

        case OWR_ATTRIBUTE_TYPE_MVC:

            attr_operand->operand_type = OWR_OPERAND_BYTE_ARRAY_DATA_TYPE;
            attr_operand->data.byte_array[0] = sizeof(SERVICE_REF);
            GetApplicableService(attr_operand, parser_info, operand);
            break;

        case OWR_ATTRIBUTE_TYPE_MVG:

            attr_operand->operand_type = OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE;
            attr_operand->data.ulong_value = GetApplicableGenre(parser_info,operand);
            EPGE_DBG(("preprocessAttribute : OWR_ATTRIBUTE_TYPE_MVG  applicable genre is %d \n",attr_operand->data.ulong_value ));
            break;

        default:
            status = ERROR;
            EPGE_DBG(("preprocessAttribute : Invalid parser_info"));
            break;
    }

   EPGE_DBG(("preprocessAttribute :  exit status is %d",status));
   return status;
}

static STATUS EvaluateExpression(UBYTE *expression ,BOOLEAN *is_valid, UBYTE exp_length)
{
    STATUS status = OK;
    UBYTE expression_index = 0;
    UBYTE operator = 0;
    OWR_EXPRESSION_OPERAND attribute_value = {0};
    OWR_EXPRESSION_STACK expression_stack;
    UBYTE data_size = 0 ;
    SERVICE_REF temp_serv = {0};
    UBYTE locator_data[8] = {0};
    expression_stack.top = -1;
    attribute_value.wild_char_support = FALSE;

     EPGE_DBG(("EvaluateExpression : exp_length %d expression is %s",exp_length,expression));

    while((expression_index < exp_length) && (status == OK))
    {
        attribute_value.data_type = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);
        expression_index = expression_index + OWR_EXP_NUM_OF_BYTES;

        attribute_value.operand_type = OWR_OPERAND_INVALID;
        EPGE_DBG(("EvaluateExpression :attribute_value.data_type[%d] expression_index is %d",attribute_value.data_type,expression_index));

        switch(attribute_value.data_type)
        {
            case OWR_EXPRESSION_OPERATOR_DATA_TYPE:

                operator = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);  
                expression_index = expression_index + OWR_EXP_NUM_OF_BYTES;
                status = PerformOperation(&expression_stack,operator);
                EPGE_DBG(("EvaluateExpression : operator[%d] status[%d]",operator,status));
                break;

            case OWR_EXPRESSION_ATTRIBUTE_DATA_TYPE:

                attribute_value.attribute_type = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);
                expression_index = expression_index + OWR_EXP_NUM_OF_BYTES;     

                status = PushExpressionOperand(&expression_stack,&attribute_value);
                break;

            case OWR_EXPRESSION_STRING_DATA_TYPE:
                attribute_value.operand_type = OWR_OPERAND_BYTE_ARRAY_DATA_TYPE;

                attribute_value.data.byte_array[0] = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);
                expression_index = expression_index + OWR_EXP_NUM_OF_BYTES;

                APPBASE_MemCpy(&attribute_value.data.byte_array[1],expression + expression_index,attribute_value.data.byte_array[0]);
                expression_index = expression_index + attribute_value.data.byte_array[0];           
               EPGE_DBG(("EvaluateContextExpression: :  size is is %d ZIP_CODE [%c%c%c%c%c%c%c%c]",
                        attribute_value.data.byte_array[0],attribute_value.data.byte_array[1],attribute_value.data.byte_array[2],
                       attribute_value.data.byte_array[3],attribute_value.data.byte_array[4],
                       attribute_value.data.byte_array[5],attribute_value.data.byte_array[6],
                       attribute_value.data.byte_array[7],attribute_value.data.byte_array[8]));
                status = PushExpressionOperand(&expression_stack,&attribute_value);
                break;
                
            case OWR_EXPRESSION_SERVICE_DATA_TYPE:
                attribute_value.operand_type = OWR_OPERAND_BYTE_ARRAY_DATA_TYPE;
                attribute_value.data.byte_array[0] = sizeof(SERVICE_REF);

                data_size = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);               
                expression_index =expression_index+OWR_EXP_NUM_OF_BYTES;

                temp_serv.original_network_id = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES_SERV,16);
                expression_index =expression_index+OWR_EXP_NUM_OF_BYTES_SERV;
                temp_serv.transport_stream_id = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES_SERV,16);
                expression_index =expression_index+OWR_EXP_NUM_OF_BYTES_SERV;
                temp_serv.service_id = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES_SERV,16);
                expression_index =expression_index+OWR_EXP_NUM_OF_BYTES_SERV;

                EPGE_DBG(("EvaluateExpression :temp_serv.original_network_id is %d temp_serv.transport_stream_id  is %d temp_serv.service_id is %d expression_index is %d",temp_serv.original_network_id,temp_serv.transport_stream_id ,temp_serv.service_id,expression_index));

                APPBASE_GetShortFromByteArray((UBYTE*)&( temp_serv.original_network_id),
                                           (USHORT*)&locator_data[0]);
                APPBASE_GetShortFromByteArray((UBYTE*)&(temp_serv.transport_stream_id),
                                           (USHORT*)&locator_data[2]);
                APPBASE_GetShortFromByteArray((UBYTE*)&( temp_serv.service_id),
                                           (USHORT*)&locator_data[4]);
                APPBASE_MemCpy(&attribute_value.data.byte_array[1],&locator_data,sizeof(SERVICE_REF));
                
                status = PushExpressionOperand(&expression_stack,&attribute_value);
                break;
                
            case OWR_EXPRESSION_INTEGER_DATA_TYPE:              
                attribute_value.operand_type = OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE;

                data_size = APPBASE_ConvertStringToInt(expression,expression_index,OWR_EXP_NUM_OF_BYTES,16);
                expression_index =expression_index+OWR_EXP_NUM_OF_BYTES;
                EPGE_DBG(("EvaluateExpression :expression_data_type is %d data_size is %d ", attribute_value.data_type,data_size));   

                attribute_value.data.ulong_value = APPBASE_ConvertStringToInt(expression,expression_index,data_size,16);
                EPGE_DBG(("EvaluateExpression :OWR_EXPRESSION_INTEGER_DATA_TYPE value[%d] ", attribute_value.data.ulong_value));
                expression_index = expression_index + data_size;
                
                status = PushExpressionOperand(&expression_stack,&attribute_value);
                break;

           case OWR_EXPRESSION_RESULT_DATA_TYPE:
                break;
        }
    }

    if(status == OK)
    {
        status = PopExpressionOperand(&expression_stack, &attribute_value);
        if((status == OK) && 
            (attribute_value.data_type == OWR_EXPRESSION_RESULT_DATA_TYPE) && (attribute_value.operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE))
        {
            *is_valid = (BOOLEAN)attribute_value.data.ulong_value;
        }
        else
        {
            *is_valid = FALSE;
        }
        EPGE_DBG(("EvaluateExpression : is_valid[%d]", *is_valid));     
    }

    EPGE_DBG(("EvaluateExpression : is_valid[%d] status[%d]", *is_valid, status));
    return status;
}

static ULONG GetApplicableGenre(OWR_PARSER_INFO *parser_info, OWR_EXPRESSION_OPERAND* operand)
{
    ULONG context_desc_genre = 0;
    UBYTE count = 0;
    ULONG genre = 0;
    UBYTE genre_list[2] = {0};
  
    if ((operand != NULL) && (parser_info != NULL) && (parser_info->rc_genre_list.rc_genre != NULL))
    {
       if((operand->data_type == OWR_EXPRESSION_INTEGER_DATA_TYPE) && (operand->operand_type == OWR_OPERAND_32_BIT_UNSIGNED_INT_DATA_TYPE))
       {
           context_desc_genre = operand->data.ulong_value;
           EPGE_DBG(("GetApplicableGenre :context_desc_genre is %d ",context_desc_genre));

           if(context_desc_genre <= 255)
             {
                 /* Check in Service */
                 for (count = 0; count < parser_info->rc_genre_list.genre_count; count++)
                 {
                      EPGE_DBG(("GetApplicableGenre :count is %d parser_info->rc_genre_list.genre_count is %d parser_info->rc_genre_list.rc_genre[count] is %d",count,parser_info->rc_genre_list.genre_count,parser_info->rc_genre_list.rc_genre[count]));
                      if (parser_info->rc_genre_list.rc_genre[count] == context_desc_genre)
                      {
                          genre = parser_info->rc_genre_list.rc_genre[count];
                          EPGE_DBG(("GetApplicableGenre :got valid indiviual genre is %d",genre));
                          break;
                      }
                 }
             }
            else
            {
                genre_list[0] = context_desc_genre & 0xFF;
                genre_list[1] = (context_desc_genre >> 8) & 0xFF;
                EPGE_DBG(("genre_list[0] is %d genre_list[1] is %d",genre_list[0],genre_list[1]));
                     for (count = 0; count < OWR_MAX_MVG_GENRE; count++)
                     {
                          if ((parser_info->mvg_chan_list[count].genre.genre_list[0] == genre_list[0]) && (parser_info->mvg_chan_list[count].genre.genre_list[1] == genre_list[1]))
                          {
                              genre = context_desc_genre;
                              EPGE_DBG(("GetApplicableGenre got valid genre with sub genre : genre is %d",genre));
                              break;
                          }
                     }
            } 
        }
        else
        {
              EPGE_DBG(("GetApplicableGenre : STREAM DATA NOT MATCHED"));
        }        
    }
    EPGE_DBG(("GetApplicableGenre : genre is %d",genre));
    return genre;
}

static void GetApplicableService( OWR_EXPRESSION_OPERAND * attr_operand,  OWR_PARSER_INFO *parser_info , OWR_EXPRESSION_OPERAND * operand)
{
    UBYTE count = 0;
    SERVICE_REF temp_serv = {0};
    BOOLEAN is_equal=FALSE;
    UBYTE locator_data[8] = {0};
  
    if ((attr_operand != NULL) && (operand != NULL) 
            && (parser_info != NULL) && (parser_info->mvc_chan_list.service_ref != NULL))
    {
        if((operand->data_type == OWR_EXPRESSION_SERVICE_DATA_TYPE) && (operand->operand_type == OWR_OPERAND_BYTE_ARRAY_DATA_TYPE))
        {
            APPBASE_GetShortFromByteArray((UBYTE*)&(operand->data.byte_array[1]),(USHORT*)&( temp_serv.original_network_id));
            APPBASE_GetShortFromByteArray((UBYTE*)&(operand->data.byte_array[3]),(USHORT*)&( temp_serv.transport_stream_id));
            APPBASE_GetShortFromByteArray((UBYTE*)&(operand->data.byte_array[5]),(USHORT*)&( temp_serv.service_id));

            EPGE_DBG(("GetApplicableService :temp_serv.original_network_id is %d temp_serv.transport_stream_id  is %d temp_serv.service_id is %d  ",temp_serv.original_network_id,temp_serv.transport_stream_id ,temp_serv.service_id));

            attr_operand->data_type = OWR_OPERAND_BYTE_ARRAY_DATA_TYPE;
            attr_operand->data.byte_array[0] = sizeof(SERVICE_REF);                            
            APPBASE_MemCpy(&attr_operand->data.byte_array[1],locator_data,sizeof(SERVICE_REF));                   
            
            /* Check in Service */           
            for (count = 0; count < parser_info->mvc_chan_list.count; count++)
            {
                EPGE_DBG(("GetApplicableService :count is %d parser_info->mvc_chan_list.count is %d ",count,parser_info->mvc_chan_list.count,parser_info->mvc_chan_list.service_ref[count].service_id,parser_info->mvc_chan_list.service_ref[count].transport_stream_id,parser_info->mvc_chan_list.service_ref[count].original_network_id));
                is_equal=APPBASE_CompareDVBServiceRef(&temp_serv,&(parser_info->mvc_chan_list.service_ref[count]));
                EPGE_DBG(("GetApplicableService:APPBASE_CompareDVBServiceRef is is_equal is %d \n",is_equal));

                if(is_equal)
                {
                    APPBASE_MemCpy(&attr_operand->data.byte_array[1],&operand->data.byte_array[1],sizeof(SERVICE_REF));
                    break;
                }
            }
        }
        else
        {
            EPGE_DBG(("GetApplicableService : STREAM DATA NOT MATCHED"));
        }        
    }
}

static STATUS HandleAttributePreprocess(OWR_EXPRESSION_OPERAND* operand1,OWR_EXPRESSION_OPERAND* operand2)
{
    STATUS status = ERROR;

    if(operand1 != NULL && operand2 != NULL)
    {
        if(operand1->data_type == OWR_EXPRESSION_ATTRIBUTE_DATA_TYPE)
        {
            status = preprocessAttribute(operand1,operand2);

        }
        else if(operand2->data_type == OWR_EXPRESSION_ATTRIBUTE_DATA_TYPE)
        {
            status = preprocessAttribute(operand2,operand1);
        }
    else
    {
        status = OK;
    }
    }

    return status;
}
