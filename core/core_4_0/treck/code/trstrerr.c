/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999
 * Copyright Treck Incorporated 1997, 1998, 1999
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Treck strerror "C" library function
 *
 * Filename: trstrerr.c
 * Author: Odile
 * Date Created: 02/19/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:30  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 


/*
 * Include
 */
#include "trsocket.h"

const char tlErrorUnknown[] = "Unknown error code";
const char tlErrorBase0Arr[] = "Operation not permitted";
const char tlErrorBase1Arr[] = "No such file or directory";
const char tlErrorBase2Arr[] = "No such process";
const char tlErrorBase3Arr[] = "Interrupted system call";
const char tlErrorBase4Arr[] = "Input/output error";
const char tlErrorBase5Arr[] = "Device not configured";
const char tlErrorBase8Arr[] = "Bad file descriptor";
const char tlErrorBase9Arr[] = "No child processes";
const char tlErrorBase11Arr[] = "Cannot allocate memory";
const char tlErrorBase12Arr[] = "Permission denied";
const char tlErrorBase13Arr[] = "Bad address";
const char tlErrorBase16Arr[] = "File exists";
const char tlErrorBase18Arr[] = "Operation not supported by device";
const char tlErrorBase19Arr[] = "Not a directory";
const char tlErrorBase20Arr[] = "Is a directory";
const char tlErrorBase21Arr[] = "Invalid argument";
const char tlErrorBase23Arr[] = "Too many open files";
const char tlErrorBase27Arr[] = "No space left on device";
const char tlErrorNet0Arr[] = "Operation would block";
const char tlErrorNet1Arr[] = "Operation now in progress";
const char tlErrorNet2Arr[] = "Operation already in progress";
const char tlErrorNet3Arr[] = "Socket operation on non-socket";
const char tlErrorNet4Arr[] = "Destination address required";
const char tlErrorNet5Arr[] = "Message too long";
const char tlErrorNet6Arr[] = "Protocol wrong type for socket";
const char tlErrorNet7Arr[] = "Protocol not available";
const char tlErrorNet8Arr[] = "Protocol not supported";
const char tlErrorNet9Arr[] = "Socket type not supported";
const char tlErrorNet10Arr[] = "Operation not supported";
const char tlErrorNet11Arr[] = "Protocol family not supported";
const char tlErrorNet12Arr[] = "Address family not supported by protocol family";
const char tlErrorNet13Arr[] = "Address already in use";
const char tlErrorNet14Arr[] = "Can't assign requested address";
const char tlErrorNet15Arr[] = "Network is down";
const char tlErrorNet16Arr[] = "Network is unreachable";
const char tlErrorNet17Arr[] = "Network dropped connection on reset";
const char tlErrorNet18Arr[] = "Software caused connection abort";
const char tlErrorNet19Arr[] = "Connection reset by peer";
const char tlErrorNet20Arr[] = "No buffer space available";
const char tlErrorNet21Arr[] = "Socket is already connected";
const char tlErrorNet22Arr[] = "Socket is not connected";
const char tlErrorNet23Arr[] = "Can't send after socket shutdown";
const char tlErrorNet24Arr[] = "Too many references: can't splice";
const char tlErrorNet25Arr[] = "Operation timed out";
const char tlErrorNet26Arr[] = "Connection refused";
const char tlErrorNet29Arr[] = "Host is down";
const char tlErrorNet30Arr[] = "No route to host";

/* Error extensions to handle ICMP errors */
const char tlErrorExt0Arr[] = "ICMP type unreach with code >= 13";
const char tlErrorExt1Arr[] = "ICMP source quench";
const char tlErrorExt2Arr[] = "ICMP time xceeded in transit";
const char tlErrorExt3Arr[] = "ICMP time xceeded in reassemly";
/* Additional error codes for FTP application program interface */
const char tlErrorExt4Arr[] =
       "Command requires user to be loggedin, and user is not.";
const char tlErrorExt5Arr[] =
       "Temporary server error. Re-sending the same command could succeed";
const char tlErrorExt6Arr[] =
       "Permanent server error. Re-sending the same command will always fail";
const char tlErrorExt7Arr[] =
       "Server replies are out of SYNC. FTP user should call tfFtpQuit()";


#ifdef TM_USE_IPSEC
const char tlErrorIpsec0Arr[] =
       "IPsec policy not found. Add IPsec policy.";
const char tlErrorIpsec1Arr[] =
       "IPsec SA not found. Add SA manually or start IKE.";
const char tlErrorIpsec2Arr[] =
       "IPsec policy requires to discard the packet.";
const char tlErrorIpsec3Arr[] =
       "IPsec AH send path fails, check the AH policy content and SAs";
const char tlErrorIpsec4Arr[] =
       "IPsec ESP send path fails, check the ESP policy content and SAs";
const char tlErrorIpsec5Arr[] =
       "SA or Bundle SA needed. Add SA manually or start IKE.";
const char tlErrorIpsec6Arr[] =
       "IPsec requires seperate head| shared buffer. Failed to allocate.";
const char tlErrorIpsec7Arr[] =
       "Send path fails. Not supported IPsec protocol";
const char tlErrorIpsec8Arr[] =
       "Send packet is queued, waiting for IKE to return.";

#endif /* TM_USE_IPSEC*/

/* 
 * Error macros (added TM_ERR_BASE to BSD 4.4 sys\types.h definitions) +
 * skipped unneeded errors.
 */
const char TM_FAR * const tlTreckBaseError[28] =
{
    &tlErrorBase0Arr[0],
    &tlErrorBase1Arr[0],
    &tlErrorBase2Arr[0],
    &tlErrorBase3Arr[0],
    &tlErrorBase4Arr[0],
    &tlErrorBase5Arr[0],
    &tlErrorUnknown[0],
    &tlErrorUnknown[0],
    &tlErrorBase8Arr[0],
    &tlErrorBase9Arr[0],
    &tlErrorUnknown[0],
    &tlErrorBase11Arr[0],
    &tlErrorBase12Arr[0],
    &tlErrorBase13Arr[0],
    &tlErrorUnknown[0],
    &tlErrorUnknown[0],
    &tlErrorBase16Arr[0],
    &tlErrorUnknown[0],
    &tlErrorBase18Arr[0],
    &tlErrorBase19Arr[0],
    &tlErrorBase20Arr[0],
    &tlErrorBase21Arr[0],
    &tlErrorUnknown[0],
    &tlErrorBase23Arr[0],
    &tlErrorUnknown[0],
    &tlErrorUnknown[0],
    &tlErrorUnknown[0],
    &tlErrorBase27Arr[0]
};

const char TM_FAR * const tlTreckNetError[31] =
{
    &tlErrorNet0Arr[0],
    &tlErrorNet1Arr[0],
    &tlErrorNet2Arr[0],
    &tlErrorNet3Arr[0],
    &tlErrorNet4Arr[0],
    &tlErrorNet5Arr[0],
    &tlErrorNet6Arr[0],
    &tlErrorNet7Arr[0],
    &tlErrorNet8Arr[0],
    &tlErrorNet9Arr[0],
    &tlErrorNet10Arr[0],
    &tlErrorNet11Arr[0],
    &tlErrorNet12Arr[0],
    &tlErrorNet13Arr[0],
    &tlErrorNet14Arr[0],
    &tlErrorNet15Arr[0],
    &tlErrorNet16Arr[0],
    &tlErrorNet17Arr[0],
    &tlErrorNet18Arr[0],
    &tlErrorNet19Arr[0],
    &tlErrorNet20Arr[0],
    &tlErrorNet21Arr[0],
    &tlErrorNet22Arr[0],
    &tlErrorNet23Arr[0],
    &tlErrorNet24Arr[0],
    &tlErrorNet25Arr[0],
    &tlErrorNet26Arr[0],
    &tlErrorUnknown[0],
    &tlErrorUnknown[0],
    &tlErrorNet29Arr[0],
    &tlErrorNet30Arr[0]
};

const char TM_FAR * const tlTreckExtError[8] =
{
/* Error extensions to handle ICMP errors */
    &tlErrorExt0Arr[0],
    &tlErrorExt1Arr[0],
    &tlErrorExt2Arr[0],
    &tlErrorExt3Arr[0],
/* Additional error codes for FTP server application program interface */
    &tlErrorExt4Arr[0],
    &tlErrorExt5Arr[0],
    &tlErrorExt6Arr[0],
    &tlErrorExt7Arr[0]
};

#ifdef TM_USE_IPSEC
const char TM_FAR * const tlTreckIpsecError[9] =
{
    &tlErrorIpsec0Arr[0],
    &tlErrorIpsec1Arr[0],
    &tlErrorIpsec2Arr[0],
    &tlErrorIpsec3Arr[0],
    &tlErrorIpsec4Arr[0],
    &tlErrorIpsec5Arr[0],
    &tlErrorIpsec6Arr[0],
    &tlErrorIpsec7Arr[0],
    &tlErrorIpsec8Arr[0]
};
#endif/* TM_USE_IPSEC */

/* 
 * Map error code to an error string.
 */
char TM_FAR * tfStrError( int errorCode )
{
    const char TM_FAR * retPtr;

    retPtr = &tlErrorUnknown[0];
    if (errorCode > TM_ERR_BASE)
    {
        if (errorCode <= TM_ERR_IO_LAST)
/* First set of errors */
        {
            retPtr = tlTreckBaseError[errorCode - (TM_ERR_BASE + 1)];
        }
        else
        {
            if (errorCode >= TM_EWOULDBLOCK)
            {
                if (errorCode <= TM_ERR_BASE_LAST)
/* Network errors */
                {
                    retPtr = tlTreckNetError[errorCode - TM_EWOULDBLOCK];
                }
                else
                {
                    if (errorCode > TM_EXT_ERROR_BASE)
                    {
                        if (errorCode <= TM_EXT_ERROR_LAST)
                        {
/* Extended errors (for ICMP, and FTP server application program interface) */
                            retPtr = tlTreckExtError[   errorCode
                                               - (TM_EXT_ERROR_BASE + 1)];
                        }
#ifdef TM_USE_IPSEC
                        else
                        {
                            if(errorCode >= TM_IPSEC_ERROR_BASE)
                            {
                                if(errorCode <= TM_IPSEC_ERROR_LAST)
                                {
                                    retPtr = tlTreckIpsecError[errorCode
                                            - TM_IPSEC_ERROR_BASE];
                                }
                            }
                        }
#endif /* TM_USE_IPSEC */

                    }
                }
            }
        }
    }
    return (char TM_FAR *)retPtr;
}
