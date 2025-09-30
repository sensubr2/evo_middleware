/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     :  dai-sdk
*  Task/Module Name :  dai-utils
*  File Name        :  daiutil-circular-buffer.h
*  Author           :  Ravi Vaikunthe / Pravin Chenthilkumar
*  Originated       :
*  Description      :
*
*/

#ifndef __IRIS_UTIL_CIRCBUF_H__
#define __IRIS_UTIL_CIRCBUF_H__


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-impl-types.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_UTILS_CIRCULAR_BUFFER Library
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

typedef struct _IRIS_IMPL_CIRCULAR_BUFFER
{
    uint8_t        *p_buffer;         /* base address of buffer */
    uint32_t        buffer_capacity;  /* total amount of data that the buffer can hold */
    int             read_offset;      /* current read offset in buffer, type int is chosen as its atomic type */
    int             write_offset;     /* current write offset in buffer, type int is chosen as its atomic type */
} IRIS_IMPL_CIRCULAR_BUFFER;

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_SetBuffer
 ****************************************************************************/
 /*!
 *  \brief          This function constructs the IRIS_IMPL_CIRCULAR_BUFFER object
 *                  pointed by p_circular_buffer parameter. This must be called
 *                  before calling any function operating on Circular buffer.
 *
 *  \param[out]     p_circular_buffer - pointer to circular buffer object
 *  \param[in]      p_buffer - A pointer to the buffer to be used in circular buffer
 *  \param[in]      buffer_capacity - size of buffer.
 *
 *  \return         IRIS_IMPL_STATUS_OK - Circular buffer set successfully.
 *                  IRIS_IMPL_STATUS_INVALID_PARAM - if pointer params are NULL
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(_out_ IRIS_IMPL_CIRCULAR_BUFFER  *p_circular_buffer,
                                     _in_ uint8_t               *p_buffer,
                                     _in_ uint32_t              buffer_capacity);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetSize
 ****************************************************************************/
 /*!
 *  \brief          Gets the number of the bytes currently in the buffer.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *
 *  \return         The number of the bytes currently in the buffer.
 *
 *****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetSize(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetCapacity
 ****************************************************************************/
 /*!
 *  \brief          Gets the maximum number of the bytes that the buffer can hold.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *
 *  \return         The maximum number of the bytes  that the buffer can hold
 *
 *****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetCapacity(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace
 ****************************************************************************/
 /*!
 *  \brief          Gets the amount of free space in the buffer.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *
 *  \return         The amount of free space this is calculated as (capacity - size)
 *
 *****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers
 ****************************************************************************/
 /*!
 *  \brief          Returns information about the addresses and number of bytes
 *                  that are free for writing.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *  \param[out]     p_number_of_bytes - returns the number of bytes that are free string at
 *                                 the address pointed by p_p_address
 *  \param[out]     p_p_address - pointer to the first address to which data can be written.
 *  \param[out]     p_number_of_bytes_aux - returns the number of bytes that are free string
 *                                 at the address pointed by p_p_address_aux
 *  \param[out]     p_p_address_aux - pointer to the auxiliary address to which data
 *                                 can be written.
 *
 *  \return         Nothing
 *
 *****************************************************************************/
void IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER  *p_circular_buffer,
                                  _out_ uint32_t            *p_number_of_bytes,
                                  _out_ uint8_t             **p_p_address,
                                  _out_ uint32_t            *p_number_of_bytes_aux,
                                  _out_ uint8_t             **p_p_address_aux);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers
 ****************************************************************************/
 /*!
 *  \brief          Informs the buffer that data was written to the address
 *                  previously returned at the GetWritePointers function.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *  \param[in]      number_of_bytes - number of bytes that were written.
 *
 *  \return         IRIS_IMPL_STATUS_OK - Circular buffer set successfully.
 *                  IRIS_IMPL_STATUS_FAILED - in case of any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                                _in_ uint32_t             number_of_bytes);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers
 ****************************************************************************/
 /*!
 *  \brief          Request to read the given number of bytes from the buffer.
 *                  The method will return a pointer to the location where the
 *                  data exists, and the maximum number of bytes that can indeed be read
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *  \param[in]      size - the amount of bytes that the user would like to read.
 *  \param[in]      from - the offset from which the bytes should be read.
 *  \param[out]     p_p_where - the location where the first contiguous data can be read from.
 *  \param[out]     p_amount - the number of bytes that can be read from the first
 *                             returned location.
 *  \param[out]     p_p_where_aux - the location where the second continuous data can be
 *                             read from or null if there is only one contiguous chunk
 *  \param[out]     p_amount_aux - the number of bytes that can be read from the second
 *                              returned location.
 *
 *  \return         IRIS_IMPL_STATUS_OK - Circular buffer set successfully.
 *                  IRIS_IMPL_STATUS_FAILED - in case of any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                           _in_ uint32_t            size,
                                           _in_ uint32_t            from,
                                           _out_ uint8_t            **p_p_where,
                                           _out_ uint32_t           *p_amount,
                                           _out_ uint8_t            **p_p_where_aux,
                                           _out_ uint32_t           *p_amount_aux);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers
 ****************************************************************************/
 /*!
 *  \brief          Informs the buffer that the chunk of the next given number
 *                  of bytes can be discarded from the buffer.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *  \param[in]      number_of_bytes - the amount of bytes that can be discarded.
 *
 *  \return         IRIS_IMPL_STATUS_OK - Circular buffer set successfully.
 *                  IRIS_IMPL_STATUS_FAILED - in case of any failures
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                               _in_ uint32_t            number_of_bytes);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_Empty
 ****************************************************************************/
 /*!
 *  \brief          Clears the contents of the buffer.
 *
 *  \param[in]      p_circular_buffer - pointer to circular buffer object
 *
 *  \return         Nothing
 *
 *****************************************************************************/
void IRIS_IMPL_UTIL_CIRCBUF_Empty(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer);


/** @} IRIS_UTILS_CIRCULAR_BUFFER */

#ifdef __cplusplus
}
#endif

#endif /* __IRIS_UTIL_CIRCBUF_H__ */
