#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "xdebug_ng.h"
#include "xporting.h"
#ifdef  PCDB_GSA_BOARD_STUB
#include "gsa.h"
#endif
#include "gsa.h"
#include "gsa_plugin.h"
#ifdef  PCDB_GSA_BOARD_STUB
#include "gsa_api.h"
#endif
#include "xtvtypes.h"
#include "system_common.h"
#ifdef GSA_STUB
#include "pcdb_GsaPlugin_test.h"
#endif
#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_utils.h"
#include "pcdb_client.h"
#include "apitype.h"
#include "content_util.h"


XDEBUG_DEFINE_FILE("gsa_stubs.c", PCDB)
#ifdef GSA_STUB
GSA_SEARCH_SOURCE pSources = GSA_SEARCH_SOURCE_DVR;
GSA_PLUGIN_HANDLE Gsa_TEST_Pcdb_Hndl = INVALID_SRCH_HNDL;
GSA_PLUGIN_CLASS *Gsa_TEST_PCDB_Plugin = NULL;


#if 0
typedef struct _gsa_internal_parameter_bag
{
    GSA_INT_AVAILABILITY             state;
    GSA_PARAMMGR_PARAMETER_BLOCK     *search_param;
    GSA_PARAMETER_BAG_PARAMETER      search_setting;
    GSA_PARAMETER_BAG_PARAMETER      autocomplete_setting;
    /* Reference count will tell how many are referring to this ParamBag, and will destroy
       this bag only when it reached 0 */
    uint32_t                         reference_count;
}GSA_INTERNAL_PARAMETER_BAG;

#endif

/*-------------------------|GSA_Stubs|-------------------------------------*/
void* GSA_API_GetResultElement(GSA_RESULT_TYPE result_type)
{
	if(result_type == GSA_RESULT_TYPE_SEARCH_RESULT_ELEM )	{
		return PCDB_Malloc(sizeof(GSA_RESULT_ELEM));	
	}
	else if(GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM == result_type) {
				return PCDB_Malloc(sizeof(GSA_AUTOCOMPLETE_RESULT_ELEMENT));	
	}
	else	{
		return NULL;
	}
}

void GSA_API_DestroyResultElement (void *result_elem ,
                                   GSA_RESULT_TYPE result_type)
{
    if(result_elem!=NULL)
    PCDB_Free(result_elem);	
}


GSA_PLUGIN_STATUS GSA_PLUGIN_SearchStatNotify(GSA_PLUGIN_SEARCH_HANDLE search_handle,
											GSA_PLUGIN_SEARCH_STATUS search_status,
											uint32_t num_results,GSA_PLUGIN_USER_CTX user_ctxt)
{
	XDEBUG_DEFINE_FUNC(GSA_PLUGIN_SearchStatNotify)
	
	XULONG loop = 0;
	XDEBUG_LOW_REPORT_3(0u,
        "GSA_STUBS: start notify num results = %d (search handle=0x0%x, status = %d)\n",
				num_results,search_handle, search_status);
 //   printf("GSA_STUBS: start notify num results = %d (search handle=0x0%x, status = %d)\n",
//				num_results,search_handle, search_status);
    pcdb_Gsa_Test[loop].Start_ClBk_Stat = search_status;
    while(user_ctxt != pcdb_Gsa_Test[loop].search_user_ctxt) {
        loop++;
    }
	switch(search_status)	{
 		case GSA_PLUGIN_SEARCH_STATUS_INITIATED:
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INITIATED notify from plugin\n");
			break;
		case GSA_PLUGIN_SEARCH_STATUS_PARTIAL:
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_PARTIAL notify from plugin\n");
			break;
		case GSA_PLUGIN_SEARCH_STATUS_COMPLETED:
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_COMPLETED notify from plugin\n");
			pcdb_Gsa_Test[loop].bsearchStopped= XTRUE;	
			break;
		case GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED:
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED notify from plugin\n");
			break;
		case GSA_PLUGIN_SEARCH_STATUS_FAILED:
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_FAILED notify from plugin\n");
			pcdb_Gsa_Test[loop].bsearchStopped= XTRUE;
            pcdb_Gsa_Test[loop].bIsTestSuccess = XFALSE;
            pcdb_Gsa_Test[loop].bsearchComplete = XTRUE;
            printf("SearchTestcase (%d) failed\n", loop+1);
			break;
		case GSA_PLUGIN_SEARCH_STATUS_CLOSED:
			pcdb_Gsa_Test[loop].bsearchStopped= XTRUE;	
			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_CLOSED notify from plugin\n");
			break;
		default: 
 			XDEBUG_LOW_REPORT_0(0u,
                "GSA_STUBS: GSA_PLUGIN_SEARCH_STATUS_UNDEF notify from plugin\n");
			break;
	}	
	return GSA_API_STATUS_OK;
}

GSA_PLUGIN_STATUS GSA_PLUGIN_StopSearchNotify(GSA_PLUGIN_SEARCH_HANDLE search_handle, 
                                                  GSA_PLUGIN_SEARCH_STATUS search_status,
                                                  GSA_PLUGIN_USER_CTX user_ctx)
{
	XDEBUG_DEFINE_FUNC(GSA_PLUGIN_StopSearchNotify)

	XULONG loop = 0;
	XDEBUG_LOW_REPORT_0(0u,"GSA_STUBS:calling stop notify\n");

    while(user_ctx != pcdb_Gsa_Test[loop].search_user_ctxt) {
        loop++;
    }
    printf("SearchTestcase (%d) stop call back Recieved\n", loop+1);
    pcdb_Gsa_Test[loop].bsearchStopped= XTRUE;	
	return GSA_API_STATUS_OK;
}
GSA_PLUGIN_STATUS GSA_PLUGIN_AutoComp_Notify_Results (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                                      GSA_PLUGIN_SEARCH_STATUS autocomplete_status,
                                                      GSA_RESULT_SYSTEM_DLIST result_list,
                                                      uint32_t num_ac_result_elements,
                                                      GSA_SYSTEM_STRING next_char_set,
													  uint32_t max_available_results,
                                                      GSA_PLUGIN_USER_CTX user_ctx)
{
	XDEBUG_DEFINE_FUNC(GSA_PLUGIN_AutoComp_Notify_Results)
	GSA_PLUGIN_STATUS				gsaRetStat = GSA_API_STATUS_OK;
	SYSTEMUTIL_DLIST_ListNode_t 	Node;
	GSA_SEARCH_LANGUAGE 			language;
	GSA_SEARCH_CHAR_ENCODING		encoding;
	GSA_AUTOCOMPLETE_RESULT_ELEMENT *pResult;
	XUCHAR 							*buffer;
	XULONG                          loop = 0;

    while((loop < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES) && 
            (user_ctx != pcdb_Gsa_Test[loop].search_user_ctxt)) {
        loop++;
    }
    if(loop < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES)                  {
        if(GSA_PLUGIN_SEARCH_STATUS_COMPLETED == autocomplete_status)   {
            pcdb_Gsa_Test[loop].bsearchStopped = XTRUE;
            pcdb_Gsa_Test[loop].bIsTestSuccess = XTRUE;
        }
        if(GSA_PLUGIN_SEARCH_STATUS_FAILED == autocomplete_status)   {
            pcdb_Gsa_Test[loop].bsearchStopped = XTRUE;
            pcdb_Gsa_Test[loop].bIsTestSuccess = XFALSE;
        }
    }
	Node = PCDB_ResultList_FirstNode(result_list);
	if(NULL != Node)	{
		do{
			pResult = (GSA_AUTOCOMPLETE_RESULT_ELEMENT*)PCDB_ResultList_NodeGet(Node);
			if(GSA_STRING_TYPE_SYSTEM_STRING == pResult->result_name.string_type)	{
				PCDB_Utils_GetSystemString(pResult->result_name.string.system_string, 
									(PCDB_STRING_ENCODING*)&encoding, (PCDB_STRING_LANGUAGE*)&language, 256, &buffer);
			}
            pcdb_Gsa_Test[loop].bIsTestSuccess = XTRUE;
            XDEBUG_LOW_REPORT_3(0u,"%s (%d) (ATTRIBS: 0x%x)\n", 
                        buffer,pResult->nb_results, pResult->result_attributes);
            printf("%s (%d) (ATTRIBS: 0x%x)\n", 
			            buffer,pResult->nb_results, pResult->result_attributes);
			if(buffer!=NULL){
			PCDB_Free(buffer);
            buffer = NULL;
			}
			else {
			    XDEBUG_LOW_REPORT_0(0u,"string NULL");
                printf("string NULL");
			}
			
			PCDB_Utils_DestroySystemString(&pResult->result_name.string.system_string);
            GSA_API_DestroyResultElement((void*)pResult, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
			if(Node == PCDB_ResultList_LastNode(result_list))	{
				break;
			}
			else	{
				Node = PCDB_ResultList_NextNode(result_list, Node);
			}
		}while (1);
	}
    if((GSA_PLUGIN_SEARCH_STATUS_COMPLETED == autocomplete_status) && (NULL != result_list))
    {
        if(X_OK == PCDB_ResultList_Destroy(&result_list))	{
		    XDEBUG_LOW_REPORT_0(0u,"list free success\n");
	    }
        pcdb_Gsa_Test[loop].bsearchComplete= XTRUE;	
    }
	return gsaRetStat;
}

GSA_PLUGIN_STATUS GSA_PrintnFreeSearchResults(GSA_RESULT_SYSTEM_DLIST result_list,
                                              GSA_SYSTEM_STRING *collapse_id)
{
	XDEBUG_DEFINE_FUNC(GSA_PrintnFreeSearchResults)
	SYSTEMUTIL_DLIST_ListNode_t 		Node;
	GSA_SEARCH_LANGUAGE 				language;
	GSA_SEARCH_CHAR_ENCODING			encoding;
	GSA_RESULT_ELEM						*pResult;
	XUCHAR 								*buffer = NULL;

    *collapse_id   = NULL;

	Node = PCDB_ResultList_FirstNode((PCDB_RESULT_SYSTEM_DLIST)result_list);
	if(NULL != Node)	{
		do{
			pResult = (GSA_RESULT_ELEM*)PCDB_ResultList_NodeGet(Node);
			if(GSA_STRING_TYPE_SYSTEM_STRING == pResult->elem.dvr_info.result_name.string_type)	{
				PCDB_Utils_GetSystemString(pResult->elem.dvr_info.result_name.string.system_string, 
                                (PCDB_STRING_ENCODING*)&encoding, (PCDB_STRING_LANGUAGE *)&language, 256, &buffer);
                PCDB_Utils_DestroySystemString(&pResult->elem.dvr_info.result_name.string.system_string); 
			}
			else if(GSA_STRING_TYPE_PLAIN_STRING  == pResult->elem.dvr_info.result_name.string_type)	{
                buffer = (XUCHAR*) PCDB_Malloc(pResult->elem.dvr_info.result_name.string.plain_string.string_len);
				memcpy(buffer, 
                       pResult->elem.dvr_info.result_name.string.plain_string.pString, 
                       pResult->elem.dvr_info.result_name.string.plain_string.string_len);
			}
            XDEBUG_LOW_REPORT_3(0u,"PROG ID: %d ; Event Name : %s Rel Score : %d \n", 
                    pResult->elem.dvr_info.locator.locator.int_id, buffer, pResult->relevancy_score);
			printf("PROG ID: %d ; Event Name : %s Rel Score : %d\n", 
                    pResult->elem.dvr_info.locator.locator.int_id, buffer, pResult->relevancy_score);
		if(buffer!=NULL){
            PCDB_Free(buffer);
            buffer = NULL;
		}
            if(NULL == *collapse_id)    {
                /*only one collapse id is required to test expand*/
                *collapse_id = pResult->collapsed_info.collapse_id;
            }
            else    {
                PCDB_Utils_DestroySystemString(&pResult->collapsed_info.collapse_id); 
            }
			/* TODO:
			if(XNULL!=pResult->elem.dvr_info.extended_info)	{
			PCDB_Free(pResult->elem.dvr_info.extended_info);
			}
            */
            GSA_API_DestroyResultElement((void*)pResult, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
			if(Node == PCDB_ResultList_LastNode((PCDB_RESULT_SYSTEM_DLIST)result_list))	{
				break;
			}
			else	{
				Node = PCDB_ResultList_NextNode((PCDB_RESULT_SYSTEM_DLIST)result_list, Node);
			}
		}while (1);
        if(X_OK == PCDB_ResultList_Destroy(&result_list))   {
            XDEBUG_LOW_REPORT_0(0u," list free success\n");
        }
	}
    if(NULL != buffer)
    {
        PCDB_Free(buffer);
    }
	return GSA_API_STATUS_OK;
}


GSA_PLUGIN_STATUS GSA_PLUGIN_AutoComp_Stop_Notify (GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
     						GSA_PLUGIN_SEARCH_STATUS autocomplete_status, GSA_PLUGIN_USER_CTX user_ctx)
{
	XDEBUG_DEFINE_FUNC(GSA_PLUGIN_AutoComp_Stop_Notify)

   	XULONG                          loop = 0;

	XDEBUG_LOW_REPORT_0(0u, "calling Autocomp stop Notify\n");

    while((loop < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES) && 
            (user_ctx != pcdb_Gsa_Test[loop].search_user_ctxt)) {
        loop++;
    }
    if(loop < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES)     {
        pcdb_Gsa_Test[loop].bsearchStopped = XTRUE;
    }
    
	return GSA_API_STATUS_OK;
}


GSA_API_STATUS GSA_PLUGINMGR_API_Register (GSA_PLUGIN_CLASS *pPlugin_reg_class,
                                           GSA_PLUGIN_HANDLE *pPlugin_handle)
{
	XDEBUG_DEFINE_FUNC(GSA_PLUGINMGR_API_Register)
    static XBOOL is_param_bags_init = XFALSE;
	SYSTEM_STATUS		SystemStrinStat = SYSTEMSTRING_STATUS_FAILED;		
	
	XDEBUG_LOW_REPORT_0(0u, "Register plugin entered\n");
	Gsa_TEST_PCDB_Plugin = pPlugin_reg_class;
	Gsa_TEST_Pcdb_Hndl = *pPlugin_handle;
	SystemStrinStat = SYSTEMSTRING_Init();
	if(SystemStrinStat != SYSTEMSTRING_STATUS_OK)	
	{
		XDEBUG_LOW_REPORT_0(0u, "failed init\n");
	}
    if(XFALSE == is_param_bags_init){
        PCDB_TestCase_init();
        is_param_bags_init = XTRUE;
    }
	return GSA_API_STATUS_OK;
}

GSA_API_STATUS GSA_PLUGINMGR_API_Deregister(GSA_PLUGIN_HANDLE plugin_handle)
{
	Gsa_TEST_PCDB_Plugin = NULL;
	Gsa_TEST_Pcdb_Hndl = 0xFFFFFFFF;
	return GSA_API_STATUS_OK;
}
GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet (GSA_PARAMETER_BAG param_bag_handle,
                                                            GSA_SEARCH_SOURCE_MASK source_mask,
                                                            GSA_PARAM_TYPE_AND_SOURCE *pType_sources,
                                                            uint32_t *pNum_types)
{

	XDEBUG_DEFINE_FUNC(GSA_PARAMMGR_API_GetCriteriaTypesSourcesSet)
	GSA_API_STATUS Gsa_Stub_Ret = GSA_API_STATUS_NOT_OK;
	XULONG itr = 1 + *pNum_types;
	GSA_PARAM_TYPE_AND_SOURCE *pTemp_Type_sources = pType_sources;
	XUSHORT SessionIndex = 0;
	XDEBUG_LOW_REPORT_0(0u, "GetCriteriaTypesSourcesSet entered\n");
	
	while((pcdb_Gsa_Test[SessionIndex].search_param_handle != param_bag_handle) && 
                                            (SessionIndex < PCDB_GSA_MAX_TEST_CASES)) {
		SessionIndex++;
	}

	if(pcdb_Gsa_Test[SessionIndex].search_param_handle == param_bag_handle)
	{
		XDEBUG_LOW_REPORT_1(0u, 
            "search_param_handle ok and  NUM_CRIETERIA ok, num criteria : %d\n",itr);   
		while(itr--){
			if((GSA_PARAM_TYPE_SEARCH_CONFIGURATION == 
                pcdb_Gsa_Test[SessionIndex].pBagList[itr]->type) ||
                (GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == 
                pcdb_Gsa_Test[SessionIndex].pBagList[itr]->type)) {
				continue;
			}
			pTemp_Type_sources->source_mask = GSA_SEARCH_SOURCE_DVR;
			pTemp_Type_sources->type = pcdb_Gsa_Test[SessionIndex].pBagList[itr]->type;
			pTemp_Type_sources ++;
			Gsa_Stub_Ret  = GSA_API_STATUS_OK;
			XDEBUG_LOW_REPORT_1(0u, "num criteria : %d \n",itr);	
		}
	}
	return Gsa_Stub_Ret;
}
GSA_API_STATUS GSA_PARAMMGR_API_GetCriteriaCount (GSA_PARAMETER_BAG param_bag_handle,
                                                  GSA_SEARCH_SOURCE_MASK sources,
                                                  uint32_t *pNum_of_criteria)
{
	XDEBUG_DEFINE_FUNC(GSA_PARAMMGR_API_GetCriteriaCount)
	
	XUSHORT SessionIndex = 0;
	XDEBUG_LOW_REPORT_0(0u, "GetCriteriaCount entered\n");
	/*find the sessiion index from the handle*/
	while((pcdb_Gsa_Test[SessionIndex].search_param_handle != param_bag_handle) && 
                                       (SessionIndex < PCDB_GSA_MAX_TEST_CASES))   {
		SessionIndex++;
	}
	/*if it is a valid inedx return the num of cri from the test array of counts*/
	if((pcdb_Gsa_Test[SessionIndex].search_param_handle == param_bag_handle) &&
                                       (SessionIndex < PCDB_GSA_MAX_TEST_CASES))   {
		*pNum_of_criteria = pcdb_Gsa_Test[SessionIndex].gParamCounts - 1;
	}

	XDEBUG_LOW_REPORT_0(0u, "after get criteria\n");
	return GSA_API_STATUS_OK;
}

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagGetParameter (GSA_PARAMETER_BAG param_bag_handle,
                                                          GSA_PARAMETER_BAG_PARAMETER *param,
                                                          uint32_t num_of_params)
{
	XDEBUG_DEFINE_FUNC(GSA_PARAMMGR_API_ParameterBagGetParameter)
	XUSHORT								itr = 0;
	XUSHORT								SessionIndex = 0;
	XBOOL								bParamTypeMatch = XTRUE;
	GSA_PARAMETER_BAG_PARAMETER*		pParam = param;
	GSA_PARAMETER_BAG_PARAMETER*		gParam = NULL;
	XULONG								ulParamNum;
	GSA_AUTOCOMPLETE_CONFIGURATIONS*	pAuoCompConf = NULL;;

	XDEBUG_LOW_REPORT_0(0u, "GSA_Stub: ParameterBagGetParameter entered\n");
    
	while((pcdb_Gsa_Test[SessionIndex].search_param_handle != param_bag_handle) &&
                                          (SessionIndex < PCDB_GSA_MAX_TEST_CASES))    {
		SessionIndex++;
	}
	if((pcdb_Gsa_Test[SessionIndex].search_param_handle == param_bag_handle) && 
                                          (SessionIndex < PCDB_GSA_MAX_TEST_CASES))    {
	/*search param bags*/
		for(itr = 0; itr < num_of_params; itr++)	{
			gParam = pcdb_Gsa_Test[SessionIndex].pBagList[itr];
			if(pParam->type == gParam->type) {
				bParamTypeMatch = XTRUE;
			}
			else {
				ulParamNum = pcdb_Gsa_Test[SessionIndex].gParamCounts - 1; 
				gParam = pcdb_Gsa_Test[SessionIndex].pBagList[ulParamNum];
				while((0 != ulParamNum) && (gParam->type != pParam->type))	{
                    gParam = pcdb_Gsa_Test[SessionIndex].pBagList[ulParamNum];
					ulParamNum--;
				}
				if(gParam->type == pParam->type)	{
					bParamTypeMatch = XTRUE;
				}
				else	{
					bParamTypeMatch = XFALSE;
				}
			}
			if(XTRUE == bParamTypeMatch)	{
				if(GSA_PARAM_TYPE_SEARCH_CONFIGURATION == pParam->type)	{
					pParam->reserved_sourcemask = gParam->reserved_sourcemask;
					pParam->operator = gParam->operator;   
					pParam->validity = gParam->validity;
					memcpy(pParam->data.aggr_data.pData, gParam->data.aggr_data.pData,
														sizeof(GSA_SEARCH_CONFIGURATIONS));
				}
                else if(GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION == pParam->type) {
                    pParam->reserved_sourcemask = gParam->reserved_sourcemask;
                    pParam->operator = gParam->operator;   
                    pParam->validity = gParam->validity;
                    memcpy(pParam->data.aggr_data.pData, gParam->data.aggr_data.pData,
                                                        sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));
                }
				else	{
					memcpy(pParam,gParam, sizeof(GSA_PARAMETER_BAG_PARAMETER));
				}
			}
			//GSA_INT_PARAMMGR_CopyParam(pParam,(&(param_BagTest_array[SessionIndex][itr])));	
			XDEBUG_LOW_REPORT_3(0u, 
			"pParam address = %d, param address = %d and param_BagTest_array address = %d\n", 
			pParam, param, (&(pcdb_Gsa_Test[SessionIndex].pBagList[itr])));
			pParam ++;	
		}
	}
	XDEBUG_LOW_REPORT_0(0u, "ParameterBagGetParameter Completed\n");
	return GSA_API_STATUS_OK;
}
#endif /*GSA_STUB*/

GSA_API_STATUS GSA_PLUGINMGR_API_GetParameterBagHandle (GSA_PLUGIN_HANDLE plugin_handle,
                                                        GSA_PLUGIN_HANDLE plugin_session_handle,
                                                        GSA_OPERATION_TYPE operation_type,
                                                        GSA_PARAMETER_BAG *param_bag)
{
    GSA_BASIC_STATUS status = GSA_API_STATUS_OK;
	XUSHORT		 	 itr = PCDB_GSA_MIN_AUTOCOMP_TEST_CASES;

	while((pcdb_Gsa_Test[itr].pSearch_handle != plugin_session_handle) && 
                        (itr < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES)) {
		itr++;
	}
    if((itr < PCDB_GSA_MAX_AUTOCOMP_TEST_CASES) && 
            (GSA_OPERATION_TYPE_AUTOCOMPLETE == operation_type))    {
        *param_bag = pcdb_Gsa_Test[itr].search_param_handle;
    }
    else {
        status = GSA_API_STATUS_INVALID_PARAM;
    }
    return status;
}


STATUS CU_CreateContentIdentifier(CU_CONTENT_SOURCE source,CU_CONTENT_TYPE type,void *content_data,
                                  UBYTE *content_identifier,ULONG buffer_length)
{
    STATUS status = X_OK;
    
    sprintf((char *)content_identifier,"pvr://%s",
                                      (char *)content_data);
    
    return status;
}

STATUS CU_GetContentType(_in_ unsigned char *content_identifier,_out_ CU_CONTENT_TYPE *type)
{
        STATUS status = X_OK;
    
    
    return status;
}

STATUS CU_GetContentSource(_in_ unsigned char *content_identifier,_out_ CU_CONTENT_SOURCE *source)
{
    STATUS status = X_OK;
    
    
    return status;
}
STATUS CU_GetContentReference(_in_ unsigned char *content_identifier,
                              _in_ CU_GET_CONTENT_REF_TYPE content_data_type,
                              _out_ void *content_data,_in_ unsigned long buffer_length)
{
    STATUS status = X_OK;
    
   
    return status;
}
GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreate( GSA_PARAMETER_BAG *param_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    //GSA_INTERNAL_PARAMETER_BAG  *p_internal_parambag = NULL;

    //p_internal_parambag = PCDB_Malloc(sizeof(GSA_INTERNAL_PARAMETER_BAG));

    //param_bag = p_internal_parambag;

    return  status;
}

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagCreateEx( GSA_PARAMETER_BAG *param_bag, GSA_PARAMBAG_TYPE paramBagType)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;
    //GSA_INTERNAL_PARAMETER_BAG  *p_internal_parambag = NULL;

    //p_internal_parambag = PCDB_Malloc(sizeof(GSA_INTERNAL_PARAMETER_BAG));

    //param_bag = p_internal_parambag;

    return  status;
}

GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagDestroy( GSA_PARAMETER_BAG param_bag)
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    //PCDB_Free(param_bag);

    return  status;
}


GSA_API_STATUS GSA_PARAMMGR_API_ParameterBagSetParameter(  GSA_PARAMETER_BAG param_bag,
                                                           GSA_PARAMETER_BAG_PARAMETER *pParam,
                                                           uint32_t num_of_params )
{
    GSA_BASIC_STATUS status = GSA_STATUS_OK;

    

    return status;
}


