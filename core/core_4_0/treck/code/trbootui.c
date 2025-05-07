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
 * Description: Get BOOT entry interface
 *
 * Filename: trbootui.c
 * Author: Odile
 * Date Created: 01/23/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:14  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

static ttUserBtEntryPtr tfGetBootEntry (ttUserInterface interfaceHandle,
                                        int             index,
                                        int             type );

/*
 * tfDhcpUserGetBootEntry function description:
 * Get a pointer to DHCP user BOOT entry (result of a successful
 * tfDhcpUserStart())
 * Parameters
 * Value             Meaning
 * interfaceHandle   Ethernet interface handle
 * userIndex         User Index (between 0, and tvMaxUserDhcpEntries - 1)
 * Return:
 * userBtEntryPtr    Pointer to a user boot entry as defined in trsocket.h
 * 0                 failure. No DHCP address bound.
 */
ttUserBtEntryPtr tfDhcpUserGetBootEntry( ttUserInterface interfaceHandle,
                                         int             index )
{
    return tfGetBootEntry (interfaceHandle, index, (int)(TM_BT_USER) );
}

/*
 * tfConfGetBootEntry function description:
 * Get a pointer to DHCP/BOOTP Conf BOOT entry (obtained while doing a
 * tfConfigInterface with either TM_DEV_IP_BOOTP, or TM_DEV_IP_DHCP).
 * Parameters
 * Value             Meaning
 * interfaceHandle   Ethernet interface handle
 * multiHomeIndex    multihome index of the ethernet device
 * Return:
 * userBtEntryPtr    Pointer to a user boot entry as defined in trsocket.h
 * 0                 failure. No DHCP address bound.
 */
ttUserBtEntryPtr tfConfGetBootEntry( ttUserInterface interfaceHandle,
                                     unsigned char    multiHomeIndex )
{
    return tfGetBootEntry( interfaceHandle, 
                           (int)multiHomeIndex, 
                           (int)(TM_BT_CONF) );
}

/*
 * tfGetBootEntry function description:
 * Get a pointer to a BOOT entry structure as a result of a
 * successful tfConfigInterface with flag TM_DEV_IP_DHCP or TM_DEV_IP_BOOTP
 * in which case index is the multihome index, and type is TM_BT_CONF;
 * or as result of a successful tfDhcpUserStart()) in which case index
 * is a user index between 0 and tvMaxUserDhcpEntries - 1, and type is
 * TM_BT_USER.
 * Value             Meaning
 * interfaceHandle   Ethernet interface handle
 * userIndex         index (multi home index, or user index)
 * type              TM_BT_CONF, or TM_BT_USER
 * Return:
 * userBtEntryPtr    Pointer to a user boot entry as defined in trsocket.h
 * 0                 failure. No DHCP address bound.
 */
static ttUserBtEntryPtr tfGetBootEntry ( ttUserInterface interfaceHandle,
                                         int             index,
                                         int             type )
{
    ttUserBtEntryPtr userBtEntryPtr;
    ttBtEntryPtr     btEntryPtr;
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
    int              maxEntry;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;

    userBtEntryPtr = (ttUserBtEntryPtr)0;
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
/* Lock the device */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check that the index is valid (tfBtMap() does not check on that) */
        if (type == TM_BT_CONF)
        {
#ifdef TM_SINGLE_INTERFACE_HOME
            maxEntry = 1;
#else /* TM_SINGLE_INTERFACE_HOME */
            maxEntry = (int)(devEntryPtr->devMhomeUsedEntries);
#endif /* TM_SINGLE_INTERFACE_HOME */
        }
        else
        {
            maxEntry = (int)(devEntryPtr->devBtUserMaxEntries);
        }
        if (index < maxEntry)
        {
            btEntryPtr = tfBtMap(devEntryPtr, index, (tt8Bit)type);
            if (btEntryPtr != (ttBtEntryPtr)0)
            {
                if (btEntryPtr->btDhcpState == TM_DHCPS_BOUND)
                {
                    userBtEntryPtr = &btEntryPtr->btUserEntry;
                }
            }
        }
/* Unlock the device */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return userBtEntryPtr;
}
