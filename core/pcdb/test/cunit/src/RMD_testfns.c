#include "Xdebug_ng.h"
#include "PcdbTestCommon.h"
#include "pcdbxcatalogconfig.h"
#include "Pcdb.h"
#include "pcdbif.h"
#include "dbengine_api.h"
#include "pcdb_test.h"
#include "system_common.h"

#include "pcdbif_rmd.h"
#include "pcdb_utils.h"

XDEBUG_DEFINE_FILE("RMD_testfns.c", PCDB);

#define MAX_RMD_TEST_CASES 1

PCDB_CLIENT_HANDLE hRMD_PcdbTestClientHandle = PCDB_INVALID_CLIENT_HANDLE;


extern XCLIENT_ID pcdbClientID;
extern XCATHANDLE   PCDB_CatalogHandle;
extern XCLIENT_notifyFUNC pcdb_notify_Func;
extern XULONG pcdbTestHandle;
XCLIENT_notifyParams test_paylod;

typedef struct _RMD_TEST_STRUCT_{
	PCDB_SESSION_HANDLE rmd_ssn_hndle;
	CTLG_RMD_PARTIAL_ENTRY Rmd_Cat_entry; 
}RMD_TEST_STRUCT;

RMD_TEST_STRUCT  rmd_test_entry[MAX_RMD_TEST_CASES] = {
	PCDB_INVALID_SESSION_HANDLE,
    {1,
     999,
     43,
     2,
     7,
     E_PCDB_RMD_AUDIO_TYPE_MOVIE_THEATRE,
     E_PCDB_RMD_ASPECT_RATIO_16_9,
     2009,
     "India is the country Of release",
     "=this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........this IS a market message........",
	{ 
	    {3,"This is Media URL"},
	    {4,{"AL1","AL2","AL3","AL4"}},
        {2,{"SL1","SL2"}},
        {2,{"Movie is bad","Movie is Awesome"}},
        {3,{"ZEE CINE","AVN AWARD","MAXIMA"}},
        {4,{"TAGG1","TAG2","TAG3","TAG4"}},
        {2,{{4,"DON","HIS NAME","DONS FAMILY NAME","DONS ORG NAME"},{2,"LKB","LKBS NAME","LKBS FAMILY NAME","LKBs ORG NAME"}}}
	}
            
    },
};





PRVFUNC void PCDB_RMD_TestCase1(void);
PRVFUNC void PCDB_RMD_TestCase2(void);
PRVFUNC void PCDB_RMD_TestCase3(void);
PRVFUNC void PCDB_RMD_TestCase4(void);
PRVFUNC void PCDB_RMD_TestCase5(void);
PRVFUNC void PCDB_RMD_TestCase6(void);
PRVFUNC void PCDB_RMD_TestCase7(void);
PRVFUNC void PCDB_RMD_TestCase8(void);
PRVFUNC void PCDB_RMD_TestCase9(void);
PRVFUNC void PCDB_RMD_TestCase10(void);
PRVFUNC void PCDB_RMD_TestCase11(void);
PRVFUNC void PCDB_RMD_TestCase12(void);
PRVFUNC void PCDB_RMD_TestCase13(void);
PRVFUNC void PCDB_RMD_TestCase14(void);
PRVFUNC void PCDB_RMD_TestCase15(void);
PRVFUNC void PCDB_RMD_TestCase16(void);
PRVFUNC void PCDB_RMD_TestCase17(void);
PRVFUNC void PCDB_RMD_TestCase18(void);
PRVFUNC void PCDB_RMD_TestCase19(void);
PRVFUNC void PCDB_RMD_TestCase20(void);
PRVFUNC void PCDB_RMD_TestCase21(void);
PRVFUNC void PCDB_RMD_TestCase22(void);
PRVFUNC void PCDB_RMD_TestCase23(void);
PRVFUNC void PCDB_RMD_TestCase24(void);
PRVFUNC void PCDB_RMD_TestCase25(void);
PRVFUNC void PCDB_RMD_TestCase26(void);
PRVFUNC void PCDB_RMD_TestCase27(void);
PRVFUNC void PCDB_RMD_TestCase28(void);
PRVFUNC void PCDB_RMD_TestCase29(void);
PRVFUNC void PCDB_RMD_TestCase30(void);
PRVFUNC void PCDB_RMD_TestCase31(void);
PRVFUNC void PCDB_RMD_TestCase32(void);



CU_TestInfo RMD_test_suite[] = {
    { " RMD.1:E_PCDB_PROP_RMD_MEDIA_URI System String Retrieval", PCDB_RMD_TestCase1},
    { " RMD.2:E_PCDB_PROP_RMD_MEDIA_TYPE Retrieval", PCDB_RMD_TestCase2},
    { " RMD.3:E_PCDB_PROP_RMD_STAR_RATING Retrieval", PCDB_RMD_TestCase3},
    { " RMD.4:E_PCDB_PROP_RMD_EPISODE_NUMBER Retrieval", PCDB_RMD_TestCase4},
    { " RMD.5:E_PCDB_PROP_RMD_SEASON_NUMBER Retrieval", PCDB_RMD_TestCase5},
    { " RMD.6:E_PCDB_PROP_RMD_AUDIO_LANGUAGE System String Retrieval", PCDB_RMD_TestCase6},
    { " RMD.7:E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE System String Retrieval", PCDB_RMD_TestCase7},
    { " RMD.8:E_PCDB_PROP_RMD_AUDIO_FORMAT Retrieval", PCDB_RMD_TestCase8},
    { " RMD.9:E_PCDB_PROP_RMD_ASPECT_RATIO Retrieval", PCDB_RMD_TestCase9},
    { " RMD.10:E_PCDB_PROP_RMD_YEAR_OF_RELEASE Retrieval", PCDB_RMD_TestCase10},
    { " RMD.11:E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE System String Retrieval", PCDB_RMD_TestCase11},
    { " RMD.12:E_PCDB_PROP_RMD_CRITIC_REVIEW System String Retrieval", PCDB_RMD_TestCase12},
    { " RMD.13:E_PCDB_PROP_RMD_AWARD_INFO System String Retrieval", PCDB_RMD_TestCase13},
    { " RMD.14:E_PCDB_PROP_RMD_MARKET_MESSAGE System String Retrieval", PCDB_RMD_TestCase14},
    { " RMD.15:E_PCDB_PROP_RMD_KEYWORD_TAG System String Retrieval", PCDB_RMD_TestCase15},
    { " RMD.16:E_PCDB_PROP_RMD_CREDIT_TYPE Retrieval", PCDB_RMD_TestCase16},
    { " RMD.17:E_PCDB_PROP_RMD_PERSON_TITLE System String Retrieval", PCDB_RMD_TestCase17},
    { " RMD.18:E_PCDB_PROP_RMD_PERSON_GIVEN_NAME System String Retrieval", PCDB_RMD_TestCase18},
    { " RMD.19:E_PCDB_PROP_RMD_PERSON_FAMILY_NAME System String Retrieval", PCDB_RMD_TestCase19},
    { " RMD.20:E_PCDB_PROP_RMD_PERSON_ORGANIZATION System String Retrieval", PCDB_RMD_TestCase20},
    { " RMD.21:E_PCDB_PROP_RMD_MEDIA_URI Plain String Retrieval", PCDB_RMD_TestCase21},
    { " RMD.22:E_PCDB_PROP_RMD_AUDIO_LANGUAGE Plain String Retrieval", PCDB_RMD_TestCase22},
    { " RMD.23:E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE Plain String Retrieval", PCDB_RMD_TestCase23},
    { " RMD.24:E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE Plain String Retrieval", PCDB_RMD_TestCase24},
    { " RMD.25:E_PCDB_PROP_RMD_CRITIC_REVIEW Plain String Retrieval", PCDB_RMD_TestCase25},
    { " RMD.26:E_PCDB_PROP_RMD_AWARD_INFO Plain String Retrieval", PCDB_RMD_TestCase26},
    { " RMD.27:E_PCDB_PROP_RMD_MARKET_MESSAGE Plain String Retrieval", PCDB_RMD_TestCase27},
    { " RMD.28:E_PCDB_PROP_RMD_KEYWORD_TAG Plain String Retrieval", PCDB_RMD_TestCase28},
    { " RMD.29:E_PCDB_PROP_RMD_PERSON_TITLE Plain String Retrieval", PCDB_RMD_TestCase29},
    { " RMD.30:E_PCDB_PROP_RMD_PERSON_GIVEN_NAME Plain String Retrieval", PCDB_RMD_TestCase30},
    { " RMD.31:E_PCDB_PROP_RMD_PERSON_FAMILY_NAME Plain String Retrieval", PCDB_RMD_TestCase31},
    { " RMD.32:E_PCDB_PROP_RMD_PERSON_ORGANIZATION Plain String Retrieval", PCDB_RMD_TestCase32},   
	CU_TEST_INFO_NULL
};



XSTATUS PCDB_RMD_test_Plugin_Init(void)
{
    XDEBUG_DEFINE_FUNC(PCDB_RMD_test_Plugin_register)
    XBOOL       pIs_db_ready = XFALSE;
    PCDB_CLIENT pcdbClient;
    XSTATUS     stat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    
    while(X_OK == PCDB_IsDBReady(&pIs_db_ready))
        {
        if(XTRUE == pIs_db_ready)  {	break; }
		else { X_NDS_OS_Time_Delay(500);}
	}
    strcpy(pcdbClient.client_name,"RMD_TEST");
    pcdbClient.pCb_notify_search_stat = NULL;
    pcdbClient.pCb_notify_search_stop= NULL;
    pcdbClient.pCb_notify_update = NULL;
	pcdbClient.pCb_notify_db_status = NULL;
    pcdbClient.max_sessions = 1;
    stat = PCDB_RegisterClient(&pcdbClient, &hRMD_PcdbTestClientHandle );
    if(X_OK != stat)
    {
        /*there is no client slot*/
        stat = XSTATUS_CLIENT_SESSIONS_FULL;
		XDEBUG_LOW_REPORT_0(0u, "XSTATUS_CLIENT_SESSIONS_FULL");
    }
	else
	{
		test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
		SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
		test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
		if(NULL != (void*)pcdbClientID)
		{
			pcdb_notify_Func(pcdbClientID, &test_paylod);
			X_NDS_OS_Time_Delay(2000);
		}
		if(stat == X_OK ){
			XDEBUG_LOW_REPORT_0(0u, "XSTATUS_CLIENT_SESSIONS_FULL");
		}
	}

    XDEBUG_APIEXIT_0(0u, "EXIT");
    return stat;
}


PRVFUNC void PCDB_RMD_TestCase1(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 1")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*             p_Srch_String = NULL;
    XBOOL     bIsDefaultEncoding = XTRUE;
    int ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 1");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_MEDIA_URI;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;

                            stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);

                    if(stat == X_OK)
                    {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.media_data.media_uri,p_Srch_String,PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN);
                    }
                    if(stat == X_OK && (p_Srch_String != NULL))
                    {
                            PCDB_Free(p_Srch_String);
                            p_Srch_String = NULL;
                    }
                    CU_ASSERT(ret == 0);

                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 1");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}


PRVFUNC void PCDB_RMD_TestCase2(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 2")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 2");
	
  	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
            Query_data.prop_num = E_PCDB_PROP_RMD_MEDIA_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                            CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.rmd_info.media_data.media_type);
                     XDEBUG_LOW_REPORT_1(0u,"%d \n",value);
                }

            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
                        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 2");
                }
        
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase3(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 3")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 3");
	
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_STAR_RATING;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                    CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.star_rating);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);

                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
       {
           XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 3");
       }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase4(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 4")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 4");
	

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   
    {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_EPISODE_NUMBER;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                            CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.episode_number);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);                                           
                        }
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 4");
                }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase5(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 5")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 5");
	
 	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        if(stat == X_OK)
         {
        /*make all the calls and compare with your orininal data that's all*/
        
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_SEASON_NUMBER;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                            CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.season_number);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);                   
                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 5");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase6(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 6")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 6");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        if(stat == X_OK)
        {
        /*make all the calls and compare with your orininal data that's all*/
        
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_AUDIO_LANGUAGE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.audio_lang_list.audio_lang[index],p_Srch_String,PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG);
                    }
                    if(stat == X_OK && (p_Srch_String != NULL))
                        {
                            PCDB_Free(p_Srch_String);
                            p_Srch_String = NULL;
                    }
                    CU_ASSERT(ret == 0);

                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
      else
      {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 6");
      }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}
PRVFUNC void PCDB_RMD_TestCase7(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 7")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 7");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;

 	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.subtitle_lang_list.audio_subtitle_lang[index],p_Srch_String,PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG);
                    }
                    if(stat == X_OK && (p_Srch_String != NULL))
                        {
                            PCDB_Free(p_Srch_String);
                            p_Srch_String = NULL;
                    }
                    CU_ASSERT(ret == 0);

                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
       {
           XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 7");
       }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}
PRVFUNC void PCDB_RMD_TestCase8(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 8")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 8");
	

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_AUDIO_FORMAT;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                            CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.audio_format);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);
                         
                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 8");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}
PRVFUNC void PCDB_RMD_TestCase9(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 9")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
   
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 9");
	

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
        
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_ASPECT_RATIO;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                    CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.aspect_ratio);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);

                }


            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
                        }
        else
        {
                XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 9");
                }
        
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}
PRVFUNC void PCDB_RMD_TestCase10(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 10")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 10");
	

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_YEAR_OF_RELEASE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat ;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                            stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                            CU_ASSERT(value == rmd_test_entry[0].Rmd_Cat_entry.year_of_release);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);

                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 10");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
   
}





PRVFUNC void PCDB_RMD_TestCase11(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 11")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 11");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;

	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                        {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                        }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.country_of_release,p_Srch_String,PCDB_RMD_COUNTRY_RELEASE_LEN);
                }
                    CU_ASSERT(ret == 0);
        
                }
        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
       {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 11");
       }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}
PRVFUNC void PCDB_RMD_TestCase12(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 12")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 12");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CRITIC_REVIEW;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat ;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                        {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                        }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.event_critic_list.event_critics[index],p_Srch_String,PCDB_RMD_MAX_CRITIC_REVIEW_LEN);
                }
                    CU_ASSERT(ret == 0);
        
                }
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
       else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 12");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}
PRVFUNC void PCDB_RMD_TestCase13(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 13")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*             p_Srch_String = NULL;
    XBOOL     bIsDefaultEncoding = XTRUE;
    int ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 13");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
        {
        
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_AWARD_INFO;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);

                    if(stat == X_OK)
                    {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                        {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.award_list.awards_list[index],p_Srch_String,PCDB_RMD_MAX_AWARDS_LEN);
                    }
                    CU_ASSERT(ret == 0);

                }
        

        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 13");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
   
}

    PRVFUNC void PCDB_RMD_TestCase14(void)
    {

        XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 14")
        XSTATUS stat = XSTATUS_OK;
        PCDB_QUERY_DATA     Query_data ;
        PCDB_SESSION_HANDLE session_handle ;
        XUSHORT     count;
        PCDB_STRING_DATA string_data;
        PCDB_STRING_LANGUAGE            resultStrLang;
        PCDB_STRING_ENCODING            resultStrEncoding;
        XUCHAR*             p_Srch_String = NULL;
        XBOOL     bIsDefaultEncoding = XTRUE;
        int ret,index;
        XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 14");
        
        string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
    
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
        SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
        test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        if(NULL != (void*)pcdbClientID)
        {
            pcdb_notify_Func(pcdbClientID, &test_paylod);
        }
        
         if(stat == X_OK )
        {
            stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
        }
        session_handle = rmd_test_entry[0].rmd_ssn_hndle;
        if(stat == X_OK)   {
            Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
            Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
            stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
            /*make all the calls and compare with your orininal data that's all*/
            if(stat == X_OK)
            {
                Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
                Query_data.prop_num = E_PCDB_PROP_RMD_MARKET_MESSAGE;
            
                stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/
    
                XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);
    
                for(index = 0;index < count && !stat;index++)
                    {
                        Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                        Query_data.data.RMD_Index = index;
                        stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                        if(stat == X_OK)
    
                            {
                        stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                        }
    
                        if(stat == X_OK)
                        {
                            ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.market_message,p_Srch_String,PCDB_RMD_MARKET_MSG_MAX_LEN);
                        }
                        CU_ASSERT(ret == 0);
    
                    }
            
    
            
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
        }
           else
           {
                XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 14");
           }
        }
        if(stat == X_OK )
	    {
		    stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	    }
        
    }
    PRVFUNC void PCDB_RMD_TestCase15(void)
    {
        XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 15")
        XSTATUS stat = XSTATUS_OK;
        PCDB_QUERY_DATA     Query_data ;
        PCDB_SESSION_HANDLE session_handle ;
        XUSHORT     count;
        PCDB_STRING_DATA string_data;
        PCDB_STRING_LANGUAGE            resultStrLang;
        PCDB_STRING_ENCODING            resultStrEncoding;
        XUCHAR*             p_Srch_String = NULL;
        XBOOL     bIsDefaultEncoding = XTRUE;
        int ret,index;
        XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 15");
        
        string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
    
        test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
        SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
        test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        if(NULL != (void*)pcdbClientID)
        {
            pcdb_notify_Func(pcdbClientID, &test_paylod);
        }
        
          if(stat == X_OK )
        {
            stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
        }
        session_handle = rmd_test_entry[0].rmd_ssn_hndle;
        if(stat == X_OK)   {
            Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
            Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
            stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
            /*make all the calls and compare with your orininal data that's all*/
            if(stat == X_OK)
            {
                Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
                Query_data.prop_num = E_PCDB_PROP_RMD_KEYWORD_TAG;
            
                stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/
    
                XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);
    
                for(index = 0;index < count && !stat;index++)
                    {
                        Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                        Query_data.data.RMD_Index = index;
                        stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                        if(stat == X_OK)
                        {
                            stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                        }
                        if(stat == X_OK)
                            {
                            ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.keyword_tag.keyword_list[index],p_Srch_String,PCDB_RMD_MAX_KEY_TAG_LEN);
                        }
                        CU_ASSERT(ret == 0);
    
                    }
            
    
            
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
        }
           else
           {
                XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 15");
           }
        }
        if(stat == X_OK )
	    {
		    stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	    }
        
    }


 PRVFUNC void PCDB_RMD_TestCase16(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 16")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    XULONG      value;
    int index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 16");
	
	test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    stat = PCDB_GetPropLongEx(session_handle,&Query_data,&value);
                    CU_ASSERT(value = rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].credit_type);
                    XDEBUG_LOW_REPORT_1(0u,"%d \n",value);

                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 16");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase17(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 17")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 17");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;


    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_TITLE;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                            stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_title,p_Srch_String,PCDB_RMD_PERSON_TITLE_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 17");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase18(void)
                        {
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 18")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 18");

	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;


    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
                        }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
                }
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/
        
            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_GIVEN_NAME;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                            stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_given_name,p_Srch_String,PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
        stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
    }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 18");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase19(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 19")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 19");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;


    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_FAMILY_NAME;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                            stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_family_name,p_Srch_String,PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 19");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}

PRVFUNC void PCDB_RMD_TestCase20(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 19")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
    XUCHAR*                         p_Srch_String = NULL;
    XBOOL                           bIsDefaultEncoding = XTRUE;
    int                             ret,index;
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 20");
	
	string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
	
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_ORGANIZATION;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                            stat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,1024,&p_Srch_String);
                    }
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].organisation,p_Srch_String,PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case :20");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
    
}


PRVFUNC void PCDB_RMD_TestCase21(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 21")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  media_uri[PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 21");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = media_uri;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_MEDIA_URI;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                           
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.media_data.media_uri,string_data.string.plain_string.pString,PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 21");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase22(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 22")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  audio_lang[PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 22");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = audio_lang;
	string_data.string.plain_string.string_len = PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_AUDIO_LANGUAGE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                         
					string_data.string.plain_string.string_len = PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.audio_lang_list.audio_lang[index],string_data.string.plain_string.pString,PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG);
                    }
                    CU_ASSERT(ret == 0);
                    
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 22");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase23(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 23")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  subtitle_lang[PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 23");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = subtitle_lang;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_SUBTITLE_LANGUAGE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    
					string_data.string.plain_string.string_len = PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.subtitle_lang_list.audio_subtitle_lang[index],string_data.string.plain_string.pString,PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG);
                    }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 23");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}


PRVFUNC void PCDB_RMD_TestCase24(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 24")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  country_release[PCDB_RMD_COUNTRY_RELEASE_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 24");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = country_release;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_COUNTRY_OF_RELEASE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    
					string_data.string.plain_string.string_len = PCDB_RMD_COUNTRY_RELEASE_LEN;
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.country_of_release,string_data.string.plain_string.pString,PCDB_RMD_COUNTRY_RELEASE_LEN);
                    }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 24");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase25(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 25")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  critic_review[PCDB_RMD_MAX_CRITIC_REVIEW_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 25");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = critic_review;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CRITIC_REVIEW;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    string_data.string.plain_string.string_len = PCDB_RMD_MAX_CRITIC_REVIEW_LEN;       
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.event_critic_list.event_critics[index],string_data.string.plain_string.pString,PCDB_RMD_MAX_CRITIC_REVIEW_LEN);
                    }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 25");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase26(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 26")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  award[PCDB_RMD_MAX_AWARDS_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 26");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = award;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_AWARD_INFO;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    string_data.string.plain_string.string_len = PCDB_RMD_MAX_AWARDS_LEN;     
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.award_list.awards_list[index],string_data.string.plain_string.pString,PCDB_RMD_MAX_AWARDS_LEN);
                    }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 26");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}
PRVFUNC void PCDB_RMD_TestCase27(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 27")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  market_message[PCDB_RMD_MARKET_MSG_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 27");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = market_message;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_MARKET_MESSAGE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    string_data.string.plain_string.string_len = PCDB_RMD_MARKET_MSG_MAX_LEN;         
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                        {
                            ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.market_message,string_data.string.plain_string.pString,PCDB_RMD_MARKET_MSG_MAX_LEN);
                        }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 27");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase28(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 28")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  keyword_tag[PCDB_RMD_MAX_KEY_TAG_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 28");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = keyword_tag;
	stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));

	session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
		if(stat == X_OK)   {
        /*make all the calls and compare with your orininal data that's all*/
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_KEYWORD_TAG;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    string_data.string.plain_string.string_len = PCDB_RMD_MAX_KEY_TAG_LEN;       
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                        {
                            ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.keyword_tag.keyword_list[index],string_data.string.plain_string.pString,PCDB_RMD_MAX_KEY_TAG_LEN);
                        }
                    CU_ASSERT(ret == 0);
                                       
                }
		}	
		else {
			XDEBUG_LOW_REPORT_0(0u, "start retriev FAILED:Test case : 28");
		}
		if(stat == X_OK )
		{
			stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
		}
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase29(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 29")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  person_title[PCDB_RMD_PERSON_TITLE_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 29");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = person_title;
	
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_TITLE;
					 string_data.string.plain_string.string_len = PCDB_RMD_PERSON_TITLE_MAX_LEN;  
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_title,string_data.string.plain_string.pString,PCDB_RMD_PERSON_TITLE_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 29");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}
PRVFUNC void PCDB_RMD_TestCase30(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 30")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  person_given_name[PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 30");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = person_given_name;
	
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_GIVEN_NAME;
					 string_data.string.plain_string.string_len = PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN; 
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_given_name,string_data.string.plain_string.pString,PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 30");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

PRVFUNC void PCDB_RMD_TestCase31(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 31")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  person_family_name[PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 31");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = person_family_name;
	
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_FAMILY_NAME;
					 string_data.string.plain_string.string_len = PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN; 
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].person_family_name,string_data.string.plain_string.pString,PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 31");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}
PRVFUNC void PCDB_RMD_TestCase32(void)
{
    XDEBUG_DEFINE_FUNC("PCDB_RMD_TEST Case: 32")
    XSTATUS stat = XSTATUS_OK;
    PCDB_QUERY_DATA	    Query_data ;
    PCDB_SESSION_HANDLE session_handle ;
    XUSHORT     count;
    PCDB_STRING_DATA string_data;
    int ret,index;
    XUCHAR  person_organisation_name[PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN];
    XDEBUG_LOW_REPORT_0(0u, "Start :Test case : 32");
	
	string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
	string_data.string.plain_string.pString = person_organisation_name;
	
    test_paylod.reason = E_XCATALOG_NOTIFY_PROGRAM_ADDED;
    SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(&(rmd_test_entry[0].Rmd_Cat_entry));
    test_paylod.identifier = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
    if(NULL != (void*)pcdbClientID)
    {
        pcdb_notify_Func(pcdbClientID, &test_paylod);
    }
	
   	if(stat == X_OK )
	{
		stat = PCDB_CreateSession(hRMD_PcdbTestClientHandle, &(rmd_test_entry[0].rmd_ssn_hndle));
	}
    session_handle = rmd_test_entry[0].rmd_ssn_hndle;
    if(stat == X_OK)   {
        Query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
		Query_data.ref_type.program_id = rmd_test_entry[0].Rmd_Cat_entry.prog_id;
        stat = PCDB_StartRetrieveResultForContentId(session_handle,&Query_data);
        /*make all the calls and compare with your orininal data that's all*/
        if(stat == X_OK)
         {
            Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            Query_data.prop_num = E_PCDB_PROP_RMD_CREDIT_TYPE;
        
            stat = PCDB_GetPropShortEx(session_handle,&Query_data,&count);/*print the data*/

            XDEBUG_LOW_REPORT_1(0u,"count = %d \n",count);

            for(index = 0;index < count && !stat;index++)
                {
                    Query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                    Query_data.data.RMD_Index = index;
                    Query_data.prop_num = E_PCDB_PROP_RMD_PERSON_ORGANIZATION;
					string_data.string.plain_string.string_len = PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN; 
                    stat = PCDB_GetPropStringEx(session_handle,&Query_data,&string_data);
                    if(stat == X_OK)
                    {
                        ret = strncmp(rmd_test_entry[0].Rmd_Cat_entry.rmd_info.rmd_credit.credit_info[index].organisation,string_data.string.plain_string.pString,PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN);
                    }
                    CU_ASSERT(ret == 0);
                }
        
            stat = PCDB_StopRetrieveResultForContentId(rmd_test_entry[0].rmd_ssn_hndle,&Query_data);
         }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"start retriev FAILED:Test case : 32");
        }
    }
    if(stat == X_OK )
	{
		stat = PCDB_ReleaseSession(rmd_test_entry[0].rmd_ssn_hndle);
	}
}

