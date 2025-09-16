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

#ifndef __eHDDMGR_UTILS_H_
#define __eHDDMGR_UTILS_H_

#include "xtvser_common.h"
#include "x37_common.h"
#include "x37_ehddmgr.h"

#define eHDDMGR_MAX_SESSIONS	( 10 )
#define eHDDMGR_INVALID_SESSION_HANDLE ( 0xFFFF )
#define eHDDMGR_MAX_FILE_NAME_LEN	(32)

typedef XUSHORT	eHDDMGR_SESSION_HANDLE;
typedef XULONG 	eHDDMGR_CALLBACK_TYPE_MASK;	

typedef enum _eHDDMGR_CONTENT_COPY_TYPE
{
	E_eHDDMGR_CONTENT_TYPE_COPY_NONE = -1,
	E_eHDDMGR_CONTENT_TYPE_HDD2HDD_FILE_COPY,	
	E_eHDDMGR_CONTENT_TYPE_HDD2NW_FILE_COPY,	
	E_eHDDMGR_CONTENT_TYPE_COPY_LAST
} eHDDMGR_CONTENT_COPY_TYPE;

typedef enum _eHDDMGR_CALLBACK_TYPE
{
	E_eHDDMGR_CALLBACK_NONE,
	E_eHDDMGR_CALLBACK_TRANSFER_STATE = 0x01,
	E_eHDDMGR_CALLBACK_TRANSFER_PROGRESS = 0x02,
	E_eHDDMGR_CALLBACK_LAST
} eHDDMGR_CALLBACK_TYPE;

typedef enum _eHDDMGR_TRANSFER_STATE
{
	E_eHDDMGR_FILE_TRANSFER_NONE = -1,
	E_eHDDMGR_FILE_TRANSFER_STARTED,
	E_eHDDMGR_FILE_TRANSFER_IN_PROGRESS,		
	E_eHDDMGR_FILE_TRANSFER_COMPLETED,
	E_eHDDMGR_FILE_TRANSFER_ERROR_OCCURED,
	E_eHDDMGR_FILE_TRANSFER_INTERRUPTED,
	E_eHDDMGR_FILE_TRANSFER_LAST
} eHDDMGR_TRANSFER_STATE;

typedef void ( *eHDDMGR_TRANSFER_CB ) ( eHDDMGR_SESSION_HANDLE, eHDDMGR_TRANSFER_STATE, XULONG );

typedef struct _eHDDMGR_SESSION_PARAMS
{
	XUCHAR sessionActive; 
	XUCHAR reservedByte; 
	XUSHORT sessionHandle;
	XUSHORT xferdfileCount; 
	XUSHORT totalFilesForTx; 
	XULONG transferRate;
	XCHAR* srcFilePath;
	XCHAR* destFilePath;
	eHDDMGR_CALLBACK_TYPE_MASK txCbMask;
	eHDDMGR_TRANSFER_CB txCallbackFn;
	eHDDMGR_CONTENT_COPY_TYPE sessionTxType; 
}eHDDMGR_SESSION_PARAMS; 



PUBFUNC XSTATUS eHDDMGR_SessionCreate  ( 
						_in_ eHDDMGR_CONTENT_COPY_TYPE txType, 
						_in_out_ eHDDMGR_SESSION_HANDLE *ptxHandle);

PUBFUNC XSTATUS eHDDMGR_SessionDestroy( _in_ eHDDMGR_SESSION_HANDLE txHandle );

PUBFUNC XSTATUS eHDDMGR_SetSessionParams ( 
						_in_ eHDDMGR_SESSION_HANDLE txHandle,
						_in_ XULONG transferRate, 
						_in_ eHDDMGR_TRANSFER_CB	txCallback,
						_in_ eHDDMGR_CALLBACK_TYPE_MASK cbTypeMask);

PUBFUNC XSTATUS eHDDMGR_SetTransferParams  ( 
						_in_ eHDDMGR_SESSION_HANDLE txHandle,
						_in_ XCHAR* srcPath,
						_in_ XCHAR* destPath );
PUBFUNC XSTATUS eHDDMGR_StartTransfer  ( _in_ eHDDMGR_SESSION_HANDLE txHandle );
PUBFUNC XSTATUS eHDDMGR_StopTransfer  ( _in_ eHDDMGR_SESSION_HANDLE txHandle );

#endif /*__eHDDMGR_UTILS_H_*/ 

