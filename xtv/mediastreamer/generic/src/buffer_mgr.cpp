/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details:
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $ 
  
\****************************************************************************/

/* #define XDEBUG_CONFIG_COMPILE_LEVEL 7  */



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
#include "buffer_mgr.hpp" 


using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_BUFFER_MGR_FILE_ID, "BUFFER_MGR");


/* the reason we added an empty contructor is beacause this class is a class member of another 
   class so it must have an empty constructor. but we need a "real" constructor - this is why 
   we added the Construct method*/
BUFFER_MGR::BUFFER_MGR()
{
    SetBuffer(NULL, 0);
}
/*===========================================================================*/
void BUFFER_MGR::SetBuffer(
    char        *p_buffer,
    XULONG       buffer_capacity)
{
    m_p_buffer = p_buffer;
    m_p_data_start = p_buffer;
    m_buffer_capacity = buffer_capacity;
    m_size = 0u;

    m_was_padding_added = XFALSE;
    m_last_item_index = 0;
    m_first_item_index = 0;
    memset(m_garbage_queue, 0, sizeof(m_garbage_queue));
    
    return;
}

/*===========================================================================*/
BUFFER_MGR::~BUFFER_MGR()
{
    m_p_data_start = m_p_buffer;
    m_size = 0u;
   
    return;
}

/*===========================================================================*/
XULONG BUFFER_MGR::GetSize()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_GetM_Size");
    XDEBUG_TRACE3_2("p_this = %p, m_size = %lu", this, m_size);

    return m_size;
}

/*===========================================================================*/
XULONG BUFFER_MGR::GetCapacity()
{
    return m_buffer_capacity;
}

/*===========================================================================*/
XULONG BUFFER_MGR::GetFreeSpace()
{
    return m_buffer_capacity - m_size;
}

/*===========================================================================*/
void BUFFER_MGR::GetWritePointers(	 XULONG      *p_number_of_bytes,
					 char        **p_p_address,
					 XULONG      *p_number_of_bytes_aux,
					 char        **p_p_address_aux)
{
 
#if 0 
    /* Shali: Consider using the below code instead as it's more clear */
    XULONG write_pointer_offset = 0u ;   
    *p_number_of_bytes = 0u ; 
    *p_p_address_aux = 0; 
 
    /* first , find the first write pointer */
     
    if(&m_p_data_start[m_size] > &m_p_buffer[m_buffer_capacity])
    {
	*p_p_address = &m_p_data_start[m_size];
    }
    else 
    {
        /* the address acceeded the buffer's bounaries. */
	*p_p_address = *p_p_address- m_buffer_capacity ; 
    }
    /* calculate the number of bytes to write */
    *p_number_of_bytes = m_buffer_capacity - m_size; 
    /* check if we've a consequence data available */
    write_pointer_offset = *p_p_address - m_p_buffer ;
    if((write_pointer_offset + *p_number_of_bytes) > m_buffer_capacity ) 
    {
	*p_number_of_bytes = m_buffer_capacity - write_pointer_offset ; 
	*p_number_of_bytes_aux = write_pointer_offset - m_size; 
	*p_p_address_aux = m_p_buffer; 
    }

#endif
    /* if all all bytes from start to end of buffer are allocated, 
       then the free space is in one chunk */

    if ((&m_p_buffer[m_buffer_capacity] - m_size)<=  m_p_data_start) 
    { 
        /* one chunk of free */
        *p_number_of_bytes = m_buffer_capacity - m_size;
#ifdef ENABLE_LP64_SUPPORT
        *p_p_address = &m_p_data_start[(intptr_t)m_size -(intptr_t) m_buffer_capacity];
#else
        *p_p_address = &m_p_data_start[m_size - m_buffer_capacity] ;
#endif		
        *p_number_of_bytes_aux = 0u;
        *p_p_address_aux = 0;
    }
    else /* two chunks of free space */
    {
        *p_number_of_bytes = (m_p_buffer + m_buffer_capacity) -
	    (m_p_data_start + m_size);
        *p_p_address = m_p_data_start + m_size;
        *p_number_of_bytes_aux = m_p_data_start - m_p_buffer;
        *p_p_address_aux = m_p_buffer;
    }

}


/*===========================================================================*/
MS_STATUS BUFFER_MGR::AdvanceWritePointers(XULONG    number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_AdvanceWritePointers");

    MS_STATUS ms_status = MS_STATUS_OK;
        
    /* make sure there's enough free space */
    if ((m_size + number_of_bytes) > m_buffer_capacity)
    {
	MS_ASSERT_ZERO("Not enough empty space in buffer");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    m_size += number_of_bytes;
       
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS BUFFER_MGR::RecedeWritePointers(XULONG    number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_RecedeWritePointers");

    MS_STATUS ms_status = MS_STATUS_OK;
        
    /* make sure there's enough written data */
    if (m_size < number_of_bytes)
    {
	MS_ASSERT_ZERO("Not enough data in buffer");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    m_size -= number_of_bytes;
       
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS BUFFER_MGR::GetReadPointers(
					     XULONG     size,
					     XULONG     from,
					     char       **p_p_where,
					     XULONG     *p_amount,
					     char       **p_p_where_aux,
					     XULONG     *p_amount_aux)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_GetReadPointers");

    MS_STATUS ms_status = MS_STATUS_OK;
    
    /* make sure there's data */  
    if ((size+from) > m_size)
    {
	MS_ASSERT_ZERO("Not enough data in buffer");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
   
    /* set p_amount to number of bytes until end of buffer. */
    *p_amount = (m_p_buffer + m_buffer_capacity) -m_p_data_start;
    
    /* if not all of these bytes are allocated, trim to those allocated. */
    if (*p_amount > m_size)
    {
       *p_amount = m_size;
    }

    /* if all the data is in the first chunk */
    if (*p_amount >= (size + from))
    {
        *p_amount = size;
        *p_p_where = m_p_data_start + from;
        *p_amount_aux = 0u;
        *p_p_where_aux = 0u;
    }
    else if (*p_amount > from) /* only part of segment is in the first chunk */
    {
	*p_amount -= from;
	*p_p_where = m_p_data_start + from;
	*p_amount_aux = size - *p_amount;
	*p_p_where_aux = m_p_buffer;
    }
    else /* all the data is in the second chunk */
    {
	*p_p_where = (m_p_buffer + from) - *p_amount;
	 *p_amount = size;
	 *p_p_where_aux = 0;
	 *p_amount_aux = 0u;
    }
    
XDEBUG_EXIT_POINT:
    return ms_status;
}


/*===========================================================================*/
XULONG BUFFER_MGR::PadBufferToQuantumSize(
    _in_ int          quantum ,
    _in_ uint32_t intial_padding_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_PadBufferToQuantumSize");
    MS_STATUS ms_status = MS_STATUS_OK;
    int       padding_factor = 0;
    XULONG    number_of_bytes;
    XULONG    number_of_bytes_aux;
    char      *p_address_aux;
    char      *p_address;

    GetWritePointers(&number_of_bytes,
		     &p_address,
		     &number_of_bytes_aux,
		     &p_address_aux);

    XULONG padding = (number_of_bytes % (XULONG)quantum);

    XDEBUG_TRACE1_4("p_this = %p, quantum = %d, padding = %d intial_padding_bytes = %d",
		    this, quantum, padding ,intial_padding_bytes);

    /* 
       this should be called before adding the padding since 
       we want to save the start address of the garbage.
       In case padding and intial_padding_bytes are zero, don't do anything. 
    */

    if((padding != 0)||( intial_padding_bytes != 0))
    {	
	/*calculate padding bytes after adjusting intial padding bytes 
	  or 
	  if padding bytes are same as initial padding bytes then not required to set padding = 0*/
	if (padding >= intial_padding_bytes)
	{				
	    padding -= intial_padding_bytes;
	
	    XDEBUG_TRACE1_0("padding >= intial_padding_bytes");		
	}		
	/*not enough padding bytes to adjust initial padding(includes no padding case) */
	else if (padding < intial_padding_bytes) 			
	{			
	    /*calculate padding factor if initial padding bytes are more then quantum */		
	    padding_factor = ( intial_padding_bytes / quantum )+1 ;
			
	    padding = (quantum * padding_factor - intial_padding_bytes);
			
	    XDEBUG_TRACE1_0("padding < intial_padding_bytes");			
	}		

	/*In case padding is zero, don't do anything*/
	XDEBUG_TRACE1_1("calculated padding = %d", padding );

	if(padding != 0)
	{	
	    AddPaddingToGarbageList(padding);

	    ms_status = AdvanceWritePointers(padding);
	    MS_ASSERT(ms_status == MS_STATUS_OK);
	}
    }
	
    return padding;
}

/*===========================================================================*/
MS_STATUS BUFFER_MGR::AdvanceReadPointers(XULONG    number_of_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_AdvanceReadPointers");

    MS_STATUS ms_status = MS_STATUS_OK;
    
    if (m_size < number_of_bytes)
    {
	MS_ASSERT_ZERO("Not enough data in buffer");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    
    m_size -= number_of_bytes;
 
    /* advance pointer and wrap around if needed */    
    m_p_data_start += number_of_bytes;
    if (m_p_data_start >= (m_p_buffer + m_buffer_capacity))
    {
	m_p_data_start -= m_buffer_capacity;
    }

    /* if after advancing the pointers we have garbage (that was added by the client for quantum padding reasons)
       this shold be cleaned from the buffer */
    if(m_was_padding_added == XTRUE)
    {
	RemoveGarbageIfNeeded();
    }

XDEBUG_EXIT_POINT:    
    return ms_status;
}

/*===========================================================================*/
void BUFFER_MGR::Empty()
{
    m_size = 0u;
    m_p_data_start = m_p_buffer;
}

/*===========================================================================*/
char * BUFFER_MGR::GetStartAddress()
{
    return m_p_buffer;
}

/*===========================================================================*/
char * BUFFER_MGR::GetDataStartAddress()
{
    return m_p_data_start;
}

/*===========================================================================*/
void BUFFER_MGR::Empty(XULONG from)
{
}

/*===========================================================================*/
MS_STATUS BUFFER_MGR::Enqueue(PACKET_DESC *packet_desc)
{
}

/*===========================================================================*/
PACKET_DESC* BUFFER_MGR::Dequeue()
{
}

/*===========================================================================*/
PACKET_DESC* BUFFER_MGR::GetFirstElement()
{
}

/*===========================================================================*/
bool BUFFER_MGR::isQueueEmpty()
{
}

/*===========================================================================*/
MS_STATUS BUFFER_MGR::DestroyRegion(PACKET_DESC* packet_desc)
{
}

/*===========================================================================*/
void BUFFER_MGR::Print()
{
    XDEBUG_DEFINE_FUNC_INFO("BUFFER_MGR_Print");

    XDEBUG_TRACE1_4("p_buffer %p and p_data_start %p, size %d, buffer_capacity %d",
		    m_p_buffer,
		    m_p_data_start,
		    m_size,
		    m_buffer_capacity);
    
}

void BUFFER_MGR::AddPaddingToGarbageList(XULONG padding)
{
    XDEBUG_DEFINE_FUNC_INFO("AddPaddingToGarbageList");

    XULONG      number_of_bytes;
    XULONG      number_of_bytes_aux;
    char        *p_address_aux;
    
    /* first set the flag that indicates that there was padding in this buffer
     */
    m_was_padding_added = XTRUE;

    GetWritePointers(&number_of_bytes,
		     &m_garbage_queue[m_last_item_index].p_address,
		     &number_of_bytes_aux,
		     &p_address_aux);
    
    /* add current write address to list of garbage data */
    m_garbage_queue[m_last_item_index].size = padding;
    
    XDEBUG_TRACE1_3("adding entry to garbage list index=%d, pointer=0x%x, size=%lu", 
		    m_last_item_index,
		    m_garbage_queue[m_last_item_index].p_address,
		    m_garbage_queue[m_last_item_index].size);
    
    m_last_item_index++;

    if(m_last_item_index == MAX_GARBAGE_ITEMS_IN_QUEUE)
    {
	m_last_item_index = 0;
    }
}

void BUFFER_MGR::RemoveGarbageIfNeeded()
{
    XDEBUG_DEFINE_FUNC_INFO("RemoveGarbageIfNeeded");

    /* check if the current start address is a garbage start address in the queue*/
    XDEBUG_TRACE1_2(" adress in next entry 0x%x, start_buffre=0x%x", m_garbage_queue[m_first_item_index].p_address, m_p_data_start);

    if(m_garbage_queue[m_first_item_index].p_address == m_p_data_start)
    {
	XDEBUG_TRACE1_3("removing %lu bytes from adress=0x%x, index=%d",
			m_garbage_queue[m_first_item_index].size,
			m_garbage_queue[m_first_item_index].p_address,
			m_first_item_index);

	/* if it is then advance the read pointer. i.e. remove the garbage from the buffer*/
	AdvanceReadPointers(m_garbage_queue[m_first_item_index].size);
	
	/* now we need to remove this entry from the queue */
	m_first_item_index++;

	if(m_first_item_index == MAX_GARBAGE_ITEMS_IN_QUEUE)
	{
	    m_first_item_index = 0;
	}
    }
}
