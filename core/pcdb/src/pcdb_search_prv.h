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
*  Project Name       	: PCDB
*  Task/Module Name     : Plug-in
*  File Name           	: pcdb_search_prv.h
*  Author              	: Jithendra
*  Originated          	: 
*
*  Description 		    : Private header file to pcdb_search.c
*
*
******************************************************************************/
#ifndef _PCDB_SEARCH_PRV_H_
#define _PCDB_SEARCH_PRV_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PERFORMANCE_MEASUREMENT
#include <time.h>
#endif /*PERFORMANCE_MEASUREMENT*/

/* project include files */
#include "xdebug_ng.h"
#include "xporting.h"
#include "system_common.h"
#include "stdint.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "dbengine_api.h"
#include "alarm.h"


#include "pcdb.h"
#include "pcdbif.h"
#include "pcdb_db.h"
#include "pcdb_client.h"
#include "pcdb_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PCDB_QUERY_INTERLEAVE_TIMER_VALUE   (5)

#define PCDB_CRITERIA_FLAG_COUNT            (10)        /* no of bits currently used in criteria flag*/
#define PCDB_CRITERIA_FLAG_STREAM_DEF_COUNT (3)         /* no of bits defining stream def type in criteria flag*/
#define PCDB_CRITERIA_FLAG_BOOK_TYPE_COUNT  (7)         /* no of bits defining booking type in criteria flag*/

typedef XULONG (*pcdb_masktovalmapfn)(XULONG);
/***************************************************************************\
\ Private Functions 
\***************************************************************************/

PRVFUNC XSTATUS PCDB_Search_FrameSearchQuery(PCDB_SEARCH_SESSION*  pSearchSession,
                                             XUCHAR*              QueryString);
PRVFUNC XUSHORT PCDB_FrameSelectQuery(PCDB_SEARCH_SESSION*  pSearchSession,
												PCDB_QUERRY_STRING* queryString);
PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupContentQuery(PCDB_GROUP_TYPE	   grpType,
                                                  XUCHAR*                  srchString,
                                                  PCDB_PARAMETER_LOGIC_OPERATOR  lOperator, 
                                                  PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                                  PCDB_QUERRY_STRING*  queryString);
PRVFUNC XSTATUS PCDB_Search_Prv_Append_GroupTypes(
												PCDB_GROUP_TYPE	   grpType, 
												PCDB_PARAMETER_LOGIC_OPERATOR  lOperator,
												PCDB_PARAMETER_MATH_OPERATOR   mOperator,
												PCDB_QUERRY_STRING* queryString);
PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupTypeFilters(
												XBOOL bAddOperator,
												PCDB_GROUP_TYPE	   grpType, 
												PCDB_PARAMETER_MATH_OPERATOR   mOperator,
												PCDB_QUERRY_STRING*  queryString);
PRVFUNC XSTATUS PCDB_Search_Prv_AppendStringQuery(PCDB_PARAM_TYPE	   paramBagType,
                                                  XUCHAR*              srchString,
                                                  PCDB_PARAMETER_LOGIC_OPERATOR  lOperator, 
                                                  PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                                  PCDB_QUERRY_STRING*  queryString,
                                                  PCDB_STRING_ENCODING outEncoding);
PRVFUNC XSTATUS PCDB_Search_Prv_AppendIntQuery(PCDB_PARAMETER_BAG_PARAMETER*   pParamBag, 
                                               PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,                                                
                                               PCDB_QUERRY_STRING*	   queryString);

PRVFUNC XSTATUS PCDB_Search_Prv_AppendBitOperatorQuery(PCDB_PARAMETER_BAG_PARAMETER*   pParamBag, 
                                               PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,                                                
                                               PCDB_QUERRY_STRING*	   queryString);

PRVFUNC XSTATUS PCDB_Search_Prv_AppendParamCompQuery(PCDB_PARAMETER_BAG_PARAMETER*   pParamBag, 
                                               PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,                                                
                                               PCDB_QUERRY_STRING*	   queryString);
PRVFUNC XSTATUS PCDB_Search_Prv_ConverttoSchema(PCDB_PARAM_TYPE type, 
                                               PCDB_QUERRY_STRING*    queryString);

PRVFUNC XSTATUS PCDB_Search_Prv_AppendGroupFilters(PCDB_PARAM_TYPE		   paramBagParam,
                                                   PCDB_PARAMETER_LOGIC_OPERATOR   lOperator,
                                                   PCDB_QUERRY_STRING*     queryString);

PRVFUNC XSTATUS PCDB_Search_Prv_GroupJoint(PCDB_PARAMETER_LOGIC_OPERATOR	lOperator,
                                           PCDB_QUERRY_STRING*              queryString);

PRVFUNC XSTATUS PCDB_Search_Prv_AppendSortCriteriaQuery(PCDB_SEARCH_SESSION*    pSession,
                                                        PCDB_QUERRY_STRING*     queryString);

PRVFUNC XSTATUS PCDB_Search_RelSortAndInsert(PCDB_SEARCH_RESULT*		pSearchResult,
											 PCDB_SEARCH_RESULT_LIST *  list);

PRVFUNC XSTATUS PCDB_Search_CalcRelevancy(PCDB_SEARCH_SESSION* pSession,
                                   XUCHAR* outputString, XUCHAR* rel_score);

PRVFUNC XSTATUS PCDB_Search_Prv_Convert_BType_To_BitField(XULONG bType, XULONG *bTypeBits);

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
PRVFUNC XSTATUS PCDB_CheckIsTranscodeParamsAvaliable(PCDB_SEARCH_PARAM*  pPcdbParam,
                                   XBOOL *is_transcode_available);

PRVFUNC XSTATUS PCDB_InsertIntoMappingTable(PCDB_SESSION_HANDLE SsnHandle,
                                                                XULONG ProgId);

PRVFUNC XSTATUS PCDB_CreateMappingTable(PCDB_SESSION_HANDLE SsnHandle);

PRVFUNC XSTATUS PCDB_PrepareInsStmtMapTable(PCDB_SESSION_HANDLE SsnHandle);

PRVFUNC XSTATUS PCDB_Search_IsPidinTMapTbl(PCDB_SESSION_HANDLE SsnHandle,XULONG ProgId, 
                                                            XBOOL *bisPresentInMapTabl);
#endif

PRVFUNC XSTATUS PCDB_Check_IsTagAutoCompleteParamSet(PCDB_SEARCH_PARAM*  pPcdbParam,
                                          XBOOL   *is_tag_auto_param_set);
PRVFUNC XSTATUS PCDB_Search_FrameTAGQuery(PCDB_SEARCH_SESSION*  pSearchSession,
                                             XUCHAR*              QueryString);
#ifdef XTVSER_FEATURE_XTAG
PRVFUNC XSTATUS PCDB_Search_Prv_AppendTagQuery(PCDB_PARAM_TYPE	   paramBagType,
                                                  XUCHAR*              srchString,
                                                  PCDB_PARAMETER_LOGIC_OPERATOR  lOperator, 
                                                  PCDB_PARAMETER_MATH_OPERATOR   mOperator,
                                                  PCDB_QUERRY_STRING*  queryString);
#endif
PRVFUNC XSTATUS PCDB_Search_Prv_AppendMaskListQuery(
							PCDB_PARAMETER_BAG_PARAMETER*   pParamBag,
                               PCDB_PARAMETER_LOGIC_OPERATOR lOperator,
                               PCDB_QUERRY_STRING*	         queryString);
#endif /*_PCDB_SEARCH_PRV_H_*/

