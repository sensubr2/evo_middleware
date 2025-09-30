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
#include <lighttpd_memman.h>

extern MEMMAN_API_MemoryPoolHandle * g_HTTPSERVER_mem_pool;

/**
 * @brief Replacement for malloc in debug mode
 */
void * lighttpd_malloc_ext (size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   LIGHTTPD_DEBUG_DECLARE("lighttpd_malloc_ext");

   new_ptr = MEMMAN_API_AllocStaticP(g_HTTPSERVER_mem_pool, (uint32_t)size);

   if(NULL == new_ptr)
   {
      LIGHTTPD_DEBUG_ERROR(("lighttpd_malloc_debug FAILED (size = %d)(Called by %s:%d)",size,file,line));
   }
#ifdef LIGHTTPD_MEMMAN_DEBUG
   else
   {
      LIGHTTPD_DEBUG_INFO(("malloc (%p) (size = %d)(Called by %s:%d)",new_ptr,size,file,line));
   }
#endif

   return new_ptr;
}


/**
 * @brief Replacement for calloc in debug mode
 */
void * lighttpd_calloc_ext (size_t nbelement, size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   LIGHTTPD_DEBUG_DECLARE("lighttpd_calloc_ext");

   new_ptr = MEMMAN_API_CallocStaticP(g_HTTPSERVER_mem_pool, (uint32_t)nbelement, (uint32_t)size);

   if(NULL == new_ptr)
   {
      LIGHTTPD_DEBUG_ERROR(("lighttpd_calloc_debug FAILED (nbelement = %d, size = %d)(Called by %s:%d)",nbelement,size,file,line));
   }
#ifdef LIGHTTPD_MEMMAN_DEBUG
   else
   {
      LIGHTTPD_DEBUG_INFO(("calloc (%p) (nbelement = %d, size = %d)(Called by %s:%d)",new_ptr,nbelement,size,file,line));
   }
#endif

   return new_ptr;
}


/**
 * @brief Replacement for realloc in debug mode
 */
void * lighttpd_realloc_ext (void * ptr, size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   LIGHTTPD_DEBUG_DECLARE("lighttpd_realloc_ext");

   new_ptr = MEMMAN_API_ReallocStaticP(g_HTTPSERVER_mem_pool, (void *)ptr, (uint32_t)size);

   if(NULL == new_ptr)
   {
      LIGHTTPD_DEBUG_ERROR(("lighttpd_realloc_debug FAILED (ptr = %p, size = %d)(Called by %s:%d)",ptr,size,file,line));
   }
#ifdef LIGHTTPD_MEMMAN_DEBUG
   else
   {
      LIGHTTPD_DEBUG_INFO(("realloc (%p)(ptr = %p, size = %d)(Called by %s:%d)",new_ptr,ptr,size,file,line));
   }
#endif

   return new_ptr;
}

/**
 * @brief Replacement for free in debug mode
 */
void lighttpd_free_ext(void * ptr,const char *file, int32_t line)
{
   SYSTEM_STATUS l_status;

   LIGHTTPD_DEBUG_DECLARE("lighttpd_free_ext");

   l_status = MEMMAN_API_FreeStaticP(g_HTTPSERVER_mem_pool, ptr);

   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      LIGHTTPD_DEBUG_ERROR(("lighttpd_free_debug FAILED (ptr = %p)(Called by %s:%d)",ptr,file,line));
   }
#ifdef LIGHTTPD_MEMMAN_DEBUG
   else
   {
      LIGHTTPD_DEBUG_INFO(("free (ptr = %p)(Called by %s:%d)",ptr,file,line));
   }
#endif
}
