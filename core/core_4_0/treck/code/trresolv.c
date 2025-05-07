/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     DNS Resolver Stub Functions
 * Filename:        stubs/trresolv.c
 * Author:          Jason
 * Date Created:    8/28/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:22  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 


#include "trsocket.h" 
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


int tfDnsInit(int blockingMode)
{
    blockingMode = blockingMode;
    return TM_EPROTONOSUPPORT;
}


int tfDnsSetOption(int optionType, int optionValue)
{
    optionType = optionType;
    optionValue = optionValue;
    return TM_EPROTONOSUPPORT;
}

 int tfDnsSetServer(ttUserIpAddress serverIpAddr, int serverNumber)
{
    serverIpAddr = serverIpAddr;
    serverNumber = serverNumber;
    return TM_EPROTONOSUPPORT;
}

int tfDnsGetHostByName( const char TM_FAR * hostnameStr, 
                        ttUserIpAddressPtr  ipAddressPtr )
{
    hostnameStr = hostnameStr;
    ipAddressPtr = ipAddressPtr;
    return TM_EPROTONOSUPPORT;
}

int tfDnsGetHostByAddr( ttUserIpAddress ipAddr,
                        char TM_FAR *   hostnameStr,
                        int             hostnameStrLength ) 
{
    ipAddr = ipAddr;
    hostnameStr = hostnameStr;
    hostnameStrLength = hostnameStrLength;
    return TM_EPROTONOSUPPORT;
}


int tfDnsGetNextMailHost( const char TM_FAR *     hostnameStr,
                          ttUserIpAddress         lastIpAddress,
                          unsigned short          lastPreference,
                          ttUserIpAddressPtr      ipAddressPtr,
                          unsigned short TM_FAR * mxPrefPtr )
{
    hostnameStr = hostnameStr;
    lastIpAddress = lastIpAddress;
    lastPreference = lastPreference;
    ipAddressPtr = ipAddressPtr;
    mxPrefPtr = mxPrefPtr;
    return TM_EPROTONOSUPPORT;
}                     


int tfDnsGetMailHost( const char TM_FAR *      hostnameStr,
                      ttUserIpAddressPtr       ipAddressPtr,
                      unsigned short TM_FAR *  mxPrefPtr )
{
    hostnameStr = hostnameStr;
    ipAddressPtr = ipAddressPtr;
    mxPrefPtr = mxPrefPtr;
    return TM_EPROTONOSUPPORT;                                                              
}                     
