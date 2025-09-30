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
*  Project Name        :  IRIS-IMPL-EVO
*  Task/Module Name    :  IRIS-IMPL UTILS
*  File Name           :  iris-impl-util-circular-buffer.c
*  Author              :  Ravi Vaikunthe / Pravin Chenthilkumar
*  Originated          :
*  Description         : This module provides a thread safe circular buffer management
*                        implementation without using locks.  This is useful if one
*                        thread writes data into the buffer and other thread reads data from the buffer.
*                        This is only safe if there is single writer and single reader.
*                        Due to the implementation constraints in this model mentioned below,
*                        we can only use (total_buffer_size - 1) bytes of the buffer at a time
*                        so this is provided as a separate implementation from BUFFER_MGR which
*                        allows full buffer to be used.
*
*                        Please note that parameters NULL check is not done in any of the functions
*                        for performance reasons. Circular buffer will be used internally in DAI-SDK.
*                        It is responsibility of calling functions to pass proper parameters.
*
******************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "iris-impl-util-circular-buffer.h"

#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_IMPL_logging_id

#define DAIUTIL_DECLARE_FUNCTION(function)  IRIS_LOG_DECLARE_FUNC(function)
#define DAIUTIL_LOG_FN_ENTRY(function)      IRIS_LOG_FN_ENTRY(function)
#define DAIUTIL_LOG_FN_EXIT(status)         IRIS_LOG_FN_EXIT(status)
#define DAIUTIL_LOG_PARAMS(message)         IRIS_LOG_PARAMS(message)
#define DAIUTIL_LOG_RETURN(message)         IRIS_LOG_RETURN(message)
#define DAIUTIL_LOG_EVENT(message)          IRIS_LOG_EVENT(message)
#define DAIUTIL_LOG_INFO(message)           IRIS_LOG_INFO(message)
#define DAIUTIL_LOG_WARN(message)           IRIS_LOG_WARN(message)
#define DAIUTIL_LOG_MIL(message)            IRIS_LOG_MIL(message)
#define DAIUTIL_LOG_ERROR(message)          IRIS_LOG_ERROR(message)
#define DAIUTIL_LOG_FATAL(message)          IRIS_LOG_FATAL(message)

#define DAIUTIL_ASSERT_MSG(cond, message)                                       \
            if (!(cond))                                                        \
            {                                                                   \
                DAIUTIL_LOG_FATAL(("***ASSERT: [%s] Failed", #cond));           \
                DAIUTIL_LOG_FATAL(message);                                     \
            }

/* threadsafe buffer mgr using independent read offset and write offset for pointing where is write
   and read pointer is there in buffer. In this circular buffer logic, there is two cases if read
   and write offset is pointing the same buffer address.
    1. buffer is empty and no availablle data for read.
    2. buffer is full and no space in buffer to write
   To avoid the above conflict case, buffer mgr always giving available space for write is available
   space for write -1. With this changes, if both read and write offset is same means buffer is
   empty and buffer full scenario read offset will be write offset + 1.
*/
#define INTERNAL_RESERVED_SIZE (1)


/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */


/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */



/* ========================================================================= */
/*                      GLOBAL INTERFACE FUNCTIONS                           */
/* ========================================================================= */


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_SetBuffer
 ****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(_out_ IRIS_IMPL_CIRCULAR_BUFFER  *p_circular_buffer,
                                     _in_ uint8_t               *p_buffer,
                                     _in_ uint32_t              buffer_capacity)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    DAIUTIL_DECLARE_FUNCTION("IRIS_IMPL_UTIL_CIRCBUF_SetBuffer");
    DAIUTIL_LOG_FN_ENTRY();

    if ((p_circular_buffer == NULL) || (p_buffer == NULL))
    {
        DAIUTIL_LOG_ERROR(("Invalid Params"));
        status = IRIS_IMPL_STATUS_INVALID_PARAM;
    }
    else
    {
        p_circular_buffer->p_buffer        = p_buffer;
        p_circular_buffer->buffer_capacity = buffer_capacity;
        p_circular_buffer->write_offset    = 0;
        p_circular_buffer->read_offset     = 0;
    }

    DAIUTIL_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetSize
 ****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetSize(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer)
{
    uint32_t size;

    if (p_circular_buffer->write_offset >= p_circular_buffer->read_offset)
    {
        size = p_circular_buffer->write_offset - p_circular_buffer->read_offset;
    }
    else
    {
        size = (p_circular_buffer->buffer_capacity - p_circular_buffer->read_offset) +
                                                p_circular_buffer->write_offset;
    }

    return size;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetCapacity
 ****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetCapacity(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer)
{
    return (p_circular_buffer->buffer_capacity - INTERNAL_RESERVED_SIZE);
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace
 ****************************************************************************/
uint32_t IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer)
{
    return (IRIS_IMPL_UTIL_CIRCBUF_GetCapacity(p_circular_buffer) - IRIS_IMPL_UTIL_CIRCBUF_GetSize(p_circular_buffer));
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers
 ****************************************************************************/
/* p_p_address is valid only if p_number_of_bytes having atleast one byte.
   p_p_address_aux is valid only if p_number_of_bytes_aux having atleast one byte.
*/
void IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER  *p_circular_buffer,
                                  _out_ uint32_t            *p_number_of_bytes,
                                  _out_ uint8_t             **p_p_address,
                                  _out_ uint32_t            *p_number_of_bytes_aux,
                                  _out_ uint8_t             **p_p_address_aux)
{
    if (p_circular_buffer->read_offset > p_circular_buffer->write_offset)
    {
        *p_number_of_bytes     = (p_circular_buffer->read_offset - p_circular_buffer->write_offset -
                                                                    INTERNAL_RESERVED_SIZE);
        *p_p_address           = &(p_circular_buffer->p_buffer[p_circular_buffer->write_offset]);
        *p_number_of_bytes_aux = 0u;
        *p_p_address_aux       = NULL;
    }
    else
    {
        /* if read offset is at start of buffer, then space available for write in buffer is single chunk */
        if (p_circular_buffer->read_offset == 0u)
        {
            *p_number_of_bytes    = (p_circular_buffer->buffer_capacity - p_circular_buffer->write_offset -
                                                                    INTERNAL_RESERVED_SIZE);
            *p_p_address          = &(p_circular_buffer->p_buffer[p_circular_buffer->write_offset]);
            *p_number_of_bytes_aux = 0u;
            *p_p_address_aux      = NULL;
        }
        else
        {
            *p_number_of_bytes     = (p_circular_buffer->buffer_capacity - p_circular_buffer->write_offset);
            *p_p_address           = &(p_circular_buffer->p_buffer[p_circular_buffer->write_offset]);
            *p_number_of_bytes_aux = p_circular_buffer->read_offset - INTERNAL_RESERVED_SIZE;
            *p_p_address_aux       = p_circular_buffer->p_buffer;
        }
    }
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers
 ****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                                _in_ uint32_t             number_of_bytes)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    int write_offset;

    DAIUTIL_DECLARE_FUNCTION("IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers");
    DAIUTIL_LOG_FN_ENTRY();

    if (number_of_bytes > IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(p_circular_buffer))
    {
        DAIUTIL_LOG_FATAL(("BytesToAdvanceWritePointer %u > FreeSpace %u !!!",
                            number_of_bytes,
                            IRIS_IMPL_UTIL_CIRCBUF_GetFreeSpace(p_circular_buffer)));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        write_offset = p_circular_buffer->write_offset + number_of_bytes;

        if (write_offset >= p_circular_buffer->buffer_capacity)
        {
            write_offset -= p_circular_buffer->buffer_capacity;
        }

        /* SANITY CHECK: write_offset can never be greater than buffer_capacity */
        DAIUTIL_ASSERT_MSG((write_offset <= p_circular_buffer->buffer_capacity),
                           ("write_offset %d, buffer_capacity %u",
                            write_offset, p_circular_buffer->buffer_capacity));

        p_circular_buffer->write_offset = write_offset;
    }

    DAIUTIL_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers
 ****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                           _in_ uint32_t            size,
                                           _in_ uint32_t            from,
                                           _out_ uint8_t            **p_p_where,
                                           _out_ uint32_t           *p_amount,
                                           _out_ uint8_t            **p_p_where_aux,
                                           _out_ uint32_t           *p_amount_aux)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    int requested_read_offset;

    DAIUTIL_DECLARE_FUNCTION("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers");
    DAIUTIL_LOG_FN_ENTRY();

    /* make sure there's data */
    if ((size + from) > IRIS_IMPL_UTIL_CIRCBUF_GetSize(p_circular_buffer))
    {
        DAIUTIL_LOG_ERROR(("Not enough data in buffer"));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        requested_read_offset = p_circular_buffer->read_offset + from;

        if (p_circular_buffer->write_offset > p_circular_buffer->read_offset)
        {
            *p_amount      = size;
            *p_p_where     = &(p_circular_buffer->p_buffer[requested_read_offset]);
            *p_amount_aux  = 0u;
            *p_p_where_aux = NULL;
        }
        else
        {
            if (requested_read_offset < p_circular_buffer->buffer_capacity)
            {
                *p_amount = p_circular_buffer->buffer_capacity - requested_read_offset;

                if (*p_amount >= size)
                {
                    *p_amount      = size;
                    *p_p_where     = &(p_circular_buffer->p_buffer[requested_read_offset]);
                    *p_amount_aux  = 0u;
                    *p_p_where_aux = NULL;
                }
                else
                {
                    *p_p_where     = &p_circular_buffer->p_buffer[requested_read_offset];
                    *p_amount_aux  = (size - *p_amount);
                    *p_p_where_aux = p_circular_buffer->p_buffer;
                }
            }
            else
            {
                *p_amount      = size;
                *p_p_where     = &(p_circular_buffer->p_buffer[requested_read_offset - p_circular_buffer->buffer_capacity]);
                *p_amount_aux  = 0u;
                *p_p_where_aux = NULL;
            }
        }
    }

    DAIUTIL_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers
 ****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer,
                                               _in_ uint32_t            number_of_bytes)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;
    int read_offset;

    DAIUTIL_DECLARE_FUNCTION("IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers");
    DAIUTIL_LOG_FN_ENTRY();

    if (number_of_bytes > IRIS_IMPL_UTIL_CIRCBUF_GetSize(p_circular_buffer))
    {
        DAIUTIL_LOG_FATAL(("BytesToAdvanceReadPointer %u > OccupiedSize %u !!!",
                            number_of_bytes,
                            IRIS_IMPL_UTIL_CIRCBUF_GetSize(p_circular_buffer)));
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else
    {
        read_offset = p_circular_buffer->read_offset + number_of_bytes;

        if (read_offset > p_circular_buffer->buffer_capacity)
        {
            read_offset -= p_circular_buffer->buffer_capacity;
        }

        /* SANITY CHECK: read_offset can never be greater than buffer_capacity */
        DAIUTIL_ASSERT_MSG((read_offset <= p_circular_buffer->buffer_capacity),
                           ("read_offset %d, buffer_capacity %u",
                            read_offset, p_circular_buffer->buffer_capacity));

        p_circular_buffer->read_offset = read_offset;
    }

    DAIUTIL_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_CIRCBUF_Empty
 ****************************************************************************/
void IRIS_IMPL_UTIL_CIRCBUF_Empty(_in_ IRIS_IMPL_CIRCULAR_BUFFER *p_circular_buffer)
{
    p_circular_buffer->read_offset  = 0;
    p_circular_buffer->write_offset = 0;
}

/* EOF */
