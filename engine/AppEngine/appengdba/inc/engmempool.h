/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file engmempool.h
 *  \brief The Client Engine componenet sytem resource file
 *
 *  This module is responsible for the resource initalisation of the application
 *  Engines like Java, Html... Also it inits the common modules
 *
 *  \author SatishA
 ******************************************************************************/

#ifndef _ENGINE_MEMPOOL_
#define _ENGINE_MEMPOOL_

/****************************************************************************
 *                          Public Function Prototypes                         *
 *****************************************************************************/

/*! \brief Method for initalization of Engine memory pool registered with MemMan
 *	called only in start up.
 *
 */
void ENGMEMPOOL_Init(void);

/*! \brief Method allocates the memory from Engine pool registred with MemMan
 *  \param[in] size In Bytes for memory allocation
 *  \retval OK On success - Pointer for the memory allocated.
 *  \retval NULL On failure.
 */
void *ENGMEMPOOL_Malloc(ULONG size);

/* frees memory from vrm memman pool */
/*! \brief Method Frees the memory from Engine pool registred with MemMan
 *  \param[in] ptr Pointer for the memory to be freed.
 *  \retval SYSTEMITC_OK On success
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGMEMPOOL_Free(void *ptr);

#endif /* _ENGINE_MEMPOOL_ */

