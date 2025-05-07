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
*  File Name           			 :pcdb.c
*  Author              			 : Jithendra Devegowda
*  Creation Date       			 :18\10\2011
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
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
#include "pcdb_group.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(PCDB)
XDEBUG_DEFINE_FILE("pcdb.c", PCDB);

#define PCDB_USED

#ifdef PCDB_USED

typedef XULONG PCDB_BOOKING_STATUS;

PCDB_PROGRAM_ID_QUEUE	programIdQueue;


/*****************************************************************************\
  \Constants
\*****************************************************************************/
		/* PCDB Schema and Prepared Statement Queries */
XCHAR* schema_table_name = NULL;
XCHAR* pvrTable = (XCHAR*)"pvr_tbl";

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
XCHAR* liveTable = (XCHAR*)"live_tbl";

XCHAR* queryCreateLiveTable = (XCHAR*)"CREATE TABLE live_tbl(ename TEXT, \n"
                                      "xLoc TEXT, \n"
                                      "gsrf INTEGER, \n"
                                      "b_type INTEGER, \n"
                                      "b_basetyp INTEGER, \n"
                                      "b_src INTEGER, \n"
                                      "stime INTEGER, \n"
                                      "pId INTEGER PRIMARY KEY, \n"
                                      "criflag INTEGER, \n"
                                      "ChNo INTEGER, \n"
                                      "remStat INTEGER, \n"
                                      "e_Lang INTEGER, \n"
                                      "duration INTEGER, \n"
                                      "exCriFlag INTEGER);";

XCHAR* liveQueryInsert = (XCHAR*)"INSERT OR REPLACE INTO live_tbl(ename, xLoc, gsrf, \n"
                                 "b_type, b_basetyp, b_src, stime, pId, criflag, ChNo, \n"
                                 "remStat, e_Lang, duration, exCriFlag) \n"
                                 "VALUES(:A,:B,:C,:D,:E,:F,:G,:H,:I,:J,:K,:L,:M,:N)";

        /* Query to prepare Delete-Using-Program-ID statement for live table*/
XCHAR* liveQueryDelete = (XCHAR*)"DELETE FROM live_tbl WHERE pId = :A;";

        /*Query to prepare Delete-All-contents-of-the-table statement for live*/
XCHAR*	liveQueryDeleteAll = (XCHAR*)"DELETE FROM live_tbl;";

XCHAR* dropLiveTbl = (XCHAR*)"DROP TABLE live_tbl;";
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

XCHAR* transcode_table_name = "transcode_tbl";

/* Query string to create transcode table  schema*/
/*!!! WARNING !!! */
/*the field names has to be unique across transcode_tbl and pvr_tbl*/
/*!!! WARNING !!! */
XCHAR*  queryCreateTransTbl = (XCHAR*)"CREATE TABLE transcode_tbl(tpId INTEGER PRIMARY KEY, \n"
                                                    "tBookStat INTEGER, \n"
                                                    "tCompTime INTEGER, \n"
                                                    "tSessionState INTEGER, \n"
                                                    "tLstPos INTEGER, \n"
                                                    "srcpId INTEGER, \n"
                                                    "FOREIGN KEY (srcpId) REFERENCES pvr_tbl(pId));";

/* Query string to  insert an entry in a  transcode table*/
XCHAR* queryInsertTrans     = (XCHAR*)"INSERT OR REPLACE INTO transcode_tbl(tpId,tBookStat,tCompTime,tSessionState,tLstPos,srcpId) \n"
                            "VALUES(:A,:B,:C,:D,:E,:F);";

/* Query string  to delete an entry from transcode table*/
XCHAR*	queryTransDelete = (XCHAR*)"DELETE FROM transcode_tbl WHERE tpId=:A;";


/*Query string to drop the transcode table */
XCHAR* dropTranscodeTbl = (XCHAR*)"DROP TABLE transcode_tbl;";

#endif


#ifdef XTVSER_FEATURE_XTAG

XCHAR* tag_table_name = "tag_table";

/* Query String to create the tag table*/
XCHAR* queryCreateTagTbl = (XCHAR*)"CREATE TABLE tag_table(tagHdl INTEGER PRIMARY KEY, \n"
												  "t_Lang INTEGER, \n"
                                                  "tagNm TEXT);";

/*Query String to insert an entry into tag table*/
XCHAR* queryInsertTag = (XCHAR*)"INSERT OR REPLACE INTO tag_table(tagHdl,t_Lang,tagNm) \n"
                       "VALUES(:A,:B,:C);";

/*Query String to delete an entry from tag table*/
XCHAR* queryDeleteTag = (XCHAR*)"DELETE FROM tag_table WHERE tagHdl=:A;";

/*Query String to drop the tag table */
XCHAR* dropTagTbl = (XCHAR*)"DROP TABLE tag_table;";

#endif
XCHAR*	queryCreatePvrTable = (XCHAR*)"CREATE TABLE pvr_tbl(ename TEXT, \n"
                                      "xLoc TEXT, \n"
                                      "gsrf INTEGER, \n"
                                      "b_type INTEGER, \n"
                                      "b_basetyp INTEGER, \n"
                                      "b_src INTEGER, \n"
                                      "stime INTEGER, \n"
                                      "pId INTEGER PRIMARY KEY, \n"
                                      "criflag INTEGER, \n"
                                      "ChNo INTEGER, \n"
                                      "remStat INTEGER, \n"
                                      "e_Lang INTEGER, \n"
                                      "durationReal INTEGER, \n"
                                      "exCriFlag INTEGER, \n"
                                      "synp TEXT, \n"
                                      "serId INTEGER, \n"
                                      "fed INTEGER, \n"
                                      "etime INTEGER, \n"
                                      "recStat INTEGER, \n"
                                      "dwnStat INTEGER, \n"
                                      "cStat INTEGER, \n"
                                      "cType INTEGER, \n"
                                      "expTime INTEGER, \n"
                                      "SerGroup INTEGER, \n"
                                      "SigGroup INTEGER, \n"
                                      "dwnEndTime INTEGER, \n"
                                      "signId INTEGER, \n"
                                      "resOrder INTEGER, \n"
                                      "serviceNm TEXT, \n"
                                      "recSTime INTEGER, \n"
                                      "synp_Lang INTEGER, \n"
                                      "tagLb  INTEGER, \n"
                                      "tagUb  INTEGER, \n"
                                      "lstPos INTEGER, \n"
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
                                      "g_Id INTEGER, \n" /*group ID*/
                                      "g_Typ INTEGER, \n" /*Group_type*/
                                      "sG_Id INTEGER, \n" /*subgroup_id*/
#endif
#ifdef XTVSER_FEATURE_METADATA
                                      "ep_no INTEGER, \n"
                                      "seas_no INTEGER, \n"
#endif
                                      "epgInfo INTEGER, \n"
                                      "serviceType INTEGER, \n"

                                      "e_blob BLOB, \n"
                                      "archCont INTEGER );";


		/*Query to prepare Insert Statement for pvr table*/
XCHAR*	pvrQueryInsert = (XCHAR*)"INSERT OR REPLACE INTO pvr_tbl(ename,xLoc,gsrf, b_type, \n"
        "b_basetyp, b_src, stime, pId, criflag, ChNo,remStat,e_Lang, durationReal,  exCriFlag, \n"
        "synp, serId, fed, etime, recStat, dwnStat, cStat, cType, expTime, SerGroup, SigGroup, \n"
        "dwnEndTime, signId, resOrder, serviceNm, recSTime, \n"
        "synp_Lang, tagLb, tagUb, lstPos, \n"
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
        "g_Id, g_Typ, sG_Id, \n" /*group ID, group Type,subgroup_id*/
#endif
#ifdef XTVSER_FEATURE_METADATA
        "ep_no, seas_no, \n"
#endif
        "epgInfo, serviceType, e_blob, archCont) \n"
        "VALUES(:A,:B,:C,:D,:E,:F,:G,:H,:I,:J,:K,:L,:M,:N,:O,:P,:Q,:R,:S,:T,:U,:V,:W,:X,:Y,:Z,:AA,:AB,:AC,:AD,:AE,:AF,:AG,:AH,\n"
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
        " :AI,:AJ,:AK,\n" /*group ID,subgroup_id*/
#endif
#ifdef XTVSER_FEATURE_METADATA
        " :AL, :AM,\n" /*episode_no,season_no*/
#endif
        ":AN,:AO,:AP,:AQ);";

		/* Query to prepare Delete-Using-Program-ID statement */
XCHAR*	pvrQueryDelete = (XCHAR*)"DELETE FROM pvr_tbl WHERE pId=:A;";

		/*Query to prepare Delete-All-contents-of-the-table statement*/
XCHAR*	pvrQueryDeleteAll = (XCHAR*)"DELETE FROM pvr_tbl;";

XCHAR* dropPvrTbl = (XCHAR*)"DROP TABLE pvr_tbl;";

const char* Pcdb_VersionString = XTVSER_VERSION_STRING("PCDB", PCDB_VERSION);
#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
	XUSHORT offline_Cache_ssn_count = 0;
#endif


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* PCDB Client Related Varialbes */
XCHAR*							PCDB_XCatalogName = (XCHAR*)"PCDB_CATALOG";
XCHAR*							PCDB_TempCatalogName = (XCHAR*)"PCDB_TEMPCAT";
XCHAR*                                            PCDB_Signupname = (XCHAR*)"PCDB_SIGNUP";
#ifdef XTVSER_FEATURE_XTAG
XCHAR*                          PCDB_XTagname = (XCHAR*)"PCDB_XTAG";
#endif
XCLIENT_ID                      PCDB_ClientId = 0;
PCDB_XCATALOG_NOTIFY_INFO       PCDB_Notification;

/* Catalog Database Related Variables */
XCATHANDLE              PCDB_CatalogHandle = XCATHANDLE_ILLEGAL;
XCATHANDLE              PCDB_TempCatalogHandle = XCATHANDLE_ILLEGAL;
XSIGNUP_LIST_HANDLE     PCDB_SignupHandle = XSIGNUP_LIST_ILLEGAL;
#ifdef XTVSER_FEATURE_XTAG
XTAG_VIEW_HANDLE        PCDB_XTagHandle   = XTAG_VIEW_HANDLE_ILLEGAL;
#endif
PCDB_INT_ST             pcdb_state = E_PCDB_INT_ST_UNDEF;
XULONG                  currentPcdbMode = PCDB_SYSTEM_MODE_NONE;
XBOOL                   bIsPVR_Res_Initialized = XFALSE;
XBOOL                   bIsLive_Res_Initialized = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/*List of function pointers for live and pvr retreive result functionality*/


XSTATUS (*PCDB_StartRetriveResultForProgIdInternal)(
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ const XPROGRAM_ID         program_id,
                            _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
XSTATUS (*PCDB_StopRetriveResultForProgIdInternal) (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ const XPROGRAM_ID         program_id,
                            _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
XSTATUS (*PCDB_GetPropDataInternal)(
                        _in_ const PCDB_SESSION_HANDLE session_handle,
                        _in_ XPROGRAM_ID program_id,
                        _in_ PCDB_PROP prop_num,
                        _out_ XDATA *pData);
XSTATUS (*PCDB_GetPropStringInternal) (
                        _in_ const PCDB_SESSION_HANDLE session_handle,
                        _in_ XPROGRAM_ID program_id,
                        _in_ PCDB_PROP prop_num,
                        _in_out_ PCDB_STRING_DATA *pStr);
XSTATUS (*PCDB_GetPropLongInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XULONG *pVal );
XSTATUS (*PCDB_GetPropShortInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XUSHORT *pVal );
XSTATUS (*PCDB_GetPropCharInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XUCHAR *pVal );
XSTATUS (*PCDB_GetPropBoolInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XBOOL *pVal );
XSTATUS (*PCDB_GetPropXI64Internal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XI64 *pVal );


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/* Functions used to retrieve the results */
PRVFUNC XSTATUS PCDB_RetrieveSearchableProgInfo(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  catHandle);

PRVFUNC XSTATUS PCDB_RetrieveCriteriaProgInfo(
                                _out_ PCDB_PROG_INFO*         pEventInfo,
                                _in_ XPROGHANDLE              programHandle,
								_in_ XCATHANDLE		          catHandle,
                                _in_ XBOOL                    bIsManRec,
                                _in_ XBOOL                    bIsFailed,
								_in_ F_XBOOKING_TYPE          booking_type,
                                _in_ PCDB_BOOKING_STATUS      booking_stat);

PRVFUNC XSTATUS PCDB_RetrieveContentType(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  catHandle);

PRVFUNC XSTATUS PCDB_RetrieveNonSearchableProgInfo(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  catHandle);

extern XSTATUS LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(_in_  XUCHAR* event_name_string,
                                                             _out_ XUCHAR*  group_name,  _out_ BOOLEAN *  is_group_name_signaled);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

XSTATUS PCDB_InitPVRHandler(void)
{
	XDEBUG_DEFINE_FUNC(PCDB_InitPVRHandler)

	XDEBUG_APIENTER_0(0u, "ENTRY");

	PCDB_InitXCatalogModule();
	PCDB_InitXClientModule();

	PCDB_StartRetriveResultForProgIdInternal = PCDB_PVR_StartRetriveResultForProgId;
	PCDB_StopRetriveResultForProgIdInternal = PCDB_PVR_StopRetriveResultForProgId;
	PCDB_GetPropDataInternal = PCDB_PVR_GetPropData;
	PCDB_GetPropStringInternal = PCDB_PVR_GetPropString;
	PCDB_GetPropLongInternal = PCDB_PVR_GetPropLong;
	PCDB_GetPropShortInternal = PCDB_PVR_GetPropShort;
	PCDB_GetPropCharInternal = PCDB_PVR_GetPropChar;
	PCDB_GetPropBoolInternal = PCDB_PVR_GetPropBool;
	PCDB_GetPropXI64Internal = PCDB_PVR_GetPropXI64;

	return X_OK;
}

/*===========================================================================*/
/* Queries for all program ids from the XTV catalogue and retrieves
   required information for each event one-by-one */
PUBFUNC XSTATUS PCDB_PopulatePvrDatabase(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_PopulatePvrDatabase)

    XSTATUS                 status = X_OK;
    XBOOL                   bIs_cat_locked = XFALSE;
    XUSHORT                 loopIndex = 0;
    XUSHORT                 insertedElems = 0;
    XPROGHANDLE             programHandle = PCDB_PROGHANDLE_ILLEGAL;
    XPROGHANDLE             nextProgramHandle = PCDB_PROGHANDLE_ILLEGAL;
    PCDB_PROG_INFO    		eventInfo;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XBOOL                    is_transcode = 0;
    PCDB_TRANSCODE_PROG_INFO transcode_event_info;
#endif
    XDEBUG_APIENTER_0(0u,"Populating Database");

    memset(&programIdQueue, 0, sizeof(PCDB_PROGRAM_ID_QUEUE));

    XERR_CHECK_RAISE((bIsPVR_Res_Initialized == XTRUE), status, XSTATUS_ERROR);

    /* Cache all the program ids of events on initialization */
    XERR_CHECK_RAISE(
        (X_OK == PCDB_WRAP_CATALOG_Lock(PCDB_CatalogHandle)), status, X_ERROR);
    bIs_cat_locked = XTRUE;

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

    XERR_CHECK_RAISE(
        (X_OK == PCDB_WRAP_CATALOG_Unlock(PCDB_CatalogHandle)), status, X_ERROR);
    bIs_cat_locked = XFALSE;

    /* Use the Program IDs to query required properties for each event */
    for(loopIndex = 0; loopIndex < programIdQueue.num_elems; loopIndex++)
    {
        XERR_CHECK_RAISE(
            (X_OK == PCDB_WRAP_CATALOG_Lock(PCDB_CatalogHandle)), status, X_ERROR);
        bIs_cat_locked = XTRUE;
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
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
           /* Check whether it is a record or transcode entry*/
           status = CATALOG_IsTranscodeProgID(programIdQueue.elem_arr[loopIndex],&is_transcode);
           if((XSTATUS_OK == status) && (XTRUE == is_transcode))
           {
                memset(&transcode_event_info, 0, sizeof(PCDB_TRANSCODE_PROG_INFO));
                transcode_event_info.program_id = programIdQueue.elem_arr[loopIndex];
                status = PCDB_RetrieveTranscodeProgInfo(&transcode_event_info, programHandle);
                XERR_CHECK_RAISE(
                    (X_OK == PCDB_WRAP_CATALOG_Unlock(PCDB_CatalogHandle)), status, X_ERROR);
                bIs_cat_locked = XFALSE;
                if(XSTATUS_OK == status)
                {
                    /*populate the PCDB database*/
                    status = PCDB_InsertIntoTranscodeTable(&transcode_event_info);
                    if(XSTATUS_OK == status)
                    {
                        insertedElems++;
                    }
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u, "PCDB_RetrieveTranscodeProgInfo Failed :Status = 0x%x ", status);
                }
           }
           else
           {
#endif
            memset(&eventInfo, 0, sizeof(PCDB_PROG_INFO));
			eventInfo.program_id = programIdQueue.elem_arr[loopIndex];
            status = PCDB_RetrieveProgInfo(&eventInfo, programHandle, PCDB_CatalogHandle);

            XERR_CHECK_RAISE(
                (X_OK == PCDB_WRAP_CATALOG_Unlock(PCDB_CatalogHandle)), status, X_ERROR);
            bIs_cat_locked = XFALSE;

            if(XSTATUS_OK == status)
            {
                /*populate the PCDB database*/
                status = PCDB_InsertIntoPvrDBCtlgTable(&eventInfo);
                if(XSTATUS_OK == status)
                {
                    insertedElems++;
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "PCDB_RetrieveProgInfo Failed :Status = 0x%x ", status);
            }
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT
            }
#endif
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "PCDB_RetrieveProgInfo Not Done");
            XERR_CHECK_RAISE(
                (X_OK == PCDB_WRAP_CATALOG_Unlock(PCDB_CatalogHandle)), status, X_ERROR);
            bIs_cat_locked = XFALSE;
        }
    }   /* End of For loop */

    XDEBUG_LOW_REPORT_2(0u, "PCDB inserted Entry %d/%d from Catalog", insertedElems,
													programIdQueue.num_elems);

    XDEBUG_EXIT_POINT;
    if(XTRUE == bIs_cat_locked)   {
        PCDB_WRAP_CATALOG_Unlock(PCDB_CatalogHandle);
    }

    g_num_pcdb_entries = insertedElems; /*intial num of entries*/

    XDEBUG_APIEXIT_1(0u,"return status %u", status);
    return status;

}

/*===========================================================================*/
/* @brief: opens an XTV catalogue with RECORDED_PROGRAMS filter.
           Registers with XClient*/
PUBFUNC XSTATUS PCDB_InitPvrResources(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_InitPvrResources)

    XSTATUS     catOpenStat = XSTATUS_ERROR;
    XSTATUS   	status = XSTATUS_ERROR;
    XSTATUS	    tempCatOpenStat = XSTATUS_ERROR;


    /* Catalog already registered with XTV */
    XERR_CHECK_RAISE((PCDB_CatalogHandle == XCATHANDLE_ILLEGAL), status, XSTATUS_OK);

    catOpenStat = PWRAP_CATALOG_Open(&PCDB_CatalogHandle, (XUCHAR*) PCDB_XCatalogName);
    XERR_CHECK_RAISE((catOpenStat == XSTATUS_OK), status, XSTATUS_ERROR);

    /* To put the new filter here . This will provide recorded items first followed by transcoded items.
        This is required to meet the foreign key constraint of transcoding table*/
    status = PWRAP_CATALOG_FilterSortType(PCDB_CatalogHandle,
                                E_XFILTER_TRANSJOPADB_NOT_HIDDEN_TEMP, E_XSORT_PROGRAM_ID );
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);

	/* Unfiltered Catalog */
    XERR_CHECK_RAISE((PCDB_TempCatalogHandle == XCATHANDLE_ILLEGAL), status, XSTATUS_OK);

    tempCatOpenStat = PWRAP_CATALOG_Open(&PCDB_TempCatalogHandle, (XUCHAR*) PCDB_TempCatalogName);
    XERR_CHECK_RAISE((tempCatOpenStat == XSTATUS_OK), status, XSTATUS_ERROR);

/*To be checked if DVRLite needs this*/
//#ifndef XTVSER_FEATURE_NO_INTERNAL_DISK

    status = XSIGNUP_Open(&PCDB_SignupHandle,(XSTRING)PCDB_Signupname);
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);

//#endif

#ifdef XTVSER_FEATURE_XTAG
/* Open a view on XTAG DB*/
    status = XTAG_Open(&PCDB_XTagHandle,(XSTRING)PCDB_XTagname,E_XTAG_FILTER_NONE,E_XTAG_SORT_NAME_ASCENDING);
    XERR_CHECK_RAISE((status == XSTATUS_OK),  status, XSTATUS_ERROR);
#endif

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

        if(XSTATUS_OK == tempCatOpenStat)
        {
            PWRAP_CATALOG_Close(PCDB_TempCatalogHandle);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "Unfiltered Catalog close failed");
        }

    }
	else if(status == X_OK)
	{
        bIsPVR_Res_Initialized = XTRUE;
    }
    return status;
}


/*===========================================================================*/
/* @brief: closes the XTV catalogue or PCatalog for PVR or Live modes respectively.
           Unregisters with XClient or Pclient for PVR or Live modes respectively*/
PUBFUNC XSTATUS PCDB_TermResources(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_TermResources)

    XSTATUS   	pcdbStat = XSTATUS_ERROR;
	XBOOL		isOpen = XFALSE;

	pcdbStat = PCDB_WRAP_CLIENT_IsOpen(PCDB_ClientId, &isOpen);
	XERR_GO(pcdbStat == XSTATUS_OK);
	if(isOpen == XTRUE)
	{
		pcdbStat = PCDB_WRAP_CLIENT_Close(PCDB_ClientId);
		XERR_GO(pcdbStat == XSTATUS_OK);

		pcdbStat = PCDB_WRAP_CLIENT_Delete(PCDB_ClientId);
		XERR_GO(pcdbStat == XSTATUS_OK);

	if(PCDB_CatalogHandle != XCATHANDLE_ILLEGAL)
	{
		pcdbStat = PWRAP_CATALOG_Close(PCDB_CatalogHandle);
		XERR_GO(pcdbStat == XSTATUS_OK);
	       }

        if (PCDB_TempCatalogHandle != XCATHANDLE_ILLEGAL)
        {
            pcdbStat = PWRAP_CATALOG_Close(PCDB_TempCatalogHandle);
			XERR_GO(pcdbStat == XSTATUS_OK);
		}

	}

	/*TO BE CHECKED*/
#ifndef XTVSER_FEATURE_NO_INTERNAL_DISK
    pcdbStat = XSIGNUP_Close(PCDB_SignupHandle);
	XERR_GO(pcdbStat == XSTATUS_OK);
#endif

	XDEBUG_EXIT_POINT;
	PCDB_CatalogHandle = XCATHANDLE_ILLEGAL;
	PCDB_TempCatalogHandle = XCATHANDLE_ILLEGAL;
	PCDB_ClientId = 0;
	return pcdbStat;
}

/*===========================================================================*/
/* @brief : Creates the Database for storing XCATALOG events
            and Initiates database population */
PUBFUNC XSTATUS PCDB_CreateDB()
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateDB)

    XSTATUS status = X_OK;

	/*Open DB and get the handle used in PCDB context*/
    status = PCDB_GetDBHandle(PCDB_DB_TYPE_CATALOG, &PCDBDb.dbHandle);
	XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);

	status = PCDB_GetDBHandle(PCDB_DB_TYPE_UPDATE, &PCDBUpdateDb.dbHandle);
	XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);

    XDEBUG_EXIT_POINT;

    return status;
}
/*===========================================================================*/
/*TODO if TMPFS_SUPPORT is enabled:
WARNING!!!
PCDB_FlushPVRSchema:while porting to main, we might face problem;
because PVR schema is flushed from PCDB thread;
when Power management changes comes in, we have to close the DB and reopen it;
so the list of handles also have to be removed;
so by the time populate is called by ENGINE, this should be done;
this will be come a bottleneck*/
PUBFUNC XSTATUS PCDB_FlushPVRSchema(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_FlushPVRSchema)
    XSTATUS pcdbStat = X_OK;

    XDEBUG_LOW_REPORT_0(0u, "PCDB_FlushPVRSchema");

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
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    pcdbStat = PCDB_DB_Finalize(PCDBDb.insertTransStmt);
    PCDBDb.insertTransStmt = NULL;
    pcdbStat = PCDB_DB_Finalize(PCDBDb.deleteUsingTransProgIdStmt);
    PCDBDb.deleteUsingTransProgIdStmt = NULL;
#endif
#ifdef XTVSER_FEATURE_XTAG
	if(NULL != PCDBDb.insertTagStmt)   {
    pcdbStat = PCDB_DB_Finalize(PCDBDb.insertTagStmt);
    PCDBDb.insertTagStmt = NULL;
	}
	if(NULL != PCDBDb.deleteTagStmt)   {
    pcdbStat = PCDB_DB_Finalize(PCDBDb.deleteTagStmt);
    PCDBDb.deleteTagStmt = NULL;
	}
    /* Drop TAG table */
    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, dropTagTbl,
                               NULL, NULL, NULL);
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/* Drop transcode table */
    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, dropTranscodeTbl,
                            NULL, NULL, NULL);
#endif

    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, dropPvrTbl,
                        NULL, NULL, NULL);

#ifdef    XTVSER_FEATURE_GROUP_PROP_IN_HDD
    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, dropGrpTbl,
                    NULL, NULL, NULL);

#endif

    pcdbStat = PCDB_QueryDB(PCDBDb.dbHandle, (const XCHAR*)"VACUUM;",
                            NULL, NULL, NULL);

	/*Clear number of entries*/
	g_num_pcdb_entries = 0;
	pcdbStat = X_OK;

    pcdbStat = PCDB_ClearDBHandle();
    XERR_GO(pcdbStat == XSTATUS_OK);

	pcdb_state = E_PCDB_INT_ST_DB_KILLED;

    XDEBUG_EXIT_POINT;
    return pcdbStat;

}

/*===========================================================================*/
PUBFUNC XSTATUS PCDB_TermDB(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_TermDB)
    XSTATUS pcdbStat = X_ERROR;

    pcdbStat = PCDB_CloseDB(PCDBDb.dbHandle); /*need to check whether db memory completely destroys or not
												table data memory as well*/
	/*pcdbStat = PCDB_CloseUpdateDB(PCDBUpdateDb.dbHandle);*/
	PCDBDb.dbHandle = NULL;
	//PCDBUpdateDb.dbHandle = NULL;

    pcdb_state = E_PCDB_INT_ST_DB_KILLED;
    return pcdbStat;
}

/*===========================================================================*/

/* This function retrieves the required propeties of a program from transcode DB and stores it in a locally defined structure*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

PUBFUNC XSTATUS PCDB_RetrieveTranscodeProgInfo(_out_ PCDB_TRANSCODE_PROG_INFO*   pTranscode_info,
										_in_ XPROGHANDLE trans_Prog_Handle)
{

    XDEBUG_DEFINE_FUNC(PCDB_RetrieveTranscodeProgInfo)

    XSTATUS                     status = XSTATUS_ERROR;
    XBOOL                       bIsFailed = XFALSE;


    status = PCDB_WRAP_CATALOG_GetPropShort(PCDB_CatalogHandle, trans_Prog_Handle,
                        E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, (XUSHORT*)&pTranscode_info->booking_status);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode Booking status Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, trans_Prog_Handle,
                        E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME, &pTranscode_info->completion_time);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode Completion time Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, trans_Prog_Handle,
                    E_XCATALOG_PROP_IS_FAILED, &bIsFailed);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Is failed checking failed");
    }
    if(XTRUE == bIsFailed){
        XDEBUG_LOW_REPORT_1(0u, "transcode Prog_ID:%lu is failed", pTranscode_info->program_id);
        pTranscode_info->booking_status = PCDB_TRANSCODE_BOOKING_STATUS_FAILED;
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, trans_Prog_Handle,
                        E_XCATALOG_PROP_MSP_SESSION_STATE, &pTranscode_info->session_state);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode MSP Session state Retrieval failed");
    }


    status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, trans_Prog_Handle,
                        E_XCATALOG_PROP_MSP_LIST_POSITION, &pTranscode_info->list_position);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode MSP List Position Retrieval failed");
    }

	status = PCDB_WRAP_CATALOG_GetPropNumber(PCDB_CatalogHandle, trans_Prog_Handle,
                        E_XCATALOG_PROP_SOURCE_PROG_ID, &pTranscode_info->src_program_id);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode Source Program ID Retrieval failed");
    }

    return XSTATUS_OK;
}

#endif

/*============================================================================*/

/* Retrieves the required XCATALOG properties for an event and stores
   it in a locally defined structure */
PUBFUNC XSTATUS PCDB_RetrieveProgInfo(_out_ PCDB_PROG_INFO*   pEventInfo,
                                      _in_ XPROGHANDLE        programHandle,
									  _in_ XCATHANDLE		  catHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveProgInfo)

    XSTATUS     status = XSTATUS_OK;

    pEventInfo->program_handle = programHandle;
    PCDB_RetrieveSearchableProgInfo(pEventInfo,
                                        programHandle, catHandle);
    PCDB_RetrieveNonSearchableProgInfo(pEventInfo,
                                        programHandle, catHandle);

    return status;
}

PRVFUNC XSTATUS PCDB_RetrieveSearchableProgInfo(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  pcdbCatHandle)

{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveSearchableProgInfo)
    XSTATUS                     status = XSTATUS_ERROR;
    XUCHAR*     pUTF8_String = NULL;
    XULONG      ret_length = 0;
    XULONG		                genre = 0;
    XUSHORT		                rating = 0;
	/*XULONG		            subGenre = 0;*/
    XULONG                      prop_flags = 0;
	BOOLEAN                     is_group_name_signaled = FALSE;
    XLOCATOR_EVENT              locEvent;
    XUSHORT                     event_id;
    XUSHORT                     ser_id;
    XUSHORT                     ts_id;
    XUSHORT                     nw_id;
    F_XBOOKING_TYPE             booking_type = F_XBOOKING_TYPE_UNDEF;
    static XUCHAR               temp_str[PCDB_MAX_EVENT_SYNOPSIS_LENGTH];
    XUCHAR*                     stringPtr = temp_str;
    XULONG                      lang_code = 0;
    XULONG                      lang_code_len = 0;
    XULONG                      temp_long_val;
#ifdef XTVSER_FEATURE_XTAG
    XI64                        tag_info;
#endif
    XDATA                       pData;
    XUCHAR                      epg_private_data[PCDB_EPG_PRIVATE_DATA_MAX_SIZE];
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    XUCHAR                      *g_string = NULL;
    XULONG                      *g_Id = 0UL;
    PCDB_GROUP_TYPE              g_Type = PCDB_GROUP_TYPE_UNDEF;
    PCDB_GROUP_TYPE              temp_group_type = PCDB_GROUP_TYPE_UNDEF;
#endif

    /*Caching searchable fields*/
    status = PCDB_WRAP_CATALOG_GetPropString(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_EVENT_NAME, stringPtr);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event Name Retrieval failed");
    }

    else {
        /* Insert the values into database */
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
                lang_code_len+= 2;
            }
            lang_code |= *stringPtr;
            stringPtr++;
            lang_code_len++;
        }
        pEventInfo->lang_code = lang_code;
        memcpy(pEventInfo->event_name, stringPtr,
                            (PCDB_MAX_EVENT_NAME_LENGTH - lang_code_len));

        stringPtr = temp_str;
        lang_code_len = 0;
        lang_code = 0;

        memset(stringPtr, '\0', PCDB_MAX_EVENT_SYNOPSIS_LENGTH);
    }
    status = PCDB_WRAP_CATALOG_GetPropString(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_EXT_EVENT_DESCR, stringPtr);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event Synopsis Retrieval failed");
    }
    else {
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
                lang_code_len+= 2;
            }
            lang_code |= *stringPtr;
            stringPtr++;
            lang_code_len++;
        }
        pEventInfo->synp_lang_code = lang_code;
        memcpy(pEventInfo->synopsis, stringPtr,
                            (PCDB_MAX_EVENT_SYNOPSIS_LENGTH - lang_code_len));
    }
    status = CATALOG_GetEventRef (pcdbCatHandle,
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

        sprintf((char *)pEventInfo->locEvent, "%u,%u,%u,%u",
                                        nw_id, ts_id, ser_id, event_id);
    }
    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                   E_XCATALOG_PROP_BOOKING_TYPE,
                                   (XULONG*) &booking_type);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Booking Type Retrieval failed");
    }

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
/* To achieve grouping based on group name signalling for Pushed events. Introducing this for Tatasky */
#ifdef XTVSER_FEATURE_SERIES_NAME_GROUP
    if (booking_type & F_XBOOKING_TYPE_PUSH)
    {
         pEventInfo->group_Type = PCDB_GROUP_TYPE_SERIES_NAME;

        /* Converts the string to  UTF8. Required to support unicode event name  which has to be converted to UTF 8 before inserting into group table */
        if(XSTATUS_OK == PCDB_Utils_ConvertStringEncoding(pEventInfo->event_name,pEventInfo->lang_code, SYSTEMSTRING_ENCODING_UTF8, PCDB_MAX_EVENT_NAME_LENGTH ,&ret_length,&pUTF8_String))
        {
            /* Extracts the group name*/
            status = LPS_API_XSignupExtractGroupNameFromUTF8EncodedString(pUTF8_String,  &pEventInfo->group_string, &is_group_name_signaled);
            if(is_group_name_signaled && pEventInfo->group_string)
            {
                g_string = pEventInfo->group_string;
                g_Id = &pEventInfo->group_Id;
                g_Type = pEventInfo->group_Type;
                pData.length =  PCDB_MAX_EVENT_NAME_LENGTH;
            }
            else
            {
				/* If group name is not signalled it will be treated as individual event by setting this to zero */
                pData.length = 0;
            }
        }
        else{
            XDEBUG_APIENTER_0(0u, "Failed to retrive string info Making data Length as 0");
            pData.length = 0;
        }
    }
else {
#endif
    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_GROUP_TYPE, (XULONG *)&g_Type);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Group_type Retrieval failed");
    }
    else
    {
        if(PCDB_VodCollectionGroupCollapseEnabled == XFALSE)
            temp_group_type = g_Type;
    }

    if(PCDB_VodGroupLevel == 2) {
        /*when we want sub grouping; need to use grand parent level collapse.
        PCDB will store the xcatalog parent id (group_id) in the subgroup ID*/
        g_string = pEventInfo->subgroup_string;
        g_Id = &pEventInfo->subgroup_Id;
        /* currently we are not storing the sub group type*/
    } else {
       g_string = pEventInfo->group_string;
       g_Id = &pEventInfo->group_Id;
       pEventInfo->group_Type = g_Type;
    }
    pData.data = g_string;
    pData.length = 0;
    status = PCDB_WRAP_CATALOG_GetPropData(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_GROUP_ID, &pData);
#ifdef XTVSER_FEATURE_SERIES_NAME_GROUP
}
#endif
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Group_ID_string(Data) Retrieval failed");
    }
    else if(0 != pData.length)
    {
        if(XSTATUS_OK != PCDB_Group_GetGroupId(PCDBDb.dbHandle,
                                g_string, g_Id))
        {
            if(0 != g_Type)
            {
                if(XSTATUS_OK != PCDB_Group_InsertGroupId(
                                    PCDBDb.dbHandle,g_string, g_Type, g_Id))
                {
                    XDEBUG_LOW_REPORT_0(0u, "PCDB_Group_InsertGroupId returned error");
                }
            }
        }
        if(PCDB_VodGroupLevel == 2)
        {
            /*And in grand parent level grouping,
            grand parent(xcatalog PARENT_GROUP_ID) is saved to  pcdb group ID*/
            pData.data = pEventInfo->group_string;
            pData.length = 0;
            status = PCDB_WRAP_CATALOG_GetPropData(pcdbCatHandle, programHandle,
                                E_XCATALOG_PROP_PARENT_GROUP_ID, &pData);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "PARENT Group_ID_string(Data) Retrieval failed");
            }
            else
            {
                if(pData.length == 0)
                {
                    /*backfill the group with subgroup*/
                    pEventInfo->group_Id = pEventInfo->subgroup_Id;
                }
                status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                             E_XCATALOG_PROP_PARENT_GROUP_TYPE, (XULONG *)&pEventInfo->group_Type);
                if(XSTATUS_OK != status)
                {
                    XDEBUG_LOW_REPORT_0(0u, "Group_type Retrieval failed");
                }
                else
                {
                    if(PCDB_VodCollectionGroupCollapseEnabled == XFALSE)
                    {
                        if (((pEventInfo->group_Type == PCDB_GROUP_TYPE_SHOW) || (pEventInfo->group_Type == PCDB_GROUP_TYPE_PRESENTATION)) &&
                            (temp_group_type == PCDB_GROUP_TYPE_SERIES_ID))
                        {
                            pEventInfo->group_Type = PCDB_GROUP_TYPE_SERIES_ID;
                        }
                    }

                    if(XSTATUS_OK != PCDB_Group_GetGroupId(PCDBDb.dbHandle,
                    pEventInfo->group_string, &pEventInfo->group_Id))
                    {
                        if(XSTATUS_OK != PCDB_Group_InsertGroupId(PCDBDb.dbHandle,
                           pEventInfo->group_string, pEventInfo->group_Type, &pEventInfo->group_Id))
                            XDEBUG_LOW_REPORT_0(0u, "PCDB_Group_InsertGroupId returned error");
                    }
                }
            }
        }
    }
#endif

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_START_TIME, &pEventInfo->start_time);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Scheduled Start time Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_MSP_LIST_POSITION, &pEventInfo->pdlListPosition);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "PDL list position  Retrieval failed");
    }

	status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_RECORD_TIME, &pEventInfo->rec_start_time);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Record Start time Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_END_TIME, &pEventInfo->download_endtime);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Download End time Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                     E_XCATALOG_PROP_DURATION_REAL, &pEventInfo->durationReal);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Duration real Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_SERIES_ID, &pEventInfo->series_id);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Series ID Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_SIGNUP_HANDLE_ID,
                          &pEventInfo->signuphandle_id);
    if(XSTATUS_OK != status)
    {
            XDEBUG_LOW_REPORT_0(0u, "Signup ID Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_FED, &pEventInfo->fed);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "FED Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropShort(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_LOGICAL_CHANNEL, &pEventInfo->logical_channel_no);
    if(XSTATUS_OK != status)
    {
      XDEBUG_LOW_REPORT_0(0u, "Logical channel number  Retrieval failed");
    }
	status = PCDB_WRAP_CATALOG_GetPropString(pcdbCatHandle,
                                    programHandle,
                                    E_XCATALOG_PROP_CHANNEL_NAME,
                                    (XUCHAR*) pEventInfo->serviceName);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Channel Name Retrieval failed");
    }
    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_EXPIRATION_TIME,
                          &pEventInfo->expiration_time);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Expiration Time Retrieval failed");
    }

    if(0 == pEventInfo->expiration_time)    {
            pEventInfo->expiration_time = PCDB_INVALID_EXPIRATION_TIME;
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,
                          &pEventInfo->pdlResumeOrder);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "PDL Resume Order Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropChar(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_GENRE, (XUCHAR*)&genre);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Genre Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropShort(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_RATING, &rating);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event rating Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                    E_XCATALOG_PROP_FLAGS, &prop_flags);
    if(XSTATUS_OK != status){
        XDEBUG_LOW_REPORT_0(0u, "PROP Flags Retrieval failed");
    }

    pData.data = epg_private_data;
    pData.length = PCDB_EPG_PRIVATE_DATA_MAX_SIZE;
    status = PCDB_WRAP_CATALOG_GetPropData(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_EPG_PRIVATE_DATA, &pData);

    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_EPG_PRIVATE_DATA(Data) Retrieval failed");
    }
    else if(0 != pData.length) {
        /* Copying one byte of data from EPG info private data */
        pEventInfo->epgInfo = (XULONG)pData.data[0];
        XDEBUG_LOW_REPORT_2(0u, "pEventInfo->epgInfo[%x] pData.length[%d]",
            pEventInfo->epgInfo, pData.length);
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                    E_XCATALOG_PROP_SERVICE_TYPE, &pEventInfo->serviceType);
    if(XSTATUS_OK != status){
        XDEBUG_LOW_REPORT_0(0u, "PROP Flags Retrieval failed");
    }
    prop_flags &= PCDB_PROP_FLAGS_MASK;

    /*need to confirm from the catalog exactly how to extract subgenre from genre */
    /*subGenre = PCDB_XCAT_SUB_GENRE_MASK_BITS & genre;

    genre &= PCDB_XCAT_GENRE_MASK_BITS;
    genre >>= PCDB_XCAT_GENRE_SHIFT;*/

    // need to recheck this
    /*clubbing genre,sub genre and rating in the same field*/
    pEventInfo->gsrf |= (genre << PCDB_GENRE_INSERT_SHIFT_BITS);
    /*pEventInfo->gsrf |= (subGenre << PCDB_SUB_GENRE_SHIFT_BITS);*/
    pEventInfo->gsrf |= (rating << PCDB_RATING_SHIFT_BITS);
    pEventInfo->gsrf |= (prop_flags << PCDB_PROPFLAGS_SHIFT_BITS);

   PCDB_Retrieve_type_n_status(pEventInfo, programHandle, pcdbCatHandle);
    if(PCDB_DEFAULT_VALUE != pEventInfo->series_id)     {
        pEventInfo->series_group = PCDB_SERIES_GROUP_VALID;
    } else {
        pEventInfo->series_group = PCDB_SERIES_GROUP_INVALID;
    }
    if(pEventInfo->criteria & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP){
        pEventInfo->signup_group = PCDB_SIGNUP_GROUP_VALID;
    } else {
        pEventInfo->signup_group = PCDB_SIGNUP_GROUP_INVALID;
    }
#ifdef XTVSER_FEATURE_METADATA
    if(pEventInfo->pcdb_booking_type == PCDB_SET_BIT_DOWNLOAD) {
        status = PCDB_WRAP_CATALOG_GetPropLong(pcdbCatHandle, programHandle,
            E_XCATALOG_PROP_EPISODE_NUMBER,&pEventInfo->episode_number);
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_EPISODE_NUMBER Retrieval failed");
        }
        status = PCDB_WRAP_CATALOG_GetPropLong(pcdbCatHandle, programHandle,
            E_XCATALOG_PROP_SEASON_NUMBER,&pEventInfo->season_number);
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_0(0u, "E_XCATALOG_PROP_SEASON_NUMBER Retrieval failed");
        }
    }
#endif
#ifdef XTVSER_FEATURE_XTAG
    status = PCDB_WRAP_CATALOG_GetPropXI64(pcdbCatHandle,programHandle,E_XCATALOG_PROP_TAG_INFO,&tag_info);
    if(XSTATUS_OK ==status)
    {
		XI64GetLong(&tag_info,&(pEventInfo->tag_ub),&(pEventInfo->tag_lb));
    }
#endif
#if 0
    /*pEventInfo->criteria  is filled inside "PCDB_Retrieve_type_n_status"*/
   if((booking_type & F_XBOOKING_TYPE_RECURRING) == F_XBOOKING_TYPE_RECURRING)
    {
        if((PCDB_DEFAULT_VALUE != pEventInfo->series_id) &&
           (pEventInfo->criteria & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP))
        {
            pEventInfo->event_group = PCDB_EVENT_GROUP_SERIES;
        }
        else if((PCDB_DEFAULT_VALUE != pEventInfo->signuphandle_id) &&
                (pEventInfo->criteria & PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP))
        {
            pEventInfo->event_group = PCDB_EVENT_GROUP_NON_SERIES_SIGNUP;
        }
		else
		{
			pEventInfo->event_group = PCDB_EVENT_GROUP_INDIVIDUAL;
		}
	}
	else
	{
		pEventInfo->event_group = PCDB_EVENT_GROUP_INDIVIDUAL;
	}
#endif

   status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                   E_XCATALOG_PROP_ARCHIVE_CONTENT, &temp_long_val);
   if(XSTATUS_OK != status)
   {
       XDEBUG_LOW_REPORT_1(0u, "Archive content status Retrieval failed status:%u", status);
   }
   else
   {
       pEventInfo->pcdb_archive_state = (PCDB_ARCHIVE_STATE)temp_long_val;
   }

   return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_Retrieve_type_n_status(_out_ PCDB_PROG_INFO* pEventInfo,
                                            _in_  XPROGHANDLE     programHandle,
											_in_  XCATHANDLE	  pcdbCatHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_Retrieve_type_n_status)

    XSTATUS         status              = XSTATUS_ERROR;
    XBOOL           bIsRemind           = XFALSE;
    XBOOL           bIsRecord           = XFALSE;
    XBOOL           bIsManualRecord     = XFALSE;
    XBOOL           bIsDownloadEvent    = XFALSE;
    XBOOL           bIsIpProg           = XFALSE;
    XBOOL           bIsSoftwareDownload = XFALSE;
    XBOOL           bIsFailed           = XFALSE;
    XBOOL           bIsUserRecord       = XFALSE;

    F_XBOOKING_TYPE      booking_type = F_XBOOKING_TYPE_UNDEF;
    XCONTENT_STATUS      content_status = E_XCONTENT_STATUS_ILLEGAL;
    XRECORD_BOOKING_STATUS    rec_stat  = E_XRECORD_BOOKING_STATUS_ILLEGAL;
    XDOWNLOAD_BOOKING_STATUS  down_stat = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
    XREMINDER_BOOKING_STATUS  rem_stat  = E_XREMINDER_BOOKING_STATUS_ILLEGAL;


    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                   E_XCATALOG_PROP_BOOKING_TYPE,
                                   (XULONG*) &booking_type);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Booking Type Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_STRATEGY_REMIND, &bIsRemind);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS remind checking failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_STRATEGY_RECORD, &bIsRecord);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS record checking failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_IS_DOWNLOAD_EVENT, &bIsDownloadEvent);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS download checking failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &bIsIpProg);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS IP Program asset checking failed");
    }

    if(bIsIpProg || bIsDownloadEvent) {
        bIsDownloadEvent = XTRUE;
        bIsRecord = XFALSE;
    }
	#ifdef FEATURE_RECORD_AND_REMIND
	else {
	    status = XCATALOG_IsRecordStrategySet(pcdbCatHandle, programHandle,&bIsUserRecord);
	    if(XSTATUS_OK != status)    {
            XDEBUG_LOW_REPORT_0(0u, "IS recordStrategySet call failed");
        }
    }
    #else
        bIsUserRecord = XTRUE;
    #endif

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &bIsSoftwareDownload);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "IS SW download checking failed");
    }
    else if(XTRUE == bIsSoftwareDownload){
        XDEBUG_LOW_REPORT_0(0u, "Software Download event");
    }

    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_MANUAL_RECORD, &bIsManualRecord);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Manual checking failed");
    }
    if(XTRUE == bIsManualRecord) {
        /*only RECORDING type for TBR*/
        pEventInfo->pcdb_booking_type = PCDB_SET_BIT_RECORD;
        pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_TIMER;

        if(booking_type & F_XBOOKING_TYPE_RECURRING)  {
            /*expectation : xpush should not be set along with recurring and MAN record*/
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP;
        }
        else    /*if(booking_type & F_XBOOKING_TYPE_EXPLICIT) */        {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_USER;
        }
    }

	else if((bIsRemind == XTRUE) && (bIsRecord == XTRUE))	{
        if(XTRUE == bIsUserRecord)  {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            /* Exclusively CSER EVENTS are considered as PRIME EVENT. Combination of CSER & any other booking type are considered as normal. */
            if(booking_type == F_XBOOKING_TYPE_CSER) {
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_REM_N_PRIME;
            }
            else
#endif  /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_REM_N_REC;
        }
        else {
            pEventInfo->pcdb_booking_type = PCDB_SET_BIT_REM_N_RB;
        }
		pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_EPG;
        if(booking_type & F_XBOOKING_TYPE_SERIES)  {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
        }
        else if(booking_type & F_XBOOKING_TYPE_REMBOOK)      {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_REMOTE;
        }
        else /*if(booking_type & F_XBOOKING_TYPE_EXPLICIT) */{
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_USER;
        }
	}

    else if(bIsDownloadEvent || bIsRemind)   {
        if(bIsDownloadEvent)   {
            if(bIsSoftwareDownload) {
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_SW_DOWNLOAD;
            }
            else {
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_DOWNLOAD;
				booking_type |= F_XBOOKING_TYPE_PULL;
            }
            pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_DOWNLOAD;
        }
        else if(bIsRemind)  {
            pEventInfo->pcdb_booking_type = PCDB_SET_BIT_REMIND;
            pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_EPG;
        }
        if(booking_type & F_XBOOKING_TYPE_REMBOOK)      {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_REMOTE;
        }
        else {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_USER;
        }
    }

    else if(booking_type & F_XBOOKING_TYPE_PUSH)    {
        pEventInfo->pcdb_booking_type = PCDB_SET_BIT_RECORD;
        pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_EPG;
        pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_PUSH_SIGNUP;
    }

    else if(bIsRecord)  {
        if(XTRUE == bIsUserRecord)  {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            /* Exclusively CSER EVENTS are considered as PRIME EVENT. */
            if(booking_type == F_XBOOKING_TYPE_CSER) {
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_PRIME;
            }
            /* Combination of CSER & any Record related booking types are considered as REC and PRIME EVENT. */
            else if ((booking_type & F_XBOOKING_TYPE_CSER) != 0)
            {
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_REC_N_PRIME;
            }
            else
#endif  /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
                pEventInfo->pcdb_booking_type = PCDB_SET_BIT_RECORD;
        }
        else {
            pEventInfo->pcdb_booking_type = PCDB_SET_BIT_RB_ONLY;
        }
        pEventInfo->pcdb_base_type = PCDB_BASE_BOOKING_TYPE_EPG;
        if(booking_type & F_XBOOKING_TYPE_SERIES)  {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_SERIES_SIGNUP;
        }
        else if(booking_type & F_XBOOKING_TYPE_REMBOOK)      {
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_REMOTE;
        }
        else /*if(booking_type & F_XBOOKING_TYPE_EXPLICIT) */{
            pEventInfo->pcdb_booking_source = PCDB_BOOKING_SOURCE_USER;
        }
    }
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_IS_FAILED, &bIsFailed);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Is failed checking failed");
    }
    else if(XTRUE == bIsFailed){
        XDEBUG_LOW_REPORT_0(0u, "failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                            (XULONG*)&rec_stat);
    if(XSTATUS_OK != status)    {
        XDEBUG_LOW_REPORT_0(0u, "Record booking status Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
                            (XULONG*)&down_stat);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Download booking status Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_REMINDER_BOOKING_STATUS,
                            (XULONG*)&rem_stat);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Reminder booking status Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,
                            (XULONG*)&content_status);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Reminder booking status Retrieval failed");
    }
    switch(rec_stat)
    {
        case E_XRECORD_BOOKING_STATUS_ILLEGAL:
            rec_stat = E_PCDB_RECORD_STATUS_ILLEGAL;
            break;
        case E_XRECORD_BOOKING_STATUS_TO_RECORD:
            rec_stat = E_PCDB_RECORD_STATUS_TO_RECORD;
            break;
        case E_XRECORD_BOOKING_STATUS_STARTING_RECORD:
            rec_stat = E_PCDB_RECORD_STATUS_STARTING_RECORD;
            break;
        case E_XRECORD_BOOKING_STATUS_RECORDING:
            rec_stat = E_PCDB_RECORD_STATUS_RECORDING;
            break;
        case E_XRECORD_BOOKING_STATUS_ENDING_RECORD:
            rec_stat = E_PCDB_RECORD_STATUS_ENDING_RECORD;
            break;
        case E_XRECORD_BOOKING_STATUS_ENDED:
            rec_stat = E_PCDB_RECORD_STATUS_ENDED;
            break;
        case E_XRECORD_BOOKING_STATUS_SUSPENDED:
            rec_stat = E_PCDB_RECORD_STATUS_SUSPENDED;
            break;
        default:
            break;
    }

    switch(content_status)
    {
        case E_XCONTENT_STATUS_ILLEGAL:
            pEventInfo->content_status = PCDB_CONTENT_STATUS_ILLEGAL;
            break;
        case E_XCONTENT_STATUS_NO_CONTENT:
            pEventInfo->content_status = PCDB_CONTENT_STATUS_NO_CONTENT;
            break;
        case E_XCONTENT_STATUS_PARTIAL:
            pEventInfo->content_status = PCDB_CONTENT_STATUS_PARTIAL;
            break;
        case E_XCONTENT_STATUS_ALL:
            pEventInfo->content_status = PCDB_CONTENT_STATUS_ALL;
            break;
        case E_XCONTENT_STATUS_CORRUPTED:
            pEventInfo->content_status = PCDB_CONTENT_STATUS_CORRUPTED;
            break;
        default:
            break;
    }

    if(bIsFailed)      {
        if(bIsRecord)    {
            rec_stat = E_PCDB_RECORD_STATUS_FAILED;
        }
        else if(bIsDownloadEvent)    {
            down_stat = E_PCDB_DOWNLOAD_STATUS_FAILED;
        }
        else if(bIsRemind)    {
            rem_stat = E_PCDB_REMINDER_STATUS_FAILED;
        }
    }

    pEventInfo->record_status = rec_stat;
    pEventInfo->download_status = down_stat;
    pEventInfo->reminder_status = rem_stat;

    PCDB_RetrieveContentType(pEventInfo, programHandle, pcdbCatHandle);
    if(booking_type & F_XBOOKING_TYPE_PULL) {
        PCDB_RetrieveCriteriaProgInfo(pEventInfo, programHandle, pcdbCatHandle, bIsManualRecord,
                            bIsFailed, booking_type, (PCDB_BOOKING_STATUS)down_stat);

    }
    else {
        PCDB_RetrieveCriteriaProgInfo(pEventInfo, programHandle, pcdbCatHandle, bIsManualRecord,
                            bIsFailed, booking_type, (PCDB_BOOKING_STATUS)rec_stat);
    }
    return XSTATUS_OK;
}

PRVFUNC XSTATUS PCDB_RetrieveCriteriaProgInfo(
                                _out_ PCDB_PROG_INFO*         pEventInfo,
                                _in_ XPROGHANDLE              programHandle,
								_in_ XCATHANDLE				  pcdbCatHandle,
                                _in_ XBOOL                    bIsManRec,
                                _in_ XBOOL                    bIsFailed,
								_in_ F_XBOOKING_TYPE          booking_type,
                                _in_ PCDB_BOOKING_STATUS      booking_stat)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveCriteriaProgInfo)

    XSTATUS      		        status = XSTATUS_ERROR;
    XULONG                      streamDef = 0;
    XBOOL                       bIsIppv = XFALSE;
    XBOOL                       bIsOppv = XFALSE;
    XBOOL                       bIsViewed = XFALSE;
	XBOOL                       bIsSfrb = XFALSE;
	XBOOL                       bIsReviewBuffer = XFALSE;
	XBOOL						bIsReminder = XFALSE;
    XBOOL                       bIsUserShareable = XFALSE;
    XBOOL                       bIsSystemShareable = XFALSE;
    XBOOL                       bIsPlayable = XFALSE;
    XBOOL                       bIsParentalLock = XFALSE;
    XBOOL                       bIsKeep         = XFALSE;
    XBOOL                       isHepPurchased  = XFALSE;
    XEVENT_STATUS               event_stat = E_XEVENT_STAT_ILLEGAL;
    XULONG                      signup_save = 0;
    XSIGNUP_HANDLE              signupHandle = {0,0};
   	XBOOL                       is_del = XFALSE;
    XUCHAR                      purchaseOfferType = (XUCHAR)0;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XBOOL                       bTemp = XFALSE;
#endif

    /*need fill criteria field by retrieving catalog properties start*/
	status = PCDB_WRAP_CATALOG_GetPropChar(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,(XUCHAR*) &streamDef);

	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Stream Definition Retrieval failed");
	}
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
							E_XCATALOG_PROP_IPPV, &bIsIppv);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "IPPV checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_OPPV, &bIsOppv);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "OPPV checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_VIEWED, &bIsViewed);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is viewed checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_SAVE_FROM_RB, &bIsSfrb);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is SFRB checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_REVIEW_BUFFER, &bIsReviewBuffer);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is REVIEW BUFFER checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_IS_RECORDING_SHAREABLE, &bIsUserShareable);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is User Shareable checking failed");
	}
	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
						E_XCATALOG_PROP_SYSTEM_SHAREABLE, &bIsSystemShareable);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is System Shareable checking failed");
	}

    status = PCDB_WRAP_CATALOG_GetPropBool(PCDB_CatalogHandle, programHandle,
                        E_XCATALOG_PROP_PLAYBACK_RECOMMENDED, &bIsPlayable);
 	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is Playable checking failed");
	}

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
					E_XCATALOG_PROP_PARENTAL_LOCK, &bIsParentalLock);
	if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "parental lock checking failed");
	}

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                      E_XCATALOG_PROP_EVENT_STATUS, (XULONG*)&event_stat);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Event status Retrieval failed");
    }

	status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_KEEP, &bIsKeep);
    if(XSTATUS_OK != status) {
         XDEBUG_LOW_REPORT_0(0u, "Keep checking failed");
    }
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_HEP_PURCHASED, &isHepPurchased);
    if(XSTATUS_OK != status) {
         XDEBUG_LOW_REPORT_0(0u, "Hep Purchase Retrieval failed");
    }

    if(XSIGNUP_ILLEGAL_ID != pEventInfo->signuphandle_id)   {

        status = XSIGNUP_FindById(PCDB_SignupHandle,&signupHandle,pEventInfo->signuphandle_id);
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_0(0u, "xsignup_FindById failed");
        }
        else {

            pEventInfo->non_searchable_fields.signupHandleRow = signupHandle.row;


     	    if (status == X_OK)
            {
		        status = XSIGNUP_GetPropBool(PCDB_SignupHandle,signupHandle,E_XSIGNUP_PACK_PROP_DELETED,&is_del);
	        }
            if(is_del == XFALSE)
            {
                pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP;
                XDEBUG_LOW_REPORT_2(0u, "Signup Handle = %lu Prog-id= %lu is a vaild signup",
                                    pEventInfo->signuphandle_id,pEventInfo->program_id);

            }
            else
            {
                XDEBUG_LOW_REPORT_2(0u, "Signup Handle = %lu Prog-id= %lu is not a vaild signup",
                                    pEventInfo->signuphandle_id,pEventInfo->program_id);
            }
            status = XSIGNUP_GetPropNumber(PCDB_SignupHandle,
                    signupHandle,
                    E_XSIGNUP_PROP_BOOKING_SAVE, &signup_save);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "Signup Booking Save Retrieval failed");
            }
        }
    }

    status = PCDB_WRAP_CATALOG_GetPropChar(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_PURCHASED_OFFER_TYPE,&purchaseOfferType);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Getting Buy to Own prop checking failed");
    }

    switch(event_stat)
    {
        case E_XEVENT_STAT_RECORD:
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_BOOKED;
            break;

        case E_XEVENT_STAT_RECORDING:
		case E_XEVENT_STAT_PARTIAL_RECORDING:
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_RECORDING;
            break;
        case E_XEVENT_STAT_RECORDED:
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_RECORDED;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDED:
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_PARTIAL;
            break;
        case E_XEVENT_STAT_FAILED_RECORDING:
        case E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED:
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_FAILED;
            break;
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

    if(booking_type & F_XBOOKING_TYPE_PULL) {
        switch(booking_stat)
        {
            case E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD:
                pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_TO_DOWNLOAD;
                break;
            case E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING:
                pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_DOWNLOADING;
                break;
            case E_XDOWNLOAD_BOOKING_STATUS_ENDED:
                pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_DOWNLOADED;
                break;
            default:
                break;
        }
    }
    else {
        if(E_XRECORD_BOOKING_STATUS_ENDED == booking_stat){
            pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_RECORDED;
        }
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
    if(XTRUE == isHepPurchased)     {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED;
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
    if(XTRUE == bIsSfrb)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_SFRB;
    }
	if(XTRUE == bIsReviewBuffer)    {
		pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_REVIEW_BUFFER;
    }
    if(XTRUE == bIsUserShareable)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE;
    }
    if(XTRUE == bIsSystemShareable)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE;
    }
    if(XTRUE == bIsPlayable)        {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_PLAYBACK_RECOMMENDED;
    }
    if(XTRUE == bIsParentalLock)    {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
    }
    if(booking_type & F_XBOOKING_TYPE_PUSH)    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_PUSH;
    }
    else if(booking_type & F_XBOOKING_TYPE_PULL)    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_PDL;
    }
    else if((booking_type & (F_XBOOKING_TYPE_EXPLICIT|F_XBOOKING_TYPE_RECURRING)) &&
                                               (bIsManRec == XTRUE))
    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_MAN_RECORD;
    }
    else if((booking_type & (F_XBOOKING_TYPE_EXPLICIT|F_XBOOKING_TYPE_REMBOOK)) &&
        (XFALSE == bIsReminder)  && (XFALSE == bIsManRec))    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_EPG_RECORD;
    }
    else if((booking_type & F_XBOOKING_TYPE_RECURRING) &&
            (booking_type & F_XBOOKING_TYPE_SERIES))    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_SER_RECORD;
    }
    else if(XTRUE == bIsReminder)    {
	    pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_REMINDER;
    }

    if(XTRUE == bIsFailed)  {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_STATE_FAILED;
    }

    if(E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE ==
                                  (E_XSIGNUP_BOOKING_SAVE)signup_save)   {
        pEventInfo->criteria |= PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE;
    }
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT

    /*Retrieve extended criteria info from catalog*/
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_IS_STREAMABLE, &bTemp);
    if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is Streamable Retrieval failed");
	}
    if(XTRUE == bTemp)    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE;
        bTemp = XFALSE;
    }
#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_IS_SIDELOADABLE, &bTemp);
    if(XSTATUS_OK != status)
	{
		XDEBUG_LOW_REPORT_0(0u, "Is Sideloadable Retrieval failed");
	}
    if(XTRUE == bTemp)    {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE;
        bTemp = XFALSE;
    }
#endif /* XTVSER_FEATURE_SIDELOADING_SUPPORT */
    if(E_XPURCHASED_OFFER_TYPE_BUYTOOWN == purchaseOfferType) {
        pEventInfo->extndCriteria |= PCDB_SEARCH_PROP_FLAG_IS_BTO;
    }

	XDEBUG_HIGH_REPORT_3(0u, "criteria info = %lu, extended criteria = %lu for programHandle = %d",
                    pEventInfo->criteria, pEventInfo->extndCriteria, programHandle);
    return XSTATUS_OK;
}


PRVFUNC XSTATUS PCDB_RetrieveContentType(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  pcdbCatHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveContentType)

    XSTATUS     status = XSTATUS_ERROR;
    XBOOL       b_temp_bool = XFALSE;

    //Setting default value as a regular video
    pEventInfo->content_type = PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO;
    status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                    E_XCATALOG_PROP_HELP_VIDEO, &b_temp_bool);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "is help video check failed");
    }
    else if (XFALSE == b_temp_bool) {
        status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                        E_XCATALOG_PROP_IS_TRAILER, &b_temp_bool);
        if(XSTATUS_OK != status)
        {
            XDEBUG_LOW_REPORT_0(0u, "is trailer check failed");
        }
        else if (XFALSE == b_temp_bool) {
            status = PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_IS_MARKETING_VIDEO, &b_temp_bool);
            if(XSTATUS_OK != status)
            {
                XDEBUG_LOW_REPORT_0(0u, "is trailer check failed");
            }
            else if (XFALSE == b_temp_bool) {
                pEventInfo->content_type = PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO;
            }
            else {
                pEventInfo->content_type = PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO;
            }
        }
        else {
            pEventInfo->content_type = PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO;
        }
    }
    else {
        pEventInfo->content_type = PCDB_PDL_CONTENT_TYPE_HELP_VIDEO;
    }

	XDEBUG_LOW_REPORT_2(0u, "content type info = %d for programHandle = %d", pEventInfo->content_type, programHandle);
    return XSTATUS_OK;
}

PUBFUNC XSTATUS PCDB_RetrieveNonSearchableProgInfo(_out_ PCDB_PROG_INFO*   pEventInfo,
                                          _in_ XPROGHANDLE        programHandle,
										  _in_ XCATHANDLE		  pcdbCatHandle)
{
    XDEBUG_DEFINE_FUNC(PCDB_RetrieveNonSearchableProgInfo)

    XSTATUS             status = XSTATUS_ERROR;
    XBOOL               b_temp_bool = XFALSE;
    XUCHAR              temp_char = (XUCHAR)0;
    XDATA               pData;
    XLOCATOR_IP_PROGRAM Ip_program_ref;

     /*Caching non searchable fields*/


    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_STRATEGY_SERIES, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_SERIES_STRATEGY_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Series strategy checking failed");
    }

    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_IS_FULLY_VIEWED, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_FULLY_VIEWED_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Fully Viewed checking failed");
    }

    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_PLAYING, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_IS_PLAYING_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Fully Viewed checking failed");
    }

    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropChar(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_ADDED_AS_LINKED, &temp_char))
    {
        if((XUCHAR)1 == temp_char)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_IS_LINKED_FLAG;
            temp_char = 0;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Added as linked Retrieval failed");
    }



    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_STRATEGY_REMIND, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_REM_SET_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Reminder checking failed");
    }

    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_PURCHASE_PACK_VALID_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "Purchase packets validity checking failed");
    }

    if(XSTATUS_OK == PCDB_WRAP_CATALOG_GetPropBool(pcdbCatHandle, programHandle,
                 			E_XCATALOG_PROP_HEP_PURCHASED, &b_temp_bool))
    {
        if(XTRUE == b_temp_bool)    {
            pEventInfo->non_searchable_fields.secondary_flags |=
                                    PCDB_SEC_PROP_HEP_VALID_FLAG;
            b_temp_bool = XFALSE;
        }
    }
    else    {
        XDEBUG_LOW_REPORT_0(0u, "HEP validity checking failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropString(pcdbCatHandle,
                                programHandle,
                                E_XCATALOG_PROP_FILE_NAME,
                                  (XUCHAR*) pEventInfo->non_searchable_fields.dir);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "File Name Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropLong(pcdbCatHandle, programHandle,
                                 E_XCATALOG_PROP_PROGRAM_SIZE_KB,
                                 &pEventInfo->non_searchable_fields.programSizeInKB);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Program size Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                 E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, &pEventInfo->non_searchable_fields.utcTimeOffset);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Utc time offset Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                 E_XCATALOG_PROP_BOOKING_TIME, &pEventInfo->non_searchable_fields.bookingTime);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Booking time Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                 E_XCATALOG_PROP_DISK_QUOTA_ID, &pEventInfo->non_searchable_fields.diskQuotaId);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Disk quota id Retrieval failed");
    }
#ifdef RECORD_EXTENSIONS
     status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                         E_XCATALOG_PROP_START_TIME_EXTENSION, &pEventInfo->non_searchable_fields.startTimeExt);
     if(XSTATUS_OK != status)
     {
         XDEBUG_LOW_REPORT_0(0u, "Start time extension Retrieval failed");
     }
#else
    pEventInfo->non_searchable_fields.startTimeExt = 0;
#endif

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                     E_XCATALOG_PROP_DURATION, &pEventInfo->non_searchable_fields.eventDuration);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Duration Retrieval failed");
    }

    pEventInfo->end_time = pEventInfo->start_time +
                           (pEventInfo->non_searchable_fields.eventDuration / 1000);

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                     E_XCATALOG_PROP_LAST_POSITION,
                                     &pEventInfo->non_searchable_fields.localPlayPosition);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Local Last Play Position Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropString(pcdbCatHandle, programHandle,
                                    E_XCATALOG_PROP_BOOKING_DEVICE,
                                    (XUCHAR*)pEventInfo->non_searchable_fields.bookingDevice);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Booking device Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_RECORD_REASON,
                            (XULONG*)&pEventInfo->non_searchable_fields.recordReason);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Record reason Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_RECORD_STATE,
                          (XULONG*)&pEventInfo->non_searchable_fields.recordState);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Record state Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle,
                              programHandle,
                              E_XCATALOG_PROP_SERVICE_TYPE,
                              (XULONG*)&pEventInfo->non_searchable_fields.serivceType);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Service type Retrieval failed");
    }


#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                     E_XCATALOG_PROP_UCRID, &pEventInfo->non_searchable_fields.ucridID);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Ucrid Id Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,
                          &pEventInfo->non_searchable_fields.pvodExpiryTime);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "PVOD Expiration Time Retrieval failed");
    }
    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_MED,
                          &pEventInfo->non_searchable_fields.med);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "MED Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                                     E_XCATALOG_PROP_CLIENT_PLAY_POSITION,
                                     &pEventInfo->non_searchable_fields.remotePlayPosition);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Remote Last Play Position Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_IPVOD_EXPIRY_DATE,
                          &pEventInfo->non_searchable_fields.ipvodExpiryDate);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "IPVOD Expiry Date Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropNumber(pcdbCatHandle, programHandle,
                          E_XCATALOG_PROP_OFFER_ID,
                          &pEventInfo->non_searchable_fields.offerId);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Offer ID Retrieval failed");
    }

    status = PCDB_WRAP_CATALOG_GetPropShort(pcdbCatHandle, programHandle,
                             E_XCATALOG_PROP_FECM_ID, &pEventInfo->non_searchable_fields.fecmId);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "FECM id Retrieval failed");
    }

#endif  /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/
    pData.data = (XUCHAR *)&Ip_program_ref;
    pData.length = sizeof(Ip_program_ref);

    status = PCDB_WRAP_CATALOG_GetPropData (pcdbCatHandle, programHandle,
                            E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, &pData);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "IP Locator retrieve failed");
    }
    else {
        if(Ip_program_ref.tag == XLOCATOR_TYPE_IP_PROGRAM_ID)   {
            pEventInfo->non_searchable_fields.pdl_catalogue_id =
                        ((Ip_program_ref.data.ip_program_id.catalogue_id[0] << 8) & 0xFF00);
            pEventInfo->non_searchable_fields.pdl_catalogue_id |=
                        Ip_program_ref.data.ip_program_id.catalogue_id[1];

			pEventInfo->non_searchable_fields.assetId =
						((Ip_program_ref.data.ip_program_id.programme_id[0] << 24) & 0xFF000000);
			pEventInfo->non_searchable_fields.assetId |=
                        ((Ip_program_ref.data.ip_program_id.programme_id[1] << 16) & 0x00FF0000);
			pEventInfo->non_searchable_fields.assetId |=
                        ((Ip_program_ref.data.ip_program_id.programme_id[2] << 8) & 0x0000FF00);
			pEventInfo->non_searchable_fields.assetId |=
                        Ip_program_ref.data.ip_program_id.programme_id[3];

			pEventInfo->non_searchable_fields.groupProgId =
						((Ip_program_ref.data.ip_program_id.group_programme_id[0] << 24) & 0xFF000000);
			pEventInfo->non_searchable_fields.groupProgId |=
                        ((Ip_program_ref.data.ip_program_id.group_programme_id[1] << 16) & 0x00FF0000);
			pEventInfo->non_searchable_fields.groupProgId |=
                        ((Ip_program_ref.data.ip_program_id.group_programme_id[2] << 8) & 0x0000FF00);
			pEventInfo->non_searchable_fields.groupProgId |=
                        Ip_program_ref.data.ip_program_id.group_programme_id[3];
        }
        else {
            pEventInfo->non_searchable_fields.pdl_catalogue_id = 0;
			pEventInfo->non_searchable_fields.assetId = 0;
			pEventInfo->non_searchable_fields.groupProgId = 0;
            XDEBUG_LOW_REPORT_0(0u, "IP Locator has URI only");
        }
    }

#ifdef XTVSER_FEATURE_PDL
    status = PCDB_WRAP_CATALOG_GetPropLong(pcdbCatHandle, programHandle,
                                 E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,
                                 &pEventInfo->non_searchable_fields.disk_EstSize);
    if(XSTATUS_OK != status)
    {
        XDEBUG_LOW_REPORT_0(0u, "Expected Program size Retrieval failed");
    }
#endif  /*XTVSER_FEATURE_PDL*/

    return XSTATUS_OK;
}


/*===========================================================================*/
/* Creates the SQLite Schema and prepares required statements */
PUBFUNC XSTATUS PCDB_CreateSchema(_in_ PCDB_SYSTEM_MODE 	mode)
{
    XDEBUG_DEFINE_FUNC(PCDB_CreateSchema)

    XSTATUS   status = XSTATUS_ERROR;

	/* only one catalog table */
	if(mode == PCDB_SYSTEM_MODE_PVR)
    {
		status = PCDB_QueryDB(PCDBDb.dbHandle, queryCreatePvrTable, NULL, NULL, NULL);
		XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, pvrQueryInsert,
								strlen((const char*)pvrQueryInsert), &PCDBDb.insertStmt, (void*) 0);
		XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

		/* prepare the DELETE statement */
		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, pvrQueryDelete, -1,
    						&PCDBDb.deleteUsingProgIdStmt, (void*)0);
		XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

        /*Create the schema of transcode table*/
        status = PCDB_QueryDB(PCDBDb.dbHandle, queryCreateTransTbl, NULL, NULL, NULL);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        /*Prepare the insert statement of transcode table*/
        status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, queryInsertTrans,
                                strlen((const char*)queryInsertTrans), &PCDBDb.insertTransStmt, (void*) 0);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

		/* prepare the DELETE statement  of transcode table*/
		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, queryTransDelete, -1,
    						&PCDBDb.deleteUsingTransProgIdStmt, (void*)0);
		XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

#endif /*XTVSER_FEATURE_SIDELOADING_SUPPORT*/

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
		if(status == XSTATUS_OK) {
			status = PCDB_Group_table_create(PCDBDb.dbHandle);
		}
#endif


#ifdef XTVSER_FEATURE_XTAG

        /*Create the schema of tag table*/
        status = PCDB_QueryDB(PCDBDb.dbHandle, queryCreateTagTbl, NULL, NULL, NULL);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        /*Prepare the insert statement of tag table*/
        status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, queryInsertTag,
                                strlen((const char*)queryInsertTag), &PCDBDb.insertTagStmt, (void*) 0);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        /* prepare the DELETE statement  of tag table*/
        status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, queryDeleteTag, -1,
                            &PCDBDb.deleteTagStmt, (void*)0);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

#endif /*XTVSER_FEATURE_XTAG*/

    }
#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
    else if(mode == PCDB_SYSTEM_MODE_LIVE)
    {
		status = PCDB_QueryDB(PCDBDb.dbHandle, queryCreateLiveTable, NULL, NULL, NULL);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, liveQueryInsert,
								strlen((const char*)liveQueryInsert), &PCDBDb.insertStmt, (void*) 0);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        /* prepare the DELETE statement */
    		status = PCDB_PrepareDBStmt(PCDBDb.dbHandle, liveQueryDelete, -1,
        					&PCDBDb.deleteUsingProgIdStmt, (void*)0);
        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_SCHEMA_CREATE_FAILED);

        XERR_CHECK_RAISE((status == XSTATUS_OK), status, XSTATUS_ERROR);
    }
#endif /*XTVSER_FEATURE_LIVE_DB_SUPPORT*/
    status = XSTATUS_OK;

    XDEBUG_EXIT_POINT;
    return status;
}

/*===========================================================================*/
/* Inserts the required properties of an event into the database as an entry */
PUBFUNC XSTATUS PCDB_InsertIntoPvrDBCtlgTable(_in_ PCDB_PROG_INFO*    pEventInfo)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoPvrDBCtlgTable)
    XSTATUS    status = XSTATUS_ERROR;
    XUCHAR*    stringPtr = NULL;
    XSTATUS    lockStatus = XSTATUS_ERROR;
    XULONG     lang_code = 0;
    XBOOL      bIsWideChar = XFALSE;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    /* Insert the values into database */

	PCDB_Utils_CheckWideChar(pEventInfo->lang_code,&bIsWideChar);

    /*Insert Event Name*/
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt,
                                  PCDB_CTLG_TABLE_EVENT_NAME,
                                  (XCHAR*)pEventInfo->event_name,
                                  PCDB_GetByteLen((XCHAR*)pEventInfo->event_name,
                                                  PCDB_MAX_EVENT_NAME_LENGTH,
                                                  bIsWideChar));

    /*reset bIsWideChar*/
    bIsWideChar = XFALSE;
    PCDB_Utils_CheckWideChar(pEventInfo->synp_lang_code,&bIsWideChar);

    /*Insert Event Synopsis*/
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_EVENT_SYNOPSIS,
						(XCHAR*)pEventInfo->synopsis,
                        PCDB_GetByteLen((XCHAR*)pEventInfo->synopsis,
                                        PCDB_MAX_EVENT_SYNOPSIS_LENGTH,
                                        bIsWideChar));

XDEBUG_LOW_REPORT_10(0u,"PCDB_POP:<Pid:%lu><SerID:%lu><sinId:%lu><BkTyp:%lu><BsTyp:%lu><BSrc:%lu><CStat:%lu><RStat:%lu><DStat:%lu><Rat:%lu>",
        pEventInfo->program_id,
        pEventInfo->series_id,
        pEventInfo->signuphandle_id,
        pEventInfo->pcdb_booking_type,
        pEventInfo->pcdb_base_type,
        pEventInfo->pcdb_booking_source,
        pEventInfo->content_status,
        pEventInfo->record_status,
        pEventInfo->download_status,
        ((pEventInfo->gsrf>>PCDB_RATING_SHIFT_BITS)&0xFFFF));

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
   XDEBUG_LOW_REPORT_1(0u, "PCDB_POP :<gID:%lu>", pEventInfo->group_Id);
#endif

    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_GSRF, pEventInfo->gsrf);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_BOOKING_TYPE, pEventInfo->pcdb_booking_type);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_BASE_TYPE,pEventInfo->pcdb_base_type);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_BOOKING_SOURCE,pEventInfo->pcdb_booking_source);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_START_TIME, pEventInfo->start_time);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_DURATION_REAL, pEventInfo->durationReal);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_PROG_ID, (XULONG) pEventInfo->program_id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_SERIES_ID, pEventInfo->series_id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID, pEventInfo->signuphandle_id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
			    		PCDB_CTLG_TABLE_CRITERIA, pEventInfo->criteria);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
			    		PCDB_CTLG_TABLE_EXTENDED_CRITERIA, pEventInfo->extndCriteria);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO, pEventInfo->logical_channel_no);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_FED, pEventInfo->fed);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_END_TIME, pEventInfo->end_time);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_RECORD_STATUS, pEventInfo->record_status);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_DOWNLOAD_STATUS, pEventInfo->download_status);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_REMINDER_STATUS, pEventInfo->reminder_status);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_CONTENT_STATUS, pEventInfo->content_status);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_PDL_CONTENT_TYPE, pEventInfo->content_type);
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt, PCDB_CTLG_TABLE_XLOCATOR,
                        (XCHAR*)pEventInfo->locEvent,PCDB_MAX_LOC_EVENT_LENGTH);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_EXPIRATION_TIME, pEventInfo->expiration_time);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_SERIES_GROUP, pEventInfo->series_group);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_SIGNUP_GROUP, pEventInfo->signup_group);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_LANGUAGE_CODE, pEventInfo->lang_code);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                            PCDB_CTLG_TABLE_SYNP_LANG_CODE, pEventInfo->synp_lang_code);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_DOWNLOAD_END_TIME, pEventInfo->download_endtime);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_PDL_RESUME_ORDER, pEventInfo->pdlResumeOrder);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_PDL_LIST_POSITION, pEventInfo->pdlListPosition);
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_GROUP_ID, pEventInfo->group_Id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_GROUP_TYPE, pEventInfo->group_Type);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_SUBGROUP_ID, pEventInfo->subgroup_Id);
#endif /*XTVSER_FEATURE_GROUP_PROP_IN_HDD*/
#ifdef XTVSER_FEATURE_METADATA
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_EPISODE_NUMBER, pEventInfo->episode_number);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_SEASON_NUMBER, pEventInfo->season_number);
#endif /*XTVSER_FEATURE_METADATA*/
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_EPG_INFO, pEventInfo->epgInfo);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_SERVICE_TYPE_MASK, pEventInfo->serviceType);
    stringPtr = pEventInfo->serviceName;
    lang_code = (XULONG)0;
    if((0x01 <= *stringPtr) && (0x1F >= *stringPtr))
    {
        if(0x10 == *stringPtr)  {
            lang_code |= *stringPtr;
            lang_code <<= 8;
            stringPtr++;
            lang_code |= *stringPtr;
            lang_code <<= 8;
            stringPtr++;
        }
        lang_code |= *stringPtr;
    }
    bIsWideChar = XFALSE;
    PCDB_Utils_CheckWideChar(lang_code,&bIsWideChar);
    status = PCDB_BindStrToDBStmt(PCDBDb.insertStmt, PCDB_CTLG_TABLE_SERVICE_NAME,
                        (XCHAR*)pEventInfo->serviceName,
                        PCDB_GetByteLen((XCHAR*)pEventInfo->serviceName,
                                        PCDB_MAX_CHANNEL_NAME_LENGTH,
                                        bIsWideChar));
	status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_REC_START_TIME, pEventInfo->rec_start_time);
#ifdef 	XTVSER_FEATURE_XTAG
	status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_TAG_INFO_LB, pEventInfo->tag_lb);
	status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
						PCDB_CTLG_TABLE_TAG_INFO_UB, pEventInfo->tag_ub);
#endif
    status = PCDB_BindBlobToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS,
                        (XCHAR*)&(pEventInfo->non_searchable_fields),
                        sizeof(PCDB_SCHEMA_NON_SEARCHABLE_FIELDS));

    status = PCDB_BindIntToDBStmt(PCDBDb.insertStmt,
                        PCDB_CTLG_TABLE_ARCHIVE_CONTENT, pEventInfo->pcdb_archive_state);

    status = PCDB_StepDBStmt(PCDBDb.insertStmt);
    status = PCDB_ResetDBStmt(PCDBDb.insertStmt);
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return status;
}

/*===========================================================================*/
/* This function inserts the entries into a transcode table*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PUBFUNC XSTATUS PCDB_InsertIntoTranscodeTable(_in_ PCDB_TRANSCODE_PROG_INFO* pTranscode_info)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoTranscodeTable)

    XSTATUS    status = XSTATUS_ERROR;
    XSTATUS    lockStatus = XSTATUS_ERROR;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID,pTranscode_info->program_id);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_BOOKING_STATUS,pTranscode_info->booking_status);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_COMPLETION_TIME,pTranscode_info->completion_time);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_SESSION_STATE,pTranscode_info->session_state);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_LIST_POSITION,pTranscode_info->list_position);
    status = PCDB_BindIntToDBStmt(PCDBDb.insertTransStmt,
                        PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID,pTranscode_info->src_program_id);

    status = PCDB_StepDBStmt(PCDBDb.insertTransStmt);
    status = PCDB_ResetDBStmt(PCDBDb.insertTransStmt);
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return status;


}
#endif

/*===========================================================================*/

#ifdef XTVSER_FEATURE_XTAG
/* This function inserts the entries into tag table*/
PUBFUNC XSTATUS PCDB_InsertIntoTagTable(_in_ PCDB_TAG_INFO* pTag_info)
{
    XDEBUG_DEFINE_FUNC(PCDB_InsertIntoTagTable)

    XSTATUS    status = XSTATUS_ERROR;
    XSTATUS    lockStatus = XSTATUS_ERROR;
    XUCHAR*    stringPtr = NULL;
    XULONG     lang_code = 0;
    XBOOL      bIsWideChar = XFALSE;

    lockStatus = PCDB_Lock(dbSemaphoreHandle);

    status = PCDB_BindIntToDBStmt(PCDBDb.insertTagStmt,
                        PCDB_TAG_TABLE_TAG_HANDLE,pTag_info->tag_handle);

    stringPtr = pTag_info->tag_name;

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

    /*Insert TAG Name*/
    status = PCDB_BindStrToDBStmt(PCDBDb.insertTagStmt,
                                  PCDB_TAG_TABLE_TAG_NAME,
                                  (XCHAR*)stringPtr,
                                  PCDB_GetByteLen((XCHAR*)stringPtr,
                                                  XTAG_MAX_TAG_NAME_LENGTH,
                                                  bIsWideChar));

    status = PCDB_BindIntToDBStmt(PCDBDb.insertTagStmt,
                        PCDB_TAG_TABLE_LANGUAGE_CODE,lang_code);

    status = PCDB_StepDBStmt(PCDBDb.insertTagStmt);
    status = PCDB_ResetDBStmt(PCDBDb.insertTagStmt);
    if(lockStatus == XSTATUS_OK)
    {
        PCDB_Unlock(dbSemaphoreHandle);
    }
    return status;

}

/*===========================================================================*/

/* This function populates the tag entries */
PUBFUNC XSTATUS   PCDB_PopulateTagTable(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_PopulateTagTable)

    XSTATUS                  tag_lock_status = XSTATUS_ERROR;
    XUSHORT                  tag_count = 0;
    XSTATUS                  status = XSTATUS_OK;
    XUSHORT                  insertedElems = 0;
    XUSHORT                  loopIndex = 0;
    PCDB_TAG_INFO            tag_info;

    XDEBUG_APIENTER_0(0u,"Populating TagTable");

    XERR_CHECK_RAISE((bIsPVR_Res_Initialized == XTRUE), status, XSTATUS_ERROR);

    status = XTAG_GetNumItems(PCDB_XTagHandle,&tag_count);
    XERR_CHECK_RAISE((XSTATUS_OK == status), status, XSTATUS_ERROR);

    for(loopIndex = 0; loopIndex < tag_count; loopIndex++)
    {
        if(XSTATUS_ERROR == tag_lock_status)
        {
            tag_lock_status = XTAG_Lock(PCDB_XTagHandle);
        }
        if((XSTATUS_OK == status) && (XSTATUS_OK == tag_lock_status ))
        {
            status = XTAG_GetItem(PCDB_XTagHandle,loopIndex,&(tag_info.tag_handle));
        }
        else
        {
            XDEBUG_LOW_REPORT_1(0u,"Error in getting the tag handle at the index:%d ",loopIndex);
        }
        if(XSTATUS_OK == status)
        {
            status = XTAG_GetPropString(PCDB_XTagHandle,tag_info.tag_handle,E_XTAG_PROP_TAGNAME,(XSTRING)tag_info.tag_name);
        }
        if(XSTATUS_OK == tag_lock_status)
        {
            XTAG_UnLock(PCDB_XTagHandle);
            tag_lock_status = XSTATUS_ERROR;
        }
        if(XSTATUS_OK == status)
        {
            /* populate the entries in the tag table */
            status = PCDB_InsertIntoTagTable(&tag_info);
            if(XSTATUS_OK == status)
            {
                 insertedElems++;
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_1(0u,"Error in retrieving tag info for tag %s",tag_info.tag_name);
        }
        status = XSTATUS_OK;

    }
    XDEBUG_LOW_REPORT_2(0u,"PCDB inserted Tag Entries Count : %d/%d",insertedElems,tag_count);

    XDEBUG_EXIT_POINT;

    if(XSTATUS_OK == tag_lock_status)
    {
        XTAG_UnLock(PCDB_XTagHandle);
        tag_lock_status = XSTATUS_ERROR;
    }

    XDEBUG_APIEXIT_1(0u,"return status %u", status);
    return status;

}

/*===========================================================================*/
#endif

#endif /* End of PCDB_USED */

