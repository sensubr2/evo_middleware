/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name              : GSA Navigator Plugin
*  Task/Module Name          : Internal prototypes
*  File Name                 :
*  Author                    : Megha Gupta
*  Originated                :
*
*  Description               :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _NAV_PLUGIN_INT_H_
#define _NAV_PLUGIN_INT_H_

#define NAV_PGN_DUMMY_LAST_VALUE   (0xFFFFFFFF)

#define SECONDS_PER_DAY         (60 * 60 * 24)
#define MJD_01JAN1970           (40587)  /* Modified Julian Date representation */

#define NAV_MAX_SERVER_UDN_LEN             256
#define NAV_MAX_SEARCH_CAPABILITY_LEN      256
#define NAV_MAX_SORT_CAPABILITY_LEN        256

#ifndef NAV_MAX_SRH_CRITERIA
#define NAV_MAX_SRH_CRITERIA               60
#endif

#define NAV_MAX_SRH_ASSETTYPES             20
#define NAV_MAX_SORT_CRITERIA              10

#define NAV_SEARCH_QUERY_START_INDX        0
#define NAV_MAX_SEARCH_QUERY_RESULTS       10
#define NAV_MAX_SRH_FILTERS                50
#define NAV_MAX_STRING_DVB_TRIPLET         16

typedef void(*Nav_Plugin_INT_HandleProperty)(NAVT_REQUESTED_DATA_TYPES* , GSA_RESULT_ELEM*, NAV_SRH_PGN_SEARCH_SESSION*);

typedef enum NAV_PLUGIN_RESULT_STATE_
{
    NAV_PLUGIN_RESULTS_STATE_UNDEF,
    NAV_PLUGIN_RESULTS_SUFFICIENT_PARTIAL,    
    NAV_PLUGIN_RESULTS_SUFFICIENT_FULL,
    NAV_PLUGIN_RESULTS_DLIST_INDEX_MISMATCH,
    NAV_PLUGIN_RESULTS_NOT_SUFFICIENT,
    NAV_PLUGIN_RESULTS_MAX_STATE
}NAV_PLUGIN_RESULT_STATE;



typedef struct NAV_PLUGIN_INT_SRH_CRIT_
{
    NAV_PARAM_SEARCH_CRITERIA  search_by;             /* Audio/video .. tile/date..*/ 
    NAV_OPERATOR               operator;              /* < , > , <= , >= , == ,contains */ 
    NAV_VAL_TYPE               val_type;
    union 
    {
        uint32_t   ivalue;
        char*      chvalue;                /* value */ 
    }value;
    NAV_LOGICAL_OPERATOR       logical_operator;      /* AND , OR, NONE  will be used by between multiple entry */
}NAV_PLUGIN_INT_SRH_CRIT;

typedef struct NAV_PLUGIN_INT_REQD_ASSET_TYPE_
{
    NAV_OBJECT_TYPE            reqd_asset_type;         /* Audio/video .. tile/date..*/      
    NAV_LOGICAL_OPERATOR       logical_operator;      /* AND , OR, NONE  to be used between multiple entry */ 
}NAV_PLUGIN_INT_REQD_ASSET_TYPE;

typedef struct nav_pgn_int_mapping_tmpstruct_
{
    NAV_UINT32    gsa_param;
    NAV_UINT32    mapped_nav_param;

}nav_pgn_int_mapping_tmpstruct;

typedef struct nav_pgn_int_srh_criteria_tempstruct_
{
    NAV_UINT32  gsa_param_type;
    NAV_UINT32     mapped_nav_param_type;
    NAV_VAL_TYPE      param_format;
    NAV_OPERATOR     nav_op;
}nav_pgn_int_srh_criteria_tempstruct;

typedef struct nav_pgn_int_srh_criteria_outtempstruct_
{ 
    NAV_PARAM_SEARCH_CRITERIA    mapped_nav_param_type; 
    NAV_OPERATOR     nav_op;
    NAV_LOGICAL_OPERATOR nav_log_op;
    uint8_t          bracket_close; /*Value to be given : either 0 or 1*/
    NAV_UBYTE       grp_start;
    NAV_UBYTE       grp_end;
    void*            pValue;                              /*OUT*/
}nav_pgn_int_srh_criteria_outtempstruct;


typedef struct nav_pgn_int_sortcriteria_outtempstruct_
{ 
    NAV_PARAM_SORT_TYPE    mapped_nav_sort_type;  /*OUT*/
    NAV_PARAM_SORT_ORDER   mapped_nav_sort_order;          /*OUT*/
}nav_pgn_int_sortcriteria_outtempstruct;


typedef struct nav_pgn_int_result_prop_temp_struct_
{ 
    NAVT_REQ_PROPERTY_TYPE           property;
    NAVT_REQ_PROPERTY_DATA_TYPE      resp_data_type;
    Nav_Plugin_INT_HandleProperty    processing_func;
}nav_pgn_int_result_prop_temp_struct;

typedef enum _navigator_plugin_list_index
{/*ULive01505195*/
    NAV_PGN_LIST_MIN,
    NAV_PGN_LIST_INDEX_1,
    NAV_PGN_LIST_INDEX_2,
    NAV_PGN_LIST_INDEX_3,
    NAV_PGN_LIST_MAX
} NAV_PGN_LIST_INDEX;


void NAV_Plugin_INT_DestroySearchSessionParams(
                                                NAV_IN  NAV_SRH_PGN_SEARCH_SESSION *psearch_session);
BOOLEAN NAV_Plugin_INT_ValidateSortCriteria(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag);
BOOLEAN NAV_Plugin_INT_ValidateSearchCriteria(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag);

void NAV_Plugin_INT_ResetDListInfo(NAV_SRH_PGN_SEARCH_SESSION*);
void NAV_Plugin_INT_ResetNAVListInfo(
                                        NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                        NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn);

NAV_PGN_INT_STATUS NAV_Plugin_INT_PutResultsFromList_ToDList(
                                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN NAV_UINT32 list_index,
                                                NAV_IN NAV_ULONG num_elems);


NAV_PGN_INT_STATUS NAV_Plugin_INT_FormQueryUserContext(
                                            NAV_IN     NAV_SRH_PGN_QUERY_TYPE query_type,
                                            NAV_IN_OUT NAV_USER_COOKIE* user_cookie);

void NAV_Plugin_INT_SetNAVListParams(
                                NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                NAV_IN NAV_UINT32 expected_start_indx,
                                NAV_IN NAV_ULONG num_results,
                                NAV_IN NAV_SEARCH_RESPONSE* pResp);




BOOLEAN NAV_Plugin_INT_IsPartialResultsReceived(
                            NAV_IN NAV_SEARCH_RESPONSE*        psearch_response, 
                            NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn);


NAV_SRH_PGN_QUERY_TYPE NAV_Plugin_INT_GetQueryTypeFromUserContext(
                                                    NAV_IN NAV_USER_COOKIE user_ctx);

NAV_PGN_INT_STATUS NAV_Plugin_INT_FormAndSendNAVSearchRequest(
                                    NAV_SRH_PGN_QUERY_TYPE query_type,
                                    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session,
                                    NAV_UINT32 req_start_indx,
                                    NAV_UINT32 req_num_elems);

void NAV_Plugin_INT_HandleRetrievalFailure(
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn);

NAV_UINT32 NAV_Plugin_INT_GetSearchQueryRequiredNumofResults(
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSession);

void NAV_Plugin_INT_HandleSearchFailure(
                            NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn);

NAV_PGN_INT_STATUS NAV_Plugin_INT_InitSearchSsnFieldsFromGSAParambag(
                                        NAV_IN    GSA_PARAMETER_BAG criteria_bag,
                                                        NAV_SRH_PGN_SEARCH_SESSION  *psearch_session );

NAV_PGN_INT_STATUS NAV_Plugin_INT_SetSearchParamsInNAVParamBag(
                                                    NAV_IN    GSA_SEARCH_SOURCE search_source,
                                                    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session,
                                                    PARAMBAG_PARAMETER_BAG      nav_parambag );

BOOLEAN NAV_Plugin_INT_ValidateSearchSource(
                                    NAV_IN  GSA_SEARCH_SOURCE search_source);

BOOLEAN NAV_Plugin_INT_ValidateServerURIList(
                                    NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                    NAV_IN  GSA_PARAMETER_BAG     criteria_bag);

BOOLEAN NAV_Plugin_INT_ValidateSearchAssetTypes(
                                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance,
                                        NAV_IN  GSA_PARAMETER_BAG criteria_bag);

NAV_PGN_INT_STATUS NAV_Plugin_INT_Handle_RetrieveResultsCall(
                                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn,
                                                NAV_IN NAV_UINT32 retrieval_index,
                                                NAV_IN NAV_ULONG num_elems);

void NAV_Plugin_INT_FreeNAVSearchCriteria(
                            NAV_SEARCH_SEARCH_CRITERIA* pNav_srh_criteria);

void NAV_Plugin_INT_FreeNAVSearchFilters(
                NAV_SEARCH_REQD_FILTERS * pNav_srh_filters);


void NAV_Plugin_INT_FreeNAVSortCriteria(
                            NAV_SEARCH_SORT_CRITERIA* pNav_sort_criteria);

void NAV_Plugin_INT_FreeNAVSearchAssetTypes(
                        NAV_SEARCH_REQD_ASSET_TYPE* pNav_srh_assettypes);

void NAV_Plugin_INT_ResetNAVListMemInfo(
                                    NAV_IN NAV_SRH_PGN_SSN_LIST_TYPE list_type,
                                    NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pSearch_ssn);

/*CQ01477913*/
BOOLEAN NAV_Plugin_INT_ValidateContentIdentifierUDN(NAV_SRH_PGN_INSTANCE * pgn_instance, GSA_PARAMETER_BAG criteria_bag);





#endif
