/*****************************************************************************\
  Copyright (C) 2014  : Cisco Systems Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in Cisco Systems Ltd. without whose
  prior written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: HTTP Header Buffer Manager module implementation.
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
extern "C"{
#include "ms_types.h"
#include "ms_xdebug.h" /* for debug messages */
#include "ms_utils.hpp"
#include "ms_port.h" /* for MS_PRINT */
#include "ms_port_mem.h"
#include "config_mgr.h"
}
#include "memory_mgr.hpp" /* For declaring and allocating memory at bootup */
#include "http_net_layer.hpp" /* For HEADER size */
#include "http_header_buffer_mgr.hpp"

using namespace MSCPP;

BUFFER_CONTROL_BLOCK HTTP_HEADER_BUFFER_MGR::m_controlBlocksArray[E_HTTP_HEADER_BUFFER_TYPE_LAST];
void*                HTTP_HEADER_BUFFER_MGR::m_mem_chunk_protect_sem;

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_HTTP_HEADER_BUFFER_MGR_FILE_ID, "HTTP_HEADER_BUFFER_MGR");
/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS HTTP_HEADER_BUFFER_MGR::DeclareNeededMemory(void) 
{ 
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::DeclareNeededMemory");
    MS_STATUS ms_status = MS_STATUS_OK;
    XLONG MaxTranscodePlaybacksToNetwork = 0;
    int block_type_index;

    /* Read NumberOfTranscoding connections */
#ifdef ENABLE_STREAM_TO_NETWORK
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxTranscodePlaybacksToNetwork",
                                               &MaxTranscodePlaybacksToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
#endif
    m_controlBlocksArray[E_HTTP_HEADER_BUFFER_WITH_LICENSE].num_chunks = MaxTranscodePlaybacksToNetwork;
    m_controlBlocksArray[E_HTTP_HEADER_BUFFER_WITH_LICENSE].size = MAX_HTTP_REQUEST_LENGTH;

    /* Read number of NETWORK threads */
   /* Currently we do not allocate small buffers which are frequently used for each chunk
      from this module. HTTP_NET_LAYER will allocate them either in stack or as member.
      If we need a buffer used by any network thread later, we need to set num_chunks based
      on THREAD_PARAMS_ResolveNumberOfThreadsInPool(E_THREAD_POOL_TYPE_NETWORK) */
    m_controlBlocksArray[E_HTTP_HEADER_BUFFER_WITHOUT_LICENSE].num_chunks = 0U;
    m_controlBlocksArray[E_HTTP_HEADER_BUFFER_WITHOUT_LICENSE].size = MAX_HTTP_REQUEST_LENGTH_WITHOUT_DRM_LICENSE;

    for(block_type_index = 0; block_type_index < E_HTTP_HEADER_BUFFER_TYPE_LAST; block_type_index++)
    {
        m_controlBlocksArray[block_type_index].header_buffer_chunks = NULL;
        XDEBUG_TRACE1_3("Declaring %u http header buffers of type %u and size %u",
        m_controlBlocksArray[block_type_index].num_chunks, block_type_index,
        m_controlBlocksArray[block_type_index].size);

        if(m_controlBlocksArray[block_type_index].num_chunks > 0)
        {
            ms_status = MEMORY_MGR::DeclareNeededMemory((sizeof(HEADER_BUFFER_CHUNK) *
                m_controlBlocksArray[block_type_index].num_chunks), 1);
            MS_XERR_AB(ms_status == MS_STATUS_OK);

            ms_status = MEMORY_MGR::DeclareNeededMemory(m_controlBlocksArray[block_type_index].size,
                m_controlBlocksArray[block_type_index].num_chunks);
            MS_XERR_AB(ms_status == MS_STATUS_OK);
        }
    }

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of HTTP_HEADER_BUFFER_MGR::DeclareNeededMemory */

/*===========================================================================*/
MS_STATUS HTTP_HEADER_BUFFER_MGR::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::Init");
    MS_STATUS ms_status = MS_STATUS_OK;
    int block_type_index;
    int chunk_index;

    /* Create unlocked semaphore */
    MS_PORT_CreateSemaphore(&HTTP_HEADER_BUFFER_MGR::m_mem_chunk_protect_sem, 1);

    /* Allocate memory for all required chunks */
    for(block_type_index = 0; block_type_index < E_HTTP_HEADER_BUFFER_TYPE_LAST; block_type_index++)
    {
        XDEBUG_TRACE1_3("Allocating %u http header buffers of type %u and size %u",
        m_controlBlocksArray[block_type_index].num_chunks, block_type_index,
        m_controlBlocksArray[block_type_index].size);

        if(m_controlBlocksArray[block_type_index].num_chunks > 0)
        {
            m_controlBlocksArray[block_type_index].header_buffer_chunks =
            (HEADER_BUFFER_CHUNK*)MEMORY_MGR::malloc(sizeof(HEADER_BUFFER_CHUNK) * m_controlBlocksArray[block_type_index].num_chunks);
            MS_XERR_AB(XNULL != m_controlBlocksArray[block_type_index].header_buffer_chunks);

            for (chunk_index = 0; chunk_index < m_controlBlocksArray[block_type_index].num_chunks; chunk_index++)
            {
                m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].is_allocated = XFALSE;
                m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].p_chunk_addr =
                                              (char*)MEMORY_MGR::malloc(m_controlBlocksArray[block_type_index].size);
                MS_XERR_AB(XNULL != m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].p_chunk_addr);
            }
        }
    }

    XDEBUG_TRACE1_0("HTTP_HEADER_BUFFER_MGR initiated\n");
XDEBUG_EXIT_POINT:
    if(MS_STATUS_OK != ms_status)
    {
        XDEBUG_ERR1_0("HTTP_HEADER_BUFFER_MGR::Init failed");
        /* Free all allocated memory */
        FreeAllocatedMemory();
    }
    return ms_status;
} /* end of HTTP_HEADER_BUFFER_MGR::Init */

/*===========================================================================*/
MS_STATUS HTTP_HEADER_BUFFER_MGR::AllocBuffer(_in_ HTTP_HEADER_BUFFER_TYPE header_buffer_type, 
                                                _out_ char** p_addr,
                                                _out_ unsigned int* allocated_buffer_size)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::allocBuffer");

    MS_STATUS ms_status = MS_STATUS_OK;
    int chunk_index; /* iterating over chunks in the buffer control block */
    int free_chunk_index = -1;

    /* Check that a valid buffer type is used */
    MS_XERR_AB((header_buffer_type >= E_HTTP_HEADER_BUFFER_WITH_LICENSE) &&
                (header_buffer_type < E_HTTP_HEADER_BUFFER_TYPE_LAST));

    *p_addr = NULL;

    /* lock semaphore */
    MS_PORT_AcquireSemaphore(HTTP_HEADER_BUFFER_MGR::m_mem_chunk_protect_sem);
    for (chunk_index = 0; chunk_index < m_controlBlocksArray[header_buffer_type].num_chunks; chunk_index++)
    {
        /* If a free chunk is found, lock access to single thread, recheck and allocate the buffer */
        if(m_controlBlocksArray[header_buffer_type].header_buffer_chunks[chunk_index].is_allocated == XFALSE)
        {
            m_controlBlocksArray[header_buffer_type].header_buffer_chunks[chunk_index].is_allocated = XTRUE;
            free_chunk_index = chunk_index;
            break;
        }
    }
    /* unlock semaphore */
    MS_PORT_ReleaseSemaphore(HTTP_HEADER_BUFFER_MGR::m_mem_chunk_protect_sem);

    if(free_chunk_index != -1)
    {
        *p_addr = m_controlBlocksArray[header_buffer_type].header_buffer_chunks[free_chunk_index].p_chunk_addr;
        *allocated_buffer_size = m_controlBlocksArray[header_buffer_type].size;
        XDEBUG_TRACE2_3("AllocBuffer returning pointer:%p of type:%u index:%u", *p_addr, header_buffer_type, free_chunk_index);
    }
    else
    {
        /* this will happen if enough memory was not declared and allocated at bootup
           or if there is a leak in memory
        */
        ms_status = MS_STATUS_NO_MEMORY;
        XDEBUG_ERR1_1("Not able to find a free chunk of buffer type %u", header_buffer_type);
        /* Display allocated memory in case of error */
        PrintMemory();
        MS_ASSERT_ZERO("AllocBuffer failed. Either enough memory not declared or there is a leak");
        XERR_GO(XFALSE);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of HTTP_HEADER_BUFFER_MGR::AllocBuffer */


/*===========================================================================*/
MS_STATUS HTTP_HEADER_BUFFER_MGR::FreeBuffer(_in_ HTTP_HEADER_BUFFER_TYPE header_buffer_type, _in_ char* p_addr)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::freeBuffer");
    MS_STATUS ms_status = MS_STATUS_OK;
    int chunk_index; /* iterating over chunks in the buffer control block */

    XDEBUG_TRACE2_2("FreeBuffer type:%u, pointer:%p", header_buffer_type, p_addr);

    for (chunk_index = 0; chunk_index < m_controlBlocksArray[header_buffer_type].num_chunks; chunk_index++)
    {
        if(m_controlBlocksArray[header_buffer_type].header_buffer_chunks[chunk_index].p_chunk_addr == p_addr)
        {
            /* Free the buffer */
            m_controlBlocksArray[header_buffer_type].header_buffer_chunks[chunk_index].is_allocated = XFALSE;
            break;
        }
    }

    if(chunk_index == m_controlBlocksArray[header_buffer_type].num_chunks)
    {
        ms_status = MS_STATUS_ERROR;
        XDEBUG_ERR1_1("Not able to find the block. Was this memory (%p) allocated from HTTP_HEADER_BUFFER_MGR?", p_addr);
        MS_ASSERT_ZERO("FreeBuffer failed");
        XERR_GO(XFALSE);
    }

XDEBUG_EXIT_POINT:
    return ms_status;
} /* end of HTTP_HEADER_BUFFER_MGR::FreeBuffer */

/*===========================================================================*/
void HTTP_HEADER_BUFFER_MGR::FreeAllocatedMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::FreeAllocatedMemory");
    int block_type_index;
    int chunk_index;

    for(block_type_index = 0; block_type_index < E_HTTP_HEADER_BUFFER_TYPE_LAST; block_type_index++)
    {
        if(XNULL != m_controlBlocksArray[block_type_index].header_buffer_chunks)
        {
            for(chunk_index = 0; chunk_index < m_controlBlocksArray[block_type_index].num_chunks; chunk_index++)
            {
                if(XNULL != m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].p_chunk_addr)
                {
                    MEMORY_MGR::free(m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].p_chunk_addr);
                }
            }
            MEMORY_MGR::free(m_controlBlocksArray[block_type_index].header_buffer_chunks);
        }
    }

    return;
} /* HTTP_HEADER_BUFFER_MGR::FreeAllocatedMemory */

/*===========================================================================*/
void HTTP_HEADER_BUFFER_MGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::Term");

    /* Free all allocated memory */
    FreeAllocatedMemory();
    MS_PORT_DestroySemaphore(HTTP_HEADER_BUFFER_MGR::m_mem_chunk_protect_sem);

    XDEBUG_TRACE3_0("HTTP Header Buffer Mgr termination done");
    return;
} /* end of HTTP_HEADER_BUFFER_MGR::Term */


/*===========================================================================*/
void HTTP_HEADER_BUFFER_MGR::PrintMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HTTP_HEADER_BUFFER_MGR::PrintMemory");
    int block_type_index;
    int chunk_index;

    /* Display allocation information */
    for(block_type_index = 0; block_type_index < E_HTTP_HEADER_BUFFER_TYPE_LAST; block_type_index++)
    {
        if(XNULL != m_controlBlocksArray[block_type_index].header_buffer_chunks)
        {
            for(chunk_index = 0; chunk_index < m_controlBlocksArray[block_type_index].num_chunks; chunk_index++)
            {
                XDEBUG_WARN1_4("Type: %u, Index: %u, Pointer: %p, is_allocated: %u", block_type_index, chunk_index,
                    m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].p_chunk_addr,
                    m_controlBlocksArray[block_type_index].header_buffer_chunks[chunk_index].is_allocated);
            }
        }
    }

    return;
} /* end of HTTP_HEADER_BUFFER_MGR::PrintMemory */

