/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  event search module                             *
*  File Name           :  Advsearch.h                                            *
*  Author              :  MohanT                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with advanced search                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
******************************************************************************/


#ifndef _ADVSEARCH_MAN_
#define _ADVSEARCH_MAN_

#define MAX_ADV_SEARCH_STRING_LEN  64 /*CDB_MAX_INPUT_STRING_LENGTH*/

#define SEARCH_TYPE_WORD  0x03
#define SEARCH_TYPE_WILDCARD  0x04
#define SEARCH_TYPE_START_WORD  0x05
#define NUM_HOURS_PER_DAY		24

#define ADVANCE_SEARCH_IN_PROGRESS	2


typedef void (*AdvSearchCallbackhandler)(USHORT , USHORT );

typedef struct _adv_search_result
{
	CDB_SEARCH_RESULT *adv_search_result_list;
}ADV_SEARCH_RESULT;

#ifdef FEATURE_ADVANCE_SEARCH

/*********************************************************************/
/* Function: ENGAPIAdvanceSearchRegisterListenerHandler					 */
/*																	 */
/* Description: API to register the handler for advance search status			  */
/*																	 */
/* Returns: void														 */
/* Parameters:_in_ AdvSearchCallBackhandler handler						*/
/*********************************************************************/

void ENGAPIAdvanceSearchRegisterListenerHandler(_in_ AdvSearchCallbackhandler handler);
/*********************************************************************/
/* Function: ENGAPIAdvanceSearchStartSearch								 */
/*																	 */
/* Description: API to start advance search	with required search params			  */
/*																	 */
/* Returns: 	OK if successful											*/
/*			ERROR if failure											*/
/* Parameters:_in_ CDB_SEARCH_PARAMS *advsearch_param				*/
/*********************************************************************/
STATUS ENGAPIAdvanceSearchStartSearch(_in_ CDB_SEARCH_PARAMS *adv_search_param);

/*********************************************************************/
/* Function: ENGAPIAdvanceSearchStopSearch								 */
/*																	 */
/* Description: API to stop the advance search								  */
/*																	 */
/* Returns: 	OK if successful											*/
/*			ERROR if failure											*/
/* Parameters:void													*/
/*********************************************************************/
STATUS ENGAPIAdvanceSearchStopSearch(void );

/****************************************************************************************/
/* Function: ENGAPIAdvanceSearchGetResultList													*/
/*																						*/
/* Description: API to get the results of advance search,to be called once the 						*/
/*			search is completed successfully.								 					*/
/*																	 					*/
/* Returns: 	OK if successful																*/
/*			ERROR if failure																*/
/* Parameters:	offset- the starting point in the big list of result that core has						*/
/* 				*no_of_elements- No of elements that is required from the list (usually of a page size) 	*/
 /* 				adv_search_res_list - pointer to search result list								*/
/*				searchdirection- Direction of search- currently not supported						*/
/*****************************************************************************************/
STATUS ENGAPIAdvanceSearchGetResultList(_in_ USHORT offset,_in_out_ USHORT *number_of_items, _in_ USHORT search_direction,_out_ ADV_SEARCH_RESULT *adv_search_result);

/****************************************************************************************/
/* Function: ADVANCE_SEARCH_Init													*/
/*																						*/
/* Description: During bootup, the Compact Database needs to be configured with the schematype, 		*/
/*			  max no. of results and no. of days for which SI information will be searched for.			*/
/*			  schema_fields- Not used here as not applicable for advance search schema  			*/
/* Returns: 	OK if successful																*/
/*			ERROR if failure																*/
/*****************************************************************************************/
STATUS ADVANCE_SEARCH_Init(void);
/****************************************************************************************/
/* Function: AdvanceSearchStatusHandler															*/
/*																						*/
/* Description: API registered with core for event EV_CDB_SEARCH_COMPLETE.						*/
/*			   This event will be thrown once search is completed.									*/
/* Returns: 	OK if successful																*/
/*			ERROR if failure																*/
/*Parameters: _in_ ULONG event																*/
/*			 _in_ void *payload															*/
/*****************************************************************************************/
STATUS AdvanceSearchStatusHandler(_in_ ULONG event,_in_ void *payload);

/****************************************************************************************/
/* Function: ENGAPIAdvanceSearchGetNumOfResults                                         */
/*                                                                                      */
/* Description: API to get max results of advance search per page                       */
/* Parameters : void                                                                    */
/* Returns:     Max number of results displayed per page                                */
/****************************************************************************************/
USHORT ENGAPIAdvanceSearchGetNumOfResults(void);

#endif

#endif /*FEATURE_ADVANCE_SEARCH*/
