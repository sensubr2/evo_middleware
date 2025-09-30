/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Systems without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Database
*  File Name            : db_util.c
*  Author               : Dilip Kumar
*  Originated           : 04-Jun-2014
*
*  Description          : Implementation of DB Utility interfaces.
*
******************************************************************************/
#ifdef __cplusplus
    extern "C" {
#endif

/* General Includes */
#include "type.h"

/* Core Includes */
#include "apitype.h"

/* DB includes */
#include "db_util.h"

/******************************************************************************
 *  Function Name : DB_UTIL_HexByteToInt
 *****************************************************************************/
 /*!
 *  \brief          This function converts hexadecimal character to Decimal.
 *
 *  \param[IN]      hex_char - Hexadecimal character
 *
 *  \return         Converted decimal byte.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
UBYTE DB_UTIL_HexByteToDecimal(UBYTE hex_char)
{
    UBYTE return_val = 0U;

    if((hex_char >= (UBYTE)'0') &&
       (hex_char <= (UBYTE)'9'))
    {
        return_val = (hex_char - (UBYTE)'0');
    }
    else if((hex_char >= (UBYTE)'A') &&
            (hex_char <= (UBYTE)'F'))
    {
        return_val = ((hex_char + (UBYTE)0x0A) - (UBYTE)'A');
    }
    else if((hex_char >= (UBYTE)'a') &&
            (hex_char <= (UBYTE)'f'))
    {
        return_val = ((hex_char + (UBYTE)0x0A) - (UBYTE)'a');
    }

    return return_val;
}

LONG DB_UTIL_Atoi(UBYTE *string)
{
    LONG    number      = 0;
    SHORT   negive_flag = 1;
    USHORT  count       = 0;

    if (NULL != string)
    {
        /* Skip the backspace characters */
        while ((string[count] != '\0') && (string[count] == 0x08))
        {
            count ++;
        }

        /* Update the negative flag */
        if (string[count] == '-')
        {
            negive_flag = -1;
            count = count + 1;
        }

        while ((string[count] != '\0') && (string[count] != 0x08)
                && (string[count] >= '0') && (string[count] <= '9'))
        {
            number = 10 * number + (string[count] - '0');
            count ++;
        }
    }
    return (number * negive_flag);
}

long long int DB_UTIL_Atoll(UBYTE *string)
{
    long long   number      = 0;
    SHORT       negive_flag = 1;
    USHORT      count       = 0;

    if (NULL != string)
    {
        /* Skip the backspace characters */
        while ((string[count] != '\0') && (string[count] == 0x08))
        {
            count ++;
        }

        /* Update the negative flag */
        if (string[count] == '-')
        {
            negive_flag = -1;
            count = count + 1;
        }

        while ((string[count] != '\0') && (string[count] != 0x08)
                && (string[count] >= '0') && (string[count] <= '9'))
        {
            number = 10 * number + (string[count] - '0');
            count ++;
        }
    }
    return (number * negive_flag);
}

void DB_UTIL_HandleSpecialCharacters(UBYTE* string, UBYTE* format_string, USHORT *length_to_copy)
{
    UBYTE *p = NULL;
    USHORT length = 0;
    USHORT loop_index = 0;

    if (!string || !format_string || !length_to_copy)
    {
        if (length_to_copy)
        *length_to_copy = 0;

        return ;
    }

    for (p=string ; *p && loop_index < *length_to_copy ; p++,loop_index++)
    {
        /* Handle all possible 'C' control characters */
       switch (*p)
        {
            case '\n':  /* new line */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 'n';
                break;
            case '\t':  /* tab */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 't';
                break;
            case '\b':  /* backspace */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 'b';
                break;
            case '\a':  /* alert */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 'a';
                break;
            case '\f':  /* form feed */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 'f';
                break;
            case '\r':  /* carriage return */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = 'r';
                break;
            case '"':   /* double quote */
            case '\\':  /* backslash */
                format_string[length++] = '\\';
                loop_index++;
                format_string[length++] = *p;
                break;
            default:
                format_string[length++] = *p;
                break;
        }
    }

    format_string[length] = '\0';
    /* ULive02383093 : If the last character is a special character then the length
    copied is one greater than specified length */
    *length_to_copy = length;
    return ;
}

ULONG DB_UTIL_GetHash(const char* string)
{
    ULONG hash_num = 0;
    unsigned char temp_num;

        /* Convert string into one unique number */
        while ((temp_num = (unsigned char)*string++))
        {
            hash_num = temp_num + (hash_num<< 6) + (hash_num << 16) - hash_num;
        }

    return hash_num;
}


#ifdef __cplusplus
}
#endif
