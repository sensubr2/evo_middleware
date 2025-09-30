/**
 * @file	systemutil_tbx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project		$project $
 * @component		$component $
 * @interface		$filename$
 * @identifier		$id   $
 * @creation		$date $
 * @author		$author $
 * @version		$revision $
 * @modification	$author:$$date:$$modtime:$
 *
 */

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/

#include <stdlib.h>
#include <stdint.h>

/* MW header files */
#include "systemutil_cmn_private.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"
#include "systemutil_tbx.h"
#include "systemutil_crc32.h"

E_DEF_MODULE("systemutil_tbx_algo.c");


/*****************************************************************************/
/*** D E C L A R A T I O N S *************************************************/
/*****************************************************************************/

#define CRC32_NORMAL_POLYNOMIAL 0x04c11db7U

/* private variables */
static uint32_t g_ref_count = 0U;

/* public variables */
extern bool g_su_tbx_initialized;


static uint32_t f_crc32_normal_table[256];


static void CRC32_NORMAL_P_MakeCrcTable(void);

static uint32_t CRC32_NORMAL_P_Crc32(uint32_t crc32, const uint8_t *buffer, uint32_t len);

static void SYSTEMUTIL_TBX_ALGO_sizeofbinfrombase64(SYSTEMUTIL_CTX_Context ctx, uint32_t b64_len, const uint8_t * base64_buff, uint32_t * bin_len);

static uint8_t SYSTEMUTIL_TBX_ALGO_idxToBase64Char(uint8_t idx);

static void SYSTEMUTIL_TBX_ALGO_consumetrailingnullsfrombuffer(const uint8_t * buff, uint32_t * len);

static void SYSTEMUTIL_TBX_ALGO_sizeofbinfrombase64(SYSTEMUTIL_CTX_Context ctx, uint32_t b64_len, const uint8_t * base64_buff, uint32_t * bin_len);

static uint8_t Base64CharToIdx(uint8_t c, bool * p_fail_flag);

SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Init(void)
{ 
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    E_ENTER("ALGO_Init");

    if (0U == g_ref_count)    
    {
        if (g_su_tbx_initialized)
        {
            /* Init CRC32 table required by internal implementation for 'normal' algo */ 
            CRC32_NORMAL_P_MakeCrcTable(); 
            g_ref_count = 1U;        
        }
        else
        {
            status = SYSTEMUTIL_STATUS_NOT_INITIALISED;
        }
    }
    else
    {
        g_ref_count++;
    }
    return status;
}


SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_ComputeCRC32(SYSTEMUTIL_CTX_Context ctx,
                                               SYSTEMUTIL_TBX_CRC32_Algo type,
                                               const uint8_t* data,
                                               uint32_t data_len,
                                               uint32_t* crc)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("ALGO_ComputeCRC32");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    /* Check input parameters */
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((data == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((data_len == 0U), SYSTEMUTIL_STATUS_INVALID_PARAMETER);
    SYSTEMUTIL_FAIL_IF((crc == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    switch (type)
    {
        case SYSTEMUTIL_TBX_CRC32_ALGO_NORMAL:
        *crc = CRC32_NORMAL_P_Crc32(*crc, data, data_len);
        break;
        case SYSTEMUTIL_TBX_CRC32_ALGO_REVERSED:
        *crc = crc32(*crc, data, data_len);
        break;
        default:
        status = SYSTEMUTIL_STATUS_FAILED;
        break;
    }

    E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
          SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

static void CRC32_NORMAL_P_MakeCrcTable(void)
{
    uint32_t i, j;
    uint32_t crc;

    for (i = 0U; i < 256U; i++)
    {
        crc = (i << 24U);

        for (j = 0U; j < 8U; j++)
        {
          crc = (crc & 0x80000000U) ? ((crc << 1U) ^ CRC32_NORMAL_POLYNOMIAL) : (crc << 1U);
        }
        f_crc32_normal_table[i] = crc;
    }
}

static uint32_t CRC32_NORMAL_P_Crc32(uint32_t crc32, const uint8_t *buffer, uint32_t len)
{
    while (len > 0U)
    {
        crc32 = (crc32 << 8U) ^ f_crc32_normal_table[ (crc32 >> 24U) ^ ((uint32_t)(*buffer++)) ];
        len--;
    }

    return crc32;
}

/* ==============================================================================*/
/**
 * @brief The internal function to determine the number of Base64 bytes to represent
 *        the given number of binary bytes
 *
 * @param ctx[in]     SYSTEMUTIL context
 * @param binLen[in]  The number of binary bytes to be encoded
 * @param b64Len[out] The number of Base64 bytes required to represent binLen
 */
/* ==============================================================================*/
static void SYSTEMUTIL_TBX_ALGO_sizeofbase64forbin(SYSTEMUTIL_CTX_Context ctx, uint32_t bin_len, uint32_t * b64_len)
{
    E_ENTER("ALGO_sizeofbase64forbin");

    /* Every 3 binary bytes = 4 Base64 bytes bytes */
    *b64_len = 4U * (bin_len/3U);

    /* Round up to the nearest multiple of 3 bytes if required */
    *b64_len += (bin_len % 3U) ? 4U : 0U;
}

extern SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_SizeOfBase64ForBin(SYSTEMUTIL_CTX_Context ctx, uint32_t bin_len, uint32_t * b64_len)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("ALGO_SizeOfBase64ForBin");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    /* Check input parameters */
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((b64_len == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_TBX_ALGO_sizeofbase64forbin(ctx, bin_len, b64_len);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

/******************************************************************************/
/**
 * @brief Convert a 6-bit value to its representation as a Base64 character
 *
 * @param idx 6-bit value
 *
 * @return the rfc4648 character that represents the 6-bit value
 */
static uint8_t SYSTEMUTIL_TBX_ALGO_idxToBase64Char(uint8_t idx)
{
    const static const uint8_t rfc4648[64] = {
        (uint8_t)'A',(uint8_t)'B',(uint8_t)'C',(uint8_t)'D',(uint8_t)'E',(uint8_t)'F',(uint8_t)'G',(uint8_t)'H',
        (uint8_t)'I',(uint8_t)'J',(uint8_t)'K',(uint8_t)'L',(uint8_t)'M',(uint8_t)'N',(uint8_t)'O',(uint8_t)'P',
        (uint8_t)'Q',(uint8_t)'R',(uint8_t)'S',(uint8_t)'T',(uint8_t)'U',(uint8_t)'V',(uint8_t)'W',(uint8_t)'X',
        (uint8_t)'Y',(uint8_t)'Z',(uint8_t)'a',(uint8_t)'b',(uint8_t)'c',(uint8_t)'d',(uint8_t)'e',(uint8_t)'f',
        (uint8_t)'g',(uint8_t)'h',(uint8_t)'i',(uint8_t)'j',(uint8_t)'k',(uint8_t)'l',(uint8_t)'m',(uint8_t)'n',
        (uint8_t)'o',(uint8_t)'p',(uint8_t)'q',(uint8_t)'r',(uint8_t)'s',(uint8_t)'t',(uint8_t)'u',(uint8_t)'v',
        (uint8_t)'w',(uint8_t)'x',(uint8_t)'y',(uint8_t)'z',(uint8_t)'0',(uint8_t)'1',(uint8_t)'2',(uint8_t)'3',
        (uint8_t)'4',(uint8_t)'5',(uint8_t)'6',(uint8_t)'7',(uint8_t)'8',(uint8_t)'9',(uint8_t)'+',(uint8_t)'/'};

    /* restrict the index to be 0..63 to avoid overflow and
     * get the character from the jump table
     */
    return rfc4648[(0x3FU & idx)];
}

SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_BinToBase64(SYSTEMUTIL_CTX_Context ctx, const uint8_t * bin_buff, uint8_t * b64_buff, uint32_t bin_len, uint32_t b64_len)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    uint32_t expected_len;
    uint32_t i = 0U; /* input index */
    uint32_t j = 0U; /* output index */
    uint8_t tmp_in[3];

    E_ENTER("ALGO_BinToBase64");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    /* Check input parameters */
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((b64_buff == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((bin_buff == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_TBX_ALGO_sizeofbase64forbin(ctx, bin_len, &expected_len);
    SYSTEMUTIL_FAIL_IF((expected_len > b64_len), SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    while (i < bin_len)
    {
        /* Any extra padding bits should be encoded as zero, therefore tmp_in[0]
         * will always be set to something worth encoding in the switch
         * below and does not need to be defaulted to zero
         */
        tmp_in[1U] = 0x00U; tmp_in[2U] = 0x00U;

        switch(bin_len - i)
        {
            case 1U: /* There is 1 character to encode */
            {
                tmp_in[0U] = bin_buff[i];
            }
            break;

            case 2U: /* There are 2 characters to encode */
            {
                tmp_in[0U] = bin_buff[i];
                tmp_in[1U] = bin_buff[i + 1U];
            }
            break;

            default: /* There are 3 characters to encode */
            {
                tmp_in[0U] = bin_buff[i];
                tmp_in[1U] = bin_buff[i + 1U];
                tmp_in[2U] = bin_buff[i + 2U];
            }
            break;
        }

        /* Convert to base 64 */
        b64_buff[j + 0U] = SYSTEMUTIL_TBX_ALGO_idxToBase64Char(((uint8_t)(tmp_in[0U] >> 2U) & 0x3FU)); /* b64_buff[0]{7..2} */
        b64_buff[j + 1U] = SYSTEMUTIL_TBX_ALGO_idxToBase64Char(((uint8_t)(tmp_in[0U] << 4U) & 0x30U) | ((uint8_t)(tmp_in[1U] >> 4U) & 0x0FU)); /* b64_buff[0]{1..0} | b64_buff[1]{7..4} */
        b64_buff[j + 2U] = SYSTEMUTIL_TBX_ALGO_idxToBase64Char(((uint8_t)(tmp_in[1U] << 2U) & 0x3CU) | ((uint8_t)(tmp_in[2U] >> 6U) & 0x03U)); /* b64_buff[1]{3..0} | b64_buff[2]{7..6} */
        b64_buff[j + 3U] = SYSTEMUTIL_TBX_ALGO_idxToBase64Char(((uint8_t)(tmp_in[2U]) & 0x3FU)); /* b64_buff[2]{5..0} */

        /* bytes which are not to be decoded are transmitted as '=' */
        switch(bin_len - i)
        {
            case 1U: /* There is 2 characters encoded */
            {
                b64_buff[j + 2U] = '=';
                b64_buff[j + 3U] = '=';
            }
            break;

            case 2U: /* There is 1 character encoded */
            {
                b64_buff[j + 3U] = '=';
            }
            break;

            default:
            {
                /* Do not need to insert a padding character */
            }
            break;
        }

        /* Increase the index values */
        j+=4U;
        i+=3U;
    }


  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

/* ==============================================================================*/
/**
 * @brief Decrement the length of the buffer so that it is zero, or buff[len - 1] != '\0'
 *
 * @param buff The buffer containing data
 * @param len the length to be corrected
 */
/* ==============================================================================*/
static void SYSTEMUTIL_TBX_ALGO_consumetrailingnullsfrombuffer(const uint8_t * buff, uint32_t * len)
{
    uint32_t i = *len - 1U;

    while((*len != 0U) && ((uint8_t)'\0' == buff[i]))
    {
        i--;
        (*len)--;
    }
}

SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_SizeOfBinFromBase64(SYSTEMUTIL_CTX_Context ctx, uint32_t b64_len, const uint8_t * base64_buff, uint32_t * bin_len)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("ALGO_SizeOfBinFromBase64");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    /* Check input parameters */
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((base64_buff == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((bin_len == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_TBX_ALGO_consumetrailingnullsfrombuffer(base64_buff, &b64_len);
    SYSTEMUTIL_FAIL_IF(((b64_len) % 4U != 0U), SYSTEMUTIL_STATUS_INVALID_PARAMETER); /* Base64 encoded data should be a multiple of 4 bytes */

    SYSTEMUTIL_TBX_ALGO_sizeofbinfrombase64(ctx, b64_len, base64_buff, bin_len);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

/******************************************************************************/
/* ==============================================================================*/
/**
 * @brief Internal function to determine the size of the binary resulting from
 *        decoding the given Base64 encoded data.  The last 2 bytes identify
 *        how much padding was appended to the original binary data
 * @pre The caller should have validated all parameters
 *
 * @param ctx[in]          SYSTEMUTIL context
 * @param b64_len[in]      The number of Base64 encoded bytes
 * @param base64_buff[in]  The buffer containing the Base64 encoded bytes
 * @param bin_len[out]     The number of binary bytes required to perform the decode
 */
/* ==============================================================================*/
static void SYSTEMUTIL_TBX_ALGO_sizeofbinfrombase64(SYSTEMUTIL_CTX_Context ctx, uint32_t b64_len, const uint8_t * base64_buff, uint32_t * bin_len)
{
    E_ENTER("ALGO_sizeofbinfrombase64");

    if (0U != b64_len)
    {
        *bin_len = (3U * b64_len) / 4U;
        if ('=' == base64_buff[b64_len - 2U])
        {
            *bin_len -= 2U; /* Only 1 byte was encoded */
        }
        else
        {
            if ('=' == base64_buff[b64_len - 1U])
            {
                *bin_len -= 1U; /* Only 2 bytes was encoded */
            }
            else
            {
                /* No padding was appended to the data */
            }
        }
    }
    else
    {
        *bin_len = 0U; /* There was zero-length data encoded */
    }
}

/******************************************************************************/
/**
 * @brief Perform a reverse lookup of a rfc4648 character to a 6-bit value
 *
 * @param c The input character
 * @param p_fail_flag will be set to true if 0xFF is being returned, otherwise
 *        it is not modified
 *
 * @retval 0x00U..0x3FU = 6-bit value
 * @retval 0xFFU the character was not in the list
 */
static uint8_t Base64CharToIdx(uint8_t c, bool * p_fail_flag)
{
    /*
     * use the top 4 bits to identify an appropriate list of 16 possible values,
     * indexing this list by just the lowest 4 bits will return the original 6-bit
     * value / index into the rfc4648 lookup table, or 0xFFU to indicate that c is
     * not in the list of valid characters
     */
    const static const uint8_t rfc4648_punct[16] = {
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0x3EU, 0xFFU, 0xFFU, 0xFFU, 0x3FU}; /* 0x20..0x2F */
    const static const uint8_t rfc4648_numbers[16] = {
        0x34U, 0x35U, 0x36U, 0x37U, 0x38U, 0x39U, 0x3AU, 0x3BU,
        0x3CU, 0x3DU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU}; /* 0x30..0x3F */
    const static const uint8_t rfc4648_uppercase1[16] = {
        0xFFU, 0x00U, 0x01U, 0x02U, 0x03U, 0x04U, 0x05U, 0x06U,
        0x07U, 0x08U, 0x09U, 0x0AU, 0x0BU, 0x0CU, 0x0DU, 0x0EU}; /* 0x40..0x4F */
    const static const uint8_t rfc4648_uppercase2[16] = {
        0x0FU, 0x10U, 0x11U, 0x12U, 0x13U, 0x14U, 0x15U, 0x16U,
        0x17U, 0x18U, 0x19U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU}; /* 0x50..0x5F */
    const static const uint8_t rfc4648_lowercase1[16] = {
        0xFFU, 0x1AU, 0x1BU, 0x1CU, 0x1DU, 0x1EU, 0x1FU, 0x20U,
        0x21U, 0x22U, 0x23U, 0x24U, 0x25U, 0x26U, 0x27U, 0x28U}; /* 0x60..0x6F */
    const static const uint8_t rfc4648_lowercase2[16] = {
        0x29U, 0x2AU, 0x2BU, 0x2CU, 0x2DU, 0x2EU, 0x2FU, 0x30U,
        0x31U, 0x32U, 0x33U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU}; /* 0x70..0x7F */
    uint8_t idx;

    switch((uint8_t)(0xF0U & c))
    {
        case 0x20U: idx = rfc4648_punct[0x0FU & c];      break; /* '+'=0x2B '/'=0x2F */
        case 0x30U: idx = rfc4648_numbers[0x0FU & c];    break; /* '0'..'9' = 0x30..0x39 */
        case 0x40U: idx = rfc4648_uppercase1[0x0FU & c]; break; /* 'A'..'O' = 0x41..0x4F */
        case 0x50U: idx = rfc4648_uppercase2[0x0FU & c]; break; /* 'P'..'Z' = 0x50..0x5A */
        case 0x60U: idx = rfc4648_lowercase1[0x0FU & c]; break; /* 'a'..'o' = 0x61..0x6F */
        case 0x70U: idx = rfc4648_lowercase2[0x0FU & c]; break; /* 'p'..'z' = 0x70..0x7A */

        default: idx = 0xFFU; break;
    }

    if (0xFFU == idx)
    {
         /* The value of input c is not a valid rfc4648 character */
        *p_fail_flag = true;
    }

    return idx;
}

SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Base64ToBin(SYSTEMUTIL_CTX_Context ctx, const uint8_t * b64_buff, uint8_t * bin_buff, uint32_t b64_len, uint32_t bin_len)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    uint32_t i = 0U; /* input index */
    uint32_t j = 0U; /* output index */
    uint8_t tmp_in[4];
    bool fail_flag = false;
    uint32_t expected_len;

    E_ENTER("ALGO_Base64ToBin");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    /* Check input parameters */
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((b64_buff == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((bin_buff == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    /* consume any trailing null characters */
    SYSTEMUTIL_TBX_ALGO_consumetrailingnullsfrombuffer(b64_buff, &b64_len);
    SYSTEMUTIL_FAIL_IF(((b64_len) % 4U != 0U), SYSTEMUTIL_STATUS_INVALID_PARAMETER); /* Base64 encoded data should be a multiple of 4 bytes */

    /* Validate that the buffer is large enough to perform the decode */
    SYSTEMUTIL_TBX_ALGO_sizeofbinfrombase64(ctx, b64_len, b64_buff, &expected_len);
    SYSTEMUTIL_FAIL_IF((expected_len > bin_len), SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    if (0U != b64_len)
    {
        /* NOTE : If a non-rfc4648 character is provided then this will just result in garbage
         * in the output, therefore just keep track if we fail to get a match so that an decoding
         * error can be signalled to the caller
         */

        /* When decoding the main block repack the 4*6-bit values back into 3*8-bit values */
        while ((b64_len - i) > 4U)
        {
            tmp_in[0U] = Base64CharToIdx(b64_buff[i], &fail_flag);
            tmp_in[1U] = Base64CharToIdx(b64_buff[i + 1U], &fail_flag);
            tmp_in[2U] = Base64CharToIdx(b64_buff[i + 2U], &fail_flag);
            tmp_in[3U] = Base64CharToIdx(b64_buff[i + 3U], &fail_flag);

            bin_buff[j]      = (0xFCU & (uint8_t)(tmp_in[0] << 2U)) | (0x03U & (uint8_t)(tmp_in[1] >> 4U)); /* tmp_in[0]{5..0} tmp_in[1]{5..4} */
            bin_buff[j + 1U] = (0xF0U & (uint8_t)(tmp_in[1] << 4U)) | (0x0FU & (uint8_t)(tmp_in[2] >> 2U)); /* tmp_in[1]{3..0} tmp_in[2]{5..2} */
            bin_buff[j + 2U] = (0xC0U & (uint8_t)(tmp_in[2] << 6U)) | (0x3FU & (uint8_t)(tmp_in[3])); /* tmp_in[2]{1..0} tmp_in[3]{5..0} */

            /* Increase the index values */
            i+=4U;
            j+=3U;
        }

        /* When decoding the last 4 encoded bytes there may be less than 3 bytes of
         * data to be decoded, this is determined by the presence of the '=' padding
         * character:
         *     "xxxx" => 3 bytes to be decoded
         *     "xxx=" => 2 bytes to be decoded
         *     "xx==" => 1 byte to be decoded
         */

        tmp_in[0U] = Base64CharToIdx(b64_buff[i], &fail_flag);
        tmp_in[1U] = Base64CharToIdx(b64_buff[i + 1U], &fail_flag);

        bin_buff[j] = (0xFCU & (uint8_t)(tmp_in[0U] << 2U)) | (0x03U & (uint8_t)(tmp_in[1U] >> 4U)); /* tmp_in[0]{5..0} tmp_in[1]{5..4} */
        if ('=' == b64_buff[i + 2U])
        {
            /* only 1 byte was encoded */
        }
        else
        {
            tmp_in[2U] = Base64CharToIdx(b64_buff[i + 2U], &fail_flag);

            bin_buff[j + 1U] = (0xF0U & (uint8_t)(tmp_in[1U] << 4U)) | (0x0FU & (uint8_t)(tmp_in[2U] >> 2U)); /* tmp_in[1]{3..0} tmp_in[2]{5..2} */
            if ('=' == b64_buff[i + 3])
            {
                /* only 2 bytes were encoded */
            }
            else
            {
                tmp_in[3U] = Base64CharToIdx(b64_buff[i + 3U], &fail_flag);

                bin_buff[j + 2U] = (0xC0U & (uint8_t)(tmp_in[2U] << 6U)) | (0x3FU & (uint8_t)(tmp_in[3U])); /* tmp_in[2]{1..0} tmp_in[3]{5..0} */
            }
        }
    }
    else
    {
        /* Nothing to do */
    }

    status = (!fail_flag) ? SYSTEMUTIL_STATUS_OK : SYSTEMUTIL_STATUS_FAILED;

E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_TBX_ALGO_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("ALGO_Term");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    if (1U == g_ref_count)
    {
        /* insert code here */

        g_ref_count = 0U;
    }
    else
    {
        g_ref_count--;
    }

  E_EXIT:
    return status;
}



