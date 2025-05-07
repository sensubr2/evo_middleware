/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:  ASN.1 parsing and building functions 
 * Filename:     trll.c
 * Author:       Leonard
 * Date Created: 12/04/01
 *
 * Modification History
 * Date:     $Date:   Sep 19 2002 16:01:20  $
 * Version:  $Revision:   1.0  $
 * Release:  $ProjectRevision: 3.0.1.22 $
 *
 */ 
/*
 * Abstract Syntax Notation One, ASN.1
 * As defined in ISO/IS 8824 and ISO/IS 8825
 * This implements a subset of the above International Standards that
 * is sufficient to implement SNMP.
 *
 * Encodes abstract data types into a machine independent stream of bytes.
 *
 */
/**********************************************************************
    Copyright 1988, 1989, 1991, 1992 by Carnegie Mellon University

              All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the name of CMU not be
used in advertising or publicity pertaining to distribution of the
software without specific, written prior permission.  

CMU DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS SOFTWARE, INCLUDING
ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS, IN NO EVENT SHALL
CMU BE LIABLE FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR
ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS
SOFTWARE.
******************************************************************/

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trdefs.h"
#include "trasn1.h"
#include "trsnmp.h"
#include "trimpl.h"

/**********************************************************************
 ** asn_parse_int_short
 *
 *  DESCRIPTION: Pulls an int out of an ASN int type.
 *
 *  PARAMETERS: On entry, datalength is input as the number of valid bytes
 *      following "data".  On exit, it is returned as the number of valid bytes
 *      following the end of this object.
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *          of this object (i.e. the start of the next object).
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_int_short
 *
 *  PARAMETERS:         data(IN)	- pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes 
 *					  following 'data'; on exit number of
 *					  valid bytes following the end of
 *					  this object
 *                      type(OUT)	- asn type of object;
 *                      intp(IN/OUT) 	- pointer to start of output buffer;
 *                      intsize(IN)   	- size of output buffer.
 *
 *  DESCRIPTION: 	Pulls an int out of an ASN int type.
 *
 *  RETURNS:	Pointer to the first byte past the end of this object 
 *		(i.e. the start of the next object) on success NULL on
 *		failure.
 *
 */


unsigned char *
asn_parse_int_short (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type,/* OUT - asn type of object */
    int *intp,          /* IN/OUT - pointer to start of output buffer */
    int intsize)        /* IN - size of output buffer */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned char *bufp;
    int value = 0;
    unsigned long asn_length;

    bufp = data;
    if (intsize != sizeof (short))
    {
        tm_snmp_log_msg0 ("not int\n");
        return 0;
    }
    *type = *bufp++;
    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
    {
        tm_snmp_log_msg0 ("bad length\n");
        return 0;
    }
    if (asn_length > (unsigned long) intsize)
    {
        tm_snmp_log_msg0 ("I don't support such large integers\n");
        return 0;
    }

    *datalength -= (int) (asn_length + (bufp - data));
    if (*bufp & 0x80)
        value = -1;             /* integer is negative */

    while (asn_length--)
    {
        value <<= 8;
        value |= *bufp;
        bufp++;
    }
    *intp = value;
    return bufp;
}

/**********************************************************************
 ** asn_parse_int
 *
 *  DESCRIPTION: Pulls a long out of an ASN int type.
 *
 *  PARAMETERS: On entry, datalength is input as the number of valid bytes
 *      following "data".  On exit, it is returned as the number of valid bytes
 *      following the end of this object.
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *          of this object (i.e. the start of the next object).
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_int
 *
 *  PARAMETERS:         data(IN)	- pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes 
 *					  following 'data'; on exit number of
 *					  valid bytes following the end of
 *					  this object
 *                      type(OUT)	- asn type of object;
 *                      intp(IN/OUT) 	- pointer to start of output buffer;
 *                      intsize(IN)   	- size of output buffer.
 *
 *  DESCRIPTION: 	Pulls a long out of an ASN int type.
 *
 *  RETURNS:	Pointer to the first byte past the end of this object 
 *		(i.e. the start of the next object) on success NULL on
 *		failure.
 *
 */
unsigned char *
asn_parse_int (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type,/* OUT - asn type of object */
    long *intp,         /* IN/OUT - pointer to start of output buffer */
    int intsize)        /* IN - size of output buffer */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned char *bufp = data;
    unsigned long asn_length;
    long value = 0;

    if (intsize != sizeof (long))
    {
        if (intsize == sizeof (short))
            return (asn_parse_int_short (data, datalength, type,
                                         (int *) intp, sizeof (short)));
        else
        {
            tm_snmp_log_msg0 ("not long\n");
            return 0;
        }
    }
    if (*bufp != 2 && *bufp != 0x40)
    {
        tm_snmp_log_msg0 ("NOT INTEGER\n");
        return 0;
    }

    *type = *bufp++;
    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
    {
        tm_snmp_log_msg0 ("bad length\n");
        return 0;
    }

    if (asn_length > (unsigned long) intsize)
    {
        tm_snmp_log_msg0 ("I don't support such large integers\n");
        return 0;
    }
    *datalength -= (int) (asn_length + (bufp - data));
    if (*bufp & 0x80)
        value = -1;             /* integer is negative */

    while (asn_length--)
        value = (value << 8) | *bufp++;

    *intp = value;
    return bufp;
}

/**********************************************************************
 ** asn_parse_unsigned_int
 *
 *  DESCRIPTION: pulls an unsigned long out of an ASN int type.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_unsigned_int
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(OUT)       - asn type of object;
 *                      intp(IN/OUT)    - pointer to start of output buffer;
 *                      intsize(IN)     - size of output buffer.
 *
 *  DESCRIPTION:        Pulls an unsigned long out of an ASN int type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_unsigned_int (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type,/* OUT - asn type of object */
    unsigned long *intp,/* IN/OUT - pointer to start of output buffer */
    int intsize)        /* IN - size of output buffer */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned char *bufp = data;
    unsigned long asn_length;
    unsigned long value = 0;

    if (intsize != sizeof (long))
    {
        tm_snmp_log_msg0 ("not long\n");
        return 0;
    }
    *type = *bufp++;
    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
    {
        tm_snmp_log_msg0 ("bad length\n");
        return 0;
    }
    if (asn_length + (bufp - data) > ((unsigned long) *datalength))
    {
        tm_snmp_log_msg0 ("overflow of message\n");
        return 0;
    }
    if ((asn_length > (unsigned long) (intsize + 1)) ||
        ((asn_length == (unsigned long) (intsize + 1)) && *bufp != 0x00))
    {
        tm_snmp_log_msg0 ("I don't support such large integers\n");
        return 0;
    }
    *datalength -= (int) (asn_length + (bufp - data));
    if (*bufp & 0x80)
        value = -1;             /* integer is negative */
    while (asn_length--)
        value = (value << 8) | *bufp++;
    *intp = value;
    return bufp;
}

/**********************************************************************
 ** asn_build_int_short
 *
 *  DESCRIPTION: Builds an ASN object containing an integer.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_int_short
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)       	- asn type of object;
 *                      intp(IN)    	- pointer to start of output buffer;
 *                      intsize(IN)     - size of output buffer.
 *
 *  DESCRIPTION: 	Builds an ASN object containing an integer.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_int_short (
    unsigned char *data,/* IN - pointer to start of output buffer */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - asn type of object */
    int *intp,          /* IN - pointer to start of long integer */
    int intsize)        /* IN - size of *intp */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    int integer;
    unsigned short mask;
    int dummy;

    if (intsize != sizeof (short))
        return 0;

    integer = *intp;
/*
 * Truncate "unnecessary" bytes off of the most significant end 
 * of this 2's complement integer.
 * There should be no sequence of 9 consecutive 1's or 0's at the 
 * most significant end of the	integer.
 */
    mask = 0x1FF;
    dummy = ((8 * (sizeof (short) - 1)) - 1);
    mask <<= dummy;
    while ((((integer & mask) == 0) ||
            ((integer & mask) == mask)) && intsize > 1)
    {
        intsize--;
        integer <<= 8;
    }
    data = asn_build_header (data, datalength, type, intsize);
    if (data == 0)
        return 0;

    if (*datalength < intsize)
        return 0;

    *datalength -= intsize;
    mask = 0xFF;
    dummy = (8 * (sizeof (short) - 1));
    mask <<= dummy;
    /* mask is 0xFF000000 on a big-endian machine */
    while (intsize--)
    {
        *data++ = (unsigned char) ((integer & mask) >> dummy);
        integer <<= 8;
    }
    return data;
}

/**********************************************************************
 ** asn_build_int
 *
 *  DESCRIPTION: Builds an ASN object containing an integer.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_int
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      intp(IN)        - pointer to start of output buffer;
 *                      intsize(IN)     - size of output buffer.
 *
 *  DESCRIPTION:        Builds an ASN object containing an integer.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_int (
    unsigned char *data,/* IN - pointer to start of output buffer */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - asn type of object */
    long *intp,         /* IN - pointer to start of long integer */
    int intsize)        /* IN - size of *intp */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
#define RIDICULOUS_LENGTH	8
    long integer;
    unsigned long mask;
    int dummy;
    int strange_length;
/**
    unsigned long temp_data[RIDICULOUS_LENGTH];
**/
    unsigned long *temp_data;
    int p;

    temp_data = (unsigned long *)
        tm_snmp_malloc(RIDICULOUS_LENGTH * sizeof(long));
    if(!temp_data)
        return 0;

    if (intsize != sizeof (long))
    {
        if (intsize == sizeof (short))
            return (asn_build_int_short (data, datalength, type,
                                         (int *) intp, sizeof (short)));
        else
        {
            tm_snmp_free(temp_data);
            return 0;
        }
    }
    integer = *intp;
    /*
     * Truncate "unnecessary" bytes off of the most significant end of this
     * 2's complement integer.  There should be no sequence of 9
     * consecutive 1's or 0's at the most significant end of the
     * integer.
     */
    mask = 0x1FF;
    dummy = ((8 * (sizeof (long) - 1)) - 1);
    mask <<= dummy;
    /* mask is 0xFF800000 on a big-endian machine */

    while ((((integer & mask) == 0) ||
            ((integer & mask) == mask)) && intsize > 1)
    {
        intsize--;
        integer <<= 8;
    }
/*data = asn_build_header(data, datalength, type, intsize);*/
    if (*(data + 1) & 0x80)
    {
        strange_length = *(data + 1) & 7;
        if (strange_length > RIDICULOUS_LENGTH)
        {
            tm_snmp_log_msg1 ("Too long %d to build integer\n", 
                              strange_length);
            tm_snmp_free(temp_data);
            return 0;
        }
        for (p = 0; p < strange_length + 1; p++)
            temp_data[p] = *(data + 1 + p);
        *data++ = type;
        (*datalength)--;
        for (p = 0; p < strange_length + 1; p++)
            *(data + p) = (unsigned char) temp_data[p];
        data += strange_length + 1;
        *datalength -= strange_length + 1;
    }
    else
        data = asn_build_header (data, datalength, type, intsize);

    if (data == 0)
    {
        tm_snmp_free(temp_data);
        return 0;
    }

    if (*datalength < intsize)
    {
        tm_snmp_free(temp_data);
        return 0;
    }

    *datalength -= intsize;
    mask = 0xFF;
    dummy = (8 * (sizeof (long) - 1));
    mask <<= dummy;
    /* mask is 0xFF000000 on a big-endian machine */
    while (intsize--)
    {
        *data++ = (unsigned char) ((integer & mask) >> dummy);
        integer <<= 8;
    }
    tm_snmp_free(temp_data);
    return data;
}

/**********************************************************************
 ** asn_build_unsigned_int
 *
 *  DESCRIPTION: Builds an ASN object containing an integer.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_unsigned_int
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      intp(IN)        - pointer to start of output buffer;
 *                      intsize(IN)     - size of output buffer.
 *
 *  DESCRIPTION:        Builds an ASN object containing an integer.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_unsigned_int (
    unsigned char *data,/* IN - pointer to start of output buffer */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - asn type of object */
    unsigned long *intp,/* IN - pointer to start of long integer */
    int intsize)        /* IN - size of *intp */
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned long integer;
    unsigned long mask;
    int add_null_byte = 0;
    int dummy;

    if (intsize != sizeof (long))
        return 0;

    integer = *intp;
    mask = 0xFF;
    dummy = (8 * (sizeof (long) - 1));
    mask <<= dummy;
    /* mask is 0xFF000000 on a big-endian machine */
    if ((unsigned char) ((integer & mask) >> (8 * (sizeof (long) - 1))) & 0x80)
    {
        /* if MSB is set */
        add_null_byte = 1;
        intsize++;
    }
/*
 * Truncate "unnecessary" bytes off of the most significant end 
 * of this 2's complement integer.
 * There should be no sequence of 9 consecutive 1's or 0's at 
 * the most significant end of the integer.
 */
    mask = 0x1FF;
    dummy = ((8 * (sizeof (long) - 1)) - 1);
    mask <<= dummy;
    /* mask is 0xFF800000 on a big-endian machine */

    while ((((integer & mask) == 0) ||
            ((integer & mask) == mask)) && intsize > 1)
    {
        intsize--;
        integer <<= 8;
    }
    data = asn_build_header (data, datalength, type, intsize);
    if (data == 0)
        return 0;

    if (*datalength < intsize)
        return 0;

    *datalength -= intsize;
    if (add_null_byte == 1)
    {
        *data++ = '\0';
        intsize--;
    }
    mask = 0xFF;
    dummy = (8 * (sizeof (long) - 1));
    mask <<= dummy;
    /* mask is 0xFF000000 on a big-endian machine */
    while (intsize--)
    {
        *data++ =
            (unsigned char) ((integer & mask) >> (8 * (sizeof (long) - 1)));
        integer <<= 8;
    }
    return data;
}

/**********************************************************************
 ** asn_parse_string
 *
 *  DESCRIPTION: Pulls an octet string out of an ASN octet string type.
 *               "string" is filled with the octet string.
 *
 *  PARAMETERS: On entry, datalength is input as the number of valid bytes
 *      following "data".  On exit, it is returned as the number of valid
 *      bytes following the beginning of the next object.
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *          of this object (i.e. the start of the next object).
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_string
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(OUT)       - asn type of object;
 *                      string(IN/OUT)  - pointer to start of output buffer;
 *                      strlength(IN/OUT)- size of output buffer.
 *
 *  DESCRIPTION: 	Pulls an octet string out of an ASN octet string type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_string (
    unsigned char *data,  /* IN - pointer to start of object */
    int *datalength,      /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type,  /* OUT - asn type of object */
    unsigned char *string,/* IN/OUT - pointer to start of output buffer */
    int *strlength)       /* IN/OUT - size of output buffer */
{
/*
 * ASN.1 octet string ::= primstring | cmpdstring
 * primstring ::= 0x04 asnlength byte {byte}*
 * cmpdstring ::= 0x24 asnlength string {string}*
 */
    unsigned char *bufp;
    unsigned long asn_length;

    bufp = data;
    *type = *bufp++;

    bufp = asn_parse_length (bufp, &asn_length);

    if (bufp == 0)
    {
        tm_snmp_log_msg0("asn_parse_length returned 0\n");
        return 0;
    }

    if (asn_length + (bufp - data) > (unsigned long) *datalength)
    {
        tm_snmp_log_msg0 ("overflow of message\n");
        return 0;
    }
/*bin_copy((char *)bufp, (char *)string, (int)asn_length);*/
    tm_snmp_bcpy ((char *) string, (char *) bufp, (int) asn_length);
    *strlength = (int) asn_length;
    *datalength -= (int) (asn_length + (bufp - data));

    return /*(unsigned char *) */ (bufp + (int) asn_length);
}

/**********************************************************************
 ** asn_build_string
 *
 *  DESCRIPTION: Builds an ASN octet string object containing the input string.
 *      On entry, datalength is input as the number of valid bytes following
 *      "data".  On exit, it is returned as the number of valid bytes
 *      following the beginning of the next object.
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *      of this object (i.e. the start of the next object).
 *      Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_string
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      string(IN) 	- pointer to start of output buffer;
 *                      strlength(IN)	- size of inpput buffer.
 *
 *  DESCRIPTION:        Pulls an octet string out of an ASN octet string type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_string (
    unsigned char *data,  /* IN - pointer to start of object */
    int *datalength,      /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type,   /* IN - ASN type of string */
    unsigned char *string,/* IN - pointer to start of input buffer */
    int strlength)        /* IN - size of input buffer */
{
/*
 * ASN.1 octet string ::= primstring | cmpdstring
 * primstring ::= 0x04 asnlength byte {byte}*
 * cmpdstring ::= 0x24 asnlength string {string}*
 * This code will never send a compound string.
 */
    data = asn_build_header (data, datalength, type, strlength);
    if (data == 0)
        return 0;

    if (*datalength < strlength)
        return 0;

/*bin_copy((char *)string, (char *)data, strlength);*/
    tm_snmp_bcpy ((char *) data, (char *) string, strlength);
    *datalength -= strlength;

    return (data + strlength);
}

/**********************************************************************
 ** asn_parse_header
 *
 *  DESCRIPTION: interprets the ID and length of the current object.
 *
 *  PARAMETERS: On entry, datalength is input as the number of valid bytes
 *      following "data".  On exit, it is returned as the number of valid
 *      bytes in this object following the id and length.
 *
 *  RETURN: Returns a pointer to the first byte of the contents of this object.
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_header
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(OUT)       - asn type of object;
 *
 *  DESCRIPTION: 	Interprets the ID and length of the current object.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_header (
    unsigned char *data,  /* IN - pointer to start of object */
    int *datalength,      /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type)  /* OUT - ASN type of object */
{
    unsigned char *bufp;
    int header_len;
    unsigned long asn_length;

    bufp = data;
    /* this only works on data types < 30, i.e. no extension octets */
    if (IS_EXTENSION_ID (*bufp))
    {
        tm_snmp_log_msg0 ("can't process ID >= 30\n");
        return 0;
    }
    *type = *bufp;
    bufp = asn_parse_length (bufp + 1, &asn_length);
    if (bufp == 0)
    {
        tm_snmp_log_msg0 ("asn_parse_length returned 0\n");
        return 0;
    }
    header_len = (int) (bufp - data);
    if (((unsigned long) header_len) + asn_length
        > (unsigned long) *datalength)
    {
        tm_snmp_log_msg0 ("asn length too long\n");
        return 0;
    }
    *datalength = (int) asn_length;

    return bufp;
}

/**********************************************************************
 ** asn_build_header
 *
 *  DESCRIPTION: Builds an ASN header for an object with the ID and
 * length specified.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   in this object following the id and length.
 *
 *  This only works on data types < 30, i.e. no extension octets.
 *  The maximum length is 0xFFFF;
 *
 *  PARAMETERS:
 *
 *  RETURN:  Returns a pointer to the first byte of the contents of this
 *      object.
 *      Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_header
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      length(IN)      - length of object;
 *
 *  DESCRIPTION: 	Builds an ASN header for an object with the ID and
 * 			length specified.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_header (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - ASN type of object */
    int length)         /* IN - length of object */
{
    if (*datalength < 1)
        return 0;

    *data++ = type;
    (*datalength)--;

    return (asn_build_length (data, datalength, length));
}

/**********************************************************************
 ** asn_build_sequence
 *
 *  DESCRIPTION: Builds an ASN header for a sequence with the ID and
 * length specified.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   in this object following the id and length.
 *
 *  This only works on data types < 30, i.e. no extension octets.
 *  The maximum length is 0xFFFF;
 *
 *  PARAMETERS:
 *
 *  RETURN: Returns a pointer to the first byte of the contents of this object.
 *  Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_build_sequence
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      type(IN)        - asn type of object;
 *                      length(IN)      - length of object;
 *
 *  DESCRIPTION:        Builds an ASN header for a sequence with the ID and
 *                      length specified.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_sequence (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char type, /* IN - ASN type of object */
    int length)         /* IN - length of object */
{
    if (*datalength == 0)
    {
        *data++ = type;
        *data++ = (unsigned char) (0x02 | ASN_LONG_LEN);
        *data++ = 0;
        *data++ = 0;
        return data;
    }
    *datalength -= 4;
    if (*datalength < 0)
    {
        *datalength += 4;       /* fix up before we fail */
        return 0;
    }
    *data++ = type;
    *data++ = (unsigned char) (0x02 | ASN_LONG_LEN);
    *data++ = (unsigned char) ((length >> 8) & 0xFF);
    *data++ = (unsigned char) (length & 0xFF);

    return data;
}

/**********************************************************************
 ** asn_parse_length
 *
 *  DESCRIPTION: Interprets the length of the current object.
 *
 *  PARAMETERS: On exit, length contains the value of this length field.
 *
 *  RETURN: Returns a pointer to the first byte after this length
 *          field (aka: the start of the data field).
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_length
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(OUT)	- value of length field.
 *
 *  DESCRIPTION: 	Interprets the length of the current object.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_length (
    unsigned char *data,        /* IN - pointer to start of length field */
    unsigned long *length)      /* OUT - value of length field */
{
    unsigned char lengthbyte = *data;

    if (lengthbyte & ASN_LONG_LEN)
    {
        lengthbyte &= ~ASN_LONG_LEN;    /* turn MSb off */
        if (lengthbyte == 0)
        {
            tm_snmp_log_msg0 ("We don't support indefinite lengths\n");
            return 0;
        }
        if (lengthbyte > sizeof (long))
        {
            tm_snmp_log_msg0 ("we can't support data lengths that long\n");
            return 0;
        }
/*	bin_copy((char *)data + 1, (char *)length, (int)lengthbyte);*/
        tm_snmp_bcpy ((char *) length, (char *) data + 1, (int) lengthbyte);
        *length = ntohl (*length);
        *length >>= (8 * ((sizeof *length) - lengthbyte));

        return data + lengthbyte + 1;
    }
    else
    {                           /* short asnlength */
        *length = (unsigned long) lengthbyte;

        return (data + 1);
    }
}

/**********************************************************************
 **  asn_build_length
 *
 *  DESCRIPTION:
 *
 *  PARAMETERS:
 *
 *  RETURN:
 *
***********************************************************************/
/*
 ** asn_build_length
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      length(IN)      - length of object;
 *
 *  DESCRIPTION:        Builds an ASN header for an object with the 
 *                      length specified.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_length (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    int length)         /* IN - length of object */
{
    unsigned char *start_data = data;

    /* no indefinite lengths sent */
    if (length < 0x80)
    {
        if (*datalength < 1)
        {
            tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) length;
    }
    else if (length <= 0xFF)
    {
        if (*datalength < 2)
        {
            tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) (0x01 | ASN_LONG_LEN);
        *data++ = (unsigned char) length;
    }
    else
    {                           /* 0xFF < length <= 0xFFFF */
        if (*datalength < 3)
        {
            tm_snmp_log_msg0 ("build_length\n");
            return 0;
        }
        *data++ = (unsigned char) (0x02 | ASN_LONG_LEN);
        *data++ = (unsigned char) ((length >> 8) & 0xFF);
        *data++ = (unsigned char) (length & 0xFF);
    }
    *datalength -= (int) (data - start_data);
    return data;

}

/**********************************************************************
 ** asn_parse_objid
 *
 *  DESCRIPTION: pulls an object indentifier out of an ASN object identifier
 *      type. "objid" is filled with the object identifier.
 *
 *  PARAMETERS: On entry, datalength is input as the number of valid bytes
 *      following "data".  On exit, it is returned as the number of valid bytes
 *      following the beginning of the next object.
 *
 *  RETURN: Returns a pointer to the first byte past the end
 *          of this object (i.e. the start of the next object).
 *          Returns NULL on any error.
 *
***********************************************************************/
/*
 ** asn_parse_objid
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *			type(OUT)	- ASN type of object;
 *			objid(IN/OUT)	- pointer to start of output buffer;
 *			objidlength(IN/OUT)- number of sub-id's in objid.
 *
 *  DESCRIPTION: 	Pulls an object indentifier out of an ASN object 
 *			identifier type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_objid (
    unsigned char *data,/* IN - pointer to start of object */
    int *datalength,    /* IN/OUT - number of valid bytes left in buffer */
    unsigned char *type,/* OUT - ASN type of object */
    oid * objid,        /* IN/OUT - pointer to start of output buffer */
    int *objidlength)   /* IN/OUT - number of sub-id's in objid */
{
/*
 * ASN.1 objid ::= 0x06 asnlength subidentifier {subidentifier}*
 * subidentifier ::= {leadingbyte}* lastbyte
 * leadingbyte ::= 1 7bitvalue
 * lastbyte ::= 0 7bitvalue
 */
    unsigned char *bufp;
    oid *oidp;
    unsigned long subidentifier;
    long length;
    unsigned long asn_length;

    bufp = data;
    oidp = objid + 1;
    *type = *bufp++;

    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
        return 0;
    if (asn_length + (bufp - data) > (unsigned long) *datalength)
    {
        tm_snmp_log_msg0 ("overflow of message\n");
        return 0;
    }
    *datalength -= (int) asn_length + (int) (bufp - data);

/* Handle invalid object identifier encodings of the form 06 00 robustly */
    if (asn_length == 0)
        objid[0] = objid[1] = 0;

    length = asn_length;
    (*objidlength)--;           /* account for expansion of first byte */
    while (length > 0 && (*objidlength)-- > 0)
    {
        subidentifier = 0;
        do
        {                       /* shift and add in low order 7 bits */
            subidentifier =
                (subidentifier << 7) + (*(unsigned char *) bufp & ~ASN_BIT8);
            length--;
        }

/* last byte has high bit clear */
        while (*(unsigned char *) bufp++ & ASN_BIT8);

        if (subidentifier > (unsigned long) MAX_SUBID)
        {
            tm_snmp_log_msg0 ("subidentifier too long\n");
            return 0;
        }
        *oidp++ = (oid) subidentifier;
    }

    /*
     * The first two subidentifiers are encoded into the first component
     * with the value (X * 40) + Y, where:
     *  X is the value of the first subidentifier.
     *  Y is the value of the second subidentifier.
     */
    subidentifier = (unsigned long) objid[1];
    if (subidentifier == 0x2B)
    {
        objid[0] = 1;
        objid[1] = 3;
    }
    else
    {
        objid[1] = (unsigned char) (subidentifier % 40);
        objid[0] = (unsigned char) ((subidentifier - objid[1]) / 40);
    }

    *objidlength = (int) (oidp - objid);
    return bufp;
}



#if 0                           /* old asn_build_objid  */
/*
 * asn_build_objid - Builds an ASN object identifier object containing the
 * input string.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the beginning of the next object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 */
/*
 ** asn_build_objid
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *                      type(IN)        - ASN type of object;
 *                      objid(IN)	- pointer to start of output buffer;
 *                      objidlength(IN)	- number of sub-id's in objid.
 *
 *  DESCRIPTION:       	Builds an ASN object identifier object containing the
 * 			input string.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_objid (unsigned char *data, int *datalength,
                 unsigned char type, oid * objid, int objidlength)
/* 
data		IN - pointer to start of object 
datalength	IN/OUT - number of valid bytes left in buffer 
type		IN - ASN type of object 
objid		IN - pointer to start of input buffer 
objidlength	IN - number of sub-id's in objid 
*/
{
/*
 * ASN.1 objid ::= 0x06 asnlength subidentifier {subidentifier}*
 * subidentifier ::= {leadingbyte}* lastbyte
 * leadingbyte ::= 1 7bitvalue
 * lastbyte ::= 0 7bitvalue
 */
    unsigned char buf[TM_SNMP_MAX_NAME_LEN ];
    unsigned char *bp = buf;
    oid *op = objid;
    int asnlength;
    unsigned long subid, mask, testmask;
    int bits, testbits;

    if (objidlength < 2)
    {
        *bp++ = 0;
        objidlength = 0;
    }
    else
    {
/* is unsigned char big enough ? */
        *bp++ = (unsigned char) (op[1] + (op[0] * 40));

        objidlength -= 2;
        op += 2;
    }

    while (objidlength-- > 0)
    {
        subid = *op++;
        if (subid < 127)        /* off by one? */
            *bp++ = (unsigned char) subid;
        else
        {
            mask = 0x7F;        /* handle subid == 0 case */
            bits = 0;
            /* testmask *MUST* !!!! be of an unsigned type */
            for (testmask = 0x7F, testbits = 0; testmask != 0;
                 testmask <<= 7, testbits += 7)
            {
                if (subid & testmask)
                {               /* if any bits set */
                    mask = testmask;
                    bits = testbits;
                }
            }
            /* mask can't be zero here */
            for (; mask != 0x7F; mask >>= 7, bits -= 7)
            {
                /* fix a mask that got truncated above */
                if (mask == 0x1E00000L)
                    mask = 0xFE00000L;
                *bp++ = (unsigned char) (((subid & mask) >> bits) | ASN_BIT8);
            }
            *bp++ = (unsigned char) (subid & mask);
        }
    }
    asnlength = (int) (bp - buf);
    data = asn_build_header (data, datalength, type, asnlength);
    if (data == 0)
        return 0;
    if (*datalength < asnlength)
        return 0;
/*bin_copy((char *)buf, (char *)data, asnlength);*/
    snmp_bcpy ((char *) data, (char *) buf, asnlength);
    *datalength -= asnlength;
    return data + asnlength;
}
#endif /* 0    * */

/*
 * asn_build_objid - Builds an ASN object identifier object containing the
 * input string.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the beginning of the next object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.

  unsigned char * asn_build_objid(
      unsigned char     *data         IN - pointer to start of object
      int        *datalength   IN/OUT - number of valid bytes left in buffer
      int        type         IN - asn type of object
      oid        *objid        IN - pointer to start of input buffer
      int         objidlength  IN - number of sub-id's in objid
 */
unsigned char *
asn_build_objid (unsigned char *data, int *datalength,
                 unsigned char type, oid * objid, int objidlength)
{
/*
 * ASN.1 objid ::= 0x06 asnlength subidentifier {subidentifier}*
 * subidentifier ::= {leadingbyte}* lastbyte
 * leadingbyte ::= 1 7bitvalue
 * lastbyte ::= 0 7bitvalue
 */
    int asnlength;
    register oid *op = objid;
/***
    unsigned char objid_size[TM_SNMP_MAX_NAME_LEN ];
***/
    unsigned char *objid_size;
    register unsigned long objid_val;
    unsigned long first_objid_val;
    register int i;

    objid_size = (unsigned char *)
        tm_snmp_malloc(TM_SNMP_MAX_NAME_LEN * sizeof(char));
    if(!objid_size)
        return NULL;
    /* check if there are at least 2 sub-identifiers */
    if (objidlength < 2)
    {
        /* there are not, so make OID have two with value of zero */
        objid_val = 0;
        objidlength = 2;
    }
    else
    {
        /* combine the first two values */
        objid_val = (op[0] * 40) + op[1];
        op += 2;
    }
    first_objid_val = objid_val;

/* calculate the number of bytes needed to store the encoded value */
    for (i = 1, asnlength = 0;;)
    {
        if (objid_val < (unsigned) 0x80)
        {
            objid_size[i] = 1;
            asnlength += 1;
        }
        else if (objid_val < (unsigned) 0x4000)
        {
            objid_size[i] = 2;
            asnlength += 2;
        }
        else if (objid_val < (unsigned) 0x200000)
        {
            objid_size[i] = 3;
            asnlength += 3;
        }
        else if (objid_val < (unsigned) 0x10000000)
        {
            objid_size[i] = 4;
            asnlength += 4;
        }
        else
        {
            objid_size[i] = 5;
            asnlength += 5;
        }
        i++;
        if (i >= (int) objidlength)
            break;
        objid_val = *op++;
    }

    /* store the ASN.1 tag and length */
    data = asn_build_header (data, datalength, type, asnlength);
/**if(_asn_build_header_check("build objid", data, *datalength, asnlength))**/
    if (data == 0)
    {
        tm_snmp_free(objid_size);
        return NULL;
    }

    /* store the encoded OID value */
    for (i = 1, objid_val = first_objid_val, op = objid + 2;
         i < (int) objidlength; i++)
    {
        if (i != 1)
            objid_val = *op++;
        switch (objid_size[i])
        {
        case 1:
            *data++ = (unsigned char) objid_val;
            break;

        case 2:
            *data++ = (unsigned char) ((objid_val >> 7) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 3:
            *data++ = (unsigned char) ((objid_val >> 14) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 4:
            *data++ = (unsigned char) ((objid_val >> 21) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 14) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;

        case 5:
            *data++ = (unsigned char) ((objid_val >> 28) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 21) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 14) & 0x7f) | 0x80);
            *data++ = (unsigned char) (((objid_val >> 7) & 0x7f) | 0x80);
            *data++ = (unsigned char) (objid_val & 0x07f);
            break;
        }
    }

    /* return the length and data ptr */
    *datalength -= asnlength;
    tm_snmp_free(objid_size);
    return data;
}


/*
 * asn_parse_null - Interprets an ASN null type.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the beginning of the next object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 */
/*
 ** asn_parse_null
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *                      type(OUT)       - ASN type of object;
 *
 *  DESCRIPTION:        Pulls NULL out of an ASN object
 *                      identifier type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_null (unsigned char *data, int *datalength, unsigned char *type)
/*
data 		IN - pointer to start of object 
datalength 	IN/OUT - number of valid bytes left in buffer 
type 		OUT - ASN type of object 
*/
{
/*
 * ASN.1 null ::= 0x05 0x00
 */
    unsigned char *bufp = data;
    unsigned long asn_length;

    *type = *bufp++;
    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
        return 0;

    if (asn_length != 0)
    {
        tm_snmp_log_msg0 ("Malformed NULL\n");
        return 0;
    }
    *datalength -= (int) (bufp - data);

    return /*(unsigned char *) */ (bufp + (int) asn_length);
}


/*
 * asn_build_null - Builds an ASN null object.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the beginning of the next object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 */
/*
 ** asn_build_null
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *                      type(OUT)       - ASN type of object;
 *
 *  DESCRIPTION:        Pulls NULL out of an ASN object
 *                      identifier type.
 *
 *  RETURNS:    Builds an ASN null object.
 *
 */

unsigned char *
asn_build_null (unsigned char *data, int *datalength, unsigned char type)
/*
data 		IN - pointer to start of object 
datalength 	IN/OUT - number of valid bytes left in buffer 
type 		IN - ASN type of object 
*/
{
/*
 * ASN.1 null ::= 0x05 0x00
 */
    return asn_build_header (data, datalength, type, 0);
}

/*
 * asn_parse_unsigned_int64 - pulls a 64 bit unsigned long out of an ASN int
 * type.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 */
/*
 ** asn_parse_unsigned_int64
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *                      type(OUT)       - ASN type of object;
 *                      cp(IN/OUT)  	- pointer to counter64 struct;
 *                      countersize(IN)	- size of output buffer.
 *
 *  DESCRIPTION:        Pulls a 64 bit unsigned long out of an ASN int type.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_parse_unsigned_int64 (
    unsigned char *data, int *datalength, unsigned char *type,
    struct counter64 *cp, int countersize)
/*
data 		IN - pointer to start of object 
datalength 	IN/OUT - number of valid bytes left in buffer 
type 		OUT - asn type of object 
cp 			IN/OUT -pointer to counter struct 
countersize IN - size of output buffer 
*/
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned char *bufp = data;
    unsigned long asn_length;
    unsigned long low = 0, high = 0;
    int intsize = 4;

    if (countersize != sizeof (struct counter64))
    {
        tm_snmp_log_msg0 ("not right size\n");
        return 0;
    }
    *type = *bufp++;
    bufp = asn_parse_length (bufp, &asn_length);
    if (bufp == 0)
    {
        tm_snmp_log_msg0 ("bad length\n");
        return 0;
    }
    if (asn_length + (bufp - data) > (unsigned long) *datalength)
    {
        tm_snmp_log_msg0 ("overflow of message\n");
        return 0;
    }
    if ((asn_length > (unsigned long) ((intsize * 2) + 1)) ||
        ((asn_length == (unsigned long) ((intsize * 2) + 1)) && *bufp != 0x00))
    {
        tm_snmp_log_msg0 ("I don't support such large integers\n");
        return 0;
    }
    *datalength -= (int) asn_length + (int) (bufp - data);
    if (*bufp & 0x80)
    {
        low = -1;               /* integer is negative */
        high = -1;
    }

    while (asn_length--)
    {
        high = (high << 8) | ((low & 0xFF000000L) >> 24);
        low = (low << 8) | *bufp++;
    }
    cp->low = low;
    cp->high = high;

    return bufp;
}


/*
 * asn_build_unsigned_int64 - builds an ASN object containing a 64 bit integer.
 *  On entry, datalength is input as the number of valid bytes following
 *   "data".  On exit, it is returned as the number of valid bytes
 *   following the end of this object.
 *
 *  Returns a pointer to the first byte past the end
 *   of this object (i.e. the start of the next object).
 *  Returns NULL on any error.
 */
/*
 ** asn_build_unsigned_int64
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      datalength(IN/OUT)- value of length field;
 *                      type(OUT)       - ASN type of object;
 *                      cp(IN/OUT)      - pointer to counter64 struct;
 *                      countersize(IN) - size of output buffer.
 *
 *  DESCRIPTION:        Builds an ASN object containing a 64 bit int.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
asn_build_unsigned_int64 (
    unsigned char *data, int *datalength, unsigned char type,
    struct counter64 *cp, int countersize)
/*
data 		IN - pointer to start of object 
datalength 	IN/OUT - number of valid bytes left in buffer 
type 		OUT - asn type of object 
cp 			IN/OUT -pointer to counter struct 
countersize IN - size of output *intp 
*/
{
/*
 * ASN.1 integer ::= 0x02 asnlength byte {byte}*
 */
    unsigned long low, high;
    unsigned long mask, mask2;
    int add_null_byte = 0;
    int intsize;
    int dummy1, dummy2;

    if (countersize != sizeof (struct counter64))
        return 0;

    intsize = 8;
    low = cp->low;
    high = cp->high;
    mask = 0xFF;
    dummy1 = (8 * (sizeof (long) - 1));
    mask <<= dummy1;
    /* mask is 0xFF000000 on a big-endian machine */
    if ((unsigned char) ((high & mask) >> dummy1) & 0x80)
    {
        /* if MSB is set */
        add_null_byte = 1;
        intsize++;
    }
    /*
     * Truncate "unnecessary" bytes off of the most significant end of this 2's
     * complement integer.
     * There should be no sequence of 9 consecutive 1's or 0's at the most
     * significant end of the integer.
     */
    mask2 = 0x1FF;
    dummy2 = ((8 * (sizeof (long) - 1)) - 1);
    mask2 <<= dummy2;
/* mask2 is 0xFF800000 on a big-endian machine */
    while ((((high & mask2) == 0) || ((high & mask2) == mask2)) && intsize > 1)
    {
        intsize--;
        high = (high << 8) | ((low & mask) >> dummy1);
        low <<= 8;
    }
    data = asn_build_header (data, datalength, type, intsize);
    if (data == 0)
        return 0;

    if (*datalength < intsize)
        return 0;

    *datalength -= intsize;
    if (add_null_byte == 1)
    {
        *data++ = '\0';
        intsize--;
    }
    while (intsize--)
    {
        *data++ = (unsigned char) ((high & mask) >> dummy1);
        high = (high << 8) | ((low & mask) >> dummy1);
        low <<= 8;
    }
    return data;
}


/**********************************************************************
 ** snmp_parse_var_op
 *
 *  DESCRIPTION:
 *
 *  PARAMETERS:
 *
 *  RETURN:
 *
***********************************************************************/
/*
 ** snmp_parse_var_op
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      var_name(OUT)	- OID of variable;
 *                      var_name_len(IN/OUT)- length of var_name;
 *                      var_val_type(OUT)- type of variable;
 *                      var_val_len(OUT)- length of variable;
 *			var_val(OUT)	- pointer to ASN1 encoded value 
 *				 	  of variable.
 *
 *  DESCRIPTION:        Parses a list of varbinds.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
snmp_parse_var_op (
    unsigned char *data, /* IN - pointer to the start of object */
    oid * var_name,      /* OUT - object id of variable */
    int *var_name_len,   /* IN/OUT - length of variable name */
    unsigned char *var_val_type,/* OUT - type of variable (int or octet
                                    string) (one byte) */
    int *var_val_len,    /* OUT - length of variable */
    unsigned char **var_val,    /* OUT - pointer to ASN1 encoded value of
                                   variable */
    int *listlength)     /* IN/OUT - number of valid bytes left in
                            var_op_list */
{
    unsigned char var_op_type;
    int var_op_len = *listlength;
    unsigned char *var_op_start = data;
    unsigned char *var_val_start;

    data = asn_parse_header (data, &var_op_len, &var_op_type);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("asn_parse_header error\n");
        return 0;
    }
    if (var_op_type != (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR))
        return 0;

    data = asn_parse_objid (data, &var_op_len, &var_op_type,
                            var_name, var_name_len);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("asn_parse_objid error\n");
        return 0;
    }
    if (var_op_type !=
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OBJECT_ID))
        return 0;

    var_val_start = data;
    *var_val = data;            /* save pointer to this object */
    /* find out what type of object this is */
    data = asn_parse_header (data, &var_op_len, var_val_type);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("asn_parse_header error\n");
        return 0;
    }
    data += var_op_len;
    *var_val_len = (int) (data - var_val_start);
    *listlength -= (int) (data - var_op_start);

    return data;
}

/**********************************************************************
 ** snmp_build_var_op
 *
 *  DESCRIPTION:
 *
 *  PARAMETERS:
 *
 *  RETURN:
 *
***********************************************************************/
/*
 ** snmp_build_var_op
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      var_name(IN)    - OID of variable;
 *                      var_name_len(IN)- length of var_name;
 *                      var_val_type(IN)- type of variable;
 *                      var_val_len(IN) - length of variable;
 *                      var_val(IN)     - value of variable;
 *			listlength(IN/OUT)- number of valid bytes left in
 *					  output buffer.
 *
 *  DESCRIPTION:        Builds a list of varbinds.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
snmp_build_var_op (
    unsigned char *data,/* IN - pointer to the beginning of output buffer */
    oid * var_name,     /* IN - object id of variable */
    int *var_name_len,  /* IN - length of object id */
    unsigned char var_val_type, /* IN - type of variable */
    int var_val_len,    /* IN - length of variable */
    unsigned char *var_val,     /* IN - value of variable */
    int *listlength)    /* IN/OUT - number of valid bytes left in
                           output buffer */
{
    int dummyLen, headerLen;
    unsigned char *dataPtr;
    dummyLen = *listlength;
    dataPtr = data;
    data += 4;
    dummyLen -= 4;
    if (dummyLen < 0)
        return 0;

    headerLen = (int) (data - dataPtr);
    *listlength -= headerLen;
    data = asn_build_objid (
        data, listlength,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OBJECT_ID),
        var_name, *var_name_len);
    if (data == 0)
        return 0;

    switch (var_val_type)
    {
    case ASN_INTEGER:
        data = asn_build_int (
            data, listlength, var_val_type, (long *) var_val, var_val_len);
        break;

    case TM_SNMP_GAUGE:
    case TM_SNMP_COUNTER:
    case TM_SNMP_TIMETICKS:
    case TM_SNMP_UINTEGER:
        data = asn_build_unsigned_int (
            data, listlength, var_val_type, (unsigned long *) var_val,
            var_val_len);
        break;

    case TM_SNMP_COUNTER64:
        data = asn_build_unsigned_int64 (
            data, listlength, var_val_type, (struct counter64 *) var_val,
            var_val_len);
        break;

    case ASN_OCTET_STR:
    case TM_SNMP_IPADDRESS:
    case TM_SNMP_OPAQUE:
    case TM_SNMP_NSAP:
        data = asn_build_string (
            data, listlength, var_val_type, var_val, var_val_len);
        break;

    case ASN_OBJECT_ID:

        data = asn_build_objid (
            data, listlength, var_val_type, (oid *) var_val, var_val_len);
        break;

    case ASN_NULL:
        data = asn_build_null (data, listlength, var_val_type);
        break;

    case TM_SNMP_NOSUCHOBJECT:
    case TM_SNMP_NOSUCHINSTANCE:
    case TM_SNMP_ENDOFMIBVIEW:
        data = asn_build_null (data, listlength, var_val_type);
        break;

    default:
        return 0;
    }

    if (data == 0)
        return 0;

    dummyLen = (int) ((data - dataPtr) - headerLen);
    asn_build_sequence (
        dataPtr, (int *) &dummyLen,
        (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR), dummyLen);
    return data;
}


/**********************************************************************
 ** snmp_auth_parse
 *
 *  DESCRIPTION: Parse the authentication portion of the data
 *                  SEQUENCE {version INTEGER {version-1 (0)},
 *                            community OCTET STRING,
 *                            data ANY}
 *                  
 *
 *  PARAMETERS:
 *
 *  RETURN:
 *
***********************************************************************/
/*
 ** snmp_auth_parse
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      length(IN/OUT)	- on entry, number of valid bytes 
 *					  following 'data'; on exit number of
 *					  valid bytes following the end of
 *					  this object
 *                      sid(OUT)	- community string;
 *                      slen(OUT)	- pointer to length of community;
 *                      version(OUT)    - pointer to SNMP version.
 *
 *  DESCRIPTION:        Pulls out a community and version fields.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
snmp_auth_parse (
    unsigned char *data, int *length,
    unsigned char *sid, int *slen, long *version)
{
    unsigned char type;

    data = asn_parse_header (data, length, &type);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("bad header\n");
        return 0;
    }
    if (type != (ASN_SEQUENCE | ASN_CONSTRUCTOR))
    {
        tm_snmp_log_msg0 ("wrong auth header type\n");
        return 0;
    }
    data = asn_parse_int (data, length, &type, version, sizeof (*version));
    if (data == 0)
    {
        tm_snmp_log_msg0 ("bad parse of version\n");
        return 0;
    }
    data = asn_parse_string (data, length, &type, sid, slen);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("bad parse of community\n");
        return 0;
    }
    sid[*slen] = '\0';
    return data;
}

/**********************************************************************
 ** snmp_auth_build
 *
 *  DESCRIPTION:
 *
 *  PARAMETERS:
 *
 *  RETURN:
 *
***********************************************************************/
/*
 ** snmp_auth_build
 *
 *  PARAMETERS:         data(IN)        - pointer to the input block;
 *                      length(IN/OUT)  - on entry, number of valid bytes
 *                                        following 'data'; on exit number of
 *                                        valid bytes following the end of
 *                                        this object
 *                      sid(IN)	        - community string; 
 *                      slen(IN)	- pointer to length of community;
 *                      version(IN)     - pointer to SNMP version;
 *			messagelen(IN)	- total; message length
 *
 *  DESCRIPTION:        Builds a community and version fields.
 *
 *  RETURNS:    Pointer to the first byte past the end of this object
 *              (i.e. the start of the next object) on success NULL on
 *              failure.
 *
 */

unsigned char *
snmp_auth_build (unsigned char *data, int *length,
                 unsigned char *sid, int *slen, long *version, int messagelen)
{
    data = asn_build_sequence (
        data, length, (unsigned char) (ASN_SEQUENCE | ASN_CONSTRUCTOR),
        messagelen + *slen + 5);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("buildheader err\n");
        return 0;
    }
    data = asn_build_int (
        data, length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_INTEGER),
        version, sizeof (*version));
    if (data == 0)
    {
        tm_snmp_log_msg0 ("buildint err\n");
        return 0;
    }
    data = asn_build_string (
        data, length,
        (unsigned char) (ASN_UNIVERSAL | ASN_PRIMITIVE | ASN_OCTET_STR),
        sid, *slen);
    if (data == 0)
    {
        tm_snmp_log_msg0 ("buildstring err\n");
        return 0;
    }
    return data;
}
