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
 * Description: BSD Sockets Interface (tfread, tfwrite)
 *
 * Filename: trrdwrt.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:42  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"

#undef tfRead
#undef tfWrite
extern int send(int socket_info, PFCCHAR buffer, int buflen, int flags);

int tfRead(int socketDescriptor, char TM_FAR * bufferPtr, int bufferLength)
{
    return recv(socketDescriptor, bufferPtr, bufferLength, 0);
}

int tfWrite(int socketDescriptor, char TM_FAR * bufferPtr, int bufferLength)
{
    return send(socketDescriptor, bufferPtr, bufferLength, 0);
}
