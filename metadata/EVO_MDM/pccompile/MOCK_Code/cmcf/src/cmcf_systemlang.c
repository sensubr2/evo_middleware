/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/**
 * @file systemlang.c
 */

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

#include "systemlang.h"


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/* The current encoding of the SYSTEMLANG_ISO639 means that each character in an
   ISO639-2 code requires 5 bits starting from the lsb. */
#define SYSTEMLANG_NUM_BITS_IN_ENCODED_CHAR (5u)        /**< @brief The number of bits used to store each character of an ISO639-2 code in a SYSTEMLANG_ISO639 number. */
#define SYSTEMLANG_LAST_ENCODED_CHAR_MASK   (0x001Fu)   /**< @brief Masks this right-most encoded character character from the SYSTEMLANG_ISO639 number. */


/******************************************************************************
 *  GLOBAL VARIABLES                                                          *
 ******************************************************************************/


/******************************************************************************
 *  LOCAL VARIABLES                                                           *
 ******************************************************************************/
/* Keep the following lists in alphabetical order */
/* If you update this list then remember to update */
/* the forward declarations for the languages in systemlang.h */
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any           = SYSTEMLANG_ANY;
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none          = SYSTEMLANG_NONE;

const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english       = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_french        = SYSTEMLANG_TO_NUMBER('f', 'r', 'e');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_german        = SYSTEMLANG_TO_NUMBER('g', 'e', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew        = SYSTEMLANG_TO_NUMBER('h', 'e', 'b');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean        = SYSTEMLANG_TO_NUMBER('k', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese    = SYSTEMLANG_TO_NUMBER('p', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian       = SYSTEMLANG_TO_NUMBER('r', 'u', 's');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish       = SYSTEMLANG_TO_NUMBER('s', 'p', 'a');

static const SYSTEMLANG_ISO639_CODE f_systemlang_iso_639_code_any =
{
    { (uint8_t)'*', (uint8_t)'*', (uint8_t)'*' }
};

static const SYSTEMLANG_ISO639_CODE f_systemlang_iso_639_code_none =
{
    { (uint8_t)' ', (uint8_t)' ', (uint8_t)' ' }
};



/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */



/* ========================================================================== *
 *                           *** GLOBAL FUNCTIONS ***                         */

/** @link SYSTEMLANG_Set SYSTEMLANG_Set @endlink */
SYSTEM_STATUS SYSTEMLANG_Set(SYSTEMLANG_ISO639 *dest,
                             const SYSTEMLANG_ISO639 *src)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    if((dest != NULL) && (src != NULL))
    {
        *dest = *src;
        status = SYSTEMLANG_STATUS_OK;
    }
    return status;
}



/** @link SYSTEMLANG_Compare SYSTEMLANG_Compare @endlink */
SYSTEM_STATUS SYSTEMLANG_Compare(const SYSTEMLANG_ISO639 *language1,
                                 const SYSTEMLANG_ISO639 *language2,
                                 bool *result)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    if((language1 != NULL) && (language2 != NULL) && (result != NULL))
    {
        *result = ((*language1) == (*language2));
        status = SYSTEMLANG_STATUS_OK;
    }
    return status;
}

/** @link SYSTEMLANG_Serialize SYSTEMLANG_Serialize @endlink */
SYSTEM_STATUS SYSTEMLANG_Serialize(const SYSTEMLANG_ISO639 *language,
                                   uint8_t *buffer,
                                   int *size)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    if((buffer != NULL) && (size != NULL))
    {
        if(*size >= SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE)
        {
            buffer[0] = (uint8_t)((*language) & 0x00FFu);
            buffer[1] = (uint8_t)(((*language) & 0xFF00u) >> 8);

            *size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
            status = SYSTEMLANG_STATUS_OK;
        }
        else
        {
            status = SYSTEMLANG_STATUS_INVALIDPARAM;
        }
    }
    return status;
}

/** @link SYSTEMLANG_DeSerialize SYSTEMLANG_DeSerialize @endlink */
SYSTEM_STATUS SYSTEMLANG_DeSerialize(uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    /* keep MISRA happy */
    buffer = buffer;

    if((buffer != NULL) && (language != NULL) && (size != NULL))
    {
        if(*size >= SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE)
        {
            *language = (uint16_t)buffer[0] + (uint16_t)((uint16_t)buffer[1] << 8);

            *size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
            status = SYSTEMLANG_STATUS_OK;
        }
        else
        {
            status = SYSTEMLANG_STATUS_INVALIDPARAM;
        }
    }
    return status;
}

/** @link SYSTEMLANG_DebugName SYSTEMLANG_DebugName @endlink */
SYSTEM_STATUS SYSTEMLANG_DebugName(const SYSTEMLANG_ISO639 *language,
                                   char **name)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_INVALIDPARAM;

    if((language != NULL) && (name != NULL))
    {
        *name = "";
        status = SYSTEMLANG_STATUS_OK;
    }
    return status;
}

/** @link SYSTEMLANG_GetSerializedSize SYSTEMLANG_GetSerializedSize @endlink */
SYSTEM_STATUS SYSTEMLANG_GetSerializedSize(const SYSTEMLANG_ISO639 *language, int *size)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_OK;

    if((language != NULL) && (size != NULL))
    {
        *size = SYSTEMLANG_MIN_SERIALIZE_BUFFER_SIZE;
    }
    else
    {
        status = SYSTEMLANG_STATUS_INVALIDPARAM;
    }

    return(status);
}

/** @link SYSTEMLANG_MapIso639 SYSTEMLANG_MapIso639 @endlink */
SYSTEM_STATUS SYSTEMLANG_MapIso639(const uint8_t *iso639, SYSTEMLANG_ISO639 *language)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_OK;
    uint8_t i;
    uint8_t iso_lang[3];

    if ((iso639 != NULL) && (language != NULL))
    {
        for (i = 0U ; i < 3U ; i++)
        {
            /* Convert input character to lower case */
            iso_lang[i] = (uint8_t)tolower((int)iso639[i]);

            /* Check that each character is in the range 'a' to 'z' */
            if ((iso_lang[i] < (uint8_t)'a') || (iso_lang[i] > (uint8_t)'z'))
            {
                status = SYSTEMLANG_STATUS_INVALIDPARAM;
                break;
            }
        }

        /* This website is useful for looking up ISO639-2 codes and also
           shows which countries have multiple codes:

           http://www.loc.gov/standards/iso639-2/php/English_list.php
        */

        if (status == SYSTEMLANG_STATUS_OK)
        {
            /* handle alternative ISO639-2 coding:
               - "deu" is also valid for German ("ger")
               - "cym" is also valid for Welsh ("wel")
               - "nld" is also valid for Dutch ("dut")
               - "fra" is also valid for French ("fre") */
            if (strncmp((char*)iso_lang, "deu", 3u) == 0)
            {
                strncpy((char*)iso_lang, "ger", 3u);
            }
            else if (strncmp((char*)iso_lang, "cym", 3u) == 0)
            {
                strncpy((char*)iso_lang, "wel", 3u);
            }
            else if (strncmp((char*)iso_lang, "nld", 3u) == 0)
            {
                strncpy((char*)iso_lang, "dut", 3u);
            }
            else if (strncmp((char*)iso_lang, "fra", 3u) == 0)
            {
                strncpy((char*)iso_lang, "fre", 3u);
            }
            else
            {
                /* All ok */
            }
            *language = SYSTEMLANG_TO_NUMBER(iso_lang[0], iso_lang[1], iso_lang[2]);
        }
    }
    else
    {
        status = SYSTEMLANG_STATUS_INVALIDPARAM;
    }
    return status;
}

/** @link SYSTEMLANG_GetIso639Code SYSTEMLANG_GetIso639Code @endlink */
SYSTEM_STATUS SYSTEMLANG_GetIso639Code(SYSTEMLANG_ISO639 language, SYSTEMLANG_ISO639_CODE *iso639)
{
    SYSTEM_STATUS status = SYSTEMLANG_STATUS_OK;
    uint8_t ii;

    if (iso639 == NULL)
    {
        status = SYSTEMLANG_STATUS_INVALIDPARAM;
    }
    else if (language == SYSTEMLANG_ANY)
    {
        *iso639 = f_systemlang_iso_639_code_any;
    }
    else if (language == SYSTEMLANG_NONE)
    {
        *iso639 = f_systemlang_iso_639_code_none;
    }
    else
    {
        for (ii = 0u; ii < SYSTEMLANG_BYTES_IN_ISO639_CODE; ii++)
        {
            /* The SYSTEMLANG_ISO639 value contains encoded versions of each of
               the 3 characters that make up an ISO639-2 language code.

               The encoding reduces the size of each character from 8 bits to 5.
               This is done by subtracting 'a' (97 or 0x61) from the ASCII value.

               The macro SYSTEMLANG_TO_NUMBER() is used to convert ISO639-2
               language codes into SYSEMLANG_ISO639 values.

               The encoded characters are packed thus:


               SYSTEMLANG_ISO639_CODE array:

               [0] = 'e'
               [1] = 'n'
               [2] = 'g'

               SYSEMLANG_ISO639 value:

               bits  0 - 4  : 1st encoded character ('e')
               bits  5 - 9  : 2nd encoded character ('n')
               bits 10 - 14 : 3rd encoded character ('g')
               bit     15   : Reserved

               bit  : 15   14 13 12 11 10     9  8  7  6  5     4  3  2  1  0
               Value:  0    0  0  1  1  0     0  1  1  0  1     0  0  1  0  0
               char :            'g'               'n'               'e'

               SYSEMLANG_ISO639 = 0 00110 01101 00100 = 0x19A4
            */
            iso639->code[ii] = (uint8_t)(language & SYSTEMLANG_LAST_ENCODED_CHAR_MASK);
            iso639->code[ii] += (uint8_t)'a';
            language >>= SYSTEMLANG_NUM_BITS_IN_ENCODED_CHAR;

            /* Check should not be needed once the macro SYSTEMLANG_TO_NUMBER is
               removed from the header.
               This macro allows potentially invalid SYSTEMLANG values to be
               generated by users of the library. */
            if ((iso639->code[ii] < (uint8_t)'a') || (iso639->code[ii] > (uint8_t)'z'))
            {
                status = SYSTEMLANG_STATUS_INVALIDPARAM;
                break;
            }
        }
    }

    return status;
}


