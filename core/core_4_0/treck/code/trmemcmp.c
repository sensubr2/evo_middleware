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
 * Description: Treck memcmp "C" library function
 *
 * Filename: trmemcmp.c
 * Author: Odile
 * Date Created: 02/18/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:50  $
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
 * Compare two buffers up to length bytes to see if they are equal
 */
int tfMemCmp( const    void TM_FAR *bufPtr1,
              const    void TM_FAR *bufPtr2,
              unsigned int          length )
{
    int          retCode;
    unsigned int i;

    retCode = TM_STRCMP_EQUAL;
    if (     (bufPtr1 != (const void TM_FAR *)0)
          && (bufPtr2 != (const void TM_FAR *)0) )
    {

        i = (unsigned int)0;
        while ( i < length )
        {
            if ( ((ttConstCharPtr)bufPtr1)[i] < ((ttConstCharPtr)bufPtr2)[i] )
            {
                retCode = TM_STRCMP_LESS;
                break;
            }
            if ( ((ttConstCharPtr)bufPtr1)[i] > ((ttConstCharPtr)bufPtr2)[i] )
            {  
                retCode = TM_STRCMP_GREATER;
                break;
            }
            i++;
        }
    }
    return(retCode);
}
