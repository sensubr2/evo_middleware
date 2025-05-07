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
#include "pcdbif_live.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "pcdb_version.h"
#include "dbengine_api.h"

#include "pwrap_ctlg.h"

#ifdef FEATURE_GLOBAL_SEARCH
#include "pcdb_gsaplugin.h"
#endif

/* Middleware specific headers */
#include "psclite_si_api.h"
#include "type.h"
#include "apitype.h"

XDEBUG_DEFINE_FILE("pcdbif_live.c", PCDB);

/*****************************************************************************\
 \Constants
\*****************************************************************************/

/*****************************************************************************\
 \Variables
\*****************************************************************************/

extern XCATHANDLE      PCDB_CatalogHandle;

/*****************************************************************************\
 \Functions bodies
\*****************************************************************************/

PRVFUNC XSTATUS PCDB_InitializeLiveProgInfoToDefaultValues(PCDB_LIVE_PROG_INFO* eventInfo)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitializeLiveProgInfoToDefaultValues)

	XSTATUS stat = XSTATUS_OK;

    eventInfo->duration = PCDB_INVALID_LONG;
    eventInfo->event_name[0] = '\0';
    eventInfo->locEvent[0] = '\0';
    eventInfo->logical_channel_no = PCDB_INVALID_SHORT;
    eventInfo->pcdb_base_type = PCDB_INVALID_VALUE;
    eventInfo->pcdb_booking_source = PCDB_INVALID_VALUE;
    eventInfo->pcdb_booking_type = PCDB_INVALID_VALUE;
    eventInfo->program_id = PCDB_INVALID_VALUE;
    eventInfo->reminder_status = PCDB_INVALID_VALUE;
    eventInfo->start_time = PCDB_INVALID_VALUE;
	
	return stat;

}

XSTATUS PCDB_LIVE_StartRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{

    XDEBUG_DEFINE_FUNC(PCDB_LIVE_StartRetriveResultForProgId)

    XUCHAR 					queryString[PCDB_MAX_QUERY_STRING_LENGTH];
    XULONG 					*preparedStatement = NULL;
    XULONG					*ctlgDbHndl = NULL;
    XSTATUS 				status = XSTATUS_ERROR;
    XSTATUS					dbStatus;
    XSTATUS 				lockStatus = XSTATUS_ERROR; 
    PCDB_SEARCH_SESSION*	pSearchSsn = NULL;
	XUSHORT					queryLen = 0;
    XSTATUS                 db_lockStatus = XSTATUS_ERROR; 

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    if(eCallBk_type == PCDB_CALLBACK_TYPE_CLIENT_CONTEX)
    {
        lockStatus = PCDB_Lock(pSearchSsn->hSsnSemHndl);
        if(lockStatus == XSTATUS_OK) {
            pSearchSsn->bIsCachLocked = XTRUE;
        }
    }
    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    											status, XSTATUS_INVALID_HANDLE);

    pSearchSsn->resElement.live_resultElement = (PCDB_LIVE_PROG_INFO*)PCDB_Malloc(sizeof(PCDB_LIVE_PROG_INFO));
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement != NULL), 
    										   status, XSTATUS_PCDB_OUT_OF_MEMORY);
    status = PCDB_InitializeLiveProgInfoToDefaultValues(pSearchSsn->resElement.live_resultElement);
    XERR_GO(status == XSTATUS_OK);
    
    db_lockStatus = PCDB_Lock(dbSemaphoreHandle);

    queryLen = (XUSHORT)sprintf((char*)queryString,"SELECT * FROM %s WHERE pId = %d;",schema_table_name,program_id);
    status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &ctlgDbHndl);
	XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    status = PCDB_PrepareDBStmt(ctlgDbHndl, (XCHAR*)queryString, queryLen,
                                            &preparedStatement, (void*) 0);
    XERR_CHECK_RAISE(((NULL != preparedStatement)&&(status != XSTATUS_ERROR)),
                        status, XSTATUS_PARAM_ERROR);

    dbStatus = PCDB_StepDBStmt(preparedStatement);
    XDEBUG_LOW_REPORT_1(0u, "PCDB_StepDBStmt :dbStatus = %d ", dbStatus);
    if(XSTATUS_PCDB_DB_DONE == dbStatus)
    {
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE   
        if(NULL != pSearchSsn->pSearchParam)   {
		    if(XTRUE == pSearchSsn->pSearchParam->is_OfflineCacheEn){
				XDEBUG_LOW_REPORT_0(0u, "Not in PCDB DB. Fetching properties cached offline");
                pSearchSsn->resElement.live_resultElement->program_id = program_id;
				status = PCDB_CLIENT_ReadLiveShortInfo(program_id, pSearchSsn, XTRUE);
			}
        }
		else {
			XDEBUG_LOW_REPORT_0(0u, "prog ID not found");
			status = XSTATUS_ERROR;    
		}
#else
        XDEBUG_LOW_REPORT_0(0u, "Not in PCDB DB");
        status = XSTATUS_ERROR; /*Prog ID not found in DB*/
#endif /*XTVSER_FEATURE_PLANNER_OFFLINE_CACHE*/
    }
    
    else if(XSTATUS_PCDB_DB_ROW_FETCHED == dbStatus) {
		pSearchSsn->sessionCatHandle = PCDB_CatalogHandle;
        status = PCDB_CLIENT_ReadLiveIntegerFields(preparedStatement,pSearchSsn);	
        XERR_GO(status == XSTATUS_OK);

        /*donot put the above integer fields fetch below the string fetch
          should have fetched the language code before the strings are fetched*/
        status = PCDB_CLIENT_ReadLiveStringFields(preparedStatement,pSearchSsn);	
    	XERR_GO(status == XSTATUS_OK);

        XDEBUG_LOW_REPORT_1(0u,"The Event is %s",
            ((0 != (pSearchSsn->resElement.live_resultElement->criteria & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP)) ? "Group Event":"DVR Event"));
    }
    
    XDEBUG_EXIT_POINT;
    if((status != XSTATUS_OK) &&(pSearchSsn != NULL) && (pSearchSsn->resElement.live_resultElement != NULL))
	 {
		    PCDB_Free(pSearchSsn->resElement.live_resultElement);
		    pSearchSsn->resElement.live_resultElement = NULL;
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

XSTATUS PCDB_LIVE_StopRetriveResultForProgId (
								_in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type)
{
	XDEBUG_DEFINE_FUNC(PCDB_LIVE_StopRetriveResultForProgId)

	XSTATUS						status = XSTATUS_BAD_PARAMETER;
	PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
	XSTATUS 					lockStatus = X_OK; 

    XDEBUG_APIENTER_2(0u, "Session Handle %lu, Prog Id = %lu",session_handle, program_id);

	status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
	XERR_GO(status == XSTATUS_OK);

	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);

    if(XTRUE == pSearchSsn->bIsCachLocked)    {
        XDEBUG_LOW_REPORT_0(0u,"Stop called after Start , proper sequence");
    }
    else    {
        status = XSTATUS_ERROR;
        XDEBUG_LOW_REPORT_0(0u,"Start was a failure , so exit");
    }
    XERR_GO(status == XSTATUS_OK);

    pSearchSsn->resElement.live_resultElement->program_handle = PCDB_PROGHANDLE_ILLEGAL;
	XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), status, 
														XSTATUS_INVALID_PARAMS);
	if(pSearchSsn->resElement.live_resultElement != NULL)
	{
		PCDB_Free(pSearchSsn->resElement.live_resultElement);
		pSearchSsn->resElement.live_resultElement = NULL;
	}
	status = XSTATUS_OK;
	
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
XSTATUS PCDB_LIVE_GetPropData (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XDATA *pData)
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropData)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
    DVB_EVENT_REF		        event_ref;
    XUSHORT						nw_id = 0;
	XUSHORT						t_id = 0;
	XUSHORT						ser_id = 0;
	XUSHORT						ev_id = 0;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id== program_id),
                                        status, XSTATUS_INVALID_PARAMS);

	XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.live_resultElement->locEvent), status, XSTATUS_INVALID_PARAMS);
    
    sscanf((char *)pSearchSsn->resElement.live_resultElement->locEvent, "%u,%u,%u,%u",
									 &nw_id, &t_id, &ser_id, &ev_id);
    event_ref.original_network_id = nw_id;
	event_ref.transport_stream_id = t_id;
	event_ref.service_id = ser_id;
	event_ref.event_id = ev_id;
    
	switch(prop_num)
	{
 
		case E_PCDB_PROP_EPG_PRIVATE_DATA:			
			if(pData->length >= PCDB_EPG_PRIVATE_DATA_MAX_SIZE) {
                pData->length = PCDB_EPG_PRIVATE_DATA_MAX_SIZE;
            }
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
			status = PCATALOG_GetSIPropData(pSearchSsn->sessionCatHandle,
											&event_ref,
											E_XCATALOG_PROP_EPG_PRIVATE_DATA,
											pData);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "EPG Priv Data Retrieval failed");
            }
            break;

		case E_PCDB_PROP_OPPV_CODE:
			if(pData->length >= PCDB_OPPV_CODE_DATA_MAX_SIZE) {
                pData->length = PCDB_OPPV_CODE_DATA_MAX_SIZE;
            }				
            XERR_CHECK_RAISE((NULL != pData->data), status, XSTATUS_INVALID_PARAMS);
            status = PCATALOG_GetSIPropData(pSearchSsn->sessionCatHandle,
											&event_ref,
                    E_XCATALOG_PROP_OPPV_OPCODE, pData);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "OPPV Code Retrieval failed");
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
XSTATUS PCDB_LIVE_GetPropString (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _in_out_ PCDB_STRING_DATA *pStr)
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropString)
    		
    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
    XUCHAR*                     tempStr = NULL;
    XUCHAR*                     seriesNm = NULL;    
    XUCHAR*                     plain_collapse_id_string = NULL;
    XULONG                      string_len = 0;    
	XULONG						lang_code = 0;
	XUCHAR                      temp_string[PCDB_MAX_EVENT_SYNOPSIS_LENGTH] = {'\0'};
	DVB_EVENT_REF		        event_ref;
    XUSHORT						nw_id = 0;
	XUSHORT						t_id = 0;
	XUSHORT						ser_id = 0;
	XUSHORT						ev_id = 0;
    
    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);
    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id== program_id),
                                        status, XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
       case E_PCDB_PROP_EVENT_NAME:
       case E_PCDB_PROP_SUGGESSION_STRING:
    		tempStr = pSearchSsn->resElement.live_resultElement->event_name;
            lang_code = pSearchSsn->resElement.live_resultElement->lang_code;
            string_len = PCDB_MAX_EVENT_NAME_LENGTH;
             if(E_PCDB_PROP_SUGGESSION_STRING == prop_num)   {
                status = PCDB_Utils_FilterResultString(pSearchSsn->pInputString,&tempStr);
                XERR_CHECK_RAISE((X_OK == status), status, XSTATUS_ERROR);
            }
            break;

        case E_PCDB_PROP_LOCATOR_EVENT:
            XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->locEvent != '\0'),
                                                    status, XSTATUS_ERROR);
            tempStr = pSearchSsn->resElement.live_resultElement->locEvent;
            string_len = PCDB_MAX_LOC_EVENT_LENGTH;
			break;
                     
		case E_PCDB_PROP_EXT_EVENT_DESCR:
			XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.live_resultElement->locEvent), status, XSTATUS_INVALID_PARAMS);
            
			sscanf((char *)pSearchSsn->resElement.live_resultElement->locEvent, "%u,%u,%u,%u",
									 &nw_id, &t_id, &ser_id, &ev_id);
            event_ref.original_network_id = nw_id;
        	event_ref.transport_stream_id = t_id;
        	event_ref.service_id = ser_id;
        	event_ref.event_id = ev_id;

			status = PCATALOG_GetSIPropString(pSearchSsn->sessionCatHandle,
											&event_ref,
											E_XCATALOG_PROP_EXT_EVENT_DESCR,
											(XUCHAR*)temp_string);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Synopsis Retrieval failed");
            }

			tempStr = temp_string;
			string_len = PCDB_MAX_EVENT_SYNOPSIS_LENGTH;
			if((0x01 <= *tempStr) && (0x1F >= *tempStr))
			{
				/*See if it is a language code, cut and save it sm where*/
				if(0x10 == *tempStr)  {
					lang_code |= *tempStr;
					lang_code <<= 8;
					tempStr++;
					lang_code |= *tempStr;
					lang_code <<= 8;
					tempStr++;
				}
				lang_code |= *tempStr;
				tempStr++;
			}
            break;
                     
        default:
            status = XSTATUS_NOT_SUPPORTED;
    		break;
    }
    status = PCDB_Utils_GetPropString(tempStr,lang_code,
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
    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}

/*===========================================================================*/

PUBFUNC XSTATUS PCDB_LIVE_GetPropLong (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XULONG *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropLong)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
	DVB_EVENT_REF				event_ref;
    XUSHORT						nw_id = 0;
	XUSHORT						t_id = 0;
	XUSHORT						ser_id = 0;
	XUSHORT						ev_id = 0;
		
    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu Prop = %u",session_handle, program_id, prop_num);

	status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
	XERR_GO(status == XSTATUS_OK);
	
	XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
									status, XSTATUS_INVALID_HANDLE);
	XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), status, 
											XSTATUS_INVALID_PARAMS);
	
	switch(prop_num)
	{
		case E_PCDB_PROP_START_TIME:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->start_time!= PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.live_resultElement->start_time;
			break;
		case E_PCDB_PROP_SERVICE_TYPE:
			XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.live_resultElement->locEvent), status, XSTATUS_INVALID_PARAMS);
            
			sscanf((char *)pSearchSsn->resElement.live_resultElement->locEvent, "%u,%u,%u,%u",
									 &nw_id, &t_id, &ser_id, &ev_id);
            event_ref.original_network_id = nw_id;
        	event_ref.transport_stream_id = t_id;
        	event_ref.service_id = ser_id;
        	event_ref.event_id = ev_id;
            
            status = PCATALOG_GetSIPropNumber(pSearchSsn->sessionCatHandle,
											&event_ref,
                                            E_XCATALOG_PROP_SERVICE_TYPE, pVal);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Service Type Retrieval failed");
            }
            break;
		case E_PCDB_PROP_BOOKING_TYPE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->pcdb_booking_type != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.live_resultElement->pcdb_booking_type;
			break;
        case E_PCDB_PROP_BASE_BOOKING_TYPE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->pcdb_base_type != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.live_resultElement->pcdb_base_type;
			break;
		case E_PCDB_PROP_BOOKING_SOURCE:
			XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->pcdb_booking_source != PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
			*pVal = pSearchSsn->resElement.live_resultElement->pcdb_booking_source;
			break;                
		case E_PCDB_PROP_DURATION:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->duration!= PCDB_INVALID_VALUE),
                                                    status, XSTATUS_ERROR);
           
            *pVal = pSearchSsn->resElement.live_resultElement->duration;
            break;
		case E_PCDB_PROP_END_TIME:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->start_time!= PCDB_INVALID_VALUE),
                                                            status, XSTATUS_ERROR);
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->duration != PCDB_INVALID_VALUE), 
                                                    status, XSTATUS_ERROR);
            *pVal = ((pSearchSsn->resElement.live_resultElement->start_time) + ((pSearchSsn->resElement.live_resultElement->duration)/1000));
            break;
		case E_PCDB_PROP_REMINDER_STATUS:
            XERR_CHECK_RAISE(
            (pSearchSsn->resElement.live_resultElement->reminder_status != PCDB_INVALID_VALUE), 
                                                         status, XSTATUS_ERROR);
            *pVal = pSearchSsn->resElement.live_resultElement->reminder_status;
            break;
        case E_PCDB_PROP_PROP_FLAGS:     
            XERR_CHECK_RAISE(((PCDB_PROP_FLAGS_MASK & 
                  pSearchSsn->resElement.live_resultElement->gsrf) != PCDB_INVALID_CHAR), 
    										          status, XSTATUS_ERROR);
            *pVal = (pSearchSsn->resElement.live_resultElement->gsrf >> PCDB_PROPFLAGS_SHIFT_BITS) & PCDB_PROP_FLAGS_MASK;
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

PUBFUNC XSTATUS PCDB_LIVE_GetPropShort (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUSHORT *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropShort)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), 
    				status, XSTATUS_INVALID_PARAMS);

    switch(prop_num)
    {
		case E_PCDB_PROP_RATING:
            *pVal = (XUSHORT)(
                (pSearchSsn->resElement.live_resultElement->gsrf >> PCDB_RATING_SHIFT_BITS) & PCDB_SHORT_MASK);
            break;

        case E_PCDB_PROP_RELEVANCY_SCORE:
            if(pSearchSsn->resElement.live_resultElement->relScore != PCDB_INVALID_CHAR)    {
                *pVal = pSearchSsn->resElement.live_resultElement->relScore;                
            }
            else {
                *pVal = 0;
            }
            break;
        /*other cases to be added with the increase in properties*/    

        case E_PCDB_PROP_LOGICAL_CHANNEL:
            XERR_CHECK_RAISE(
                (pSearchSsn->resElement.live_resultElement->logical_channel_no != PCDB_INVALID_SHORT),
                                               status, XSTATUS_ERROR);
         *pVal = pSearchSsn->resElement.live_resultElement->logical_channel_no;
          break;
                 
        default :
			status = XSTATUS_NOT_SUPPORTED;
            break;
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_1(0u, "return status %u", status);
    return status;	
}


/*===========================================================================*/

PUBFUNC XSTATUS PCDB_LIVE_GetPropChar (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XUCHAR *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropChar)

    XSTATUS 					status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;
	XULONG						genre = 0;
	XULONG						streamDef = 0;
	DVB_EVENT_REF				event_ref;
    XUSHORT						nw_id = 0;
	XUSHORT						t_id = 0;
	XUSHORT						ser_id = 0;
	XUSHORT						ev_id = 0;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), 
    								status, XSTATUS_INVALID_PARAMS);
	switch(prop_num)
    { 
		case E_PCDB_PROP_GENRE :
		case E_PCDB_PROP_SUBGENRE:
			XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.live_resultElement->locEvent), status, XSTATUS_INVALID_PARAMS);

			sscanf((char *)pSearchSsn->resElement.live_resultElement->locEvent, "%u,%u,%u,%u",
									 &nw_id, &t_id, &ser_id, &ev_id);
            event_ref.original_network_id = nw_id;
        	event_ref.transport_stream_id = t_id;
        	event_ref.service_id = ser_id;
        	event_ref.event_id = ev_id;

            status = PCATALOG_GetSIPropChar(pSearchSsn->sessionCatHandle, &event_ref,
											 E_XCATALOG_PROP_GENRE, (XUCHAR*)&genre);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Genre Retrieval failed");
            }
			if(prop_num == E_PCDB_PROP_GENRE)
			{
				*pVal = (XUCHAR)((genre & PCDB_UPPER_NIBBLE_MASK) >> PCDB_XCAT_GENRE_SHIFT);
			}
			else	/*Extract sub-genre info*/
			{
				*pVal = (XUCHAR)(genre & PCDB_NIBBLE_MASK);
			}
            break;

		case E_PCDB_PROP_PROP_FLAGS:	
            *pVal = (XUCHAR)((pSearchSsn->resElement.live_resultElement->gsrf >> PCDB_PROPFLAGS_SHIFT_BITS) & PCDB_BYTE_MASK);
            break;

		case E_PCDB_PROP_STREAM_DEFINITION_TYPE:
			XERR_CHECK_RAISE((NULL != pSearchSsn->resElement.live_resultElement->locEvent), status, XSTATUS_INVALID_PARAMS);

			sscanf((char *)pSearchSsn->resElement.live_resultElement->locEvent, "%u,%u,%u,%u",
									 &nw_id, &t_id, &ser_id, &ev_id);
            event_ref.original_network_id = nw_id;
        	event_ref.transport_stream_id = t_id;
        	event_ref.service_id = ser_id;
        	event_ref.event_id = ev_id;

            status = PCATALOG_GetSIPropChar(pSearchSsn->sessionCatHandle, &event_ref,
											 E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XUCHAR*)&streamDef);
			if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Stream Definition Retrieval failed");
            }
			if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_SD)    {
				*pVal = PCDB_SEARCH_PROP_FLAG_SD_EVENT;
			}
			else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_HD)    {
				*pVal = PCDB_SEARCH_PROP_FLAG_HD_EVENT;
			}
			else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_3D)    {
				*pVal = PCDB_SEARCH_PROP_FLAG_3D_EVENT;
			}
			else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)    {
				*pVal = PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT;
			}
            else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10)    {
                *pVal = PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT;
            }
            else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS)    {
                *pVal = PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT;
            }
            else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG)    {
                *pVal = PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT;
            }
            break;
    }

    XDEBUG_EXIT_POINT;

    XDEBUG_APIEXIT_1(0u, "return status %u", status);;
    return status;
}

/*===========================================================================*/

XSTATUS PCDB_LIVE_GetPropBool (
							_in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XBOOL *pVal )
{
    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropBool)
    		
    XSTATUS status = XSTATUS_ERROR;
    PCDB_SEARCH_SESSION* 		pSearchSsn = NULL;

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
    									status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), 
    								status, XSTATUS_INVALID_PARAMS);
    //need to put NULL check condition
    *pVal = XFALSE;
    switch(prop_num)
    {       
        case E_PCDB_PROP_KEEP:
            if(PCDB_SEARCH_PROP_FLAG_IS_KEEP & pSearchSsn->resElement.live_resultElement->criteria)
            {
                *pVal = XTRUE;
            }    
            break; 
 
        case E_PCDB_PROP_CLEAR:
            if(PCDB_SEARCH_PROP_FLAG_IS_CLEAR & pSearchSsn->resElement.live_resultElement->criteria)
            {
                *pVal = XTRUE;
            }
            break;

        case E_PCDB_PROP_LOCK_STATUS:
             if(PCDB_SEARCH_PROP_FLAG_IS_LOCKED & pSearchSsn->resElement.live_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  

         case E_PCDB_PROP_VIEWED:
             if(PCDB_SEARCH_PROP_FLAG_IS_VIEWED & pSearchSsn->resElement.live_resultElement->criteria)
             {
                *pVal = XTRUE;
             }    
             break;  
        default:
           break;
                
    }
    
    XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;
}
/*===========================================================================*/
XSTATUS PCDB_LIVE_GetPropXI64 (  _in_ const PCDB_SESSION_HANDLE session_handle,
							_in_ XPROGRAM_ID program_id,
							_in_ PCDB_PROP prop_num,
							_out_ XI64 *pVal )
{

    XDEBUG_DEFINE_FUNC(PCDB_LIVE_GetPropXI64)
	
	XSTATUS status = XSTATUS_ERROR;
	PCDB_SEARCH_SESSION*        pSearchSsn = NULL;
    //XUCHAR                      folder_path[PCDB_MAX_STRING_LEN] = {0};
    //XUCHAR                      *ptrTemp_string = folder_path;
    //XUSHORT                     SprintfCount = 0;  
    //XTVFSFileStatus             file_info;     

    XDEBUG_APIENTER_3(0u, "Session Handle %lu, Prog Id = %lu, Prop = %u",session_handle, program_id, prop_num);

    status = PCDB_CLIENT_GetSearchSession(session_handle,&pSearchSsn);
    XERR_GO(status == XSTATUS_OK);

    XERR_CHECK_RAISE((pVal != NULL),status, XSTATUS_ERROR);

    XERR_CHECK_RAISE((session_handle == pSearchSsn->hSessionHandle), 
                                        status, XSTATUS_INVALID_HANDLE);
    XERR_CHECK_RAISE((pSearchSsn->resElement.live_resultElement->program_id == program_id), 
                                    status, XSTATUS_INVALID_PARAMS);
    //need to put NULL check condition
	
	//currently there is no handling for live mode
	
	XDEBUG_EXIT_POINT;
    
    XDEBUG_APIEXIT_1(0u, "return status %u", status);

	return status;
}
