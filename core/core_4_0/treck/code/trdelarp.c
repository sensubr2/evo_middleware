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
 * Description: BSD Sockets Interface (tfDelArpByIpAddr, tfDelArpByPhysAddr)
 *
 * Filename: trdelarp.c
 * Author: Paul & Odile
 * Date Created: 11/10/97
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:08  $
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

/* Delete an ARP Entry from ARP table using IP address to locate entry*/
int tfDelArpEntryByIpAddr (ttUserIpAddress arpIpAddress)
{
    ttArpMapping arpMapping;
    int          errorCode;

    if (tm_ip_zero(arpIpAddress))
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_ip_copy(arpIpAddress, arpMapping.arpmIpAddress);
        arpMapping.arpmCommand = TM_ARP_DEL_BY_IP;
        errorCode = tfRtArpCommand(&arpMapping);
    }
    return errorCode;
}

/* Delete an ARP Entry from ARP table using physical address to locate entry*/
int tfDelArpEntryByPhysAddr (char TM_FAR *physAddrPtr, int physAddrLen)
{
    ttArpMapping arpMapping;
    int          errorCode;

    if (    (physAddrPtr == (char TM_FAR *)0)
         || (physAddrLen != TM_MAX_PHYS_ADDR) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        tm_bcopy( physAddrPtr, arpMapping.arpmEnetAddress, TM_MAX_PHYS_ADDR );
        arpMapping.arpmCommand = TM_ARP_DEL_BY_PHYS;
        errorCode = tfRtArpCommand(&arpMapping);
    }
    return errorCode;
}

