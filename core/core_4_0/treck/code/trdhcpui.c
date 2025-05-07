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
 * Description: DHCP User interface
 *
 * Filename: trdhcpui.c
 * Author: Odile
 * Date Created: 01/21/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:04:08  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

/* ANSI includes */
#include <string.h>

/* Intramodule includes */
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

/*
 * Local functions
 */

static int tfDhcpCommonSet( ttUserInterface interfaceHandle,
                            int             indx,
                            int             flags,
                            ttUserIpAddress requestedIpAddress,
                            unsigned char   TM_FAR * clientIdPtr,
                            int             clientIdLength,
                            tt8Bit          indexType );

/*
 * tfDhcpUserStart function description:
 * Start Sending a DHCP request on the interface corresponding to
 * interface Handle. The index corresponds to a user DHCP request.
 * It has to be between 0 and tvMaxUserDhcpEntries - 1. (tvMaxUserDhcpEntries
 * default value is 0, and can be changed with a tfInitSetTreckOptions, with
 * option name TM_OPTION_DHCP_MAX_ENTRIES).
 * dhcpNotifyFunc is a user supplied call back function which will be called
 * when either the DHCP request has been successful, or has timed out, or
 * when a previously leased DHCP address has been cancelled by the server.
 *
 * Parameters
 * Parameter         Description
 * interfaceHandle   Ethernet interface handle
 * userIndex         User Index (between 0, and tvMaxUserDhcpEntries - 1)
 * dhcpNotifyFuncPtr Pointer to a function that will be called when
 *                   the DHCP request has completed, or timed out.
 * Returns
 * Value            Meaning
 * TM_ENOERROR      success. The DHCP notify function will not be called.
 * TM_EINPROGRESS   DHCP request/discover sent with no error.
 * TM_EALREADY      DHCP request/discover previously sent.
 * TM_EINVAL        Bad parameter
 * TM_EADDRNOTAVAIL Bad Requested IP address 
 *                  (when TM_DHCPF_REQUESTED_IPADDRESS is set)
 * TM_ENOBUFS       Not enough memory
 * other            as returned by device driver send function.
 */
int tfDhcpUserStart ( ttUserInterface         interfaceHandle,
                      int                     userIndex,
                      ttUserDhcpNotifyFuncPtr dhcpNotifyFuncPtr )
{
    int errorCode;
    ttDeviceEntryPtr devEntryPtr;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check validity of the device */
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
/* Lock the device */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check that index is within range allocated */
        if (    (userIndex < 0)
             || (userIndex >= (devEntryPtr->devBtUserMaxEntries)) )
        {
            errorCode = TM_EINVAL;
        }
        else
        {
            if (     devEntryPtr->devBootRecvFuncPtr
                 == (ttDevBootRecvFuncPtr)0 )
            {
/* If tfUseDhcp() has not been called */
                devEntryPtr->devBootRecvFuncPtr = tfDhcpRecvCB;
            }
            errorCode = tfBtInit( devEntryPtr,
                                  dhcpNotifyFuncPtr,
                                  userIndex,
                                  TM_BT_USER );
/* Call tfDhcpStart */
/* Start the state machine */
            if (errorCode == TM_ENOERROR)
            {
                errorCode = tfDhcpStart( devEntryPtr,
                                         userIndex,
                                         TM_BT_USER);
            }
        }
/* Unlock the device */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return (errorCode);
}

/*
 * tfDhcpUserRelease function description:
 * Cancel a DHCP request and/or a DHCP lease.
 *
 * Parameters 
 * Parameter         Description
 * Value             Meaning
 * interfaceHandle   Ethernet interface handle
 * userIndex         User Index (between 0, and tvMaxUserDhcpEntries - 1)
 *
 * Returns
 * TM_ENOERROR      success.
 * TM_EINVAL        bad parameter
 */
int tfDhcpUserRelease(ttUserInterface    interfaceHandle,
                      int                userIndex )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;
    
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check validity of the device */
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
/* Lock the device */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check that index is within range allocated */
        if (    (userIndex < 0)
             || (userIndex >= (devEntryPtr->devBtUserMaxEntries)) )
        {
            errorCode = TM_EINVAL;
        }
        else
        {
/* Call tfDhcpStop to free any timer, and let the lease expire */
            errorCode = tfDhcpStop( devEntryPtr,
                                    userIndex,
                                    TM_BT_USER );
        }
/* Unlock the device */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return errorCode;
}

/*
 * Set the DHCP initial state (INIT, or INIT_REBOOT) prior to the user
 * calling tfDhcpUserStart(). Used by the user when the user 
 * wants to specify his/her own Client ID, of if the user wants to 
 * start in INIT_REBOOT state, or if the user wants to specify an IP address in
 * the DISCOVER phase.
 *
 * Call common routine tfDchpCommonSet()
 *
 * Parameter         Description
 * interfaceHandle    Ethernet interface handle
 * userIndex          User Index (between 0, and tvMaxUserDhcpEntries - 1)
 * flags              0, or a combination of TM_DHCPF_INIT_REBOOT, 
 *                    TM_DHCPF_REQUESTED_IP_ADDRESS, 
 *                    TM_DHCPF_SUPPRESS_CLIENT_ID
 * requestedIpAddress User requested IP address.
 * clientIdPtr        Pointer to client ID
 * clientIdLength     Length of client ID
 *
 * Returns
 * Value            Meaning
 * TM_ENOERROR      success.
 * TM_EINVAL        Bad parameter
 * TM_EPERM         Call can only be made in INIT state, i.e. prior
 *                  to calling tfDhcpUserStart or
 *                  tfOpenInterface/tfConfigInterface
 * TM_ENOBUFS       Not enough memory
 */
TM_PROTO_EXTERN int tfDhcpUserSet (ttUserInterface interfaceHandle,
                                   int             userIndex,
                                   int             flags,
                                   ttUserIpAddress requestedIpAddress,
                                   unsigned char   TM_FAR * clientIdPtr,
                                   int             clientIdLength)
{
    int errorCode;

    errorCode = tfDhcpCommonSet( interfaceHandle,
                                 userIndex,
                                 flags, 
                                 requestedIpAddress, 
                                 clientIdPtr,
                                 clientIdLength,
                                 TM_BT_USER );
    return errorCode;
}

/*
 * Set the DHCP initial state (INIT, or INIT_REBOOT) prior to the user calling
 * tfOpenInterface/tfConfigInterface(). Used by the user when the user 
 * wants to specify his/her own Client ID, of if the user wants to 
 * start in INIT_REBOOT state, or if the user wants to specify an IP address in
 * the DISCOVER phase.
 *
 * Check that mhomeIndex is within a valid range.
 * Call common routine tfDchpCommonSet()
 *
 * Parameter         Description
 * interfaceHandle    Ethernet interface handle
 * mHomeIndex         multihome Index.
 * flags              0, or a combination of TM_DHCPF_INIT_REBOOT, 
 *                    TM_DHCPF_REQUESTED_IP_ADDRESS, 
 *                    TM_DHCPF_SUPPRESS_CLIENT_ID
 * requestedIpAddress User requested IP address.
 * clientIdPtr        Pointer to client ID
 * clientIdLength     Length of client ID
 *
 * Returns
 * Value            Meaning
 * TM_ENOERROR      success.
 * TM_EINVAL        Bad parameter
 * TM_EPERM         Call can only be made in INIT state, i.e. prior
 *                  to calling tfDhcpUserStart or
 *                  tfOpenInterface/tfConfigInterface
 * TM_ENOBUFS       Not enough memory
 */
TM_PROTO_EXTERN int tfDhcpConfSet (ttUserInterface interfaceHandle,
                                   int             mHomeIndex,
                                   int             flags,
                                   ttUserIpAddress requestedIpAddress,
                                   unsigned char   TM_FAR * clientIdPtr,
                                   int             clientIdLength)
{
    int errorCode;

    if ( (mHomeIndex >= TM_MAX_IPS_PER_IF) || (mHomeIndex < 0) )
    {
        errorCode = TM_EINVAL;
    }
    else
    {
        errorCode = tfDhcpCommonSet( interfaceHandle,
                                     mHomeIndex,
                                     flags, 
                                     requestedIpAddress, 
                                     clientIdPtr,
                                     clientIdLength,
                                     TM_BT_CONF );
    }
    return errorCode;
}

/*
 * tfDhcpCommonSet function description
 * Set the DHCP initial state (INIT, or INIT_REBOOT) prior to the user calling
 * tfDhcpUserStart, or tfOpenInterface/tfConfigInterface
 * . If user specifies INIT_REBOOT state, the Requested IP address
 *   need to be specified as well.
 * . If user specifies INIT state, optionally the user can specify the IP 
 *   address, and or the CLIENT ID option. 
 * . If CLIENT ID is not specified, and not suppressed, the stack will pick 
 *   a unique CLIENT ID that will be the same across reboots provided that
 *   the user uses the same type of configuration and same index.
 *
 * 1. Check that the parameters are valid:
 * . flags has to be 0, or a combination of TM_DHCPF_INIT_REBOOT, 
 *                                    TM_DHCPF_REQUESTED_IP_ADDRESS, 
 *                                    TM_DHCPF_SUPPRESS_CLIENT_ID
 * . Check that the requestedIpAddress field is valid, if 
 *   the TM_DHCPF_REQUESTED_IP_ADDRSS bit is set in the flags field.
 * . If user wants to set the state to INIT_REBOOT, then the IP address 
 *   parameter cannnot be zero. 
 * . If client ID pointer is non null, the client Id option length should be 
 *   at least 2, and should not exceed TM_DHCP_CLIENTID_SIZE.
 * . Check that the interface is valid
 * . Check that the user index is within range allocated (if called from
 *   tfDhcpUserSet)
 * 2. Allocate a btEntry corresponding to index, indexType
 * 3. Set DHCP state to requested state.
 * 4. Save requested IP address, and set requested IP address flag, if 
 *    requested IP address is non zero, otherwise reset the Requested IP 
 *    address flag.
 * 5. Save Client ID option, and set user Client ID option flag.
 *
 * Parameters
 * Parameter         Description
 * interfaceHandle    Ethernet interface handle
 * index              User Index (between 0, and tvMaxUserDhcpEntries - 1) if
 *                    indexType is TM_BT_CONF, otherwise mhomeIndex.
 * flags              0, or a combination of TM_DHCPF_INIT_REBOOT, 
 *                    TM_DHCPF_REQUESTED_IP_ADDRESS, 
 *                    TM_DHCPF_SUPPRESS_CLIENT_ID
 * requestedIpAddress User set IP address.
 * clientIdPtr        Pointer to client ID
 * clientIdLength     Length of client ID
 * indexType          TM_BT_CONF, or TM_BT_USER
 * Returns
 * Value            Meaning
 * TM_ENOERROR      success.
 * TM_EINVAL        Bad parameter
 * TM_EADDRNOTAVAIL Bad Requested IP address 
 *                  (when TM_DHCPF_REQUESTED_IPADDRESS is set)
 * TM_EPERM         Call can only be made in INIT state, i.e. prior
 *                  to calling tfDhcpUserStart or
 *                  tfOpenInterface/tfConfigInterface
 * TM_ENOBUFS       Not enough memory
 */
static int tfDhcpCommonSet( ttUserInterface interfaceHandle,
                            int             indx,
                            int             flags,
                            ttUserIpAddress requestedIpAddress,
                            unsigned char   TM_FAR * clientIdPtr,
                            int             clientIdLength,
                            tt8Bit          indexType )
{
    ttDeviceEntryPtr devEntryPtr;
    ttBtEntryPtr     btEntryPtr;
    int              errorCode;

    errorCode = TM_ENOERROR;
/* Check validity of requested IP address */
    if (flags & TM_DHCPF_REQUESTED_IP_ADDRESS)
    {
        if (    tm_ip_is_class_d_e(requestedIpAddress)
             || tm_ip_is_loop_back(requestedIpAddress)
             || tm_ip_zero(requestedIpAddress) )
        {
            errorCode = TM_EADDRNOTAVAIL;
        }
    }
/* Flags field should not have bits that are not defined set */
    if ( (flags & ~(TM_DHCPF_FLAGS)) != 0)
    {
        errorCode = TM_EINVAL;
    }
/* 
 * In INIT_REBOOT state, need requested IP address 
 */
    if (flags & TM_DHCPF_INIT_REBOOT)
    {
        if (!(flags & TM_DHCPF_REQUESTED_IP_ADDRESS))
        {
            errorCode = TM_EINVAL;
        }
    }
/* 
 * Client ID length should be at least 2 bytes long, and should not exceed 
 * TM_CLIENTID_SIZE
 */
    if (!(flags & TM_DHCPF_SUPPRESS_CLIENT_ID))
    {
        if (clientIdPtr != (unsigned char TM_FAR *)0)
        {
            if (    (clientIdLength < 2) 
                 || (clientIdLength > TM_DHCP_CLIENTID_SIZE) )
            {
                errorCode = TM_EINVAL;
            }
        }
    }
    if (errorCode == TM_ENOERROR)
    {
        devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check validity of the device */
        errorCode = tfValidInterface(devEntryPtr);
        if ( errorCode == TM_ENOERROR )
        {
/* Lock the device */
            tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check that indx is within range allocated */
            if (indexType == TM_BT_USER)
            {
               if (     (indx < 0)
                     || (indx >= (devEntryPtr->devBtUserMaxEntries)) )
                {
                    errorCode = TM_EINVAL;
                }
            }
            if (errorCode == TM_ENOERROR)
            {
/* Get/Allocate btEntry corresponding to indx, indexType on the device */
                btEntryPtr = tfBtAlloc (devEntryPtr, indx, indexType);
                if (btEntryPtr == (ttBtEntryPtr)0)
                {
                    errorCode = TM_ENOBUFS;
                }
                else
                {
                    if (btEntryPtr->btDhcpState != TM_DHCPS_INIT)
                    {
                        errorCode = TM_EPERM;
                    }
                    else
                    {
                        if (flags & TM_DHCPF_INIT_REBOOT)
                        {
                            btEntryPtr->btDhcpState = TM_DHCPS_INITREBOOT;
                        }
/* Reset previously set flags */
                        btEntryPtr->btUserSetFlags = TM_8BIT_ZERO; 
                        if (flags & TM_DHCPF_REQUESTED_IP_ADDRESS)
                        {
/* Save user requested IP address */
                            tm_ip_copy(requestedIpAddress, 
                                       btEntryPtr->btUserSetDhcpIpAddress);
                            btEntryPtr->btUserSetFlags |=
                                                   TM_BT_USER_SET_IPADDRESS;
                        }
                        if (flags & TM_DHCPF_SUPPRESS_CLIENT_ID)
                        {
                            btEntryPtr->btUserSetFlags |=
                                                   TM_BT_SUPPRESS_CLIENT_ID;
                        }
                        else
                        {
                            if (clientIdPtr != (unsigned char TM_FAR *)0)
                            {
/* Save user Client ID option */
                                tm_bcopy( clientIdPtr, 
                                          btEntryPtr->btUserSetDhcpClientIdPtr,
                                          clientIdLength );
                                btEntryPtr->btUserSetDhcpClientIdLength = 
                                          (tt8Bit)clientIdLength;
                                btEntryPtr->btUserSetFlags
                                                  |= TM_BT_USER_SET_CLIENTID;
                            }
                        }
                    }
                }
            }
/* Unlock the device */
            tm_call_unlock(&(devEntryPtr->devLockEntry));
        }
    }
    return errorCode;
}
