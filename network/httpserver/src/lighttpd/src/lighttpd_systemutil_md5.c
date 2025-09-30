/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */
/*
 * Functions for lighttpd use.
 */


#include <system_common.h>
#include <memman_api.h>
#include <log.h>
#include <systemutil_hash_md5.h>
#include <lighttpd_systemutil_md5.h>


#ifdef USE_SYSTEMUTIL_MD5
void hs_MD5_Init_ext(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                     const char *file,
                     int32_t line)
{
   SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;

   LIGHTTPD_DEBUG_DECLARE("hs_MD5_Init_ext");

   (void)l_status;

   l_status = SYSTEMUTIL_HASH_MD5_CreateContext(mdContext,
                                                g_HTTPSERVER_context);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext FAILED (Called by %s:%d)",file,line));
   }
}

void hs_MD5_Final_ext(unsigned char * digest,
                      SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                      const char *file,
                      int32_t line)
{
   SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;

   LIGHTTPD_DEBUG_DECLARE("hs_MD5_Final_ext");

   (void)l_status;

   l_status = SYSTEMUTIL_HASH_MD5_Final(*mdContext,
                                        (uint8_t *)digest);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_HASH_MD5_Final FAILED (Called by %s:%d)",file,line));
   }

   /* Destroy the context */
   l_status = SYSTEMUTIL_HASH_MD5_DestroyContext(mdContext,
                                                 g_HTTPSERVER_context);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_HASH_MD5_DestroyContext FAILED (Called by %s:%d)",file,line));
   }
}

void hs_MD5_Update_ext(SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                       const void * inBuf,
                       unsigned int inLen,
                       const char *file,
                       int32_t line)
{
   SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;

   LIGHTTPD_DEBUG_DECLARE("hs_MD5_Update_ext");

   (void)l_status;
   (void)mdContext;

   l_status = SYSTEMUTIL_HASH_MD5_Update(*mdContext,
                                         (uint8_t *)inBuf,
                                         (uint32_t)inLen);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_HASH_MD5_Update FAILED (Called by %s:%d)",file,line));
   }
}

#endif
