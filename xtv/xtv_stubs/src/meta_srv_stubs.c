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
#include "meta_srv.h"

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


/*===========================================================================*/
META_STATUS MetaServicesInit	(void)
{
	XDEBUG_DEFINE_FUNC(MetaServicesInit)
	META_STATUS ret;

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
META_STATUS MetaSrvRegRecStartData	(META_FN_GET_RS_DATA		fnGetRecStartData,
									 META_FN_NOTIFY_RS_DATA		fnNotifyRecStartData,
									 const char				   *idString)
{
	XDEBUG_DEFINE_FUNC(MetaSrvRegRecStartData)
	META_STATUS ret;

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
META_STATUS MetaSrvOpenForCut	(META_FILE_DIR			directoryHandle,
								 META_CONTEXT		   *pContextHandle)
{
	XDEBUG_DEFINE_FUNC(MetaSrvOpenForCut)
	META_STATUS ret;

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
META_STATUS MetaSrvStoreRecStartData	(META_CONTEXT			contextHandle,
										 const char			   *idString,
										 const char			   *dataBuffer,
										 unsigned int			dataLength,
										 META_PACKET_NUM		dataPacketNumber)
{
	XDEBUG_DEFINE_FUNC(MetaSrvStoreRecStartData)
	META_STATUS ret;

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
META_STATUS MetaSrvGetDuration	(META_FILE_DIR			directoryHandle,
								 META_TIME			   *pDuration)
{
	XDEBUG_DEFINE_FUNC(MetaSrvGetDuration)
	META_STATUS ret;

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
META_STATUS MetaSrvGetPacketSizeByDir	(META_FILE_DIR			directoryHandle,
										 unsigned int		   *pLen)
{
	XDEBUG_DEFINE_FUNC(MetaSrvGetPacketSizeByDir)
	META_STATUS ret;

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
META_STATUS MetaSrvGetVideoEncodingTypeByDir	(META_FILE_DIR			directoryHandle,
												 XSTREAM_ENCODING_TYPE *pVideoEncodingType)
{
	XDEBUG_DEFINE_FUNC(MetaSrvGetVideoEncodingTypeByDir)
	META_STATUS ret;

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
META_STATUS MetaStartCaConversion	(META_FILE_DIR			directoryHandle,
									 XCONNECTION			connectionHandle,
									 XBOOL					resumeAllowed,
									 META_FN_CONVERT_END	fnCaConvertEnd,
									 META_FN_CONVERT_PROG	fnCaConvertProgress,
									 META_CONTEXT			*pContextHandle)
{
	XDEBUG_DEFINE_FUNC(MetaStartCaConversion)
	META_STATUS ret;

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
META_STATUS MetaStopCaConversion	(META_CONTEXT			contextHandle,
									 XBOOL					resumeLater)
{
	XDEBUG_DEFINE_FUNC(MetaStopCaConversion)
	META_STATUS ret;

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
META_STATUS MetaGetPlaybackRecordTime	(META_CONTEXT			contextHandle,
										 META_TIME			   *pTimeOffsetMsec,
										 XULONG				   *pRecordTimeAnsiSec)
{
	XDEBUG_DEFINE_FUNC(MetaGetPlaybackRecordTime)
	META_STATUS ret;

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
META_STATUS MetaSrvResetTimeBase	(META_FILE_DIR			directoryHandle,
									 META_TIME			   *pBaseOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvResetTimeBase)
	META_STATUS ret;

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
META_STATUS MetaSrvConvertFileOffset	(META_FILE_DIR			directoryHandle,
										 META_TIME				timeOffset,
										 int					fromStart,
										 META_PACKET_NUM	   *pPacketOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvConvertFileOffset)
	META_STATUS ret;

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
META_STATUS MetaSrvTimeToPacket	(META_CONTEXT			contextHandle,
								 META_TIME				timeOffset,
								 int					fromStart,
								 META_PACKET_NUM	   *pPacketOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvTimeToPacket)
	META_STATUS ret;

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
META_STATUS MetaSrvConvertPacket	(META_FILE_DIR		 directoryHandle,
									 META_PACKET_NUM     packetNumber,
									 META_TIME          *pTime,
									 META_PACKET_NUM    *pNewPacketNumber)
{
	XDEBUG_DEFINE_FUNC(MetaSrvConvertPacket)
	META_STATUS ret;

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
META_STATUS MetaSrvCutRecordingFile	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		packetOffset,
									 META_TIME			   *pTimeOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvCutRecordingFile)
	META_STATUS ret;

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
META_STATUS MetaSrvCutStart	(META_CONTEXT			contextHandle,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvCutStart)
	META_STATUS ret;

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
META_STATUS MetaSrvDivideFile	(META_FILE_DIR			sourceDirectory,
								 META_FILE_DIR			destDirectory,
								 META_PACKET_NUM		packetOffset,
								 META_TIME			   *pTimeOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvDivideFile)
	META_STATUS ret;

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
META_STATUS MetaSrvDivide	(META_CONTEXT			sourceContext,
							 META_FILE_DIR			destDirectory,
							 META_PACKET_NUM		packetOffset,
							 META_TIME			   *pTimeOffset)
{
	XDEBUG_DEFINE_FUNC(MetaSrvDivide)
	META_STATUS ret;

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
META_STATUS MetaSrvCloseAfterCut	(META_CONTEXT			contextHandle)
{
	XDEBUG_DEFINE_FUNC(MetaSrvCloseAfterCut)
	META_STATUS ret;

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
META_STATUS MetaSrvTerm	(META_FN_TERM_NOTIFY	fnTermNotify,
						 void				   *pNotifyData)
{
	XDEBUG_DEFINE_FUNC(MetaSrvTerm)
	META_STATUS ret;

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
META_STATUS MetaSrvGetPmtByTime	(META_CONTEXT		contextHandle,
								 META_PACKET_NUM    packetOffset,
								 char				*PmtVarName)
{
	XDEBUG_DEFINE_FUNC(MetaSrvGetPmtByTime)
	META_STATUS ret;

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
META_STATUS MetaSrvOpenSessionByDir(META_FILE_DIR    directoryHandle,
                                    META_SESSION	 *pSessionHandle)
{
	XDEBUG_DEFINE_FUNC(MetaSrvOpenSessionByDir)
	META_STATUS ret;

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
META_STATUS MetaSrvCloseSession(META_SESSION    sessionHandle)
{
	XDEBUG_DEFINE_FUNC(MetaSrvCloseSession)
	META_STATUS ret;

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
META_STATUS MetaSrvConvertTimeToBytes(META_SESSION    sessionHandle,
									  META_TIME       timeOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte)
{
	XDEBUG_DEFINE_FUNC(MetaSrvConvertTimeToBytes)
	META_STATUS ret;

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
META_STATUS MetaSrvConvertBytesToTime(META_SESSION    sessionHandle,
									  XI64            byteOffset,
									  META_TIME		  *pTime,
									  XI64            *pByte)
{
	XDEBUG_DEFINE_FUNC(MetaSrvConvertBytesToTime)
	META_STATUS ret;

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
META_STATUS MetaGetSafeLastTimeAndPacket (META_FILE_DIR		directoryHandle,
										  META_TIME		   *pLastTime,
										  META_PACKET_NUM  *pLastPacket)
{
	XDEBUG_DEFINE_FUNC(MetaGetSafeLastTimeAndPacket)
	META_STATUS ret;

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
META_STATUS MetaTruncateByPacket	(META_FILE_DIR			directoryHandle,
									 META_PACKET_NUM		truncateOffset,
									 META_TIME			   *pTime)
{
	XDEBUG_DEFINE_FUNC(MetaTruncateByPacket)
	META_STATUS ret;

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
META_STATUS MetaSrvPrintRecordStatus	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	XDEBUG_DEFINE_FUNC(MetaSrvPrintRecordStatus)
	META_STATUS ret;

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
META_STATUS MetaSrvPrintPlayStatus	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	XDEBUG_DEFINE_FUNC(MetaSrvPrintPlayStatus)
	META_STATUS ret;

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

                                                                
