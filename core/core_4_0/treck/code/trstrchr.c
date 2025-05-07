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
 * Description: Treck "C" strchr library function
 *
 * Filename: trstrchr.c
 * Author: Odile
 * Date Created: 02/19/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:30  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"

/* 
 * Return pointer to first instance of character inside string. If no match
 * return NULL.
 */
char TM_FAR * tfStrChr(const char TM_FAR * stringPtr, int character)
{
    char     TM_FAR * retStringPtr;

    retStringPtr = (char TM_FAR *)0;

    if (stringPtr != (const char TM_FAR *)0)
    {
        while (*stringPtr != '\0')
        {
            if (*stringPtr == (char)character)
            {
                retStringPtr = (char TM_FAR *)stringPtr;
                break;
            }
            stringPtr++;
        }
    }

    return retStringPtr;
}
