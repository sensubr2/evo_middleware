/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Treck strncmp "C" library function
 *
 * Filename: trstrncm.c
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

/* 
 * Compare two strings to see if they are equal up to n bytes.
 */
int tfStrNCmp( const char TM_FAR *stringPtr1,
               const char TM_FAR *stringPtr2,
               unsigned int       nBytes )
{
    unsigned int i;
             int retCode;

    retCode = TM_STRCMP_EQUAL;
    if (    (stringPtr1 != (const char TM_FAR *)0)
         && (stringPtr2 != (const char TM_FAR *)0) )
    {
    
        i = 0;
/* First look for non matching strings */
        while (    (stringPtr1[i] != (char)0)
                && (stringPtr2[i] != (char)0)
                && (i < nBytes) )
        {
            if (stringPtr1[i] < stringPtr2[i])
            {
                retCode = TM_STRCMP_LESS;
                break;
            }
            if (stringPtr1[i] > stringPtr2[i])
            {  
                retCode = TM_STRCMP_GREATER;
                break;
            }
            i++;
        }
        if (    (retCode == TM_STRCMP_EQUAL)
             && (i != nBytes) )
        {
/* Now check for one string being longer than the other */
            if (stringPtr1[i] != (char)0)
            {
                retCode = TM_STRCMP_GREATER;
            }
            else
            {
                if (stringPtr2[i] != (char)0)
                {
                    retCode = TM_STRCMP_LESS;
                }
            }
        }
    }

    return(retCode);
}
