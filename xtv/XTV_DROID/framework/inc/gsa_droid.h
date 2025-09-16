#ifndef GSA_DROID_H
#define GSA_DROID_H
#ifdef XTVSER_FEATURE_PCDB
#include "xdebug_ng.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_plugin.h"
#include "xtvtypes.h"
#include "pcdbif_ext.h"
#include "pcdb.h"
#include "pcdbif.h"

/* macros*/
#define GSA_EQ 						GSA_PARAMETER_OPERATOR_EQUALS_TO;
#define GSA_GRTTH 					GSA_PARAMETER_OPERATOR_GREATER_THAN;
#define GSA_GRTEQ					GSA_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
#define GSA_LESSTH					GSA_PARAMETER_OPERATOR_LESS_THAN;
#define GSA_LESSTHEQ 				GSA_PARAMETER_OPERATOR_LESS_THAN_OR_EQUALS_TO;

/******************************************************************************
*
*  Function Name : Droid_GSA_PLUGINMGR_API_Register
*
******************************************************************************/
/*!
  \brief :This API registers XTV DROID as client of PCDB.This API is called from PCDB_Plugin_Register
  \param[in] GSA_PLUGIN_CLASS  -gsa plugin class
  \param[in] GSA_PLUGIN_HANDLE-Handle of the gsa plugin
  \return #GSA_API_STATUS_OK on successful execution.
*/
GSA_API_STATUS Droid_GSA_PLUGINMGR_API_Register(GSA_PLUGIN_CLASS*    pPlugin_reg_class,GSA_PLUGIN_HANDLE*   pPlugin_handle);

/******************************************************************************
*
*  Function Name :  Droid_CreateParamBag
*
******************************************************************************/
/*!
  \brief :This API creates and sets GSA parambag
 
  \return #GSA_API_STATUS_OK on successful execution.
*/

GSA_API_STATUS Droid_GSA_CreateParamBag(XUSHORT sessionindex,int testcaseid,int searchcase,XUCHAR *string);

/******************************************************************************
*
*  Function Name :  Droid_GSA_ValidateCriteria
*
******************************************************************************/
/*!
  \brief :This API validates the criteria 
  \param[in]:sessionIndex-session number
  		     validType: GSA_VALIDATION_TYPE_SEARCH OR  GSA_VALIDATION_TYPE_AUTOCOMPLETE
  \return #GSA_API_STATUS_OK on successful execution.
*/


GSA_PLUGIN_STATUS Droid_GSA_ValidateCrieteria(XUSHORT  SessionIndex,GSA_VALIDATION_TYPE validType);
/******************************************************************************
*
*  Function Name :  Droid_GSA_StartSearch
*
******************************************************************************/
/*!
  \brief :This API starts the search 
  \param[in]:sessionIndex-session number
  \return #GSA_API_STATUS_OK on successful execution.
*/
GSA_PLUGIN_STATUS Droid_GSA_StartSearch(XUSHORT sessionindex);
/******************************************************************************
*
*  Function Name :  Droid_GSA_StopSearch
*
******************************************************************************/
/*!
  \brief :This API stops the search 
  \param[in]:sessionIndex-session number
  \return #GSA_API_STATUS_OK on successful execution.
*/
GSA_PLUGIN_STATUS Droid_GSA_StopSearch(XUSHORT  SessionIndex);
/******************************************************************************
*
*  Function Name :  Droid_GSA_CloseSearch
*
******************************************************************************/
/*!
  \brief :This API Closes the search and releases the session 
  \param[in]:sessionIndex-session number
  \return #GSA_API_STATUS_OK on successful execution.
*/
GSA_PLUGIN_STATUS Droid_GSA_CloseSearch(XUSHORT  SessionIndex);

/******************************************************************************
*
*  Function Name :  Droid_GSA_RetrieveSearchResults
*
******************************************************************************/
/*!
  \brief :This API retrieves the serach result
  \param[in]:sessionIndex	-session number
  		    retrieval_index 	-start index of the retrieval
  		    pNum_elems 	-Number of elments to retrieve
  param[out]:GSA_RESULT_ELEMENT
  \return #GSA_API_STATUS_OK on successful execution.
*/

GSA_PLUGIN_STATUS Droid_GSA_RetrieveSearchResults(XUSHORT  SessionIndex,uint32_t retrieval_index,uint32_t* pNum_elems,GSA_RESULT_ELEM *gsaresultelem);
/******************************************************************************
*
*  Function Name : Droid_GSA_PrintSearchResultElement
*
******************************************************************************/
/*!
  \brief :This API prints the GSA result element  
  \param[in]:sessionIndex-session number
  \return #XSTATUS_OK on successful execution.
*/
XSTATUS Droid_GSA_PrintSearchResultElement (GSA_RESULT_ELEM *pGsaSearchResult);


typedef struct GSA_STRINGSEARCH_STRUCT_{
		XUCHAR						* str;
		uint32_t					numsort;
		GSA_SORT_FIELD 				sortfield [2];//PCDB_MAX_SORT_CRITERIA :3
		GSA_SORT_ORDER 				sortorder[2];
		bool 						is_collapse_disabled;
		GSA_SEARCH_STRING_FIELDS 	string_fields;
}GSA_STRINGSEARCH_STRUCT;

typedef struct GSA_PARAMSEARCH_STRUCT_{

int 				   num_params;
XUCHAR				   * str;
GSA_PARAM_TYPE 		   gsa_paramtype[2];
GSA_PARAMETER_OPERATOR gsa_op[2];
int 				   data_val[2];		
}GSA_PARAMSEARCH_STRUCT;


#endif
#endif
