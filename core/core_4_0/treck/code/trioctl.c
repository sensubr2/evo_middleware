/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (tfIoctl)
 *
 * Filename: trioctl.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trioctl.c
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         : BSD Sockets Interface (tfIoctl)

*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.4  $$Author:   SAMWAYJ  $$Date:   Sep 19 2002 16:03:54  $
*
******************************************************************************
 */ 


/*
 * Include
 */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

/*
 * BSD ioctl. Valid 'request' values are:
 *             FIONBIO (can also be done with tfBlockingState()),
 *             FIONREAD (can also be done with tfGetWaitingBytes()), and
 *             SIOCATMARK (can also be done with tfGetOobDataOffset()).
 * tfIoctl will return an error for any other request.
 */
int tfIoctl(int socketDescriptor, ttUser32Bit request, int TM_FAR * dataArg)
{
    int              errorCode;
    ttSocketEntryPtr socketEntryPtr;
    
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
/* PARAMETER CHECK */
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        errorCode = TM_ENOERROR;

        if (dataArg == (int TM_FAR *)0)
        {
            errorCode = TM_EINVAL;
            goto ioctlExit;
        }
        if (request == FIONBIO)
        {
            if (*dataArg == 0)
            {
/* clear non blocking IO */
                socketEntryPtr->socFlags &= ~TM_SOCF_NONBLOCKING;
            }
            else
            {
/* set non blocking IO */
                socketEntryPtr->socFlags |= TM_SOCF_NONBLOCKING;
            }
        }
        else
        {
            if (request == FIONREAD)
            {
                *dataArg = (int)(socketEntryPtr->socRecvQueueBytes);
            }
            else
            {
                if (request == SIOCATMARK)
                {
                    if (tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                             TM_SOCF_RCVATMARK))
                    {
/* At out of band mark */
                        *dataArg = 1;
                    }
                    else
                    {
/* Not at out of band mark */
                        *dataArg = 0;
                    }
                }
                else if(request == FIONWRITE)
				{
					*dataArg = (int)(socketEntryPtr->socMaxSendQueueBytes - 
											socketEntryPtr->socRecvQueueBytes);
				}
                else
                {
                    errorCode = TM_EINVAL;
                }
            }
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
ioctlExit:
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, TM_ENOERROR);
}

