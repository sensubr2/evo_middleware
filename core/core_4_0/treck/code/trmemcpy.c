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
 * Description: Treck memcpy "C" library function
 *
 * Filename: trmemcpy.c
 * Author: Jason
 * Date Created: 07/01/98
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
 * Sets memSize bytes at memAddr to valueToSet
 */

void tfMemCpy( void       TM_FAR * destination,
               const void TM_FAR * source,
               unsigned            length)
{
    if (    (destination != (void TM_FAR *)0)
         && (source != (const void TM_FAR *)0)
         && (length != 0) )
    {
        tm_bcopy(source, destination, length);
    }
}
