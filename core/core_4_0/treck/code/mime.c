/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core
*  Task/Module Name    :    
*  File Name           :    Mime.c
*  Author              :    Chris Power
*  Creation Date       :    04/11/02
*
*  Description         :    This file contains base 64 (MIME) encodeing
*                      :    routines
*
*                      :    See RFC 2045 for full description.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   POWERC  $$Date:   Dec 17 2002 10:06:40  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "enqutils.h"

#define MAX_BASE64_NUM          (64)
#define PADDING_CHAR            ('=')
#define BASE64_CHARS_PER_3BYTES (4)
#define BYTES_PER_4BASE64_CHARS (3)

static USHORT GetBase64Char(UBYTE ch);
static USHORT MimeDecodeStringLength(UBYTE *p_in_string);
static void MimeDecodeString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string, USHORT *out_string_len);


/* base 64 encoding character set */
static UBYTE base64charset[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
/* base 64 encoding byte mask */
static ULONG base64mask[] = {0x00fc0000, 0x0003f000, 0x00000fc0, 0x0000003f};
/* base 64 encoding/decoding rotatikon mask */
static UBYTE base64rotate[] = {18,12,6,0};

/*******************************************************************************
 *
 *  Function Name : MimeEncodeStringLength
 *  Description   : This funciton will return the length of a string after it
 *                : has been base 64 (MIME) encoded
 *
 *  Parameters    : USHORT in_string_len
 *  Changes       : 
 *  Returns       : USHORT
 * 
 ******************************************************************************/
USHORT MimeEncodeStringLength(USHORT in_string_len)
{
    USHORT out_string_length = (USHORT)((in_string_len / BYTES_PER_4BASE64_CHARS) * BASE64_CHARS_PER_3BYTES);

    while(out_string_length % BASE64_CHARS_PER_3BYTES)
        out_string_length++;

    return(out_string_length);
}

/*******************************************************************************
 *
 *  Function Name : MimeEncodeString
 *  Description   : This function will base 64 (MIME) encode a string passed to
 *                : it.  It is assumed that the p_out_string is a pointer to a
 *                : buffer of size equal or greater than the soze returned by a
 *                : call to the MimeEncodeStringLength() function.
 *
 *                : See RFC 2045 for full description.
 *
 *  Parameters    : UBYTE *p_in_string      - data to encode
 *                : USHORT in_string_len    - length of encode data
 *                : UBYTE *p_out_string     - pointer to output buffer
 *  Changes       : 
 *  Returns       : void
 * 
 ******************************************************************************/
void MimeEncodeString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string)
{
    ULONG encode_bytes; /* encode of three bytes at a time */
    USHORT multiplier;  /* counter 3->0 */
    USHORT cnt;         /* count of valid entries in encode loop */
    USHORT v = 0;       /* base 64 char count 1->4 */
    USHORT i = 0;       /* input string index */
    USHORT j = 0;       /* output string index */

    while(i < in_string_len)
    {
        cnt = 0;
        multiplier = BYTES_PER_4BASE64_CHARS;
        encode_bytes = 0;

        do
        {
            multiplier--;
            if(i < in_string_len)
            {
                encode_bytes += (ULONG)(p_in_string[i++]) << (BITS_IN_BYTE * multiplier);

                cnt++;
            }
        }while(multiplier != 0);

        cnt++;

        for(v = 0; v < cnt; v++)
        {
            p_out_string[j++] = base64charset[(encode_bytes &
                                               base64mask[v % BASE64_CHARS_PER_3BYTES]) >>
                                              base64rotate[v % BASE64_CHARS_PER_3BYTES]];
        }
    }

    while(j % BASE64_CHARS_PER_3BYTES)
        p_out_string[j++] = PADDING_CHAR;

    p_out_string[j++] = STRING_TERMINATOR;
}

/*******************************************************************************
 *
 *  Function Name : MimeDecodeStringLength
 *  Description   : This funciton will return the length of a string after it
 *                : has been decoded from base 64, the length is not exact but
 *                : rather an estimate, it may be up to two bytes too long.
 *
 *  Parameters    : USHORT in_string_len
 *  Changes       : 
 *  Returns       : USHORT
 * 
 ******************************************************************************/
static USHORT MimeDecodeStringLength(UBYTE *p_in_string)
{
    USHORT in_string_len = (USHORT)strlen((char*)p_in_string);

    return((USHORT)((in_string_len / BASE64_CHARS_PER_3BYTES) * BYTES_PER_4BASE64_CHARS));
}

/*******************************************************************************
 *
 *  Function Name : MimeDecodeString
 *  Description   : This function will decode a string passed to it (p_in_string)
 *                : that is base 64 encoded. It is assumed that the p_out_string
 *                : is a pointer to a buffer of size equal or greater than the
 *                : size returned by a call to the MimeEncodeStringLength()
 *                : function with the p_in_string.
 *
 *                : See RFC 2045 for full description.
 *
 *  Parameters    : UBYTE *p_in_string
 *                : USHORT in_string_len
 *                : UBYTE *p_out_string
 *                : USHORT *out_string_len
 *  Changes       : 
 *  Returns       : void
 * 
 ******************************************************************************/
static void MimeDecodeString(UBYTE *p_in_string, USHORT in_string_len, UBYTE *p_out_string, USHORT *out_string_len)
{
    ULONG c = 0;
    ULONG char_val;
    USHORT i = 0;
    USHORT j = 0;
    USHORT v = 0;
    BOOLEAN end = FALSE;

    if((in_string_len % BASE64_CHARS_PER_3BYTES) != 0)
    {
        p_out_string[0] = STRING_TERMINATOR;
        *out_string_len = 0;
        return;
    }
    
    while(i < in_string_len)
    {
        c = 0;
        end = FALSE;

        for(v = 0; v < BASE64_CHARS_PER_3BYTES; v++)
        {
            if(p_in_string[i] == PADDING_CHAR)
            {
                end = TRUE;
                break;
            }

            if((char_val = (ULONG)GetBase64Char(p_in_string[i])) <= MAX_BASE64_NUM)
                c |= (char_val << base64rotate[i % BASE64_CHARS_PER_3BYTES]);
            else
                end = TRUE;
            i++;
        }

        if((j + 3) <= *out_string_len)
        {
            p_out_string[j++] = (UBYTE)((c & 0x00ff0000) >> 16);
            p_out_string[j++] = (UBYTE)((c & 0x0000ff00) >> 8);
            p_out_string[j++] = (UBYTE) (c & 0x000000ff);
        }

        if(end == TRUE)
            break;
    }

    if(j < *out_string_len)
    {
        switch(*out_string_len - j)
        {
            case 2:
                p_out_string[j++] = (UBYTE)((c & 0x00ff0000) >> 16);
                /* fall thorough */
            case 1:
                p_out_string[j++] = (UBYTE)((c & 0x0000ff00) >> 8);
                break;
            default:
                break;
        }
    }

    *out_string_len = j;
}

/*******************************************************************************
 *
 *  Function Name : GetBase64Char
 *  Description   : This funciton will return the base 64 number associated
 *                : with a base 64 encoded character.
 *
 *  Parameters    : UBYTE ch
 *  Changes       : 
 *  Returns       : USHORT
 * 
 ******************************************************************************/
static USHORT GetBase64Char(UBYTE ch)
{
    USHORT i;

    for(i = 0; i < MAX_BASE64_NUM; i++)
    {
        if(base64charset[i] == ch)
            break;
    }

    return(i);
}

