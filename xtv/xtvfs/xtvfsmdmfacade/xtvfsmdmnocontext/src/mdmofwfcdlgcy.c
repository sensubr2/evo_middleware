/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: MdmOfwFcdLgcy.c $    $Revision: 3 $
  VSS last change:    $Author: Szak $    $Date: 10/01/03 4:19p $    $Modtime: 10/01/03 3:13p $

\*****************************************************************************/
#include "meta_def.h"
#include "meta_srv.h"
#include "xtvdisk.h"
#include "mdmofwfacade.h"

const char *MdmOfwFacade_ver_version_str = "@(#)XTVFS. Legacy MdmOfwFacade";

int MofOffsetTranslate(
	char*			fileName,
	XI64			timeOffset,
	int				fromStart,
	XI64*			packetOffset,
	unsigned long*	mofHandle
	)
{
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM 
	*mofHandle = (unsigned long)fileName;
	return MetaSrvConvertFileOffset(*mofHandle, timeOffset, fromStart, packetOffset);
#else
	return 0;
#endif
}

int MofCut(
		unsigned long	mofHandle,
		XI64			packetOffset,
		XI64*			pTimeOffset
		)
{
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	return MetaSrvCutRecordingFile(mofHandle, packetOffset, pTimeOffset);
#else
	return 0;
#endif
}

int MofDivide(
		unsigned long	mofHandle,
		XI64			packetOffset,
		char*			fileName,
		XI64*			pTimeOffset
		)
{
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	return MetaSrvDivideFile(mofHandle, (META_FILE_DIR)fileName, packetOffset, pTimeOffset);
#else
	return 0;
#endif
}

int MofClose(
		unsigned long	mofHandle
		)
{
	ARGSUSED_INT((int)mofHandle) ; 
	return 0;
}

int MofGetSafeLastTimeAndPacket(
		char *fileName,
		XI64* pLastPacket,
		XI64* pLastTime
		)
{

#ifndef NO_MDI_POWER_RECOVERY_SUPPORT
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	return MetaGetSafeLastTimeAndPacket ((unsigned long)fileName, pLastTime, pLastPacket);
#else
	return 0;
#endif
#else
	ARGSUSED_PVOID((PFVOID)fileName) ; 
	ARGSUSED_PVOID((PFVOID)pLastPacket) ; 
	ARGSUSED_PVOID((PFVOID)pLastTime) ; 
	return 1;
#endif
}

int MofTruncate(
		char *fileName,
		XI64 packetOffset,
		XI64* pTimeOffset
		)
{
#ifndef NO_MDI_POWER_RECOVERY_SUPPORT
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	return MetaTruncateByPacket ((unsigned long)fileName, packetOffset, pTimeOffset);
#else
	return 0;
#endif
#else
	ARGSUSED_PVOID((PFVOID)fileName) ; 
	ARGSUSED_PVOID((PFVOID)&packetOffset) ; 
	ARGSUSED_PVOID((PFVOID)pTimeOffset) ; 
	return 1;
#endif
}

int MofConvertPacketToTime(
		char *fileName,
		XI64 packetOffset,
		XI64* pTimeOffset,
		XI64* pPacketOffsetWithinBoundaries
		)
{
#ifndef NO_MDI_POWER_RECOVERY_SUPPORT
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
	return MetaSrvConvertPacket ((unsigned long)fileName, packetOffset, pTimeOffset, pPacketOffsetWithinBoundaries);
#else
	return 1;
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
#else
	ARGSUSED_PVOID((PFVOID)fileName) ; 
	ARGSUSED_PVOID((PFVOID)&packetOffset) ; 
	ARGSUSED_PVOID((PFVOID)pTimeOffset) ; 
	ARGSUSED_PVOID((PFVOID)pPacketOffsetWithinBoundaries) ; 
	return 1;
#endif
}

