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
 * Description: BSD Sockets Interface (tfAddArpEntry)
 *
 * Filename: traddarp.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:16  $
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

/* Add an ARP Entry to ARP table */
int tfAddArpEntry (ttUserIpAddress arpIpAddress,
                   char TM_FAR     *physAddrPtr,
                   int             physAddrLength)
{
    int           errorCode;

    if (    (tm_ip_zero(arpIpAddress))
         || (physAddrPtr == (char TM_FAR *)0)
         || (physAddrLength != TM_MAX_PHYS_ADDR) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        errorCode = tfRtArpAddEntry((ttIpAddress)arpIpAddress,
                                    (tt8BitPtr)physAddrPtr,
                                    TM_RTE_INF);
    }
    return errorCode;
}
