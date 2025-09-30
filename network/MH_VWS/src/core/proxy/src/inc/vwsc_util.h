#ifndef _VWSC_UTIL_H_
#define _VWSC_UTIL_H_

/*
  Copyright (c) Cisco Systems, Inc. 2012

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.


*/

#include "systemutil_thread.h"

#define VWSC_STATIC static

/** @brief Print Information */
int VWSC_Util_PrintInfo(char *msg);

/** @brief Print error */
int VWSC_Util_PrintError(char *msg);

#define VWSC_MEMCPY  memcpy

#define VWSC_Util_Alloc(v) (VWSC_Util_Alloc_Debug(v, __FILE__, __LINE__))

#define VWSC_Util_Free(v) (VWSC_Util_Free_Debug((void**)v, __FILE__, __LINE__))


/** @brief Allocate data in VWSC default pool
*  @param[in] size: The size to allocate
*  @param[in] file: File where this function is called from
*  @param[in] line: Line where this function is called from
*  @return returns the allocated pointer or NULL
*/
void* VWSC_Util_Alloc_Debug(uint32_t size, const char *file, int line);

/** @brief Free data in VWSC default pool
*  @param[in] ptBuffer: The pointer to free
*  @param[in] file: File where this function is called from
*  @param[in] line: Line where this function is called from
*  @return returns VWS_STATUS_OK or VWS_STATUS_ERROR
*/
SYSTEM_STATUS VWSC_Util_Free_Debug(void **ptBuffer, const char *file, int line);


void* VWSC_Util_Alloc_for_sysutil_context(uint32_t size);

SYSTEM_STATUS VWSC_Util_Free_for_sysutil_context(void *ptBuffer);

#endif

