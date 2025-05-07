/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This module has decriptor utility implementation functions.
 */


/* General includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "device.h"


#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

#include "descutils.h"

#define BYTE_SIZE               (1)
#define SHORT_SIZE              (2)
#define LONG_SIZE               (4)

#define BITS_IN_BYTES           (8)
#define BITS_IN_SHORT           (16)
#define BITS_IN_THREE_BYTES     (24)
#define BITS_IN_LONG            (32)

/*******************************************************************************
 *
 *  Function Name : RetrieveByteFromDescriptor
 *  Description   :     Retrieves a Byte from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : UBYTE The UBYTE required
 *
 ******************************************************************************/
UBYTE RetrieveByteFromDescriptor(UBYTE *inbytes, USHORT *bits_processed)
{
     UBYTE outval = 0;

     outval = (UBYTE)(inbytes[*bits_processed]);
    *bits_processed += BYTE_SIZE;

     return (outval);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveShortFromDescriptor
 *  Description   :     Retrieves Short from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Short required
 *
 ******************************************************************************/
USHORT RetrieveShortFromDescriptor(UBYTE *inbytes, USHORT *bits_processed)
{
     USHORT outval = 0;

    outval = (USHORT)((USHORT)((inbytes[*bits_processed]) << BITS_IN_BYTES) | (inbytes[*bits_processed + 1]));
    *bits_processed += SHORT_SIZE;

     return (outval);
}

/*******************************************************************************
 *
 *  Function Name : RetrieveLongFromDescriptor
 *  Description   :     Retrieves a Long from an array of bytes
 *
 *  Parameters    :     UBYTE *inbytes Pointer to the start of the array of bytes
 *                         USHORT *bits_processed Pointer to the number of bits processed from array
 *  Changes       : USHORT *bits_processed Pointer to the number of bits processed from array
 *  Returns       : USHORT The Long required
 *
 ******************************************************************************/
ULONG RetrieveLongFromDescriptor(UBYTE *inbytes, USHORT *bits_processed)
{
     ULONG outval = 0;

    outval = (ULONG)((ULONG)((inbytes[*bits_processed]) << BITS_IN_THREE_BYTES) | (ULONG)((inbytes[*bits_processed + 1]) << BITS_IN_SHORT) |\
                                         (ULONG)((inbytes[*bits_processed + 2]) << BITS_IN_BYTES) | (inbytes[*bits_processed + 3]));
    *bits_processed += LONG_SIZE;

     return (outval);
}


/*******************************************************************************
 *
 *  Function Name : AddLongToDescriptor
 *  Description   : Adds a Long to the descriptor.
 *
 *  Parameters    :     *desc, value, *bytes_added
 *
 *  Returns       : none
 *
 ******************************************************************************/
void AddLongToDescriptor(UBYTE *desc, ULONG value, USHORT* bytes_added)
{
    desc[*bytes_added] = (UBYTE)((value & 0xFF000000)>>24);
    (*bytes_added)++;
    desc[*bytes_added] = (UBYTE)((value & 0x00FF0000)>>16);
    (*bytes_added)++;
    desc[*bytes_added] = (UBYTE)((value & 0x0000FF00)>>8);
    (*bytes_added)++;
    desc[*bytes_added] = (UBYTE)(value & 0x000000FF);
    (*bytes_added)++;
}

/*******************************************************************************
 *
 *  Function Name : AddShortToDescriptor
 *  Description   : Adds a short to the descriptor.
 *
 *  Parameters    : *desc, value, *bytes_added
 *
 *  Returns       : none
 *
 ******************************************************************************/
void AddShortToDescriptor(UBYTE *desc, USHORT value, USHORT* bytes_added)
{
    desc[*bytes_added] = (UBYTE)((value & 0xFF00)>>8);
    (*bytes_added)++;
    desc[*bytes_added] = (UBYTE)(value & 0x00FF);
    (*bytes_added)++;
}

/*******************************************************************************
 *
 *  Function Name : AddByteToDescriptor
 *  Description   : Adds a byte to the descriptor.
 *
 *  Parameters    : *desc, value, *bytes_added
 *
 *  Returns       : none
 *
 ******************************************************************************/
void AddByteToDescriptor(UBYTE *desc, UBYTE value, USHORT* bytes_added)
{
    desc[*bytes_added] = value;
    (*bytes_added)++;
}

/*******************************************************************************
 *
 *  Function Name : AddByteStreamToDescriptor
 *  Description   : Adds a byte stream to the descriptor.
 *
 *  Parameters    : *desc, value, byte_stream_len, *bytes_added
 *
 *  Returns       : none
 *
 ******************************************************************************/
void AddByteStreamToDescriptor(UBYTE *desc,UBYTE *byte_stream,UBYTE byte_stream_len,USHORT* bytes_added)
{
    memcpy(&desc[*bytes_added],byte_stream,byte_stream_len);
    (*bytes_added) += byte_stream_len;
}

