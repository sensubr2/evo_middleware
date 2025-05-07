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


/** Implementation of EwDecoderMemoryManager
 * USE FOLLOWING MACROS INSTEAD OF MALLOC/FREE EVERYWHERE IN BaseDec RELATED SOURCE CODE
 * @file   EwDecoderMemoryManagerImpl.h
 *******************************************************************************/

#ifndef EWDECODERMEMORYMANAGERIMPL_H
#define EWDECODERMEMORYMANAGERIMPL_H

/*******************************************************************************
 * Includes
 *******************************************************************************/
#include <stdlib.h>
#include "EwDecoderMemoryManager.h"


/*******************************************************************************
 * Defines
 *******************************************************************************/

#undef CUSTOM_MALLOC    /* In case it's already macro. */
#undef CUSTOM_FREE    
 
#define CUSTOM_MALLOC(s) mallocHandler(s)
#define CUSTOM_FREE(s)   freeHandler(s)

extern EwCustomMallocHandler mallocHandler;
extern EwCustomFreeHandler freeHandler;

#endif
