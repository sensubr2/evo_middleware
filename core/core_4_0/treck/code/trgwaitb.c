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
 * Description: BSD Sockets Interface (tfGetWaitingBytes)
 *
 * Filename: trgwaitb.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Author:
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trgwaitb.c
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         : BSD Sockets Interface (tfGetWaitingBytes)

*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.5  $$Author:   HOLDEND  $$Date:   Oct 24 2003 10:23:08  $
*
******************************************************************************
 */ 


/*
 * Include
 */

/* General includes */
#include "xtvtypes.h"

/*Intermodule Includes*/
#include "trgsvm.h"

 /*Intramodule Includes*/
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"



/* 
 * Get the number of bytes waiting to be read on a socket.
 */ 
int tfGetWaitingBytes(int socketDescriptor)
{
    int              retCode;
    int              errorCode;
    ttSocketEntryPtr socketEntryPtr;
    
/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        retCode = (int)(socketEntryPtr->socRecvQueueBytes);
        errorCode = TM_ENOERROR;
    }
    else
    {
        errorCode = TM_EBADF;
        retCode = TM_SOCKET_ERROR;
    }
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, retCode);
}

int tfGetUdpDataLength(int socketDescriptor)
{
    int              retCode;
    int              errorCode;
    ttSocketEntryPtr socketEntryPtr;
    ttPacketPtr      packetPtr;
    
/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
        packetPtr = socketEntryPtr->socReceiveQueueNextPtr;
        errorCode = TM_ENOERROR;

        if (packetPtr != TM_PACKET_NULL_PTR)
        {
            retCode = (int)(packetPtr->pktChainDataLength);
        }
        else
        {
            retCode = 0;
        }
    }
    else
    {
        errorCode = TM_EBADF;
        retCode = TM_SOCKET_ERROR;
    }

    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, retCode);
}

