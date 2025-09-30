/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#ifndef __AGGREGATOR_CONTEXT_HELPER__
#define __AGGREGATOR_CONTEXT_HELPER__

#include "magtype.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"

#ifdef __cplusplus
extern  "C"
{
#endif



MAG_STATUS initAggregatorContextHelper(void);
MAG_STATUS termAggregatorContextHelper(void);
SYSTEMUTIL_CTX_Context *GetAggregatorHelperContextPTR(void);
SYSTEMUTIL_CTX_Context GetAggregatorHelperContext(void);

#ifdef __cplusplus
};
#endif

#endif /*__AGGREGATOR_CONTEXT_HELPER__*/

