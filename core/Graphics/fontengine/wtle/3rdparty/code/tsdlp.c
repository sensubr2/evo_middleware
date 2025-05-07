/*****************************************************************************
 *
 *  tsdlp.c  - Derived layout properties
 *
 *  Copyright (C) 2008 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"
#include "tsdlp.h"
#include "tsdlpdat.h"


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsUInt32
TsDLP_getProperties(TsUInt32 c)
{
    if(c < 0x10000)
    {
        /* return properties flags for characters in the BMP */
        return (tsDLPTrieData[(tsDLPTrieIndex[((c & TS_DLP_INDEX_MASK) >> TS_DLP_INDEX_SHIFT)] + (c & TS_DLP_OFFSET_MASK))]);
    }
    else
    {
        /* if non-BMP, then don't set any flags -- none of the living
           scripts in that range need them */
        return 0;
        /* Note that the non-BMP blocks for Cypriot Syllabary,
           Phonecian, and Kharosthi require bidi and/or shaping, but
           since these are dead scripts, and thus are unlikely to be
           used on a mobile device, we don't care. */
    }
}

/*lint -fpn */ /* turn off checking for NULL pointer issues */
