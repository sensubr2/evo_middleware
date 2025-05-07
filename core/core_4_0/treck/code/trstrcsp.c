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
 * Description: Treck strcspn "C" library function
 *
 * Filename: trstrcsp.c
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
#include "trmacro.h"
#include "trtype.h"

/* 
 * Return the length of the initial segment of bufferString that consists
 * entirely of characters not included in string.
 */
unsigned int tfStrCSpn( const char TM_FAR * bufferStringPtr,
                        const char TM_FAR * stringPtr )
{
    unsigned int stringLength;
    unsigned int retCode;

/* tfStrLen checks for null pointer */
    stringLength = tm_strlen(bufferStringPtr);
    for (retCode = 0; retCode < stringLength; retCode++)
    {
        if (tfStrChr(stringPtr, bufferStringPtr[retCode]) != (char TM_FAR *)0)
        {
            break;
        }
    }

    return retCode;
}
