/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC utils file
*  File Name           : mhc_utils.c
*  Author              : Deepa Mathew
*  Originated          : 19/12/2008
*
*  Description         :Functions to extract data from section
*
*
******************************************************************************/

#include <time.h>
#include <stdint.h>
#include <pthread.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h" /*lint -esym(766,mhc_internal.h)*/
                          /* mhc_internal.h getting used under
                          MHC_ADD_CLOCK_TIME_SUPPORT macro */
#include "mhc_port_internal.h"
#include "mhc_utils.h"

#define MHC_DIAG_ID         (g_mhc_logging_id)
#define MHC_NUMERIC_BASE     (2)

#ifndef MHC_ADD_CLOCK_TIME_SUPPORT
#define MHC_TIME_IN_MILLISEC (1000)
#endif

extern SYSTEMUTIL_CTX_Context f_mhc_sytemutil_ctx;

const uint8_t MHC_BIT_VALUES[] = {128, 64, 32, 16, 8, 4, 2, 1};

/******************************************************************************
*  Function Name : MHC_RetrieveByteFromData
*****************************************************************************/
/*!
*  \brief          Retrieves a Byte from an array of bytes
*
*  \param[in]      *databytes - Pointer to the start of the array of bytes
*  \param[in]      bits_processed - Pointer to the number of bits processed
*                  from array
*
*  \return        The byte required
*
*****************************************************************************/
uint8_t MHC_RetrieveByteFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed )
{
    uint8_t outval;

    /* (bits_processed[0] >> MHC_BITS_TO_BYTES)- to find exact array index
        same as bits_processed[0]/8
        eg: if bits_processed[0] = 16,array index = 2 & outval = inbytes[2] */
    outval = databytes[(bits_processed[0] >> MHC_BITS_TO_BYTES)];
    bits_processed[0] += MHC_BITS_IN_BYTE;
    return (outval);
}

/******************************************************************************
*  Function Name : MHC_RetrieveThreeNibblesFromData
*****************************************************************************/
/*!
*  \brief          Retrieves Three Nibbles from an array of bytes
*
*  \param[in]      *databytes - Pointer to the start of the array of bytes
*  \param[in]      bits_processed - Pointer to the number of bits processed
*                  from array
*
*  \return        The three nibbles required
*
*****************************************************************************/
uint16_t MHC_RetrieveThreeNibblesFromData (
            const uint8_t *databytes,
            uint16_t *    bits_processed)
{
    uint16_t outval;
    uint16_t bits_used;
    uint16_t byte_offset;
    uint16_t tot_bits;
    uint16_t bit_shift;
    uint16_t bits;
    uint8_t  mask1 = 0;
    uint8_t  mask2 = 0;

    /* Three Nibbles means 12 bits. For retrieving 3 nibbles,
       need to process 2 bytes in the following ways.
       Case 1:  4 bits from the first byte + second byte
       Case 2: first byte + 4 bits from the second byte */

    /* byte_offset will be used as the array index.
       If the number of bits processed so far is 24, byte_offset will be 3 */
    byte_offset = (uint16_t)(bits_processed[0] >> MHC_BITS_TO_BYTES);

    /* bits_used is the no: of bits already processed in the current byte
       (inbytes[byte_offset]).
       In Case 1 mentioned above, bits_used = 4
       In Case 2 mentioned above, bits_used = 0 */
    bits_used = (uint16_t)(bits_processed[0] & MHC_BITBYTE_MASK);

    /* tot_bits is to detemine the no: of bits to be processed in the next byte
       In Case 1 , tot_bits = 16 means to consider entire 2nd byte
       In Case 2 , tot_bits = 12 means to consider only 4 bits of 2nd byte */
    tot_bits = (uint16_t)(bits_used + MHC_BITS_IN_THREE_NIBBLES);

    /* bit_shift is required in Case 2 to discard the remaining 4 bits
       In Case 1 , bit_shift = 0
       In Case 2 , bit_shift = 4 */
    bit_shift = (uint16_t)(MHC_BITS_IN_SHORT - tot_bits);

    /* mask1  to handle first(current) byte
       In Case 1 , mask1 = 00001111
       In Case 2 , mask1 = 11111111 */
    for (bits = bits_used; bits < MHC_BITS_IN_BYTE;  bits++)
    {
        mask1 |= MHC_BIT_VALUES[bits];
    }

    /* mask2  to handle second(next) byte
       In Case 1 , mask2 = 11111111
       In Case 2 , mask2 = 11110000 */
    for (bits = MHC_BITS_IN_BYTE; bits < tot_bits;  bits++)
    {
        mask2 |= MHC_BIT_VALUES[bits - MHC_BITS_IN_BYTE];
    }

    /* Get the required no: of bits from the first byte using
    (inbytes[byte_offset] & mask1). Multiplying it with MHC_BYTE_OFFSET
    will left shift it by 8 (ie padding it with 8 zeores ) to add the next byte.
    Final 16 bit value needs to be right shifted by 4 to discard the last 4
    bits of second byte for Case 2 */
    outval = (uint16_t)((((databytes[byte_offset] & mask1 ) * MHC_BYTE_OFFSET)
                + (databytes[byte_offset + 1] & mask2)) >> bit_shift);

    bits_processed[0] += MHC_BITS_IN_THREE_NIBBLES;
    return (outval);
}

/******************************************************************************
*  Function Name : MHC_RetrieveShortFromData
*****************************************************************************/
/*!
*  \brief          Retrieves Short from an array of bytes
*
*  \param[in]      *databytes - Pointer to the start of the array of bytes
*  \param[in]      bits_processed - Pointer to the number of bits processed
*                  from array
*
*  \return        The Short required
*
*****************************************************************************/
uint16_t MHC_RetrieveShortFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed )
{
    uint16_t outval;

    /* For retieving a short ie 16 bits, retrieve 2 bytes as below
    Retrieve first byte. Multiplying it with MHC_BYTE_OFFSET
    will left shift it by 8 (ie padding it with 8 zeores ) to add the next byte.*/
    outval = (uint16_t)((databytes[(bits_processed[0] >> MHC_BITS_TO_BYTES)] * MHC_BYTE_OFFSET)
                 + databytes[(bits_processed[0] >> MHC_BITS_TO_BYTES) + 1]);

    bits_processed[0] += MHC_BITS_IN_SHORT;
    return (outval);
}

/******************************************************************************
*  Function Name : MHC_RetrieveByteBitsFromData
*****************************************************************************/
/*!
*  \brief          Retrieves a part of a byte from an array of bytes
*
*  \param[in]      *databytes - Pointer to the start of the array of bytes
*  \param[in]      bits_processed - Pointer to the number of bits processed
*                  from array
*  \param[in]      bits_wanted - Number of bits to be returned
*
*  \return        The bits in the byte required
*
*****************************************************************************/
uint8_t MHC_RetrieveByteBitsFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed,
            uint8_t       bits_wanted )
{
    uint16_t toutval = 0;
    uint16_t bits_used;
    uint16_t byte_offset;
    uint16_t tot_bits;
    uint16_t bit_shift;
    uint16_t bits;
    uint8_t  mask1 = 0;
    uint8_t  mask2 = 0;
    uint8_t  outval = 0;

     /* bits_wanted can be 8 bits at maximum
        Case 1: Entire current byte
        Case 2: Part of current byte
        Case 3: Part of current byte + part of next byte*/

    /* byte_offset will be used as the array index.
       If the number of bits processed so far is 24, byte_offset will be 3 */
    byte_offset = (uint16_t)(bits_processed[0] >> MHC_BITS_TO_BYTES);

    /* bits_used is the no: of bits already processed in the current byte */
    bits_used =  (uint16_t)(bits_processed[0] & MHC_BITBYTE_MASK);

    /* Case 1: Check if the entire current byte is required */
    if ((bits_wanted == MHC_BITS_IN_BYTE) && (bits_used == 0))
    {
        outval = databytes[byte_offset];
    }
    else
    {
        /* tot_bits is to determine whether only current byte to be considered or even
        next byte also to be considered
        In Case 2 tot_bits <= 8
        In Case 3 tot_bits > 8 */
        tot_bits = (uint16_t)(bits_used + bits_wanted);

        if (tot_bits > MHC_BITS_IN_BYTE) /* Case 3: */
        {
            /* bit_shift is required in Case 3 to discard the remaining bits
            which is not required in the next byte */
            bit_shift = (uint16_t)(MHC_BITS_IN_SHORT - tot_bits);

            /* mask1  to handle first(current) byte*/
            for (bits = bits_used; bits < MHC_BITS_IN_BYTE; bits++)
            {
                mask1 |= MHC_BIT_VALUES[bits];
            }

            /* mask2  to handle second(next) byte */
            for (bits = MHC_BITS_IN_BYTE; bits < tot_bits; bits++)
            {
                mask2 |= MHC_BIT_VALUES[bits - MHC_BITS_IN_BYTE];
            }
            /* Get the required no: of bits from the first byte using
               (inbytes[byte_offset] & mask1). Multiplying it with MHC_BYTE_OFFSET
               will left shift it by 8 (ie padding it with 8 zeores ) to add the next byte.*/
            toutval = (uint16_t)((databytes[byte_offset] & mask1) * MHC_BYTE_OFFSET)
                        + (databytes[byte_offset + 1] & mask2);

            /* MHC_BYTE_MASK is to get the exact byte
               which contains the required no: of bits */
            outval = (uint8_t)(( toutval >> bit_shift) & MHC_BYTE_MASK);
        }
        else /* Case 2: */
        {
            /* bit_shift is required to discard the remaining bits
            which is not required in the current byte*/
            bit_shift = (uint16_t)(MHC_BITS_IN_BYTE - tot_bits);

            /* mask1  to handle current byte*/
            for (bits = bits_used; bits < tot_bits;  bits++)
            {
                mask1 |= MHC_BIT_VALUES[bits];
            }

            /* Get the required no: of bits from the first byte using
              (inbytes[byte_offset] & mask1). Right shifting is required  to
              discard the remaining bits(if there is any) in the current byte */
            outval = (uint8_t)(databytes[byte_offset] & mask1);
            outval = (uint8_t)(outval >> bit_shift);
        }
    }
    bits_processed[0] += bits_wanted;
    return (outval);
}

/******************************************************************************
 *  Function Name : MHC_RetrieveShortBitsFromData
 *****************************************************************************/
 /*!
 *  \brief          Retrieves a part of a short from an array of bytes
 *
 *  \param[in]      *databytes - Pointer to the start of the array of bytes
 *  \param[in]      bits_processed - Pointer to the number of bits processed
 *                  from array
 *  \param[in]      bits_wanted - Number of bits to be returned
 *
 *  \return        The bits in the short required
 *
 *****************************************************************************/
uint16_t MHC_RetrieveShortBitsFromData (
            const uint8_t *databytes,
            uint16_t      *bits_processed,
            uint8_t       bits_wanted )
{

    uint16_t bit_shift = 0;
    uint16_t bits = 0;
    uint16_t bits_used = 0 ;
    uint16_t outval = 0;
    uint16_t byte_offset = 0;
    uint16_t tot_bits;
    uint8_t  mask1 = 0;
    uint8_t  mask2 = 0;

    byte_offset = ( bits_processed[0] >> MHC_BITS_TO_BYTES );
    bits_used =  ( bits_processed[0] & MHC_BITBYTE_MASK );

    if ((bits_wanted == MHC_BITS_IN_SHORT) && (bits_used == 0))
    {
        outval = (databytes[byte_offset] * MHC_BYTE_OFFSET )+ databytes[byte_offset + 1 ];

    }
    else
    {
        if ((bits_used + bits_wanted) > MHC_BITS_IN_SHORT)
        {
           outval = 0;
        }
        else
        {
            tot_bits = bits_used + bits_wanted;
            bit_shift = MHC_BITS_IN_SHORT - tot_bits;

            /* set up upper byte */
            for (bits = bits_used; bits < 8;  bits++)
            {
                mask1 |= MHC_BIT_VALUES[bits];
            }
            /* set up lower byte */
            for (bits = 8; bits < tot_bits;  bits++)
            {
                mask2 |= MHC_BIT_VALUES[bits - 8];
            }
            outval = ((databytes[byte_offset] & mask1 ) * 256) + (databytes[byte_offset + 1] & mask2);
            outval = (outval >> bit_shift);
        }
    }

    bits_processed[0] += bits_wanted ;

  return outval;

}

/******************************************************************************
 *  Function Name : MHC_GetTimeoutFromMantissaExponent
 *****************************************************************************/
 /*!
 *  \brief        : Gets the time out value from mantissa and exponent. It
 *                  calculates time out value as per MHC spec.
 *                      T = ( (M + 16) * 2^E ) / 16
 *
 *  \param[in]    : mantissa - Mantissa value.
 *  \param[in]      exponent - exponent value.
 *
 *  \return       : Timeout value.
 *
 *****************************************************************************/
uint32_t MHC_GetTimeoutFromMantissaExponent (
            uint32_t mantissa,
            uint32_t exponent )
{
    uint32_t   loop;
    uint32_t   return_value;
    uint32_t   two_power_exponent = 1;
    uint16_t   base = MHC_NUMERIC_BASE;

    if (0 == exponent && 0 == mantissa )
    {
        /* the final time should be zero*/
        two_power_exponent = 0;
    }
    else if (exponent == 0 )
    {
        two_power_exponent = 1;
    }
    else if (exponent == 1)
    {
        /* If exponent is '1' then it equal to base '2' */
        two_power_exponent = base;
    }
    else
    {
        for(loop = 1; loop <= exponent ; loop++)
        {
            two_power_exponent *= base;
        }
    }

    /*
     * Calculate value as per MHC spec.
     * T = ( (M + 16) * 2^E ) / 16
     */
    return_value = (uint32_t)( ( (mantissa + 16) * two_power_exponent ) / 16);

    return (return_value);
}

/******************************************************************************
 *  Function Name : MHC_GetTimeInMillisec
 *****************************************************************************/
 /*!
 *  \brief        : Gets the time out value from mantissa and exponent. It
 *                  calculates time out value as per MHC spec.
 *                      T = ( (M + 16) * 2^E ) / 16
 *
 *  \param[in]    : mantissa - Mantissa value.
 *  \param[in]      exponent - exponent value.
 *
 *  \return       : Timeout value.
 *
 *****************************************************************************/
#ifdef MHC_ADD_CLOCK_TIME_SUPPORT
extern uint32_t MHCP_ClockTimeGetMilliSeconds(void);
#endif

MHC_API_STATUS MHC_GetTimeInMillisec(uint32_t * time_in_ms)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;

    /* Reset the return value */
    *time_in_ms = 0;

#ifdef MHC_ADD_CLOCK_TIME_SUPPORT
    *time_in_ms = MHCP_ClockTimeGetMilliSeconds();
#else
    struct  timespec ts;
    int32_t clock_return_status;

    MHC_LOG_FN_ENTRY("MHC_GetTimeInMillisec");

    clock_return_status = clock_gettime(CLOCK_REALTIME, &ts);
    if (clock_return_status != -1)
    {
       *time_in_ms = (ts.tv_sec * MHC_TIME_IN_MILLISEC) + (ts.tv_nsec / 1000000);
    }
    else
    {
        MHC_LOG_ERROR((" clock_gettime() failed"));
        return_status = MHC_API_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(return_status);
#endif
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_UTILS_ExtractSectionInfo
 *****************************************************************************/
 /*!
 *  \brief          To extract the section details
 *
 *
 *  \param[in]      section- A ptr to the section acquired
 *
 *  \param[out]     section_info-   section number,extension,last section number,
 *                                  section length
 *
 *  \param[out]     bits_processed to extract the section info
 *
 *
 *****************************************************************************/
void MHC_UTILS_ExtractSectionInfo(uint8_t                 *p_section,
                                  uint16_t                *p_bits_processed,
                                  MHC_INT_SECTION_HEADER  *p_section_info)
{
    p_bits_processed[0] += (MHC_BITS_TABLE_ID  +
                            MHC_BITS_SECTION_SYNTAX_IND +
                            MHC_BITS_RESERVED_3 );
    p_section_info->section_length = (uint16_t)MHC_RetrieveThreeNibblesFromData(p_section,
                                                                                p_bits_processed);
    p_section_info->module_id = MHC_RetrieveShortFromData (p_section,
                                                           p_bits_processed);

    p_bits_processed[0] +=  MHC_BITS_RESERVED_2;

    p_section_info->section_version = MHC_RetrieveByteBitsFromData(p_section,
                                                                   p_bits_processed,5);

    p_bits_processed[0] +=  MHC_BITS_CURRENT_NEXT;

    p_section_info->section_num = (uint32_t)MHC_RetrieveByteFromData(p_section,
                                                                     p_bits_processed);

    p_section_info->last_section_num = MHC_RetrieveByteFromData(p_section,
                                                                p_bits_processed);

    p_section_info->app_id = MHC_RetrieveByteFromData(p_section,
                                                      p_bits_processed);

    p_bits_processed[0] +=  MHC_BITS_RESERVED_8;

    /* section_num_ext Upper 16 bits of 24 bits p_section number */
    p_section_info->section_num_ext = (uint32_t)MHC_RetrieveShortFromData(p_section,
                                                                          p_bits_processed);

    if(p_section_info->section_num_ext > 0)
    {
        /*
         * section_num :24 bits -> 8 least significant bits from p_section number
         * next 16 bits from section_num_ext.
         */
        p_section_info->section_num = p_section_info->section_num |
                                    (p_section_info->section_num_ext << 8);
    }
}

/******************************************************************************
 *  Function Name : MHC_UTILS_MutexCreate
 *****************************************************************************/
/**
 * @brief          Create mutex with given type.
 *
 * @param[in]      type     Type of mutex (Normal, Recursive).
 * @param[out]     p_mutex  Mutex handle.
 *
 * @retval  #MHC_API_STATUS_OK      If mutex was created successfully.
 * @retval  #MHC_API_STATUS_NOT_OK  In case of failure.
 *****************************************************************************/
MHC_API_STATUS  MHC_UTILS_MutexCreate(int type,
                                      SYSTEMUTIL_THR_Mutex_t *p_mutex)
{
    pthread_mutexattr_t  attr;
    MHC_API_STATUS       status = MHC_API_STATUS_NOT_OK;
    int                  rv;

    MHC_LOG_FN_ENTRY("MHC_UTILS_MutexCreate");

    switch (type)
    {
        case PTHREAD_MUTEX_NORMAL:
        case PTHREAD_MUTEX_RECURSIVE:
            rv = pthread_mutexattr_init(&attr);
            if(rv == 0)
            {
                /* The POSIX subset requires that settype() must be called for all mutexes */
                rv = pthread_mutexattr_settype(&attr, type);
                if(rv == 0)
                {
                    if(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_THR_MutexInit(p_mutex,
                                                                        (SYSTEMUTIL_THR_MutexAttr_t *)&attr,
                                                                        f_mhc_sytemutil_ctx))
                    {
                        status = MHC_API_STATUS_OK;
                    }
                    else
                    {
                        MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexInit() FAILED"));
                    }
                }
                (void)pthread_mutexattr_destroy(&attr);
            }
            break;

        default:
            MHC_LOG_WARN(("Mutex type: %d not supported", type));
            break;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}

/******************************************************************************
 *  Function Name : MHC_UTILS_MutexDestroy
 *****************************************************************************/
/**
 * @brief          Destroy mutex with given type.
 *
 * @param[in]      mutex    Mutex to be destroyed.
 *
 * @retval  #MHC_API_STATUS_OK      If mutex was destroyed successfully.
 * @retval  #MHC_API_STATUS_NOT_OK  In case of failure.
 *****************************************************************************/
MHC_API_STATUS  MHC_UTILS_MutexDestroy(SYSTEMUTIL_THR_Mutex_t *p_mutex)
{
    MHC_API_STATUS  status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_UTILS_MutexDestroy");

    if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(p_mutex))
    {
        MHC_LOG_ERROR(("SYSTEMUTIL_THR_MutexDestroy() FAILED"));
        status = MHC_API_STATUS_NOT_OK;
    }

    MHC_LOG_FN_EXITX(status);
    return status;
}
