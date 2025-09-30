/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_IDM_SUPERSET_H
#define _CMDC_IDM_SUPERSET_H

#include "cmdc_idman_internal.h"
#include "cmdc_idman_pcm.h"

/* Pset  Enums for content*/
#define CMDC_IDM_PSET_STR_BEGIN             "dummy"
#define CMDC_IDM_PSET_NOT_SUPPORTED            (0U)
/* Pset Strings and Enums for Content BEGIN */
/*Changed groupx to Groupx as per spec*/
#define CMDC_IDM_PSET_STR_CONTENT_DEFAULT   "Group3"
#define CMDC_IDM_PSET_VAL_CONTENT_DEFAULT   (CMDC_IDM_PSET_NOT_SUPPORTED + 4U)

#define CMDC_IDM_PSET_STR_CONTENT_PS0       "Group0"
#define CMDC_IDM_PSET_VAL_CONTENT_PS0       (CMDC_IDM_PSET_NOT_SUPPORTED + 1U)
#define CMDC_IDM_PSET_STR_CONTENT_PS1       "Group1"
#define CMDC_IDM_PSET_VAL_CONTENT_PS1       (CMDC_IDM_PSET_NOT_SUPPORTED + 2U)
#define CMDC_IDM_PSET_STR_CONTENT_PS2       "Group2"
#define CMDC_IDM_PSET_VAL_CONTENT_PS2       (CMDC_IDM_PSET_NOT_SUPPORTED + 3U)
#define CMDC_IDM_PSET_STR_CONTENT_PS3       "Group3"
#define CMDC_IDM_PSET_VAL_CONTENT_PS3       (CMDC_IDM_PSET_NOT_SUPPORTED + 4U)

/* Pset Strings and Enums for Content END   */
#define CMDC_IDM_PSET_STR_END               "dummy"
#define CMDC_IDM_PSET_VAL_END               (CMDC_IDM_PSET_NOT_SUPPORTED + 5U)

/* Pset  Enums for service*/
#define CMDC_IDM_PSET_SRV_STR_BEGIN          "dummy"
#define CMDC_IDM_PSET_SRV_NOT_SUPPORTED      (6U)

#define CMDC_IDM_PSET_SRV_STR_SERVICE_GRP_1  "ServiceGroup1"
#define CMDC_IDM_PSET_SRV_VAL_SERVICE_GRP_1  (CMDC_IDM_PSET_SRV_NOT_SUPPORTED + 1U)

#define CMDC_IDM_PSET_SRV_STR_END            "dummy"
#define CMDC_IDM_PSET_SRV_VAL_END            (CMDC_IDM_PSET_SRV_NOT_SUPPORTED + 2U)

char **CMDC_Idm_Get_PsetStr(void);
CMDC_IDMAN_ResponseSchema_t CMDC_Idm_Get_StaticSchema(void);
char **CMDC_Idm_Get_PsetSrvStr(void);

#endif

