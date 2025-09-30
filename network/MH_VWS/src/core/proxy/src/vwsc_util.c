/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.


*/

#include "vwsc_util.h"
#include "vwsc_common.h"
#include "diag.h"
#include "systemutil_thread.h"


/** -------------------------------------------------------------------------------- **/
/** @brief Allocate data in VWSC default pool
 *  @param[in] size : The size to allocate
 *  @retval returns the allocated pointer or NULL
 */
void* VWSC_Util_Alloc_for_sysutil_context(uint32_t size)
{
   void            *ptlBuffer    = NULL;

   VWSC_DIAG_MEM_LOG_FN_ENTRY(("VWSC_Util_Alloc_for_sysutil_context_debug"));

   ptlBuffer = MEMMAN_API_AllocStaticAlignP(VWSC_GET_POOL_ID(), size, 4U);

   if ((NULL == ptlBuffer) && (size > 0u))
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Can not allocate buffer of size %u  (%s, %d)", size, __FILE__, __LINE__));
   }
   else
   {
      VWSC_DIAG_MEM_LOG_INFO(("Allocated block of size %u (%s, %d) at address: 0x%x", size, __FILE__, __LINE__, ptlBuffer));
   }

   VWSC_DIAG_MEM_LOG_FN_EXIT(0);

   return (ptlBuffer);

}


/** -------------------------------------------------------------------------------- **/
/** @brief Free data in VWSC default pool
 *  @param[in] ptBuffer: The pointer to free
 *  @retval returns VWS_STATUS_OK or VWS_STATUS_ERROR
 */
SYSTEM_STATUS VWSC_Util_Free_for_sysutil_context(void *ptBuffer)
{
   SYSTEM_STATUS   system_status = VWS_STATUS_OK;
   SYSTEM_STATUS   status = VWS_STATUS_OK;

   VWSC_DIAG_MEM_LOG_FN_ENTRY(("VWSC_Util_Free_for_sysutil_context_debug"));

   VWSC_DIAG_MEM_LOG_INFO(("ptBuffer 0x%x  (%s, %d)", ptBuffer, __FILE__, __LINE__));

   if (NULL == ptBuffer)
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Invalid input parameter"));
      status = VWS_STATUS_INVALID_PARAMETER;
      goto end;
   }

   system_status = MEMMAN_API_FreeStaticP(VWSC_GET_POOL_ID(), ptBuffer);

   if (false == SYSTEM_STATUS_IS_OK(system_status))
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Can not free memory !!!"));
      status = VWS_STATUS_ERROR;
   }
   else
   {
      ptBuffer = NULL;
   }

end :

   VWSC_DIAG_MEM_LOG_FN_EXIT(status);

   return (status);
}


/** -------------------------------------------------------------------------------- **/
/** @brief Allocate data in VWSC default pool
 *  @param[in] size: The size to allocate
 *  @param[in] file: File where this function is called from
 *  @param[in] line: Line where this function is called from
 *  @retval returns the allocated pointer or NULL
 */
void* VWSC_Util_Alloc_Debug(uint32_t size, const char *file, int line)
{
   void            *ptlBuffer    = NULL;

   VWSC_DIAG_MEM_LOG_FN_ENTRY(("VWSC_Util_Alloc_Debug()"));

   ptlBuffer = MEMMAN_API_AllocStaticAlignP(VWSC_GET_POOL_ID(), size, 4U);

   if ((NULL == ptlBuffer) && (size > 0u))
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Can not allocate buffer of size %u  (%s, %d)", size, file, line));
   }
   else
   {
      VWSC_DIAG_MEM_LOG_INFO(("Allocated block of size %u (%s, %d) at address: 0x%x", size, file, line, ptlBuffer));
   }

   VWSC_DIAG_MEM_LOG_FN_EXIT(0);

   return (ptlBuffer);
}


/** -------------------------------------------------------------------------------- **/
/** @brief Free data in VWSC default pool
 *  @param[in] ptBuffer: The pointer to free
 *  @param[in] file: File where this function is called from
 *  @param[in] line: Line where this function is called from
 *  @retval returns VWS_STATUS_OK or VWS_STATUS_ERROR
 */
SYSTEM_STATUS VWSC_Util_Free_Debug(void **ptBuffer, const char *file, int line)
{
   SYSTEM_STATUS   system_status = VWS_STATUS_OK;
   SYSTEM_STATUS   status = VWS_STATUS_OK;

   VWSC_DIAG_MEM_LOG_FN_ENTRY(("VWSC_Util_Free_Debug()"));

   VWSC_DIAG_MEM_LOG_INFO(("ptBuffer 0x%x  (%s, %d)", ptBuffer, file, line));

   if (NULL == ptBuffer)
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Invalid input parameter"));
      status = VWS_STATUS_INVALID_PARAMETER;
      goto end;
   }
   else
   {
       if(NULL == *ptBuffer)
       {
           VWSC_DIAG_MEM_LOG_ERROR(("Invalid input parameter"));
           status = VWS_STATUS_INVALID_PARAMETER;
           goto end;
       }
   }

   system_status = MEMMAN_API_FreeStaticP(VWSC_GET_POOL_ID(), *ptBuffer);

   if (false == SYSTEM_STATUS_IS_OK(system_status))
   {
      VWSC_DIAG_MEM_LOG_ERROR(("Can not free memory !!!"));
      status = VWS_STATUS_ERROR;
   }
   else
   {
      *ptBuffer = NULL;
   }

end :

   VWSC_DIAG_MEM_LOG_FN_EXIT(status);

   return (status);
}


/** -------------------------------------------------------------------------------- **/
/** @brief Print Information
 *  @param[in] msg : The message to print
 *  @retval returns 0
 */
int VWSC_Util_PrintInfo(char *msg)

{
   VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Util_PrintInfo()"));

   (void)msg;

   if (NULL != msg)
   {
      VWSC_DIAG_LOG_INFO (("%s",msg));
   }
   else
   {
      VWSC_DIAG_LOG_ERROR(("Invalid input parameter"));
   }

   VWSC_DIAG_LOG_FN_EXIT(0);
   return (0);
}


/** -------------------------------------------------------------------------------- **/
/** @brief Print error
 *  @param[in] msg : The error to print
 *  @retval returns 0
  */
int VWSC_Util_PrintError(char *msg)
{
   VWSC_DIAG_LOG_FN_ENTRY(("VWSC_Util_PrintError()"));

   (void)msg;

   if (NULL != msg)
   {
      VWSC_DIAG_LOG_ERROR (("%s",msg));
   }
   else
   {
      VWSC_DIAG_LOG_ERROR(("Invalid input parameter"));
   }
   VWSC_DIAG_LOG_FN_EXIT(0);
   return (0);
}


