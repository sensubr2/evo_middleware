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
 * Description: Treck strcpy "C" library function
 *
 * Filename: trstrcpy.c
 * Author: Odile
 * Date Created: 2/10/99
 *
 */

#include "trsocket.h"

/* 
 * Copy from one string to another
 * Does not need to be fast since it is so rarely called
 */

void tfStrCpy(char TM_FAR * destination, const char TM_FAR * source)
{
    if (    (destination != (char TM_FAR *)0)
         && (source != (char TM_FAR *)0) )
    {
        do
        {
            *destination++ = *source;
        }
        while ( *source++ != (char)0 );
    }
}
