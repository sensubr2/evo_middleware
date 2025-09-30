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
*  Project Name       	: GSA
*  Task/Module Name     : DVR Plug-in
*  File Name           	: dvr_plugin_prv.h
*  Author              	: Sairam G
*  Originated          	:
*
*  Description 		    : Private header file to dvr_plugin
*
*
******************************************************************************/
#ifndef _DVR_PLUGIN_PRV_H_
#define _DVR_PLUGIN_PRV_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* CMCF includes */
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemconfig.h"
#include "diag_log.h"
#include "systemutil_dlist.h"

/* project include files */
/*lint -save -e* */
#include "xdebug_ng.h"
#include "xtvtypes.h"
/*lint -restore */
#include "gsa.h"
#include "gsa_plugin.h"
#include "gsa_api.h"
/*lint -save -e* */
#include "xporting.h"
/*lint -restore */
#include "dbengine_api.h"
/*lint -save -e* */
#include "xtv1_037.h"
#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "pcdbif_rmd.h"
/*lint -restore */

#include "type.h"
#include "apitype.h"
/*lint -e760 */
#include "content_util.h"
/*lint +e760 */
#include "dvr_plugin_util.h"

#define INNER_PARANTHESIS_PBAGCOUNT 2
#define OUTER_PARANTHESIS_PBAGCOUNT 2

#define AUTOCOMP_MAX_SEARCHSTRING_LEN (512)

typedef enum _PCDB_SEARCH_STRING_FIELD
{
    ePCDB_SEARCH_NO_STRING_FIELD,
    ePCDB_SEARCH_TITLE,
    ePCDB_SEARCH_SYNOPSIS,
    ePCDB_SEARCH_TITLE_SYNOPSIS
}PCDB_SEARCH_STRING_FIELD;

typedef enum _PCDB_GSA_SESSION_TYPE_
{
    GSA_SESSION_TYPE_INVALID,
    GSA_SESSION_TYPE_SEARCH,
    GSA_SESSION_TYPE_AUTOCOMP,
    GSA_SESSION_TYPE_RETRIEVE_ASYNC,
    GSA_SESSION_TYPE_LAST_VALUE
}PCDB_GSA_SESSION_TYPE;

typedef struct _GSA_AUTOCOMPLETE_CTX_DATA_
{
    XUCHAR*                 searchText;
    PCDB_STRING_ENCODING    rsltEncoding;
    PCDB_STRING_LANGUAGE    rsltLanguage;
    XULONG                  numOfResults;
}GSA_AUTOCOMPLETE_CTX_DATA;

typedef struct _GSA_RETRIEVERESULTS_ASYNC_CTX_DATA_
{
    uint32_t retrieval_index;
    uint32_t num_elems;
}GSA_RETRIEVERESULTS_ASYNC_CTX_DATA;

typedef struct _PCDB_GSA_USER_CTX_
{
	GSA_PLUGIN_USER_CTX		        gsaUserCtx;
    PCDB_GSA_SESSION_TYPE           ePcdbSessionType;
    void*                           pfnSearchCbk;
    void*                           pAdditionalData;
}PCDB_GSA_USER_CTX;


/*****************************************************************************\
  \Plugin Utility Functions
\*****************************************************************************/
PUBFUNC XSTATUS DVR_PLUGIN_Util_CreateSearchParamBags(
                                        GSA_SEARCH_CONFIGURATIONS*   search_config,
                                        GSA_PARAMETER_BAG_PARAMETER* param_bag,
                                        XULONG                       param_count,
                                        GSA_SEARCH_SOURCE_MASK       sources,
                                        PCDB_SEARCH_PARAM*           pcdb_search_param);

PUBFUNC XSTATUS DVR_PLUGIN_Util_Retrieve_Results(PCDB_SESSION_HANDLE      search_handle,
                                                  XULONG                   retrieval_index,
                                                  XULONG                   *num_of_elements,
                                                  GSA_RESULT_SYSTEM_DLIST* result_list,
                                                  PCDB_GSA_SESSION_TYPE    session_type,
                                                  void*                    ctx_data);

PUBFUNC XSTATUS DVR_PLUGIN_Util_Get_Results(PCDB_SESSION_HANDLE       search_handle,
                                             XPROGRAM_ID*             program_ids,
                                             XULONG*                  num_of_elements,
                                             GSA_RESULT_SYSTEM_DLIST  result_list,
                                             PCDB_GSA_SESSION_TYPE    session_type,
                                             void*                    ctx_data);

PUBFUNC XSTATUS DVR_PLUGIN_Util_CreateAutoCompParambag(
                            GSA_AUTOCOMPLETE_CONFIGURATIONS*  auto_comp_config,
                            GSA_PARAMETER_BAG_PARAMETER     *param_bag,
                            XULONG                          param_count,
                            GSA_STRING_DATA*                auto_comp_string_info,
                            PCDB_SEARCH_PARAM*                pcdb_search_param);

PUBFUNC XSTATUS DVR_PLUGIN_Prv_ConvertToGsaStat (PCDB_SEARCH_STATUS pcdb_status, GSA_PLUGIN_SEARCH_STATUS* gsaStat);

PUBFUNC XSTATUS DVR_PLUGIN_Util_ValidateStringField(GSA_SEARCH_CONFIGURATIONS*  search_config);



#endif /*_DVR_PLUGIN_PRV_H_*/


