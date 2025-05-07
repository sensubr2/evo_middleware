/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001, 2002.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description:     Device Driver Single Scattered Send function APIs
 * Filename:        trscatds.c
 * Author:          Odile
 * Date Created:    06/10/2002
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

#ifdef TM_USE_DRV_ONE_SCAT_SEND
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*
 * tfUseInterfaceOneScatSend Function Description
 * Specify a driver driver scattered send function. This enables the stack
 * to call the device driver with a single send function per packet
 * (scattered or not).
 * User need to call tfUseInterfaceOneScatSend between the 
 * tfAddInterface, and tfOpenInterface/tfConfigInterface calls.
 * 1. Check that the interface is a valid added interface
 * 2. Check that the transmit queue is not enabled. Not supported with 
 *    this call.
 * 3. Check that the intrface is not point to point. Not supported with
 *    this call.
 * 3. Add the single scattered send function on the interface.
 * Parameters
 * interfaceHandle
 * devScatRecvFuncPtr
 * Returns
 * TM_ENOERROR  Success
 * TM_EINVAL    error in Parameter.
 */
int tfUseInterfaceOneScatSend (
                ttUserInterface         interfaceHandle,
                ttDevOneScatSendFuncPtr drvOneScatSendFuncPtr )
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    errorCode = TM_ENOERROR;
    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
/* Check parameter */
    errorCode = tfValidInterface(devEntryPtr);
    if ( errorCode == TM_ENOERROR )
    {
        if (drvOneScatSendFuncPtr == (ttDevOneScatSendFuncPtr)0)
        {
            errorCode = TM_EINVAL;
        }
/* 
 * Cannot set after device has been opened.
 * Cannot use scatter send with transmit queue, or on point to point 
 * interface.
 */
        if (    tm_16bit_one_bit_set(devEntryPtr->devFlag,
                                     TM_DEV_OPENED)
             || (devEntryPtr->devXmitEntryPtr != (ttDevXmitEntryPtr)0 )
             || (tm_ll_is_pt2pt(devEntryPtr)) )
        {
            errorCode = TM_EPERM;
        }
        if (errorCode == TM_ENOERROR)
        {
            devEntryPtr->devOneScatSendFuncPtr = drvOneScatSendFuncPtr;
        }
    }
    return (errorCode);
}


#else /* !TM_USE_DRV_ONE_SCAT_SEND */


#ifdef TM_LINT
LINT_UNUSED_HEADER
#endif/* TM_LINT */

/* To allow link for builds when TM_USE_DRV_ONE_SCAT_SEND is not defined */
int tvScatDsDummy = 0;

#endif /* TM_USE_DRV_ONE_SCAT_SEND */
