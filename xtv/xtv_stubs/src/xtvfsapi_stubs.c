/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"

/* project include files */
#include "xtv_stubs.h"
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
#include "stubs_def.h"
#include "pscca.h"
#include "xtvfsapi.h"
#include "ctlg.h"
#include "xtvfsapi.h"

#include "xtvfsapi_tr_stubs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XTV_STUBS_TYPE StubType = E_XTV_STUBS_TYPE_ASSERT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

#ifdef __cplusplus
#endif
#ifndef XTVFS_CONFIG_POSIX_IO
#endif
#ifndef S_IFDIR
#endif
#ifndef S_IFREG
#endif

/*===========================================================================*/
PUBFUNC void XTVFSAPI_TEST_SUPPORT_SetStubType(XTV_STUBS_TYPE type)
{
	StubType = type;
}


/*===========================================================================*/
XTVFSSTATUS XFS_Open(						
				char*			filename,	
				xtvfsMode		mode,		
				XI64*			pfilesize,	
				xtvfsFile*		handle		
				)
{
	XDEBUG_DEFINE_FUNC(XFS_Open)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XFS_TR_STUB_Open(filename, mode, pfilesize, handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetWriteVerifyMode(		
				xtvfsFile	handle,			
				XFS_WRITE_VERIFY_MODE mode	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetWriteVerifyMode)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetWriteVerifyMode(		
				xtvfsFile	handle,			
				XFS_WRITE_VERIFY_MODE *mode	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetWriteVerifyMode)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
int         XTVFS_Read(						
				xtvfsFile	handle,			
				char*		buffer,			
				int			numbytes		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Read)
	int ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
int         XTVFS_Write(					
				xtvfsFile	handle,			
				char*		buffer,			
				int			numBytes,		
				XTVFS_Trans trans_handle	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Write)
	int ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ReadEx(					
				xtvfsFile	handle,			
				char*		buffer,			
				int			numbytes,		
				int*		pbytesRead		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ReadEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_ReadEx(handle, buffer, numbytes, pbytesRead);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_WriteEx(					
				xtvfsFile	handle,			
				char*		buffer,			
				int			numBytes,		
				int*		pbytesWritten	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_WriteEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_WriteEx(handle, buffer, numBytes, pbytesWritten);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Seek(						
				xtvfsFile		handle,		
				XI64*			offset,		
				XFS_SEEK_MODE	origin,		
				XI64*			newOffset	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Seek)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetSize(					
				xtvfsFile	handle,			
				XI64*		psize			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetSize(					
				xtvfsFile	handle,			
				XI64*		psize			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetMaxOffset (			
				xtvfsFile	handle,			
				const XI64*	maxOffset		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetMaxOffset)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetMaxOffset(				
				xtvfsFile	handle,			
				XI64*		maxOffset		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetMaxOffset)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CutFromHead(				
				xtvfsFile	handle,			
				XULONG		size			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CutFromHead)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_FileDivide(					
				xtvfsFile		handle,			
				XULONG			size,			
				char*			newFileName	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_FileDivide)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_FreeRange(				
				xtvfsFile	handle,			
				const XI64*	curOffset,		
				const XI64*	curNumbytes,	
				const XI64*	totalOffset,	
				const XI64*	totalNumbytes	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_FreeRange)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Close(					
				xtvfsFile	handle			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Close)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Close(handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Flush(					
				xtvfsFile	handle			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Flush)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Flush(handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetMinOffset(					
			    xtvfsFile	handle,				
				XI64*		pnumbytes			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetMinOffset)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetFreeContiguousBlocks(			
				xtvfsFile		handle,				
				XI64*			pnumbytes,			
				LBA*			lba,				
				XTVFSDMACB		pdmacompletecb		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetFreeContiguousBlocks)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks(		
				xtvfsFile		handle,				
				XI64*			offset,				
				XI64*			pnumbytes,			
				LBA*			lba,				
				XTVFSDMACB		pdmacompletecb		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetContiguousAllocatedBlocks)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Delete(							
				char*		fileName				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Delete)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Delete(fileName);
			break;
		
		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Rename(							
				char*		oldFileName,			
				char*		newFileName				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Rename)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_stat(								
				char*			filename,			
				XTVFSFileStatus* info				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_stat)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetSafeOffset(					
				char*		filename,				
				XI64*		safeOffset				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetSafeOffset)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Truncate(	    					
													
													
				char*		filename,				
				XI64*       size					
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Truncate)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_MkDir(							
				char*		path					
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_MkDir)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RmDir(							
				char*		path					
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_RmDir)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XFS_IsDir(								
				char*		path,					
				Nboolean*	b_dir					
				)
{
	XDEBUG_DEFINE_FUNC(XFS_IsDir)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XFS_TR_STUB_IsDir(path, b_dir);
			break;


		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_setCWD(							
				char*		path					
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_setCWD)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_getCWD(							
				char*		path					
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_getCWD)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GFirst(							
				xtvfsStatusObject*	statobj,		
				char*				pattern			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GFirst)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GNext(							
				xtvfsStatusObject*	statobj			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GNext)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GDone(							
				xtvfsStatusObject*	statobj			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GDone)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Enumerate(						
				char*				root_search,	
				int					match_flags,	
				char*				match_pattern,	
				int					maxdepth,		
				XTVENUMCB			pxtvenumcb		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Enumerate)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_OpenContext(					
				int*			context			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_OpenContext)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CloseContext(					
				int				context			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CloseContext)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetContextError(				
				int			context				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetContextError)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_OpenEx(						
				char*		filename,			
				xtvfsMode	mode,				
				XI64*		pfilesize,			
				xtvfsFile*	handle,				
				int			context				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_OpenEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_DeleteEx(						
				char*		fileName,			
				int			context				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_DeleteEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RenameEx(						
				char*		oldFileName,		
				char*		newFileName,		
				int			context				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_RenameEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_StatEx(						
				char*			 filename,		
				XTVFSFileStatus* info,			
				int				 context		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_StatEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetSafeOffsetEx(				
				char*		filename,			
				XI64*		safeOffset,			
				int			context				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetSafeOffsetEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_MkDirEx(						
				char*			path,			
				int				context			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_MkDirEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RmDirEx(						
				char*			path,			
				int				context			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_RmDirEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GFirstEx(						
				xtvfsStatusObject*	statobj,	
				char*				pattern,	
				int					context		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GFirstEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_EnumerateEx(					
				char*			root_search,	
				int				match_flags,	
				char*			match_pattern,	
				int				maxdepth,		
				int				context,		
				XTVENUMCB		pxtvenumcb		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_EnumerateEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_setContextCWD(				
				int				context,		
				char*			path			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_setContextCWD)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_getContextCWD(				
				int				context,		
				char*			path			
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_getContextCWD)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetState(						
				char *PpartPath,					
				XTVFS_STATE *pstate				
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetState)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_GetState(PpartPath, pstate);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
const char * XTVFS_GetStateName (               
				XTVFS_STATE state               
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetStateName)
	char* ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Init(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Init)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_InitNew(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_InitNew)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ShutDown(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ShutDown)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XULONG XTVFS_GetXtvfsInitDuration (             
				char *PpartPath						
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetXtvfsInitDuration)
	XULONG ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_DiskFreeSpace(				
				char*			PpartPath,			
				XTVFSSpaceInfo*	diskInfo		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_DiskFreeSpace)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_DiskDataFreeSpace(				
				char*			PpartPath,			
				XTVFSSpaceInfo*	diskInfo,
				unsigned long* pAadditionalConstSize 
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_DiskDataFreeSpace)
	XTVFSSTATUS ret;
	
	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}


/*===========================================================================*/
XTVFSSTATUS XTVFS_PpartFreeSpace(				
				char*			PpartPath,			
				XTVFSSpaceInfo*	ppartInfo		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_PpartFreeSpace)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetTotalReleasedDiskSpace(	
				char*				    PpartPath,	
				XTVFSHiddenSpaceInfo *	hiddenSpaceInfo	
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetTotalReleasedDiskSpace)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_GetTotalReleasedDiskSpace(PpartPath, hiddenSpaceInfo);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}


/*===========================================================================*/
XTVFSSTATUS XTVFS_GetFileClusterSize(
				     xtvfsFile handle, 
				     XULONG*   pClusterSize 
				     )
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetFileClusterSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetParClusterSize(
				    XULONG*    pDataClusterSize, 
				    XULONG*    pStreamClusterSize 
				    )
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetParClusterSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_RequiredAlignment(XULONG*    pReqAlign,  
				    XULONG*    pSectorSize	
				    )
{
	XDEBUG_DEFINE_FUNC(XTVFS_RequiredAlignment)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetPpartRequiredAlignment(char *ppart,XULONG* pReqAlign, XULONG* pSectorSize)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetPpartRequiredAlignment)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ReleaseDiskAccessEx(int diskno)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ReleaseDiskAccessEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ClaimDiskAccessEx(int diskno)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ClaimDiskAccessEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ClaimDiskAccess(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ClaimDiskAccess)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ReleaseDiskAccess(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ReleaseDiskAccess)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Format(						
				char *PpartPath						
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Format)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Format(PpartPath);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetLastError(void)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetLastError)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CreateTransaction(XTVFS_Trans *phandle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CreateTransaction)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CloseTransaction(XTVFS_Trans handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CloseTransaction)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPowerState(					
				char			*PpartPath,		
				XTV_POWER_STATE powerState
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPowerState)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetPowerState(					
				char			*PpartPath,		
				XTV_POWER_STATE *powerState
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetPowerState)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_GetPowerState(PpartPath, powerState);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_AttachPowerObserver(XTVFS_POWER_STATE_CHANGED_NOTIFY callback)
{
	XDEBUG_DEFINE_FUNC(XTVFS_AttachPowerObserver)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			/* currently nothing to do with this */
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetAvailablePowerStates(
				char			*PpartPath,		
				int				*powerStates		
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetAvailablePowerStates)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_GetAvailablePowerStates(PpartPath, powerStates);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
int XTVFS_PowerReady(
				char			*PpartPath,		
				XTV_POWER_STATE powerState
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_PowerReady)
	int ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_PowerReady(PpartPath, powerState);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS  XTVFS_TestExecuteOnDisk (
		char				*ppart_id,		
		int					test,			
		void				*inParams,		
		void				*outParams,		
		XTVFS_TestCallback	callback		
		)
{
	XDEBUG_DEFINE_FUNC(XTVFS_TestExecuteOnDisk)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS  XTVFS_TestAbort(
		char					*ppart_id,	
		int						*result		
		)
{
	XDEBUG_DEFINE_FUNC(XTVFS_TestAbort)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_TestAbortAsynch(
		char*					ppart_id,	
		int						test_id,	
		int						*abortResult,
		XTVFS_TestAbortCallback callback    
		)
{
	XDEBUG_DEFINE_FUNC(XTVFS_TestAbortAsynch)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS  XTVFS_TestGetInfo (
		char				*ppart_id,		
		int					infoType,		
		void				*inParams,		
		void				*outParams		
		)
{
	XDEBUG_DEFINE_FUNC(XTVFS_TestGetInfo)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverRegister(char* PpartPath, int eventMask, XTVFS_ObserverNotify callback, int* observerHandle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ObserverRegister)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_ObserverUnRegister(int observerHandle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_ObserverUnRegister)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CheckFileSystem (char *PpartPath, XFS_CHECK_MODE mode, XFS_CHECK_RESULT *result)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CheckFileSystem)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Mount (char *PpartPath)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Mount)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Mount(PpartPath);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_UnMount (char *PpartPath,int b_DiskExtracted)
{
	XDEBUG_DEFINE_FUNC(XTVFS_UnMount)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_UnMount(PpartPath, b_DiskExtracted);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Bind (char *device_name, char *partition_name, char *drive_letter,int PpartInfoHandle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_Bind)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_Bind(device_name, partition_name, drive_letter, PpartInfoHandle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_UnBind(char *PpartPath)
{
	XDEBUG_DEFINE_FUNC(XTVFS_UnBind)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_UnBind(PpartPath);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPartitionLabel (char *PpartPath,char *label)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPartitionLabel)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_SetPartitionLabel(PpartPath, label);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetPartitionLabel(char *PpartPath,char *label)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetPartitionLabel)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_GetPartitionLabel(PpartPath, label);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CreatePpartInfoBag(char *PpartPath,int *handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CreatePpartInfoBag)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_CreatePpartInfoBag(PpartPath, handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_DestroyPpartInfoBag(int handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_DestroyPpartInfoBag)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_DestroyPpartInfoBag(handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoSectorSize(int handle,XUSHORT sector_size)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoSectorSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_SetPpartInfoSectorSize(handle, sector_size);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoTotalSectors(int handle,XI64 *xtotal_sectors)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoTotalSectors)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_SetPpartInfoTotalSectors(handle, xtotal_sectors);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_BindInfoDontUpdateModificationTime(int handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_BindInfoDontUpdateModificationTime)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_BindInfoDontUpdateModificationTime(handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoDontUpdateModificationTime(int handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoDontUpdateModificationTime)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_SetPpartInfoDontUpdateModificationTime(handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoPartitionType(int handle, XPARTITON_TYPE partition_type)
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoPartitionType)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_SetPpartInfoPartitionType(handle, partition_type);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_FormatEx(char *pPartPath, int handle)
{
	XDEBUG_DEFINE_FUNC(XTVFS_FormatEx)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		case E_XTV_STUBS_TYPE_TEST_RESOURCE:
			ret = XTVFS_TR_STUB_FormatEx(pPartPath, handle);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}


/*===========================================================================*/
XTVFSSTATUS XTVFS_GetDirSize(char *DirectoryPath, XI64 *DirSize)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetDirSize)
	XTVFSSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	switch (StubType)
	{
		case E_XTV_STUBS_TYPE_ASSERT:
			XDEBUG_ASSERT(0);
			break;

		default :
			XDEBUG_ERROR_1(0u, "Unknown Stub type %%d", StubType);
			XDEBUG_ASSERT(0);
			break;
	}

	return ret;
}
#ifdef __cplusplus
#endif

