/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Memory Manager H file.
  This module manages memory request of other MS components.
  It works in 2 steps: first each client should declare its memory needs,
  (using MEMORY_MGR_DeclareNeededMemory) and only after that a call to
  MEMORY_MGR_DeclarationsDone should be done, after which previously requested
  memory could be allcated and freed using MEMORY_MGR_malloc MEMORY_MGR_free
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ybarros $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef MEMORY_MGR_HPP
#define MEMORY_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for painting the memory (memset) */

/* project include files */
#include "ms_types.h"

/***************************************************************************** \
  \Definitions
\*****************************************************************************/
	
/* maximum number of allowed memory control blocks. NOTE: each control block 
   corresponds to up to MAX_CHUNKS_PER_CONTROL_BLOCK chunks of the same size */
#define MAX_MEMORY_BLOCKS (50)
	
/* max number of memory chunks controled by a single control block. NOTE: 
   To make bigger than 32, allocatedBitMask should be changed to bigger type */
#define MAX_CHUNKS_PER_CONTROL_BLOCK (32)

/* general platform alignment. not DMA specific */
#define SYSTEM_ALIGNMENT (8)

/* no bit in allocation_bit_mask is free */
#define NO_FREE_CHUNK -1

/* illegal block number */
#define ILLEGAL_BLOCK_NUM -1

#ifdef MEMORY_MGR_DEBUG
#define FREE_MEMORY      'F'
#define ALLOCATED_MEMORY 'A'
#endif /* MEMORY_MGR_DEBUG */

/* Memory control block - contain memory allocation info */
typedef struct _MEMORY_CONTROL_BLOCK { 
    
/* size of allocated memory chunks */
    XULONG size;
/* amount of allocated memory chunks. up to 32 [i.e. sizeof(freeBitMask)]. */
    int amount;  
/* bitmask describing if chunks are free to be allocated or not.
   1 = allocated; 0 = free. */
    XULONG allocation_bit_mask;
/* pointer to the first chunk of this control block */
    char* p_first_chunk; 
    
} MEMORY_CONTROL_BLOCK; 

/* Memory Manager internal status */
typedef enum _MEMORY_MGR_STATUS
{
    E_MEMORY_MGR_NOT_INITED = 0,
    E_MEMORY_MGR_INITED,
    E_MEMORY_MGR_DECLARATIONS_DONE
    
} MEMORY_MGR_STATUS;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
namespace MSCPP
{

class MEMORY_MGR
{
	
public:
	
/***************************************************************************** \
    \Functions prototypes
\*****************************************************************************/
	
/*===========================================================================*/
	static void Init(void);
/*!<
  \Description: Initializes theMemory Manager
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error 
  \*===========================================================================*/
	
/*===========================================================================*/
	
	static MS_STATUS DeclareNeededMemory(_in_ XULONG size, _in_ int amount);
/*!<
  \Description: Called by Memory Manager client to declare amount of needed memory.
  \Parameters:
    \- size: the size of memory units needed
    \-amount: the number of memory units needed
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error (e.g. - MS_STATUS_NO_MEMORY 
  if maximum was reached [internal structures not sufficient] )
\*===========================================================================*/

/*===========================================================================*/
	static MS_STATUS DeclarationsDone(void);
/*!<
  \Description: Informs the memory manager that all the needed memory 
  was already declared. after the call to this function needed memory can be 
  requested using MEMORY_MGR_malloc.
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error (e.g. - MS_STATUS_NO_MEMORY 
  if failled to allocate).
\*===========================================================================*/

/*===========================================================================*/
	static void* malloc(_in_ XULONG size);

/*!<
  \Description: returns a pointer to a previously declared memory unit
  (using MEMORY_MGR_DeclareNeededMemory)
  \Parameters:
    \- size: 
  \Temporal Properties: Synchronous, Immediate
  \Returns: a pointer to the allocated memory or XNULL in case of failure
\*===========================================================================*/

/*===========================================================================*/
	static void free(_in_ void* ptr);
/*!<
  \Description: releases a memory unit which was previously allocated using
  MEMORY_MGR_malloc.
  \Parameters:
    \- ptr: pointer to the memory unit to be released
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/


/*===========================================================================*/
	static void Term(void);
/*!<
  \Description: terminates the memory manger.
  All previously allocated memory is freed. In order to reuse this module
  MEMORY_MGR_Init should be called and memory should be redeclared.
  \Temporal Properties: Synchronous, Immediate 
  \*===========================================================================*/
	
	
/*===========================================================================*/
	static void PrintMemory(void);
/*!<
  \Description: displays the managed memory
  (total size, control blocks array, each chunk's status (allocated/free))
  MEMORY_MGR_Init should be called and memory should be redeclared.
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

/*===========================================================================*/
#ifdef MEMORY_MGR_DEBUG
	static MS_STATUS Check_Memory_Manager_Consistency(void); 
#endif /* end of MEMORY_MGR_DEBUG */
/*!<
  \Description: debug tool for checking that the data in the control blocks 
  matches the allocatd buffer. 
  For this check it uses "painting" of memory (free byte = 'F', allocated = 'A').
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

    private:



/***************************************************************************** \
  \Variables
\*****************************************************************************/
	
/* Array of memory control blocks */
    static MEMORY_CONTROL_BLOCK m_controlBlocksArray[MAX_MEMORY_BLOCKS];
    
/* count of control blocks */
    static int m_numControlBlocks;
/* total needed buffer size. is increased by each declaration of memory needs */
    static XULONG m_neededBufferSize;
/* pointer to allocated memory buffer */
    static char* m_pBuffer;
/* Memory Manager internal status */
    static MEMORY_MGR_STATUS m_memoryMgrStatus;
	
/***************************************************************************** \
\Functions prototypes
\*****************************************************************************/
	
    static void ClearControlBlocks(void); /* init control block array with 0 values */
    
    static void MakeMultipleOfAlignment(_in_ XULONG size, 
					_out_ XULONG* p_aligned_size);
    
    static void AddChunksToControlBlock(_in_out_ MEMORY_CONTROL_BLOCK *p_block, 
					_in_out_ int *p_chunks_to_allocate);
    
    static void CreateNewControlBlock(_in_  XULONG  chunks_size,
				      _in_out_ int *p_chunks_to_allocate);
    
#ifdef MEMORY_MGR_DEBUG
    static MS_STATUS Check_Memory_Manager_Control_Block(_in_ MEMORY_CONTROL_BLOCK* p_block);
#endif
	
 
}; /* class  */
};
#endif /* MEMORY_MGR_HPP */ 
