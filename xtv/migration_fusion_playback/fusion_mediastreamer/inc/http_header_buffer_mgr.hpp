/*****************************************************************************\
  Copyright (C) 2014  : Cisco Systems Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in Cisco Systems Ltd. without whose
  prior written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: HTTP HEADER BUFFER MANAGER H file.
  This module manages a pool of HTTP Header Buffers to be used by HTTP_NET_LAYER
  It declares all needed memory through HTTP_HEADER_BUFFER_MGR::DeclareMemory
    a) It declares buffer capable of holding license equal to the 
       number of Transcoding connections
    b) It declares small buffers not capable of holding license
       equal to the number of Network threads allocated by Network Pool
  All declared memory is allocate statically from HTTP_HEADER_BUFFER_MGR::Init
  which should be called from EVENT_MGR_THREAD
  
  Clients of HTTP_HEADER_BUFFER needs to call AllocBuffer to allocate
  a buffer and FreeBuffer to free previous allocated buffer
  AllocBuffer and freeBuffer should be called from NETWORK_THREAD's
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef HTTP_HEADER_BUFFER_MGR_HPP
#define HTTP_HEADER_BUFFER_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for painting the memory (memset) */

/* project include files */

/***************************************************************************** \
  \Definitions
\*****************************************************************************/

typedef struct _HEADER_BUFFER_CHUNK {
/* Boolean variable determining whether or not this chunk is allocated. This variable should be 
   protected against multiple threads reading and updating it */
    XBOOL is_allocated;
/* pointer to the buffer allocated for this chunk */
    char* p_chunk_addr;
} HEADER_BUFFER_CHUNK;

/* Buffer control block - contain memory allocation info for all chunks of same size */
typedef struct _BUFFER_CONTROL_BLOCK {
/* size of each allocated chunk in this buffer block */
    XULONG size;
/* number of chunks allocated in this control block */
    int num_chunks;
/* Array of pointer and allocation data for each chunk of this control block */
    HEADER_BUFFER_CHUNK *header_buffer_chunks;
} BUFFER_CONTROL_BLOCK;

/* Different types of buffers allocated by this module */
typedef enum _BUFFER_TYPE
{
    E_HTTP_HEADER_BUFFER_WITH_LICENSE = 0,
    E_HTTP_HEADER_BUFFER_WITHOUT_LICENSE = 1,
    E_HTTP_HEADER_BUFFER_TYPE_LAST = 2
} HTTP_HEADER_BUFFER_TYPE;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
namespace MSCPP
{

class HTTP_HEADER_BUFFER_MGR
{
public:

/***************************************************************************** \
    \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
    static MS_STATUS Init(void);
/*!<
  \Description: Initializes the HTTP Header Buffer Manager. Should be called
  from EVENT_MGR_THREAD and after HTTP_HEADER_BUFFER_MGR::DeclareNeededMemory is called
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error 
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS DeclareNeededMemory(void);
/*!<
  \Description: Declares the needed memory at bootup with MEMORY_MGR. Should
  be called before MEMORY_MGR::DeclarationsDone is called
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error (e.g. - MS_STATUS_NO_MEMORY 
  if maximum was reached in MEMORY_MGR )
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS AllocBuffer(_in_ HTTP_HEADER_BUFFER_TYPE header_buffer_type, _out_ char** p_addr,
                                   _out_ unsigned int* allocated_buffer_size);
/*!<
  \Description: returns pointer and size of a previously allocated buffer
  of type header_buffer_type
  Should be called from the pool of NETWORK_THREAD's
  \Parameters:
    \- header_buffer_type: Type of buffer that needs to be allocated
    \- p_addr: pointer to the allocated memory
    \- allocated_buffer_size: size of the allocated buffer
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error (e.g. - MS_STATUS_NO_MEMORY 
  if not enough memory is available in the pool of buffers)
\*===========================================================================*/

/*===========================================================================*/
    static MS_STATUS FreeBuffer(_in_ HTTP_HEADER_BUFFER_TYPE header_buffer_type, _in_ char* p_addr);
/*!<
  \Description: Frees a memory chunk which was previously allocated using
  HTTP_HEADER_BUFFER_MGR_AllocBuffer.
  \Parameters:
    \- header_buffer_type: Type of buffer to be freed
    \- p_addr: pointer to the memory unit to be freed
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

/*===========================================================================*/
    static void Term(void);
/*!<
  \Description: Terminates the HTTP header buffer manger.
  All previously allocated memory is freed.
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

/*===========================================================================*/
    static void PrintMemory(void);
/*!<
  \Description: displays info about memory managed by HTTP_HEADER_BUFFER_MGR
  HTTP_HEADER_BUFFER_MGR_Init should have been called
  \Temporal Properties: Synchronous, Immediate
\*===========================================================================*/

    private:

/***************************************************************************** \
  \Variables
\*****************************************************************************/

/* Array of buffer control blocks */
    static BUFFER_CONTROL_BLOCK m_controlBlocksArray[E_HTTP_HEADER_BUFFER_TYPE_LAST];

/* Semaphore to protect Buffer being allocated from multiple threads */
    static void                *m_mem_chunk_protect_sem;

/***************************************************************************** \
\Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
    static void FreeAllocatedMemory(void);
/*!<
  \Description: Frees the memory allocated by Init in case of failure or Term
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

}; /* class  */
};
#endif /* HTTP_HEADER_BUFFER_MGR_HPP */ 
