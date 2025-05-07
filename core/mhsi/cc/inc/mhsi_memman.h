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
*  Project Name        :MHSI
*  Task/Module Name    :CC
*  File Name           :mhsi_memman.h
*  Author              :Sairam G
*  Originated          :23/08/2010
*
*  Description         :This file contains all the defines related to MHSI Memman
*
******************************************************************************/

#ifndef __MHSI_MEMMAN__
#define __MHSI_MEMMAN__

/*! \file mhsi_memman.h
 *  \brief  Internal header file for MHSI for memman related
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
#define MHSI_MEMMAN_API_LOCK_ERR (-1)

/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhch_memman_fucntions
 * @{
 */

MHSI_INT_STATUS MHSI_CreateMemPool(void);

MHSI_INT_STATUS MHSI_DestroyMemPool(void);

void *MHSI_MallocCallback(uint32_t size);

SYSTEM_STATUS MHSI_FreeCallback(void *ptr);

void * MHSI_MemMalloc_DBG(uint32_t size, char *file, int line);

void* MHSI_MemReAlloc_DBG(void *ptr, uint32_t size, char *file, int line);

void MHSI_MemFree_DBG(void *ptr, char * file, int line);


#define MHSI_MemMalloc(a) MHSI_MemMalloc_DBG((a),(__FILE__),(__LINE__))
#define MHSI_MemRealloc(p,a) MHSI_MemReAlloc_DBG((p),(a),(__FILE__),(__LINE__))
#define MHSI_MemFree(a) MHSI_MemFree_DBG((a),(__FILE__),(__LINE__))

#endif /* __MHSI_MEMMAN__ */

