/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <errno.h>
#include "systemstring.h"
#include "systemstring_systemlang.h"

/*-------------------------------------- Function Definitions ---------------------------------------*/

SYSTEM_STATUS SYSTEMSTRING_DeSerializeLangObject(const uint8_t *buffer,
                                     SYSTEMLANG_ISO639 *language,
                                     int *size)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;

    /* MISRA */
    buffer = buffer;

    if((buffer != NULL) && (language != NULL) && (size != NULL))
    {
        if(*size >= SYSTEMSTRING_LANG_MIN_SERIALIZE_BUFFER_SIZE)
        {
            *language = (uint16_t)buffer[0] + (uint16_t)((uint16_t)buffer[1] << 8);

            *size = SYSTEMSTRING_LANG_MIN_SERIALIZE_BUFFER_SIZE;
            status = SYSTEMSTRING_STATUS_OK;
        }
        else
        {
            status = SYSTEMSTRING_STATUS_INVALID_PARAMETER;
        }
    }
    return status;
}




