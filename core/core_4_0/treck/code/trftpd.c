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
 * Description:  FTPD stub function
 * Filename:     stub/trftpd.c
 * Author:       Odile
 * Date Created: 12/17/98
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:58  $
 * Author:
 * Version:  $Revision:   1.3  $
 * Description:
 *
 */ 

#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"


int tfFtpdUserStart ( int fileFlags,
                      int maxConnections,
                      int maxBackLog,
                      int idleTimeout,
                      int blockingState)
{
    fileFlags = fileFlags;
    maxConnections = maxConnections;
    maxBackLog = maxBackLog;
    idleTimeout = idleTimeout;
    blockingState = blockingState;
    return TM_EPROTONOSUPPORT;
}

int tfFtpdUserStop (void)
{
    return TM_EPROTONOSUPPORT;
}

int tfFtpdUserExecute (void)
{
    return TM_EPROTONOSUPPORT;
}
