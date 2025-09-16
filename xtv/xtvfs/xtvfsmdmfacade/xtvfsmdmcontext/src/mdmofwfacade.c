/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: MdmOfwFacade.c $    $Revision: 4 $
  VSS last change:    $Author: Szak $    $Date: 10/01/03 4:19p $    $Modtime: 10/01/03 3:14p $
  
\*****************************************************************************/
/*
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "xtvdisk.h"
#include "opentvx.h"
/*#include "compatibilityx.h"*/
#include "xtvporting.h"
*/
#include "meta_def.h"
#include "meta_srv.h"
/*
#include "fsmap.h"
#include "ofw_common.h"
#include "mdmofwfacade.h"
*/
const char *MdmOfwFacade_ver_version_str = "@(#)XTVFS.MdmOfwFacade";


int MofOffsetTranslate(
	char*			fileName,
	XI64			timeOffset,
	int				fromStart,
	XI64*			packetOffset,
	unsigned long*	mofHandle
	)
{
	int res;
	res  = MetaSrvOpenForCut((META_FILE_DIR)fileName, mofHandle);
	if(res)
		return res;
	return MetaSrvTimeToPacket(*mofHandle, timeOffset, fromStart, packetOffset);
}

int MofCut(
		unsigned long	mofHandle,
		XI64			packetOffset,
		XI64*			pTimeOffset
		)
{
	int res;
	res = MetaSrvCutStart(mofHandle, packetOffset, pTimeOffset);
	if(res)
		return res;
	return MetaSrvCloseAfterCut(mofHandle);
}

int MofDivide(
		unsigned long	mofHandle,
		XI64			packetOffset,
		char*			fileName,
		XI64*			pTimeOffset
		)
{
	int res;
	res = MetaSrvDivide(mofHandle, (META_FILE_DIR)fileName, packetOffset, pTimeOffset);
	if(res)
		return res;
	return MetaSrvCloseAfterCut(mofHandle);
}

int MofClose(
		unsigned long	mofHandle
		)
{
	return MetaSrvCloseAfterCut(mofHandle);
}
