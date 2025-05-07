/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       			 : PVR Compact Database
*  Task/Module Name    		     : PCDBIF_RICH_METADATA
*  File Name           			 :pcdbif_rich_metadata.c
*  Author              		     : Dheeraj Shetty
*  Creation Date       			 :13\03\2013
*
*  Description         			 :Small Sublayer to fetch and Parse the Rich Meta Data  
*
******************************************************************************/
/*****************************************************************************\
      \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
    
    /* project include files */
#include "x37_ctlg_proj.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_client.h"
#include "pcdbif_rmd.h"
#include "type.h"
#include "apitype.h"
#include "content_util.h"
#include "pcdb_utils.h"
#include "pwrap_ctlg.h"
#include "xinfo.h"
#include "ctlg.h"
#include "ctlg_msp.h"
#include "pcdb_db.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("pcdbif_rich_metadata.c", PCDB);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCATHANDLE      PCDB_CatalogHandle;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC XSTATUS PCDB_StartRetrieveResultForContentId(
                                                     _in_ const PCDB_SESSION_HANDLE session_handle,
                                                     _in_ const PCDB_QUERY_DATA * Query_data)
{
    XDEBUG_DEFINE_FUNC(PCDB_StartRetrieveResultForContentId)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_CALLBACK_TYPE          eCallBk_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
#ifdef XTVSER_FEATURE_METADATA    
    PCDB_SEARCH_SESSION*	    pSearchSsn = NULL;
    XDATA                       pData;
#endif

    XDEBUG_APIENTER_1(0u,"Session handle = [%lu]",session_handle);

    XERR_CHECK_RAISE((Query_data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    
    /*If the reference type passed is Program ID*/
    if(Query_data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID)
    {
        status =  PCDB_StartRetriveResultForProgId(session_handle,Query_data->ref_type.program_id,eCallBk_type);
        XERR_GO(status == XSTATUS_OK);
#ifdef XTVSER_FEATURE_METADATA
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
        XJMP_GO_S((currentPcdbMode == PCDB_SYSTEM_MODE_LIVE));
#endif /*XTVSER_FEATURE_LIVE_DB_SUPPORT*/
        status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
        XERR_GO(status == XSTATUS_OK);
        pSearchSsn->rmd_resultElement = (PCDB_RMD_PROG_INFO*)PCDB_Malloc(sizeof(PCDB_RMD_PROG_INFO));
        XERR_CHECK_RAISE((pSearchSsn->rmd_resultElement != NULL), 
    										   status, XSTATUS_PCDB_OUT_OF_MEMORY);

        XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_handle != PCDB_PROGHANDLE_ILLEGAL),
                                                                                    status, XSTATUS_ERROR);


        /*Start caching the list properties*/
        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->media_data);
        pData.length = PCDB_RMD_MEDIA_DATA_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_MEDIA_POSTER , &pData);
        XERR_GO(status == XSTATUS_OK);
        
        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->audio_lang_list);
        pData.length = PCDB_RMD_AUDIO_LANGUAGE_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_AUDIO_LANGUAGE , &pData);
        XERR_GO(status == XSTATUS_OK);

        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->subtitle_lang_list);
        pData.length = PCDB_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_SUBTITLE_LANGUAGE , &pData);
        XERR_GO(status == XSTATUS_OK);

        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->event_critic_list);
        pData.length = PCDB_RMD_EVENT_CRITIC_LIST_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_CRITIC_REVIEW , &pData);
        XERR_GO(status == XSTATUS_OK);

        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->award_list);
        pData.length = PCDB_RMD_AWARD_LIST_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_AWARD_INFO , &pData);
        XERR_GO(status == XSTATUS_OK);

        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->keyword_tag);
        pData.length = PCDB_RMD_KEYWORD_TAG_LIST_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_KEYWORD_TAG , &pData);
        XERR_GO(status == XSTATUS_OK);

        pData.data = (XUCHAR *)&(pSearchSsn->rmd_resultElement->rmd_credit);
        pData.length = PCDB_RMD_CREDIT_MAX_SIZE;

        status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_CREDIT_INFO , &pData);
        XERR_GO(status == XSTATUS_OK);
#endif

    /*cached all the list properties*/
            
    }
#ifdef XTVSER_FEATURE_XTAG
    else if(E_PCDB_CONTENT_REF_TYPE_TAG_ID == Query_data->content_ref_type)
    {
        status =  PCDB_PVR_StartRetriveResultForTagHdl(session_handle,Query_data->ref_type.tag_hdl,eCallBk_type);
        XERR_GO(status == XSTATUS_OK);
    }
#endif
    else
    {
        /*TBD We dont support any other Content Id other than program id for now*/
        status =  XSTATUS_INVALID_PARAMS;

        XDEBUG_LOW_REPORT_0(0u,"Wrong Content Reference Type error");
    }

    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}

PUBFUNC XSTATUS PCDB_StopRetrieveResultForContentId(
                                                     _in_ const PCDB_SESSION_HANDLE session_handle,
                                                     _in_ const PCDB_QUERY_DATA * Query_data)
{
    XDEBUG_DEFINE_FUNC(PCDB_StopRetrieveResultForContentId)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_CALLBACK_TYPE          eCallBk_type = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
#ifdef XTVSER_FEATURE_METADATA 
    PCDB_SEARCH_SESSION*	    pSearchSsn = NULL;
#endif
    XDEBUG_APIENTER_1(0u,"Session handle = [%lu]",session_handle);
    
    /*If the reference type passed is Program ID*/
    XERR_CHECK_RAISE((Query_data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    
    if(Query_data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID)
    {   
 #ifdef XTVSER_FEATURE_METADATA
         status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
         XERR_GO(status == XSTATUS_OK);
         if(pSearchSsn->rmd_resultElement != NULL)
	     {
		    PCDB_Free(pSearchSsn->rmd_resultElement);
		    pSearchSsn->rmd_resultElement = NULL;
	     }
 #endif
        status = PCDB_StopRetriveResultForProgId(session_handle,Query_data->ref_type.program_id,eCallBk_type);
    }
#ifdef XTVSER_FEATURE_XTAG
    else if(E_PCDB_CONTENT_REF_TYPE_TAG_ID == Query_data->content_ref_type)
    {
        status =  PCDB_PVR_StopRetriveResultForTagHdl(session_handle,Query_data->ref_type.tag_hdl,eCallBk_type);
        XERR_GO(status == XSTATUS_OK);
    }
#endif
    else
    {
        /*TBD We dont support any other Content Id other than program id for now*/
        status =  XSTATUS_INVALID_PARAMS;
        XDEBUG_LOW_REPORT_0(0u,"Wrong Content Reference Type error");
    }
    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}


PUBFUNC XSTATUS PCDB_GetPropLongEx(_in_ const PCDB_SESSION_HANDLE session_handle,
                                     _in_ PCDB_QUERY_DATA *Query_Data,
                                     _in_out_ XULONG *pVal )
{   
    XDEBUG_DEFINE_FUNC(PCDB_GetPropLongEx)
        
    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    XULONG                      RMD_Index;
    XPROGRAM_ID                 program_id;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XPROGHANDLE                 transProgHandle;    
	XBOOL                       bIsFailed = XFALSE;
#endif
    XULONG                      prop_num;

    XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);
    XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);

    program_id = Query_Data->ref_type.program_id;
    prop_num = Query_Data->prop_num;
    RMD_Index   =   Query_Data->data.index;

    XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,
                                                                                                prop_num,RMD_Index);

        status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
        XERR_GO(status == XSTATUS_OK);
        XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
		if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
			XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
			status = PCDB_GetPropLong(session_handle,program_id,prop_num,pVal);
			XJMP_GO_S(0); /*exit after this*/
		}
#endif
        XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
	    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
											XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
 #ifdef XTVSER_FEATURE_METADATA
        case E_PCDB_PROP_RMD_MEDIA_TYPE:
                *pVal = pSearchSsn->rmd_resultElement->media_data.media_type;
            break;
        case E_PCDB_PROP_RMD_STAR_RATING:
		    status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_STAR_RATING,pVal);
                if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_STAR_RATING Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_EPISODE_NUMBER:
            status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_EPISODE_NUMBER,pVal);
                if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_EPISODE_NUMBER Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_SEASON_NUMBER:
		    status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_SEASON_NUMBER,pVal);
                if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_SEASON_NUMBER Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_AUDIO_FORMAT:
   		    status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_AUDIO_FORMAT,pVal);
			    if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_AUDIO_FORMAT Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_ASPECT_RATIO:
   		    status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_ASPECT_RATIO,pVal);
			    if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_ASPECT_RATIO Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_YEAR_OF_RELEASE:
            status = PCDB_WRAP_CATALOG_GetPropLong(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_YEAR_OF_RELEASE,pVal);
                if(XSTATUS_OK != status)
                {
                        XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_YEAR_OF_RELEASE Retrieval failed");
                }
            break;
        case E_PCDB_PROP_RMD_CREDIT_TYPE:
            RMD_Index   =   Query_Data->data.index;
               XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits),
                                    status,XSTATUS_INVALID_PARAMS);
                *pVal = pSearchSsn->rmd_resultElement->rmd_credit.credit_info[RMD_Index].credit_type;
            break;
 #endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        case E_PCDB_PROP_TRANSCODE_PROGRAM_ID:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,
					E_XCATALOG_PROP_PROGRAM_ID,pVal); 
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_PROGRAM_ID Retrieval failed");
            }

            break;
        case E_PCDB_PROP_TRANSCODE_BOOKING_STATUS:            
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_BOOKING_STATUS Retrieval failed");
            }
			status = PCDB_WRAP_CATALOG_GetPropBool(pSearchSsn->sessionCatHandle, transProgHandle, 
                    E_XCATALOG_PROP_IS_FAILED, &bIsFailed);
			if(XSTATUS_OK != status)
			{
				XDEBUG_LOW_REPORT_0(0u, "Is failed checking failed");
			}
			if(XTRUE == bIsFailed){
				XDEBUG_LOW_REPORT_1(0u, "transcode Prog_hndl:%lu is failed", transProgHandle);
				*pVal = PCDB_TRANSCODE_BOOKING_STATUS_FAILED;
			}
            break;
        case E_PCDB_PROP_TRANSCODE_PROFILE_ID:
 			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_PROFILE_ID Retrieval failed");
            }
            break;        
        case E_PCDB_PROP_TRANSCODE_SUSPEND_REASON:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_SUSPEND_REASON Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_ERROR_REASON:		
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_ERROR_REASON Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_BOOKING_TIME:   
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_BOOKING_TIME,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_BOOKING_TIME Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_LIST_POSITION:    
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_LIST_POSITION,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_LIST_POSITION Retrieval failed");
            }
            break;
		case E_PCDB_PROP_TRANSCODE_REORDER_STATUS:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_REORDER_STATUS,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_REORDER_STATUS Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_RESUME_ORDER:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_RESUME_ORDER Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_SESSION_STATE:    
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_SESSION_STATE,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_SESSION_STATE Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_COMPLETION_TIME:  
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_COMPLETION_TIME Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON:  
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_MSP_SCHEDULE_REASON,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS:  
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB:  
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			status = PCDB_WRAP_CATALOG_GetPropLong(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR:
            transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];    
            status = PCDB_WRAP_CATALOG_GetPropLong(
                    pSearchSsn->sessionCatHandle,
                    transProgHandle,E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR Retrieval failed");
            }
            break;
        case E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS:
            *pVal = pSearchSsn->resElement.pvr_resultElement->transcodeSignupProfiles.transcode_profiles[Query_Data->data.index];
            break;
        case E_PCDB_PROP_TRANSCODE_DURATION_REAL:
            transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];    
            status = PCDB_WRAP_CATALOG_GetPropLong(
                    pSearchSsn->sessionCatHandle,
                    transProgHandle,E_XCATALOG_PROP_DURATION_REAL,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_DURATION_REAL Retrieval failed");
            }
            break;
#endif 
        default:
            status = PCDB_GetPropLong(session_handle,program_id,prop_num,pVal);
            break;
    }
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}


PUBFUNC XSTATUS PCDB_GetPropStringEx(
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA *Query_Data,
                            _in_out_ PCDB_STRING_DATA *pStr)
{

    XDEBUG_DEFINE_FUNC(PCDB_GetPropStringEx)
        
    XSTATUS 					     status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*             pSearchSsn = NULL;
    XULONG                           RMD_Index;
#if defined (XTVSER_FEATURE_METADATA) || (XTVSER_FEATURE_SIDELOADING_SUPPORT)
    XUCHAR                           fetch_string[PCDB_RMD_MAX_STRING_LEN];
#endif
    XUCHAR*                          tempStr = NULL;
    XUCHAR*                          seriesNm = NULL;    
    XUCHAR*                          plain_collapse_id_string = NULL;
    XULONG                           string_len = 0;    	
    XPROGRAM_ID                     program_id = XPROGRAM_ID_ILLEGAL;
    XULONG                          prop_num;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XPROGHANDLE 		transProgHandle;	
#endif
#ifdef XTVSER_FEATURE_XTAG
    XULONG                           tag_hdl = 0;
    XUCHAR                           tag_name[XTAG_MAX_TAG_NAME_LENGTH];
#endif

    XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    XERR_CHECK_RAISE(((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID) || (Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_TAG_ID))
                            ,status,XSTATUS_INVALID_PARAMS);
    XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);

    prop_num = Query_Data->prop_num;
    RMD_Index   =   Query_Data->data.index;

    
        status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
        XERR_GO(status == XSTATUS_OK);
        XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);


    if(E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID == Query_Data->content_ref_type)
    {
        program_id = Query_Data->ref_type.program_id;
        XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,prop_num,RMD_Index);

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
		if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
			XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
			if(XPROGRAM_ID_ILLEGAL != program_id)	{
					status = PCDB_GetPropString(session_handle,program_id,prop_num,pStr);
			}
			XJMP_GO_S(0);
		}
#endif
        XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
	    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
											XSTATUS_INVALID_PARAMS);
    }
#ifdef XTVSER_FEATURE_XTAG
    else if(E_PCDB_CONTENT_REF_TYPE_TAG_ID == Query_Data->content_ref_type)
    {
        tag_hdl =  Query_Data->ref_type.tag_hdl; 
        XDEBUG_APIENTER_4(0u,"session handle=[%lu],tag handle = [%lu],prop num = [%d],Index = [%d]",session_handle,tag_hdl,prop_num,RMD_Index);        
        XERR_CHECK_RAISE((pSearchSsn->resElement.tag_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
        XERR_CHECK_RAISE((pSearchSsn->resElement.tag_resultElement->tag_handle == tag_hdl), status, 
        									XSTATUS_INVALID_PARAMS);        
    }
#endif    

    switch(prop_num)
    {
#ifdef XTVSER_FEATURE_METADATA
        case E_PCDB_PROP_RMD_MEDIA_URI:
                XERR_CHECK_RAISE((pSearchSsn->rmd_resultElement->media_data.media_uri[0] != '\0'),status,XSTATUS_ERROR);
                string_len = PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN;
                tempStr = pSearchSsn->rmd_resultElement->media_data.media_uri;
            break;
        case E_PCDB_PROP_RMD_AUDIO_LANGUAGE:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->audio_lang_list.num_of_lang),
                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG;
                tempStr = pSearchSsn->rmd_resultElement->audio_lang_list.audio_lang[RMD_Index];
            break;
        case E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->subtitle_lang_list.num_of_subtitle_lang),
                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG;
                tempStr = pSearchSsn->rmd_resultElement->subtitle_lang_list.audio_subtitle_lang[RMD_Index];
             break;
        case E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE:
                XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_handle != PCDB_PROGHANDLE_ILLEGAL),
                                                        status, XSTATUS_ERROR);
	        status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_COUNTRY_OF_RELEASE,fetch_string);
		        if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "COUNTRY OF RELEASE  Retrieval failed");
                }
                tempStr = fetch_string;
                string_len = PCDB_RMD_COUNTRY_RELEASE_LEN;
		    break;
        case E_PCDB_PROP_RMD_CRITIC_REVIEW:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->event_critic_list.num_of_event_critics),
                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_MAX_CRITIC_REVIEW_LEN;
                tempStr = pSearchSsn->rmd_resultElement->event_critic_list.event_critics[RMD_Index];
            break;
        case E_PCDB_PROP_RMD_AWARD_INFO:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->award_list.num_of_awards),
                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_MAX_AWARDS_LEN;
                tempStr = pSearchSsn->rmd_resultElement->award_list.awards_list[RMD_Index];
            break;
        case E_PCDB_PROP_RMD_MARKET_MESSAGE:
                XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_handle != PCDB_PROGHANDLE_ILLEGAL),
                                                        status, XSTATUS_ERROR);
	        status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle,
                pSearchSsn->resElement.pvr_resultElement->program_handle,
                E_XCATALOG_PROP_MARKET_MESSAGE,fetch_string);
		        if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "MARKET MESSAGE Retrieval failed");
                }
                tempStr = fetch_string;
                string_len = PCDB_RMD_MARKET_MSG_MAX_LEN;
		    break;
        case E_PCDB_PROP_RMD_KEYWORD_TAG:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->keyword_tag.num_of_keyword),
                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_MAX_KEY_TAG_LEN;
                tempStr = pSearchSsn->rmd_resultElement->keyword_tag.keyword_list[RMD_Index];
            break;
        case E_PCDB_PROP_RMD_PERSON_TITLE:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits),
                                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_PERSON_TITLE_MAX_LEN;
                tempStr = pSearchSsn->rmd_resultElement->rmd_credit.credit_info[RMD_Index].person_title;
              break;
        case E_PCDB_PROP_RMD_PERSON_GIVEN_NAME:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits),
                                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN;
                tempStr = pSearchSsn->rmd_resultElement->rmd_credit.credit_info[RMD_Index].person_given_name;
            break;
        case E_PCDB_PROP_RMD_PERSON_FAMILY_NAME:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits),
                                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN;
                tempStr = pSearchSsn->rmd_resultElement->rmd_credit.credit_info[RMD_Index].person_family_name;
              break;
        case E_PCDB_PROP_RMD_PERSON_ORGANIZATION:
                XERR_CHECK_RAISE(( RMD_Index >=0 ) && (RMD_Index  < pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits),
                                                    status,XSTATUS_INVALID_PARAMS);
                string_len = PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN;
                tempStr = pSearchSsn->rmd_resultElement->rmd_credit.credit_info[RMD_Index].organisation;
            break;
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT        
       case E_PCDB_PROP_TRANSCODE_FOLDER_NAME:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			PCDB_WRAP_CATALOG_GetPropString(
					pSearchSsn->sessionCatHandle,
					transProgHandle, E_XCATALOG_PROP_FILE_NAME, fetch_string);
	        if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_FOLDER_NAME Retrieval failed");
            }
            tempStr = fetch_string;
            string_len = PCDB_MAX_FOLDER_NAME_LENGTH;
		    break;
#endif 
#ifdef XTVSER_FEATURE_XTAG
        case E_PCDB_PROP_USER_TAG_NAME:
            if(E_PCDB_CONTENT_REF_TYPE_TAG_ID == Query_Data->content_ref_type)
            {
            tempStr = pSearchSsn->resElement.tag_resultElement->tag_name;
            XDEBUG_LOW_REPORT_1(0u,"Tag Name = %s",pSearchSsn->resElement.tag_resultElement->tag_name);
            }
            else if(E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID == Query_Data->content_ref_type)
            {
                status = XTAG_GetPropString(PCDB_XTagHandle,pSearchSsn->resElement.pvr_resultElement->tag_result.tag_hdl[Query_Data->data.index],E_XTAG_PROP_TAGNAME,(XSTRING)tag_name);
    	        if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "E_XTAG_PROP_TAGNAME Retrieval failed");
                }    
                tempStr = tag_name;
            }
            string_len = XTAG_MAX_TAG_NAME_LENGTH;
            break;
#endif
        default:
			if(XPROGRAM_ID_ILLEGAL != program_id)	{
				return PCDB_GetPropString(session_handle,program_id,prop_num,pStr);
			}
            break;
        
    }

    if(E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID == Query_Data->content_ref_type) 
    {
        status = PCDB_Utils_GetPropString(tempStr,pSearchSsn->resElement.pvr_resultElement->lang_code,
                             prop_num,pStr,string_len,
                             pSearchSsn->pcdbResultEncoding,
                             pSearchSsn->pcdbResultLang);     
	}
#ifdef XTVSER_FEATURE_XTAG
	else
	{	
		status = PCDB_Utils_GetPropString(tempStr,pSearchSsn->resElement.tag_resultElement->lang_code,
								 prop_num,pStr,string_len,
								 pSearchSsn->pcdbResultEncoding,
								 pSearchSsn->pcdbResultLang);     
	}
#endif
    XDEBUG_EXIT_POINT;
    if(NULL != plain_collapse_id_string)    {
        PCDB_Free(plain_collapse_id_string);
    }
    if(NULL != seriesNm)    {
        PCDB_Free(seriesNm);
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


PUBFUNC XSTATUS PCDB_GetPropBoolEx(_in_ const PCDB_SESSION_HANDLE session_handle,
                     _in_ PCDB_QUERY_DATA *Query_Data,
                     _in_out_ XBOOL * pVal)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropBoolEx)
    		
    XSTATUS status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
    XPROGRAM_ID                 program_id;
    XULONG                      prop_num;
    XULONG                      RMD_Index;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XPROGRAM_ID                 transProgId;    
	XPROGHANDLE					transProgHandle;	 
#endif

     XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);
    XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);
    
    program_id = Query_Data->ref_type.program_id;
    prop_num = Query_Data->prop_num;
    RMD_Index   =   Query_Data->data.index;
    
    XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,prop_num,RMD_Index);

    
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
	if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
		XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement != NULL), status, 
                                              XSTATUS_INVALID_PARAMS);
		status = PCDB_GetPropBool(session_handle,program_id,prop_num,pVal);
		XJMP_GO_S(0);
	}
#endif
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
	XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
											XSTATUS_INVALID_PARAMS);
    
    *pVal = XFALSE;
    
    switch(prop_num)
    {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        case E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
			PCDB_WRAP_CATALOG_GetPropBool(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_IS_BEING_TRANSFERRED,pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_BOOKING_STATUS Retrieval failed");
            }
            break;
#endif            
        default:
            status = PCDB_GetPropBool(session_handle,program_id,prop_num,pVal);
           break;
    }
   
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
	return status;
}


PUBFUNC XSTATUS PCDB_GetPropCharEx(_in_ const PCDB_SESSION_HANDLE session_handle,
                                     _in_ PCDB_QUERY_DATA *Query_Data,
                                     _in_out_ XUCHAR * pVal)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropCharEx)
        
    XSTATUS                     status = XSTATUS_ERROR;
    XPROGRAM_ID                 program_id;
    XULONG                      prop_num;
    XULONG                      RMD_Index;
    
     XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
     XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);
     XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);
    
    program_id = Query_Data->ref_type.program_id;
    prop_num = Query_Data->prop_num;
    RMD_Index = Query_Data->data.index;

    XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,prop_num,RMD_Index);

    status = (PCDB_GetPropChar(session_handle,program_id,prop_num,pVal));

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
	return status;
}

PUBFUNC XSTATUS PCDB_GetPropDataEx(_in_ const PCDB_SESSION_HANDLE session_handle,
                                     _in_ PCDB_QUERY_DATA *Query_Data,
                                     _in_out_ XDATA * pData)
{
    XDEBUG_DEFINE_FUNC(PCDB_GetPropDataEx)
        
    XSTATUS                          status = XSTATUS_ERROR;
    XPROGRAM_ID                 program_id;
    XULONG                      prop_num;
    XULONG                      RMD_Index;

     XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
	XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);
    XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);

    program_id = Query_Data->ref_type.program_id;
    prop_num = Query_Data->prop_num;
    RMD_Index = Query_Data->data.index;
    
    XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,prop_num,RMD_Index); 

    status = (PCDB_GetPropData(session_handle,program_id, prop_num,pData));

    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
	return status;
    
}

PUBFUNC XSTATUS PCDB_GetPropShortEx(_in_ const PCDB_SESSION_HANDLE session_handle,
                                    _in_ PCDB_QUERY_DATA *Query_Data,
                                    _in_out_ XUSHORT * pVal)

{
    
       XDEBUG_DEFINE_FUNC(PCDB_GetPropShortEx)
        
       XSTATUS                          status = XSTATUS_ERROR;
       PCDB_SEARCH_SESSION*             pSearchSsn = NULL;
       XPROGRAM_ID                 program_id;
       XULONG                      prop_num;

       XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);

         program_id = Query_Data->ref_type.program_id;
        prop_num = Query_Data->prop_num;
       
       XDEBUG_APIENTER_3(0u,"session handle=[%lu],program id = [%d],prop num = [%d]",session_handle,program_id,prop_num);
    
       status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
       XERR_GO(status == XSTATUS_OK);
       XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                       status, XSTATUS_INVALID_HANDLE);
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
		if(currentPcdbMode == PCDB_SYSTEM_MODE_LIVE){
			XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement != NULL), status, 
                                               XSTATUS_INVALID_PARAMS);
			status = PCDB_GetPropShort(session_handle,program_id,prop_num,pVal);
			XJMP_GO_S(0);
		}
#endif
       XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), status, 
                                                  XSTATUS_INVALID_PARAMS);
       XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
                                               XSTATUS_INVALID_PARAMS);
       switch(prop_num)
       {
  
 #ifdef XTVSER_FEATURE_METADATA
            case E_PCDB_PROP_RMD_AUDIO_LANGUAGE:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE(((pSearchSsn->rmd_resultElement->audio_lang_list.num_of_lang <= PCDB_RMD_MAX_AUDIO_LANGUAGE)),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->audio_lang_list.num_of_lang ;
                break;
            case E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE(((pSearchSsn->rmd_resultElement->subtitle_lang_list.num_of_subtitle_lang <= PCDB_RMD_MAX_SUBTITLE_LANGUAGE)),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->subtitle_lang_list.num_of_subtitle_lang;
                break;
            case E_PCDB_PROP_RMD_CRITIC_REVIEW:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE(((pSearchSsn->rmd_resultElement->event_critic_list.num_of_event_critics <= PCDB_RMD_MAX_CRITIC_REVIEWS)),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->event_critic_list.num_of_event_critics;
                break;
            case E_PCDB_PROP_RMD_AWARD_INFO:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE(((pSearchSsn->rmd_resultElement->award_list.num_of_awards <= PCDB_RMD_MAX_AWARDS)),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->award_list.num_of_awards ;
                break;
            case E_PCDB_PROP_RMD_KEYWORD_TAG:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE(((pSearchSsn->rmd_resultElement->keyword_tag.num_of_keyword <= PCDB_RMD_MAX_KEY_TAGS)),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->keyword_tag.num_of_keyword;
                break;
            case E_PCDB_PROP_RMD_CREDIT_TYPE:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                    XERR_CHECK_RAISE((pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits <= PCDB_RMD_MAX_CREDITS),
                                    status,XSTATUS_ERROR);
                    *pVal = pSearchSsn->rmd_resultElement->rmd_credit.num_of_credits;
                break;
 #endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
            case E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                *pVal = pSearchSsn->resElement.pvr_resultElement->transcodeSignupProfiles.count;
                break;

            case E_PCDB_PROP_TRANSCODE_PROGRAM_ID:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                *pVal = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgCount;
                break;
#endif
#ifdef XTVSER_FEATURE_XTAG
            case E_PCDB_PROP_USER_TAG_NAME:
                XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT),status,XSTATUS_ERROR);
                *pVal = pSearchSsn->resElement.pvr_resultElement->tag_result.count;
                break;
#endif
              default:
                if(Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_COUNT)
                {
                    *pVal = 1;
                }
                else if(Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX)
                {
                    status = PCDB_GetPropShort(session_handle,program_id,prop_num,pVal);
                }
            else    {
                XDEBUG_LOW_REPORT_0(0u, "Wrong Query Type ");
            }
            break;
        }
        XDEBUG_EXIT_POINT;
        XDEBUG_APIEXIT_1(0u, "return status %u", status);
        return status;
}

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PUBFUNC XSTATUS PCDB_GetPropXI64Ex(_in_ const PCDB_SESSION_HANDLE session_handle,
                                  _in_ PCDB_QUERY_DATA *Query_Data,
                                  _out_ XI64 *pVal )
{   
    XDEBUG_DEFINE_FUNC(PCDB_GetPropXI64Ex)
        
    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    XULONG                      RMD_Index;
    XPROGRAM_ID                 program_id;
    XPROGRAM_ID                 transProgId;    
    XULONG                      prop_num;
    XUCHAR                      folder_path[PCDB_MAX_STRING_LEN] = {'\0'};
    XUCHAR                      *fileName = folder_path;    
    XUSHORT                     SprintfCount = 0;  
    XTVFSFileStatus             file_info;
	XPROGHANDLE		 			transProgHandle;	 
    
    XERR_CHECK_RAISE((Query_Data != NULL),status,XSTATUS_ERROR_INVALID_MEMORY);
    XERR_CHECK_RAISE((Query_Data->content_ref_type == E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID),status,XSTATUS_INVALID_PARAMS);
    XERR_CHECK_RAISE((Query_Data->pcdb_query_type == E_PCDB_QUERY_DATA_TYPE_INDEX),status,XSTATUS_INVALID_PARAMS);

    program_id  = Query_Data->ref_type.program_id;
    prop_num    = Query_Data->prop_num;
    RMD_Index   = Query_Data->data.index;

    XDEBUG_APIENTER_4(0u,"session handle=[%lu],program id = [%lu],prop num = [%d],Index = [%d]",session_handle,program_id,
                                                                                                prop_num,RMD_Index);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((pVal != NULL),status, XSTATUS_ERROR);
    
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
								status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), status, 
                                           XSTATUS_INVALID_PARAMS);
	/*internal assert if pvr result elem is accessed in live mode :)*/
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
										XSTATUS_INVALID_PARAMS);
    /*initialize pVal*/
    XI64SetLong(pVal,0,0);
    
    switch(prop_num)
    {
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        case E_PCDB_PROP_TRANSCODED_SIZE:
			transProgHandle = pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles[Query_Data->data.index];
                
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
			status = PCDB_WRAP_CATALOG_GetPropString(
					pSearchSsn->sessionCatHandle,
					transProgHandle,E_XCATALOG_PROP_FULL_FILE_PATH,(XUCHAR *)folder_path);
#else
			status = PCDB_WRAP_CATALOG_GetPropString(
					pSearchSsn->sessionCatHandle,
					transProgHandle, E_XCATALOG_PROP_FILE_NAME, (XUCHAR *)folder_path);
#endif
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "E_PCDB_PROP_TRANSCODE_FOLDER_NAME Retrieval failed");
            }
			XERR_OK_GO(status);
            
            if('\0' != folder_path[0])  {
                SprintfCount = sprintf((char*)fileName,"%s\\stream.str",folder_path);
            }

            if(0 != SprintfCount ) { 
			    status = XTVFS_stat((char*)fileName, &file_info);
                if(XTVFS_SUCCEED != status)
                {
                   XDEBUG_LOW_REPORT_1(0u,"Error in getting the downloaded size status = %u",status);
                }
                else
                {
                    XI64Set(pVal,&file_info.st_size);
                }
            }

            break;
#endif // XTVSER_FEATURE_SIDELOADING_SUPPORT
        default:
                break;
       }
       XDEBUG_EXIT_POINT;
    
       XDEBUG_APIEXIT_1(0u, "return status %u", status);

	   return status;
}
#endif

