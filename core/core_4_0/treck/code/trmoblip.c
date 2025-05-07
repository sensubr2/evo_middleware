/*
 * Copyright Notice:
 * Copyright Elmic Systems USA Inc. 1997, 1998, 1999, 2000, 2001.
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Elmic Systems USA Inc.
 * Copyright laws and International Treaties protect the contents of this
 * file. Unauthorized use is prohibited. All rights reserved.
 *
 * Description: Mobile IP (node) stub functions
 *
 * Filename: stubs/trmoblip.c
 * Author: Jason
 * Date Created: 4/27/01
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:01:22  $
 * Author:
 * Version:  $Revision:   1.0  $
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
#include "trglobal.h"


int tfMobileIpReRegister(ttUserInterface interfaceHandle,
                         int             flags)
{
    interfaceHandle=interfaceHandle;
    flags=flags;
    return TM_EPROTONOSUPPORT;
}


int tfMobileIpMoveDetect(ttUserInterface interfaceHandle)
{
    interfaceHandle=interfaceHandle;
    return TM_EPROTONOSUPPORT;
}

     
int tfMobileIpMoveNotify(ttUserInterface interfaceHandle,
                         int             flags)
{
    interfaceHandle=interfaceHandle;
    flags=flags;
    return TM_EPROTONOSUPPORT;
}

int tfUseMobileIp(ttUserInterface           interfaceHandle,
                  ttUserMobileNotifyFuncPtr notifyFuncPtr,
                  ttUser32Bit               flags)
{
    interfaceHandle=interfaceHandle;
    notifyFuncPtr=notifyFuncPtr;
    flags=flags;
    return TM_EPROTONOSUPPORT;
}
















  
