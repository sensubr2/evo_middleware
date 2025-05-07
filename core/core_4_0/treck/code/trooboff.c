/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: BSD Sockets Interface (tfGetOobDataOffset)
 *
 * Filename: trooboff.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:48  $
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
 * Get the offset for out of band (OOB) data in the Receive Queue
 */ 
int tfGetOobDataOffset(int socketDescriptor)
{
    int              retCode;
    int              errorCode;
    ttSocketEntryPtr socketEntryPtr;
    
    retCode = TM_SOCKET_ERROR;

/* PARAMETER CHECK */
    socketEntryPtr = tfSocketCheckValidLock(socketDescriptor);
    if (socketEntryPtr != TM_SOCKET_ENTRY_NULL_PTR)
    {
/* If in urgent mode, or at Out of band mark */
        if (    (socketEntryPtr->socOobMark != TM_UL(0))
             || (tm_16bit_one_bit_set(socketEntryPtr->socFlags,
                                      TM_SOCF_RCVATMARK)) )
        {
            retCode = (int)(socketEntryPtr->socOobMark);
            errorCode = TM_ENOERROR;
        }
        else
        {
            errorCode = TM_EINVAL;
        }
    }
    else
    {
        errorCode = TM_EBADF;
    }
    return tfSocketReturn(socketEntryPtr, socketDescriptor,
                          errorCode, retCode);
}

