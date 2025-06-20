/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Resource Pool                                       *
*  Task/Module Name    :  util                                                *
*  File Name           :  resourcepoolutil.c                                              *
*  Author              :  Pranay J                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. Clearcase for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/
#include <string.h>
#include "resourcepool.h"
#include "resourcepoolutil.h"

void ResourcePoolUtil_GetLongFromByteArray(_in_ UBYTE *data, _out_ uint32_t *value)
{
    uint32_t tmp32;
    memcpy(value,data,sizeof(uint32_t));
    tmp32 = *value;
#ifndef CPU_BIG_ENDIAN
    ((UBYTE *)value)[3] = ((UBYTE *)&tmp32)[0];
    ((UBYTE *)value)[2] = ((UBYTE *)&tmp32)[1];
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp32)[2];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp32)[3];
#endif
}

void ResourcePoolUtil_GetShortFromByteArray(_in_ UBYTE *data, _out_ USHORT *value)
{
    USHORT tmp16;
    memcpy(value,data,sizeof(USHORT));
    tmp16 = *value;
#ifndef CPU_BIG_ENDIAN
    ((UBYTE *)value)[1] = ((UBYTE *)&tmp16)[0];
    ((UBYTE *)value)[0] = ((UBYTE *)&tmp16)[1];
#endif
}

