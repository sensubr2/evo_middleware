/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999
 * Copyright Treck Incorporated 1997, 1998, 1999
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Treck memchr "C" library function
 *
 * Filename: trmemchr.c
 * Author: Emmanuel
 * Date Created: 02/23/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:50  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 
#include "trsocket.h"

void TM_FAR * tfMemChr( const    void TM_FAR * pBuf,
                                 int           nByte,
                        unsigned int           uCount )
{
             void TM_FAR * pResult;
    unsigned int           uPos;

    pResult = (void TM_FAR *)0;
    if (pBuf != (const void TM_FAR *)0)
    {
        for (uPos = 0; uPos < uCount; uPos++)
        {
            if (    ((const unsigned char TM_FAR *)pBuf)[uPos]
                 == (unsigned char)nByte )
            {
                pResult = (void TM_FAR *)
                            &((const unsigned char TM_FAR *)pBuf)[uPos];
                break;
            }
        }
    }
    return pResult;
}
