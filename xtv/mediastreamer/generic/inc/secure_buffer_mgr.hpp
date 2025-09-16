/*****************************************************************************\
  Copyright (c) 2019 Synamedia. All rights reserved.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Secure Buffer Manager
  \Description: Manages items in a Queue with virtual buffer
  ===========================================================================

\*****************************************************************************/

#ifndef SECURE_BUFFER_MGR_HPP
#define SECURE_BUFFER_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#ifdef __cplusplus
extern "C"
{
#endif
#include "ms_port.h"
#ifdef __cplusplus
}
#endif
#include "buffer_mgr.hpp"

/*****************************************************************************\
  \Definitions

\*****************************************************************************/


#ifdef __cplusplus
namespace MSCPP {

class SECURE_BUFFER_MGR: public BUFFER_MGR
{

public:
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/*!<
  \Description: Constructs the QUEUE.
  \Parameters: None
  \Returns: None
\*===========================================================================*/
SECURE_BUFFER_MGR();

/*===========================================================================*/
/*!<
  \Description: Destructs the QUEUE
  \Parameters: None
  \Returns: None
\*===========================================================================*/
~SECURE_BUFFER_MGR();

/* Queue manager */
/*===========================================================================*/
/*!<
  \Description: Enqueue the stream packets
  \Parameters:
    \- [in] packet_desc : Descriptor holding a stream's packet information 
  \Returns: MS_STATUS_OK
\*===========================================================================*/
MS_STATUS Enqueue(PACKET_DESC *packet_desc);

/*===========================================================================*/
/*!<
  \Description: Dequeue the stream packets by removing packet from Queue
  \Parameters: None
  \Returns: pointer to PACKET_DESC , NULL
\*===========================================================================*/
PACKET_DESC* Dequeue();

/*===========================================================================*/
/*!<
  \Description: Get the first Packet from Queue without removing it from Queue.
  \Parameters: None
  \Returns: pointer to the PACKET_DESC from begining of Queue, NULL
\*===========================================================================*/
PACKET_DESC* GetFirstElement();

/*===========================================================================*/
/*!<
  \Description: Check the Queue Empty state
  \Parameters: None
  \Returns: true, false
\*===========================================================================*/
bool isQueueEmpty();

/*===========================================================================*/
/*!<
  \Description: Discard packets from queue from position
  \Parameters: 
    \- [in] from :  Position from where to discard packets from the queue
  \Returns: None
\*===========================================================================*/
void Empty(XULONG from);

/*===========================================================================*/
/*!<
  \Description: Releases memory associated with packets from Queue 
  \Parameters: 
    \- [in] packet_desc : packets information to act upon
  \Returns: MS_STATUS_OK,MS_STATUS_ERROR
\*===========================================================================*/
MS_STATUS DestroyRegion(PACKET_DESC* packet_desc);

/* overriden methods - Virtual buffer */
char* GetStartAddress();
char* GetDataStartAddress();
void GetWritePointers(XULONG      *p_number_of_bytes,
                                        char        **p_p_address,
                                        XULONG      *p_number_of_bytes_aux,
                                        char        **p_p_address_aux);
MS_STATUS GetReadPointers(
                                      XULONG     size,
                                      XULONG     from,
                                      char       **p_p_where,
                                      XULONG     *p_amount,
                                      char       **p_p_where_aux,
                                      XULONG     *p_amount_aux);
XULONG PadBufferToQuantumSize(
    _in_ int          quantum ,
    _in_ uint32_t intial_padding_bytes);
void Print();

private:
PACKET_DESC    *p_head; /* Queue - head pointer */
PACKET_DESC    *p_tail; /* Queue - tail pointer */
XULONG    no_of_elements; /* Queue - total no of elements in it */
/*===========================================================================*/
void Free_Internal_Buffers(XULONG from); 
/*!<
  \Description: Queue internal function to free memory allocated by its elements 
  \Parameters: 
    \- [in] from : Position from where to discard packets from the queue
  \Returns: None
\*===========================================================================*/
};
};
#endif
#endif /* SECURE_BUFFER_MGR_HPP */
