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
 * Description: Treck MULTI Context Functions to Store/Retrieve
 *              Device Specific Pointer
 * Filename: trcontxt.c
 * Author: Odile
 * Date Created: 9/22/2000
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:18  $
 * Author:
 * Version:  $Revision:   1.0  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"

int tfDeviceStorePointer( ttUserInterface interfaceHandle,
                          ttVoidPtr       deviceDriverPtr)
{
    ttDeviceEntryPtr devEntryPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidInterface(devEntryPtr);
    if (errorCode == TM_ENOERROR )
    {
        if (devEntryPtr->devDriverPtr == (ttVoidPtr)0)
        {
            devEntryPtr->devDriverPtr = deviceDriverPtr;
        }
        else
        {
            errorCode = TM_EALREADY;
        }
    }
    return errorCode;
}


ttVoidPtr tfDeviceClearPointer( ttUserInterface interfaceHandle )
{
    ttDeviceEntryPtr devEntryPtr;
    ttVoidPtr        deviceDriverPtr;
    int              errorCode;

    devEntryPtr = (ttDeviceEntryPtr)interfaceHandle;
    errorCode = tfValidInterface(devEntryPtr);
    deviceDriverPtr = (ttVoidPtr)0;
    if (errorCode == TM_ENOERROR )
    {
        if (devEntryPtr->devDriverPtr != (ttVoidPtr)0)
        {
            deviceDriverPtr = devEntryPtr->devDriverPtr;
            devEntryPtr->devDriverPtr = (ttVoidPtr)0;
        }
    }
    return deviceDriverPtr;
}

ttVoidPtr tfDeviceGetPointer(ttUserInterface interfaceHandle)
{
    return ((ttDeviceEntryPtr)interfaceHandle)->devDriverPtr;
}

