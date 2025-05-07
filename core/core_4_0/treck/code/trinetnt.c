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
 * Description:  BSD sockets inet_ntoa function
 *
 * Filename: trinetnt.c
 * Author: Odile
 * Date Created: 2/19/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:54  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"

static char tlInetBuffer[16];


/*
 * Convert a socket address to the "h1.h2.h3.h4\0" format.
 * Parameters
 * Value          Meaning
 * in_addr        IN address structure containing the IP address
 *
 * Return value:
 * Pointer to converted string.
 */
char TM_FAR * inet_ntoa ( struct in_addr  inAddr )
{
        ttCharPtr   aHostPtr;
auto    ttIpAddress hostIpAddress;
        int         commandIndex;
        int         dotIndex;
        int         tempInt;
        int         digit;
        char        delimiterChar;

static  const char  tlAsciiDigit[11] = "0123456789";

    tm_ip_copy(inAddr.s_addr, hostIpAddress);
    aHostPtr = (ttCharPtr)&hostIpAddress;
    commandIndex = 0;
    dotIndex = 0;
    delimiterChar = '.';
    while ( (unsigned)dotIndex < sizeof(ttIpAddress) )
    {
        tempInt = ((int)aHostPtr[dotIndex]) & 0xFF;
        if (tempInt >= 100)
        {
            digit = tempInt/100;
            tempInt = tempInt % 100;
            tlInetBuffer[commandIndex] = tlAsciiDigit[digit];
            commandIndex++;
            if (tempInt < 10)
/* Middle digit is zero */
            {
                tlInetBuffer[commandIndex] = tlAsciiDigit[0];
                commandIndex++;
            }
        }
        if (tempInt >= 10)
        {
            digit = tempInt/10;
            tempInt = tempInt % 10;
            tlInetBuffer[commandIndex] = tlAsciiDigit[digit];
            commandIndex++;
        }
        tlInetBuffer[commandIndex] = tlAsciiDigit[tempInt];
        commandIndex++;
        dotIndex++;
        if ( (unsigned)dotIndex == (sizeof(ttIpAddress)) )
        {
            delimiterChar = '\0';
        }
        tlInetBuffer[commandIndex++] = delimiterChar;
    }
    return tlInetBuffer;
}
