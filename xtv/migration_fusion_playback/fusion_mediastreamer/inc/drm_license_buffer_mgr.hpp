/*****************************************************************************\
  Copyright (C) 2014  : Cisco Systems Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in Cisco Systems Ltd. without whose
  prior written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: DRM_LICENSE_BUFFER_MGR H file.
  This module manages a pool of Buffers capable of holding DRM licenses
  Currently DRM_PUSH_FILTER uses this to request for license buffers
  It declares all needed memory through DRM_LICENSE_BUFFER_MGR::DeclareMemory
    a) It declares buffer capable of holding license equal to the 
       number of Transcoding connections
  
  Clients of DRM_LICENSE_BUFFER_MGR needs to call AllocBuffer to allocate
  a license buffer and FreeBuffer to free previously allocated buffer
  Currently this module just wraps MEMORY_MGR for allocation and de-allocation
  AllocBuffer and freeBuffer should be called from EVENT_MGR_THREAD
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
 
\*****************************************************************************/

#ifndef DRM_LICENSE_BUFFER_MGR_HPP
#define DRM_LICENSE_BUFFER_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include <string.h> /* for painting the memory (memset) */

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
namespace MSCPP
{

class DRM_LICENSE_BUFFER_MGR
{
public:

/***************************************************************************** \
    \Functions prototypes
\*****************************************************************************/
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
    static MS_STATUS AllocBuffer(_out_ char** p_addr,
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
    static void FreeBuffer(_in_ char* p_addr);
/*!<
  \Description: Frees a memory chunk which was previously allocated using
  HTTP_HEADER_BUFFER_MGR_AllocBuffer.
  \Parameters:
    \- header_buffer_type: Type of buffer to be freed
    \- p_addr: pointer to the memory unit to be freed
  \Temporal Properties: Synchronous, Immediate 
\*===========================================================================*/

    private:

/***************************************************************************** \
  \Variables
\*****************************************************************************/

/***************************************************************************** \
\Functions prototypes
\*****************************************************************************/

}; /* class  */
};
#endif /* DRM_LICENSE_BUFFER_MGR_HPP */ 
