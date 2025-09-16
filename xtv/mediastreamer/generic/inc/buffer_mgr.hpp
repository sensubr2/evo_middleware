/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Pull 2 Push filter header file
  \Description: The buffer class servers as a tools for managing buffer  pointers 
 
        
  ===========================================================================
  file:    $Workfile: buffer.h $    $Revision: 1 $
  last change:    $Author: gmoshitc $    $Date: 10/13/04 5:00p $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef BUFFER_MGR_HPP
#define BUFFER_MGR_HPP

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
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_GARBAGE_ITEMS_IN_QUEUE 100

#ifdef __cplusplus
namespace MSCPP {

class BUFFER_MGR
{
    
public:


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

BUFFER_MGR();
/*===========================================================================*/
void SetBuffer(
    _in_ char        *p_buffer,
    _in_ XULONG         buffer_capacity);
/*!<
  \Description: This function constructs the BUFFER filter pointed by p_this parameter. 
    This function must be called before calling any function on this filter instance. 
  \Parameters: 
    \- p_this : This object pointer.
    \- p_buffer : A pointer to the buffer managed by this buffer instance.
\*===========================================================================*/

/*===========================================================================*/
~BUFFER_MGR();
/*!<
  \Description: Destructs the BUFFER filter pointed by p_this. 
  \Parameters: 
    \- p_this : This object pointer.
\*===========================================================================*/

/*===========================================================================*/
XULONG GetSize();
/*!<
  \Description: Gets the number of the bytes currently in the buffer.
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: the number of the bytes currently in the buffer
\*===========================================================================*/

/*===========================================================================*/
XULONG GetCapacity();
/*!<
  \Description: Gets the maximum number of the bytes that the buffer can hold.
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: the maximum number of the bytes that the buffer can hold.
\*===========================================================================*/

/*===========================================================================*/
XULONG GetFreeSpace();
/*!<
  \Description: Gets the amount of free space in the buffer.
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: amount of free space (capacity - size)
\*===========================================================================*/

/*===========================================================================*/
virtual void GetWritePointers(
    _out_ XULONG    *p_number_of_bytes,
    _out_ char      **p_p_address,
    _out_ XULONG    *p_number_of_bytes_aux,
    _out_ char      **p_p_address_aux);
/*!<
  \Description: Returns information about the addresses and number of bytes
  that are free for writing.
  \Parameters: 
    \- p_this : This object pointer.
    \- p_number_of_bytes : returns the number of bytes that are free string at
               the address pointed by p_p_address
    \- p_p_address : pointer to the first address to which data can be written.
    \- p_number_of_bytes_aux : returns the number of bytes that are free string at
                   the address pointed by p_p_address_aux
    \- p_p_address_aux : pointer to the auxilary address to which data can be written.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XULONG PadBufferToQuantumSize(_in_ int quantum ,_in_ uint32_t  intial_padding_bytes = 0 );
/*!<
  \Description: If amount of free space the buffer does not divide by the push
  quantum, it advances the buffer write pointer (effectively adding garbage to
  end of data) and returns the number of bytes added (padding).
  when the read pointers are advanced the bytes that were added here to match 
  the quantum are removed then.
  \Parameters: 
    \- p_this : This object pointer.
    \- quantum : Required quantum
    \- intial_padding_bytes : the number of bytes from the write pointer that will not be used for alignment,i.e. used in HLSv4 iframe trickmode IV+IFRAME download,Iframe should start from aligned adress.  
  \Returns: number of padding bytes that were added
\*===========================================================================*/

/*===========================================================================*/
MS_STATUS AdvanceWritePointers(_in_ XULONG    number_of_bytes);
/*!<
  \Description: Informs the buffer that data was written to the address
  previously returned at the GetWritePointers method.
  \Parameters: 
    \- p_this : This object pointer.
    \- number_of_bytes - the number of bytes that were written.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
MS_STATUS RecedeWritePointers(_in_ XULONG    number_of_bytes);
/*!<
  \Description: Informs the buffer to ignore some of the data that was
  previously written, it can be overwritten again. This function is the opposite
  of BUFFER_MGR_AdvanceWritePointers.

  NOTE: Use this function carefully, you do not want to recede the pointers if
  someone may have used the buffer_mgr since you last advanced them.

  \Parameters: 
    \- p_this : This object pointer.
    \- number_of_bytes - the number of bytes that should be overwritten.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
virtual MS_STATUS GetReadPointers(
    XULONG     size,
    XULONG     from,
    char       **p_p_where,
    XULONG     *p_amount,
    char       **p_p_where_aux,
    XULONG     *p_amount_aux);
/*!<
  \Description: Request to read the given number of bytes from the buffer.
        The method will return a pointer to the location where the 
        data exists, and the maximum number of bytes that can indeed be 
        read.
  \Parameters: 
    \- p_this : This object pointer.
    \- p_address : the address from which the bytes should be read.
    \- number_of_bytes - the amount of bytes that the user would like to read.
    \- p_p_where : the location where the first contiguous data can be read from.
    \- p_amount : the number of bytes that can be read from the first returned location.
    \- p_p_where : the location where the second continguous data can be read from or 
            null if there is only one contiguous chunk
    \- p_amount_aux : the number of bytes that can be read from the second returned location.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/


/*===========================================================================*/
MS_STATUS AdvanceReadPointers(_in_ XULONG    number_of_bytes);
/*!<
  \Description: Informs the buffer that the chunk of the next given number
        of bytes can be discarded from the buffer.
  \Parameters: 
    \- p_this : This object pointer.
    \- number_of_bytes - the amount of bytes that can be discarded.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
  \*===========================================================================*/

/*===========================================================================*/
void Empty();
/*!<
  \Description: Clears the contents of the buffer.
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
virtual void Empty(XULONG from);
/*!<
  \Description: Clears the contents of the buffer.
  \Parameters: 
    \- p_this : This object pointer.
    \- from: the position from where
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/


/*===========================================================================*/
virtual char * GetStartAddress();
/*!<
  \Description: returns pointer to buffer begin (not data begin).
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
char * GetDataStartAddress();
/*!<
  \Description: returns pointer to data begin (not buffer begin).
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
void Print();
/*!<
  \Description: Print the data in this buffer
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
virtual MS_STATUS Enqueue(PACKET_DESC *packet_desc);
/*!<
  \Description: Add packet desc into the queue
  \Parameters: 
    \- p_this : This object pointer.
    \- PACKET_DESC *
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR 
\*===========================================================================*/

/*===========================================================================*/
virtual PACKET_DESC* Dequeue();
/*!<
  \Description: Remove packet desc from the queue
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: PACKET_DESC * 
\*===========================================================================*/

/*===========================================================================*/
virtual PACKET_DESC* GetFirstElement();
/*!<
  \Description: Get first element from queue
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: PACKET_DESC* 
\*===========================================================================*/

/*===========================================================================*/
virtual bool isQueueEmpty();
/*!<
  \Description: To check queue is empty status
  \Parameters: 
    \- p_this : This object pointer.
  \Returns: bool 
\*===========================================================================*/

/*===========================================================================*/
virtual MS_STATUS DestroyRegion(PACKET_DESC* packet_desc);
/*!<
  \Description: To destroy region
  \Parameters: 
    \- p_this : This object pointer.
    \- PACKET_DESC*
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/


private:

    typedef struct _GARBAGE_ENTRY
    {
	char   *p_address;
	XULONG size;
	
    }GARBAGE_ENTRY;

    void AddPaddingToGarbageList(XULONG padding);
    void RemoveGarbageIfNeeded();


    char      *m_p_buffer;
    char      *m_p_data_start;
    XULONG    m_buffer_capacity; /* total amount of data that the buffer could hold*/
    XULONG    m_size;            /* amount of data currently in the buffer */
    
    /* this are the params related to the garbage info support*/
    XBOOL          m_was_padding_added;
    int            m_first_item_index;
    int            m_last_item_index;
    GARBAGE_ENTRY  m_garbage_queue[MAX_GARBAGE_ITEMS_IN_QUEUE];
    
};
};
#endif
#endif /* BUFFER_MGR_HPP */
