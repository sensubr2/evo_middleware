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
*  Task/Module Name    		 	 : PCDB
*  File Name           			 : pcdb_live.c
*  Author              			 : Sahana Vadwa
*  Creation Date       			 : 12\06\2013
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
#include "xmalloc.h"
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdbif_live.h"
#include "pcdb_version.h"
#include "stdint.h"
#include "system_common.h"
#include "dbengine_api.h"
#include "systemutil_dlist.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "pcdb_db.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xsignup.h"
#include "pwrap_ctlg.h"
#include "pwrap_client.h"

/* Middleware specific headers */
#include "psclite_si_api.h"
#include "type.h"
#include "apitype.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("pcdb_live.c", PCDB);
	
#define PCDB_USED
	
#ifdef PCDB_USED
	
typedef XULONG PCDB_BOOKING_STATUS;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

PRVFUNC XSTATUS PCDB_Retrieve_liveDB_type_n_status(_out_ PCDB_LIVE_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle);
PRVFUNC XSTATUS PCDB_RetrieveLiveDBCriteriaProgInfo(
                                _out_ PCDB_LIVE_PROG_INFO*         pEventInfo,
                                _in_ XPROGHANDLE              programHandle,
                                _in_ XBOOL                    bIsFailed,
								_in_ F_XBOOKING_TYPE          booking_type,
                                _in_ PCDB_BOOKING_STATUS      booking_stat);


/*===========================================================================*/
XSTATUS PCDB_InitLiveHandler(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitLiveHandler)

	XDEBUG_APIENTER_0(0u, "ENTRY");

	PCDB_InitPCatalogModule();
	PCDB_InitPClientModule();

	PCDB_StartRetriveResultForProgIdInternal = PCDB_LIVE_StartRetriveResultForProgId;
	PCDB_StopRetriveResultForProgIdInternal = PCDB_LIVE_StopRetriveResultForProgId;
	PCDB_GetPropDataInternal = PCDB_LIVE_GetPropData;
	PCDB_GetPropStringInternal = PCDB_LIVE_GetPropString;
	PCDB_GetPropLongInternal = PCDB_LIVE_GetPropLong;
	PCDB_GetPropShortInternal = PCDB_LIVE_GetPropShort;
	PCDB_GetPropCharInternal = PCDB_LIVE_GetPropChar;
	PCDB_GetPropBoolInternal = PCDB_LIVE_GetPropBool;
	PCDB_GetPropXI64Internal = PCDB_LIVE_GetPropXI64;

	return X_OK;
}

/*===========================================================================*/
/* @brief: opens a PCatalogue with Reminders filter. 
           Registers with PClient*/
PUBFUNC XSTATUS PCDB_InitLiveResources(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_InitLiveResources) 
        
    XSTATUS     catOpenStat = XSTATUS_ERROR;
    XSTATUS   	status = XSTATUS_ERROR;

    /* Catalog already registered with XTV */
    XERR_CHECK_RAISE((PCDB_CatalogHandle == XCATHANDLE_ILLEGAL), status, XSTATUS_OK);

    catOpenStat = PWRAP_CATALOG_Open(&PCDB_CatalogHandle, (XUCHAR*) PCDB_XCatalogName);
    XERR_CHECK_RAISE((catOpenStat == XSTATUS_OK), status, XSTATUS_ERROR);

    status = PWRAP_CATALOG_FilterSortType(PCDB_CatalogHandle, 
                                E_XFILTER_REMIND, E_XSORT_TIME);
    XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;
    if(status != X_OK)
    {
        if(XSTATUS_OK == catOpenStat)
        {
            PWRAP_CATALOG_Close(PCDB_CatalogHandle);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "Catalog close failed");
        }
    }
	else if(status == X_OK)
	{
        bIsLive_Res_Initialized = XTRUE;
	}
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_FlushLiveSchema(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_FlushLiveSchema) 
    XSTATUS pcdbStat = X_OK;

	pcdbStat = PCDB_QueryUpdateDB(PCDBUpdateDb.dbHandle, (const XCHAR*)"DELETE FROM ctlgtblupdate;",
							NULL, NULL, NULL);
    XERR_CHECK_RAISE((pcdbStat == XSTATUS_OK), pcdbStat, XSTATUS_ERROR);
   
    if(NULL != PCDBUpdateDb.insertStmt) {
        pcdbStat = PCDB_UpdateDB_Finalize(PCDBUpdateDb.insertStmt);
        PCDBUpdateDb.insertStmt = NULL;
    }
    if(NULL != PCDBUpdateDb.deleteUsingProgIdStmt) {
        pcdbStat = PCDB_UpdateDB_Finalize(PCDBUpdateDb.deleteUsingProgIdStmt);
        PCDBUpdateDb.deleteUsingProgIdStmt = NULL;        
    }
    //Finalize the prepared statement to avoid memory leak
    if(NULL != PCDBDb.insertStmt)   {
        pcdbStat = PCDB_DB_Finalize(PCDBDb.insertStmt);
        PCDBDb.insertStmt = NULL;  
    }
    if(NULL != PCDBDb.deleteUsingProgIdStmt)   {
        pcdbStat = PCDB_DB_Finalize(PCDBDb.deleteUsingProgIdStmt);
        PCDBDb.deleteUsingProgIdStmt = NULL;
    }
    

	pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, dropLiveTbl, 
                            NULL, NULL, NULL);
    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, (const XCHAR*)"VACUUM;", 
                        NULL, NULL, NULL);

	/*Clear number of entries*/
	g_num_pcdb_entries = 0;
	pcdbStat = X_OK;

    /*this is unsafe :( better get a call made from engine to do this.*/
    pcdbStat = PCDB_ClearDBHandle();    
    XERR_GO(pcdbStat == XSTATUS_OK);

	pcdb_state = E_PCDB_INT_ST_DB_KILLED;
	
    XDEBUG_EXIT_POINT;
    return pcdbStat;
	
}

/*===========================================================================*/
PUBFUNC XSTATUS PCBD_PCATALOG_GetEventRef (XCATHANDLE 	cat_handle,
			     XPROGHANDLE 	prog_handle,
	                     XLOCATOR_EVENT 	*event_ref)
{
	XDEBUG_DEFINE_FUNC(PCBD_PCATALOG_GetEventRef)
	XDATA xdata;

	xdata.data = (XUCHAR *)event_ref;
	xdata.length = sizeof(XLOCATOR_EVENT);
	return PCDB_WRAP_CATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_InsertIntoLiveDBCtlgTable(_in_ PCDB_LIVE_PROG_INFO*    pEventInfo)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoLiveDBCtlgTable)
    XSTATUS    status = XSTATUS_ERROR;
    XUCHAR*    stringPtr = NULL;
    XSTATUS    lockStatus = XSTATUS_ERROR;
    XULONG     lang_code = 0;
    XBOOL      bIsWideChar = XFALSE;
    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    /* Insert the values into database */
    stringPtr = pEventInfo->event_name;
    if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
    {
        /*See if it is a language code, cut and save it sm where*/
        if(0x10 == *stringPtr)  {
            lang_code |= *stringPtr;
            lang_code <<= 8;
            stringPtr++;
            lang_code |= *stringPtr;
            lang_code <<= 8;
            stringPtr++;
        }
        lang_code |= *stringPtr;
        stringPtr++;
    }
	
    PCDB_Utils_CheckWideChar(lang_code,&bIsWideChar);
#if 0
    /*See if it is a control code, strip it off*/
    if(0xE0 == *stringPtr)  {
        if((0x80 <= *(stringPtr+1)) && (0x9F >= *(stringPtr+1)))
        {
            stringPtr += 2;
        }
    }
    else if((0x80 <= *stringPtr) && (0x9F >= *stringPtr))
    {
        stringPtr++;
    }
#endif

	XDEBUG_LOW_REPORT_6(0u,"PCDB_LIVE_POP:<Pid:%lu><BkTyp:%lu><BsTyp:%lu><BSrc:%lu><RmStat:%lu><GSRF:%lu>",
            pEventInfo->program_id,
            pEventInfo->pcdb_booking_type,
            pEventInfo->pcdb_base_type,
            pEventInfo->pcdb_booking_source,
            pEventInfo->reminder_status,
			pEventInfo->gsrf);

    /*Insert Event Name*/
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt, 
                                  PCDB_PCTLG_TABLE_EVENT_NAME, 
                                  (XCHAR*)stringPtr, 
                                  PCDB_GetByteLen(stringPtr,PCDB_MAX_EVENT_NAME_LENGTH,bIsWideChar));
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_PCTLG_TABLE_GSRF, pEventInfo->gsrf);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_PCTLG_TABLE_BOOKING_TYPE, pEventInfo->pcdb_booking_type);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_PCTLG_TABLE_BASE_TYPE,pEventInfo->pcdb_base_type);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_PCTLG_TABLE_BOOKING_SOURCE,pEventInfo->pcdb_booking_source);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_PCTLG_TABLE_START_TIME, pEventInfo->start_time);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_PCTLG_TABLE_PROG_ID, (XULONG) pEventInfo->program_id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt, 
			    		PCDB_PCTLG_TABLE_CRITERIA, pEventInfo->criteria);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt, 
						PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO, pEventInfo->logical_channel_no);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt, 
						PCDB_PCTLG_TABLE_DURATION, pEventInfo->duration);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_PCTLG_TABLE_REMINDER_STATUS, pEventInfo->reminder_status);
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt, PCDB_PCTLG_TABLE_XLOCATOR, 
                        (XCHAR*)pEventInfo->locEvent,PCDB_MAX_LOC_EVENT_LENGTH);
	status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt, 
                        PCDB_PCTLG_TABLE_LANGUAGE_CODE, lang_code);

    status = PCDB_StepDBStmt(PCDBDb.insertStmt);
    status = PCDB_ResetDBStmt(PCDBDb.insertStmt);
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return status;
    
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_RetrieveLiveDBProgInfo(_out_ PCDB_LIVE_PROG_INFO*   pEventInfo,
                                      _in_ XPROGHANDLE        programHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveLiveDBProgInfo)
        
    XSTATUS     status = XSTATUS_ERROR;
    F_XBOOKING_TYPE     booking_type = F_XBOOKING_TYPE_UNDEF;
    XLOCATOR_EVENT      locEvent;
	XUSHORT             event_id;
	XUSHORT             ser_id;
    XUSHORT             ts_id;
    XUSHORT             nw_id;
    XULONG             eventDuration = 0;
    XUSHORT		        rating = 0;
    XULONG              prop_flags = 0;

	pEventInfo->program_handle = programHandle;

     /*Caching searchable live DB fields*/
    status = PCDB_WRAP_CATALOG_GetPropString(PCDB_CatalogHandle, programHandle,
                        E_XCATALOG_PROP_EVENT_NAME, (XUCHAR*) pEventInfo->event_name);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event Name Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                                   E_XCATALOG_PROP_BOOKING_TYPE,
                                   (XULONG*) &booking_type);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Booking Type Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                        E_XCATALOG_PROP_START_TIME, &pEventInfo->start_time);
    if(XSTATUS_OK != status)
    {
		XDEBUG_LOW_REPORT_0(0u, "Start Time Retrieval failed");
	}

        status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle, 
                                 E_XCATALOG_PROP_DURATION, &pEventInfo->duration);
    if(XSTATUS_OK != status)
        {
        XDEBUG_LOW_REPORT_0(0u, "Duration Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                        E_XCATALOG_PROP_LOGICAL_CHANNEL, (XULONG*)&pEventInfo->logical_channel_no);
    if(XSTATUS_OK != status)
    {
      XDEBUG_LOW_REPORT_0(0u, "Logical channel number  Retrieval failed");
    }

    status = PCBD_PCATALOG_GetEventRef (PCDB_CatalogHandle,
                                  programHandle,
                                  &locEvent);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Locator event retrieval failed");
    }
    else {
        event_id = (XUSHORT)((locEvent.event_id[0] <<8) & PCDB_USHORT_BYTE1_MASK);
        event_id |= (XUSHORT)(locEvent.event_id[1] & PCDB_USHORT_BYTE0_MASK );
        ser_id = (XUSHORT)((locEvent.service_id[0] <<8) & PCDB_USHORT_BYTE1_MASK);
        ser_id |= (XUSHORT)(locEvent.service_id[1] & PCDB_USHORT_BYTE0_MASK );
        ts_id = (XUSHORT)((locEvent.transport_stream_id[0] <<8) & PCDB_USHORT_BYTE1_MASK);
        ts_id |= (XUSHORT)(locEvent.transport_stream_id[1] & PCDB_USHORT_BYTE0_MASK );
        nw_id = (XUSHORT)((locEvent.original_network_id[0] <<8) & PCDB_USHORT_BYTE1_MASK);
        nw_id |= (XUSHORT)(locEvent.original_network_id[1] & PCDB_USHORT_BYTE0_MASK );

        sprintf((char*)pEventInfo->locEvent, "%u,%u,%u,%u",
                                        nw_id, ts_id, ser_id, event_id);
    }
/* ULive02382327 changing to PCDB_WRAP_CATALOG_GetPropNumber for Parental rating */
    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle, 
                        E_XCATALOG_PROP_RATING, &rating);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event rating Retrieval failed");
    }
    
    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle, 
                                    E_XCATALOG_PROP_FLAGS, &prop_flags); 
    if(XSTATUS_OK != status){
        XDEBUG_LOW_REPORT_0(0u, "PROP Flags Retrieval failed");
    }

    prop_flags &= PCDB_PROP_FLAGS_MASK;

    /*clubbing rating and prop_flags in the same field*/   
    pEventInfo->gsrf |= (rating << PCDB_RATING_SHIFT_BITS);
    pEventInfo->gsrf |= (prop_flags << PCDB_PROPFLAGS_SHIFT_BITS);

    PCDB_Retrieve_liveDB_type_n_status(pEventInfo, programHandle);

    return XSTATUS_OK;
        
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_Retrieve_liveDB_type_n_status(_out_ PCDB_LIVE_PROG_INFO* pEventInfo,
                                            _in_  XPROGHANDLE     programHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_Retrieve_liveDB_type_n_status)

    XSTATUS         status              = XSTATUS_ERROR;
    XBOOL           bIsRemind           = XFALSE;
    XBOOL           bIsSoftwareDownload = XFALSE;
    
    F_XBOOKING_TYPE      booking_type = F_XBOOKING_TYPE_UNDEF;
    XREMINDER_BOOKING_STATUS  rem_stat  = E_XREMINDER_BOOKING_STATUS_ILLEGAL;
    XBOOL                     bIsFailed = XFALSE;

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                                   E_XCATALOG_PROP_BOOKING_TYPE,
                                   (XULONG*) &booking_type);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Booking Type Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
                    E_XCATALOG_PROP_STRATEGY_REMIND, &bIsRemind);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS remind checking failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
                    E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &bIsSoftwareDownload);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS SW download checking failed");
    }
    else if(XTRUE == bIsSoftwareDownload){
        XDEBUG_LOW_REPORT_0(0u, "Software Download event");
    }

    if(bIsSoftwareDownload) 
    {
        pEventInfo->pcdb_booking_type = PCDB_BOOK_TYPE_SW_DOWNLOAD;
        pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
    }

    if(bIsRemind)  
    {
        pEventInfo->pcdb_booking_type = PCDB_BOOK_TYPE_REMINDER;
        pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_EPG;

        if(booking_type & F_XBOOKING_TYPE_REMBOOK)      
        {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_REMOTE;
        }
        else 
        {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_USER;
        }
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
                    E_XCATALOG_PROP_IS_FAILED, &bIsFailed);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Is failed checking failed");
    }
    else if(XTRUE == bIsFailed){
        XDEBUG_LOW_REPORT_0(0u, "failed");
    }
    
    /*Retrieve reminder status and criteria*/
    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                            E_XCATALOG_PROP_REMINDER_BOOKING_STATUS, 
                            (XULONG*)&rem_stat);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Reminder booking status Retrieval failed");
    }

    if(bIsFailed && bIsRemind)
    {
        rem_stat = E_PCDB_REMINDER_STATUS_FAILED;
    }

    pEventInfo->reminder_status = rem_stat;
    pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_REMINDER;

    /*Retrieve pId and criteria flag*/
    PCDB_RetrieveLiveDBCriteriaProgInfo(pEventInfo, programHandle,
                            bIsFailed, booking_type, (PCDB_BOOKING_STATUS)rem_stat);
   
    return XSTATUS_OK;
    
}

/*===========================================================================*/
PRVFUNC XSTATUS PCDB_RetrieveLiveDBCriteriaProgInfo(
                                _out_ PCDB_LIVE_PROG_INFO*         pEventInfo,
                                _in_ XPROGHANDLE              programHandle,
                                _in_ XBOOL                    bIsFailed,
								_in_ F_XBOOKING_TYPE          booking_type,
                                _in_ PCDB_BOOKING_STATUS      booking_stat)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveLiveDBCriteriaProgInfo)
        
    XSTATUS      				status = XSTATUS_ERROR;
    XULONG                      streamDef = 0;
    XBOOL                       bIsIppv = XFALSE;
    XBOOL                       bIsOppv = XFALSE;
    XBOOL                       bIsViewed = XFALSE;
    XBOOL						bIsReminder = XFALSE;
    XBOOL                       bIsParentalLock = XFALSE;
    XBOOL                       bIsKeep         = XFALSE;
    XEVENT_STATUS				event_stat = E_XEVENT_STAT_ILLEGAL; 

    /*need fill criteria field by retrieving catalog properties start*/
	status = PCDB_WRAP_CATALOG_GetPropChar(PCDB_CatalogHandle, programHandle,
                    E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,(XUCHAR*) &streamDef);
    
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Stream Definition Retrieval failed");
	}
    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
							E_XCATALOG_PROP_IPPV, &bIsIppv);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "IPPV checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
						E_XCATALOG_PROP_OPPV, &bIsOppv);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "OPPV checking failed");
	}
	
	status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
						E_XCATALOG_PROP_VIEWED, &bIsViewed);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is viewed checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
					E_XCATALOG_PROP_PARENTAL_LOCK, &bIsParentalLock);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "parental lock checking failed");
	}

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, programHandle,
                      E_XCATALOG_PROP_EVENT_STATUS, (XULONG*)&event_stat);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event status Retrieval failed");
    }
	
	status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle, 
                 			E_XCATALOG_PROP_KEEP, &bIsKeep);
    if(XSTATUS_OK != status) {
         XDEBUG_LOW_REPORT_0(0u, "Keep checking failed");
    }
    
    switch(event_stat)
    {
        case E_XEVENT_STAT_REMIND:
        case E_XEVENT_STAT_REMINDED:
        case E_XEVENT_STAT_REMINDER_SHOWN:
            bIsReminder = XTRUE;
            break;
        case E_XEVENT_REMIND_STAT_FAILED:
            bIsReminder = XTRUE;
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_FAILED;
            break;
        default:
            break;
    }

    if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_SD)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_SD_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_HD)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_HD_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_3D)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_3D_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT;
    }
    else if(streamDef == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT;
    }

    if(XTRUE == bIsKeep)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_KEEP;
    }
    if(XTRUE == bIsIppv)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IPPV;
    }
    else if(XTRUE == bIsOppv)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_OPPV;
    }
    else    {
       pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_SUBSCRIPTION |PCDB_SEARCH_PROP_FLAG_IS_CLEAR;
    }
    if(XTRUE == bIsViewed)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_VIEWED;   
    }
    if(XTRUE == bIsParentalLock)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
    }
    if(XTRUE == bIsReminder)    {	
	    pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_REMINDER;
    }
	
    if(XTRUE == bIsFailed)  {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_FAILED;  
    }
    return XSTATUS_OK;    
}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_PopulateLiveDBInternal(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_PopulateLiveDBInternal)
    XSTATUS                 status = X_ERROR;
    XUSHORT                 loopIndex = 0;
    XUSHORT                 insertedElems = 0;
    XPROGHANDLE             programHandle = PCDB_PROGHANDLE_ILLEGAL;
    XPROGHANDLE             nextProgramHandle = PCDB_PROGHANDLE_ILLEGAL;
    PCDB_LIVE_PROG_INFO    	eventInfo;
        

    XDEBUG_APIENTER_0(0u,"Populating Database");

    memset(&programIdQueue, 0, sizeof(PCDB_PROGRAM_ID_QUEUE));

	if((pcdb_state == E_PCDB_INT_ST_INITIALIZED) || 
       (pcdb_state == E_PCDB_INT_ST_DB_KILLED))
    {
		status = PCDB_CreateDB();
		XERR_GO(status == XSTATUS_OK);
        pcdb_state = E_PCDB_INT_ST_DB_CREATED;
        }

	if((pcdb_state == E_PCDB_INT_ST_DB_CREATED) || 
       (pcdb_state == E_PCDB_INT_ST_PVRSCHEMA_FLUSHED))
	{
        status = PCDB_CreateSchema(currentPcdbMode);
        XERR_GO(XSTATUS_OK == status);

        status = PCDB_CreateUpdateCtlgSchema();
        XERR_GO(status == XSTATUS_OK);

        pcdb_state = E_PCDB_INT_ST_LIVSCHEMA_READY;
    }
	

	if(bIsLive_Res_Initialized == XFALSE)
        {
    	/* Init PCatalog and PClient */
    	status = PCDB_InitLiveResources();
    	XERR_GO(status == XSTATUS_OK);
        }

    pcdb_state = E_PCDB_INT_ST_POPULATING_LIVE_DB;
    status = PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATING_LIVE_DB);
    XERR_GO(status == XSTATUS_OK);

    /* Cache all the program ids of events on initialization */
    status = PCDB_WRAP_CATALOG_FindFirstType(PCDB_CatalogHandle,  
                            E_XSORT_NONE, &programHandle);

    if(XINFO_ERR_NO_SUCH_PROG == status)    {
        XDEBUG_LOW_REPORT_0(0u,"no elements in catalog");
        XERR_RAISE(status, XSTATUS_OK); /* return*/
    }
    
    XERR_CHECK_RAISE((X_OK == status), status, X_ERROR); 

    /* Initialize Program ID Cache */
    programIdQueue.num_elems = 0;
    programIdQueue.first_elem_index = 0;

    /* Query and store all the program IDs of the events belonging to PCDB Catalogue */
    while((XSTATUS_OK == status) && (programHandle != PCDB_PROGHANDLE_ILLEGAL))
    {
		status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle,
                                        programHandle,
                                        E_XCATALOG_PROP_PROGRAM_ID,
                                        &(programIdQueue.elem_arr[programIdQueue.num_elems]));
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_GetPropNumber Failed :Status = 0x%x ", status);
        }
        
        programIdQueue.num_elems++;

        status = PCDB_WRAP_CATALOG_FindNextType(PCDB_CatalogHandle, E_XSORT_NONE, 
                                       programHandle, &nextProgramHandle);
        if(XSTATUS_OK != status)
    {
            break;
        }
        programHandle = nextProgramHandle;
        nextProgramHandle = PCDB_PROGHANDLE_ILLEGAL;
    }

     /* Use the Program IDs to query required properties for each event */
    for(loopIndex = 0; loopIndex < programIdQueue.num_elems; loopIndex++)
    {
        programHandle = PCDB_PROGHANDLE_ILLEGAL;

        /* Obtain the Program handle corresponding to the ID */
        status = PCDB_WRAP_CATALOG_FindById(PCDB_CatalogHandle, &programHandle, 
									   programIdQueue.elem_arr[loopIndex]);
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_1(0u, "PCDB_WRAP_CATALOG_FindById Failed :Status = %d ", status);
        }

        /* Retreive the neccessary properties using the Program handle */
        if((status == XSTATUS_OK) && (programHandle != PCDB_PROGHANDLE_ILLEGAL))
        {
            memset(&eventInfo, 0, sizeof(PCDB_LIVE_PROG_INFO));
			eventInfo.program_id = programIdQueue.elem_arr[loopIndex];
            status = PCDB_RetrieveLiveDBProgInfo(&eventInfo, programHandle);

            if(XSTATUS_OK == status)
            {
                /*populate the PCDB database*/
                status = PCDB_InsertIntoLiveDBCtlgTable(&eventInfo);
                if(XSTATUS_OK == status)
                {
                    insertedElems++;
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "PCDB_RetrieveProgInfo Failed :Status = 0x%x ", status);
            }
        }
        else
    {
            XDEBUG_LOW_REPORT_0(0u, "PCDB_RetrieveProgInfo Not Done");
    }
    }   /* End of For loop */

    XDEBUG_LOW_REPORT_2(0u, "PCDB inserted Entry %d/%d from Catalog", insertedElems, 
													programIdQueue.num_elems);

    XDEBUG_EXIT_POINT;

    pcdb_state = E_PCDB_INT_ST_POPULATED_LIVE_DB;
    PCDB_CLIENT_DBStatNotify(PCDB_DB_STATUS_POPULATED_LIVE_DB);    
    g_num_pcdb_entries = insertedElems; /*intial num of entries*/

	/*Register for PClient Notifications after populate*/
	status = PCDB_PClientNotifyRegister(&PCDB_ClientId);
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);

	status = PCDB_WRAP_CATALOG_SetClient(PCDB_CatalogHandle, PCDB_ClientId);
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);

    XDEBUG_APIEXIT_1(0u,"return status %u", status);
    return status;
    
}

/*===========================================================================*/
#endif /* End of PCDB_USED */

