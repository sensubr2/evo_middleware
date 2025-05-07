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
 * Description: Treck telnet server stub functions
 * Filename: stubs/trtelntd.c
 * Author: Jason
 * Date Created: 6/15/99
 *
 * Modification History
 * Date: $Date:   Sep 19 2002 16:03:26  $
 * Author:
 * Version:  $Revision:   1.4  $
 * Description:
 *
 */ 

#include "trsocket.h"

int tfTeldUserStop(void) 
{
	return TM_EPROTONOSUPPORT;
}

int tfTeldUserExecute(void)
{
	return TM_EPROTONOSUPPORT;
}

int tfTeldUserStart( int telnetOptionsAllowed,
                     int maxConnections,
                     int maxBackLog,
                     int blockingState )
{
	telnetOptionsAllowed=telnetOptionsAllowed;
	maxConnections=maxConnections;
	maxBackLog=maxBackLog;
	blockingState=blockingState;
	return TM_EPROTONOSUPPORT;
}



int tfTeldUserSend( ttUserTeldHandle teldHandle,
                    char TM_FAR *    teldSendBuf,
                    int              teldBytes,
                    int              eolFlag )
{
	teldHandle=teldHandle;
	teldSendBuf=teldSendBuf;
	teldBytes=teldBytes;
	eolFlag=eolFlag;
	return TM_EPROTONOSUPPORT;
}


int tfTeldUserClose( ttUserTeldHandle teldHandle ) 
{
	teldHandle=teldHandle;
	return TM_EPROTONOSUPPORT;
}


void tfTeldOpened( ttUserTeldHandle            teldHandle,
                   struct sockaddr_in TM_FAR * sockAddrPtr )
{
	teldHandle=teldHandle;
	sockAddrPtr=sockAddrPtr;
	return;
}



int tfTeldIncoming( ttUserTeldHandle teldHandle,
                    char    TM_FAR * teldRecvBuf,
                    int              teldBytes,
                    int              eolFlag )
{
	teldHandle=teldHandle;
	teldRecvBuf=teldRecvBuf;
	teldBytes=teldBytes;
	eolFlag=eolFlag;
	return TM_EPROTONOSUPPORT;
}

void tfTeldClosed(ttUserTeldHandle teldHandle)
{
	teldHandle=teldHandle;
	return;
}
