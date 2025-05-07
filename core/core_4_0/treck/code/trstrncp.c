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
 * Description: Treck strncpy "C" library function
 *
 * Filename: trstrncp.c
 * Author: Odile
 * Date Created: 02/19/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:28  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"

/* 
 * Copy stringSrc to stringDest up to nBytes. If nBytes bigger than
 * string length of stringSrc, append 0 up to nbytes.
 * Return pointer to Destination string.
 */
char TM_FAR * tfStrNCpy (       char TM_FAR * stringDestPtr,
                          const char TM_FAR * stringSrcPtr,
                                unsigned int  nBytes )
{
    unsigned int strLength;

    if ( (stringDestPtr != (const char TM_FAR *)0) && (nBytes != 0) )
    {   
/* tfStrLen checks null pointer */
        strLength = tm_strlen(stringSrcPtr);

        if (strLength > nBytes)
        {
            strLength = nBytes;
        }
        if (strLength != 0)
        {
            tm_bcopy(stringSrcPtr, stringDestPtr, strLength);
            if (strLength < nBytes)
            {
                tm_bzero(&stringDestPtr[strLength], nBytes - strLength);
            }
        }
    }

    return stringDestPtr;
}
