/*****************************************************************************\
  Copyright (c) 2019 Synamedia. All rights reserved.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Secure Buffer Manager. Manages items in a Queue with virtual buffer

  ===========================================================================

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
/* project include files */


extern "C"
{
#include "ms_xdebug.h"
#include "ms_types.h"
}
#include "ms_utils.hpp"
#include "secure_buffer_mgr.hpp"

#include <contiguousmemory.h>
#include "cmmapper.h"
#include <sys/mman.h>

#include "ioctl_debug.h"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_SECURE_BUFFER_MGR_FILE_ID, "SECURE_BUFFER_MGR");


SECURE_BUFFER_MGR::SECURE_BUFFER_MGR()
{
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR");

    p_head = p_tail = NULL;
    no_of_elements = 0;
    XDEBUG_TRACE1_1("SECURE_BUFFER_MGR create: no_of_elements=%d",no_of_elements);
}

void SECURE_BUFFER_MGR::Free_Internal_Buffers(XULONG from)
{
    /*  delete only those packets after "from" bytes. */

    PACKET_DESC *p_tmp,*p_prev,*p_curr;
    /* loop through the list of packets and identify the 'from' packet to start deletion till end of Queue */
    for(p_curr = p_head,p_prev=p_head; (p_curr!= NULL) && (from >= (p_curr->es_data_size + p_curr->pes_header_size)); p_curr=p_curr->next) {
        from = from - (p_curr->es_data_size+p_curr->pes_header_size);
        p_prev = p_curr;
    }

    /* loop "from" packet till end packet of Queue and delete packets */
    while(p_curr != NULL)
    {
        p_tmp = p_curr->next;
        DestroyRegion(p_curr);
        free(p_curr->pes_header);
        free(p_curr);
        p_curr = p_tmp;
        no_of_elements--;
    }

    /*
    1. reset p_head & p_tail  to NULL when # of elements in Queue  = 0
    2. set p_tail to packet prior to "from" bytes.
    */
    if(no_of_elements == 0) {
        p_tail = p_head = NULL;
    } else {
        p_prev->next = NULL;
        p_tail = p_prev;
    }
}

SECURE_BUFFER_MGR::~SECURE_BUFFER_MGR() {
    /* free all handles in Queue */
    Free_Internal_Buffers(0);
    no_of_elements=0;
    p_head = p_tail = NULL;
}


MS_STATUS SECURE_BUFFER_MGR::Enqueue(PACKET_DESC *packet_desc){
    MS_STATUS ms_status = MS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::Enqueue");
    /* Ignoring Q full case:
    As Q is formed using linked list & it has no limit on number of items,
    so ignoring check for Q full case */
    if(p_tail == NULL) {
        p_tail = packet_desc;
        p_tail->next = NULL;
        p_head = p_tail;
    } else {
        p_tail->next = packet_desc;
        p_tail = p_tail->next;
        p_tail->next = NULL;
    }

    no_of_elements++;
    XDEBUG_TRACE1_4("Enqueue: no_of_elements=%d,packet_desc =0x%x,es_data_handle=0x%x,pes_header=0x%x",
    no_of_elements,packet_desc,packet_desc->es_data_handle,packet_desc->pes_header);
    return ms_status;
}

PACKET_DESC* SECURE_BUFFER_MGR::GetFirstElement() {
    PACKET_DESC *firstElement;
    if(p_head == NULL) { /* Q empty case */
        firstElement = NULL;
    } else {
        firstElement = p_head;
    }
    return firstElement;
}
PACKET_DESC* SECURE_BUFFER_MGR::Dequeue() {
    PACKET_DESC *p_packet;
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::Dequeue");
    if(p_head == NULL) { /* Q empty case */
        p_packet = NULL;
    } else if(p_head == p_tail ){ /* Head & Tail points to same element */
        p_packet = p_head;
        p_head = p_head->next;
        p_tail = p_head;
        no_of_elements--;
    } else { /* Head & Tail points to different element */
        p_packet = p_head;
        p_head = p_head->next;
        no_of_elements--;
    }
    XDEBUG_TRACE1_4("Dequeue: no_of_elements=%d, to remove=0x%x,es_data_handle=0x%x,pes_header=0x%x",
                                  no_of_elements,p_packet,p_packet->es_data_handle,p_packet->pes_header);

    return p_packet;
}

bool SECURE_BUFFER_MGR::isQueueEmpty() {
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::isQueueEmpty");

    bool is_queue_empty = false;
    if(p_head == NULL) {
       is_queue_empty = true;
    }
    XDEBUG_TRACE1_1("isQueueEmpty: temp=%d",is_queue_empty);

    return is_queue_empty;
}

void SECURE_BUFFER_MGR::Empty(XULONG from) {
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::Empty");
    XDEBUG_TRACE1_0("SECURE_BUFFER_MGR::Empty");

    BUFFER_MGR::Empty();
    Free_Internal_Buffers(from);
}


/* Method's Overriden  */

char* SECURE_BUFFER_MGR::GetStartAddress()
{
    return NULL;
}

char* SECURE_BUFFER_MGR::GetDataStartAddress()
{
    /* this method is over-riden because
    1. we are using AdvanceReadPointers from base class which does update of m_p_data_start
    2. also AdvanceReadPointers cant be over-riden here, as m_size(private member) used in AdvanceReadPointers
    cant be updated from derived class/neither it has a base class method to update
    3. Owing to 1 & 2 , keeping m_p_data_start to NULL, explicitly overwrittent this method */
    return NULL;
}


void SECURE_BUFFER_MGR::GetWritePointers(	 XULONG      *p_number_of_bytes,
                                  char        **p_p_address,
                                  XULONG      *p_number_of_bytes_aux,
                                  char        **p_p_address_aux)
{
         /* update only p_number_of_bytes to denote free space available */
        *p_number_of_bytes = GetCapacity() - GetSize();
        *p_p_address = 0;
        *p_number_of_bytes_aux = 0u;
        *p_p_address_aux = 0;
}

MS_STATUS SECURE_BUFFER_MGR::GetReadPointers(
                                      XULONG     size,
                                      XULONG     from,
                                      char       **p_p_where,
                                      XULONG     *p_amount,
                                      char       **p_p_where_aux,
                                      XULONG     *p_amount_aux)
{
    MS_STATUS ms_status = MS_STATUS_OK;
    PACKET_DESC    *p_tmp;
    XULONG packetCount =0 ;

    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::GetReadPointers");

    /*
    input:
    size - how many bytes to read (Note: size = addition of number of whole packets)
    from - from where to start reading
    output:
    p_p_where - pointer to packet list
    p_amount - no of packets
    */
    /* make sure there's data */
    if ((size+from) > GetSize())
    {
        XDEBUG_TRACE1_0("SECURE_BUFFER_MGR::GetReadPointers: request is more than available size");
        return MS_STATUS_ERROR;
    }

    /* loop through the list of packets and identify the start of packet to be sent along */
    for(p_tmp = p_head; (p_tmp!= NULL) && (from >= (p_tmp->es_data_size + p_tmp->pes_header_size)); p_tmp=p_tmp->next) {
        from = from - (p_tmp->es_data_size+p_tmp->pes_header_size);
    }
    /* p_p_where = pointer to frame structure from where data is pushed to destination */
    *p_p_where = (char *)p_tmp;

    /* loop through the list and identify count of frames to be sent along */
    for(; (p_tmp!=NULL) && (size >=  (p_tmp->es_data_size+p_tmp->pes_header_size));p_tmp=p_tmp->next) {
        size = size - (p_tmp->es_data_size+p_tmp->pes_header_size);
        packetCount++;
    }
    /* p_amount = no of frames to send to destination*/
    *p_amount = packetCount;

    *p_amount_aux = 0u;
    *p_p_where_aux = 0;

XDEBUG_EXIT_POINT:
    return ms_status;
}

XULONG SECURE_BUFFER_MGR::PadBufferToQuantumSize(
    _in_ int          quantum ,
    _in_ uint32_t intial_padding_bytes){
     /* Padding is not used with Frame based data handling */
     return (XULONG)0;
}

void SECURE_BUFFER_MGR::Print()
{
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::Print");
    BUFFER_MGR::Print();
    XDEBUG_TRACE1_3("p_head %p and p_tail %p, no_of_elements %d",
                 p_head,
                 p_tail,
                 no_of_elements);
}

#define ALIGN_4K (0xFFFU)
#define SUBSAMPLE_ALIGN_4K(size)    ((uint32_t)size)

/*===========================================================================*/
MS_STATUS SECURE_BUFFER_MGR::DestroyRegion(PACKET_DESC* packet_desc)
{
    XDEBUG_DEFINE_FUNC_INFO("SECURE_BUFFER_MGR::DestroyRegion");
    MS_STATUS ms_status = MS_STATUS_OK;
    int32_t status = -1;

    if(NULL != packet_desc)
    {
        /* Subtitle always uses heap memory */
        if (packet_desc->stream_id == 0xBD ) /* 0xBD = SUBTITLES_STREAM_ID  */
        {
            if (packet_desc->es_data_handle != NULL)
            {
                /* Subtitle comes from Heap memory, instead of Driver Secure memory */
                free(packet_desc->es_data_handle);
                status = 0;
            }
        }
        else
        {
            /* close cm mapper device */
            if(MAP_FAILED != packet_desc->es_data_handle)
            {
                status = munmap(packet_desc->es_data_handle, (size_t)SUBSAMPLE_ALIGN_4K(packet_desc->es_data_size));

                if (status == -1 )
                    XDEBUG_ERR1_2("DestroyRegion munmap handle  = 0x%x & return status = %d",packet_desc->es_data_handle, status );

            }

            if(-1 != packet_desc->contig_region.mapper_fd)
            {
                close(packet_desc->contig_region.mapper_fd);
            }

            /* Destroy memory region in CM */
            if(-1 != packet_desc->contig_region.secure_cm_fd)
            {
                status = MS_ioctl(packet_desc->contig_region.secure_cm_fd, CONTIGUOUS_MEMORY_DESTROY_REGION, &packet_desc->contig_region.region_id);

                if (status == -1 )
                    XDEBUG_ERR1_2("DestroyRegion region id = %d & return status = %d",packet_desc->contig_region.region_id, status);
            }
        }

    }
    return ((status == 0) ? MS_STATUS_OK : MS_STATUS_ERROR);
}

