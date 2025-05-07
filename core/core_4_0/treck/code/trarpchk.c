/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Check that an IP address is not in use by another host
 *              on a given network.
 *
 * Filename: trarpchk.c
 * Author: Odile
 * Date Created: 02/27/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:16  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 

/*
 * Include
 */
#include "trsocket.h" /* For TM_USE_AUTO_IP */
#include "trmacro.h" /* For LINT_UNUSED_HEADER */

#ifdef TM_USE_AUTO_IP

#include "trtype.h"

/*
 * tfAutoIpPickIpAddress
 * Return value
 * zero                failure
 */
ttUserIpAddress tfAutoIPPickIpAddress (void)
{
    return TM_IP_ZERO;
}

/*
 * tfUseCollisionDetection 
 * Returns
 * Value          Meaning
 * TM_EOPNOTSUPP  AUTO IP not purchased 
 */
int tfUseCollisionDetection ( ttUserIpAddress    ipAddress,
                              ttArpChkCBFunc     userCbFunc,
                              ttUserGenericUnion userCbParam )
{
    ipAddress = ipAddress;
    userCbFunc = userCbFunc;
    userCbParam = userCbParam;
    return TM_EOPNOTSUPP;
}

/*
 * tfCancelCollisionDetection
 * Returns
 * Value       Meaning
 * TM_ENOENT   No collision detection entry matching the IP address
 *             parameter has been found.
 */
int tfCancelCollisionDetection ( ttUserIpAddress ipAddress )
{
    ipAddress = ipAddress;
    return TM_ENOENT;
}

/*
 * tfUserStartArpSend
 * Returns
 * Value            Meaning
 * TM_ENOENT        The user is not checking the IP address for collision
 *                  detection.
 */

int tfUserStartArpSend ( ttUserInterface interfaceHandle,
                         ttUserIpAddress ipAddress,
                         int             numberArpProbes,
                         ttUser32Bit     arpProbeInterval,
                         ttUser32Bit     timeout )
{
    interfaceHandle = interfaceHandle;
    ipAddress = ipAddress;
    numberArpProbes = numberArpProbes;
    arpProbeInterval = arpProbeInterval;
    timeout = timeout;
    return TM_ENOENT;
}

/*
 * tfStartArpSend
 * Returns
 * Value            Meaning
 * TM_ENOENT        The user is not checking the IP address for collision
 *                  detection.
 */

int tfStartArpSend ( ttDeviceEntryPtr devPtr,
                     ttUserIpAddress  ipAddress,
                     int              numberArpProbes,
                     ttUser32Bit      arpProbeInterval,
                     ttUser32Bit      timeout )
{
    devPtr = devPtr;
    ipAddress = ipAddress;
    numberArpProbes = numberArpProbes;
    arpProbeInterval = arpProbeInterval;
    timeout = timeout;
    return TM_ENOENT;
}

#else /* !TM_USE_AUTO_IP */
#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/*TM_LINT*/
int tvArpChkDummy = 0;
#endif /* TM_USE_AUTO_IP */
