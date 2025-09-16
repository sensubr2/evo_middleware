/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _eHDDMGR_INT_H_
#define _eHDDMGR_INT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "xdebug_ng.h"
#include "xdebug_api.h"
#include "xtvser_common.h"
#include "xtv1_037.h"

#define eHDDMGR_SAMIF_CLIENTID 				4
#define eHDDMGR_BUFFER_ALIGNMENT				(512)
#define eHDDMGR_MAX_TX_CHUNK_SIZE 		(65536)/* 64KB (188*4096*2) change to  ~3MB */
#define eHDDMGR_MAX_PATH_SIZE				(256)

typedef enum _eHDDMGR_MESSAGE_CLASS
{
	E_eHDDMGR_MESSAGE_CLASS_NONE,
	E_eHDDMGR_MESSAGE_CLASS_TASK,
	E_eHDDMGR_MESSAGE_CLASS_LAST
} eHDDMGR_MESSAGE_CLASS;

typedef enum _eHDDMGR_FILE_TX_CB_MSG
{
	E_eHDDMGR_FILE_TX_NONE = -1,
	E_eHDDMGR_FILE_TX_STARTED,
	E_eHDDMGR_FILE_TX_PROGRESS,	
	E_eHDDMGR_FILE_TX_COMPLETED,
	E_eHDDMGR_FILE_TX_ERROR,
	E_eHDDMGR_FILE_TX_ABRUPTED,		
	E_eHDDMGR_FILE_TX_LAST
} eHDDMGR_FILE_TX_CB_MSG;

typedef void ( *eHDDMGR_FILE_TX_CB ) ( eHDDMGR_FILE_TX_CB_MSG, XULONG, XULONG );

PUBFUNC XSTATUS eHDDMGR_Tx_Init(void);
PUBFUNC	void eHDDMGR_Tx_RegisterCallback ( eHDDMGR_FILE_TX_CB txCbFunc, XUSHORT txCbData );
PUBFUNC XSTATUS eHDDMGR_Tx_SendMessage(_in_ XMSG* msg);
PUBFUNC XSTATUS eHDDMGR_Tx_TriggerTransfer ( XMSG *msg, XBOOL bIsStart );
PUBFUNC XSTATUS eHDDMGR_SAMIF_TransferFile ( XCHAR * srcPath, XCHAR * destPath );
PUBFUNC XSTATUS eHDDMGR_SAMIF_TerminateTransfer ( XBOOL bNeedToTerminate );
PUBFUNC	XSTATUS	eHDDMGR_SAMIF_CreateDir ( XCHAR* destPath );
PUBFUNC XSTATUS eHDDMGR_SAMIF_GetDirSize ( XCHAR *srcPath, XI64* dirSize );
PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveFirstFileName ( XCHAR *dirPath, XCHAR *fileName );
PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveNextFileName ( XCHAR *dirPath, XCHAR *fileName );
PUBFUNC XSTATUS eHDDMGR_SAMIF_RetrieveDone ( void );
PUBFUNC XSTATUS eHDDMGR_SAMIF_RemoveDir ( XCHAR *dirPath );
PUBFUNC void eHDDMGR_SAMIF_RegisterNotifyFn ( eHDDMGR_FILE_TX_CB txCbFunc, XUSHORT txCbData );
#endif /*_eHDDMGR_INT_H_*/

