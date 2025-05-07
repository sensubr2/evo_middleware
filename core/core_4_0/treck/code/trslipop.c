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
 * Description: SLIP Set Options function (tfSlipSetOptions())
 *
 * Filename: trslipop.c
 * Author: Odile
 * Date Created: 01/24/00
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:32  $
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
 * Local macros
 */

#define TM_SLIP_VECT_NULL_PTR (ttSlipVectPtr)0


int tfSlipSetOptions ( ttUserInterface interfaceHandle,
                       int             optionName,
                       void   TM_FAR * optionValuePtr,
                       int             optionLength )
{
    ttDeviceEntryPtr  devEntryPtr;
    ttSlipVectPtr     slipVectPtr;
    tt8BitPtr         sendDataPtr;
    short             optionValue;
    int               errorCode;

    errorCode = TM_EINVAL;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    if ( tfValidInterface(devEntryPtr) == TM_ENOERROR )
    {
        tm_call_lock_wait(&(devEntryPtr->devLockEntry));
        if ( tm_ll_is_slip(devEntryPtr) )
        {
/*
 * Lock device driver lock. OK to keep the device lock, since we never lock
 * the device lock after locking the device driver lock
 */
            tm_call_lock_wait(&(devEntryPtr->devDriverLockEntry));
            switch (optionName)
            {
                case TM_SLIP_OPT_SEND_BUF_SIZE:
                    if (optionLength == (int)sizeof(short))
                    {
                        optionValue = *((short TM_FAR *)optionValuePtr);
                        if (optionValue >= 1)
                        {

                            errorCode = TM_ENOERROR;
                            slipVectPtr = (ttSlipVectPtr)
                                            (devEntryPtr->devStateVectorPtr);
                            if (slipVectPtr == TM_SLIP_VECT_NULL_PTR)
                            {
                                errorCode = tfSlipVectInit(devEntryPtr);
                                slipVectPtr = (ttSlipVectPtr)
                                            (devEntryPtr->devStateVectorPtr);
                            }
                            else
                            {
                                if (    slipVectPtr->slipsSendDataPtr
                                     != &(slipVectPtr->slipsSendBuf[0]) )
                                {
                                    tm_free_raw_buffer(
                                             slipVectPtr->slipsSendDataPtr);
                                    slipVectPtr->slipsSendDataPtr =
                                             &(slipVectPtr->slipsSendBuf[0]);
                                    slipVectPtr->slipsSendBufSize =
                                                       TM_SLIP_DEF_SEND_SIZE;
                                }
                            }
                            if (slipVectPtr != TM_SLIP_VECT_NULL_PTR)
                            {
                                if (optionValue > TM_SLIP_DEF_BUF_SIZE)
                                {
                                    sendDataPtr =
                                            (tt8BitPtr)tm_get_raw_buffer( \
                                            (ttPktLen)(tt16Bit)optionValue);
                                    if ( sendDataPtr != (tt8BitPtr)0 )
                                    {
                                        slipVectPtr->slipsSendDataPtr =
                                                                sendDataPtr;
                                        slipVectPtr->slipsSendBufSize =
                                                                 optionValue;
                                    }
                                    else
                                    {
                                        errorCode = TM_ENOBUFS;
                                    }
                                }
                                else
                                {
                                    slipVectPtr->slipsSendBufSize =
                                                                 optionValue;
                                }
                            }
                        }
                    }
                    break;
                default:
                    errorCode = TM_EPROTONOSUPPORT;

            }
/* UnLock device driver lock. */
            tm_call_unlock(&(devEntryPtr->devDriverLockEntry));
        }
        else
        {
            errorCode = TM_EPERM;
        }
/* UnLock device lock. */
        tm_call_unlock(&(devEntryPtr->devLockEntry));
    }
    return errorCode;
}
