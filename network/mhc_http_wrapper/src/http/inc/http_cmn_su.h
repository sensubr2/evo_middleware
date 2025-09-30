/**
 * @file        http_cmn_su.h
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @brief
 */
#ifndef _HTTP_CMN_SU_H_
#define _HTTP_CMN_SU_H_

#include "systemutil.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemutil_handle.h"

#include "diag_log.h"


/* Defined in HTTP_cmn_su.c */
extern SYSTEMUTIL_CTX_Context gHTTP_SUCtx;
extern SYSTEMUTIL_HDL_ClientID_t gHTTP_SU_HDL_ClientID;


/* DIAG LOG segment for traces of SYSTEMUTIL functions - same segment as elsewhere in HTTP component */
extern DIAG_LOG_uiSegmentId_t segID;

void           HTTP_CMN_CreateSUContext(void);
void           HTTP_CMN_DestroySUContext(void);
void          *HTTP_SU_CTX_Malloc(uint32_t size);
SYSTEM_STATUS  HTTP_SU_CTX_Free(void *ptr);
int            HTTP_SU_CTX_PrintMsg(char *msg);
int            HTTP_SU_CTX_PrintErr(char *msg);

#endif /* _HTTP_CMN_SU_H_ */
