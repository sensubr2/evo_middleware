/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998, 1999, 2000
 * Copyright Treck Incorporated 1997, 1998, 1999, 2000
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Device Driver options: tfInterfaceSetOptions()
 *
 * Filename: trdevopt.c
 * Author: Odile
 * Date Created: 01/18/00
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
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#ifdef TM_LOCK_NEEDED
#include "trglobal.h"
#endif /* TM_LOCK_NEEDED */

/*
 * tfInterfaceSetOptions function description:
 * Called by the user to set some interface options:
 * TM_DEV_OPTIONS_RECV_COPY
 *    Make tfRecvInterface() copy received driver buffers whose length
 *    is smaller than the option threshold to a newly allocated smaller
 *    buffer. This option cannot be used
 *    on a point to point device, as a point to point link layer receive
 *    function copies the receive buffer into a new buffer, to unstuf
 *    the bytes.
 * or
 * TM_DEV_OPTIONS_XMIT_TASK
 *    Turn on/off a transmit task for flow control between the TCP/IP stack
 *    and the device driver send function. Can only be changed when device
 *    is not opened (i.e not configured).
 */
int tfInterfaceSetOptions ( ttUserInterface interfaceHandle,
                            int             optionName,
                            void   TM_FAR * optionValuePtr,
                            int             optionLength)
{
    ttDeviceEntryPtr   devEntryPtr;
    short              optionValue;
    int                errorCode;
#ifdef TM_MOBILE_IP4
    ttMipOptionFuncPtr mipOptionFuncPtr;
#endif /* TM_MOBILE_IP4 */

    errorCode = TM_EINVAL; /* assume bad parameter */
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    optionValue = 0; /* Compiler warning */
/* Check on parameters */
    if ( tfValidInterface(devEntryPtr) == TM_ENOERROR )
    {
#ifdef TM_MOBILE_IP4
        if ((unsigned) optionName >= TM_MIP_OPTION_BASE)
        {
            if ( (devEntryPtr->devMobileIp4VectPtr != (ttMobileVectPtr) 0) &&
                 (devEntryPtr->devMobileIp4VectPtr->mipOptionFuncPtr != 
                                                            (ttMipOptionFuncPtr) 0) )
            {
                mipOptionFuncPtr = 
                    devEntryPtr->devMobileIp4VectPtr->mipOptionFuncPtr;
                errorCode = (*mipOptionFuncPtr)(interfaceHandle,
                                    optionName,
                                    optionValuePtr,
                                    optionLength,
                                    TM_MIP_SET_OPTION);
            }
            else
            {
                errorCode = TM_ENOPROTOOPT;
            }

            goto interfaceSetOptFinish;
        }
#endif /* TM_MOBILE_IP4 */

/* Lock device */
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
/* Check on length of option */
        if (optionName & TM_DEV_OFLAG_SHORT)
        {
            if (    (optionLength == (int)sizeof(short))
                 && (optionValuePtr != (void TM_FAR *)0) )
            {
                optionValue = *((short TM_FAR *)optionValuePtr);
                errorCode = TM_ENOERROR;
            }
        }
        else
        {
            if (optionName & TM_DEV_OFLAG_UCHAR)
            {
                if  (    (optionLength == (int)sizeof(unsigned char))
                      && (optionValuePtr != (void TM_FAR *)0) )
                {
                    optionValue = *((unsigned char TM_FAR *)optionValuePtr);
                    errorCode = TM_ENOERROR;
                }
            }
        }

/* End of check on length of option */
/* Check on value of option */
        if (    (errorCode == TM_ENOERROR)
             && (optionName & TM_DEV_OFLAG_ABSOLUTE)
             && (optionValue < 0) )
        {
            errorCode = TM_EINVAL;
        }
/* End of check on value of option. */
/* Check if option is allowed on the device */
        if (    ( errorCode == TM_ENOERROR )
             && ( optionName & TM_DEV_OFLAG_NOT_PT2PT )
             && ( tm_ll_is_pt2pt(devEntryPtr) ) )
/* Disally changing some options if device is point to point */
        {
            errorCode = TM_EPERM;
        }
        if (    ( errorCode == TM_ENOERROR )
             && ( optionName & TM_DEV_OFLAG_NOT_OPEN )
             && ( tm_16bit_one_bit_set( devEntryPtr->devFlag,
                                        TM_DEV_OPENED) ) )
        {
/* Disallow changing some options after device has been configured */
            errorCode = TM_EPERM;
        }
        if (errorCode == TM_ENOERROR)
        {
/*
 * Lock device driver lock. OK to keep the device lock, since we never lock
 * the device lock after locking the device driver lock
 */
            tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
            switch (optionName)
            {
/*
 * User gives a threshold value, so that we try and copy receive driver
 * buffers whose size are smaller than the given threshold option value
 * to a new buffer.
 */
                case TM_DEV_OPTIONS_RECV_COPY:
                    devEntryPtr->devRecvCopyThreshHold = (tt16Bit)optionValue;
                    break;
                case TM_DEV_OPTIONS_XMIT_TASK:
/*
 * Use a transmit task for flow control between the TCP/IP stack and
 * a device driver
 */
                    if (optionValue > 0)
                    {
                        if (tm_iface_xmit_queue_option(interfaceHandle))
/* Disallow transmit task, if a transmit buffer queue is used */
                        {
                            errorCode = TM_EPERM;
                        }
                        else
                        {
/* Allow transmit task */
                            devEntryPtr->devFlag |= TM_DEV_XMIT_TASK;
                        }
                    }
                    else
                    {
/* Reset transmit task usage */
                        devEntryPtr->devFlag &= ~TM_DEV_XMIT_TASK;
                        devEntryPtr->devXmitTaskPacketPtr = (ttPacketPtr)0;
                    }
                    break;

/*
 * Maximum number of BOOTP/DHCP request retries.
 */
                case TM_DEV_OPTIONS_BOOT_RETRIES:
                    devEntryPtr->devBtMaxRetries = (unsigned char)optionValue;     
                    break;

/*
 * Initial timeout value for BOOTP/DHCP requests.  
 */
                case TM_DEV_OPTIONS_BOOT_TIMEOUT:
                    devEntryPtr->devBtInitTimeoutIntv = 
                                                    (unsigned char)optionValue;                        
                    break;

#ifdef TM_USE_DRV_SCAT_RECV
/* 
 * For driver scattered recv only. Set the minimum number of
 * bytes at the head of a packet that have to be contiguous. 
 * If a scattered recv buffer is received with a first link length below that 
 * minimum, that minimum number of bytes is copied into a new buffer.
 * (Default value is TM_DEV_DEF_RECV_CONT_HDR_LENGTH) .
 */
                case TM_DEV_OPTIONS_SCAT_RECV_LENGTH:
                    devEntryPtr->devRecvContiguousHdrLength = 
                                                        (tt16Bit)optionValue;
                    break;
#endif /* TM_USE_DRV_SCAT_RECV */
                default:
                    break;
            }
/* UnLock device driver lock. */
            tm_call_unlock(&(devEntryPtr->devDriverLockEntry));
        }
/* UnLock device lock. */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }

#ifdef TM_MOBILE_IP4

interfaceSetOptFinish:

#endif /* TM_MOBILE_IP4 */

    return errorCode;
}
