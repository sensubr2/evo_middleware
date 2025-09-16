/*===========================================================================*/
/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/
/*===========================================================================*/

#ifndef _INC_RASP_DB_UTL
#define _INC_RASP_DB_UTL

#include "meta_def.h"
#include "ndstypes.h"
#include "xtvfsapi.h"

/******************** TYPE DEFINITIONS ****************************************/
typedef char		DIR_PATH[100];

#define NULL_XTVFS_FILE_HANDLE	((xtvfsFile) (-1))

typedef struct _RASP_EVENT_FORMAT	
{
	unsigned long		picType;
	unsigned long		pesMask;
	unsigned long		tpHeaderMask;
	unsigned long		pid;	
	unsigned long		packetNumHigh;
	unsigned long		packetNumLow;
	/*	long				timer;*/
	unsigned long		ptsHigh;
	unsigned long		ptsLow;
} RASP_EVENT_FORMAT;

/******************* GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
META_STATUS openRaspDb(DIR_PATH			dbName,
					   xtvfsFile		*pFileHandle);

/*===========================================================================*/
META_STATUS closeRaspDb(DIR_PATH		dbName,
						xtvfsFile		*pFileHandle);

/*===========================================================================*/
META_STATUS readEntryFromRaspDb(DIR_PATH			dbName,
								xtvfsFile			fileHandle,
								RASP_EVENT_FORMAT	*pRaspEvent);

#endif /* _INC_RASP_DB_UTL */