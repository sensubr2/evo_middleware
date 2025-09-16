/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: MdmOfwFacade.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 9/22/03 5:35p $    $Modtime: 9/22/03 4:44p $

\*****************************************************************************/


int MofOffsetTranslate(
	char*			fileName,
	XI64			timeOffset,
	int				fromStart,
	XI64*			packetOffset,
	unsigned long*	mofHandle
	);

int MofCut(
		unsigned long	mofHandle,
		XI64			packetOffset,
		XI64*			pTimeOffset
		);

int MofDivide(
		unsigned long	mofHandle,
		XI64			packetOffset,
		char*			fileName,
		XI64*			pTimeOffset
		);

int MofClose(unsigned long	mofHandle);

int MofGetSafeLastTimeAndPacket(
		char *fileName,
		XI64* pLastPacket,
		XI64* pLastTime
		);

int MofTruncate(
		char *fileName,
		XI64 packetOffset,
		XI64* pTimeOffset
		);

int MofConvertPacketToTime(
		char *fileName,
		XI64 packetOffset,
		XI64* pTimeOffset,
        XI64* pPacketOffsetWithinBoundaries
		);



