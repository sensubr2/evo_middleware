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
 * Description: BSD Sockets Interface (writev)
 *
 * Filename: trwritev.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:18  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * Perform a scattered write to a socket
 */

int writev (int socketDescriptor, struct iovec TM_FAR * io, int iocount)
{
    ttUserMessage    buf;
    char     TM_FAR *dataPtr;
    int              retCode;
    int              i;
    int              bufferLength;
    int              errorCode;

    retCode = TM_SOCKET_ERROR;
    errorCode = TM_EINVAL; /* assume bad parameters */
    if (    (io != (struct iovec TM_FAR *)0)
         && (iocount > 0) )
    {
        bufferLength = 0;
/* Compute the total buffer length */
        for (i = 0; i < iocount; i++)
        {
/* Each individual io entries should have a length bigger than 0 */
            if (io[i].iov_len <= 0)
            {
                bufferLength = 0;
                break;
            }
            bufferLength += io[i].iov_len;
        }
        if (bufferLength > 0)
        {
/* Get a zero copy buffer and copy our data into it */
            buf = tfGetZeroCopyBuffer(bufferLength, &dataPtr);
            if (buf != (ttUserMessage)0)
            {
/* parameters are ok, and we got a zero copy buffer */
                errorCode = TM_ENOERROR;
/* Copy the data into the buffer */
                for (i = 0; i < iocount; i++)
                {
                    tm_bcopy(io[i].iov_base, dataPtr, io[i].iov_len);
                    dataPtr += io[i].iov_len;
                }
                retCode = tfZeroCopySend( socketDescriptor, buf,
                                          bufferLength, 0);
                if (retCode == TM_SOCKET_ERROR)
                {
                    errorCode = tfGetSocketError(socketDescriptor);
                    if (errorCode == TM_EWOULDBLOCK)
                    {
/* We still own the buffer. Free it. */
                        (void)tfFreeZeroCopyBuffer(buf);
                    }
/* Error code already recorded for socketDescriptor */
                    errorCode = TM_ENOERROR;
                }
            }
            else
            {
                errorCode = TM_ENOBUFS;
            }
        }
    }
/* Bad parameter (TM_EINVAL), or no zero copy buffer (TM_ENOBUFS) */
    if (errorCode != TM_ENOERROR)
    {
/*
 * Record the socket error for socketDescriptor, so the user can retrieve it.
 */
        tfSocketErrorRecord(socketDescriptor, errorCode);
    }
    return (retCode);
}


