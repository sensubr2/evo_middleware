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
 * Description: Modified BSD Sockets Interface (bind), without checking to
 *              verify it is a valid address
 *
 * Filename: trbndnck.c
 * Author: Paul, Odile, and Jared
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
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
#include "trproto.h"

/*
 * Bind the socket to a port number (without it we are using the random
 * port number), and to an IP address. Unlike the standard bind() call, this
 * function does not check to see if the user is binding to a valid IP
 * Address. This allows the user to send out packets from whatever IP address
 * is desired.
 */
int tfBindNoCheck(int                            socketDescriptor,
                  const struct sockaddr TM_FAR * localAddressPtr,
                  int                            localAddressLength)
{
    return tfBindFlag( socketDescriptor,
                       localAddressPtr,
                       localAddressLength,
                       1 );
}

