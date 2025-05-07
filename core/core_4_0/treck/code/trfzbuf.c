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
 * Description: BSD Sockets Interface (tfFreeZeroCopyBuffer)
 *
 * Filename: trfzbuf.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:58  $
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
 * Free a Zero Copy Buffer
 */
int tfFreeZeroCopyBuffer (ttUserMessage bufferHandle)
{
    int retCode;

/* PARAMETER CHECK */
    if (    (bufferHandle != (ttUserMessage)0)
         && ( (   ((ttPacketPtr)bufferHandle)->pktUserFlags
                & TM_PKTF_USER_OWNS ) ) )
    {
        ((ttPacketPtr)bufferHandle)->pktUserFlags &= ~TM_PKTF_USER_OWNS;
/* Parameter is non null, and user owns the packet */
        tfFreePacket((ttPacketPtr)bufferHandle, TM_SOCKET_UNLOCKED);
        retCode = TM_ENOERROR;
    }
    else
    {
/* Parameter is null, or user did not own the packet */
        retCode = TM_SOCKET_ERROR;
    }
    return retCode;
}
