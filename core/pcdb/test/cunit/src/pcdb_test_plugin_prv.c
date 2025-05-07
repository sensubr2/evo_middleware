
#include "pcdb_test_plugin.h"
#include "pcdb_test.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"

#define XCAT_NUMBER_ENTRIES 15
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
#define PCDB_MAX_TEST_CASES 10
#else
#define PCDB_MAX_TEST_CASES 7
#endif

XDEBUG_DEFINE_FILE("pcdb_test_plugin_prv.c", PCDB);

extern XULONG SORT_RESULT_PROGRAMIDS[10][10];

extern XULONG RESULT_TRANSCODE_PROG_IDS[9][6];

typedef struct RESULT
{
	XULONG child_count;
	XULONG viewed_count;
	XULONG non_viewed_count;
};

typedef struct RESULT RESULT_Collapsed;

RESULT_Collapsed RESULT_COLLPASED_TESTCASE2[13] = {
	{0,0,0},
	{0,0,0},
	{3,2,1},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
	{0,0,0},
};


int RESULT_TAG_PROG_IDS[3][5] = {
									{1230,1231,0,0,0},
									{1230,1232,1238,1239,0},
									{1230,1231,0,0,0}
								};

int RESULT_PROGRAMIDS_COLLAPSED[PCDB_MAX_TEST_CASES][XCAT_NUMBER_ENTRIES] = {
															{3001,3003,3004,3005,3006,3007,3008,3009,3010,3011,3012,3013,3014,0,0},
															{3001,3003,3004,3005,3006,3007,3008,3009,3010,3011,3012,3013,3014,0,0},
															{3001,3003,3004,3005,3006,3007,3008,3009,3010,3011,3012,3013,3014,0,0},
															{3001,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
															{3001,3003,3004,3005,3006,3007,3008,3009,3010,3011,3012,3013,3014,0,0},	
															{3014,3013,3012,3011,3010,3009,3008,3007,3006,3005,3004,3003,3001,0,0},
															{3009,3010,3011,3012,3013,3014,3007,3001,3008,3006,3005,3003,3004,0,0},
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
                                                            {3000,3002,3004,3010,0,0,0,0,0,0,0,0,0,0},
															{3005,3011,3013,3007,0,0,0,0,0,0,0,0,0,0},
                                                            {3005,3000,0,0,0,0,0,0,0,0,0,0,0,0}

#endif
														  };		


PRVFUNC XSTATUS PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo(PCDB_SESSION_HANDLE searchHandle,
                                                   PCDB_TEST_RESULT_ELEM**    pTestResultElem,
                                                   XPROGRAM_ID         progId);
PRVFUNC XSTATUS PCDB_Test_Plugin_Prv_AddParamBag(PCDB_PARAMETER_BAG_PARAMETER* pParamBag, 
                                           PCDB_PARAM_TYPE pParamType, 
                                           PCDB_PARAMETER_MATH_OPERATOR  mOperator,   
                                           PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                           XULONG paramVal);
PRVFUNC XSTATUS PCDB_Test_prv_getCriCount(XULONG criteria_Bits, XULONG* paramCount);
PRVFUNC XSTATUS PCDB_Test_Prv_CriBits_AddParamBags(PCDB_PARAMETER_BAG_PARAMETER* pParamBag,
                                                   PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                                   XULONG criteria_Bits, 
                                                   XULONG* param_count);
PRVFUNC XSTATUS PCDB_Test_Validate_Resut(PCDB_TEST_RESULT_ELEM* pResult,
                                         XULONG                 tc_Id);

PUBFUNC XSTATUS PCDB_Test_Plugin_CreateParamBags(pcdb_test_case_struct* pTestCase)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_CreateParamBags)
        
    XSTATUS                         retStat = X_OK;
    PCDB_PLAIN_STRING               plain_str;
    PCDB_PARAMETER_MATH_OPERATOR    pcdbOper = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    PCDB_PARAMETER_LOGIC_OPERATOR   plogicOper = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    PCDB_PARAMETER_BAG_PARAMETER*   pParamBag;
    PCDB_PARAMETER_BAG_PARAMETER*   pLastParamBag = NULL;
    XUSHORT                         itr = 0;
    XULONG                          genre = 0;
    XULONG                          subgenre = 0;
    XULONG                          rating = 0;
    XULONG                          paramCount = 0;
    XULONG                          cri_bag_count = 0;
	XUSHORT							i	= 0;
	XULONG							num_sort_criterion = 0;
    XBOOL                           is_cri_bag = XFALSE;
  //  pcdb_test_case_struct*          pTestCase = NULL;
    PCDB_TEST_SEARCH_FIELDS         search_fields = 0;
    PCDB_TEST_SEARCH_FIELDS         string_fields = SEARCH_STRING_FIELD_EVENT_TITLE | 
                                                    SEARCH_STRING_FIELD_SYNOPSIS;
    
    XDEBUG_APIENTER_0(0u, "ENTRY");
    

    plain_str.pString = NULL;

    while(itr < 32) {
        if(1 & (pTestCase->test_config.search_fields >> itr))   {
           paramCount ++;
        }
		itr++;
    }
    if(pTestCase->test_config.search_fields & SEARCH_ENUM_FIELD_CRITERIA_BITS)  {
        XERR_CHECK_RAISE(
            (X_OK == PCDB_Test_prv_getCriCount(
                                    pTestCase->test_config.program_info.criteria, 
                                    &cri_bag_count)), retStat, X_ERROR);
        paramCount += (cri_bag_count - 1);
    }
    XDEBUG_LOW_REPORT_1(0u,"No Of PCDB param bags = %d", paramCount);
    
    XERR_GO(0 < paramCount);   /*pcdb param bag framing begins*/

    search_fields = pTestCase->test_config.search_fields;
    if(string_fields == (search_fields & string_fields)){
        paramCount += 2;    /* for open/close parnthesis*/
    }
        
    pTestCase->pSearchParam = PCDB_Malloc(paramCount*sizeof(PCDB_SEARCH_PARAM));
    pTestCase->pSearchParam->num_of_params = paramCount;
    pTestCase->pSearchParam->max_results_req = 30;
    pTestCase->pSearchParam->pParam_bag = PCDB_Malloc(paramCount*sizeof(PCDB_PARAMETER_BAG_PARAMETER));
    XERR_CHECK_RAISE((NULL != pTestCase->pSearchParam->pParam_bag), retStat, XSTATUS_PCDB_OUT_OF_MEMORY);
    pParamBag = pTestCase->pSearchParam->pParam_bag;
    
    if(search_fields & string_fields)
    {
        if('\0' != pTestCase->test_config.program_info.event_name[0])
        {
            plain_str.string_len = 1 + strlen(pTestCase->test_config.program_info.event_name);
            plain_str.pString = malloc(plain_str.string_len);
            if(NULL != plain_str.pString)
            {
                strcpy(plain_str.pString,pTestCase->test_config.program_info.event_name);
                
            	if(string_fields == (search_fields & string_fields))
            	{
                    PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                           PCDB_PARAM_TYPE_OPEN_PARANTHESIS,
                                           PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_NONE,
                                           0);
                    pParamBag++;
                    paramCount--;
                    plogicOper = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
            	}
            	if(search_fields & SEARCH_STRING_FIELD_EVENT_TITLE)
            	{
                    PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, PCDB_PARAM_TYPE_EVENT_NAME,
                                           PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                           plogicOper,
                                           (XULONG)(&plain_str));
                    pLastParamBag = pParamBag;
                    pParamBag++;
                    paramCount--;/*for event name match param bag*/
                    if(PCDB_PARAMETER_LOGIC_OPERATOR_OR == plogicOper) {
                        /*synopsis param bag doesnot need logical operator 
                        logical operator should go in the case of close paranthesis*/
                        plogicOper = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
                    }
                    else {
                        plogicOper = PCDB_PARAMETER_LOGIC_OPERATOR_AND;                    
                    }
            	}
                if(search_fields & SEARCH_STRING_FIELD_SYNOPSIS)
            	{
                    PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                                PCDB_PARAM_TYPE_EVENT_SYNOPSIS,
                                                PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                                plogicOper,
                                                (XULONG)(&plain_str));
                    pLastParamBag  = pParamBag;
                    pParamBag++;
                    paramCount--;   /*for synopsis match param bag*/;
                }
            	if(string_fields == (search_fields & string_fields))
            	{
                    PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                           PCDB_PARAM_TYPE_CLOSE_PARANTHESIS,
                                           PCDB_PARAMETER_MATH_OPERATOR_NONE,
                                           PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                           0);
                    pLastParamBag  = pParamBag;
                    pParamBag++;
                    paramCount--;
                    plogicOper = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
            	}
            }
			else
			{   
			    XDEBUG_LOW_REPORT_0(0u, "string mem alloc failed");
			}
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u,"NULL input String with valid string search fields");
		}
    }

    search_fields = pTestCase->test_config.search_fields;
    while(0 != paramCount)
    {
        if(SEARCH_ENUM_FIELD_RECORD_STATUS & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_RECORD_STATUS, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.record_status);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_RECORD_STATUS);
        }
        else if(SEARCH_ENUM_FIELD_PDL_DOWNLOAD_STATUS & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.download_status);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_PDL_DOWNLOAD_STATUS);
        }
        else if(SEARCH_ENUM_FIELD_REMINDER_STATUS & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_REMINDER_STATUS, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.reminder_status);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_REMINDER_STATUS);
        }
        else if(SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_PDL_CONTENT_TYPE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.content_type);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE);
        }
        else if(SEARCH_ENUM_FIELD_CONTENT_STATUS & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_CONTENT_STATUS, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.content_status);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_CONTENT_STATUS);
        }
        else if(SEARCH_ENUM_FIELD_BOOKING_TYPE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_BOOKING_TYPE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.pcdb_booking_type);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_BOOKING_TYPE);
        }
        else if(SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_BASE_BOOKING_TYPE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.pcdb_base_type);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE);
        }
        else if(SEARCH_ENUM_FIELD_BOOKING_SOURCE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_BOOKING_SOURCE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.pcdb_booking_source);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_BOOKING_SOURCE);
        }
        else if(SEARCH_ENUM_FIELD_CRITERIA_BITS & search_fields)  {
            PCDB_Test_Prv_CriBits_AddParamBags(pParamBag,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.criteria,
                                             &cri_bag_count);
            is_cri_bag = XTRUE;
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_ENUM_FIELD_CRITERIA_BITS);
        }
        else if(SEARCH_NUM_FIELD_SERIES_ID & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_SERIES_ID, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.series_id);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_SERIES_ID);
        }
        else if(SEARCH_NUM_FIELD_PROGRAM_ID & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_PROGRAM_ID, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.program_id);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_PROGRAM_ID);
        }
        else if(SEARCH_NUM_FIELD_LOGICAL_CHANNEL & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_LOGICAL_CHANNEL, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.logical_channel_no);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_LOGICAL_CHANNEL);
        }
        else if(SEARCH_NUM_FIELD_FED & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_FED, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.fed);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_FED);
        }
        else if(SEARCH_NUM_FIELD_START_TIME & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_START_TIME, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.start_time);
            
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_START_TIME);
        }
        else if(SEARCH_NUM_FIELD_END_TIME & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_END_TIME, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             pTestCase->test_config.program_info.end_time);
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_END_TIME);
        }
        else if(SEARCH_NUM_FIELD_PARENTAL_RATING & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_PARENTAL_RATING, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             ((pTestCase->test_config.program_info.gsrf >> PCDB_RATING_SHIFT_BITS) & PCDB_SHORT_MASK));
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_PARENTAL_RATING);
        }
        else if(SEARCH_NUM_FIELD_GENRE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_GENRE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             ((pTestCase->test_config.program_info.gsrf >> PCDB_GENRE_SHIFT_BITS) & PCDB_NIBBLE_MASK));            
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_GENRE);
        }
        else if(SEARCH_NUM_FIELD_SUB_GENRE & search_fields)  {
            PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                             PCDB_PARAM_TYPE_SUB_GENRE, 
                                             pcdbOper,
                                             PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                             ((pTestCase->test_config.program_info.gsrf >> PCDB_SUB_GENRE_SHIFT_BITS) & PCDB_NIBBLE_MASK));
            PCDB_TEST_PLUGIN_CLEARFIELD(search_fields, SEARCH_NUM_FIELD_SUB_GENRE);
        }
        else /* an invalid param from client*/
        {
            pTestCase->pSearchParam->num_of_params--;/* reduce the number of param bags*/    
        }
        
        if(XTRUE == is_cri_bag)  {
            pLastParamBag = pParamBag + (cri_bag_count - 1);
            paramCount -= cri_bag_count;   /*loop count*/
            pParamBag += cri_bag_count;    /*pcdb param bag*/        
            cri_bag_count = 0;
            is_cri_bag  = XFALSE;
        }
        else {
            pLastParamBag = pParamBag;
            paramCount--; 
            pParamBag++;    /*pcdb param bag*/        
        }
    }
    if(NULL != pLastParamBag)
    {
        pLastParamBag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(plain_str.pString != NULL)
    {
        free(plain_str.pString);
    }
    return retStat;

}

PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Retrieve_Results(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Retrieve_Results)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr = 0;
    PCDB_SESSION_HANDLE searchHandle = 
        pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

/*    for(itr =0;itr<*pNumElems;itr++)
    {
        if(gXcatTestStruct[Test_Case_ID].prog_id == pProgIds[itr]){
            gpcdbTestStruct[Test_Case_ID].bIsTestSuccess = XTRUE;
            break;
        }
    }
*/
    if(0 != *pNumElems)
    {   
        /**/
        pcdbStat = PCDB_ResultList_Create(pResultList);
        XERR_CHECK_RAISE((pcdbStat == X_OK), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
        
        pcdbStat = PCDB_Test_Plugin_Util_Get_Results(searchHandle, pProgIds, 
                                                *pNumElems, *pResultList);    
        XERR_CHECK_RAISE((pcdbStat == X_OK), pcdbStat, X_ERROR);
        pcdbStat = X_OK;
    }
    
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Retrieve_Results_Sort(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
								  XULONG					Test_Case_ID,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Retrieve_Results_Sort)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr = 0;
    PCDB_SESSION_HANDLE searchHandle = 
        pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    for(itr =0;itr<*pNumElems;itr++)
    {
		printf("Prog id = %u \n",pProgIds[itr]);
        if(SORT_RESULT_PROGRAMIDS[Test_Case_ID][itr] != pProgIds[itr]){
            pTestCase->bIsTestSuccess = XFALSE;
			break;
        }
		pTestCase->bIsTestSuccess = XTRUE;
    }

    if(0 != *pNumElems)
    {   
        /**/
        pcdbStat = PCDB_ResultList_Create(pResultList);
        XERR_CHECK_RAISE((pcdbStat == X_OK), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);
        
        pcdbStat = PCDB_Test_Plugin_Util_Get_Results(searchHandle, pProgIds, 
                                                *pNumElems, *pResultList);    
        XERR_CHECK_RAISE((pcdbStat == X_OK), pcdbStat, X_ERROR);
        pcdbStat = X_OK;
    }
    
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}


/*Validate the results of tag search test cases */
PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Validate_Tag_Results(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
								  XULONG					Test_Case_ID,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Validate_Tag_Results)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr  = 0;
	XUSHORT             itr1 = 0;
	XUSHORT				tag_count = 0;
	PCDB_QUERY_DATA		query_data;
	PCDB_STRING_DATA	string_data;
    PCDB_STRING_LANGUAGE            resultStrLang;
    PCDB_STRING_ENCODING            resultStrEncoding;
	XUCHAR*             p_Srch_String = NULL;
    PCDB_SESSION_HANDLE searchHandle = 
        pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    for(itr =0;itr<*pNumElems;itr++)
    {
		printf("Prog id = %u \n",pProgIds[itr]);
        if(RESULT_TAG_PROG_IDS[Test_Case_ID][itr] != pProgIds[itr]){
            pTestCase->bIsTestSuccess = XFALSE;
			break;
        }
		else
		{
			switch(Test_Case_ID)
			{
				case 0:
					pcdbStat = PCDB_PVR_StartRetriveResultForProgId(searchHandle,pProgIds[itr],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
					if(XSTATUS_OK != pcdbStat)
					{
						printf("Error in PCDB_PVR_StartRetriveResultForProgId\n");
					}
					query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
					query_data.prop_num = E_PCDB_PROP_USER_TAG_NAME;
					query_data.ref_type.program_id = pProgIds[itr];
					query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
					pcdbStat = PCDB_GetPropShortEx(searchHandle,&query_data,&tag_count);
					switch(pProgIds[itr])
					{
						case 1230:
							if(tag_count == 64)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						case 1231:
							if(tag_count == 1)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						default:
							break;
					}
					pcdbStat = PCDB_PVR_StopRetriveResultForProgId(searchHandle,pProgIds[itr],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
					break;


				case 1:
					pcdbStat = PCDB_PVR_StartRetriveResultForProgId(searchHandle,pProgIds[itr],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
					if(XSTATUS_OK != pcdbStat)
					{
						printf("Error in PCDB_PVR_StartRetriveResultForProgId\n");
					}
					query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
					query_data.prop_num = E_PCDB_PROP_USER_TAG_NAME;
					query_data.ref_type.program_id = pProgIds[itr];
					query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
					pcdbStat = PCDB_GetPropShortEx(searchHandle,&query_data,&tag_count);
					switch(pProgIds[itr])
					{
						case 1230:
							if(tag_count == 64)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										//printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						case 1232:
							if(tag_count == 1)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						case 1238:
							if(tag_count == 2)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						case 1239:
							if(tag_count == 2)
							{
								pTestCase->bIsTestSuccess = XTRUE;
								for(itr1=0;itr1<tag_count;itr1++)
								{
									query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
									query_data.data.index = itr1;
									string_data.string_type = PCDB_STRING_TYPE_SYSTEM_STRING;
									pcdbStat = PCDB_GetPropStringEx(pTestCase->hPcdbSession,&query_data,&string_data);
									if(pcdbStat == X_OK)
									{
										pcdbStat = PCDB_Utils_GetSystemString(string_data.string.system_string,&resultStrEncoding,&resultStrLang,64,&p_Srch_String);
										printf("Tag_Name =%s\n",p_Srch_String);
									}
									if(pcdbStat == X_OK && (p_Srch_String != NULL))
									{
										PCDB_Free(p_Srch_String);
										p_Srch_String = NULL;
									}

								}

							}
							else
							{
								pTestCase->bIsTestSuccess = XFALSE;
								printf("Fetching Tag Name failed !!!!!!!!\n");
							}
							break;
						default:
							break;
					}
					pcdbStat = PCDB_PVR_StopRetriveResultForProgId(searchHandle,pProgIds[itr],PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
					break;

				default:
					pTestCase->bIsTestSuccess = XTRUE;
					break;
			}

		}
		
    }

   
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}



/*Validate the results of transcode test cases */
PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Validate_Transcode_Results(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
								  XULONG					Test_Case_ID,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Validate_Transcode_Results)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr = 0;
    PCDB_SESSION_HANDLE searchHandle = 
        pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    for(itr =0;itr<*pNumElems;itr++)
    {
		printf("Prog id = %u \n",pProgIds[itr]);
        if(RESULT_TRANSCODE_PROG_IDS[Test_Case_ID][itr] != pProgIds[itr]){
            pTestCase->bIsTestSuccess = XFALSE;
			break;
        }
		pTestCase->bIsTestSuccess = XTRUE;
    }

   
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}



PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC2(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList,
								  XULONG					Test_Case_ID)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC2)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr = 0;
	XULONG				child_count      = 0;
	XULONG				viewed_count     = 0;
	XULONG				non_viewed_count = 0;
    PCDB_SESSION_HANDLE searchHandle = pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    if(0 != *pNumElems)
    {   
        for(itr =0;itr<*pNumElems;itr++)
		{
			if(RESULT_PROGRAMIDS_COLLAPSED[Test_Case_ID][itr] != pProgIds[itr])
			{
				pTestCase->bIsTestSuccess = XFALSE;
				break;		     
			}
			else
			{
			   pcdbStat = PCDB_StartRetriveResultForProgId (searchHandle, 
											pProgIds[itr], PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
			   pcdbStat = PCDB_GetPropLong(searchHandle, pProgIds[itr], E_PCDB_PROP_GROUP_CHILD_COUNT, 
							   &child_count);
			   pcdbStat = PCDB_GetPropLong(searchHandle, pProgIds[itr], E_PCDB_PROP_GROUP_VIEWED_CHILD_COUNT,
							   &viewed_count);
			   pcdbStat = PCDB_GetPropLong(searchHandle, pProgIds[itr], E_PCDB_PROP_GROUP_NONVIEWED_CHILD_COUNT,
							   &non_viewed_count);
			   pcdbStat = PCDB_StopRetriveResultForProgId (searchHandle, 
								   pProgIds[itr], PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
			   if((child_count	== RESULT_COLLPASED_TESTCASE2[itr].child_count) &&
				  (viewed_count	== RESULT_COLLPASED_TESTCASE2[itr].viewed_count) &&
				  (non_viewed_count	== RESULT_COLLPASED_TESTCASE2[itr].non_viewed_count)) {
                    pTestCase->bIsTestSuccess = XTRUE;
			   }
			   else {
					pTestCase->bIsTestSuccess = XFALSE;
					break;	
			   }
			}		 
	    }
	}
    
    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}


PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC1(
                                  pcdb_test_case_struct*	pTestCase,
                                  XULONG                    retrievalIndex,
                                  XULONG*                   pNumElems, 
                                  PCDB_RESULT_SYSTEM_DLIST* pResultList,
								  XULONG					Test_Case_ID)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Retrieve_Results_Collapsed_TC1)
           
    XSTATUS             pcdbStat = X_OK;
    XPROGRAM_ID*        pProgIds = NULL;
    XUSHORT             itr = 0;
    PCDB_SESSION_HANDLE searchHandle = 
        pTestCase->hPcdbSession;

	XDEBUG_APIENTER_0(0u, "ENTRY");

	pProgIds = (XPROGRAM_ID*)PCDB_Malloc((*pNumElems) * sizeof(XPROGRAM_ID));
    XERR_CHECK_RAISE((NULL != pProgIds), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pcdbStat = PCDB_GetResultProgramIds(searchHandle, retrievalIndex, 
                        pNumElems, pProgIds, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    XERR_CHECK_RAISE((X_OK == pcdbStat), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    for(itr =0;itr<*pNumElems;itr++)
    {
		printf("Prog id = %u ",pProgIds[itr]);
        if(RESULT_PROGRAMIDS_COLLAPSED[Test_Case_ID][itr] != pProgIds[itr]){
            pTestCase->bIsTestSuccess = XFALSE;
            printf("; Expected = %u \n",
                RESULT_PROGRAMIDS_COLLAPSED[Test_Case_ID][itr]);
			break;
        }
        else {
            printf("\n");
        }
		pTestCase->bIsTestSuccess = XTRUE;
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pProgIds)
    {
        PCDB_Free(pProgIds);
    }
	return pcdbStat;
}


PUBFUNC XSTATUS PCDB_Test_Plugin_Util_Get_Results(PCDB_SESSION_HANDLE     searchHandle,
                                            XPROGRAM_ID*             pProgIds, 
                                            XULONG                   numElems,
                                            PCDB_RESULT_SYSTEM_DLIST pResultList)      
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Util_Get_Results)
    void*           pTestResultElem = NULL;
    XSTATUS         pcdbStat = X_ERROR;

    XDEBUG_APIENTER_0(0u, "ENTRY");
    while(numElems > 0)
    {
        if(NULL == pTestResultElem)
        {
            pcdbStat = PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo(searchHandle, 
                                                    (PCDB_TEST_RESULT_ELEM**)(&pTestResultElem), 
                                                    *pProgIds);
            pProgIds++;
        }
        if(X_OK != pcdbStat)
        {
            numElems--;
            pTestResultElem = NULL;
        }
        else
        {
            numElems--;
            pcdbStat = PCDB_ResultList_AppendNode((void*)pTestResultElem, pResultList);
            XERR_CHECK_RAISE((pcdbStat == X_OK), pcdbStat, XSTATUS_LIST_FULL);
            pTestResultElem = NULL;
        }
    }

    XDEBUG_APIEXIT_0(0u, "EXIT");
    XDEBUG_EXIT_POINT;
    if(NULL != pTestResultElem)
    { 
        free(pTestResultElem);        
    }
    return pcdbStat;
}

PUBFUNC XSTATUS PCDB_Test_Plugin_PrintnFreeSearchResults(
                                            PCDB_RESULT_SYSTEM_DLIST result_list,
                                            XBOOL                    bIsExpandResults,
                                            XUSHORT                  tc_id)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_PrintnFreeSearchResults)
    SYSTEMUTIL_DLIST_ListNode_t     Node;
    PCDB_TEST_RESULT_ELEM           *pResult;

    Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)result_list);
    if(NULL != Node)    {
        do{
            pResult = (PCDB_TEST_RESULT_ELEM*)PCDB_ResultList_NodeGet(Node);
            XDEBUG_LOW_REPORT_2(0u,"PROG ID: %d ; Event Name : %s \n", 
                                    pResult->prog_id, pResult->result_name);
            //printf("PROG ID: %d ; Event Name : %s \n", 
            //                       pResult->prog_id, pResult->result_name);
            if((XTRUE != bIsExpandResults) && (XTRUE == pResult->is_collapsed) ){
                gpcdbTestStruct[tc_id].collapse_id = pResult->series_id;
            }
            if(X_OK == PCDB_Test_Validate_Resut(pResult,tc_id))   {
                gpcdbTestStruct[tc_id].bIsTestSuccess = XTRUE;
            }
            free((void*)pResult);
            if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)result_list)) {
                break;
            }
            else    {
                Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)result_list, Node);
            }
        }while (1);
        if(X_OK == PCDB_ResultList_Destroy(&result_list))   {
            XDEBUG_LOW_REPORT_0(0u," list free success\n");
        }
    }
    return X_OK;
}


PRVFUNC XSTATUS PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo(PCDB_SESSION_HANDLE searchHandle,
                                                   PCDB_TEST_RESULT_ELEM**    pTestResultElem,
                                                   XPROGRAM_ID         progId)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Prv_RetrieveSearchResultInfo)

	XSTATUS	            pcdbStat = X_ERROR;
    XUCHAR              StreamDef;
    XULONG              bookingType;
    PCDB_TEST_RESULT_ELEM*    pTestSearchResult = NULL;    
    PCDB_STRING_DATA    p_result_string;
    XDEBUG_APIENTER_1(0u, "ENTRY: search Handle = 0x%8x", searchHandle);

    *pTestResultElem = malloc(sizeof(PCDB_TEST_RESULT_ELEM));
    XERR_CHECK_RAISE((*pTestResultElem != NULL), pcdbStat, XSTATUS_PCDB_OUT_OF_MEMORY);

    pTestSearchResult = *pTestResultElem;

    memset(pTestSearchResult, 0, sizeof(PCDB_TEST_RESULT_ELEM));
    p_result_string.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
    p_result_string.string.plain_string.pString = pTestSearchResult->result_name;
    p_result_string.string.plain_string.string_len = PCDB_MAX_EVENT_NAME_LENGTH;

    pcdbStat = PCDB_StartRetriveResultForProgId (searchHandle, 
                                        progId, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

	if(X_OK == pcdbStat)
	{
        pcdbStat = PCDB_GetPropString (searchHandle, progId, 
									   E_PCDB_PROP_EVENT_NAME,
                                       &p_result_string);
        pTestSearchResult->prog_id = progId;

        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_START_TIME,
                                    (XULONG*) &pTestSearchResult->recorded_time);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_BOOKING_TYPE,
                                        (XULONG*) &bookingType);
	    pcdbStat = PCDB_GetPropChar(searchHandle, progId, E_PCDB_PROP_STREAM_DEFINITION_TYPE, 
                                        &StreamDef);

        pTestSearchResult->dvr_flag |= 
                 (bookingType & F_XBOOKING_TYPE_PULL) ? PCDB_RESULT_ATTRIB_PDL : 0|
                 (bookingType & F_XBOOKING_TYPE_EXPLICIT) ? PCDB_RESULT_ATTRIB_USER_RECORDED : 0|
                 (bookingType & F_XBOOKING_TYPE_PUSH) ? PCDB_RESULT_ATTRIB_PUSH : 0;
        pTestSearchResult->dvr_flag |= 
                 (StreamDef & XSTREAM_DEFINITION_TYPE_VIDEO_HD) ? PCDB_RESULT_ATTRIB_HD : PCDB_RESULT_ATTRIB_SD;

        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_SERIES_ID,
                                                        &pTestSearchResult->series_id);
        
        if(pTestSearchResult->series_id != 0) 
        {   
            pcdbStat = PCDB_GetPropBool(searchHandle, progId, 
                        E_PCDB_PROP_IS_COLLAPSED, &pTestSearchResult->is_collapsed);
        }
        
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_DURATION,
                                  (XULONG*)(&(pTestSearchResult->duration)));
        pcdbStat = PCDB_GetPropChar(searchHandle, progId, E_PCDB_PROP_GENRE, 
											&(pTestSearchResult->genre));
        pcdbStat = PCDB_GetPropChar(searchHandle, progId, E_PCDB_PROP_SUBGENRE, 
											&(pTestSearchResult->sub_genre));
        pcdbStat = PCDB_GetPropShort(searchHandle, progId, E_PCDB_PROP_RATING,
                                            &pTestSearchResult->parental_rating);
        pcdbStat = PCDB_GetPropChar(searchHandle, progId, E_PCDB_PROP_PROP_FLAGS, 
                                            &pTestSearchResult->content ); 
        pcdbStat = PCDB_GetPropShort(searchHandle, progId, E_PCDB_PROP_RELEVANCY_SCORE,
                                            &pTestSearchResult->relevancy_score);

        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_PROGRAM_SIZE_KB, 
                                    &pTestSearchResult->programSizeInKB);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_UTC_OFFSET,
                                    &pTestSearchResult->utcTimeOffset);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_BOOKING_TIME,
                                    &pTestSearchResult->bookingTime);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_DISK_QUOTA_ID,
                                    &pTestSearchResult->diskQuotaId);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_START_TIME_EXTENSION,
                                    &pTestSearchResult->startTimeExt);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_OFFER_ID,
                                    &pTestSearchResult->offerId);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_SIGNUP_ID,
                                    &pTestSearchResult->signupId);
        pcdbStat = PCDB_GetPropShort(searchHandle, progId, E_PCDB_PROP_FECM_ID, 
                                    &pTestSearchResult->fecmId);

        p_result_string.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        p_result_string.string.plain_string.pString = pTestSearchResult->channelName;
        p_result_string.string.plain_string.string_len = PCDB_MAX_CHANNEL_NAME_LENGTH;
       
        pcdbStat = PCDB_GetPropString(searchHandle, progId, 
                                E_PCDB_PROP_CHANNEL_NAME, &p_result_string);

        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_PROGRAM_SIZE_KB, 
                                    &pTestSearchResult->programSizeInKB);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_UTC_OFFSET,
                                    &pTestSearchResult->utcTimeOffset);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_BOOKING_TIME,
                                    &pTestSearchResult->bookingTime);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_DISK_QUOTA_ID,
                                    &pTestSearchResult->diskQuotaId);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_START_TIME_EXTENSION,
                                    &pTestSearchResult->startTimeExt);
        pcdbStat = PCDB_GetPropLong(searchHandle, progId, E_PCDB_PROP_OFFER_ID,
                                    &pTestSearchResult->offerId);
        pcdbStat = PCDB_GetPropShort(searchHandle, progId, E_PCDB_PROP_FECM_ID, 
                                    &pTestSearchResult->fecmId);

        p_result_string.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        p_result_string.string.plain_string.pString = pTestSearchResult->channelName;
        p_result_string.string.plain_string.string_len = PCDB_MAX_CHANNEL_NAME_LENGTH;
       
        pcdbStat = PCDB_GetPropString(searchHandle, progId, 
                                E_PCDB_PROP_CHANNEL_NAME, &p_result_string);
		pcdbStat = PCDB_StopRetriveResultForProgId (searchHandle, 
                                        progId, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
        
	}
    
    XDEBUG_EXIT_POINT;
    if(X_OK != pcdbStat)
    {
        free(*pTestResultElem);
        *pTestResultElem = NULL;
    }
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return pcdbStat;
}


PRVFUNC XSTATUS PCDB_Test_Plugin_Prv_AddParamBag(PCDB_PARAMETER_BAG_PARAMETER* pParamBag, 
                                            PCDB_PARAM_TYPE pParamType, 
                                            PCDB_PARAMETER_MATH_OPERATOR  mOperator,   
                                            PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                            XULONG paramVal)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Plugin_Prv_AddParamBag)

    XSTATUS retStat = X_OK;
    PCDB_PLAIN_STRING* plain_str = NULL;
    
    XDEBUG_APIENTER_2(0u,"ENTRY: Param bag type %u, val(%d)",pParamType, paramVal);
    switch(pParamType)
    {
        case PCDB_PARAM_TYPE_EVENT_NAME:
        case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
            pParamBag->type = pParamType;
            pParamBag->lOperator = lOperator;
            pParamBag->mOperator = mOperator;
            pParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
            plain_str  = (PCDB_PLAIN_STRING*)paramVal;
            if((NULL != plain_str->pString) &&  (0 != plain_str->string_len))
            {
                pParamBag->data.string_data.string.plain_string.pString = 
                        (XUCHAR*)PCDB_Malloc((plain_str->string_len + 1) * sizeof(XUCHAR));
                memcpy(pParamBag->data.string_data.string.plain_string.pString,
                                            plain_str->pString, plain_str->string_len + 1);
                pParamBag->data.string_data.string.plain_string.string_len = plain_str->string_len;
                pParamBag->data.string_data.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
            }
            break;
        case PCDB_PARAM_TYPE_GENRE:                
        case PCDB_PARAM_TYPE_SUB_GENRE:                
        case PCDB_PARAM_TYPE_START_TIME:               
        case PCDB_PARAM_TYPE_PARENTAL_RATING:      
        case PCDB_PARAM_TYPE_STREAM_DEFINITION:
        case PCDB_PARAM_TYPE_PPV_STAT:
        case PCDB_PARAM_TYPE_EVENT_TYPE:
        case PCDB_PARAM_TYPE_IS_VIEWED:
        case PCDB_PARAM_TYPE_IS_EVENT_LOCKED:
        case PCDB_PARAM_TYPE_IS_USER_SHAREABLE:
        case PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE:
        case PCDB_PARAM_TYPE_EVENT_STATE:         
        case PCDB_PARAM_TYPE_RECORD_STATUS:
        case PCDB_PARAM_TYPE_SERIES_ID:
        case PCDB_PARAM_TYPE_PROGRAM_ID:
        case PCDB_PARAM_TYPE_LOGICAL_CHANNEL:
        case PCDB_PARAM_TYPE_FED:
        case PCDB_PARAM_TYPE_END_TIME:
        case PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS:
        case PCDB_PARAM_TYPE_REMINDER_STATUS:
        case PCDB_PARAM_TYPE_PDL_CONTENT_TYPE:
        case PCDB_PARAM_TYPE_CONTENT_STATUS:
        case PCDB_PARAM_TYPE_BOOKING_TYPE:
        case PCDB_PARAM_TYPE_BASE_BOOKING_TYPE:
        case PCDB_PARAM_TYPE_BOOKING_SOURCE:            
            pParamBag->type = pParamType;
            pParamBag->lOperator = lOperator;
            pParamBag->mOperator = mOperator;
            pParamBag->data.int_value = paramVal;
            break;
        case PCDB_PARAM_TYPE_OPEN_PARANTHESIS:	
        case PCDB_PARAM_TYPE_CLOSE_PARANTHESIS:
            pParamBag->type = pParamType;
            pParamBag->lOperator = lOperator;
            pParamBag->mOperator = mOperator;
            pParamBag->data.int_value = 0;
            break;
        default:
            retStat = X_ERROR;
            break;
    }			
    XDEBUG_APIEXIT_0(0u, "EXIT");
    return retStat;
}

PRVFUNC XSTATUS PCDB_Test_prv_getCriCount(XULONG criteria_Bits, XULONG* param_count)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_prv_getCriCount)

    XSTATUS retStat = X_OK;

    if(criteria_Bits & PCDB_PBAG_STREAM_DEF_MASK)          {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_PBAG_PPV_STAT_FLAGS_MASK)      {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_PBAG_EVENT_TYPE_MASK)          {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_VIEWED)    {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_LOCKED)    {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE) {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE) {
        (*param_count)++;
    }
    if(criteria_Bits & PCDB_PBAG_EVENT_STATE_FLAG_MASK)    {
        (*param_count)++;
    }
    return retStat;
}

/*  param_count : in out parameter*/
PRVFUNC XSTATUS PCDB_Test_Prv_CriBits_AddParamBags(PCDB_PARAMETER_BAG_PARAMETER* pParamBag,
                                                   PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                                                   XULONG criteria_Bits, 
                                                   XULONG* param_count)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Prv_CriBits_AddParamBags)

    XSTATUS retStat = X_OK;
    XULONG  tempCriflag = 0;
    XULONG  temp_param_count = *param_count;

    XJMP_GO_S(0 != temp_param_count);
    tempCriflag = criteria_Bits & PCDB_PBAG_STREAM_DEF_MASK;
    if(tempCriflag)       {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_STREAM_DEFINITION, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }
    tempCriflag = criteria_Bits & PCDB_PBAG_PPV_STAT_FLAGS_MASK;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_PPV_STAT, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }
    tempCriflag = criteria_Bits & PCDB_PBAG_EVENT_TYPE_MASK;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_EVENT_TYPE, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }

    tempCriflag = criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_VIEWED;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_IS_VIEWED, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }

    tempCriflag = criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_LOCKED;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_IS_EVENT_LOCKED, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }

    tempCriflag = criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_IS_USER_SHAREABLE, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }

    tempCriflag = criteria_Bits & PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        XJMP_GO_S(0 != temp_param_count);
        tempCriflag = 0;
    }

    tempCriflag = criteria_Bits & PCDB_PBAG_EVENT_STATE_FLAG_MASK;
    if(tempCriflag)   {
        PCDB_Test_Plugin_Prv_AddParamBag(pParamBag, 
                                         PCDB_PARAM_TYPE_EVENT_STATE, 
                                         PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO,
                                         PCDB_PARAMETER_LOGIC_OPERATOR_AND,
                                         tempCriflag);
        pParamBag++;
        temp_param_count--;
        tempCriflag = 0;
    }

    XDEBUG_EXIT_POINT;
    if(0 != temp_param_count)   {        
        *param_count -= temp_param_count;
        XDEBUG_LOW_REPORT_1(0u, 
            "criteria bag param bags count incorrrect : %d remainig", temp_param_count);
    }
    return retStat;
        
}

PRVFUNC XSTATUS PCDB_Test_Validate_Resut(PCDB_TEST_RESULT_ELEM* pResult,
                                         XULONG                 tc_Id)
{
    XDEBUG_DEFINE_FUNC(PCDB_Test_Validate_Resut)
        
    CTLG_PARTIAL_ENTRY*  pCat_Entry = &(gXcatTestStruct[tc_Id]);

    XSTATUS     status = X_OK;
    XUCHAR      genre;             
    XUCHAR      subGenre;

    XERR_CHECK_RAISE((!strcmp(pResult->result_name,pCat_Entry->event_title)),
                                                                status, X_ERROR);
    XERR_CHECK_RAISE((pResult->prog_id == pCat_Entry->prog_id), status, X_ERROR);
    XERR_CHECK_RAISE((pResult->recorded_time == pCat_Entry->start_time),
                                                                status, X_ERROR);    
    XERR_CHECK_RAISE((pResult->series_id == pCat_Entry->series_id), 
                                                                status, X_ERROR);    

    subGenre = pCat_Entry->event_genre & PCDB_XCAT_SUB_GENRE_MASK_BITS;

    genre = (pCat_Entry->event_genre & PCDB_XCAT_GENRE_MASK_BITS) >> PCDB_XCAT_GENRE_SHIFT;

   
    XERR_CHECK_RAISE((pResult->genre == genre), status, X_ERROR);    
    XERR_CHECK_RAISE((pResult->sub_genre == subGenre), status, X_ERROR);    
    XERR_CHECK_RAISE((pResult->series_id == pCat_Entry->series_id), 
                                                                status, X_ERROR);    
    XERR_CHECK_RAISE((pResult->series_id == pCat_Entry->series_id), 
                                                                status, X_ERROR);    
    //printf("PCDB_Test_Validate_Resut: parental_rating= \"%u\"\n", pResult->parental_rating);    

    XERR_CHECK_RAISE((pResult->parental_rating == pCat_Entry->parental_rating), 
                                                                status, X_ERROR);    
#if 0
#ifdef PCDB_DEBUG_NON_SEARCHABLE_FIELDS
    printf("\nPCDB_Test_Validate_Resut: propflags = 0x%04x\n", pResult->content);
    printf("PCDB_Test_Validate_Resut: programSizeInKB = %lu\n", pResult->programSizeInKB);
    printf("PCDB_Test_Validate_Resut: utcTimeOffset = %lu\n" ,pResult->utcTimeOffset);
    printf("PCDB_Test_Validate_Resut: bookingTime = %lu\n", pResult->bookingTime);
    printf("PCDB_Test_Validate_Resut: diskQuotaId = 0x%08lx\n", pResult->diskQuotaId);
    printf("PCDB_Test_Validate_Resut: startTimeExt = %lu\n", pResult->startTimeExt);
    printf("PCDB_Test_Validate_Resut: offerId = 0x%08lx\n", pResult->offerId);
    printf("PCDB_Test_Validate_Resut: signupId = 0x%08lx\n", pResult->signupId);
    printf("PCDB_Test_Validate_Resut: fecmId = 0x%04x\n", pResult->fecmId);
    printf("PCDB_Test_Validate_Resut: channelName = \"%s\"\n", pResult->channelName);

#endif

#ifdef PCDB_DEBUG_NON_SEARCHABLE_FIELDS
    printf("\nPCDB_Test_Validate_Resut: propflags = 0x%04x\n", pResult->content);
    printf("PCDB_Test_Validate_Resut: programSizeInKB = %lu\n", pResult->programSizeInKB);
    printf("PCDB_Test_Validate_Resut: utcTimeOffset = %lu\n" ,pResult->utcTimeOffset);
    printf("PCDB_Test_Validate_Resut: bookingTime = %lu\n", pResult->bookingTime);
    printf("PCDB_Test_Validate_Resut: diskQuotaId = 0x%08lx\n", pResult->diskQuotaId);
    printf("PCDB_Test_Validate_Resut: startTimeExt = %lu\n", pResult->startTimeExt);
    printf("PCDB_Test_Validate_Resut: offerId = 0x%08lx\n", pResult->offerId);
    printf("PCDB_Test_Validate_Resut: fecmId = 0x%04x\n", pResult->fecmId);
    printf("PCDB_Test_Validate_Resut: channelName = \"%s\"\n", pResult->channelName);

#endif
#endif        
    XDEBUG_EXIT_POINT;
    return status;
    
}

