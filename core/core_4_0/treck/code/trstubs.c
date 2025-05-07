/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.5
*  Task/Module Name    : Stubs
*  File Name           : trstubs.c
*  Author              : Jeremy Samways
*  Originated          : 27 November 2002
*
*  Description         : Stubs for treck.
*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.0  $$Author:   SAMWAYJ  $$Date:   Nov 27 2002 13:05:46  $
*
******************************************************************************/
#include "type.h"
#include "ucos.h"
#include "trsystem.h"
#include "trsocket.h"
#include "trmacro.h"
#include "trtype.h"
#include "trproto.h"
#include "trglobal.h"

/*****************************************************************************
  Stubs for Treck file system
 *****************************************************************************/
void TM_FAR * tfFSOpenFile ( void TM_FAR * userDataPtr,
                             char TM_FAR * pathNamePtr,
                             int           flag,
                             int           type,
                             int           structure )
{
	return NULL;
}

int tfFSCloseFile ( void TM_FAR * userDataPtr, void TM_FAR * fileDataPtr)
{

	return -1;
}

int tfFSReadFile( void TM_FAR * userDataPtr,
                  void TM_FAR * fileDataPtr,
                  char TM_FAR * bufferPtr,
                  int           bufferSize )
{
	return -1;
}

int tfFSWriteFile ( void TM_FAR * userDataPtr,
                    void TM_FAR * fileDataPtr,
                    char TM_FAR * bufferPtr,
                    int           bytes)
{
	return -1;
}


void tfServerAppendToQueue(ttServerQueuePtr  servQueueHeadPtr,
                           ttServerQueuePtr  servQueuePtr,
                           int               queueIndex)
{
}


void tfServerRemoveFromQueue( ttServerQueuePtr  servQueuePtr,
                              int               queueIndex )
{
}
