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
 * Description: Treck strrchr "C" library function
 *
 * Filename: trstrrch.c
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
 * Return pointer to last instance of character inside string. If no match
 * return NULL.
 */
char TM_FAR * tfStrRChr(const char TM_FAR * stringPtr, int character)
{
    char     TM_FAR * retStringPtr;
    int               i;

    retStringPtr = (char TM_FAR *)0;
    i = (int)(tm_strlen(stringPtr) - 1);
    while (i >= 0)
    {
        if (stringPtr[i] == (char)character)
        {
            retStringPtr = (char TM_FAR *)&stringPtr[i];
            break;
        }
        i--;
    }
    return retStringPtr;
}
