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
 * Description: Treck "C" strcat library function
 *
 * Filename: trstrcat.c
 * Author: Odile
 * Date Created: 02/18/99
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
#include "trmacro.h"
#include "trtype.h"

/* 
 * Append stringSrcPtr to stringDestPtr. Return stringDestPtr.
 */
char TM_FAR * tfStrCat(       char TM_FAR * stringDestPtr,
                        const char TM_FAR * stringSrcPtr )
{
    unsigned int stringLength;

    if (stringDestPtr != (char TM_FAR *)0)
    {
        stringLength = tm_strlen(stringDestPtr);
        tm_strcpy(&stringDestPtr[stringLength], stringSrcPtr);
    }
    return stringDestPtr;
}
