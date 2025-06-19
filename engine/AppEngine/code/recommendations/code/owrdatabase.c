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
*  Task/Module Name    :  One way recommendation                              *
*  File Name           :  owrdatabase.c                                       *
*  Author              :  Smitha B S                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Database Interfaces for swimlane                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. ClearCase for Modification History)               *
*  -------------------------------------------------------                    *
*  $Revision:         $$Author:       $$Date:                                 *
*                                                                             *
******************************************************************************/
#include <string.h>
#include "type.h"
#include "xtv1_037.h"
#include "x37_common.h"
#include "device.h"
/* one way Recommendation Includes */
#include "owrparser.h"
#include "recommendations.h"
/* Core Includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicaci.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "api_upnp.h"
#include "apidev.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include <nds/xstd.h>
#include "parental.h"
#include "apicagen.h"
#include "client_cfg.h"
#include "apisienq.h"
#include "appbase.h"
#include "videoguard.h"

#include "dltypes.h"
#include "dynamiclite.h"
#include "appevent.h"

#include "owrdatabase.h"
#include "appenglog.h"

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


#define ACTIVE_SWIMLANE_DB_HEAD (f_dl_database[f_active_db_type].swimlane_database_head)
#define ACTIVE_SWIMLANE_ITEM_DB_HEAD (f_dl_database[f_active_db_type].swimlane_item_database_head)
#define OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST    (30)


static OWR_DATABASE f_dl_database[MAX_OWR_DATABASE] = {{NULL}, {NULL}};
static OWR_DB_TYPE f_active_db_type = OWR_DATABASE_TYPE_INVALID;
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
static SERVICE_REF f_owr_rc_items_list[OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST];
static USHORT f_owr_rc_items_count;

/*******************************Static Function Declarations*************************************/
static BOOLEAN IsOWRRCCacheCreationRequired(void);
static BOOLEAN IsOWRRCCacheUpdationRequired(USHORT owr_rc_items_count, SERVICE_REF *owr_rc_items_list);
#endif
/**************************************** Genreric  **********************************************/

void OWRDATABASE_SetActiveAdDataBaseType(OWR_DB_TYPE owr_db_type)
{
    if (owr_db_type < OWR_DATABASE_MAX)
    {
        f_active_db_type = owr_db_type;
    }
    EPGE_DBG(("OWRDATABASE_SetActiveAdDataBaseType :: Given db_type[%d] ",owr_db_type));
}

OWR_DB_TYPE OWRDATABASE_GetActiveAdDataBaseType(void)
{
    EPGE_DBG(("OWRDATABASE_GetActiveAdDataBaseType :: active_db_type[%d] ",f_active_db_type));
    return f_active_db_type;
}

/**************************************** Swimalne DATABASE **********************************************/

OWR_SWIMLANE_LIST_NODE *OWRDATABASE_CreateTempSwimlaneNode(void)
{
    STATUS status = ERROR;
    OWR_SWIMLANE_LIST_NODE* new_swimlane_node = NULL;

    status = APPBASE_Malloc(sizeof(OWR_SWIMLANE_LIST_NODE), (void **)&new_swimlane_node);
    if(status != OK)
    {
        EPGE_ERROR_DBG(("OWRDATABASE_CreateTempSwimlaneNode() : Memory_Alloc Failed"));
    }
    return new_swimlane_node;
}

void OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase(OWR_SWIMLANE_LIST_NODE* swimlane_node)
{
    OWR_SWIMLANE_LIST_NODE* swimlane_list = ACTIVE_SWIMLANE_DB_HEAD;

    if(swimlane_node != NULL)
    {
        EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase : swimlane database head = 0x%xswimlane_node->swimlane.order is %d",ACTIVE_SWIMLANE_DB_HEAD,swimlane_node->swimlane.order));
        EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase type is %d ",swimlane_node->swimlane.type));
        EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase order is %d ",swimlane_node->swimlane.order));
        EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase id is %d num of item is %d valid items is %d",swimlane_node->swimlane.swimlane_id,swimlane_node->swimlane.total_swimlane_items,swimlane_node->swimlane.num_valid_swimlane_items));
        EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_node->swimlane.is_swimlane_targetted is %d ",swimlane_node->swimlane.is_swimlane_targetted));

        if(NULL == swimlane_list)
        {
                EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase Adding first node"));
                ACTIVE_SWIMLANE_DB_HEAD = swimlane_node;
        }
       else if(swimlane_list->swimlane.order == swimlane_node->swimlane.order)
       {
              EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_list->swimlane.is_swimlane_targetted is %d swimlane_node->swimlane.is_swimlane_targetted is %d ",swimlane_list->swimlane.is_swimlane_targetted,swimlane_node->swimlane.is_swimlane_targetted));
               if(swimlane_list->swimlane.is_swimlane_targetted == TRUE)
               {
                     EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase Targetted swimlane with same order already exists in the head... Deleting the new node"));
                     OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_node);
                     OWRDATABASE_DeleteSwimlaneNode(&swimlane_node);
               }
               else if(swimlane_node->swimlane.is_swimlane_targetted == TRUE)
               {
                     EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase First matching Targetted swimlane, hence adding to the  head.. Deleting the existing broadcast swimlane same order swim lane"));
                     swimlane_node->next =swimlane_list->next;
                     ACTIVE_SWIMLANE_DB_HEAD = swimlane_node;
                     OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_list);
                     OWRDATABASE_DeleteSwimlaneNode(&swimlane_list);

               }
               else
               {
                     EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_list->swimlane.num_valid_swimlane_items is %d swimlane_node->swimlane.num_valid_swimlane_items is %d ",swimlane_list->swimlane.num_valid_swimlane_items,swimlane_node->swimlane.num_valid_swimlane_items));
                     /*Add swimlane with maximum number of items when two broadcast swimlanes with same order*/
                     if(swimlane_list->swimlane.num_valid_swimlane_items >= swimlane_node->swimlane.num_valid_swimlane_items)
                     {
                           EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase broadcasted with same order with max items already exists in the head... Deleting the new node"));
                           OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_node);
                           OWRDATABASE_DeleteSwimlaneNode(&swimlane_node);
                     }
                     else
                     {
                          EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase First matching broadcasted swimlane with max items, hence adding to the head.. Deleting the existing broadcast swimlane same order swim lane"));
                          swimlane_node->next =swimlane_list->next;
                          ACTIVE_SWIMLANE_DB_HEAD = swimlane_node;
                          OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_list);
                          OWRDATABASE_DeleteSwimlaneNode(&swimlane_list);
                     }
               }

       }
        else if(swimlane_list->swimlane.order > swimlane_node->swimlane.order)
       {
              EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase Adding new node to head"));
              swimlane_node->next =swimlane_list;
              ACTIVE_SWIMLANE_DB_HEAD = swimlane_node;
       }
       else if(swimlane_list->next == NULL && swimlane_list->swimlane.order < swimlane_node->swimlane.order)
       {
              EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase Adding new node to end with having only one node"));
              swimlane_node->next = NULL;
              swimlane_list->next = swimlane_node;
       }
      else
      {
            while ((NULL != swimlane_list->next->next) && (swimlane_list->next->swimlane.order < swimlane_node->swimlane.order))
            {
                   EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase locating postion to insert new node"));
                   swimlane_list = swimlane_list->next;
            }

            EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_list->swimlane.order is %d swimlane_node->swimlane.order is %d",swimlane_list->swimlane.order,swimlane_node->swimlane.order));

           if (swimlane_list->next->swimlane.order > swimlane_node->swimlane.order)
           {
                  EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase adding new node at the proper postion "));
                  swimlane_node->next = swimlane_list->next;
                  swimlane_list->next = swimlane_node;
           }
           else if (swimlane_list->next->swimlane.order < swimlane_node->swimlane.order)
           {
                 EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase adding new node at the proper postion at the end"));
                 swimlane_node->next = swimlane_list->next->next;
                 swimlane_list->next->next = swimlane_node;
           }
          else if (swimlane_list->next->swimlane.order == swimlane_node->swimlane.order)
           {
                 EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_list->next->swimlane.is_swimlane_targetted is %d swimlane_node->swimlane.is_swimlane_targetted is %d ",swimlane_list->next->swimlane.is_swimlane_targetted,swimlane_node->swimlane.is_swimlane_targetted));
                 if(swimlane_list->next->swimlane.is_swimlane_targetted == TRUE)
                 {
                       EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase Targetted swimlane with same order already exists... Deleting the new node"));
                       OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_node);
                       OWRDATABASE_DeleteSwimlaneNode(&swimlane_node);
                 }
                 else if(swimlane_node->swimlane.is_swimlane_targetted == TRUE)
                 {
                       EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase First matching Targetted swimlane, hence adding to the list.. Deleting the existing broadcast swimlane same order swim lane"));
                       swimlane_node->next = swimlane_list->next->next;
                       OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_list->next);
                       OWRDATABASE_DeleteSwimlaneNode(&swimlane_list->next);
                       swimlane_list->next = swimlane_node;
                 }
                else
                {
                       EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase swimlane_list->next->swimlane.num_valid_swimlane_items is %d swimlane_node->swimlane.num_valid_swimlane_items is %d ",swimlane_list->next->swimlane.num_valid_swimlane_items,swimlane_node->swimlane.num_valid_swimlane_items));
                       /*Add swimlane with maximum number of items when two broadcast swimlanes with same order*/
                       if(swimlane_list->next->swimlane.num_valid_swimlane_items >= swimlane_node->swimlane.num_valid_swimlane_items)
                       {
                           EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase broadcasted with same order with max items already exists... Deleting the new node"));
                           OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_node);
                           OWRDATABASE_DeleteSwimlaneNode(&swimlane_node);
                       }
                       else
                       {
                            EPGE_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase First matching broadcasted swimlane with max items, hence adding to the list.. Deleting the existing broadcast swimlane same order swim lane"));
                            swimlane_node->next = swimlane_list->next->next;
                            OWRDATABASE_MakeSwimlaneItemsInvalid(swimlane_list->next);
                            OWRDATABASE_DeleteSwimlaneNode(&swimlane_list->next);
                            swimlane_list->next = swimlane_node;
                       }
                   }
            }
      }
   }
   else
   {
        EPGE_ERROR_DBG(("OWRDATABASE_AddSwimlaneNodeToSwimlaneDatabase : Invalid parameters"));
   }
}

void OWRDATABASE_DeleteSwimlaneNode(OWR_SWIMLANE_LIST_NODE** swimlane_node)
{
    OWR_SWIMLANE* owr_swimlane = NULL;

    if ((swimlane_node != NULL)&&(*swimlane_node != NULL))
    {
        owr_swimlane = &((OWR_SWIMLANE_LIST_NODE*)(*swimlane_node))->swimlane;
        APPBASE_Free((void**)&(owr_swimlane->title_list));
        APPBASE_Free((void**)&(owr_swimlane->item_list));
        APPBASE_Free((void**)(swimlane_node));
    }
    else
    {
        EPGE_ERROR_DBG(("OWRDATABASE_DeleteSwimlaneNode : Invalid parameters"));
    }
}

ULONG OWRDATABASE_GetNumberOfSwimlanes(void)
{
    ULONG count = 0; // Initialize count
    OWR_SWIMLANE_LIST_NODE* swimlane_list = ACTIVE_SWIMLANE_DB_HEAD;

    EPGE_DBG(("OWRDATABASE_GetNumberOfSwimlanes : ACTIVE_SWIMLANE_DB_HEAD is %x", ACTIVE_SWIMLANE_DB_HEAD));

    while (swimlane_list != NULL)
    {
       if(swimlane_list->swimlane.type == OWR_SWIMLANE_TYPE_PROMOTION)
       {
          if(DLAPIIsCampaignAvailalbe(swimlane_list->swimlane.swimlane_id) == TRUE)
          {
            count++;

          }

       }
       else
       {
         count++;
       }

         swimlane_list = swimlane_list->next;
    }

   EPGE_DBG(("OWRDATABASE_GetNumberOfSwimlanes : Number of swimlanes is %d", count));
    return count;
}

OWR_SWIMLANE_LIST_NODE *OWRDATABASE_GetSwimlaneList(void)
{
    return ACTIVE_SWIMLANE_DB_HEAD;
}

OWR_SWIMLANE * OWRDATABASE_GetSwimlane(ULONG swimlane_id)
{
    OWR_SWIMLANE_LIST_NODE* temp_swimlane_node = NULL;
    OWR_SWIMLANE_LIST_NODE* swimlane_database_head = ACTIVE_SWIMLANE_DB_HEAD ;
    OWR_SWIMLANE *swimlane_node = NULL;

    EPGE_DBG(("OWRDATABASE_GetSwimlane : swimlaneid is %d",swimlane_id));

    if (swimlane_database_head != NULL)
    {
        temp_swimlane_node = swimlane_database_head;

        while(temp_swimlane_node != NULL)
        {
            if(temp_swimlane_node->swimlane.swimlane_id== swimlane_id)
            {
                swimlane_node = &temp_swimlane_node->swimlane;
                break;
            }
            temp_swimlane_node = temp_swimlane_node->next;
        }

    }

 return swimlane_node;
}

void OWRDATABASE_MakeSwimlaneDatabaseInvalid(void)
{
   OWR_SWIMLANE_LIST_NODE* swimlane_node = ACTIVE_SWIMLANE_DB_HEAD ;

    /* Mark all swimlane in database as invalid */
    while(swimlane_node != NULL)
    {
        swimlane_node->swimlane.is_swimlane_valid = FALSE;
        swimlane_node = swimlane_node->next;
    }
}

void OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase(void)
{
    OWR_SWIMLANE_LIST_NODE* swimlane_node = ACTIVE_SWIMLANE_DB_HEAD;
    OWR_SWIMLANE_LIST_NODE* next_swimlane_node = NULL;

    while(swimlane_node != NULL)
    {
        if(swimlane_node->swimlane.is_swimlane_valid == FALSE)
        {
            EPGE_DBG(("OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase : Invalid swimlane Found : ID = 0x%x",
                        swimlane_node->swimlane.swimlane_id));
            next_swimlane_node = swimlane_node->next;
            if(swimlane_node == ACTIVE_SWIMLANE_DB_HEAD)
            {
                EPGE_DBG(("OWRDATABASE_RemoveInvalidNodesFromSwimlaneDatabase : first node in the swimlane database"));
                ACTIVE_SWIMLANE_DB_HEAD =  next_swimlane_node;
            }
            OWRDATABASE_DeleteSwimlaneNode(&swimlane_node);
            swimlane_node = next_swimlane_node;
        }
        else
        {
            swimlane_node = swimlane_node->next;
        }
    }
}

/**************************************** ASSET DATABASE **********************************************/

OWR_SWIMLANE_ITEM_LIST_NODE *OWRDATABASE_CreateTempSwimlaneItemNode(void)
{
    STATUS status = ERROR;
    OWR_SWIMLANE_ITEM_LIST_NODE* new_item_node = NULL;

    status = APPBASE_Malloc(sizeof(OWR_SWIMLANE_ITEM_LIST_NODE), (void **)&new_item_node);
    if(status != OK)
    {
        EPGE_ERROR_DBG(("OWRDATABASE_CreateTempSwimlaneItemNode() : Memory_Alloc Failed"));
    }
    return new_item_node;
}

void OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase(OWR_SWIMLANE_ITEM_LIST_NODE* item_node)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* item_list = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
#ifdef FEATURE_ENC
    API_MDM_POSTER_INFO poster_info = {0};
#endif

    if(item_node != NULL)
    {
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase : swimlane database head = 0x%x",ACTIVE_SWIMLANE_ITEM_DB_HEAD));

             if (NULL == item_list)
             {
                 ACTIVE_SWIMLANE_ITEM_DB_HEAD = item_node;
             }
             else
             {
                 while (NULL != item_list->next)
                     item_list = item_list->next;

                 item_node->next = NULL;
                 item_list->next = item_node;
             }
#ifdef FEATURE_ENC
            if (item_node->asset.poster_module_id != 0)
            {
                poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
                poster_info.type.module_id = item_node->asset.poster_module_id;
                EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase item_node->asset.poster_module_id is %d ",item_node->asset.poster_module_id));
            }
            else
            {
                poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_SERVICE_REF;
                APPBASE_GetServiceReferenceFromLocator(&item_node->asset.locator,&poster_info.type.service_ref);
            }
            APIMDMSetPosterAcquisitionInfo(&poster_info, 1);
            if (item_node->asset.additional_poster_module_id != 0)
            {
                poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
                poster_info.type.module_id = item_node->asset.additional_poster_module_id;
                APIMDMSetPosterAcquisitionInfo(&poster_info,1);
            }
#endif
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase item_node->asset.type is %d ",item_node->asset.type));
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase item_node->asset.asset.item.id is %d ",item_node->asset.id));
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase item_node->asset.asset.item.order is %d ",item_node->asset.order));
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase item_node->asset.asset.item.link is %s ",item_node->asset.link));
             EPGE_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase  item_node->asset.asset.item.locator is [%d,%d,%d] locator type is %d",item_node->asset.locator.loc.srv_ref.service_id,item_node->asset.locator.loc.srv_ref.transport_stream_id,item_node->asset.locator.loc.srv_ref.original_network_id,item_node->asset.locator.loc_type));
     }
    else
    {
        EPGE_ERROR_DBG(("OWRDATABASE_AddSwimlaneItemNodeToSwimlaneItemDatabase : Invalid parameters"));
    }

}

void OWRDATABASE_DeleteSwimlaneItemNode(OWR_SWIMLANE_ITEM_LIST_NODE** swimlane_item_node, BOOLEAN item_in_db)
{
#ifdef FEATURE_ENC
    API_MDM_POSTER_INFO poster_info;
#endif

    if ((swimlane_item_node != NULL)&&(*swimlane_item_node != NULL))
        {
        if(item_in_db == TRUE)
        {
#ifdef FEATURE_ENC
        if(((OWR_SWIMLANE_ITEM_LIST_NODE*)(*swimlane_item_node))->asset.poster_module_id !=0)
        {
            poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
            poster_info.type.module_id = ((OWR_SWIMLANE_ITEM_LIST_NODE*)(*swimlane_item_node))->asset.poster_module_id;
        }
        else
        {
            poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_SERVICE_REF;
            APPBASE_GetServiceReferenceFromLocator(&((OWR_SWIMLANE_ITEM_LIST_NODE*)(*swimlane_item_node))->asset.locator,&poster_info.type.service_ref);
        }
        APIMDMDeletePoster(&poster_info);

        if(((OWR_SWIMLANE_ITEM_LIST_NODE*)(*swimlane_item_node))->asset.additional_poster_module_id !=0)
        {
            poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
            poster_info.type.module_id = ((OWR_SWIMLANE_ITEM_LIST_NODE*)(*swimlane_item_node))->asset.additional_poster_module_id;
            APIMDMDeletePoster(&poster_info);
        }
#endif
        }

        APPBASE_Free((void**)(swimlane_item_node));
        }
    else
    {
        EPGE_ERROR_DBG(("OWRDATABASE_DeleteSwimlaneItemNode : Invalid parameters"));
    }
}

BOOLEAN  OWRDATABASE_CheckIfSwimlaneitemExists(SERVICE_REF *srv_ref)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* item_list = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
    BOOLEAN is_found=FALSE;
    BOOLEAN is_equal=FALSE;

   EPGE_DBG(("OWRDATABASE_CheckIfSwimlaneitemExists : locator  is %d",srv_ref->service_id));

   while(item_list !=NULL)
    {
            if(item_list->asset.is_swimlane_item_valid == TRUE)
            {
                   is_equal=APPBASE_CompareDVBServiceRef(srv_ref,&(item_list->asset.locator.loc.srv_ref));

                     EPGE_DBG(("item node APPBASE_CompareDVBServiceRef is is_equal is %d \n",is_equal));
                     if(is_equal)
                      {
                           is_found=TRUE;
                           break;
                      }
               }
               item_list = item_list->next;
    }

    EPGE_DBG(("OWRDATABASE_CheckIfSwimlaneitemExists is is_found is %d ",is_found));

 return is_found;
}

void OWRDATABASE_MakeSwimlaneItemDatabaseInvalid(void)
{
   OWR_SWIMLANE_ITEM_LIST_NODE* swimlane_item_node = ACTIVE_SWIMLANE_ITEM_DB_HEAD ;

    /* Mark all swimlane item in database as invalid */
    while(swimlane_item_node != NULL)
    {
        swimlane_item_node->asset.is_swimlane_item_valid = FALSE;
        swimlane_item_node = swimlane_item_node->next;
    }
}

void OWRDATABASE_MakeSwimlaneItemsInvalid(OWR_SWIMLANE_LIST_NODE* swimlane_node)
{
    UBYTE item_index = 0;
    OWR_SWIMLANE_ITEM  *asset; /* Asset Data */

    if((swimlane_node != NULL) && (swimlane_node->swimlane.item_list != NULL))
    {
        for(item_index= 0; item_index < swimlane_node->swimlane.total_swimlane_items; item_index++)
        {
            asset = (OWR_SWIMLANE_ITEM*)swimlane_node->swimlane.item_list[item_index];
            if(asset !=NULL)
            {
                asset->is_swimlane_item_valid = FALSE;
            }
        }
    }
}

void OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase(void)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* swimlane_item_node = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
    OWR_SWIMLANE_ITEM_LIST_NODE* next_swimlane_item_node = NULL;

    while(swimlane_item_node != NULL)
    {
        if(swimlane_item_node->asset.is_swimlane_item_valid== FALSE)
        {
            EPGE_DBG(("OWRDATABASE_RemoveInvalidNodesFromSwimlaneItemDatabase : Invalid swimlane item Found : ID = 0x%x",
                        swimlane_item_node->asset.id));
            next_swimlane_item_node = swimlane_item_node->next;
            OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase(&swimlane_item_node);
            swimlane_item_node = next_swimlane_item_node;
        }
        else
        {
            swimlane_item_node = swimlane_item_node->next;
        }
    }
}

void OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount(void)
{
   ULONG count =0;
   OWR_SWIMLANE_LIST_NODE* swimlane_list = ACTIVE_SWIMLANE_DB_HEAD;
   OWR_SWIMLANE_LIST_NODE* temp_swimlane_list = NULL;
   OWR_SWIMLANE_LIST_NODE* del_swimlane_list = NULL;

   EPGE_DBG(("OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount count is %d OWR_MAX_SWIMLANE is %d ACTIVE_SWIMLANE_DB_HEAD is %x",count,OWR_MAX_SWIMLANE,ACTIVE_SWIMLANE_DB_HEAD));
   while (swimlane_list != NULL)
   {
        count++;
        if(count < OWR_MAX_SWIMLANE)
       {
            swimlane_list = swimlane_list->next;
        }
        else
        {
              temp_swimlane_list = swimlane_list->next;  ;
              swimlane_list->next = NULL;
           break;
        }
   }

   while(temp_swimlane_list !=NULL)
   {
        EPGE_DBG(("OWRDATABASE_RestrcitSwimlanesToMaxSwimlaneCount reached MAX SWIMLANE.. Deleting more nodes count is %d",count));
        del_swimlane_list =temp_swimlane_list;
        OWRDATABASE_MakeSwimlaneItemsInvalid(del_swimlane_list);
        OWRDATABASE_DeleteSwimlaneNode(&del_swimlane_list);
        temp_swimlane_list = temp_swimlane_list->next;

    }

}

void OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase(OWR_SWIMLANE_ITEM_LIST_NODE** node)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* swimlane_item_node = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
    OWR_SWIMLANE_ITEM_LIST_NODE* prev_swimlane_item_node = NULL;
    BOOLEAN item_in_db = TRUE;

    if((node != NULL)&&(*node != NULL))
    {
        while(swimlane_item_node != NULL)
        {
            if(swimlane_item_node == *node)
            {
                if(swimlane_item_node == ACTIVE_SWIMLANE_ITEM_DB_HEAD)
                {
                    EPGE_DBG(("OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase : first node in the swimlane item database"));
                    ACTIVE_SWIMLANE_ITEM_DB_HEAD =  (ACTIVE_SWIMLANE_ITEM_DB_HEAD)->next;
                }
                else
                {
                    prev_swimlane_item_node->next = swimlane_item_node->next;
                }
                OWRDATABASE_DeleteSwimlaneItemNode(node,item_in_db);
                break;
            }

            prev_swimlane_item_node = swimlane_item_node;
            swimlane_item_node = swimlane_item_node->next;
        }

        if(ACTIVE_SWIMLANE_ITEM_DB_HEAD == NULL)
        {
            EPGE_DBG(("OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase : swimlane item database empty"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("OWRDATABASE_RemoveSwimlaneItemNodeFromSwimlaneItemDatabase : Invalid parameters"));
    }
}

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS

void OWRDATABASE_CreateOWRRCItemsCache(OWR_UPDATE_TYPE update_type)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* swimlane_item_node = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
    SERVICE_REF owr_rc_items_list[OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST] = {0};
    USHORT owr_rc_items_count = 0;
    ULONG payload = 0;

    EPGE_DBG(("OWRDATABASE_CreateOWRRCItemsCache update_type = %d", update_type));

    if (IsOWRRCCacheCreationRequired() == TRUE)
    {
        while ((swimlane_item_node != NULL) && (owr_rc_items_count < OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST))
        {
            if (swimlane_item_node->asset.type == OWR_SWIMLANE_ITEM_TYPE_RECOMMENDATION_CHANNEL)
            {
                EPGE_DBG(("OWRDATABASE_CreateOWRRCItemsCache :Service [%d %d %d] added to RC cache at index %d\n",
                    swimlane_item_node->asset.locator.loc.srv_ref.service_id, swimlane_item_node->asset.locator.loc.srv_ref.transport_stream_id,
                    swimlane_item_node->asset.locator.loc.srv_ref.original_network_id, owr_rc_items_count));
                APPBASE_MemCpy(&owr_rc_items_list[owr_rc_items_count++], &swimlane_item_node->asset.locator.loc.srv_ref, sizeof(SERVICE_REF));
            }
            swimlane_item_node = swimlane_item_node->next;
        }

        EPGE_DBG(("OWRDATABASE_CreateOWRRCItemsCache , owr_rc_items_count = %d f_owr_rc_items_count = %d", owr_rc_items_count, f_owr_rc_items_count));

        if (TRUE == IsOWRRCCacheUpdationRequired(owr_rc_items_count, owr_rc_items_list))
        {
            EPGE_DBG(("RC items have changed, update cache and notify EPG"));

            APPBASE_MemCpy(&f_owr_rc_items_list[0], &owr_rc_items_list[0], (OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST*sizeof(SERVICE_REF)));
            f_owr_rc_items_count = owr_rc_items_count;

            EPGE_DBG(("OWRDATABASE_CreateOWRRCItemsCache : total RC items : %d", owr_rc_items_count));

            if ((update_type == OWR_UPDATE_TYPE_RECOMMENDATION_METADATA) || (update_type == OWR_UPDATE_TYPE_STANDBY) ||
                (update_type == OWR_UPDATE_TYPE_ZIPCODE))
            {
                EPGE_DBG(("OWRDATABASE_CreateOWRRCItemsCache : Notifying EPG about RC data change"));
                APISendSelfEvent(AP_EV_MISC_RECOMMENDATION_RC_LIST_UPDATED, (void *)&payload, sizeof(payload));
            }
        }
        else
        {
            EPGE_DBG(("RC items NOT changed"));
        }
    }

    return;
}

BOOLEAN OWR_IsRecommendationChannel(SERVICE_REF *service_ref)
{
    BOOLEAN     item_exists         = FALSE;
    USHORT      rc_item_index       = 0;

    for (; rc_item_index < f_owr_rc_items_count; rc_item_index++)
    {
        if (TRUE == APPBASE_CompareDVBServiceRef(service_ref, &f_owr_rc_items_list[rc_item_index]))
        {
            item_exists = TRUE;
            break;
        }
    }

    EPGE_DBG(("IsRCItemAvailInCache , service_id %d, item_exists %d", service_ref->service_id, item_exists));
    return item_exists;
}

static BOOLEAN IsOWRRCCacheCreationRequired(void)
{
    BOOLEAN create = FALSE;
    SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG config = {0};

    if(CLIENT_GetSkipChannelBySubscrptionStatusConfig(&config) == OK)
    {
        create = VIDEOGUARD_IsCAPersonalBitSet(config.skip_ch_bit_info[0].region_block_index, config.skip_ch_bit_info[0].region_bit_location);
        EPGE_DBG(("IsOWRRCCacheCreationRequired : config.skip_ch_bit_info.region_block_index = %d",config.skip_ch_bit_info[0].region_block_index));
        EPGE_DBG(("IsOWRRCCacheCreationRequired : config.skip_ch_bit_info.region_bit_location = %d",config.skip_ch_bit_info[0].region_bit_location));
    }

    EPGE_DBG(("IsOWRRCCacheCreationRequired returns %d\n", create));

    return create;
}

static BOOLEAN IsOWRRCCacheUpdationRequired(USHORT owr_rc_items_count, SERVICE_REF *owr_rc_items_list)
{
    BOOLEAN     update              = FALSE;
    USHORT      rc_item_index       = 0;

    if (owr_rc_items_count != f_owr_rc_items_count)
    {
        update = TRUE;
        EPGE_DBG(("IsOWRRCCacheUpdationRequired : RC item count changed, update cache"));
    }
    else
    {
        for (rc_item_index = 0; ((rc_item_index < owr_rc_items_count) && (rc_item_index < OWR_MAX_RC_ITEMS_FOR_BROWSE_LIST)); rc_item_index++)
        {
            if (FALSE == OWR_IsRecommendationChannel(&owr_rc_items_list[rc_item_index]))
            {
                EPGE_DBG(("IsOWRRCCacheUpdationRequired : No match found for RC item [%d %d %d], update cache",
                    owr_rc_items_list[rc_item_index].service_id,
                    owr_rc_items_list[rc_item_index].transport_stream_id,
                    owr_rc_items_list[rc_item_index].original_network_id));
                update = TRUE;
                break;
            }
        }
    }

    EPGE_DBG(("IsOWRRCCacheUpdationRequired, update = %d", update));
    return update;
}
#endif  /*#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS*/

#ifdef FEATURE_ENC
void OWRDATABASE_GetPostersDownloadProgressInfo(OWR_POSTERS_DOWNLOAD_PROGRESS_INFO *dwnld_progress_info)
{
    OWR_SWIMLANE_ITEM_LIST_NODE* item_list = ACTIVE_SWIMLANE_ITEM_DB_HEAD;
    API_MDM_POSTER_INFO  poster_info;
    API_MDM_POSTER_PATH_INFO path_info;

    EPGE_DBG(("OWRDATABASE_GetPostersDownloadProgress"));

    while (item_list !=NULL)
     {
        if (item_list->asset.is_swimlane_item_valid == TRUE)
        {
            if ((item_list->asset.type == OWR_SWIMLANE_ITEM_TYPE_MVC) || (item_list->asset.type == OWR_SWIMLANE_ITEM_TYPE_MVG)
                || (item_list->asset.type == OWR_SWIMLANE_ITEM_TYPE_RECOMMENDATION_CHANNEL))
            {
                dwnld_progress_info->total_posters_requested++;
                if (item_list->asset.poster_module_id !=0)
                {
                    poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_MODULE_ID;
                    poster_info.type.module_id = item_list->asset.poster_module_id;
                }
                else
                {
                    poster_info.locator_type = API_MDM_POSTER_LOC_TYPE_SERVICE_REF;
                    APPBASE_GetServiceReferenceFromLocator(&item_list->asset.locator,&poster_info.type.service_ref);
                }
                if (APIMDMGetPosterStoragePath(&poster_info,&path_info) == OK)
                {
                    dwnld_progress_info->posters_downloaded++;
                    EPGE_DBG(("OWRDATABASE_GetPostersDownloadProgress : Poster DOWNLOADED for service_id %d, path = %s",
                        item_list->asset.locator.loc.srv_ref.service_id, path_info.path));
                }
                else
                {
                    EPGE_DBG(("OWRDATABASE_GetPostersDownloadProgress : Poster NOT DOWNLOADED for service_id %d",
                        item_list->asset.locator.loc.srv_ref.service_id));
                }
            }
        }
        item_list = item_list->next;
     }
    return;
}
#endif /* FEATURE_ENC*/
