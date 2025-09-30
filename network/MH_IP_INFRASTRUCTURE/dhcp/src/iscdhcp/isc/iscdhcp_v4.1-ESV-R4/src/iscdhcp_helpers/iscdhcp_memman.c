/*
Copyright (c) NDS Limited 2012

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
 * iscdhcp_memman.h contains the memory functions that overrides the opensource memory functions.
 */


#include <system_common.h>
#include <memman_api.h>
#include <iscdhcp_memman.h>

extern MEMMAN_API_MemoryPoolHandle * g_DHCP_mem_pool;

/**
 * @brief Replacement for mallo.
 */
void * iscdhcp_xmalloc(size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   ISCDHCP_DIAG_LOG_DECLARE("iscdhcp_xmalloc");

   new_ptr = MEMMAN_API_AllocStaticP(g_DHCP_mem_pool, (uint32_t)size);

   if(NULL == new_ptr)
   {
      ISCDHCP_DIAG_LOG_ERROR(("iscdhcp_xmalloc FAILED (size = %d)(Called by %s:%d)",size,file,line));
   }
#ifdef ISCDHCP_MEMMAN_DEBUG
   else
   {
      ISCDHCP_DIAG_LOG_INFO(("malloc (%p) (size = %d)(Called by %s:%d)",new_ptr,size,file,line));
   }
#endif

   return new_ptr;
}


#ifndef DHCP_DEACTIVATE_MINIRES
/**
 * @brief Replacement for calloc. Needed only by Minires.
 */
void * iscdhcp_xcalloc(size_t nbelement, size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   ISCDHCP_DIAG_LOG_DECLARE("iscdhcp_xcalloc");

   new_ptr = MEMMAN_API_CallocStaticP(g_DHCP_mem_pool, (uint32_t)nbelement, (uint32_t)size);

   if(NULL == new_ptr)
   {
      ISCDHCP_DIAG_LOG_ERROR(("iscdhcp_xcalloc FAILED (nbelement = %d, size = %d)(Called by %s:%d)",nbelement,size,file,line));
   }
#ifdef ISCDHCP_MEMMAN_DEBUG
   else
   {
      ISCDHCP_DIAG_LOG_INFO(("calloc (%p) (nbelement = %d, size = %d)(Called by %s:%d)",new_ptr,nbelement,size,file,line));
   }
#endif

   return new_ptr;
}
#endif /* !DHCP_DEACTIVATE_MINIRES */


#if 0 /* NEVER USED */
/**
 * @brief Replacement for realloc.
 */
void * iscdhcp_xrealloc(void * ptr, size_t size,const char *file, int32_t line)
{
   void * new_ptr = NULL;

   ISCDHCP_DIAG_LOG_DECLARE("iscdhcp_xrealloc");

   new_ptr = MEMMAN_API_ReallocStaticP(g_DHCP_mem_pool, (void *)ptr, (uint32_t)size);

   if(NULL == new_ptr)
   {
      ISCDHCP_DIAG_LOG_ERROR(("iscdhcp_xrealloc FAILED (ptr = %p, size = %d)(Called by %s:%d)",ptr,size,file,line));
   }
#ifdef ISCDHCP_MEMMAN_DEBUG
   else
   {
      ISCDHCP_DIAG_LOG_INFO(("realloc (%p)(ptr = %p, size = %d)(Called by %s:%d)",new_ptr,ptr,size,file,line));
   }
#endif

   return new_ptr;
}
#endif

/**
 * @brief Replacement for free.
 */
void iscdhcp_xfree(void * ptr,const char *file, int32_t line)
{
   SYSTEM_STATUS l_status;

   ISCDHCP_DIAG_LOG_DECLARE("iscdhcp_xfree");

   l_status = MEMMAN_API_FreeStaticP(g_DHCP_mem_pool, ptr);

   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      ISCDHCP_DIAG_LOG_ERROR(("iscdhcp_xfree FAILED (ptr = %p)(Called by %s:%d)",ptr,file,line));
   }
#ifdef ISCDHCP_MEMMAN_DEBUG
   else
   {
      ISCDHCP_DIAG_LOG_INFO(("free (ptr = %p)(Called by %s:%d)",ptr,file,line));
   }
#endif
}

/**
 * @brief Malloc with file and line provided.
 */
void *iscdhcp_xmalloc_ext(size_t size, char * file, int line)
{
    return iscdhcp_xmalloc(size,file, line);
}

/**
 * @brief Free with file and line provided.
 */
void iscdhcp_xfree_ext(void * ptr, char * file, int line)
{
    iscdhcp_xfree(ptr,file,line);
}

