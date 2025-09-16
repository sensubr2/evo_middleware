/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Memory Manager module implementation.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: Ybarros $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL XDEBUG_LEVEL_TRACE2 */
/* #define MEMORY_MGR_DEBUG /\* for debugging memory manager *\/ */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
extern "C"{
#include "ms_types.h"
#include "ms_xdebug.h"         /* for debug messages */
#include "ms_utils.hpp"
#include "ms_port.h" /* for MS_PRINT */
#include "ms_port_mem.h"
}
#include "memory_mgr.hpp"

using namespace MSCPP;

MEMORY_CONTROL_BLOCK    MEMORY_MGR::m_controlBlocksArray[MAX_MEMORY_BLOCKS];
int                     MEMORY_MGR::m_numControlBlocks;
XULONG                  MEMORY_MGR::m_neededBufferSize;
char*                   MEMORY_MGR::m_pBuffer;
MEMORY_MGR_STATUS       MEMORY_MGR::m_memoryMgrStatus;

	XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MEMORY_MGR_FILE_ID, "MEMORY_MGR");
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void MEMORY_MGR::Init(void) 
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_Init");

    MS_ASSERT(m_memoryMgrStatus == E_MEMORY_MGR_NOT_INITED);

    /* initing module's static variables */
    m_pBuffer = NULL;    
    m_neededBufferSize = SYSTEM_ALIGNMENT;
    m_numControlBlocks = 0;

    /* initing control blocks array */
    ClearControlBlocks();

    m_memoryMgrStatus = E_MEMORY_MGR_INITED;
    XDEBUG_TRACE1_0("Memory Manager initiated\n");
    return;
} /* end of MEMORY_MGR_Init */


/*===========================================================================*/
MS_STATUS MEMORY_MGR::DeclareNeededMemory(_in_ XULONG size, _in_ int amount) 
{ 
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_DeclareNeededMemory");
    MS_STATUS ms_status = MS_STATUS_OK;
    int i; /* iterating over control blocks */
    int chunks_to_allocate;  /* number of chunks to allocate */
    XULONG chunks_size; /* size is changed to match SYSTEM_ALIGNMENT */

    /* Checking MEMORY_MGR_Init was called */
    MS_ASSERT(m_memoryMgrStatus == E_MEMORY_MGR_INITED);

    XDEBUG_TRACE3_2("size: %d, amount %d", size, amount);

    MS_ASSERT((size > 0) && (amount > 0)); /* size and amount must be positive */
  
    /* if size not a multiple of SYSTEM_ALIGNMENT, round it up to be one */
    MakeMultipleOfAlignment(size, &chunks_size);
  
    /* Iterating over control blocks to find where to add new memory request */

    chunks_to_allocate = amount;
    for (i = 0; (i < m_numControlBlocks) && (chunks_to_allocate > 0) ; i++)
    {
	/* check if control block of given size exists 
	   and it is not already full */
        if ((m_controlBlocksArray[i].size == chunks_size) &&
	    (m_controlBlocksArray[i].amount < MAX_CHUNKS_PER_CONTROL_BLOCK))
	{	    
	    AddChunksToControlBlock(&m_controlBlocksArray[i], &chunks_to_allocate);
	}
    }

    /* if there still are chunks to allocate, create new control blocks */
    while (chunks_to_allocate > 0)
    {
	XDEBUG_TRACE3_1("new declaration NEED another block creation. "
			"chunks_to_allocate is: %d", chunks_to_allocate);
	/* fatal error. Won't be able to allocate memory. */
	if(m_numControlBlocks >= MAX_MEMORY_BLOCKS)
	{
	    XDEBUG_ERR1_0("Unable to allocate memory. "
                               "Max memory blocks was reached.");
	    MS_ASSERT_ZERO("Unable to allocate memory. "
		               "Max memory blocks was reached.");
	    XERR_RAISE(ms_status , MS_STATUS_NO_MEMORY); 
	}

	/* creating a new control block at the end of the array */
	CreateNewControlBlock(chunks_size, &chunks_to_allocate);
    }

    /* updating total needed buffer size */
    m_neededBufferSize += (chunks_size * amount);

    XDEBUG_TRACE3_0("MEMORY_MGR_DeclareNeededMemory: finished\n");
XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of MEMORY_MGR_DeclareNeededMemory */

/*===========================================================================*/
MS_STATUS MEMORY_MGR::DeclarationsDone(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_DeclarationsDone");

    MS_STATUS ms_status = MS_STATUS_OK;
    int i;

    /* Checking MEMORY_MGR_Init was called */
    MS_ASSERT(m_memoryMgrStatus == E_MEMORY_MGR_INITED);

    /* allocating buffer for all the memory allocation requests + alignment */
    /* NOTE: if alignment is to be changed to DMA specific, 
       then we have to add paddings */
    
    m_pBuffer = (char*) MS_PORT_MEM_Alloc(m_neededBufferSize);
    XDEBUG_TRACE1_2("m_neededBufferSize - %d , starting address %p",
		    m_neededBufferSize , m_pBuffer); 
    /* fatal error - malloc failed */
    if(m_pBuffer == XNULL)
    {
	XDEBUG_ERR1_0("Initial Memory allocation failed.\n");
       	MS_ASSERT_ZERO("Initial Memory allocation failed.");
	XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }

#ifdef MEMORY_MGR_DEBUG
    /* DEBUG tool "painting" of memory */
    memset(m_pBuffer, FREE_MEMORY, m_neededBufferSize);
#endif

    /* aligning first pointer to the SYSTEM_ALIGNMENT */
#ifdef ENABLE_LP64_SUPPORT
    if (IS_ALIGNED((uintptr_t)m_pBuffer, SYSTEM_ALIGNMENT))
#else
    if (IS_ALIGNED(m_pBuffer, SYSTEM_ALIGNMENT))
#endif /*ENABLE_LP64_SUPPORT*/
    {
	m_controlBlocksArray[0].p_first_chunk = m_pBuffer; 
    }
    else 
    {	
	m_controlBlocksArray[0].p_first_chunk = 
#ifdef ENABLE_LP64_SUPPORT	
	    (char*) (((uintptr_t)m_pBuffer + SYSTEM_ALIGNMENT) &  
#else
	    (char*) (((XULONG)m_pBuffer + SYSTEM_ALIGNMENT) &  
#endif		
		      ALIGNMENT_MASK(SYSTEM_ALIGNMENT));

    }

    /* after the first pointer was aligned, since we actually 
       allocate only multiples of the alignment, the rest of the 
       blocks will be also aligned automatically */
       
    /* mapping first chunk of each control block to an address in the buffer */
    for (i = 1; i < m_numControlBlocks ; i++) 
    {	    
	/* internal error - shouldn't happen */
	MS_ASSERT((m_controlBlocksArray[i].size > 0) && 
		      (m_controlBlocksArray[i].amount > 0)); 
	
	/* address of first chunk starts right after the end of 
	   the previous one */
 	m_controlBlocksArray[i].p_first_chunk = 
	    m_controlBlocksArray[i-1].p_first_chunk +  
	    (m_controlBlocksArray[i-1].size * m_controlBlocksArray[i-1].amount); 
    }

    XDEBUG_TRACE1_3("Buffer Allocated. start: %p, size: %lu, end address: %p.\n", 
		    m_pBuffer, m_neededBufferSize, m_pBuffer + m_neededBufferSize);
    XDEBUG_TRACE2_2("chunks: start of first chunk %p, end of last chunk: %p.\n", 
		    m_controlBlocksArray[0].p_first_chunk,
		    m_controlBlocksArray[m_numControlBlocks-1].p_first_chunk +  
		    (m_controlBlocksArray[m_numControlBlocks-1].size * 
		     m_controlBlocksArray[m_numControlBlocks-1].amount));

    /* printing content of memory as TRACE2.
       not using XDEBUG_TRACE2 because string is much to long, and proper formating wanted
    */
#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_TRACE3)
    PrintMemory();
#endif

    m_memoryMgrStatus = E_MEMORY_MGR_DECLARATIONS_DONE;
XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of MEMORY_MGR_DeclarationsDone */


/*===========================================================================*/
void* MEMORY_MGR::malloc(_in_ XULONG size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_malloc");

    void* p_mem = XNULL; /* value to be returned */
    XULONG chunk_size; /* rounded up to be a multiple of SYSTEM_ALIGNMENT */
    int i; /* iterating over control blocks */
    int j; /* iterating over allocation bitmask inside control block */
    int free_chunk_num; /* number of first free chunk */

    /* Checking that MEMORY_MGR_Init and MEMORY_MGR_DeclarationsDone were called */
    MS_ASSERT(m_memoryMgrStatus == E_MEMORY_MGR_DECLARATIONS_DONE);

    MS_ASSERT(m_pBuffer != XNULL); /* sanity check */
    MS_ASSERT(size > 0);     /* size must be positive */

    /* if size not a multiple of SYSTEM_ALIGNMENT, round it up to be one */
    MakeMultipleOfAlignment(size, &chunk_size);
    
    free_chunk_num = NO_FREE_CHUNK;

    /* look for a control block of this size */
    for (i = 0; i < m_numControlBlocks; i++)
    {
        if (m_controlBlocksArray[i].size == chunk_size) 
	{
	    /* control block found - now check if, and which, chunk is free to use */
	    for (j = 0 ; j < m_controlBlocksArray[i].amount ; j++) 
	    {
		if(!X_IS_BIT_SET(m_controlBlocksArray[i].allocation_bit_mask, j)) 
		{
		    free_chunk_num = j; /* free chunk found */
		    
		    /* mark as chunk allocated */
		    X_SET_BIT(m_controlBlocksArray[i].allocation_bit_mask, 
			      free_chunk_num);
		    /* compute address of chunk */
		    p_mem = m_controlBlocksArray[i].p_first_chunk + 
			(free_chunk_num * m_controlBlocksArray[i].size);
		    break;
		}
	    }
	}

	if(free_chunk_num != NO_FREE_CHUNK) /* hooray! free chunk was found */
	{
	    break;
	}
    }
    
    /* this will happen if memory wasn't declared using 
       MEMORY_MGR_DeclareNeededMemory prior to calling MEMORY_MGR_malloc.
       Or if trying to create more chains than the STB's capabilities 
       (as defined in MS.CFG 
    */ 
    if(p_mem == NULL)
    {
	XDEBUG_ERR1_0("malloc failed. "
		      "memory should be declared before using malloc.");
       	MS_ASSERT_ZERO("malloc failed. memory wasn't declared."); 
	XERR_GO(XFALSE);
    }

#ifdef MEMORY_MGR_DEBUG    
    /* DEBUG tool - "painting" of memory */
    memset(p_mem, ALLOCATED_MEMORY, chunk_size);
#endif

    XDEBUG_TRACE3_1("malloc returned pointer: %p.\n", p_mem);

XDEBUG_EXIT_POINT:
    return p_mem;
} /* end of MEMORY_MGR_malloc */


/*===========================================================================*/
void MEMORY_MGR::free(_in_ void* ptr)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_free");
    
    int control_block_num = ILLEGAL_BLOCK_NUM;
    int i; /* iterating over control blocks */
    int chunk_num;
    MEMORY_CONTROL_BLOCK* p_block=NULL;

    /* Checking that MEMORY_MGR_Init and MEMORY_MGR_DeclarationsDone were called */
    MS_ASSERT(m_memoryMgrStatus == E_MEMORY_MGR_DECLARATIONS_DONE);
    MS_ASSERT(m_pBuffer != XNULL);

    XDEBUG_TRACE3_3("ptr to free: %p. m_pBuffer is: %p. m_neededBufferSize is: %lu.",
		    ptr, m_pBuffer, m_neededBufferSize);

    /* making sure trying to free a pointer that is in the correct range.
       [and not NULL]
       i.e. - was allocated using MEMORY_MGR_malloc */
    if (((char*)ptr < m_pBuffer) || ((char*)ptr > (m_pBuffer + m_neededBufferSize)))
    {
	
	XDEBUG_ERR1_1("free failed. trying to free pointer %p, which is either "
		      "NULL or wasn't allocated by memory manager", ptr);
	MS_ASSERT_ZERO("free failed.");
	XERR_GO(XFALSE);
    }
    
    /* looking for correct control block of ptr */
    for (i = 0; i < (m_numControlBlocks - 1) ; i++)
    {
	/* internal error, shouldn't happen */
	MS_ASSERT((m_controlBlocksArray[i].size > 0) &&
		      (m_controlBlocksArray[i].amount > 0));
	
	if (((char*)ptr >= m_controlBlocksArray[i].p_first_chunk) &&
	    ((char*)ptr < m_controlBlocksArray[i+1].p_first_chunk)) 
	{
	    /* correct block found */
	    control_block_num = i;
	}
    }
    
    /* if block wasn't found so far, then it's the last control block */
    if(control_block_num == ILLEGAL_BLOCK_NUM)
    {
	/* Additional check that the pointer is really in last control block */
	MS_ASSERT (((char*)ptr >= m_controlBlocksArray[m_numControlBlocks-1].p_first_chunk) &&
		       ((char*)ptr < (m_controlBlocksArray[m_numControlBlocks-1].p_first_chunk + 
			(m_controlBlocksArray[m_numControlBlocks-1].size *  
			 m_controlBlocksArray[m_numControlBlocks-1].amount))));

	control_block_num = m_numControlBlocks - 1; 
    }

    p_block = &m_controlBlocksArray[control_block_num];
    
    chunk_num = ((char*)ptr - p_block->p_first_chunk) / p_block->size;

    /* memory was malloced or already freed */
    if (! X_IS_BIT_SET(p_block->allocation_bit_mask, chunk_num))    
    {
	XDEBUG_ERR1_1("Trying to free pointer %p which was already freed", ptr);
	MS_ASSERT_ZERO("free failed. pointer was already freed");
	XERR_GO(XFALSE);
    }

#ifdef MEMORY_MGR_DEBUG
    /* DEBUG tool - "painting" of memory */
    memset(p_block->p_first_chunk + p_block->size * chunk_num, 
	   FREE_MEMORY, p_block->size); 
#endif

    /* marking memory as free (re-usable) */
    X_CLR_BIT(p_block->allocation_bit_mask, chunk_num);
    
XDEBUG_EXIT_POINT:
    return;
} /* end of MEMORY_MGR_free */


/*===========================================================================*/
void MEMORY_MGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_Term");

    /* Checking MEMORY_MGR_Init was called */
    MS_ASSERT(m_memoryMgrStatus != E_MEMORY_MGR_NOT_INITED);

    m_neededBufferSize = 0;
    m_numControlBlocks = 0;
    
    ClearControlBlocks();

    if (m_pBuffer != XNULL) 
    {
	XDEBUG_TRACE1_1("RELEASED starting address %p",	m_pBuffer); 
	MS_PORT_MEM_Free(m_pBuffer);
    }
    m_pBuffer = NULL;

    /* changing memory manager status */
    m_memoryMgrStatus = E_MEMORY_MGR_NOT_INITED;
    XDEBUG_TRACE3_0("Memory manager termination done");
    return;
} /* end of MEMORY_MGR_Term */


/*===========================================================================*/
void MEMORY_MGR::PrintMemory(void) {

    XDEBUG_DEFINE_FUNC_INFO_STATIC("MEMORY_MGR_PrintMemory");

    int i;
    int j;

    /* Checking MEMORY_MGR_Init was called */
    MS_ASSERT(m_memoryMgrStatus != E_MEMORY_MGR_NOT_INITED);

    /* global information */
    MS_PRINT(("Managed Memory:   "));

    if(m_pBuffer == XNULL)
    {
	MS_PRINT((" [NOT ALLOCATED YET]  "));
    }
    MS_PRINT(("{Total Size: %lu}\n", m_neededBufferSize));

    /* printing which chunk in which control blocks are allocated/free */
    for (i = 0; i < m_numControlBlocks; i++)
    {
        MS_PRINT(("control_block %d: chunks size - %lu, ", 
	       i, m_controlBlocksArray[i].size));
	MS_PRINT(("chunks num - %d, p_first_chunk - %p\n", 
	       m_controlBlocksArray[i].amount, m_controlBlocksArray[i].p_first_chunk));
			

	for (j = 0 ; j < m_controlBlocksArray[i].amount ; j++) 
	{
	    MS_PRINT(("   chunk %2d - ", j));
	    if(X_IS_BIT_SET(
		   m_controlBlocksArray[i].allocation_bit_mask, j)) 
	    {
		MS_PRINT(("allocated\n"));
	    }
	    else
	    {
		MS_PRINT(("free\n"));
	    }
	}
    }

    MS_PRINT(("End of Managed Memory\n"));   
    return;
} /* end of MEMORY_MGR_PrintMemory() */

/*---------------------------------------------------------------------------*/
/* creating a new control block at the end of the array */
void MEMORY_MGR::CreateNewControlBlock(_in_ XULONG 	 chunks_size,
				   _in_out_ int *p_chunks_to_allocate)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CreateNewControlBlock");

    /* sanity check */
    MS_ASSERT((chunks_size > 0) && (*p_chunks_to_allocate > 0));
    
    /* updating last Control Block to be holding chunks of chunks_size */
    m_controlBlocksArray[m_numControlBlocks].size = chunks_size;

    /* adding chunks to this control block */
    AddChunksToControlBlock(&m_controlBlocksArray[m_numControlBlocks],
			    p_chunks_to_allocate);

    m_numControlBlocks++; 
    XDEBUG_TRACE3_1("m_numControlBlocks incremented. now: %d\n", m_numControlBlocks);
    return;
}


/*---------------------------------------------------------------------------*/
/* add chunks to control block, until MAX_MEMORY_BLOCKS reached.
   chunks_to_allocate will hold the amount of chunks STILL needed to be allocated
*/
void MEMORY_MGR::AddChunksToControlBlock(_in_out_ MEMORY_CONTROL_BLOCK *p_block,
				     _in_out_ int *p_chunks_to_allocate)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AddChunksToControlBlock");

    int diff;
    /* sanity check: making sure it's an existing block */
    MS_ASSERT((p_block != XNULL) && (p_block->size != 0));
	
    /* adding chunks to control block */
    p_block->amount += *p_chunks_to_allocate;
    
    diff = p_block->amount - MAX_CHUNKS_PER_CONTROL_BLOCK;    
    if (diff  > 0)
    {  /*"overflow" - must pass chunk to anothercontrol block */
	p_block->amount = MAX_CHUNKS_PER_CONTROL_BLOCK;	    
	*p_chunks_to_allocate = diff;
    }
    else 
    { /* all memory chunks included in this control block */
	*p_chunks_to_allocate = 0;
	XDEBUG_TRACE3_0("new declaration don't need another block creation");
    }
    return;
}


/*---------------------------------------------------------------------------*/
/* return "size" rounded up to the nearest multiple of SYSTEM_ALIGNMENT */
void MEMORY_MGR::MakeMultipleOfAlignment(_in_ XULONG size, 
				     _out_ XULONG* p_aligned_size)
{
    if (IS_ALIGNED(size, SYSTEM_ALIGNMENT)) 
    {
	*p_aligned_size = size;
    }
    else 
    {
	*p_aligned_size = ((size / SYSTEM_ALIGNMENT) + 1) * SYSTEM_ALIGNMENT;
    }

    return;
}


/*---------------------------------------------------------------------------*/
/* init control block array with 0 values */
void MEMORY_MGR::ClearControlBlocks(void)
{
    int i;
    for (i = 0; i < MAX_MEMORY_BLOCKS; i++)
    {
        /* init control blocks array */
        m_controlBlocksArray[i].size = 0;
        m_controlBlocksArray[i].amount = 0;
        m_controlBlocksArray[i].allocation_bit_mask = 0;
        m_controlBlocksArray[i].p_first_chunk = NULL;
    }
    return;
} /* end of ClearControlBlocks */


/*---------------------------------------------------------------------------*/
#ifdef MEMORY_MGR_DEBUG
/* DEBUG tool for checking memory manager */
MS_STATUS MEMORY_MGR::Check_Memory_Manager_Control_Block(_in_ MEMORY_CONTROL_BLOCK* p_block)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Check_Memory_Manager_Control_Block");
    MS_STATUS ms_status = MS_STATUS_OK;

    int j; /* iterating over chunks */
    int i; /* iterating over chunk's bytes */
    char* p_chunk;
    char paint;

    /* iterating over chunks in the control block */
    for (j = 0 ; j < p_block->amount ; j++)
    {
	p_chunk = p_block->p_first_chunk + (j * p_block->size);

	/* checking syncronization between control block and
	   memory (using "paint") */
	if(! X_IS_BIT_SET(p_block->allocation_bit_mask, j))
	{
	    paint = (char)FREE_MEMORY;
	}
	else
	{
	    paint = (char)ALLOCATED_MEMORY;
	}
	/* iterating over all the chunk's bytes */
	for(i = 0; i < p_block->size; i++)
	{
	    if(*(p_chunk + i) != paint)
	    {
		XDEBUG_ERR1_3("in block (%p), chunk size [%d], chunk num [%d]\n",
				p_block, p_block->size, j);
		XDEBUG_TRACE1_2("expected <%x> found <%x>\n", paint, *(p_chunk + i));
		MS_ASSERT_ZERO("Inconsistency in Memory was Found !!!");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
	}
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of Check_Memory_Manager_Control_Block */
#endif /* end of "#ifdef MEMORY_MGR_DEBUG" */


/*===========================================================================*/
#ifdef MEMORY_MGR_DEBUG
/* DEBUG tool for checking memory manager */
MS_STATUS MEMORY_MGR::Check_Memory_Manager_Consistency(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("Check_Memory_Manager_Consistency");
    MS_STATUS ms_status = MS_STATUS_OK;
    
    int i; /* iterating over control blocks */
    XULONG last_block;

    if(m_pBuffer == XNULL)
    {
	XDEBUG_TRACE1_0("Memory Not yet allocated");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    last_block = (XULONG)m_controlBlocksArray[m_numControlBlocks-1].p_first_chunk +
		    (m_controlBlocksArray[m_numControlBlocks-1].size *
		     m_controlBlocksArray[m_numControlBlocks-1].amount);
    
    XDEBUG_TRACE2_3("malloc-ed buffer: start: %p, size: %lu, end address: %p.\n",
		    m_pBuffer, m_neededBufferSize, m_pBuffer + m_neededBufferSize);
    XDEBUG_TRACE2_2("chunks: start of first chunk %p, end of last chunk: %p.\n",
		    m_controlBlocksArray[0].p_first_chunk, last_block);

    MS_ASSERT((last_block >= (XULONG)(m_pBuffer + m_neededBufferSize - SYSTEM_ALIGNMENT)) ||
		  (last_block <= (XULONG)(m_pBuffer + m_neededBufferSize)));


    /* iterating over control block */
    for (i = 0 ; i < MAX_MEMORY_BLOCKS ; i++)
    {

	if (i < m_numControlBlocks)
	    Check_Memory_Manager_Control_Block(&m_controlBlocksArray[i]);
	else {
	    MS_ASSERT(m_controlBlocksArray[i].size == 0);
	    MS_ASSERT(m_controlBlocksArray[i].amount == 0);
	    MS_ASSERT(m_controlBlocksArray[i].p_first_chunk == 0);
	    MS_ASSERT(m_controlBlocksArray[i].allocation_bit_mask == 0);
	}	
	XDEBUG_TRACE2_1("Block %d: ok.",i);
    }
        
XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of Check_Memory_Manager_Consistency */
#endif /* end of "#ifdef MEMORY_MGR_DEBUG" */
