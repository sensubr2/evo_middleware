
/*****************************************************************************
*  Copyright (c) 2008 : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core version 4.0
*  Task/Module Name    :    System
*  File Name           :    sysutils.c
*  Author              :    Dilip
*  Creation Date       :	20/12/2008
*
*  Description         :    Implements the system utilities
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "ucos.h"

/* Intermodule includes */
#include "sysutils.h"


/*******************************************************************************
 *
 *  Function Name : GetBitPositionInUshort
 *  Description   : Returns the bit set in the Unsigned Short
 *
 *  Parameters    : USHORT
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT GetBitPositionInUshort(USHORT value)
{
    static const ULONG bit_num[9] = {
      /*0   1   2   3   4   5   6   7   8 */
        0u, 0u, 1u, 0u, 2u, 0u, 0u, 0u, 3u,
    };
    USHORT bit_set = 0u;

    if(value > 0xffu)
    {
        bit_set += 8u;
        value >>= 8u;
    }

    if(value > 0xfu)
    {
        bit_set += 4u;
        value >>= 4u;
    }

    /* The current code can lead to array out of bounds if the value is >8. Since the array is predefined
       with values and max array index is 8, added below condition to avoid array out of bounds */
    if(value <= 8)
    {
        bit_set += (USHORT)bit_num[value];
    }
    else
    {
        bit_set = 0;
    }
    return bit_set;
}

/*******************************************************************************
 *
 *  Function Name : GetULongFromBuffer
 *  Description   : Retrieves a ULong from an array of bytes
 *
 *  Parameters    : Input - UBYTE *inbuff Pointer to the start of the array of bytes
 *                  Input/Output - USHORT *bytes_processed Pointer to the number of bytes
 *                                          processed from array
 *  Changes       :
 *  Returns       : The parsed ULONG data will be returned
 *
 ******************************************************************************/
ULONG GetULongFromBuffer(UBYTE *inbuff, UBYTE *pbytes_processed)
{
    ULONG outval;

    outval = (ULONG)((inbuff[pbytes_processed[0]] * LONG_OFFSET_VALUE)
            + (inbuff[pbytes_processed[0] + 1] * SHORT_OFFSET_VALUE)
            + (inbuff[pbytes_processed[0] + 2] * BYTE_OFFSET_VALUE)
            + (inbuff[pbytes_processed[0] + 3]));
    pbytes_processed[0] += BYTES_IN_ULONG;
    return (outval);
}
 /*ULive01745546*/
/*******************************************************************************
 *
 *  Function Name : ExtractSequence
 *  Description   : This function is the custom implementation of atoi for 32 bit unsigned int.
 *  Parameters    : string to be converted to uint.
 *
 *  Changes       :
 *  Returns       : uint32_t    Status. 0 if OK.
 *
 ******************************************************************************/
ULONG ConvertAsciiToUnsignedint(UBYTE *str)
{
    USHORT i;
    ULONG num=0;

    for(i=0;str[i];i++)
    {
        if(str[i]==' ')
        {
            continue;
        }
        else
        {
            break;
        }

    }

    for(;str[i] && str[i]>='0' && str[i]<='9';i++)
    {
        num=num*10 + str[i]-'0';
    }
    return num;

}

