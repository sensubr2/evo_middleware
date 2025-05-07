/*
 *					NOTICE
 *
 * This source code is protected by copyright laws,
 * international copyright, patents, trade secrets and other
 * intellectual property rights.
 *
 * Except otherwise specified in the relevant written license
 * agreement duly executed between you and EXPWAY S.A., EXPWAY
 * S.A. shall retain all right, title, interest, ownership and
 * intellectual property rights in and to this source code.
 *
 * Whatever the rights granted to you in the license agreement,
 * you shall not, in any case, modify or create derivative
 * works of this source code in whole or part.
 *
 * You shall be responsible to take any appropriate security
 * measures to avoid such unauthorized actions.
 *
 * The present notice shall not be removed from the present
 * file nor altered.
 *
 * (c) EXPWAY S.A. - 2005
 */



/** Advanced Memory Manager, Use only to replace default standard malloc/free functions
 * used inside the Decoder.
 * 1. Define your own EwCustomMallocHandler & EwCustomFreeHandler functions          <br>
 * 2. Attach them with functions EwDecoderSetCustomMalloc/EwDecoderSetCustomFree     <br>
 *    If those functions are not called, default malloc-free are used.
 * @file   EwDecoderMemoryManager.h
 *******************************************************************************/

#ifndef EWDECODERMEMORYMANAGER_H
#define EWDECODERMEMORYMANAGER_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include <stdlib.h> /* size_t */

/* Memory allocation function declaration*/
typedef void* (*EwCustomMallocHandler) (size_t s);
/* Memory release function declaration*/
typedef void  (*EwCustomFreeHandler)   (void* p);

#ifdef  __cplusplus
extern "C" {
#endif
/* Set memory allocation function.
 * @param myMalloc memory allocation function
 */
void EwDecoderSetCustomMalloc(EwCustomMallocHandler myMalloc);
/* Set memory release function.
 * @param myFree memory release function
 */
void EwDecoderSetCustomFree(EwCustomFreeHandler myFree);

#ifdef  __cplusplus
}
#endif





#endif

