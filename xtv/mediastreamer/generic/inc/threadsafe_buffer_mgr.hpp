/*****************************************************************************\
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published, adapted
  or reproduced in any form or disclosed or issued to any third party
==============================================================================
\Purpose: Refer CPP file for details.
******************************************************************************/

#ifndef THREADSAFE_BUFFER_MGR_HPP
#define THREADSAFE_BUFFER_MGR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#ifdef __cplusplus
extern "C"
{
#endif
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#ifdef __cplusplus
namespace MSCPP {

class THREADSAFE_BUFFER_MGR
{
public:


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

THREADSAFE_BUFFER_MGR();

/*===========================================================================*/
~THREADSAFE_BUFFER_MGR();
/*!<
  \Description: Destructs the BUFFER manager object pointed by p_this
  \Parameters:
    \- p_this : This object pointer
\*===========================================================================*/

/*===========================================================================*/
void SetBuffer(
    _in_ char        *p_buffer,
    _in_ XULONG         buffer_capacity);
/*!<
  \Description: This function constructs the BUFFER manager object pointed by p_this parameter.
    This function must be called before calling any function on this object instance.
  \Parameters:
    \- p_this : This object pointer.
    \- p_buffer : A pointer to the buffer managed by this buffer instance.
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
void GetWritePointers(
    _out_ XULONG    *p_number_of_bytes,
    _out_ char      **p_p_address,
    _out_ XULONG    *p_number_of_bytes_aux,
    _out_ char      **p_p_address_aux);
/*!<
  \Description: Returns information about the addresses and number of bytes
  that are free for writing.
  \Parameters:
    \- p_number_of_bytes : returns the number of bytes that are free string at
               the address pointed by p_p_address
    \- p_p_address : pointer to the first address to which data can be written.
    \- p_number_of_bytes_aux : returns the number of bytes that are free string at
                   the address pointed by p_p_address_aux
    \- p_p_address_aux : pointer to the auxilary address to which data can be written.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
MS_STATUS AdvanceWritePointers(_in_ XULONG    number_of_bytes);
/*!<
  \Description: Informs the buffer that data was written to the address
  previously returned at the GetWritePointers method.
  \Parameters:
    \- number_of_bytes - the number of bytes that were written.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

/*===========================================================================*/
MS_STATUS GetReadPointers(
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
    \- size - the amount of bytes that the user would like to read.
    \- from : the offset from which the bytes should be read.
    \- p_p_where : the location where the first contiguous data can be read from.
    \- p_amount : the number of bytes that can be read from the first returned location.
    \- p_p_where_aux : the location where the second continguous data can be read from or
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

private:
    char   *m_p_buffer;
    XULONG m_buffer_capacity; /* total amount of data that the buffer could hold */
    int    m_read_offset; /* current read offset in buffer */
    int    m_write_offset; /* current write offset in buffer */

};
};
#endif
#endif /* THREADSAFE_BUFFER_MGR_HPP */

