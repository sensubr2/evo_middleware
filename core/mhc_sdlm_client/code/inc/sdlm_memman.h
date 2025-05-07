/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :SDLM
*  Task/Module Name    :CC
*  File Name           :sdlm_memman.h
*  Author              :Sairam G
*  Originated          :23/08/2010
*
*  Description         :This file contains all the defines related to SDLM Memman
*
******************************************************************************/

#ifndef __SDLM_MEMMAN__
#define __SDLM_MEMMAN__

/*! \file sdlm_memman.h
 *  \brief  Internal header file for SDLM for memman related
 */

/******************************************************************************
##############################################################
#                                 Defines                                     #
##############################################################
******************************************************************************/

/*!
 *  \brief  Memman defines
 */
/*!
 * This needs to be moved to CMCF
 */
#define SDLM_MEMMAN_API_LOCK_ERR (-1)

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhch_memman_fucntions
 * @{
 */

SDLM_INT_STATUS SDLM_CreateMemPool(void);

SDLM_INT_STATUS SDLM_DestroyMemPool(void);

void *SDLM_MallocCallback(uint32_t size);

SYSTEM_STATUS SDLM_FreeCallback(void *ptr);

void * SDLM_MemMalloc_DBG(uint32_t size, char *file, int line);

void* SDLM_MemReAlloc_DBG(void *ptr, uint32_t size, char *file, int line);

void SDLM_MemFree_DBG(void *ptr, char * file, int line);


#define SDLM_MemMalloc(a) SDLM_MemMalloc_DBG((a),(__FILE__),(__LINE__))
#define SDLM_MemRealloc(p,a) SDLM_MemReAlloc_DBG((p),(a),(__FILE__),(__LINE__))
#define SDLM_MemFree(a) SDLM_MemFree_DBG((a),(__FILE__),(__LINE__))

#endif /* __SDLM_MEMMAN__ */

