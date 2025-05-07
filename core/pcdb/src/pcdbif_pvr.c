/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       			 : PVR Compact Database
*  Task/Module Name    		 : PCDBIF
*  File Name           			 :pcdbif_live.c
*  Author              				 : Sahana Vadwa
*  Creation Date       			 :14\05\2013
*
*  Description         			 :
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
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdbif_pvr.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "pcdb_version.h"
#include "dbengine_api.h"

#include "pwrap_ctlg.h"
#include "xtvfsapi.h"
#include "xinfo.h"
#include "ctlg.h"
#include "ctlg_msp.h"
#include "xsignup.h"


#ifdef FEATURE_GLOBAL_SEARCH
#include "pcdb_gsaplugin.h"
#endif

XDEBUG_DEFINE_FILE("pcdbif_pvr.c", PCDB);

/*****************************************************************************\
 \Constants
\*****************************************************************************/

/*****************************************************************************\
 \Variables
\*****************************************************************************/

extern XCATHANDLE      PCDB_CatalogHandle;
extern XCATHANDLE      PCDB_TempCatalogHandle;

/*****************************************************************************\
 \Functions bodies
\*****************************************************************************/
PRVFUNC XSTATUS PCDB_InitializeProgInfoToDefaultValues(PCDB_PROG_INFO* prog_info)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitializeProgInfoToDefaultValues)

	XSTATUS 				status = XSTATUS_ERROR;

	XDEBUG_APIENTER_0(0u, "Initialize all prog info to default values");

	prog_info->event_name[0] = '\0';
	prog_info->synopsis[0] = '\0';
	prog_info->pcdb_booking_type = PCDB_INVALID_VALUE;
	prog_info->pcdb_base_type = PCDB_INVALID_VALUE;
	prog_info->pcdb_booking_source = PCDB_INVALID_VALUE;
	prog_info->start_time = PCDB_INVALID_VALUE;
	prog_info->durationReal = PCDB_INVALID_LONG;
	prog_info->program_id = PCDB_INVALID_VALUE;
	prog_info->series_id = PCDB_INVALID_LONG;
	prog_info->signuphandle_id = XSIGNUP_ILLEGAL_ID;
	prog_info->logical_channel_no = PCDB_INVALID_SHORT;
	prog_info->fed = PCDB_INVALID_LONG;
	prog_info->end_time = PCDB_INVALID_LONG;
	prog_info->record_status = PCDB_INVALID_VALUE;
	prog_info->download_status = PCDB_INVALID_VALUE;
	prog_info->reminder_status = PCDB_INVALID_VALUE; 
	prog_info->content_status = PCDB_INVALID_VALUE;
	prog_info->content_type = PCDB_INVALID_VALUE;
	prog_info->locEvent[0] = '\0';
	prog_info->expiration_time = PCDB_INVALID_LONG;
	prog_info->series_group = PCDB_INVALID_LONG;
	prog_info->signup_group = PCDB_INVALID_LONG;
	prog_info->download_endtime = PCDB_INVALID_LONG;
	prog_info->pdlResumeOrder = PCDB_INVALID_VALUE;
	prog_info->pdlListPosition = PCDB_INVALID_VALUE;
	prog_info->serviceName[0] = '\0';
	prog_info->rec_start_time = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.dir[0] = '\0';
	prog_info->non_searchable_fields.eventDuration = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.programSizeInKB = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.utcTimeOffset = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.bookingTime = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.diskQuotaId =  PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.startTimeExt = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.localPlayPosition = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.recordReason = PCDB_INVALID_VALUE;
	prog_info->non_searchable_fields.serivceType = PCDB_INVALID_VALUE;
	prog_info->non_searchable_fields.assetId = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.groupProgId = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.pdl_catalogue_id = PCDB_INVALID_SHORT;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
	prog_info->non_searchable_fields.ucridID = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.pvodExpiryTime = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.med = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.remotePlayPosition = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.ipvodExpiryDate = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.offerId = PCDB_INVALID_LONG;
#endif
	prog_info->non_searchable_fields.disk_EstSize = PCDB_INVALID_LONG;
	prog_info->non_searchable_fields.recordState = PCDB_INVALID_VALUE;
	prog_info->non_searchable_fields.secondary_flags = PCDB_INVALID_MASK;
	
	status = XSTATUS_OK;

	return status;

}


XSTATUS PCDB_PVR_StartRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{

    XDEBUG_DEFINE_FUNC(PCDB_PVR_StartRetriveResultForProgId)

    XUCHAR 					queryString[PCDB_MAX_QUERY_STRING_LENGTH];
    XULONG 					*preparedStatement = NULL;
    XULONG					*ctlgDbHndl = NULL;
    XSTATUS 				status = XSTATUS_ERROR;
    XSTATUS					dbStatus = XSTATUS_ERROR;
    XSTATUS 				lockStatus = XSTATUS_ERROR; 
    XSTATUS                 db_lockStatus = XSTATUS_ERROR; 
    PCDB_SEARCH_SESSION*	pSearchSsn = NULL;
	XUSHORT					queryLen = 0;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
    XBOOL                   is_transcode = 0;
#endif

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    
    /*To Check Whether the Id is Trans ProgID and throw error in that case*/
    status = CATALOG_IsTranscodeProgID(program_id,&is_transcode);
    XERR_CHECK_RAISE((XFALSE == is_transcode),status, XSTATUS_ERROR);
#endif

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    if(status != XSTATUS_OK)    {
        XDEBUG_LOW_REPORT_0(0u, "PCDB_CLIENT_GetSearchSession failed");
    }
    XERR_GO(status == XSTATUS_OK);

#ifdef XTVSER_FEATURE_XTAG
        /* This API should not be called in case of tag autocomplete session */
        XERR_CHECK_RAISE((0 == (pSearchSsn->session_flags & PCDB_SESSION_FLAG_IS_TAG_AUTOCOMPLETE)),status, XSTATUS_ERROR);
#endif

    if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
    {
        lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
        if(lockStatus == XSTATUS_OK) {
            pSearchSsn->bIsCachLocked = XTRUE;
        }
    }
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    											status, XSTATUS_INVALID_HANDLE);

	pSearchSsn->resElement.pvr_resultElement = (PCDB_PROG_INFO*)PCDB_Malloc(sizeof(PCDB_PROG_INFO));
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement != NULL), 
    										   status, XSTATUS_PCDB_OUT_OF_MEMORY);
											   
	status = PCDB_InitializeProgInfoToDefaultValues(pSearchSsn->resElement.pvr_resultElement);
    XERR_GO(status == XSTATUS_OK);


    if(PCDB_SESSION_TYPE_RETRIEVE == pSearchSsn->sessionData.session_type)
    {
        XDEBUG_LOW_REPORT_0(0u, "Retreive Session, Caching from catalog directly");
        status = PCDB_WRAP_CATALOG_FindById(PCDB_TempCatalogHandle, 
                    &(pSearchSsn->resElement.pvr_resultElement->program_handle),
                    program_id);

        if(XSTATUS_OK == status)
    	{
	    XDEBUG_LOW_REPORT_0(0u, "Retrieving Prog Info directly from catalog");
        pSearchSsn->sessionCatHandle = PCDB_TempCatalogHandle;
		pSearchSsn->resElement.pvr_resultElement->program_id = program_id;
		status = PCDB_RetrieveProgInfo(pSearchSsn->resElement.pvr_resultElement, pSearchSsn->resElement.pvr_resultElement->program_handle, pSearchSsn->sessionCatHandle);
		status = PCDB_CLIENT_ReadShortInfo(program_id, pSearchSsn, XFALSE);		
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
			memset(
				pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles,
				0,XCATALOG_MAX_TRANS_PROFILE_IDS* sizeof(XPROGHANDLE));

			status = XCATALOG_FindAllTranscodeBookings(PCDB_TempCatalogHandle,
				pSearchSsn->resElement.pvr_resultElement->program_handle,
				&pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgCount,
				pSearchSsn->resElement.pvr_resultElement->transProgHandleList.transProgHandles);
#endif	
		}
        else
		{
            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_FindById Failed for PCDB_TempCatalogHandle:Status = %d ", status);
			status = XSTATUS_PCDB_EVENT_NOT_FOUND;
            XERR_GO(status == XSTATUS_OK);
        }
    }

    else
    {
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle,
		                &(pSearchSsn->resElement.pvr_resultElement->program_handle),
		                program_id);

        db_lockStatus = PCDB_Lock(dbSemaphoreHandle);
        queryLen = (XUSHORT)sprintf((char*)queryString,"SELECT * FROM %s WHERE pId = %lu;",schema_table_name,program_id);
        status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &ctlgDbHndl);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
        dbStatus = PCDB_PrepareDBStmt(ctlgDbHndl, (XCHAR*)queryString, queryLen,
                                                &preparedStatement, (void*) 0);
    
        XERR_CHECK_RAISE(((NULL != preparedStatement)&&(dbStatus != XSTATUS_ERROR)),
                            status, XSTATUS_PARAM_ERROR);
    
        dbStatus = PCDB_StepDBStmt(preparedStatement);
        XDEBUG_LOW_REPORT_1(0u, "PCDB_StepDBStmt :dbStatus = %d ", dbStatus);
    
    	if((XSTATUS_PCDB_DB_DONE == dbStatus) && (XSTATUS_OK != status))
    	{
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE   
            if(NULL != pSearchSsn->pSearchParam)   {
			    if(0 != (pSearchSsn->session_flags & PCDB_SESSION_FLAG_OFFLINE_CACHED)) {
					XDEBUG_LOW_REPORT_0(0u, "Not in PCDB DB. Fetching properties cached offline");
                    pSearchSsn->resElement.pvr_resultElement->program_id = program_id;
					status = PCDB_CLIENT_ReadShortInfo(program_id, pSearchSsn, XTRUE);
				}
            }
			else {
				XDEBUG_LOW_REPORT_0(0u, "prog ID not found");
				status = XSTATUS_PCDB_EVENT_NOT_FOUND;    
			}
#else   
            XDEBUG_LOW_REPORT_0(0u, "prog ID not found");
			status = XSTATUS_PCDB_EVENT_NOT_FOUND;
            
#endif /*XTVSER_FEATURE_PLANNER_OFFLINE_CACHE*/
    	}
    	else if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStatus) {
#ifndef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE   
    		if(XSTATUS_OK == status) {
#endif
    		pSearchSsn->sessionCatHandle = PCDB_CatalogHandle;
            
    		status = PCDB_CLIENT_ReadPvrIntegerFields(preparedStatement,pSearchSsn);	
    		XERR_GO(status == XSTATUS_OK);

            /*donot put the above integer fields fetch below the string fetch
              should have fetched the language code before the strings are fetched*/
    		status = PCDB_CLIENT_ReadPvrStringFields(preparedStatement,pSearchSsn);	
    		XERR_GO(status == XSTATUS_OK);

    		status = PCDB_CLIENT_ReadPvrBlobFields(preparedStatement,pSearchSsn);	
    		XERR_GO(status == XSTATUS_OK);

    		XDEBUG_LOW_REPORT_1(0u,"The Event is %s",
    		    ((0 != (pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP)) ? "Group Event":"DVR Event"));
#ifndef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE   
    		}
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"Event %d not in catalog , but present in PCDB",program_id);
            }
#endif
    	}

        else     /*dbStatus is an error status*/
        {
            status = XSTATUS_PCDB_DB_EXEC_ERROR;
        }
        XERR_GO(status == XSTATUS_OK);
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT    
        status = PCDB_GetTransProgIds(pSearchSsn,program_id,ctlgDbHndl);
    	XDEBUG_LOW_REPORT_1(0u, "Got Transcoding prog ids return status = %d", status);
        XERR_GO(status == XSTATUS_OK);
        if(XSIGNUP_ILLEGAL_ID != pSearchSsn->resElement.pvr_resultElement->signuphandle_id)   
        {        
            //status = 
            PCDB_GetSignupTranscodeProfileIDs(pSearchSsn);       
        	XDEBUG_LOW_REPORT_1(0u, "PCDB_GetSignupProfileIDs return status = %d", status);
            //XERR_GO(status == XSTATUS_OK);
            
        }
#endif        
#ifdef XTVSER_FEATURE_XTAG 
        status = PCDB_GetTagHandles(pSearchSsn,program_id,ctlgDbHndl);
        XERR_GO(status == XSTATUS_OK);
#endif
    }

    XDEBUG_EXIT_POINT;
    if((status != XSTATUS_OK) &&(pSearchSsn != NULL) && 
       (pSearchSsn->resElement.pvr_resultElement != NULL))
    {
        PCDB_Free(pSearchSsn->resElement.pvr_resultElement);
        pSearchSsn->resElement.pvr_resultElement = NULL;
        XDEBUG_LOW_REPORT_0(0u, "Freed Memory  ");
    }
    if(NULL != preparedStatement)   {
        PCDB_DB_Finalize(preparedStatement);
    }
    if(XSTATUS_OK == db_lockStatus) {
        db_lockStatus = PCDB_Unlock(dbSemaphoreHandle);
    }
    if((eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX) && 
        (XSTATUS_OK != status) && 
        (XSTATUS_OK == lockStatus))
    {
        lockStatus = PCDB_Unlock(pSearchSsn->hSsnSemHndl);
		pSearchSsn->bIsCachLocked = XFALSE;
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	

}

/*===========================================================================*/

XSTATUS PCDB_PVR_StopRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{
	XDEBUG_DEFINE_FUNC(PCDB_PVR_StopRetriveResultForProgId)

	XSTATUS						status = XSTATUS_BAD_PARAMETER;
	PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
	XSTATUS 					lockStatus = X_OK; 

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);
    
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);

    XERR_GO(status == XSTATUS_OK);
	
	if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
	{
	    if(XTRUE == pSearchSsn->bIsCachLocked)    {
	        XDEBUG_LOW_REPORT_0(0u,"Stop called after Start , proper sequence");
	    }
	    else    {
	        status = XSTATUS_ERROR;
	        XDEBUG_LOW_REPORT_0(0u,"Start was a failure , so exit");
	    }
	    XERR_GO(status == XSTATUS_OK);
	}
	pSearchSsn->resElement.pvr_resultElement->program_handle = PCDB_PROGHANDLE_ILLEGAL;
	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);
	XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
														XSTATUS_INVALID_PARAMS);
	if(pSearchSsn->resElement.pvr_resultElement != NULL)
	{
		PCDB_Free(pSearchSsn->resElement.pvr_resultElement);
		pSearchSsn->resElement.pvr_resultElement = NULL;
        status = XSTATUS_OK;
	}
    else    {
        status = XSTATUS_ERROR;
    }

	XDEBUG_EXIT_POINT;
    if((NULL != pSearchSsn) && 
       (eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX))
    {
        if(XTRUE == pSearchSsn->bIsCachLocked)    {
        	lockStatus = PCDB_Unlock(pSearchSsn->hSsnSemHndl);
            pSearchSsn->bIsCachLocked = XFALSE;
        }
    }
	if(lockStatus != X_OK)
	{
		status = XSTATUS_ERROR;
	}
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/
XSTATUS PCDB_PVR_GetPropData (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XDATA *pData)
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropData)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id== program_id),
                                        status, XSTATUS_INVALID_PARAMS);

	switch(prop_num)
	{

#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
        case E_PCDB_PROP_EPG_PRIVATE_DATA:
            /*XERR_CHECK_RAISE((pData->length <= PCDB_EPG_PRIVATE_DATA_MAX_SIZE),
                                                status, XSTATUS_INVALID_PARAMS);*/
            if(pData->length >= PCDB_EPG_PRIVATE_DATA_MAX_SIZE) {
                pData->length = PCDB_EPG_PRIVATE_DATA_MAX_SIZE;
            }
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
            status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_EPG_PRIVATE_DATA , pData);
		   	if(XSTATUS_OK != status)
			{
				XDEBUG_LOW_REPORT_0(0u, "EPG Priv Data  retrievbal Failed");
			}	
			break;
        case E_PCDB_PROP_OPPV_CODE:
            /*XERR_CHECK_RAISE((pData->length <= PCDB_OPPV_CODE_DATA_MAX_SIZE),
                                                status, XSTATUS_INVALID_PARAMS);*/
            if(pData->length >= PCDB_OPPV_CODE_DATA_MAX_SIZE) {
                pData->length = PCDB_OPPV_CODE_DATA_MAX_SIZE;
            }				
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
            status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_OPPV_OPCODE , pData);
		   	if(XSTATUS_OK != status)
			{
                XDEBUG_LOW_REPORT_0(0u, "OPPV CODE Retrieval failed");
			}	
			break;
        case E_PCDB_PROP_PURCHASE_PACKET:
            /*XERR_CHECK_RAISE((pData->length <= PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE),
                                                status, XSTATUS_INVALID_PARAMS);*/
            if(pData->length >= PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE) {
                pData->length = PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE;
            }
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
		   	status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
								E_XCATALOG_PROP_PURCHASE_PACKETS, pData);
		   	if(XSTATUS_OK != status)
			{
				XDEBUG_LOW_REPORT_0(0u, "Purchase packets Retrieval failed");
			}	
            break;			
#endif       
        case E_PCDB_PROP_HEP_VIEWED_STATUS:
            if((pData->length >= PCDB_MAX_HEP_VIEWED_STAT_LENGTH)) {
                pData->length = PCDB_MAX_HEP_VIEWED_STAT_LENGTH;
            }
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
	   		status = XCATALOG_GetPropData(PCDB_CatalogHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
							E_XCATALOG_PROP_VIEWED_STATUS, pData);
	    	if(XSTATUS_OK != status)
			{
				XDEBUG_LOW_REPORT_0(0u, "HEP Viewed status Retrieval failed");
			}
            break;			

        case E_PCDB_PROP_MEDIA_POSTER:
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
            status = PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
                            E_XCATALOG_PROP_MEDIA_POSTER, pData);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Media Poster Retrieval failed");
            }
            break;

        default:
            status = XSTATUS_NOT_SUPPORTED;
            break;
	}
    
    XDEBUG_EXIT_POINT;
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}


/*===========================================================================*/
XSTATUS PCDB_PVR_GetPropString (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _in_out_ PCDB_STRING_DATA *pStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropString)
    		
    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
    XUCHAR*                     tempStr = NULL;
    XUCHAR*                     seriesNm = NULL;    
    XUCHAR*                     plain_collapse_id_string = NULL;
    XULONG                      string_len = 0;    
    XULONG                      tempLangCode = 0;
    XSIGNUP_HANDLE              signupHandle;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
    XUCHAR*                     crid = NULL;	
#endif
#if defined (XTVSER_FEATURE_MRDVR_PCDB_SUPPORT) || defined (SUPPORT_EXTENDED_EVENT_INFO)
    XUCHAR                      temp_string[PCDB_MAX_STRING_LEN] = {'\0'};
    XDATA                       pData;
#endif
XUCHAR                      price_string[PCDB_MAX_STRING_LEN];
#ifdef XTVSER_FEATURE_GRAND_PARENT_SERIES_NAME
    XBOOL                       pVal = XFALSE;
#endif


     XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id== program_id),
                                        status, XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
       case E_PCDB_PROP_EVENT_NAME:
       case E_PCDB_PROP_SUGGESSION_STRING:
    		tempStr = pSearchSsn->resElement.pvr_resultElement->event_name;         
            tempLangCode = pSearchSsn->resElement.pvr_resultElement->lang_code;
            string_len = PCDB_MAX_EVENT_NAME_LENGTH;
             if(E_PCDB_PROP_SUGGESSION_STRING == prop_num)   {
                status = PCDB_Utils_FilterResultString(pSearchSsn->pInputString,&tempStr);
                XERR_CHECK_RAISE((X_OK == status), status, XSTATUS_ERROR);
            }
            break;

    	case E_PCDB_PROP_EXT_EVENT_DESCR:
    		tempStr = pSearchSsn->resElement.pvr_resultElement->synopsis;            
            tempLangCode = pSearchSsn->resElement.pvr_resultElement->synp_lang_code;
            string_len = PCDB_MAX_EVENT_SYNOPSIS_LENGTH;
    		break;

        case E_PCDB_PROP_CHANNEL_NAME:
            tempStr = pSearchSsn->resElement.pvr_resultElement->serviceName;
            if((tempStr[0] == '\0') && (tempStr[1] == '\0') && 
               (PCDB_SET_BIT_DOWNLOAD == pSearchSsn->resElement.pvr_resultElement->pcdb_booking_type)) {
               /*if the event is an IPPV,
                then channel name has to come from configuration*/
                if(PCDB_SEARCH_PROP_FLAG_IS_BTO & pSearchSsn->resElement.pvr_resultElement->extndCriteria) {
                    /*BTO event channel name will be marked as "purchased" for "NEWCO"*/           
                    strncpy(tempStr,PCDB_BTOChannelName,PCDB_MAX_CHANNEL_NAME_LENGTH);
                }
                else {
                    /*IPPV channel name*/
                    strncpy(tempStr,PCDB_VODChannelName,PCDB_MAX_CHANNEL_NAME_LENGTH);
                }
            }
             string_len = PCDB_MAX_CHANNEL_NAME_LENGTH;
             break;

        case E_PCDB_PROP_FOLDER_NAME:
             XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.dir[0] != '\0'),
                                                    status, XSTATUS_ERROR);
             tempStr = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.dir;
             string_len = PCDB_MAX_DIR_PATH_LENGTH;
             break;

        case E_PCDB_PROP_LOCATOR_EVENT:
            XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->locEvent != '\0'),
                                                    status, XSTATUS_ERROR);
            tempStr = pSearchSsn->resElement.pvr_resultElement->locEvent;
            string_len = PCDB_MAX_LOC_EVENT_LENGTH;
			break;
            
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
        case E_PCDB_PROP_CONTENT_SRC_URL:
	  	 	status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle,
									pSearchSsn->resElement.pvr_resultElement->program_handle,
									E_XCATALOG_PROP_CONTENT_SRC_URL,
									(XUCHAR*)temp_string);
	   		if(XSTATUS_OK != status)
			{
				XDEBUG_LOW_REPORT_0(0u, "Content SRC URL Retrieval failed");
			}
            tempStr = temp_string;
            string_len = XCATALOG_MAX_CONTENT_SRC_URL_LEN;
            break;
       case E_PCDB_PROP_SIGNUP_CRID: 
           signupHandle.id  = pSearchSsn->resElement.pvr_resultElement->signuphandle_id;
           signupHandle.row = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.signupHandleRow;
            crid  = PCDB_Malloc(PCDB_MAX_SIGNUP_CRID_SIZE);
            XERR_CHECK_RAISE((NULL != crid ), status, XSTATUS_ERROR);
            
            status = XSIGNUP_GetPropString(PCDB_SignupHandle,
                                            signupHandle, 
                                            E_XSIGNUP_PROP_CRID, crid);
            tempStr = crid;
            XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
            string_len = PCDB_MAX_SIGNUP_CRID_SIZE;
            break;
        case E_PCDB_PROP_XTV_PHY_ASSET_ID:
            pData.data = temp_string;
            pData.length = PCDB_MAX_ASSET_ID_LENGTH;
            status = XCATALOG_GetPropData(PCDB_CatalogHandle, pSearchSsn->resElement.pvr_resultElement->program_handle,
                                          E_XCATALOG_PROP_XTV_S_ASSET_ID, &pData);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Asset ID Retrieval failed");
            }
            tempStr = temp_string;
            string_len = PCDB_MAX_ASSET_ID_LENGTH;
            break;
#endif /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT */

        case E_PCDB_PROP_SERIES_NAME:
            status = XSTATUS_ERROR;
            seriesNm  = PCDB_Malloc(PCDB_MAX_SIGNUP_SHORT_NAME_SIZE);            
            XERR_CHECK_RAISE((NULL != seriesNm ), status, XSTATUS_ERROR);
            if( (XTRUE == PCDB_SignupNameEnabled) 
#ifdef XTVSER_FEATURE_SERIES_NAME_GROUP
            && (PCDB_GROUP_TYPE_SERIES_NAME != pSearchSsn->resElement.pvr_resultElement->group_Type)
#endif
)
            {
                signupHandle.id  = pSearchSsn->resElement.pvr_resultElement->signuphandle_id;
                signupHandle.row = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.signupHandleRow;

                status = XSIGNUP_GetPropString (PCDB_SignupHandle,
                                                signupHandle,
                                                E_XSIGNUP_PROP_SHORT_NAME, seriesNm);

                if(status == XSTATUS_OK)    { 
                     tempStr = seriesNm;
                } 
            }
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
            if(XSTATUS_OK != status) {
#ifdef XTVSER_FEATURE_GRAND_PARENT_SERIES_NAME
                status = PCDB_WRAP_CATALOG_GetPropBool(pSearchSsn->sessionCatHandle,
                                            pSearchSsn->resElement.pvr_resultElement->program_handle,
                                            E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &pVal);
                if ((XSTATUS_OK == status) && (XTRUE == pVal))
                {
                    status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle, 
                                                pSearchSsn->resElement.pvr_resultElement->program_handle,
                                                E_XCATALOG_PROP_PARENT_GROUP_TITLE,
                                                seriesNm);
                    if(status == XSTATUS_OK) {
                        tempStr = seriesNm;
                        if (NULL != tempStr)
                        XDEBUG_LOW_REPORT_1(0u, "Parent Group title name = %s ",tempStr);
                    }
                }
                if((NULL == tempStr) || ((NULL != tempStr) && (tempStr[0] == '\0')))
#endif
                {
                status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle, 
                                            pSearchSsn->resElement.pvr_resultElement->program_handle,
                                            E_XCATALOG_PROP_GROUP_TITLE,
                                            seriesNm);
                if(status == XSTATUS_OK) {
                    tempStr = seriesNm;
                    }
                }
            }
#endif            
            if  ((NULL == tempStr) || ((NULL != tempStr) && (tempStr[0] == '\0'))) {

        		tempStr = pSearchSsn->resElement.pvr_resultElement->event_name;
				/*here you are actually returning event name. so language and encoding to be handled acordingly*/
				prop_num = E_PCDB_PROP_EVENT_NAME; 
                tempLangCode = pSearchSsn->resElement.pvr_resultElement->lang_code;
            }   
           
            string_len = PCDB_MAX_SIGNUP_SHORT_NAME_SIZE;
            break;
            
        case E_PCDB_PROP_SERIES_ID:
            XERR_CHECK_RAISE((0 != pSearchSsn->resElement.pvr_resultElement->series_id),
                                                    status, XSTATUS_ERROR);
            XERR_CHECK_RAISE((XSTATUS_OK == PCDB_Utils_itoa(
                                    pSearchSsn->resElement.pvr_resultElement->series_id, 
                                    PCDB_INTEGER_STRING_LEN,
                                    &plain_collapse_id_string)), status, XSTATUS_ERROR);
            tempStr = plain_collapse_id_string;
            string_len = PCDB_INTEGER_STRING_LEN;
            break;
        case E_PCDB_PROP_SIGNUP_ID:
            XERR_CHECK_RAISE((0 != pSearchSsn->resElement.pvr_resultElement->signuphandle_id),
                                                    status, XSTATUS_ERROR);
            XERR_CHECK_RAISE((XSTATUS_OK == PCDB_Utils_itoa(
                                    pSearchSsn->resElement.pvr_resultElement->signuphandle_id, 
                                    PCDB_INTEGER_STRING_LEN,
                                    &plain_collapse_id_string)), status, XSTATUS_ERROR);
            tempStr = plain_collapse_id_string;
            string_len = PCDB_INTEGER_STRING_LEN;
            break;
	 case E_PCDB_PROP_PRICE_INFO:
			status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle, 
										pSearchSsn->resElement.pvr_resultElement->program_handle,
										E_XCATALOG_PROP_PRICE_STR,
										(XUCHAR*)price_string);
            tempStr = price_string;
            string_len = PCDB_MAX_STRING_LEN;
		break;
#ifdef SUPPORT_EXTENDED_EVENT_INFO
       case E_PCDB_PROP_EXT_EVENT_INFO:
            pData.data = temp_string;
            pData.length = PCDB_MAX_STRING_LEN;
            XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_handle != PCDB_PROGHANDLE_ILLEGAL),
                                                        status, XSTATUS_ERROR);
            status=PCDB_WRAP_CATALOG_GetPropData(pSearchSsn->sessionCatHandle,
                                        pSearchSsn->resElement.pvr_resultElement->program_handle,
                                        E_XCATALOG_PROP_EXTENDED_EVENT_INFO ,
                                        &pData);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "EXTENDED_EVENT_INFO Retrieval failed");
            }
            tempStr = temp_string;
            string_len = PCDB_MAX_STRING_LEN;
            break;
#endif  

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
        case E_PCDB_PROP_GROUP_SET_ID_STR:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->group_string != '\0'),
                status, XSTATUS_ERROR);
            tempStr = pSearchSsn->resElement.pvr_resultElement->group_string;
            string_len = XCATALOG_CONTENT_ID_MAX_LEN;
			break;
#endif

        default:
            status = XSTATUS_NOT_SUPPORTED;
    		break;
    }

    status = PCDB_Utils_GetPropString(tempStr,tempLangCode,
                             prop_num,pStr,string_len,
                             pSearchSsn->pcdbResultEncoding,
                             pSearchSsn->pcdbResultLang);

    XDEBUG_EXIT_POINT;
    if(NULL != plain_collapse_id_string)    {
        PCDB_Free(plain_collapse_id_string);
    }
    if(NULL != seriesNm)    {
        PCDB_Free(seriesNm);
    }
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT    
    if(NULL != crid) {
        PCDB_Free(crid);
    }
#endif
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_PVR_GetPropLong (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XULONG *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropLong)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
		
    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
	XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((pVal != NULL),status, XSTATUS_ERROR);
    
	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);
	XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), status, 
											XSTATUS_INVALID_PARAMS);

	switch(prop_num)
	{
		case E_PCDB_PROP_SERIES_ID:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->series_id!= PCDB_INVALID_VALUE), 
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->series_id;
			break;
		case E_PCDB_PROP_SIGNUP_ID:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->signuphandle_id!= PCDB_INVALID_VALUE), 
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->signuphandle_id;
			break;            
		case E_PCDB_PROP_START_TIME:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->start_time!= PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->start_time;
			break;
		case E_PCDB_PROP_RECORDED_START_TIME:
			XERR_CHECK_RAISE(
				(pSearchSsn->resElement.pvr_resultElement->rec_start_time!= PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->rec_start_time;
			break;
		case E_PCDB_PROP_DURATION:	
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.eventDuration != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.eventDuration;
			break;
		case E_PCDB_PROP_BOOKING_TYPE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->pcdb_booking_type != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			switch(pSearchSsn->resElement.pvr_resultElement->pcdb_booking_type)
			{
				case PCDB_SET_BIT_REMIND:
					*pVal = PCDB_BOOK_TYPE_REMINDER;
					break;
				case PCDB_SET_BIT_RECORD:
				case PCDB_SET_BIT_REC_N_PRIME: /* Recording gets preference over Prime */
					*pVal = PCDB_BOOK_TYPE_RECORDING;
				    break;
				case PCDB_SET_BIT_SW_DOWNLOAD:
					*pVal = PCDB_BOOK_TYPE_SW_DOWNLOAD;
				    break;
				case PCDB_SET_BIT_DOWNLOAD:
					*pVal = PCDB_BOOK_TYPE_DOWNLOAD;
				    break;
				case PCDB_SET_BIT_REM_N_REC:
					*pVal = PCDB_BOOK_TYPE_REMIND_N_RECORD;
				    break;
                case PCDB_SET_BIT_RB_ONLY:
                    *pVal = PCDB_BOOK_TYPE_RB_ONLY;
				    break;
                case PCDB_SET_BIT_PRIME:
                    *pVal = PCDB_BOOK_TYPE_PRIME;
                    break;
                case PCDB_SET_BIT_REM_N_RB:
                    *pVal = PCDB_BOOK_TYPE_REMIND_N_RB;
                    break;
                case PCDB_SET_BIT_REM_N_PRIME:
                    *pVal = PCDB_BOOK_TYPE_REMIND_N_PRIME;
                    break;
				default :
					*pVal = PCDB_BOOK_TYPE_UNDEF;
					break;
			}
			break;
        case E_PCDB_PROP_BASE_BOOKING_TYPE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->pcdb_base_type != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->pcdb_base_type;
			break;
		case E_PCDB_PROP_BOOKING_SOURCE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->pcdb_booking_source != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.pvr_resultElement->pcdb_booking_source;
			break;

        case E_PCDB_PROP_PROGRAM_SIZE_KB:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.programSizeInKB != PCDB_INVALID_LONG),
                                               status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.programSizeInKB;
            break;
        case E_PCDB_PROP_PROP_FLAGS:     
            XERR_CHECK_RAISE(((PCDB_PROP_FLAGS_MASK & 
                  pSearchSsn->resElement.pvr_resultElement->gsrf) != PCDB_INVALID_CHAR), 
    										          status, XSTATUS_ERROR);
            *pVal = (pSearchSsn->resElement.pvr_resultElement->gsrf >> PCDB_PROPFLAGS_SHIFT_BITS) & PCDB_PROP_FLAGS_MASK;
            break;
        case E_PCDB_PROP_UTC_OFFSET:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.utcTimeOffset != PCDB_INVALID_VALUE), 
    										                status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.utcTimeOffset;
            break;
        case E_PCDB_PROP_BOOKING_TIME:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.bookingTime != PCDB_INVALID_VALUE), 
                                                                status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.bookingTime;
             break;

        case E_PCDB_PROP_DISK_QUOTA_ID:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.diskQuotaId != PCDB_INVALID_VALUE), 
                                                                status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.diskQuotaId;
             break;
             
        case E_PCDB_PROP_START_TIME_EXTENSION:
             XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.startTimeExt != PCDB_INVALID_VALUE), 
                                                                     status, XSTATUS_ERROR);
             *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.startTimeExt;
             break;
              
        case E_PCDB_PROP_EXPIRATION_TIME:            
            status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                     E_XCATALOG_PROP_EXPIRATION_TIME, pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Expiry Time Retrieval failed");
            }            
            break;
              
        case E_PCDB_PROP_DURATION_REAL:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->durationReal != PCDB_INVALID_VALUE), 
                                                                           status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->durationReal;
            break;

        case E_PCDB_PROP_LAST_POSITION:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.localPlayPosition != PCDB_INVALID_VALUE), 
                                                                           status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.localPlayPosition;
            break;

        case E_PCDB_PROP_FED:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->fed != PCDB_INVALID_VALUE), 
                                                   status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->fed;
            break;

        case E_PCDB_PROP_END_TIME:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->end_time != PCDB_INVALID_VALUE), 
                                                    status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->end_time;
            break;
                
        case E_PCDB_PROP_RECORD_REASON:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.recordReason != PCDB_INVALID_VALUE),
                                                        status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.recordReason;
            break;

        case E_PCDB_PROP_SERVICE_TYPE:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.serivceType != PCDB_INVALID_VALUE),
                                                 status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.serivceType;
            break;
        case E_PCDB_PROP_RECORD_STATUS:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->record_status != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->record_status;
            break;
        case E_PCDB_PROP_PDL_DOWNLOAD_STATUS:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->download_status!= PCDB_INVALID_VALUE),
                                                status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->download_status;
            break;
		case E_PCDB_PROP_REMINDER_STATUS:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->reminder_status != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->reminder_status;
            break;
        case E_PCDB_PROP_CONTENT_STATUS:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->content_status != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->content_status;
            break;
        case E_PCDB_PROP_PDL_CONTENT_TYPE:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->content_type != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->content_type;
            break;
        case E_PCDB_PROP_DOWNLOAD_END_TIME:
             XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->download_endtime!= PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->download_endtime;
            break;           
		case E_PCDB_PROP_ASSET_ID:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.assetId != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.assetId;
            break;	
		case E_PCDB_PROP_GROUP_PROGRAM_ID:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.groupProgId != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.groupProgId;
            break;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
        case E_PCDB_PROP_UCRID:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.ucridID != PCDB_INVALID_VALUE), 
                                                                       status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.ucridID;
            break;            

        case E_PCDB_PROP_PVOD_EXP_TIME:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.pvodExpiryTime!= PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.pvodExpiryTime;
            break;
        case E_PCDB_PROP_MED:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.med!= PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.med;
            break;
        case E_PCDB_PROP_CLIENT_PLAY_POSITION:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.remotePlayPosition!= PCDB_INVALID_VALUE), 
                                                                           status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.remotePlayPosition;
            break;

        case E_PCDB_PROP_IPVOD_EXP_DATE:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.ipvodExpiryDate!= PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.ipvodExpiryDate;
            break;

        case E_PCDB_PROP_OFFER_ID:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.offerId != PCDB_INVALID_VALUE), 
                                                                     status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.offerId;
            break;
 #endif /*XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/ 
        case E_PCDB_PROP_DISK_ESTIMATED_SIZE:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.disk_EstSize != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.disk_EstSize;
            break;
          
        case E_PCDB_PROP_RECORD_STATE:  
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.recordState != PCDB_INVALID_VALUE), 
                                            status, XSTATUS_ERROR);
            *pVal =(XUCHAR)pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.recordState;
            break;
        case E_PCDB_PROP_GROUP_CHILD_COUNT:
             XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->numberOfCollapsed!= PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
             *pVal = pSearchSsn->resElement.pvr_resultElement->numberOfCollapsed;
            break;
         case E_PCDB_PROP_GROUP_VIEWED_CHILD_COUNT:
             XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->numberOfViewed!= PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
             *pVal = pSearchSsn->resElement.pvr_resultElement->numberOfViewed;
            break;
         case E_PCDB_PROP_GROUP_NONVIEWED_CHILD_COUNT:
            XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->numberOfViewed!= PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
            XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->numberOfCollapsed!= PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
            *pVal = (pSearchSsn->resElement.pvr_resultElement->numberOfCollapsed)-(pSearchSsn->resElement.pvr_resultElement->numberOfViewed);
            break;		
         case E_PCDB_PROP_PDL_LIST_POSITION:
            XERR_CHECK_RAISE(
                    (pSearchSsn->resElement.pvr_resultElement->pdlListPosition!= PCDB_INVALID_VALUE),
                    status, XSTATUS_ERROR);
    		*pVal = pSearchSsn->resElement.pvr_resultElement->pdlListPosition;
    		break;            
         case E_PCDB_PROP_PDL_RESUME_ORDER:
              XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->pdlResumeOrder!= PCDB_INVALID_VALUE),
                                                status, XSTATUS_ERROR);
              *pVal = pSearchSsn->resElement.pvr_resultElement->pdlResumeOrder;
             break;
         case E_PCDB_PROP_PDL_SUSPENSION_REASON:
            status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                    E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,pVal);
            break;
        case E_PCDB_PROP_PDL_SESSION_STATE:
            status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                    E_XCATALOG_PROP_MSP_SESSION_STATE,pVal);
			break;									
		case E_PCDB_PROP_PDL_REORDER_STATUS:
			status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                    E_XCATALOG_PROP_MSP_REORDER_STATUS,pVal);
			break;
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
        case E_PCDB_PROP_GROUP_SET_ID:
            *pVal = pSearchSsn->resElement.pvr_resultElement->group_Id;            
			break;
#endif			
		case E_PCDB_PROP_GROUP_TYPE:
            *pVal = pSearchSsn->resElement.pvr_resultElement->group_Type;
            XDEBUG_LOW_REPORT_3(0u,"PCDB_PVR_GetPropLong <group type:0x%x> <Session Handle:0x%x> <Prog Id:%lu>",
                *pVal, session_handle, program_id);
            break;  
        case E_PCDB_PROP_OFFER_TYPE:
            status = PCDB_WRAP_CATALOG_GetPropNumber(
                        pSearchSsn->sessionCatHandle,
                        pSearchSsn->resElement.pvr_resultElement->program_handle,
                        E_XCATALOG_PROP_PURCHASED_OFFER_TYPE,pVal);
            break;
#ifdef XTVSER_FEATURE_METADATA
        case E_PCDB_PROP_SEASON_NUMBER:
            status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                    E_XCATALOG_PROP_SEASON_NUMBER,pVal);
            break;
        case E_PCDB_PROP_EPISODE_NUMBER:
            status = PCDB_WRAP_CATALOG_GetPropNumber(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
                                    E_XCATALOG_PROP_EPISODE_NUMBER,pVal);
            break;
#endif
        default:
            break;
	}

    XDEBUG_EXIT_POINT;
 
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_PVR_GetPropShort (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUSHORT *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropShort)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), 
    				status, XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
        case E_PCDB_PROP_RATING:
            *pVal = (XUSHORT)(
                (pSearchSsn->resElement.pvr_resultElement->gsrf >> PCDB_RATING_SHIFT_BITS) & PCDB_SHORT_MASK);
            break;
            
        case E_PCDB_PROP_RELEVANCY_SCORE:
            if(pSearchSsn->resElement.pvr_resultElement->relScore != PCDB_INVALID_CHAR)    {
                *pVal = pSearchSsn->resElement.pvr_resultElement->relScore;                
            }
            else {
                *pVal = 0;
            }
            break;
        /*other cases to be added with the increase in properties*/    
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT  
        case E_PCDB_PROP_FECM_ID:
            /*cannot check for PCDB_INVALID_SHORT,  it is default value*/
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.fecmId;
            break;

#endif
        case E_PCDB_PROP_PDL_CATALOGUE_ID:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.pdl_catalogue_id != PCDB_INVALID_SHORT),
                                                status, XSTATUS_ERROR);         
            *pVal = pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.pdl_catalogue_id;
            break;

        case E_PCDB_PROP_LOGICAL_CHANNEL:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.pvr_resultElement->logical_channel_no != PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
         *pVal = pSearchSsn->resElement.pvr_resultElement->logical_channel_no;
          break;
        case E_PCDB_PROP_XCAT_CLIENT_BITS:
            status = PCDB_WRAP_CATALOG_GetPropShort(pSearchSsn->sessionCatHandle,
                        pSearchSsn->resElement.pvr_resultElement->program_handle,
                        E_XCATALOG_PROP_CLIENT_BITS, pVal);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Client bits Retrieval failed");
            }
			break;
        default :
            break;
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_PVR_GetPropChar (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUCHAR *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropChar)
    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), 
    								status, XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
        case E_PCDB_PROP_GENRE :
            *pVal = (XUCHAR)((pSearchSsn->resElement.pvr_resultElement->gsrf >> PCDB_GENRE_SHIFT_BITS) & PCDB_NIBBLE_MASK);
            break;	
     // need to confirm with catalog, catalog added separate property for sub genre
        case E_PCDB_PROP_SUBGENRE:
            *pVal = (XUCHAR)((pSearchSsn->resElement.pvr_resultElement->gsrf >> PCDB_SUB_GENRE_SHIFT_BITS) & PCDB_NIBBLE_MASK);
            break;
        case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
            if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_SD_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_HD_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_3D_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS;
            }
            else if(pSearchSsn->resElement.pvr_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT)
            {
                *pVal = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG;
            }
            break;
        case E_PCDB_PROP_PROP_FLAGS:
            *pVal = (XUCHAR)((pSearchSsn->resElement.pvr_resultElement->gsrf >> PCDB_PROPFLAGS_SHIFT_BITS) & PCDB_BYTE_MASK);
            break;
        default:
            break;
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;
}

/*===========================================================================*/

XSTATUS PCDB_PVR_GetPropBool (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XBOOL *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_GetPropBool)
    		
    XSTATUS status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((pVal != NULL),status, XSTATUS_ERROR);    

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), 
    								status, XSTATUS_INVALID_PARAMS);

    //need to put NULL check condition
    *pVal = XFALSE;
    switch(prop_num)
    {
        case E_PCDB_PROP_FULLY_VIEWED:
            if(PCDB_SEC_PROP_FULLY_VIEWED_FLAG &
                    pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.secondary_flags)
            {
                *pVal = XTRUE;
            }    
            break; 
        case E_PCDB_PROP_ADDED_AS_LINKED:
            if(PCDB_SEC_PROP_IS_LINKED_FLAG &
                    pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.secondary_flags)
            {
                *pVal = XTRUE;
            }    
            break; 
        case E_PCDB_PROP_PURCHASE_PACKET_VALID:
            if(PCDB_SEC_PROP_PURCHASE_PACK_VALID_FLAG &
                   pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.secondary_flags)
            {
               *pVal = XTRUE;
            }    
            break; 
        case E_PCDB_PROP_IS_PLAYING:
            if(PCDB_SEC_PROP_IS_PLAYING_FLAG &
                   pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.secondary_flags)
            {
               *pVal = XTRUE;
            }    
            break;         
        case E_PCDB_PROP_HEP_PURCHASED:
            if(PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
               *pVal = XTRUE;
            }    
            break;
        case E_PCDB_PROP_KEEP:
            if(PCDB_SEARCH_PROP_FLAG_IS_KEEP & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
                *pVal = XTRUE;
            }    
            break; 
        case E_PCDB_PROP_SUBSCRIPTION:
            if(PCDB_SEARCH_PROP_FLAG_IS_SUBSCRIPTION & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
                *pVal = XTRUE;
            }
            break;
        case E_PCDB_PROP_CLEAR:
            if(PCDB_SEARCH_PROP_FLAG_IS_CLEAR & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
                *pVal = XTRUE;
            }
            break;
        case E_PCDB_PROP_MANUAL_RECORD:
            if(PCDB_SEARCH_PROP_FLAG_MAN_RECORD & pSearchSsn->resElement.pvr_resultElement->extndCriteria)
            {
                *pVal = XTRUE;
            }    
            break; 
            
        case E_PCDB_PROP_IPPV:
            if(PCDB_SEARCH_PROP_FLAG_IPPV & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
                *pVal = XTRUE;
            }    
            break;  
            
        case E_PCDB_PROP_OPPV:
             if(PCDB_SEARCH_PROP_FLAG_OPPV & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  

        case E_PCDB_PROP_LOCK_STATUS:
             if(PCDB_SEARCH_PROP_FLAG_IS_LOCKED & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  

         case E_PCDB_PROP_VIEWED:
             if(PCDB_SEARCH_PROP_FLAG_IS_VIEWED & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  

        case E_PCDB_PROP_IS_SFRB:
            if(PCDB_SEARCH_PROP_FLAG_IS_SFRB & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
               *pVal = XTRUE;
            }    
            break;  
			
		case E_PCDB_PROP_IS_REVIEW_BUFFER: 
			if(PCDB_SEARCH_PROP_FLAG_IS_REVIEW_BUFFER & pSearchSsn->resElement.pvr_resultElement->criteria) 
			{ 
				*pVal = XTRUE; 
			}     
			break;  

        case E_PCDB_PROP_STRATEGY_SERIES:
             if(PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;                 
        case E_PCDB_PROP_SIGNUP_BOOKING_SAVE:
             if(PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;              
        case E_PCDB_PROP_USER_SHAREABLE:
             if(PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  
        case E_PCDB_PROP_SYSTEM_SHAREABLE:
             if(PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE & pSearchSsn->resElement.pvr_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  
        case E_PCDB_PROP_IS_COLLAPSED:
            if(PCDB_TRUE_CHAR == pSearchSsn->resElement.pvr_resultElement->bIsCollapsed)
            {   
                *pVal = XTRUE;
            }
            break;
        case E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED:
            if(PCDB_SEARCH_PROP_FLAG_IS_PLAYBACK_RECOMMENDED & pSearchSsn->resElement.pvr_resultElement->criteria)
            {
                *pVal = XTRUE;
            }    
            break;
		case E_PCDB_PROP_IS_TEMP:
			status = PCDB_WRAP_CATALOG_GetPropBool(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle,
							E_XCATALOG_PROP_TEMP, pVal);
			break;
#ifdef  XTVSER_FEATURE_CSTREAMING_SUPPORT          
        case E_PCDB_PROP_IS_STREAMABLE:
             if(PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE & pSearchSsn->resElement.pvr_resultElement->extndCriteria)
             {
                *pVal = XTRUE;
             }    
             break;   
        case E_PCDB_PROP_IS_READY_FOR_STREAMING:
             status = PCDB_WRAP_CATALOG_GetPropBool(pSearchSsn->sessionCatHandle,pSearchSsn->resElement.pvr_resultElement->program_handle, 
                             E_XCATALOG_PROP_IS_READY_FOR_STREAMING, pVal);
             if(XSTATUS_OK != status)
             {
                 XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_IS_READY_FOR_STREAMING retrieval failed");
             }      
             break;
#endif
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
        case E_PCDB_PROP_IS_SIDELOADABLE:
             if(PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE & pSearchSsn->resElement.pvr_resultElement->extndCriteria)
             {
                *pVal = XTRUE;
             }    
             break;
#endif 
        default:
           break;
                
    }
    
    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;
}
/*===========================================================================*/

XSTATUS PCDB_PVR_GetPropXI64 (  _in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XI64 *pVal )
{

    XDEBUG_DEFINE_FUNC(PCDB_GetPropXI64)
            
    XSTATUS                     status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    XUCHAR                      folder_path[PCDB_MAX_STRING_LEN] = {'\0'};
    XUCHAR                      *fileName = folder_path;
    XUSHORT                     SprintfCount = 0;  
    XTVFSFileStatus             file_info;     

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((pVal != NULL),status, XSTATUS_ERROR);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                        status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.pvr_resultElement->program_id == program_id), 
                                    status, XSTATUS_INVALID_PARAMS);

    /*initialize pVal*/
    XI64SetLong(pVal,0,0);

    //need to put NULL check condition

    switch(prop_num)
    {
        case E_PCDB_PROP_PDL_DOWNLOADED_SIZE:

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
			status = PCDB_WRAP_CATALOG_GetPropString(pSearchSsn->sessionCatHandle, pSearchSsn->resElement.pvr_resultElement->program_handle, 
							E_XCATALOG_PROP_FULL_FILE_PATH,(XUCHAR *)folder_path);
			XERR_OK_GO(status);  
            if('\0' != folder_path[0])  {
			    SprintfCount = sprintf(fileName,"%s\\stream.str",folder_path);
            }
#else
            if('\0' != pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.dir[0]) {
                SprintfCount = sprintf((char*)fileName,"%s\\stream.str",
							pSearchSsn->resElement.pvr_resultElement->non_searchable_fields.dir);
            }
#endif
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
        default:
           break;
    }
    
    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;


}

#ifdef XTVSER_FEATURE_XTAG
XSTATUS PCDB_PVR_StartRetriveResultForTagHdl (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XULONG              tag_hdl,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_StartRetriveResultForTagHdl)

    PCDB_SEARCH_SESSION*	    pSearchSsn = NULL;
    XSTATUS                     status = XSTATUS_ERROR;
    XSTATUS                     lockStatus = XSTATUS_ERROR;
    XULONG					    *ctlgDbHndl = NULL;
    XULONG*	                    preparedStatement = NULL;
    XUSHORT                     queryLen = 0;
    XCHAR                       stmt_buffer[PCDB_DB_STMT_LEN];    
	XUCHAR*						tempStr = NULL;
    XSTATUS                     sessionLockStatus = XSTATUS_ERROR;

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Tag Handle = %lu",session_handle, tag_hdl);
    
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);
	if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
	{
		sessionLockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
		if(sessionLockStatus == XSTATUS_OK) {
			pSearchSsn->bIsCachLocked = XTRUE;
		}
	}
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    											status, XSTATUS_INVALID_HANDLE);
    pSearchSsn->resElement.tag_resultElement = (PCDB_TAG_INFO*)PCDB_Malloc(sizeof(PCDB_TAG_INFO));
    XERR_CHECK_RAISE((pSearchSsn->resElement.tag_resultElement != NULL),status, XSTATUS_PCDB_OUT_OF_MEMORY);

    lockStatus = PCDB_Lock(dbSemaphoreHandle);
    queryLen = sprintf((char*)stmt_buffer,"SELECT tagNm,t_lang from tag_table WHERE tagHdl = %d;",
                                        (int)tag_hdl);
    status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &ctlgDbHndl);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    status = PCDB_PrepareDBStmt(ctlgDbHndl, stmt_buffer, 
                                 queryLen, &preparedStatement, (void*) 0);   
    XERR_CHECK_RAISE(((NULL != preparedStatement)&&(status != XSTATUS_ERROR)),
                        status, XSTATUS_ERROR);
    status = PCDB_StepDBStmt(preparedStatement);
    if(status == XSTATUS_PCDB_DB_ROW_FETCHED)
    {           
        status = PCDB_ReadColumnString(preparedStatement,0,
                                       &(tempStr));  
        strncpy((char *)pSearchSsn->resElement.tag_resultElement->tag_name,(const char *)tempStr,XTAG_MAX_TAG_NAME_LENGTH-1);
        pSearchSsn->resElement.tag_resultElement->tag_name[XTAG_MAX_TAG_NAME_LENGTH-1] = '\0';
        status = PCDB_ReadColumnInt(preparedStatement,1,&(pSearchSsn->resElement.tag_resultElement->lang_code));
        pSearchSsn->resElement.tag_resultElement->tag_handle = tag_hdl;
		status = XSTATUS_OK;
    }        
	else 
	{
		XDEBUG_LOW_REPORT_1(0u,"Tag Handle = %u not found in the tag table ",tag_hdl);
		status = XSTATUS_ERROR;
	}

    XDEBUG_EXIT_POINT;
    if(NULL != preparedStatement)   
    {
        PCDB_DB_Finalize(preparedStatement);
    }
    if(XSTATUS_OK == lockStatus)
    {
        PCDB_Unlock(dbSemaphoreHandle);
        lockStatus = XSTATUS_ERROR;
    }
	if((status != XSTATUS_OK) &&(pSearchSsn != NULL) && 
	   (pSearchSsn->resElement.tag_resultElement != NULL))
	{
		PCDB_Free(pSearchSsn->resElement.tag_resultElement);
		pSearchSsn->resElement.tag_resultElement = NULL;
		XDEBUG_LOW_REPORT_0(0u, "Freed Memory  ");
	}
	if((eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX) && 
		(XSTATUS_OK != status) && 
		(XSTATUS_OK == sessionLockStatus))
	{
		lockStatus = PCDB_Unlock(pSearchSsn->hSsnSemHndl);
		pSearchSsn->bIsCachLocked = XFALSE;
	}    

    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	


}


XSTATUS PCDB_PVR_StopRetriveResultForTagHdl (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XULONG              tag_hdl,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{
    XDEBUG_DEFINE_FUNC(PCDB_PVR_StopRetriveResultForTagHdl)

    XSTATUS 					lockStatus = XSTATUS_OK; 
    XSTATUS                     status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION*	    pSearchSsn = NULL;    

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Tag Handle = %lu",session_handle, tag_hdl);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);
    
    if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
    {
        if(XTRUE == pSearchSsn->bIsCachLocked)    {
            XDEBUG_LOW_REPORT_0(0u,"Stop called after Start , proper sequence");
        }
        else    {
            status = XSTATUS_ERROR;
            XDEBUG_LOW_REPORT_0(0u,"Start was a failure , so exit");
        }
        XERR_GO(status == XSTATUS_OK);
    }
    pSearchSsn->resElement.tag_resultElement->tag_handle = XTAG_TAG_HANDLE_ILLEGAL;
    
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.tag_resultElement->tag_handle == tag_hdl), status, 
                                                    XSTATUS_INVALID_PARAMS);
            
    if(pSearchSsn->resElement.tag_resultElement != NULL)
    {
        PCDB_Free(pSearchSsn->resElement.tag_resultElement);
        pSearchSsn->resElement.tag_resultElement = NULL;
        status = XSTATUS_OK;
    }
    else
    {
       status = XSTATUS_ERROR;
    }

    XDEBUG_EXIT_POINT;
    
    if((NULL != pSearchSsn) && 
        (eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX))
    {
        if(XTRUE == pSearchSsn->bIsCachLocked)    {
            lockStatus = PCDB_Unlock(pSearchSsn->hSsnSemHndl);
            pSearchSsn->bIsCachLocked = XFALSE;
        }
    }
    if(lockStatus != XSTATUS_OK)
    {
        status = XSTATUS_ERROR;
    }
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	    

}

#endif
/*=======================================================================*/

