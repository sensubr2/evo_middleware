/**
 * @file        http_cmn_su.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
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
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/

#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "http_api_int.h"
#include "http_cmn_su.h"
#include "http_dbg.h"
#include "http_mem.h"


/* SystemUtil context for HTTP */
SYSTEMUTIL_CTX_Context gHTTP_SUCtx;
SYSTEMUTIL_HDL_ClientID_t   gHTTP_SU_HDL_ClientID;

/*****************************************************************************/

 /* Note : there is no need to protect HTTP_CMN_CreateSUContext and HTTP_CMN_DestroySUContext,
    because they are called from protected functions */
void HTTP_CMN_CreateSUContext()
{
   SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

   DBG_DECLARE(("HTTP_CMN_CreateSUContext"));

   gHTTP_SU_HDL_ClientID = SYSTEMUTIL_INVALID_HANDLE;

   status = SYSTEMUTIL_CTX_ContextCreate(&gHTTP_SUCtx,
                                 HTTP_SU_CTX_Malloc,
                                 HTTP_SU_CTX_Free,
                                 HTTP_SU_CTX_PrintMsg,
                                 HTTP_SU_CTX_PrintErr);

   if(SYSTEMUTIL_STATUS_OK == status)
   {
      /* create SU HDL client */
      status = SYSTEMUTIL_HDL_CreateClient(&gHTTP_SU_HDL_ClientID,gHTTP_SUCtx);
      if(SYSTEMUTIL_STATUS_OK != status)
      {
         DBG_PRINT_E(("SYSTEMUTIL_HDL_CreateClient failed, status=%#x\n", status));
      }
   }
   else
   {
      DBG_PRINT_E(("SYSTEMUTIL_CTX_ContextCreate failed, status=%#x\n", status));
   }
}

void HTTP_CMN_DestroySUContext()
{
   if(gHTTP_SU_HDL_ClientID != SYSTEMUTIL_INVALID_HANDLE)
   {
      (void) SYSTEMUTIL_HDL_DestroyClient(gHTTP_SU_HDL_ClientID);

      (void)SYSTEMUTIL_CTX_ContextDestroy(gHTTP_SUCtx);
   }
}

void *HTTP_SU_CTX_Malloc(uint32_t size)
{
    return ((void*)prvHTTP_MEMMAN_Malloc((size_t)size));
}

SYSTEM_STATUS HTTP_SU_CTX_Free(void *ptr)
{
    prvHTTP_MEMMAN_Free(ptr);
    return SYSTEMUTIL_STATUS_OK;
}

int HTTP_SU_CTX_PrintMsg(char *msg)
{
    DBG_DECLARE(("HTTP_SU_CTX_PrintMsg"));
    DBG_PRINT_I(("%s", msg));
    NOT_MODIFIED(msg);
    return 0;
}

int HTTP_SU_CTX_PrintErr(char *msg)
{
    DBG_DECLARE(("HTTP_SU_CTX_PrintErr"));
    DBG_PRINT_E(("%s", msg));
    NOT_MODIFIED(msg);
    return 0;
}
