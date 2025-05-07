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
 * Description: Treck sscanf "C" library function
 *
 * Filename: trsscanf.c
 * Author: Emmanuel
 * Date Created: 02/23/1999
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:30  $
 * Version:  $Revision:   1.3  $
 *
 */ 

#include "trsocket.h"

int tfSScanF ( const char TM_FAR * pszBuffer,
               const char TM_FAR * pszFormat,
               ... )
{
    int     nResult;
    va_list args;

    if (    (pszBuffer != (char TM_FAR *)0)
         && (pszFormat != (char TM_FAR *)0))
    {
        va_start(args, pszFormat);
        nResult = tfVSScanF(pszBuffer, pszFormat, args);
        va_end(args);
    }
    else
    {
        nResult = 0;
    }
    return nResult;
}
