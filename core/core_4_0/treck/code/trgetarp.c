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
 * Description: BSD Sockets Interface (tfGetArpEntryByIpAddr,
 *                                     tfGetArpEntryByPhysAddr)
 *
 * Filename: trgetarp.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:56  $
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

/* Get an ARP Entry from ARP table using physical address to locate entry*/
int tfGetArpEntryByPhysAddr ( char            TM_FAR *physAddrPtr,
                              int                     physAddrLen,
                              ttUserIpAddress TM_FAR *arpIpAddressPtr)
{
    ttArpMapping arpMapping;
    int          errorCode;

    if (    (physAddrPtr == (char TM_FAR *)0)
         || (physAddrLen != TM_MAX_PHYS_ADDR)
         || (arpIpAddressPtr == (ttUserIpAddress TM_FAR *)0) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_bcopy( physAddrPtr, arpMapping.arpmEnetAddress, TM_MAX_PHYS_ADDR );
        arpMapping.arpmCommand = TM_ARP_GET_BY_PHYS;
        errorCode = tfRtArpCommand(&arpMapping);
        if (errorCode == TM_ENOERROR)
        {
            tm_ip_copy(arpMapping.arpmIpAddress, *arpIpAddressPtr);
        }
    }
    return errorCode;
}

/* Get an ARP Entry from ARP table using IP Address to locate entry*/
int tfGetArpEntryByIpAddr(ttUserIpAddress         arpIpAddress,
                          char            TM_FAR *physAddrPtr,
                          int                     physAddrLen)
{
    ttArpMapping arpMapping;
    int          errorCode;

    if (    (tm_ip_zero(arpIpAddress))
         || (physAddrPtr == (char TM_FAR *)0)
         || (physAddrLen != TM_MAX_PHYS_ADDR) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_ip_copy(arpIpAddress, arpMapping.arpmIpAddress);
        arpMapping.arpmCommand = TM_ARP_GET_BY_IP;
        errorCode = tfRtArpCommand(&arpMapping);
        if (errorCode == TM_ENOERROR)
        {
            tm_bcopy( arpMapping.arpmEnetAddress,
                      physAddrPtr,
                      TM_MAX_PHYS_ADDR );
        }
    }
    return errorCode;
}
