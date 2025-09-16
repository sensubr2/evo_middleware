/******************************************************************************
 *
 * meta_ind.c -- Meta Manager Indexing source file
 *
 * This file contains the source code that implements the Meta Manager's Content
 * Indexing facility.
 *
 *** Many functions within this module contain "critical sections" of code,
 *** which are executed under the protection of the Context Semaphore.  This
 *** Semaphore is acquired by the call to function getMasterContext/getPlayContext, 
 *** and any subsequent return must be done via a call to releaseContext to release it.
 ***
 *** Moreover, none of the global functions in this module may be called from a
 *** function which itself has acquired the Context Semaphore!  Such a call
 *** would result in a system deadlock.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/27/04 17:22 $
 *					 $Revision: 75 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_ind.c"
static const char *helloString		= FILE_NAME;
#endif


#include <stddef.h>
#include <string.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_buf.h"
#include "meta_ind.h"
#include "meta_sup.h"

#define DESCRIPTORS_VER			7	/* current Indexing Structures Version */
#define OLD_HDR_DESC_VER		3	/* Version with header in Index File */
#define MIN_DESC_VER			3	/* oldest Version supported */

/*
  Define the number of Playback Content Index Entries that should be held in the
  Context Descriptor.  This number depends on the algorithm used by the Index
  lookup functions in this module.
 */
#define NUM_DESC_PLAYBACK_ENTRIES	2

/*
  Define the desired interval, in milliseconds, between Access Points.
 */
#define ACCESS_POINT_INTERVAL_MSEC	500

/*
  Define the offset and time margin differences beyond which we use 
  interpolation to move to a new packet offset or time
  These margins may NOT be the maximal distance between any two adjacent index
  entries.
*/

#define OFFSET_MARGIN				10000
#define TIME_MARGIN					5000

/*
	requestedTypes is a bit mask of types. The macro returns true if the given type
	(i.e. checkedType) corresponds to any of the requested types (i.e. requestedTypes).
*/
#define isEntryTypeSuitable(checkedType, requestedTypes) (checkedType & requestedTypes) 

/*
  Used when the index entry has no type field.
 */
#define INVALID_OFFSET				-1

/*	Define a number of index entries to be used for the heuristic code
that sets a bitmask with all the entry types of
the first NUM_OF_INDEX_ENTRIES entries in the index file	*/
#define NUM_OF_INDEX_ENTRIES	20

/******************** TYPE DEFINITIONS ****************************************/

/*
  The type of an Index Entry is defined as a bit mask, since an Entry may be of
  more than one type.
 */
enum
{
	META_INDEX_TYPE_UNDEFINED	= 0,	 /* undefined type, shouldn't be used */
	META_INDEX_TYPE_TIME		= META_ENTRY_TYPE_TIME,	 
										 /* time-based (periodic) generation  */
	META_INDEX_TYPE_DEFAULT		= META_INDEX_TYPE_TIME,	
										 /* the default option is time-based  */
	META_INDEX_TYPE_IFRAME		= META_ENTRY_TYPE_IFRAME,
										 /* start of I-frame (GOP)			  */
	META_INDEX_TYPE_APOINT      = META_ENTRY_TYPE_APOINT,
										 /* access point in the stream, 
										   identified by random access 
										   indicator in MPEG4				  */
	META_INDEX_TYPE_PTS			= META_ENTRY_TYPE_PTS,
	META_INDEX_TYPE_ANY         = 0xffff /* any type, type is a bit mask so
										    all the bits are 1		          */
};

/* 
  META_INDEX_TYPE should receive only the values defined in the above enum.
  META_INDEX_TYPE_ANY should be updated if the type of META_INDEX_TYPE is 
  changed.
 */
typedef XUSHORT META_INDEX_TYPE; 

typedef struct _META_INDEX_ENTRY
{
	META_TIME			time;		/* Time of the index					*/
	META_PACKET_NUM		offset;		/* Offset within content				*/
	META_INDEX_TYPE		type;		/* the type of the index entry			*/
	XULONG				frameLength;/* the length of the frame in packets	*/
	META_PTS		    pts;			/* the pts of the i frame */
}META_INDEX_ENTRY;

/*
  Define the META_INDEX_ENTRY fields that may be present in an Index File that
  we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_ENTRY_TIME = STRUCT_FIELD_INT_BASE,
	FIELD_ENTRY_PACKET,
	FIELD_ENTRY_TYPE = STRUCT_FIELD_OPT_BASE,
	FIELD_ENTRY_LENGTH,
    FIELD_ENTRY_PTS
};

typedef XUCHAR				ENTRY_MSB_HEAD[32];

typedef struct _CONTENT_INDEX_DESC
{
	META_INDEX_ENTRY		indexEntry;			/* Content Index Entry */
	META_INDEX_NUM			entryNumber;		/* number in array (from 1) */
} CONTENT_INDEX_DESC;

typedef struct _INDEX_MASTER_CONTEXT
{
	META_CONTEXT			masterConHandle;
	unsigned int			descVersion;		/* Indexing Structures Version */
	XUCHAR					expEntryType;		/* expanded Entry protection */
	unsigned int			entryMsbLen;		/* bytes in MSB Entry */
	META_FILE_OFF			firstEntryOff;		/* offset of 1st Entry in file */
	META_FILE_OFF			descMsbOff;			/* offset of Descriptor MSB */
	ENTRY_MSB_HEAD			entryMsbHead;		/* Header for MSB Entries */
	META_INDEX_NUM			numEntries;			/* number of Entries Recorded */
	META_INDEX_ENTRY		recordInitial;		/* start of Record/Append */
	META_INDEX_ENTRY		lastRecordEnt;		/* last Entry Recorded */
	META_INDEX_ENTRY		lastRaspEvent;		/* last RASP Event Received */
	META_TIME				targetAccessPoint;	/* Time of next Access Point */
	META_TIME				indexTimeBase;		/* Index Time reported as 0 */
	META_PACKET_NUM			cutPointPacketNum;	/* last Cut Point */
	CONTENT_INDEX_DESC		firstAvailEnt;		/* first available Entry */
	CONTENT_INDEX_DESC		firstPostCutEnt;	/* first Entry after last Cut */
	int						typeOffset;			/* the offset of the entry type in the index entry */
	META_ENTRY_TYPE			typeAllEnts;		/* type of all entries (bit mask) */
	XBOOL					bFirstEntryWasRecorded;	/*	whether first entry was recorded, 
														relative to startRecord or append	*/
} INDEX_MASTER_CONTEXT;

typedef struct _INDEX_PLAY_CONTEXT
{
	META_CONTEXT			playConHandle;
	CONTENT_INDEX_DESC		lastPlayDsc[NUM_DESC_PLAYBACK_ENTRIES];
											/* adjacent Entries, for Playback */
} INDEX_PLAY_CONTEXT;

/*
  Define the INDEX_MASTER_CONTEXT fields that may be present in an Index File that
  we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_CONTEXT_VERSION = STRUCT_FIELD_INT_BASE,
	FIELD_CONTEXT_ENTRY_LEN,
	FIELD_CONTEXT_ENTRY_OFF,
	FIELD_CONTEXT_TIMES_CUT,
	FIELD_CONTEXT_CUT_PACKET,
	FIELD_CONTEXT_BASE_OFFSET,
	FIELD_CONTEXT_POST_CUT,
	FIELD_CONTEXT_ENTRY_HEAD = STRUCT_FIELD_VAR_BASE,
	/*
	  indexTimeBase is needed for correct Playback of a Chopped and Saved (SFRB)
	  recording.  But we make it optional, so that an older version of the
	  software will be able to play it, even not optimally.
	 */
	FIELD_CONTEXT_TIME_BASE = STRUCT_FIELD_OPT_BASE,
	FIELD_CONTEXT_STORED_TYPES,		/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from R15)*/
	/*
	  expEntryType is used to prevent Playback by Old versions that don't
	  support the META_INDEX_ENTRY used to record here, as described below in
	  MetaIndexOpenRecord.
	 */
	FIELD_CONTEXT_EXP_ENTRY = STRUCT_FIELD_OPT0_BASE,
	FIELD_CONTEXT_TRANSPORT_TYPE,		/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from HR20) */
	FIELD_CONTEXT_VIDEO_ENCODING_TYPE	/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from HR20) */
};
typedef XUCHAR				CONTEXT_MSB_HEAD[30];

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static META_STATUS readContextDesc	(META_CONTEXT			playConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 INDEX_MASTER_CONTEXT  *pMasterContext);

static META_STATUS setContextEntries	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_FILE_OFF			baseOffset,
										 META_FILE_OFF			endOffset);

static META_STATUS truncateLastEntryIfNeeded	(
										META_CONTEXT		   playConHandle,
										INDEX_MASTER_CONTEXT  *pMasterContext,
										XBOOL				   bShouldAllocRecBuf);

static META_STATUS recordEntry	(INDEX_MASTER_CONTEXT	   *pMasterContext,
								 const META_INDEX_ENTRY	   *pIndexEntry);

static META_STATUS getFirstAvailEntry(META_CONTEXT		    playConHandle,
									  META_INDEX_ENTRY	   *pIndexEntry);

static META_STATUS getEntriesByOffset	(META_CONTEXT		    playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_PACKET_NUM		offset,
										 CONTENT_INDEX_DESC		descsBuffer[2],
										 CONTENT_INDEX_DESC	  **ppBeforeEntry,
										 CONTENT_INDEX_DESC	  **ppAfterEntry);

static META_STATUS getEntriesByTime	(META_CONTEXT			playConHandle,
									 INDEX_MASTER_CONTEXT  *pMasterContext,
									 META_TIME				time,
									 CONTENT_INDEX_DESC		descsBuffer[2],
									 CONTENT_INDEX_DESC	  **ppBeforeEntry,
									 CONTENT_INDEX_DESC	  **ppAfterEntry);

static META_STATUS getNextEntryByType	(INDEX_PLAY_CONTEXT    *pPlayContext,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 CONTENT_INDEX_DESC	    *pIndexDesc,
										 META_INDEX_TYPE        type);

static META_STATUS getPreviousEntryByType	(META_CONTEXT		    playConHandle,
											 INDEX_MASTER_CONTEXT  *pMasterContext,
											 CONTENT_INDEX_DESC	    *pIndexDesc,
											 META_INDEX_TYPE        type);

static META_STATUS getIndexEntry	(META_CONTEXT			playConHandle,
									 INDEX_MASTER_CONTEXT  *pMasterContext,
									 CONTENT_INDEX_DESC	  **ppOldPlayDsc,
									 CONTENT_INDEX_DESC	  **ppNewPlayDsc,
									 META_INDEX_NUM			newPlayDscNum);

static META_STATUS checkIfAllTimeBaseAndSetTypeAllEnts (
									META_CONTEXT			playConHandle,
									INDEX_MASTER_CONTEXT	*pMasterContext);

static META_STATUS getRecordedEntryTypes (
									META_CONTEXT			playConHandle,
									INDEX_MASTER_CONTEXT	*pMasterContext,
									XULONG					*pEntryTypesMask);

static META_STATUS readPlaybackEntry	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_INDEX_NUM			indexNum,
										 META_INDEX_TYPE        type,
										 META_INDEX_ENTRY	   *pIndexEntry);

static META_STATUS getInterpolation		(XI64		xBeg,
										 XI64		xEnd,
										 XI64		xDes,
										 XI64		yBeg,
										 XI64		yEnd, 
										 XI64	   *yDes);

static XBOOL isFar(XI64 *pNum1,
				   XI64 *pNum2,
				   XI64 *pMinDist);

static META_STATUS getMasterContext	(META_CONTEXT			masterConHandle,
									 INDEX_MASTER_CONTEXT **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT			playConHandle,
									 META_CONTEXT			masterConHandle,
									 INDEX_PLAY_CONTEXT	  **ppPlayContext);

static META_STATUS releaseContext	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar);

void printEntry(META_ENTRY			*pEntryToPrint,
				META_MESSAGE_LEVEL	msgLevel);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
static META_MESSAGE_LEVEL		fullModuleDebug = META_MESSAGE_NONE;
#endif

static INDEX_MASTER_CONTEXT		IndexMasterContext[META_MAX_CONTEXTS];
static INDEX_PLAY_CONTEXT		IndexPlayContext[META_MAX_CONTEXTS];

/*
  Define the INDEX_MASTER_CONTEXT fields that we store in an Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		contextFieldDescs[] =
{
	{FIELD_CONTEXT_VERSION,		sizeof(IndexMasterContext[0].descVersion),		 offsetof(INDEX_MASTER_CONTEXT, descVersion)},
	{FIELD_CONTEXT_ENTRY_LEN,	sizeof(IndexMasterContext[0].entryMsbLen),		 offsetof(INDEX_MASTER_CONTEXT, entryMsbLen)},
	{FIELD_CONTEXT_ENTRY_OFF,	sizeof(IndexMasterContext[0].firstEntryOff),	 offsetof(INDEX_MASTER_CONTEXT, firstEntryOff)},
	{FIELD_CONTEXT_CUT_PACKET,	sizeof(IndexMasterContext[0].cutPointPacketNum), offsetof(INDEX_MASTER_CONTEXT, cutPointPacketNum)},
	{FIELD_CONTEXT_POST_CUT,	sizeof(IndexMasterContext[0].firstPostCutEnt.entryNumber),	offsetof(INDEX_MASTER_CONTEXT, firstPostCutEnt) + offsetof(CONTENT_INDEX_DESC, entryNumber)},
	{FIELD_CONTEXT_ENTRY_HEAD,	sizeof(IndexMasterContext[0].entryMsbHead),		 offsetof(INDEX_MASTER_CONTEXT, entryMsbHead)},
	{FIELD_CONTEXT_TIME_BASE,	sizeof(IndexMasterContext[0].indexTimeBase),	 offsetof(INDEX_MASTER_CONTEXT, indexTimeBase)},
	{FIELD_CONTEXT_EXP_ENTRY,	sizeof(IndexMasterContext[0].expEntryType),		 offsetof(INDEX_MASTER_CONTEXT, expEntryType)},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecContextMsbLen;
static CONTEXT_MSB_HEAD				RecContextMsbHead;

/*
  Define the META_INDEX_ENTRY fields that we store in an Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		entryFieldDescs[] =
{
	{FIELD_ENTRY_TIME,		sizeof(IndexMasterContext[0].lastRecordEnt.time),			offsetof(META_INDEX_ENTRY, time)},
	{FIELD_ENTRY_PACKET,	sizeof(IndexMasterContext[0].lastRecordEnt.offset),		offsetof(META_INDEX_ENTRY, offset)},
	{FIELD_ENTRY_TYPE,      sizeof(IndexMasterContext[0].lastRecordEnt.type),			offsetof(META_INDEX_ENTRY, type)},
	{FIELD_ENTRY_LENGTH,    sizeof(IndexMasterContext[0].lastRecordEnt.frameLength),  offsetof(META_INDEX_ENTRY, frameLength)},
	{FIELD_ENTRY_PTS,		sizeof(IndexMasterContext[0].lastRecordEnt.pts),  			offsetof(META_INDEX_ENTRY, pts)},
	{META_NULL_HANDLE,0,0}
};

static const STRUCT_FIELD_DESC		entryTypeFieldDescs[] =
{
	{FIELD_ENTRY_TYPE,      sizeof(IndexMasterContext[0].lastRecordEnt.type),			offsetof(META_INDEX_ENTRY, type)},
	{META_NULL_HANDLE,0,0}
};

static unsigned int					RecEntryMsbLen;
static ENTRY_MSB_HEAD				RecEntryMsbHead;

static unsigned int					RecEntryTypeMsbLen;
static ENTRY_MSB_HEAD				RecEntryTypeMsbHead;

static META_TIME				AccessPointInterval;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIndexInit	(unsigned int		   *pDescLength)
{
	META_STATUS				status;
	int						i;
	unsigned int			headLen;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (i = 0; i < META_MAX_CONTEXTS; i++)
	{
		IndexMasterContext[i].masterConHandle = META_NULL_HANDLE;
		IndexPlayContext[i].playConHandle	  = META_NULL_HANDLE;
	}

	XI64SetLong(&AccessPointInterval, 0, ACCESS_POINT_INTERVAL_MSEC);

	/*
	  Get the Descriptor and Entry MSB lengths and headers.
	 */
	if ((status = MetaUtlStructToMsbHead(contextFieldDescs,
										 &RecContextMsbHead[1],
										 (sizeof(RecContextMsbHead) - 1),
										 &headLen,
										 &RecContextMsbLen)) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexInit: Descriptor Head MSB error!");
		return(status);
	}
	RecContextMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(entryFieldDescs,
										 &RecEntryMsbHead[1],
										 (sizeof(RecEntryMsbHead) - 1),
										 &headLen,
										 &RecEntryMsbLen)) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexInit: Entry Head MSB error!");
		return(status);
	}
	RecEntryMsbHead[0] = (XUCHAR) headLen;

	if ((status = MetaUtlStructToMsbHead(entryTypeFieldDescs,
										 &RecEntryTypeMsbHead[1],
										 (sizeof(RecEntryTypeMsbHead) - 1),
										 &headLen,
										 &RecEntryTypeMsbLen)) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexInit: Entry Type Head MSB error!");
		return(status);
	}
	RecEntryTypeMsbHead[0] = (XUCHAR) headLen;

	/*
	  Return the length of the data that we'll write to the Descriptors File.
	 */
	*pDescLength = (unsigned int) RecContextMsbHead[0] + RecContextMsbLen + 1;
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaIndexOpenRecord	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_INDEX_NUM			bufferEntries)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	XUCHAR					msbBuffer[200];
	META_BUFFER_OFF			bufferWidth;
	unsigned int			headLen;
	META_FILE_OFF			baseOffset;
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*
	  Get the Master Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Initialize the Master Context Descriptor.  Set expEntryType to prevent 
	  playback by Old code versions with entryMsbHead too small for the META_INDEX_ENTRY
	  used here.
		--	We store a non-zero value in expEntryType, so that an Old version
			with a small entryMsbHead *won't* recognize expEntryType and *won't*
			try to play this recording.
		--	An Intermediate version with a larger entryMsbHead, but which
			records with a smaller META_INDEX_ENTRY and expEntryType=0, *will*
			recognize expEntryType and *will* play this recording.  The Old
			version *will* play recordings made with this Intermediate version,
			although it *won't* recognize expEntryType, because of the 0 value.
	  Thus, one version of rollback (Current -> Intermediate or
	  Intermediate -> Old) is supported.
	 */
	memset(pMasterContext, 0, sizeof(*pMasterContext));
	pMasterContext->masterConHandle = masterConHandle;
	pMasterContext->descVersion		= DESCRIPTORS_VER;
	pMasterContext->expEntryType	= 1;
	pMasterContext->typeAllEnts		= META_ENTRY_TYPE_UNDEFINED;
	pMasterContext->bFirstEntryWasRecorded = XFALSE;

	/*
	  Initializing the minimal play context
	 */
	memset(pPlayContext, 0, sizeof(*pPlayContext));
	pPlayContext->playConHandle		= masterConInfo.playConHandle;

	/*
	  Put the Entry MSB length and header in the Context Descriptor.
	 */
	pMasterContext->entryMsbLen	= RecEntryMsbLen;
	memcpy(&pMasterContext->entryMsbHead, &RecEntryMsbHead, sizeof(pMasterContext->entryMsbHead));

	/*
	  Getting the offset of the type in the index entry
	 */
	if ((status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
										 pMasterContext->entryMsbHead[0],
										 FIELD_ENTRY_TYPE,
										 (unsigned int *)&pMasterContext->typeOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Write the Context Descriptor MSB Header to the Descriptors File Buffer.
	 */
	headLen	= (unsigned int) RecContextMsbHead[0] + 1;
	if ((status = MetaWriteRecordBuffer(masterConHandle, 
										META_DESC_FILE, 
										&RecContextMsbHead, 
										headLen, 
										descFileOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Convert the Context Descriptor to MSB format, and write it to the Buffer.
	 */
	XI64SetLong(&pMasterContext->descMsbOff, 0, headLen);
	XI64Add(&pMasterContext->descMsbOff, &pMasterContext->descMsbOff, &descFileOffset);
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexOpenRecord: Descriptor MSB error!");
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaWriteRecordBuffer(masterConHandle, 
										META_DESC_FILE, 
										msbBuffer, 
										RecContextMsbLen, 
										pMasterContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Open a Record Buffer large enough for max Entries.  Also open a Play
	  Buffer, of minimal size, to allow entries to be read efficiently.
	 */
	bufferWidth = bufferEntries * pMasterContext->entryMsbLen;
	META_PRINT_3  (moduleDebug, "MetaIndexOpenRecord(con=%#x, entries=%u): buffer width %u.",
				  masterConHandle,
				  bufferEntries,
				  bufferWidth);
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, XFALSE, baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	/*
		bufferWidth set to 1536 (3*512), as a megic numer.
		1536 was the buffer size for minimal playback before supporting 4K disk.
	*/
	if ((status = MetaOpenPlayBuffer(masterConInfo.playConHandle, META_INDEX_FILE, 1536, XTRUE, NULL, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);
	
	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries,
								 META_PACKET_NUM		initialPacketNum)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	META_FILE_OFF			baseOffset;
	META_FILE_OFF			endOffset;
	META_FILE_OFF			appendOffset;
	META_BUFFER_OFF			bufferWidth;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	XI64					numEntries64;
	XI64					entryMsbLen64;
	MASTER_CONTEXT_INFO	    masterConInfo;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	CONTENT_INDEX_DESC	   *pPlayDsc;
	XBOOL					bGreaterThanTrunPt;
	int						i;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  If we're not already Playing this Context, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContextDesc(masterConInfo.playConHandle,
									  descFileOffset, 
									  descFileEnd, 
									  pMasterContext)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}

		/*
		  Getting the offset of the type in the index entry
		 */
		if ((status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
											 pMasterContext->entryMsbHead[0],
											 FIELD_ENTRY_TYPE,
											 (unsigned int *)&pMasterContext->typeOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}

		pMasterContext->typeAllEnts	= META_ENTRY_TYPE_UNDEFINED;
	}

	/*
	  Initializing the minimal play context
	 */
	memset(pPlayContext, 0, sizeof(*pPlayContext));
	pPlayContext->playConHandle		= masterConInfo.playConHandle;

	/*
	  If we'll be adding Entries, open a Record Buffer large enough for max
	  Entries.
	 */
	if (bufferEntries > 0)
	{
		bufferWidth = bufferEntries * pMasterContext->entryMsbLen;
		META_PRINT_3  (moduleDebug, "MetaIndexOpenAppend(con=%#x, entries=%u): buffer width %u.",
					  masterConHandle,
					  bufferEntries,
					  bufferWidth);
		if ((status = MetaOpenRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, XFALSE, NULL, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
	}

	/*
		Open a Play Buffer, of minimal size, to allow entries to be read efficiently.
		bufferWidth set to 1536 (3*512), as a megic number.
		1536 was the buffer size of minimal playback before supporting 4K disk.  
	 */
	if ((status = MetaOpenPlayBuffer(masterConInfo.playConHandle, 
									 META_INDEX_FILE, 
									 1536,
									 XTRUE,
									 &baseOffset, 
									 &endOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	
	/*
	  If we're not already Playing this Context, set the Entries information.
	  playbackCounter is 1 because of the minimal play buffer.
	 */
	if (   masterConInfo.contextModes & META_RECORD_MODE
		&& masterConInfo.playbackCounter == 1)
	{
		if ((status = setContextEntries(masterConInfo.playConHandle, 
										pMasterContext, 
										baseOffset, 
										endOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}

		if ((status = truncateLastEntryIfNeeded(masterConInfo.playConHandle,
												pMasterContext,
												XFALSE)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
	}

	/*
	  If we won't be adding Entries, we're all done.
	 */
	if (bufferEntries == 0)
	{
		return(releaseContext(masterConHandle, META_SUCCESS));
	}

	/*
	  We shouldn't try to append to a recording with a different Decriptors
	  Version.
	 */
	if (pMasterContext->descVersion != DESCRIPTORS_VER)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexOpenAppend: context %#x has Descriptors Version %u!",
					  masterConHandle,
					  pMasterContext->descVersion);
		return(releaseContext(masterConHandle, META_FAIL_INVALID_DESCRIPTOR));
	}

	/*
	  Now find the last Entry before the truncate point, and compute the Index
	  File length accordingly.
	 */
	while ((pMasterContext->numEntries > 0) &&
		   (XI64GE(&pMasterContext->lastRecordEnt.offset, &initialPacketNum)))
	{
		if (--pMasterContext->numEntries > 0)
		{
			if ((status = readPlaybackEntry(masterConInfo.playConHandle, 
											pMasterContext, 
											pMasterContext->numEntries, 
											META_INDEX_TYPE_ANY,
											&pMasterContext->lastRecordEnt)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status));
			}
		}
	}

	/*
	  Truncate the Index File at the correct point.
	 */
	XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
	XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
	XI64Mul(&appendOffset, &numEntries64, &entryMsbLen64);
	XI64Add(&appendOffset, &pMasterContext->firstEntryOff, &appendOffset);
	META_PRINT_3  (moduleDebug, "MetaIndexOpenAppend: retain %u entries; last's time=%s, pkt=%s.",
				  pMasterContext->numEntries,
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
	if ((status = MetaTruncateRecordBuffer(masterConHandle, META_INDEX_FILE, appendOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	pMasterContext->recordInitial.offset		= initialPacketNum;
	pMasterContext->recordInitial.type			= META_INDEX_TYPE_UNDEFINED;
	pMasterContext->recordInitial.frameLength	= 0;

	/*
	  If we retained no entries, the initial time is the Index Time Base.
	 */
	if (pMasterContext->numEntries == 0)
	{
		pMasterContext->recordInitial.time = pMasterContext->indexTimeBase;
	}
	/*
	  If the time or offset of the last entry is 0, the initial time is 1 more
	  (adjusted for the Index Time Base).
	 */
	else if ((XI64Equal0(&pMasterContext->lastRecordEnt.offset)) ||
			 (XI64Equal0(&pMasterContext->lastRecordEnt.time)))
	{
		XI64SetLong(&pMasterContext->recordInitial.time, 0, 1);
		XI64Add(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &pMasterContext->lastRecordEnt.time);
		XI64Add(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &pMasterContext->indexTimeBase);
	}
	/*
	  If we have a usable retained entry, extrapolate from the last one to get
	  the initial time.
		   Given: pi = initial offset, pl = last entry's offset,
		          ti = initial time,   tl = last entry's (adjusted) time,
                      ti    tl                               tl * pi
		   Therefore: -- =  --    So our desired result ti = -------
					  pi    pl                                 pl
	  This algorithm will have to be modified for Review Buffer support, when
	  (tl * pi) might overflow 64 bits.
	 */
	else
	{
		XI64Add(&pMasterContext->recordInitial.time, &pMasterContext->lastRecordEnt.time, &pMasterContext->indexTimeBase);
	   	XI64Mul(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &pMasterContext->recordInitial.offset);
		XI64Div(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &pMasterContext->lastRecordEnt.offset);
	}

	if (pMasterContext->numEntries >= NUM_DESC_PLAYBACK_ENTRIES)
	{
		/* 
			Go thru all play contexts and initialize the lastPlayDsc if it has
			values after the truncate point 
		 */
		contextOff = 0;
		status = MetaUtlGetNextPlayContext(masterConHandle, 
										   &contextOff, 
										   &playConHandle);
		while(status == META_SUCCESS)
		{
			/*
			  Get the Play Context, returning failure on error.
			 */
			if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) == META_SUCCESS)
			{
				if (pPlayContext->playConHandle != META_NULL_HANDLE)
				{
					bGreaterThanTrunPt = XFALSE;
					for (i = 0; (i < NUM_DESC_PLAYBACK_ENTRIES) && (bGreaterThanTrunPt == XFALSE); i++)
					{
						pPlayDsc = &(pPlayContext->lastPlayDsc[i]);
						if (XI64GR(&(pPlayDsc->indexEntry.offset), &initialPacketNum))
						{
							META_PRINT_1 (META_MESSAGE_DEBUG, 
										  "MetaIndexOpenAppend (con=%#x) "
										  "updating pPlayContext->lastPlayDsc",
										  playConHandle);
							bGreaterThanTrunPt = XTRUE;
						}
					}
					if (bGreaterThanTrunPt == XTRUE)
					{
						for (i = 0; (i < NUM_DESC_PLAYBACK_ENTRIES) && (status == META_SUCCESS); i++)
						{
							pPlayDsc = &(pPlayContext->lastPlayDsc[i]);
							pPlayDsc->entryNumber = pMasterContext->numEntries - NUM_DESC_PLAYBACK_ENTRIES + 1 + i ;
							status = readPlaybackEntry(playConHandle, 
														pMasterContext, 
														pPlayDsc->entryNumber, 
														META_INDEX_TYPE_ANY,
														&pPlayDsc->indexEntry);				
						}
					}
				}
			}
			if (status == META_SUCCESS)
			{
				contextOff++;
				status = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle, 
													   &contextOff, 
													   &playConHandle);
			}
		} /* while */
		if (status == META_FAIL_NO_AVAIL_CONTEXT)
		{
			status = META_SUCCESS;
		}
	}  /* pMasterContext->numEntries >= NUM_DESC_PLAYBACK_ENTRIES */
	else
	{
       META_PRINT_1  (
		   moduleDebug, 
		   "MetaIndexOpenAppend: Less than NUM_DESC_PLAYBACK_ENTRIES index"
		   " entries for master handle %#x",
		   masterConHandle);
		for (i = 0; i < NUM_DESC_PLAYBACK_ENTRIES; ++i)
		{
			memset(&(pPlayContext->lastPlayDsc[i]), 0, sizeof(pPlayContext->lastPlayDsc[i]));
		}
	}

	META_PRINT_2  (moduleDebug, "MetaIndexOpenAppend: initial time %s, packet %s.",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);
	pMasterContext->bFirstEntryWasRecorded = XFALSE;
	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexOpenPlay	(META_CONTEXT			playConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries)
{
	META_STATUS				status;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pPlayDsc;
	META_FILE_OFF			baseOffset;
	META_FILE_OFF			endOffset;
	META_BUFFER_OFF			bufferWidth;
	int						i;
	PLAY_CONTEXT_INFO	    playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Make buffer large enough for max Entries, and open it.  Assume that an
	  Entry in MSB format will be no larger than one that this version writes.
	 */
	bufferWidth = bufferEntries * RecEntryMsbLen;
	META_PRINT_3  (moduleDebug, "MetaIndexOpenPlay(con=%#x, entries=%u) using buffer width %u.",
				  playConHandle,
				  bufferEntries,
				  bufferWidth);

	if (bufferWidth == 0)
	{
		/*
			It is minmal playback.
			bufferWidth set to 1536 (3*512), as a megic numer.
			1536 was the buffer size for minimal playback before supporting 4K disk.
		*/
		status = MetaOpenPlayBuffer(	playConHandle, 
										META_INDEX_FILE, 
										1536, 
										XTRUE,
										&baseOffset, 
										&endOffset);
	}
	else
	{
		status = MetaOpenPlayBuffer(	playConHandle, 
										META_INDEX_FILE, 
										bufferWidth, 
										XFALSE,
										&baseOffset, 
										&endOffset);
	}
	if (status != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we're not already Recording this Context, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContextDesc(playConHandle,
									  descFileOffset, 
									  descFileEnd, 
									  pMasterContext)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
		/*
		  Set the Entries information.
		 */
		if ((status = setContextEntries(playConHandle, pMasterContext, baseOffset, endOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}

		if ((status = truncateLastEntryIfNeeded(playConHandle,
												pMasterContext,
												XTRUE)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}

		/*
		  Getting the offset of the type in the index entry.
		  If this is an old recording that has no index entry type then
		  the offset is invalidated. This is done for backward compatibility.
		 */
		if ((status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
											 pMasterContext->entryMsbHead[0],
											 FIELD_ENTRY_TYPE,
											 (unsigned int *)&pMasterContext->typeOffset)) != META_SUCCESS)
		{
			META_PRINT_0  (META_MESSAGE_DEBUG, "MetaIndexOpenPlay: playback has no type field in the index entry!");
			pMasterContext->typeOffset = INVALID_OFFSET;
		}

		pMasterContext->typeAllEnts	= META_ENTRY_TYPE_UNDEFINED;
	}

	/*
	  Initializing the play context
	 */
	memset(pPlayContext, 0, sizeof(*pPlayContext));
	pPlayContext->playConHandle		= playConHandle;

	/*
	  Initialize the Playback Entries in the Context Descriptor, if the
	  Index has that many.
	 */
	if (pMasterContext->numEntries >= NUM_DESC_PLAYBACK_ENTRIES)
	{
		pPlayContext->lastPlayDsc[0] = pMasterContext->firstAvailEnt;
		for (i = 1; i < NUM_DESC_PLAYBACK_ENTRIES; i++)
		{
			pPlayDsc = &pPlayContext->lastPlayDsc[i];
			pPlayDsc->entryNumber = pMasterContext->firstAvailEnt.entryNumber + i;
			if ((status = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											pPlayDsc->entryNumber, 
											META_INDEX_TYPE_ANY,
											&pPlayDsc->indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexDivideRecord	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_PACKET_NUM		sourcePacket)
{
	META_STATUS					metaStatus;
	INDEX_MASTER_CONTEXT	   *pSrcMstrContext;
	INDEX_MASTER_CONTEXT	   *pDstMstrContext;
	INDEX_PLAY_CONTEXT		   *pSrcPlayContext;
	INDEX_PLAY_CONTEXT		   *pDstPlayContext;
	XUCHAR						msbBuffer[200];
	CONTENT_INDEX_DESC			scanDscs[2];
	CONTENT_INDEX_DESC		   *pLowScanDsc;
	CONTENT_INDEX_DESC		   *pHighScanDsc;
	META_INDEX_ENTRY			indexEntry;
	META_PACKET_NUM				packetNum;
	META_TIME					indexTimeBase;
	META_FILE_OFF				sourceOffset;
	META_FILE_OFF				sourceBase;
	XI64						entryMsbLen64;
	XI64						numEntries64;
	XLONG						xi64High;
	unsigned int				headLen;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO			srcMstrConInfo;
	MASTER_CONTEXT_INFO			dstMstrConInfo;

	/*
	  First compute the Destination's Index Time Base.
	 */
	XI64SetLong(&packetNum, 0, 0);
	if ((metaStatus = MetaIndexGetTimeByMaster(srcMstrConHandle, packetNum, &indexTimeBase)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	
	/*
	  Get the Source Context, returning failure on error.
	 */
	if ((metaStatus = getMasterContext(srcMstrConHandle, &pSrcMstrContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the source Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(srcMstrConHandle, XFALSE, &srcMstrConInfo)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus));
	}

	/*
	  Get the source Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(srcMstrConInfo.playConHandle, META_NULL_HANDLE, &pSrcPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus));
	}

	/*
	  We shouldn't try to divide a recording with a different Decriptors
	  Version.
	 */
	if (pSrcMstrContext->descVersion != DESCRIPTORS_VER)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: context %#x has Descriptors Version %u!",
					  srcMstrConHandle,
					  pSrcMstrContext->descVersion);
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_DESCRIPTOR));
	}

	/*
	  Check that the Divide Point isn't before latest Cut Point or after the
	  current end of the recording.
	 */
	if (!XI64GE(&sourcePacket, &pSrcMstrContext->cutPointPacketNum))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Source start %s before Cut Point %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM));
	}
	if (XI64GE(&sourcePacket, &pSrcMstrContext->lastRecordEnt.offset))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Source start %s not before recording end %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->lastRecordEnt.offset, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM));
	}

	/*
	  Check that we have at least 2 Entries in srcMstrConHandle.
	 */
	if (pSrcMstrContext->numEntries < 2)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Only %u entries in source Index File!",
					  pSrcMstrContext->numEntries);
		return(releaseContext(srcMstrConHandle, META_FAILURE));
	}

	/*
	  Now find the Entries bracketing the Divide Point.
	 */
	memcpy(&scanDscs, &pSrcPlayContext->lastPlayDsc, sizeof(scanDscs));
	if ((metaStatus = getEntriesByOffset(pSrcPlayContext->playConHandle, 
										 pSrcMstrContext, 
										 sourcePacket, 
										 scanDscs, 
										 &pLowScanDsc, 
										 &pHighScanDsc)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus));
	}

	/*
	  Get the Destination Context, returning failure on error.  Initialize it
	  from the Source Context, modifying fields as required.
	 */
	if ((metaStatus = getMasterContext(dstMstrConHandle, &pDstMstrContext)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus));
	}

	/*
	  Get the destination Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(dstMstrConHandle, XFALSE, &dstMstrConInfo)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	/*
	  Get the destination Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(dstMstrConInfo.playConHandle, META_NULL_HANDLE, &pDstPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	memcpy(pDstMstrContext, pSrcMstrContext, sizeof(*pDstMstrContext));
	pDstMstrContext->masterConHandle = dstMstrConHandle;
	/*
	  Initializing the minimal play context of the destination
	 */
	memset(pDstPlayContext, 0, sizeof(*pDstPlayContext));
	pDstPlayContext->playConHandle	= dstMstrConInfo.playConHandle;
	
	pDstMstrContext->numEntries	= pLowScanDsc->entryNumber - 1;
	if (   (pDstMstrContext->firstPostCutEnt.entryNumber > pDstMstrContext->numEntries)
		|| (pDstMstrContext->firstPostCutEnt.entryNumber == META_NULL_HANDLE))
	{
		pDstMstrContext->firstPostCutEnt.entryNumber = pDstMstrContext->numEntries + 1;
	}

	XI64Add(&pDstMstrContext->indexTimeBase, &pDstMstrContext->indexTimeBase, &indexTimeBase);

	/*
	  Write the Destination Context Descriptor MSB Header to the Descriptors File
	  Buffer, followed by the Descriptor itself in MSB format.
	 */
	headLen	= (unsigned int) RecContextMsbHead[0] + 1;
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle, 
											META_DESC_FILE, 
											&RecContextMsbHead, 
											headLen, 
											descFileOffset)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if ((metaStatus = MetaUtlStructToMsb(pDstMstrContext,
										 contextFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle, 
											META_DESC_FILE, 
											msbBuffer, 
											RecContextMsbLen, 
											pDstMstrContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	/*
	  Now divide the Index File, with all Entries before pLowScanDsc going to
	  dstMstrConHandle.
	 */
	XI64SetLong(&sourceOffset, 0, pDstMstrContext->numEntries);
	XI64SetLong(&entryMsbLen64, 0, pDstMstrContext->entryMsbLen);
	XI64Mul(&sourceOffset, &sourceOffset, &entryMsbLen64);
	if ((metaStatus = MetaDivideRecordBuffer(srcMstrConHandle, 
											 dstMstrConHandle, 
											 META_INDEX_FILE, 
											 sourceOffset, 
											 &sourceBase)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	/*
		Open a Play Buffer, of minimal size, to allow entries to be read efficiently.
		bufferWidth set to 1536 (3*512), as a megic number.
		1536 was the buffer size of minimal playback before supporting 4K disk.  
	 */
	metaStatus = MetaOpenPlayBuffer(dstMstrConInfo.playConHandle, META_INDEX_FILE, 1536, XTRUE, NULL, NULL);
	if (metaStatus != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	/*
	  Cut the Source Context at the Divide Point, setting firstAvailEnt to the
	  first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, ((XULONG)pDstMstrContext->entryMsbLen - 1U));
	XI64Add(&numEntries64, &numEntries64, &sourceBase);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pSrcMstrContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Invalid Source base offset %s!",
					  MetaUtlXi64ToHex(sourceBase, hex64Buffer));
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_FAILURE)));
	}
	pSrcMstrContext->cutPointPacketNum = sourcePacket;
	pSrcMstrContext->firstAvailEnt.entryNumber += META_BASE_HANDLE;
	if ((metaStatus = readPlaybackEntry(pSrcPlayContext->playConHandle, 
										pSrcMstrContext, 
										pSrcMstrContext->firstAvailEnt.entryNumber, 
										META_INDEX_TYPE_ANY,
										&pSrcMstrContext->firstAvailEnt.indexEntry)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if (pSrcMstrContext->firstPostCutEnt.entryNumber <= pLowScanDsc->entryNumber)
	{
		pSrcMstrContext->firstPostCutEnt.entryNumber = pSrcMstrContext->numEntries + 1;
	}

	/*
	  Write the updated Source Context Descriptor, in MSB format, to the
	  Descriptors File.
	 */
	if ((metaStatus = MetaUtlStructToMsb(pSrcMstrContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexDivideRecord: Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if ((metaStatus = MetaWriteRecordBuffer(srcMstrConHandle, 
											META_DESC_FILE, 
											msbBuffer, 
											RecContextMsbLen, 
											pDstMstrContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	/*
	  Copy the entry just before the divide point (pLowScanDsc) to the Destination if it
	  is included fully in the stream file, i.e. packet_number+length <= divide point.
	  Pls note that pLowScanDsc may have the same packet number as the divide point.
	  Generating a time based entry at the divide point in order to mark the end of file.
	  Adjusting the new entries for Index Time Base.
	 */
	XI64Add(&pLowScanDsc->indexEntry.time, &pLowScanDsc->indexEntry.time, &pSrcMstrContext->indexTimeBase);
	XI64SetLong(&packetNum, 0, pLowScanDsc->indexEntry.frameLength);
	XI64Add(&packetNum, &pLowScanDsc->indexEntry.offset, &packetNum);
	if(XI64GE(&sourcePacket, &packetNum))
	{
		if ((metaStatus = recordEntry(pDstMstrContext, &pLowScanDsc->indexEntry)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
		}
	}
	/* 
	  We store a time based entry at the divide point only if pLowScanDsc doesn't have the same
	  packet number as the divide point and it was already stored 
	   */
	if(   !XI64GE(&pLowScanDsc->indexEntry.offset, &sourcePacket)
	   || (   XI64Equal(&pLowScanDsc->indexEntry.offset, &sourcePacket)
	       && pLowScanDsc->indexEntry.frameLength > 0)
	  )
	{
		XI64Add(&pHighScanDsc->indexEntry.time, &pHighScanDsc->indexEntry.time, &pSrcMstrContext->indexTimeBase);
		indexEntry.type			= META_INDEX_TYPE_TIME;
		indexEntry.frameLength	= 0;
		indexEntry.offset		= sourcePacket;
		if((metaStatus = getInterpolation(pLowScanDsc->indexEntry.offset,
										  pHighScanDsc->indexEntry.offset,
										  indexEntry.offset,
										  pLowScanDsc->indexEntry.time,
										  pHighScanDsc->indexEntry.time,
										  &indexEntry.time)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
		}
		if ((metaStatus = recordEntry(pDstMstrContext, &indexEntry)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
		}
	}

	return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_SUCCESS)));
}

/*===========================================================================*/
META_STATUS MetaIndexResetTimeBase	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	INDEX_MASTER_CONTEXT	   *pMasterContext;
	INDEX_PLAY_CONTEXT		   *pPlayContext;
	CONTENT_INDEX_DESC		   *pPlayDsc;
	XUCHAR						msbBuffer[200];
	META_PACKET_NUM				packetNum;
	META_TIME					indexTimeBase;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO		    masterConInfo;

	/*
	  First compute the change in the recording's Time Base.
	 */
	XI64SetLong(&packetNum, 0, 0);
	if ((metaStatus = MetaIndexGetTimeByMaster(masterConHandle, packetNum, &indexTimeBase)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if ((metaStatus = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, metaStatus));
	}

	/*
	  If there an active playback this is an error
	 */
	if (   (   masterConInfo.contextModes & META_RECORD_MODE
			&& masterConInfo.playbackCounter > 1)
		|| (   !(masterConInfo.contextModes & META_RECORD_MODE)
			&& masterConInfo.playbackCounter >= 1))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexResetTimeBase: Currently playing!");
		return(releaseContext(masterConHandle, META_FAILURE));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, metaStatus));
	}

	/*
	  Update the recording's Time Base and dependent fields.
	 */
	META_PRINT_3  (moduleDebug, "MetaIndexResetTimeBase(con=%#x): Adding %s to base %s.",
				  masterConHandle,
				  MetaUtlXi64ToHex(indexTimeBase, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->indexTimeBase, hex64Buffer2));
	XI64Add(&pMasterContext->indexTimeBase, &pMasterContext->indexTimeBase, &indexTimeBase);
	if (XI64GE(&pMasterContext->lastRecordEnt.time, &indexTimeBase))
	{
		XI64Sub(&pMasterContext->lastRecordEnt.time, &pMasterContext->lastRecordEnt.time, &indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->lastRecordEnt.time, 0, 0);
	}
	if (XI64GE(&pMasterContext->firstAvailEnt.indexEntry.time, &indexTimeBase))
	{
		XI64Sub(&pMasterContext->firstAvailEnt.indexEntry.time, &pMasterContext->firstAvailEnt.indexEntry.time, &indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->firstAvailEnt.indexEntry.time, 0, 0);
	}
	if (XI64GE(&pMasterContext->firstPostCutEnt.indexEntry.time, &indexTimeBase))
	{
		XI64Sub(&pMasterContext->firstPostCutEnt.indexEntry.time, &pMasterContext->firstPostCutEnt.indexEntry.time, &indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->firstPostCutEnt.indexEntry.time, 0, 0);
	}
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		pPlayDsc = &pPlayContext->lastPlayDsc[pMasterContext->numEntries];
	}
	else
	{
		pPlayDsc = &pPlayContext->lastPlayDsc[NUM_DESC_PLAYBACK_ENTRIES];
	}
	while (--pPlayDsc >= &pPlayContext->lastPlayDsc[0])
	{
		if (XI64GE(&pPlayDsc->indexEntry.time, &indexTimeBase))
		{
			XI64Sub(&pPlayDsc->indexEntry.time, &pPlayDsc->indexEntry.time, &indexTimeBase);
		}
		else
		{
			XI64SetLong(&pPlayDsc->indexEntry.time, 0, 0);
		}
	}

	/*
	  Rewrite the updated Context Descriptor, in MSB format, to the Descriptors
	  File.
	 */
	if ((metaStatus = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexResetTimeBase: Descriptor MSB error!");
		return(releaseContext(masterConHandle, metaStatus));
	}
	if ((metaStatus = MetaWriteRecordBuffer(masterConHandle, 
											META_DESC_FILE, 
											msbBuffer, 
											RecContextMsbLen, 
											pMasterContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, metaStatus));
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexRaspEvent	(META_CONTEXT			masterConHandle,
								 META_TIME				eventTime,
								 META_PACKET_NUM		eventOffset,
								 META_PTS				pts)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_INDEX_ENTRY		indexEntry;
	META_TIME				timeSinceTarget;
	META_TIME				precedingBeforeTarget;
	MASTER_CONTEXT_INFO		masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/* get master context info - to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
									masterConHandle, 
									XFALSE, 
									&masterConInfo);

	/*if broadcast download - no need to index*/									
	if (	(status != META_SUCCESS)
		||	(!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		)
	{
		return(releaseContext(masterConHandle, status));
	}


	/*
	  Generate an Index Entry from the parameters, converting them to be from
	  the start of the initial Recording.
	 */
	XI64Add(&indexEntry.time, &eventTime, &pMasterContext->recordInitial.time);
	XI64Add(&indexEntry.offset, &eventOffset, &pMasterContext->recordInitial.offset);
	indexEntry.type	= META_INDEX_TYPE_TIME; /* if we got here, then the entries are time based */
	if(!MetaUtlTestInvalidUI64(&pts))
	{
		/*	MetaIndexRaspEvent is called (other than the normal scenario
			of saving time base entries where PTS value is invalid) 
			also in case of Audio only recording with PTS.
			If PTS value is valid, need to add the PTS entry type.
		*/
		indexEntry.type |= META_INDEX_TYPE_PTS;
	}
	indexEntry.frameLength = 0;		        /* the length of the frame is not known */
    indexEntry.pts = pts;

	/*
	  If this is the first event in the recording, record this as an Entry and
	  initialize the target for the next one.
	 */
	if (MetaUtlTestInvalidUI64(&pMasterContext->lastRaspEvent.time))
	{
		recordEntry(pMasterContext, &indexEntry);
		XI64Add(&pMasterContext->targetAccessPoint, &pMasterContext->recordInitial.time, &AccessPointInterval);
	}

	/*
	  If this is not the first event in the recording, we may or may not record
	  an Entry.
	 */
	else
	{
		/*
		  Check that the offset is greater than that of the previous Event, and
		  that the time is at least as great.  If either isn't, return error.
		 */
		if (XI64GE(&pMasterContext->lastRaspEvent.offset, &indexEntry.offset))
		{
			META_PRINT_2  (META_MESSAGE_ERROR, "MetaIndexRaspEvent: Packet %s not after previous %s!",
						MetaUtlXi64ToHex(indexEntry.offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
			return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM));
		}
		if (!XI64GE(&indexEntry.time, &pMasterContext->lastRaspEvent.time)) 
		{
			META_PRINT_2  (META_MESSAGE_ERROR, "MetaIndexRaspEvent: Time %s before previous %s!",
						MetaUtlXi64ToHex(indexEntry.time, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.time, hex64Buffer2));
			return(releaseContext(masterConHandle, META_FAIL_INVALID_TIME));
		}
		/*
		  If we've reached the desired time of the next Access Point, set it to
		  either this event or the preceding one, whichever is closer.
		 */
		if (XI64GE(&indexEntry.time, &pMasterContext->targetAccessPoint))
		{
			XI64Sub(&timeSinceTarget, &indexEntry.time, &pMasterContext->targetAccessPoint);
			XI64Sub(&precedingBeforeTarget, &pMasterContext->targetAccessPoint, &pMasterContext->lastRaspEvent.time);
		/*
		  Need to add a check that if lastRaspEvent == lastRecordEvent, the
		  new entry will be recorded.
		 */
			if ((XI64GE(&precedingBeforeTarget, &timeSinceTarget))	||
				(XI64Equal(&pMasterContext->lastRaspEvent.offset, &pMasterContext->lastRecordEnt.offset)) ||
				(XI64Equal(&pMasterContext->lastRaspEvent.time, &pMasterContext->lastRecordEnt.time)))
			{
				recordEntry(pMasterContext, &indexEntry);
			}
			else
			{
				recordEntry(pMasterContext, &pMasterContext->lastRaspEvent);
			}
			/*
			  Set the target of the next Access Point.
			 */
			XI64Add(&pMasterContext->targetAccessPoint, &pMasterContext->targetAccessPoint, &AccessPointInterval);
		}
	}

	/* 
	 If the targetAccessPoint is not bigger than the indexEntry, it means that it
	 is lagging. In this case recalculate the targetAccessPoint using the indexEntry
	 */
	if (XI64GE(&indexEntry.time, &pMasterContext->targetAccessPoint))
	{
		META_PRINT_2  (META_MESSAGE_WARN, "MetaIndexRaspEvent: New target %s before rasp event %s!",
					  MetaUtlXi64ToHex(pMasterContext->targetAccessPoint, hex64Buffer),
					  MetaUtlXi64ToHex(indexEntry.time, hex64Buffer2));
		/*
		 If lastRaspEvent recorded, record also the new event.
		 */
		if (!(XI64Equal(&indexEntry.offset, &pMasterContext->lastRecordEnt.offset)) &&
		   (!(XI64Equal(&indexEntry.time, &pMasterContext->lastRecordEnt.time))))
		{
			recordEntry(pMasterContext, &indexEntry);
		}
		XI64Add(&pMasterContext->targetAccessPoint, &indexEntry.time, &AccessPointInterval);
	}

	pMasterContext->lastRaspEvent = indexEntry;

	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexRecordEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				time,
									 META_PACKET_NUM		offset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength,
									 META_PTS				pts)
{
	META_STATUS				status = META_SUCCESS;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_INDEX_ENTRY		indexEntry;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Generate an Index Entry from the parameters, converting them to be from
	  the start of the initial Recording.
	 */
	XI64Add(&indexEntry.time, &time, &pMasterContext->recordInitial.time);
	XI64Add(&indexEntry.offset, &offset, &pMasterContext->recordInitial.offset);
	indexEntry.type		   = (META_INDEX_TYPE)entryType;
	indexEntry.frameLength = frameLength;
    indexEntry.pts		 = pts;


	status = recordEntry(pMasterContext, &indexEntry);

	/* 
	 Recalculate the targetAccessPoint for the next access point and set the lastRaspEvent. 
	 This is done in case the I-Frame detection module decides to have the rasp generate 
	 the access points and not perform I-Frame detection.
	 */
	XI64Add(&pMasterContext->targetAccessPoint, &indexEntry.time, &AccessPointInterval);

	pMasterContext->lastRaspEvent = indexEntry;

	return(releaseContext(masterConHandle, status));
}

/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTime(
									META_CONTEXT		playConHandle,
									META_PACKET_NUM		*pLastPacket,
									META_TIME			*pLastTime)
{

	META_STATUS				status;
	PLAY_CONTEXT_INFO	    playConInfo;
	INDEX_MASTER_CONTEXT   *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	if (status == META_SUCCESS)
	{
		status = MetaIndexGetLastRecordedPacketAndTimeByMaster(	
							playConInfo.masterConHandle,
							pLastPacket,
							pLastTime);
	}

	return status;
}

/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeByMaster(
									META_CONTEXT		masterConHandle,
									META_PACKET_NUM		*pLastPacket,
									META_TIME			*pLastTime)
{

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif

	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		if(pLastPacket)
		{
			XI64Set(pLastPacket, &(pMasterContext->lastRecordEnt.offset));
		}
		if(pLastTime)
		{
			XI64Set(pLastTime, &(pMasterContext->lastRecordEnt.time));
		}
		status = releaseContext(masterConHandle, status);
	}

	META_PRINT_3  (moduleDebug, 
				   "MetaIndexGetLastRecordedPacketAndTimeByMaster returning status=%d lastPacket=%s, lastTime=%s.",
				   status,
				   (pLastPacket==NULL)? "-":MetaUtlXi64ToHex(*pLastPacket, hex64Buffer),
				   (pLastTime==NULL)? "-":MetaUtlXi64ToHex(*pLastTime, hex64Buffer2));

	return status;
}
/*===========================================================================*/
META_STATUS MetaIndexGetTimeByMaster	(META_CONTEXT			masterConHandle,
										 META_PACKET_NUM		offset,
										 META_TIME			   *pTime)
{
	META_STATUS				status;
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}
	
	status = MetaIndexGetTime(masterConInfo.playConHandle, offset, pTime);

	if ( (status != META_SUCCESS) 
		&& (status != META_WARN_AFTER_END) 
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}
	
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaIndexGetTime	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime)
{
	META_STATUS				status;
	META_STATUS				endStatus;
	META_STATUS				tmpStatus;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	PLAY_CONTEXT_INFO	    playConInfo;
	XI64					zero64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buff;
	META_HEX64				hex64Buff2;
#endif

	tmpStatus = META_SUCCESS;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playConInfo.playType != META_PLAYBACK_STANDALONE) &&
		(playConInfo.playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexGetTime: called on Context=%#x playback type=%d!",
					  playConHandle,
					  playConInfo.playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, just return
	  a time of 0.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		XI64SetLong(pTime, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		if (XI64GR(&offset, &zero64))
		{
			return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END));
		}
		else
		{
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
		}
	}

	/*
	  If the caller specified 'Invalid Value' and we have a valid "Last Recorded
	  Entry", return its time.
	 */
	if ((MetaUtlTestInvalidUI64(&offset)) &&
		!XI64Equal0(&pMasterContext->lastRecordEnt.offset))
	{
		*pTime = pMasterContext->lastRecordEnt.time;
		return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END));
	}

	/*
	  If the caller specified a position before the most recent Cut Point, use
	  that Cut Point.
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		offset = pMasterContext->cutPointPacketNum;
		tmpStatus	= META_WARN_BEFORE_BEGIN;
	}

	/*
	  If
		- the offset is before the first Entry; and
		- the Index File starts at (0,0);
	  just interpolate between (0,0) and the first Entry.
	 */
	if (!XI64GE(&offset, &pMasterContext->firstAvailEnt.indexEntry.offset) &&
		XI64Equal0(&pMasterContext->cutPointPacketNum))
	{
		status = getInterpolation(pMasterContext->cutPointPacketNum, 
		     					  pMasterContext->firstAvailEnt.indexEntry.offset, 
								  offset, 
								  pMasterContext->cutPointPacketNum, 
								  pMasterContext->firstAvailEnt.indexEntry.time, 
								  pTime);

		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Now find the Entries bracketing the offset.
	 */
	if ((status = getEntriesByOffset(playConHandle, 
									 pMasterContext, 
									 offset, 
									 pPlayContext->lastPlayDsc, 
									 &pLowPlayDsc, 
									 &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If the specified offset is greater than that of the Highest one, return
	  the time of the Highest.
	 */
	if (XI64GE(&offset, &pHighPlayDsc->indexEntry.offset))
	{
		*pTime = pHighPlayDsc->indexEntry.time;
		
		if (XI64GR(&offset, &pHighPlayDsc->indexEntry.offset)) 
		{
			META_PRINT_2  (
				moduleDebug, 
				"MetaIndexGetTime: offset(=%s) > HighPlayDscOffset(=%s)",
				MetaUtlXi64ToHex(offset, hex64Buff),
				MetaUtlXi64ToHex(pHighPlayDsc->indexEntry.offset, hex64Buff2));

			status = META_WARN_AFTER_END;
		}
	
	}
	/*
	  If the specified offset is less than or equal to that of the Lowest one,
	  return the time of the Lowest.
	 */
	else if (XI64GE(&pLowPlayDsc->indexEntry.offset, &offset))
	{
		*pTime = pLowPlayDsc->indexEntry.time;
		
		if (XI64GR(&pLowPlayDsc->indexEntry.offset, &offset)) 
		{
			status = META_WARN_BEFORE_BEGIN;
		}
	}
	/*
	  Otherwise, the specified offset must be between the Lowest and Highest
	  ones, so interpolate between the 2.
	 */
	else
	{
		/*
          In case of chop&saved event, the times of pLowPlayDsc and
		  pHighPlayDsc are related to the cut point that was at the time of
		  the chop&save and not to the beginning of the recording.
		  If pLowPlayDsc is before the cut point and its time is 0 then we
		  cannot use the regular interpulation. Instead we interpolate between
		  the cut point and pHighPlayDsc.
		 */
		XI64SetLong(&zero64, 0, 0);
		if (XI64GR(&pMasterContext->indexTimeBase, &zero64)	&& 
		   !XI64GE(&pLowPlayDsc->indexEntry.offset, &pMasterContext->cutPointPacketNum) &&
            XI64Equal0(&pLowPlayDsc->indexEntry.time))
		{
			if ((status = getInterpolation(pMasterContext->cutPointPacketNum,
										   pHighPlayDsc->indexEntry.offset,
										   offset,
										   zero64,
										   pHighPlayDsc->indexEntry.time,
										   pTime)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
		else
		{
		if ((status = getInterpolation(pLowPlayDsc->indexEntry.offset, 
									   pHighPlayDsc->indexEntry.offset, 
									   offset, 
									   pLowPlayDsc->indexEntry.time, 
									   pHighPlayDsc->indexEntry.time, 
									   pTime)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
	}
	}


	/* 
	  if tmpStatus equals META_WARN_BEFORE_BEGIN, then status must equal META_SUCCESS,
	  otherwise, this is an error.
	*/
	if (tmpStatus == META_WARN_BEFORE_BEGIN)
	{	
		if(status == META_SUCCESS)
		{
			status = tmpStatus;
		}
		else
		{
			META_PRINT_0  (META_MESSAGE_ERROR, "MetaIndexGetTime: both tmpStatus and status are not META_SUCCESS!");
		}
	}

	/*
		If release context succeed, return one of the two warnings "before begin" or
		"after end", otherwise return the releaseContext returned value.
		The two warnings will notify the caller that the returned time doesn't 
		match the offset it gave.
	 */
	if ((endStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS)) == META_SUCCESS )
	{
		endStatus = status;
	}

	return(endStatus);	
}

/*===========================================================================*/
META_STATUS MetaIndexGetAbsoluteTime	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 META_TIME			   *pTime)
{
	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	
	tempStatus = META_SUCCESS;

	metaStatus = MetaIndexGetTime(playConHandle, offset, pTime);

	if (   (metaStatus == META_WARN_AFTER_END) 
		|| (metaStatus == META_WARN_BEFORE_BEGIN)
		|| (metaStatus == META_SUCCESS))
	{
		metaStatus = META_SUCCESS;
		tempStatus = metaStatus;
	} 

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	}

	if (META_SUCCESS == metaStatus)
	{
		/* 
			fail on need to update variables for client (or invalid) playbacks 
		*/
		if ((playConInfo.playType != META_PLAYBACK_STANDALONE) &&
			(playConInfo.playType != META_PLAYBACK_SERVER))
		{
			META_PRINT_2  (META_MESSAGE_FATAL, 
						   "MetaIndexGetTime: called on Context=%#x playback type=%d!",
			    		   playConHandle,
						   playConInfo.playType);
			metaStatus = META_FAIL_NO_CLIENT_SUPPORT;
		}
	}


	if(META_SUCCESS == metaStatus)
	{
		/*
			Get the Master Context and acquiring the semaphore, returning failure on error.
		*/
		metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}

	if (META_SUCCESS == metaStatus)
	{
		/* add in the Index Time Base */
		XI64Add(pTime, pTime, &pMasterContext->indexTimeBase);
		metaStatus = tempStatus;
	}


	return(releaseContext(playConInfo.masterConHandle, metaStatus));

}

/*===========================================================================*/
META_STATUS MetaIndexGetNextEntries		(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY		       *pEntryArray,
										 unsigned int		   *pReturnedCount)
{
	META_STATUS				status;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	META_INDEX_ENTRY		indexEntry;
	META_INDEX_NUM			entryNumber;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_INDEX_TYPE         indexType;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
#endif

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

       /*
            fix of CSCux40198 -
        		The bug:
        		when the META_BUILD_ES_PES_INDEXING is enabled intially, we are defining pMasterContext->typeAllEnts
        		to undefined, due to which during Live Pause scenario, while performing trickmode within 30-40sec, we see
        		a jump either to BOF/EOF immediately.
        		The fix:
        		no need to returned 0, below check is redunant, as we are checking for suitable entry type below in while loop down.

        */
#ifndef META_BUILD_ES_PES_INDEXING

	/*
		fix of CQ62972 - 
		The bug:
		drivers call this function in MPEG2, with 
		META_ENTRY_TYPE = META_ENTRY_TYPE_APOINT | META_ENTRY_TYPE_IFRAME where
		there are no such entries. So we searched over the whole file and not found.
		The fix:
		If all entries are time base (i.e MPEG2) just return pReturnedCount = 0
	*/
	if (!isEntryTypeSuitable(pMasterContext->typeAllEnts, type))
	{
		META_PRINT_3(META_MESSAGE_DEBUG, "MetaIndexGetNextEntries: "
			"was called in MPEG2 just return! playConHandle=%#x"
			" type=%d, typeAllEnts=%d",
			playConHandle,
			type,
			pMasterContext->typeAllEnts);


		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));	
	}
#endif

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{	
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
		If the caller specified a position past the end of the recording, 
		return SUCCESS with 0 entries.  This is since in near-live, there may
		have been rasp events that aren't yet recorded, so although offset is
		past lastRecordEnt, it is not necessarily past the end of the recording.
		We considered adding code to check if it is past the last rasp event
		and if so to return error, but it got complicated so we just return 0 and
		success.  It is the caller's responsibility to ensure they are calling with
		proper values.
	 */
	if (!XI64GE(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		*pReturnedCount = 0U;
		META_PRINT_2(moduleDebug,
			"MetaIndexGetNextEntries: offset=%s is past "
			"lastRecordEnt.offset=%s, returning 0 entries and SUCCESS",
			MetaUtlXi64ToHex(offset, hex64Buffer),
			MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/* If the given offset equals the last entry's offset, don't return any */
	if(XI64Equal(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified a position before the most recent Cut Point, use
	  that Cut Point.
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		META_PRINT_2( moduleDebug,
			"MetaIndexGetNextEntries: offset=%s is before "
			"cutPointPacketNum=%s, will search from cutPointPacketNum",
			MetaUtlXi64ToHex(offset, hex64Buffer),
			MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));

		offset = pMasterContext->cutPointPacketNum;
	}

	/*
	  Now find the Entries bracketing the offset.
	 */
	if ((status = getEntriesByOffset(playConHandle, 
									 pMasterContext, 
									 offset, 
									 pPlayContext->lastPlayDsc, 
									 &pLowPlayDsc, 
									 &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/* 
	  If the given offset is before the first entry's offset, start searching 
	  from the first entry
	 */
	if(XI64GR(&pLowPlayDsc->indexEntry.offset, &offset))
	{
		pHighPlayDsc = pLowPlayDsc;
	}

	/* Converting the given entry type to index type */
	indexType = (META_INDEX_TYPE)type;


	/*
	  Moving up from pHighPlayDsc, pass Index Entries to caller until
		1) the caller's array is full; or
		2) we reach the last Entry.
	 */
	indexEntry	= pHighPlayDsc->indexEntry;
	entryNumber	= pHighPlayDsc->entryNumber;
	*pReturnedCount = 0;
	while ((requestedCount > 0) &&
		   (entryNumber <= pMasterContext->numEntries))
	{
		if(isEntryTypeSuitable(indexEntry.type, indexType))
		{
			pEntryArray->time			= indexEntry.time;
			pEntryArray->packetNum		= indexEntry.offset;
			pEntryArray->frameLength	= indexEntry.frameLength;
			pEntryArray->type			= (META_ENTRY_TYPE)indexEntry.type;
            pEntryArray->pts			= indexEntry.pts;
			pEntryArray++;
			requestedCount--;
			(*pReturnedCount)++; /* updating the number of Entries copied into the caller's array */
			META_PRINT_5(fullModuleDebug,
						"MetaIndexGetNextEntries: con=%#x, return entry number %d: "
						"time=%s pkt=%s pts=%s",
						playConHandle,
						*pReturnedCount,
						MetaUtlXi64ToHex(pEntryArray->time, hex64Buffer),
						MetaUtlXi64ToHex(pEntryArray->packetNum, hex64Buffer2),
						MetaUtlXi64ToHex(pEntryArray->pts, hex64Buffer3));

		}
		if ((++entryNumber) <= pMasterContext->numEntries)
		{
			if ((status = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											entryNumber, 
											indexType,
											&indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexGetPreviousEntries	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY		       *pEntryArray,
										 unsigned int		   *pReturnedCount)
{
	META_STATUS				status;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	META_INDEX_ENTRY		indexEntry;
	META_INDEX_NUM			entryNumber;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_INDEX_TYPE         indexType;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
#endif

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

    /*
            fix of CSCux40198 -
        		The bug:
        		when the META_BUILD_ES_PES_INDEXING is enabled intially, we are defining pMasterContext->typeAllEnts
        		to undefined, due to which during Live Pause scenario, while performing trickmode within 30-40sec, we see
        		a jump either to BOF/EOF immediately.
        		The fix:
        		no need to returned 0, below check is redunant, as we are checking for suitable entry type below in while loop down.

        */
#ifndef META_BUILD_ES_PES_INDEXING
	/*
		fix of CQ62972 - 
		The bug:
		drivers call this function in MPEG2, with 
		META_ENTRY_TYPE = META_ENTRY_TYPE_APOINT | META_ENTRY_TYPE_IFRAME where
		there are no such entries. So we searched over the whole file and not found.
		The fix:
		If all entries are time base (i.e MPEG2) just return pReturnedCount = 0
	*/
	if (!isEntryTypeSuitable(pMasterContext->typeAllEnts, type))
	{
		META_PRINT_3(META_MESSAGE_DEBUG, "MetaIndexGetPreviousEntries: "
			"was called in MPEG2 just return! playConHandle=%#x"
			" type=%d, typeAllEnts=%d",
			playConHandle,
			type,
			pMasterContext->typeAllEnts);


		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}
#endif

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
		If the caller specified a position past the end of the recording, 
		start searching from lastRecordEnt.  This is since in near-live, there may
		have been rasp events that aren't yet recorded, so although offset is
		past lastRecordEnt, it is not necessarily past the end of the recording.
		We considered adding code to check if it is past the last rasp event
		and if so to return error, but it got complicated.   It is the caller's 
		responsibility to ensure they are calling with proper values.
	*/
	if (!XI64GE(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		META_PRINT_2(moduleDebug,
					"MetaIndexGetPreviousEntries: offset=%s is past "
					"lastRecordEnt.offset=%s, starting search from "
					"lastRecordEnt.offset",
					MetaUtlXi64ToHex(offset, hex64Buffer),
					MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
		offset = pMasterContext->lastRecordEnt.offset;
	}

	/*
		If the caller specified a position before the most recent Cut Point, 
		return 0 and SUCCESS
	*/
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		*pReturnedCount = 0U;
		META_PRINT_2(moduleDebug, 
					"MetaIndexGetPreviousEntries: offset=%s is before "
					"cutPointPacketNum=%s returning 0 entries and SUCCESS",
					MetaUtlXi64ToHex(offset, hex64Buffer),
					MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  Now find the Entries bracketing the offset.  If the first is after the
	  offset, don't return any.
	 */
	if ((status = getEntriesByOffset(playConHandle, 
									 pMasterContext, 
									 offset, 
									 pPlayContext->lastPlayDsc, 
									 &pLowPlayDsc, 
									 &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}
	if (!XI64GE(&offset, &pLowPlayDsc->indexEntry.offset))
	{
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the given offset equals the high entry's offset as in the case the 
	  specified offset equals the last entry's offet, start searching from the
	  hight entry
	*/
	if(XI64Equal(&pHighPlayDsc->indexEntry.offset, &offset))
	{
		pLowPlayDsc = pHighPlayDsc;
	}

	/* Converting the given entry type to index type */
	indexType = (META_INDEX_TYPE)type;

	/*
	  Moving down from pLowPlayDsc, pass Index Entries to caller until
		1) the caller's array is full; or
		2) we reach the first Entry; or
		3) we pass the Cut Point.
	 */
	indexEntry	= pLowPlayDsc->indexEntry;
	entryNumber	= pLowPlayDsc->entryNumber;
	*pReturnedCount = 0;
	while ((requestedCount > 0) &&
		   (entryNumber >= pMasterContext->firstAvailEnt.entryNumber) &&
		   XI64GE(&indexEntry.offset, &pMasterContext->cutPointPacketNum))
	{
		if(isEntryTypeSuitable(indexEntry.type, indexType))
		{
			pEntryArray->time			= indexEntry.time;
			pEntryArray->packetNum		= indexEntry.offset;
			pEntryArray->frameLength	= indexEntry.frameLength;
			pEntryArray->type			= (META_ENTRY_TYPE)indexEntry.type;
            pEntryArray->pts			= indexEntry.pts;
			pEntryArray++;
			requestedCount--;
			(*pReturnedCount)++; /* updating the number of Entries copied into the caller's array */
			META_PRINT_5(fullModuleDebug,
						"MetaIndexGetPreviousEntries: con=%#x, return entry number %d: "
						"time=%s pkt=%s pts=%s",
						playConHandle,
						*pReturnedCount,
						MetaUtlXi64ToHex(pEntryArray->time, hex64Buffer),
						MetaUtlXi64ToHex(pEntryArray->packetNum, hex64Buffer2),
						MetaUtlXi64ToHex(pEntryArray->pts, hex64Buffer3));
		}
		if ((--entryNumber) >= pMasterContext->firstAvailEnt.entryNumber)
		{
			if ((status = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											entryNumber, 
											indexType,
											&indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexConvertPtsToTimeAndPacket (
									META_CONTEXT        	playConHandle,
									META_PTS               	*pPts,
									META_PACKET_NUM     	startSearchPkt,					   
									XBOOL               	isSearchForward, 
									XULONG					maxSearchTime, 
									META_TIME          		*pOutTime,
									META_PACKET_NUM    		*pOutPacketNumber)
{
	META_STATUS				metaStatus;
	META_ENTRY				highEntry;
	META_ENTRY				lowEntry;
	META_ENTRY				currentEntry;
	META_ENTRY				entryArray[3];
	META_ENTRY				prevEntry;
	META_ENTRY				tempEntry;
	META_INDEX_ENTRY		firstAvailEntry;
	META_INDEX_TYPE         indexType;
	unsigned int			numEntriesReturned;
	META_TIME				timeLimit;
	XI64					maxSearchTime64;
	XBOOL					ptsFound;
	XI64					outTime;
	XI64					outPacketNum;
	META_PACKET_NUM			currEntryPacket;
	META_PACKET_NUM			startSearchPacketMinusOne;
	XI64					one64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
#endif	

	META_PRINT_4(moduleDebug,
				"MetaIndexConvertPtsToTimeAndPacket: con=%#x, *pPts=%s, "
				"startSearchPkt=%s, maxSearchTime=%lu",
				playConHandle,
				MetaUtlXi64ToHex(*pPts, hex64Buffer),
				MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
				maxSearchTime);

	metaStatus = META_SUCCESS;
	ptsFound 	= XFALSE;
	XI64SetLong(&one64, 0 ,1);
	XI64SetLong(&maxSearchTime64, 0, maxSearchTime);
	if (pOutTime != NULL)
	{
		MetaUtlSetInvalidUI64(pOutTime);
	}
	if (pOutPacketNumber!= NULL)
	{
		MetaUtlSetInvalidUI64(pOutPacketNumber);
	}

	if (isSearchForward == XFALSE)
	{
		/*	Check if startSearchPkt is equal / smaller than firstAvailEntry
			and handle such cases
		*/
		metaStatus = getFirstAvailEntry(playConHandle,
										&firstAvailEntry);
		if (metaStatus == META_SUCCESS)
		{
			if (!XI64GR(&startSearchPkt, &firstAvailEntry.offset))
			{
				if(XI64Equal(&startSearchPkt, &firstAvailEntry.offset))
				{
					/* Converting the given entry type to index type */
					indexType = (META_INDEX_TYPE)META_ENTRY_TYPE_PTS;
					if(		(isEntryTypeSuitable((META_INDEX_TYPE)firstAvailEntry.type, indexType))
						&&	(XI64Equal(&firstAvailEntry.pts, pPts))
					  )
					{
						/* highEntry is an entry with the exact PTS that we are looking for */
						ptsFound = XTRUE;

						highEntry.time			= firstAvailEntry.time;
						highEntry.packetNum		= firstAvailEntry.offset;
						highEntry.frameLength	= firstAvailEntry.frameLength;
						highEntry.type			= (META_ENTRY_TYPE)firstAvailEntry.type;
						highEntry.pts			= firstAvailEntry.pts;
					}
					else
					{
						/* 
							If there is	no "Pts match" with the 1st entry, 
							it means there is no point in looking for previous entry.
						*/
						META_PRINT_4(META_MESSAGE_WARN,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"reached 1st entry - no match found. "
									"firstAvailEntry type=%d pkt=%s time=%s pts=%s",
									firstAvailEntry.type,
									MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
									MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
									MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
						META_PRINT_3(META_MESSAGE_WARN,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"Original request was to convert *pPts=%s, "
									"startSearchPkt=%s, maxSearchTime=%lu",
									MetaUtlXi64ToHex(*pPts, hex64Buffer),
									MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
									maxSearchTime);

						metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
					}
				}
				else
				{
					META_PRINT_2(META_MESSAGE_ERROR, 
								"MetaIndexConvertPtsToTimeAndPacket: "
								"startSearchPkt=%s < firstAvailEnt=%s!!",
								MetaUtlXi64ToHex(startSearchPkt, hex64Buffer),
								MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer2));
					
					metaStatus = META_FAILURE;
				}
			}					
		}
		else
		{
			META_PRINT_0(META_MESSAGE_ERROR, 
						"MetaIndexConvertPtsToTimeAndPacket: "
						"couldn't get 1st entry, can't search backward");
			metaStatus = META_FAILURE;
		}

		if (	(metaStatus == META_SUCCESS)
			&&	(ptsFound == XFALSE)
			)
		{
			/* 
				Get the entry of startSearchPkt.  If there is not an exact entry,
				get the closest one with a higher packet number.
			*/
			XI64Sub(&startSearchPacketMinusOne, &startSearchPkt, &one64);

			/*	Workaround (MSCQ702783)we ask for the next 3 PTS entries instead of 1:
			in case we need to convert a PTS between the last 
			injection point and last saved PTS, we will start the search from 3 entries forward. 
			Possible correct handling:
			MS informs MDI of which point in file to search, not last injection point */
			metaStatus = MetaIndexGetNextEntries(
								playConHandle,
								startSearchPacketMinusOne,
								3,
								META_ENTRY_TYPE_PTS,	/*	Although today PTSs are only on iframe, 
															in the future they might be saved separately, 
															and maybe not every iframe will have a PTS */
								entryArray,
								&numEntriesReturned);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_1(META_MESSAGE_ERROR,
							"MetaIndexConvertPtsToTimeAndPacket: "
							"MetaIndexGetNextEntries returned status = %d",
							metaStatus);
			}
			else if (numEntriesReturned == 0)
			{
				metaStatus = MetaIndexGetPreviousEntries(
									playConHandle,
									startSearchPacketMinusOne,
									1, /* get one entry */
									META_ENTRY_TYPE_PTS,
									&currentEntry,
									&numEntriesReturned);		

				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_1(META_MESSAGE_ERROR,
						"MetaIndexConvertPtsToTimeAndPacket: "
						"MetaIndexGetPreviousEntries returned status = %d",
						metaStatus);
				}
				else if (numEntriesReturned == 0)
				{
					META_PRINT_0(META_MESSAGE_ERROR, 
								"MetaIndexConvertPtsToTimeAndPacket: "
								"NO PTS entries were found");
					metaStatus = META_FAILURE;
				}
				else 
				{
					XI64Sub(&timeLimit, &currentEntry.time, &maxSearchTime64);
					tempEntry = currentEntry;	/* For printing this value in case of PTS not found */
				}
			}
			else
			{
				currentEntry = entryArray[numEntriesReturned-1];
				tempEntry = currentEntry;		/* For printing this value in case of PTS not found */

				/* 
				currentEntry now has the first PTS entry with pkt number >= startSearchPkt.
				go thru one by one to get the lowest entry with a PTS higher than *pPts
				while making sure not to pass maxSearchTime
				*/

				/*
				The following is only true for search == backwards;  when 
				search is forwards, need to do XI64Add
				*/

				/*
				This is not exactly accurate, since we are subtracting 
				maxSearchTime64 from the higher entry, and not 
				from the requested point.
				We will ignore this for now, since the maximum difference
				is the difference between two entries, and since we have
				entries on iframes, the maximum "mistake" is GOP size 
				(assumed to be 500 milli).  If we have maxSearchTime less
				than 500 milli, this may return "not found" when really
				it should have been found.
				*/
				
				/*	Even if timeLimit will be a negative value - we will not 
					pass BOF. The call to MetaIndexGetPreviousEntries
					will return 0 entries and we'll change the status
					to META_FAILURE, which will result in existing the 
					while loop
				*/
				XI64Sub(&timeLimit, &currentEntry.time, &maxSearchTime64);

				/* 
				if the PTS of currentEntry is LOWER than *pPts, go thru the previous entries
				one by one until we get to an entry that has a pts higher than *pPts, while 
				making sure not to pass maxSearchTime and the beginning of the file.
				Note that such a situation (where there are lower PTSs after higher PTSs) can 
				be caused by PTS discontinuity.
				*/
				while ( 	(metaStatus == META_SUCCESS)
					&&	(XI64GE(&currentEntry.time, &timeLimit))	 /* we haven't exceeded maxSearchTime  */		
					&&	(XI64GR(pPts, &currentEntry.pts))        	/* currentEntry has a PTS lower than pPts */
					)
				{
					/*	We don't want to get the current entry again, so start 
						the search backward from currentEntry.packetNum-1	*/
					if (XI64GR(&currentEntry.packetNum, &firstAvailEntry.offset))
					{
						XI64Sub(&currEntryPacket, &currentEntry.packetNum, &one64);

						metaStatus = MetaIndexGetPreviousEntries(
															playConHandle,
															currEntryPacket,
															1, /* get one entry */
															META_ENTRY_TYPE_PTS,
															&prevEntry,
															&numEntriesReturned);			
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_1(META_MESSAGE_ERROR,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"MetaIndexGetPreviousEntries returned status = %d",
										metaStatus);
						}
						else if (numEntriesReturned == 0)
						{
							/*
							If no entries were returned, it means that all the PTSs starting from 
							startSearchPkt were lower than *pPts, so we are unable to do the convert. 
							*/
							META_PRINT_0(META_MESSAGE_WARN,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"MetaIndexGetPreviousEntries returned 0 entries");
							META_PRINT_0(META_MESSAGE_WARN, "Started search from entry: ");
							printEntry(&tempEntry, META_MESSAGE_WARN);

							metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
						}
						else
						{
							currentEntry = prevEntry;
						}
					}
					else
					{
						if(XI64Equal(&currentEntry.packetNum, &firstAvailEntry.offset))
						{
							/* Converting the given entry type to index type */
							indexType = (META_INDEX_TYPE)META_ENTRY_TYPE_PTS;
							if(		(isEntryTypeSuitable((META_INDEX_TYPE)firstAvailEntry.type, indexType))
								&&	(XI64Equal(&firstAvailEntry.pts, pPts))
								)
							{
								/* highEntry is an entry with the exact PTS that we are looking for */
								ptsFound = XTRUE;

								highEntry.time			= firstAvailEntry.time;
								highEntry.packetNum		= firstAvailEntry.offset;
								highEntry.frameLength	= firstAvailEntry.frameLength;
								highEntry.type			= (META_ENTRY_TYPE)firstAvailEntry.type;
								highEntry.pts			= firstAvailEntry.pts;
							}
							else
							{
								/*
									If currentEntry.packetNum equals 1st entry and there is
									no "Pts match", it means there is no point in looking 
									for previous entry.
								*/
								META_PRINT_4(META_MESSAGE_WARN,
											"MetaIndexConvertPtsToTimeAndPacket: "
											"reached 1st entry - no match found. "
											"firstAvailEntry type=%d pkt=%s time=%s pts=%s",
											firstAvailEntry.type,
											MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
											MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
											MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
								META_PRINT_3(META_MESSAGE_WARN,
											"MetaIndexConvertPtsToTimeAndPacket: "
											"Original request was to convert *pPts=%s, "
											"startSearchPkt=%s, maxSearchTime=%lu",
											MetaUtlXi64ToHex(*pPts, hex64Buffer),
											MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
											maxSearchTime);
								META_PRINT_0(META_MESSAGE_WARN, "Started search from entry: ");
								printEntry(&tempEntry, META_MESSAGE_WARN);

								metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
							}
						}
					}
				}
			}


			if (ptsFound == XFALSE)
			{
				if (	(metaStatus == META_SUCCESS)
					&&	(XI64GR(&timeLimit,&currentEntry.time))
					)
				{
					/* We have passed the maxSearchTime and haven't found an entry */
					META_PRINT_0(META_MESSAGE_WARN,
								"MetaIndexConvertPtsToTimeAndPacket: maxSearchTime "
								"has passed and no matching entry has been found.");
					META_PRINT_0(META_MESSAGE_WARN, 
								"MetaIndexConvertPtsToTimeAndPacket: Started search from entry: ");
					printEntry(&tempEntry, META_MESSAGE_WARN);
					META_PRINT_0(META_MESSAGE_WARN, 
								"MetaIndexConvertPtsToTimeAndPacket: currentEntry: ");
					printEntry(&currentEntry, META_MESSAGE_WARN);

					metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND; 
				}

				/*
				If the above while loop was exited with a successful status, that means that 
				currentEntry now has a PTS greater than or equal to pPts.
				*/			
				if (metaStatus == META_SUCCESS)
				{
					highEntry = currentEntry;

					if (XI64Equal(&highEntry.pts, pPts))
					{
						/* highEntry is an entry with the exact PTS that we are looking for */
						ptsFound = XTRUE;
					}
				}
			}

			/*
			At this point, highEntry has a PTS larger than *pPTS.
			Go thru to get the lowest entry that has a PTS that is still higher than pPts.
			*/
			while ( 	(metaStatus == META_SUCCESS)
				&&	(XI64GE(&currentEntry.time, &timeLimit))	/* we haven't exceeded maxSearchTime  	*/		
				&&	(XI64GE(&currentEntry.pts, pPts))			/* currentEntry has a PTS > pPts 			*/
				&& 	(ptsFound == XFALSE)						/* the exact PTS has not been found 		*/
				)
			{
				/*	We don't want to get the current entry again, so start 
					the search backward from currentEntry.packetNum-1	*/
				if (XI64GR(&currentEntry.packetNum, &firstAvailEntry.offset))
				{
					XI64Sub(&currEntryPacket, &currentEntry.packetNum, &one64);

					metaStatus = MetaIndexGetPreviousEntries(
													playConHandle,
													currEntryPacket,
													1, /* get one entry */
													META_ENTRY_TYPE_PTS,
													&prevEntry,
													&numEntriesReturned);			
					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_1(META_MESSAGE_ERROR,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"MetaIndexGetPreviousEntries returned status = %d",
									metaStatus);
					}
					else if (numEntriesReturned == 0)
					{
						/*
							If no entries were returned, first check if currentEntry is
							the entry we were looking for - it can be in case the first 
							entry is the one with the matching PTS and there are no previous entries 
							so we'll get zero numEntriesReturned.
							else
							it means that all the higher PTSs 
							have been too high, so we are unable to do the convert. 
						*/
						if (XI64Equal(&currentEntry.pts, pPts))
						{
							ptsFound = XTRUE;
							highEntry = currentEntry;
						}
						else
						{
							META_PRINT_0(META_MESSAGE_WARN,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"MetaIndexGetPreviousEntries returned 0 entries");
							META_PRINT_0(META_MESSAGE_WARN, 
										"MetaIndexConvertPtsToTimeAndPacket: "
										"Started search from entry: ");
							printEntry(&tempEntry, META_MESSAGE_WARN);

							metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
						}
					}
					else
					{
						highEntry = currentEntry;  /* keep the entry with the lowest PTS that is still higher than *pPts */
						currentEntry = prevEntry;
					}
				}
				else
				{
					if(XI64Equal(&currentEntry.packetNum, &firstAvailEntry.offset))
					{
						/* Converting the given entry type to index type */
						indexType = (META_INDEX_TYPE)META_ENTRY_TYPE_PTS;
						if(		(isEntryTypeSuitable((META_INDEX_TYPE)firstAvailEntry.type, indexType))
							&&	(XI64Equal(&firstAvailEntry.pts, pPts))
						   )
						{
							/* highEntry is an entry with the exact PTS that we are looking for */
							ptsFound = XTRUE;

							highEntry.time			= firstAvailEntry.time;
							highEntry.packetNum		= firstAvailEntry.offset;
							highEntry.frameLength	= firstAvailEntry.frameLength;
							highEntry.type			= (META_ENTRY_TYPE)firstAvailEntry.type;
							highEntry.pts			= firstAvailEntry.pts;
						}
						else
						{
							/*
								If currentEntry.packetNum equals 1st entry and there is
								no "Pts match", it means there is no point in looking 
								for previous entry.
							*/
							META_PRINT_4(META_MESSAGE_WARN,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"reached 1st entry - no match found. "
										"firstAvailEntry type=%d pkt=%s time=%s pts=%s",
										firstAvailEntry.type,
										MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
										MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
										MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
							META_PRINT_3(META_MESSAGE_WARN,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"Original request was to convert *pPts=%s, "
										"startSearchPkt=%s, maxSearchTime=%lu",
										MetaUtlXi64ToHex(*pPts, hex64Buffer),
										MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
										maxSearchTime);
							META_PRINT_0(META_MESSAGE_WARN,
										"MetaIndexConvertPtsToTimeAndPacket: "
										"Started search from entry: ");
							printEntry(&tempEntry, META_MESSAGE_WARN);
							metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
						}
					}
				}
			}

			/*
				If we exited the above loop because we passed the time 
				limit, if currentEntry.pts is greater than pPts, then
				we didn't find an entry should return FAILURE.
				If currentEntry.pts is <=pPts, this means that pPts is 
				between highEntry and currentEntry, and thus we want
				to use currentEntry for interpolation, even currentEntry
				is beyond the time limit.  This will ensure that if
				pPts was in the time limit, we will return the 
				proper value.  We may additionally return values (instead
				of FAILURE) for conversions a little beyond the 
				time limit, but we assume that the caller would prefer
				to get the value of such interpolations of edge cases
				instead of getting FAILURE.
			*/
			if (	(ptsFound == XFALSE)	
				&&	(metaStatus == META_SUCCESS)
				&&	(XI64GR(&timeLimit,&currentEntry.time))
				&&	(XI64GR(&currentEntry.pts, pPts))
				)
			{
				/* We have passed the maxSearchTime and haven't found an entry */
				META_PRINT_0(META_MESSAGE_WARN,
							"MetaIndexConvertPtsToTimeAndPacket: "
							"maxSearchTime has passed and no matching entry has been found. ");
				META_PRINT_0(META_MESSAGE_WARN,
							"MetaIndexConvertPtsToTimeAndPacket: "
							"Started search from entry: ");
				printEntry(&tempEntry, META_MESSAGE_WARN);
				META_PRINT_0(META_MESSAGE_WARN,
							"MetaIndexConvertPtsToTimeAndPacket: "
							"currentEntry: ");
				printEntry(&currentEntry, META_MESSAGE_WARN);

				metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
			}

			/*
			If the above while loop was exited with a successful status, that means that 
			highEntry now has a PTS greater than or equal to *pPts and currentEntry
			now has a PTS lower than or equal to *pPts.
			*/			
			if (	(ptsFound == XFALSE)
				&&	(metaStatus == META_SUCCESS)
				)
			{
				lowEntry = currentEntry;

				if (XI64Equal(&highEntry.pts, pPts))
				{
					/* highEntry is an entry with the exact PTS that we are looking for */
					ptsFound = XTRUE;
				}

				/* 
				At this point, highEntry has a PTS >= *pPts and lowEntry has a PTS < *pPts.
				If highEntry.pts != *pPts, we need to do interpolation between highEntry
				and lowEntry.
				*/
		
				if (ptsFound == XFALSE)
				{
					/*
					Sanity check before interpolation:
					Make sure that really highEntry.pts is greater than lowEntry.pts
					We don't expect this ever to really happen.
					*/
					if (XI64GE(&lowEntry.pts, &highEntry.pts))
					{
						/* For some reason the algorithm didn't work - HELP!!! */
						META_PRINT_0(META_MESSAGE_ERROR,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"lowEntry.pts >= highEntry.pts");
						META_PRINT_0(META_MESSAGE_ERROR, "LowEntry:");
						printEntry(&lowEntry, META_MESSAGE_ERROR);
						META_PRINT_0(META_MESSAGE_ERROR, "HighEntry:");
						printEntry(&highEntry, META_MESSAGE_ERROR);
						META_PRINT_3(META_MESSAGE_ERROR,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"Original request was to convert *pPts=%s, "
									"startSearchPkt=%s, maxSearchTime=%lu",
									MetaUtlXi64ToHex(*pPts, hex64Buffer),
									MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
									maxSearchTime);
						META_PRINT_0(META_MESSAGE_ERROR,
									"MetaIndexConvertPtsToTimeAndPacket: "
									"Started search from entry: ");
						printEntry(&tempEntry, META_MESSAGE_ERROR);

						metaStatus = META_FAILURE;
					}
					else
					{
						/* do interpolation */
						if (pOutPacketNumber != NULL)
						{
							metaStatus = getInterpolation(
								lowEntry.pts,
								highEntry.pts,
								*pPts, 
								lowEntry.packetNum,
								highEntry.packetNum,
								&outPacketNum);
							if (metaStatus != META_SUCCESS)	
							{
								META_PRINT_1(META_MESSAGE_ERROR,
											"MetaIndexConvertPtsToTimeAndPacket: "
											"getInterpolation for pkt failed with"
											" status %d", 
											metaStatus);
								META_PRINT_0(META_MESSAGE_ERROR, "LowEntry:");
								printEntry(&lowEntry, META_MESSAGE_ERROR);
								META_PRINT_0(META_MESSAGE_ERROR, "HighEntry:");
								printEntry(&highEntry, META_MESSAGE_ERROR);
								META_PRINT_3(META_MESSAGE_ERROR,
											"MetaIndexConvertPtsToTimeAndPacket: "
											"Original request was to convert *pPts=%s, "
											"startSearchPkt=%s, maxSearchTime=%lu",
											MetaUtlXi64ToHex(*pPts, hex64Buffer),
											MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
											maxSearchTime);
								META_PRINT_0(META_MESSAGE_ERROR,
											"MetaIndexConvertPtsToTimeAndPacket: "
											"Started search from entry: ");
								printEntry(&tempEntry, META_MESSAGE_ERROR);
							}
						}
						if (metaStatus == META_SUCCESS)
						{
							if (pOutTime != NULL)	
							{
								metaStatus = getInterpolation(
									lowEntry.pts,
									highEntry.pts,
									*pPts, 
									lowEntry.time,
									highEntry.time,
									&outTime);
								if (metaStatus != META_SUCCESS)	
								{
									META_PRINT_1(META_MESSAGE_ERROR,
												"MetaIndexConvertPtsToTimeAndPacket: "
												"getInterpolation for time failed with "
												"status %d", 
												metaStatus);
									META_PRINT_0(META_MESSAGE_ERROR, "LowEntry:");
									printEntry(&lowEntry, META_MESSAGE_ERROR);
									META_PRINT_0(META_MESSAGE_ERROR, "HighEntry:");
									printEntry(&highEntry, META_MESSAGE_ERROR);
									META_PRINT_3(META_MESSAGE_ERROR,
												"MetaIndexConvertPtsToTimeAndPacket: "
												"Original request was to convert *pPts=%s, "
												"startSearchPkt=%s, maxSearchTime=%lu",
												MetaUtlXi64ToHex(*pPts, hex64Buffer),
												MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
												maxSearchTime);
									META_PRINT_0(META_MESSAGE_ERROR,
												"MetaIndexConvertPtsToTimeAndPacket: "
												"Started search from entry: ");
									printEntry(&tempEntry, META_MESSAGE_ERROR);
								}		
							}
						}
					}
				}
			}
		}
	}
	else
	{
		/* We currently only support searching backwards */
		META_PRINT_0(META_MESSAGE_ERROR,
					"MetaIndexConvertPtsToTimeAndPacket: isSearchForward = "
					"XFALSE is not currently supported");

		metaStatus = META_FAIL_INVALID_PARAM;
	}

	if (ptsFound == XTRUE)
	{
		/* The desired packet/time is in the highEntry */
		outTime = highEntry.time;
		outPacketNum = highEntry.packetNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_2(moduleDebug,
					"MetaIndexConvertPtsToTimeAndPacket: time=%s, packetNumber=%s",
					MetaUtlXi64ToHex(outTime, hex64Buffer),
					MetaUtlXi64ToHex(outPacketNum, hex64Buffer2));	

		if (pOutTime != NULL)
		{
			*pOutTime = outTime;
		}
		if (pOutPacketNumber!= NULL)
		{
			*pOutPacketNumber = outPacketNum;
		}
	}
	else
	{
		if(metaStatus == META_FAILURE)
		{
			META_PRINT_5(META_MESSAGE_ERROR,
						"MetaIndexConvertPtsToTimeAndPacket: "
						"returned status %d, con=%#x, Original request was to convert "
						"*pPts=%s, startSearchPkt=%s, maxSearchTime=%lu",
						metaStatus,
						playConHandle,
						MetaUtlXi64ToHex(*pPts, hex64Buffer),
						MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
						maxSearchTime);
			META_PRINT_0(META_MESSAGE_ERROR,
						"MetaIndexConvertPtsToTimeAndPacket: "
						"Started search from entry: ");
			printEntry(&tempEntry, META_MESSAGE_ERROR);
		}
		else
		{
			META_PRINT_5(META_MESSAGE_WARN,
						"MetaIndexConvertPtsToTimeAndPacket: "
						"returned status %d, con=%#x, *pPts=%s, "
						"startSearchPkt=%s, maxSearchTime=%lu",
						metaStatus,
						playConHandle,
						MetaUtlXi64ToHex(*pPts, hex64Buffer),
						MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
						maxSearchTime);
		}
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaIndexGetEntryByTimeType	(META_CONTEXT			playConHandle,
										 META_TIME				time,
										 META_ENTRY_TYPE        type,
    									 META_ENTRY			   *pEntry)
{  
	META_STATUS				status;
	META_STATUS				statusNext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	CONTENT_INDEX_DESC		scanDscs[2];
	PLAY_CONTEXT_INFO	    playConInfo;
	META_INDEX_TYPE         indexType;


	XI64SetLong(&pEntry->time,	 0, 0);
	XI64SetLong(&pEntry->packetNum, 0, 0);
	pEntry->type		= META_ENTRY_TYPE_UNDEFINED;
	pEntry->frameLength = 0;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
		fix of CQ62972 - 
		The bug:
		drivers call this function in MPEG2, with 
		META_ENTRY_TYPE = META_ENTRY_TYPE_APOINT | META_ENTRY_TYPE_IFRAME where
		there are no such entries. So we searched over the whole file and not found.
		The fix:
		If all entries are time base (i.e MPEG2) just return pReturnedCount = 0
	*/
	if (!isEntryTypeSuitable(pMasterContext->typeAllEnts, type))
	{
		META_PRINT_3(META_MESSAGE_DEBUG, "MetaIndexGetEntryByTimeType: "
			"was called in MPEG2 just return! playConHandle=%#x,"
			" type=%d, typeAllEnts=%d",
			playConHandle,
			type,
			pMasterContext->typeAllEnts);

		return(releaseContext(
						playConInfo.masterConHandle, 
						META_FAIL_INDEX_ENTRY_NOT_FOUND));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm return an error code.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INDEX_ENTRY_NOT_FOUND));
	}

	/* If we got here we must have a valid "Last Recorded Entry". */

	/*
	  Now find the Entries bracketing the given time
	 */
	memcpy(&scanDscs, &pPlayContext->lastPlayDsc, sizeof(scanDscs));
	if ((status = getEntriesByTime(playConHandle,
								   pMasterContext,
								   time,
								   scanDscs,
								   &pLowPlayDsc,
								   &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/* 
	  If the given time equals or greater than the last entry's time, start 
	  searching from the last entry 
	*/
	if(XI64GE(&time, &pHighPlayDsc->indexEntry.time))
	{
		(*pLowPlayDsc) = (*pHighPlayDsc);
	}

	/* Converting the given entry type to index type */
	indexType = (META_INDEX_TYPE)type;

	/*
	  Move backwards until the Lower Entry is of a suitable type or until we
	  reach the cut point or the first availabe entry.
	 */
	status = getPreviousEntryByType(playConHandle, pMasterContext, pLowPlayDsc, indexType);
	/* if an error occured */
	if(   status != META_SUCCESS
	   && status != META_FAIL_INDEX_ENTRY_NOT_FOUND)
	{
		return(releaseContext(playConInfo.masterConHandle, status));	
	}

	/*
	  Move forward until the Higher Entry is of a suitable type and 
	  equal or after the cut point, or until we reach the last Entry.
	 */
	statusNext = getNextEntryByType(pPlayContext, pMasterContext, pHighPlayDsc, indexType);
	/* if an error occured */
	if(   statusNext != META_SUCCESS
	   && statusNext != META_FAIL_INDEX_ENTRY_NOT_FOUND)
	{
		return(releaseContext(playConInfo.masterConHandle, statusNext));	
	}

	/* 
	  An entry was found before or equal to the given time and after or 
	  equal to the cut point
	*/
	if(status == META_SUCCESS)
	{
		pEntry->packetNum	=	pLowPlayDsc->indexEntry.offset;
		pEntry->time		=	pLowPlayDsc->indexEntry.time;
		pEntry->frameLength =	pLowPlayDsc->indexEntry.frameLength;
		pEntry->type		=	(META_ENTRY_TYPE)pLowPlayDsc->indexEntry.type;
        pEntry->pts			=	pLowPlayDsc->indexEntry.pts;

		/* updating pPlayContext->lastPlayDsc */
		if(pHighPlayDsc->entryNumber != pLowPlayDsc->entryNumber + 1) 
		{
			/* if pLowPlayDsc points to the last entry */
			if(pLowPlayDsc->entryNumber == pMasterContext->numEntries)
			{
				pPlayContext->lastPlayDsc[0].entryNumber = pLowPlayDsc->entryNumber - 1;
				if ((status = readPlaybackEntry(playConHandle,
												pMasterContext,
												pPlayContext->lastPlayDsc[0].entryNumber,
												META_INDEX_TYPE_ANY,
												&pPlayContext->lastPlayDsc[0].indexEntry)) != META_SUCCESS)
				{
					return(releaseContext(playConInfo.masterConHandle, status));
				}
				pPlayContext->lastPlayDsc[1] = *pLowPlayDsc;
			}
			else
			{
				pPlayContext->lastPlayDsc[0] = *pLowPlayDsc;
				pPlayContext->lastPlayDsc[1].entryNumber = pLowPlayDsc->entryNumber + 1;
				if ((status = readPlaybackEntry(playConHandle,
												pMasterContext,
												pPlayContext->lastPlayDsc[1].entryNumber,
												META_INDEX_TYPE_ANY,
												&pPlayContext->lastPlayDsc[1].indexEntry)) != META_SUCCESS)
				{
					return(releaseContext(playConInfo.masterConHandle, status));
				}
			}
		}
		else
		{
			pPlayContext->lastPlayDsc[0] = (*pLowPlayDsc);
			pPlayContext->lastPlayDsc[1] = (*pHighPlayDsc);
		}

		/* if the given time is before the first entry */
		if (!XI64GE(&time, &pMasterContext->firstAvailEnt.indexEntry.time))
		{
			status = META_WARN_BEFORE_BEGIN;
		}
		/* if the given time is after the last suitable entry */
		else if (   XI64GR(&time, &pMasterContext->lastRecordEnt.time)
				 || (   statusNext == META_FAIL_INDEX_ENTRY_NOT_FOUND
				     && XI64GR(&time, &pLowPlayDsc->indexEntry.time))
			)
		{
			status = META_WARN_AFTER_END;
		}
	}
	/* 
	  status == META_FAIL_INDEX_ENTRY_NOT_FOUND
	  An entry was NOT found before or equal to the given time
	*/
	else
	{
		/*
		  If no entry was found after the given time return the status
		 */
		if(statusNext != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, statusNext));
		}

		/* An entry was found after the given time */
		pEntry->packetNum	=	pHighPlayDsc->indexEntry.offset;
		pEntry->time		=	pHighPlayDsc->indexEntry.time;
		pEntry->frameLength =	pHighPlayDsc->indexEntry.frameLength;
		pEntry->type		=	(META_ENTRY_TYPE)pHighPlayDsc->indexEntry.type;
        pEntry->pts			=	pHighPlayDsc->indexEntry.pts;

		/* 
		  Updating (if needed) pLowPlayDsc to be one before the high so
		  they will be adjacent. It should be noted that pHighPlayDsc will
		  never point to the first entry because of getEntriesByTime.
		*/
		if(pLowPlayDsc->entryNumber != pHighPlayDsc->entryNumber - 1) 
		{
			pLowPlayDsc->entryNumber = pHighPlayDsc->entryNumber - 1;
			if ((status = readPlaybackEntry(playConHandle,
											pMasterContext,
											pLowPlayDsc->entryNumber,
											META_INDEX_TYPE_ANY,
											&pLowPlayDsc->indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
		/* Updating pPlayContext->lastPlayDsc to point at the correct position */
		pPlayContext->lastPlayDsc[0] = (*pLowPlayDsc);
		pPlayContext->lastPlayDsc[1] = (*pHighPlayDsc);
		
		status = META_WARN_BEFORE_BEGIN;
	}

	return(releaseContext(playConInfo.masterConHandle, status));
}

/*===========================================================================*/
META_STATUS MetaIndexCheckIfAllTimeBase	(META_CONTEXT		playConHandle,
										 XBOOL				*pbNotAllTimeBase)
{
	META_STATUS				status;
	META_STATUS				returnStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	XBOOL					bSemAcquired;
		
	
	bSemAcquired = XFALSE;
	
	/*
	  Get the Play Context Info, returning failure on error.
	*/
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	*/
	if (status == META_SUCCESS)
	{
		status = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}

	if (status == META_SUCCESS)
	{
		bSemAcquired = XTRUE;

		if (pMasterContext->typeAllEnts == META_ENTRY_TYPE_UNDEFINED)
		{
			status = checkIfAllTimeBaseAndSetTypeAllEnts(
									playConHandle, 
									pMasterContext);
		}

		if (status == META_SUCCESS)
		{
			if (pMasterContext->typeAllEnts == META_ENTRY_TYPE_TIME)
			{
				*pbNotAllTimeBase = XFALSE;
			}
			else
			{
				*pbNotAllTimeBase = XTRUE;
			}
		}
	}

	if (bSemAcquired == XTRUE)
	{
		returnStatus = releaseContext(playConInfo.masterConHandle, status);
	}
	else
	{
		returnStatus = status;
	}

	return(returnStatus);
}

/*===========================================================================*/
META_STATUS MetaIndexGetRecordedEntryTypes (META_CONTEXT		playConHandle,
											META_ENTRY_TYPE		*pEntryTypeMask)
{
	META_STATUS				metaStatus;
	INDEX_MASTER_CONTEXT	*pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	XBOOL					bSemAcquired;

	*pEntryTypeMask = META_ENTRY_TYPE_UNDEFINED;
	bSemAcquired = XFALSE;

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}
	
	if (metaStatus == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		metaStatus = getRecordedEntryTypes (playConHandle, pMasterContext, pEntryTypeMask);
		
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_2(META_MESSAGE_ERROR,
						"getRecordedEntryTypes failed, playConHandle=%#x, metaStatus=%s",
						playConHandle,
						MetaUtlStatusToString(metaStatus));
		}
	}

	if (bSemAcquired == XTRUE)
	{
		/*	Release the semaphore, returning failed status (if any).	*/
		metaStatus = releaseContext(playConInfo.masterConHandle, metaStatus);
	}

	META_PRINT_3(
			moduleDebug,
			"Returns: playConHandle=%#x, metaStatus=%s, pEntryTypeMask=%#x",
			playConHandle,
			MetaUtlStatusToString(metaStatus),
			*pEntryTypeMask);

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaIndexInitTypeAllEnts (
							META_CONTEXT				playConHandle,
							META_ENTRY_TYPE				typeAllEnts)
{
	META_STATUS				status;
	META_STATUS				returnStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	XBOOL					bSemAcquired;
	
	bSemAcquired = XFALSE;

	/*
	  Get the Play Context Info, returning failure on error.
	*/
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	*/
	if (status == META_SUCCESS)
	{
		status = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}

	if (status == META_SUCCESS)
	{
		bSemAcquired = XTRUE;
		/*
			In case of two playbacks, typeAllEnts field should already 
			be initialized, so no need to go through the file again.
			If not - initialize it.
		*/
		if (pMasterContext->typeAllEnts == META_ENTRY_TYPE_UNDEFINED)
		{
			pMasterContext->typeAllEnts = typeAllEnts;

			if (pMasterContext->typeAllEnts == META_ENTRY_TYPE_UNDEFINED)
			{
				/*	In case of old recordings, where the encoding type was not 
					saved, call a heuristic code to determine if all entries
					Are time base or not.
					DTV is not supported!
				*/
				status = checkIfAllTimeBaseAndSetTypeAllEnts (
											playConHandle, 
											pMasterContext);
			}
		}
	}

	if (bSemAcquired == XTRUE)
	{
		returnStatus = releaseContext(playConInfo.masterConHandle, status);
	}
	else
	{
		returnStatus = status;
	}

	return(returnStatus);

}

/*===========================================================================*/
META_STATUS MetaIndexGetOffsetByMaster(META_CONTEXT			masterConHandle,
									   META_TIME				time,
									   META_PACKET_NUM	   *pOffset)
{
	META_STATUS				status;
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}
	status = MetaIndexGetOffset(masterConInfo.playConHandle, time, pOffset);
	
	if (( status != META_SUCCESS) 
		&& (status != META_WARN_AFTER_END) 
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}
	
	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaIndexGetOffset	(META_CONTEXT			playConHandle,
								 META_TIME				time,
								 META_PACKET_NUM	   *pOffset)
{
	META_STATUS				status;
	META_STATUS				endStatus;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	PLAY_CONTEXT_INFO	    playConInfo;
	XI64					zero64;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buff;
	META_HEX64				hex64Buff2;
#endif

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/* 
	  fail on need to update variables for client (or invalid) playbacks 
	*/
	if ((playConInfo.playType != META_PLAYBACK_STANDALONE) &&
		(playConInfo.playType != META_PLAYBACK_SERVER))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexGetOffset: called on Context=%#x playback type=%d!",
					  playConHandle,
					  playConInfo.playType);
		return(META_FAIL_NO_CLIENT_SUPPORT);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, just return
	  an offset of 0.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		XI64SetLong(pOffset, 0, 0);
		XI64SetLong(&zero64, 0, 0);
		if (XI64GR(&time, &zero64))
		{
			return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END));
		}
		else
		{
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
		}
	}

	/*
	  If the caller specified InvalidUI64 and we have a valid "Last Recorded
	  Entry", return its offset.
	 */
	/*	if ((time == META_MAX_TIME) &&
		(pMasterContext->lastRecordEnt.time > 0)) */
    if ((MetaUtlTestInvalidUI64(&time)) &&
		!XI64Equal0(&pMasterContext->lastRecordEnt.time))
	{
		*pOffset = pMasterContext->lastRecordEnt.offset;
		return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END));
	}

	/*
	  The caller specified a time before the First Available Entry
	 */
	if (!XI64GE(&time, &pMasterContext->firstAvailEnt.indexEntry.time))
	{
		/* 
		  If the Index File starts at (0,0) just interpolate between (0,0) and the first Entry.
		 */
		if (XI64Equal0(&pMasterContext->cutPointPacketNum))
		{
			status = getInterpolation(pMasterContext->cutPointPacketNum,
									  pMasterContext->firstAvailEnt.indexEntry.time, 
									  time, 
									  pMasterContext->cutPointPacketNum, 
									  pMasterContext->firstAvailEnt.indexEntry.offset, 
									  pOffset);
			return(releaseContext(playConInfo.masterConHandle, status));
		}
		/* 
		  ELSE , return the Cut Point. The cut point is not 0 so its packet number
		  is greater than pContext->firstAvailEnt. And thus the requested time 
		  is before the cut point.
		*/
		*pOffset = pMasterContext->cutPointPacketNum;
		return(releaseContext(playConInfo.masterConHandle, META_WARN_BEFORE_BEGIN));
	}

	/*
	  Now find the Entries bracketing the offset.
	 */
	if ((status = getEntriesByTime(playConHandle, 
								   pMasterContext,
								   time,
								   pPlayContext->lastPlayDsc,
								   &pLowPlayDsc,
								   &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If the specified time is greater than that of the Highest one, return
	  the offset of the Highest.
	 */
	if (XI64GE(&time, &pHighPlayDsc->indexEntry.time))
	{
		*pOffset = pHighPlayDsc->indexEntry.offset;
		
		if (XI64GR(&time, &pHighPlayDsc->indexEntry.time)) 
		{
			META_PRINT_2  (
				moduleDebug, 
				"MetaIndexGetOffset: time(=%s) > HighPlayDscTime(=%s)",
				MetaUtlXi64ToHex(time, hex64Buff),
				MetaUtlXi64ToHex(pHighPlayDsc->indexEntry.time, hex64Buff2));

			status = META_WARN_AFTER_END;
		}
	}
	/*
	  If the specified time is less than or equal to that of the Lowest one,
	  return the offset of the Lowest.
	 */
	else if (XI64GE(&pLowPlayDsc->indexEntry.time, &time))
	{
		*pOffset = pLowPlayDsc->indexEntry.offset;
		
		if (XI64GR(&pLowPlayDsc->indexEntry.time, &time))
		{
			status = META_WARN_BEFORE_BEGIN;
		}
	}
	/*
	  Otherwise, the specified time must be between the Lowest and Highest
	  ones, so interpolate between the 2.
	 */
	else
	{
		/*
          In case of chop&saved event, the times of pLowPlayDsc and
		  pHighPlayDsc are related to the cut point that was at the time of
		  the chop&save and not to the beginning of the recording.
		  If pLowPlayDsc is before the cut point and its time is 0 then we
		  cannot use the regular interpulation. Instead we interpolate between
		  the cut point and pHighPlayDsc.
		 */
		XI64SetLong(&zero64, 0, 0);
		if (XI64GR(&pMasterContext->indexTimeBase, &zero64) &&
		   !XI64GE(&pLowPlayDsc->indexEntry.offset, &pMasterContext->cutPointPacketNum)  &&
            XI64Equal0(&pLowPlayDsc->indexEntry.time))
		{
			if ((status = getInterpolation(zero64,
										   pHighPlayDsc->indexEntry.time,
										   time,
										   pMasterContext->cutPointPacketNum,
										   pHighPlayDsc->indexEntry.offset,
										   pOffset)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}

		}
		else
		{
		if ((status = getInterpolation(pLowPlayDsc->indexEntry.time, 
									   pHighPlayDsc->indexEntry.time, 
									   time, 
									   pLowPlayDsc->indexEntry.offset, 
									   pHighPlayDsc->indexEntry.offset, 
									   pOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
	}
	}

	/*
	  If the position is before the most recent Cut Point, use that Cut Point.
	 */
	if (!XI64GE(pOffset, &pMasterContext->cutPointPacketNum))
	{
		*pOffset = pMasterContext->cutPointPacketNum;
		status		= META_WARN_BEFORE_BEGIN;
	}

	/*
		If release context succeed, return one of the two warnings "before begin" or
		"after end", otherwise return the releaseContext returned value.
		The two warnings will notify the caller that the returned time doesn't 
		match the offset it gave.
	 */
	if ((endStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS)) == META_SUCCESS )
	{
		endStatus = status;
	}

	return(endStatus);	
}

/*===========================================================================*/
META_STATUS MetaIndexCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_STATUS				status;
	META_STATUS				successStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	XUCHAR					msbBuffer[200];
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Return error if the Cut Point is before the previous one.  Otherwise, set
	  the new one.
	 */
	if (!XI64GE(&packetNumber, &pMasterContext->cutPointPacketNum))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "MetaIndexCutRecordStart: Cut Point %s, previous %s!",
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM));
	}
	pMasterContext->cutPointPacketNum	= packetNumber;

	/*
	  If there haven't been any entries since the last Cut, no files have to be
	  cut now.
	 */
	if (pMasterContext->firstPostCutEnt.entryNumber  > pMasterContext->numEntries)
	{
		META_PRINT_2  (moduleDebug, "MetaIndexCutRecordStart(con=%#x, pkt=%s): No entries since last Cut.",
					  masterConHandle,
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer));
		successStatus = META_STATUS_FILES_NOT_CUT;
	}

	/*
	  If there have been entries since the last Cut, but the new Cut Point is
	  before them, no files have to be cut.
	 */
	else if (XI64GE(&pMasterContext->firstPostCutEnt.indexEntry.offset, &packetNumber))
	{
		META_PRINT_3  (moduleDebug, "MetaIndexCutRecStart(con=%#x,pkt=%s): <= post-cut %s.",
					  masterConHandle,
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
		successStatus = META_STATUS_FILES_NOT_CUT;
	}

	/*
	  If the new Cut Point is after the first entry since the last Cut, we'll
	  Cut the Index File.  Flush the Context's Index data and cut the buffer.
	 */
	else
	{
		if ((status = MetaIndexFlushRecord(masterConHandle)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		if ((status = MetaCutBuffer(masterConHandle, META_INDEX_FILE, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		if (pMasterContext->firstPostCutEnt.entryNumber > META_BASE_HANDLE)
		{
			pMasterContext->firstAvailEnt = pMasterContext->firstPostCutEnt;
		}
		pMasterContext->firstPostCutEnt.entryNumber = pMasterContext->numEntries + 1;
		META_PRINT_3  (moduleDebug, "MetaIndexCutRecStart: new firstAvail %u: tim=%s,pkt=%s.",
					  pMasterContext->firstAvailEnt.entryNumber,
					  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
		successStatus = META_SUCCESS;
	}

	/*
	  Write the updated Context Descriptor, in MSB format, to the Descriptors
	  File.
	 */
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "MetaIndexCutRecordStart: Descriptor MSB error!");
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaWriteRecordBuffer(masterConHandle, 
										META_DESC_FILE, 
										msbBuffer, 
										RecContextMsbLen, 
										pMasterContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	return(releaseContext(masterConHandle, successStatus));
}

/*===========================================================================*/
META_STATUS MetaIndexFlushRecord	(META_CONTEXT			masterConHandle)
{

	return(MetaFlushRecordBuffer(masterConHandle, META_INDEX_FILE));
}

/*===========================================================================*/
META_STATUS MetaIndexCloseRecord	(META_CONTEXT		masterConHandle)
{
	META_STATUS				status;
    META_STATUS             tempStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO	    masterConInfo;
    XBOOL                   isBufferAllocated = XFALSE;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	META_PRINT_3  (moduleDebug, "MetaIndexCloseRecord: %u entries; last time=%s, pkt=%s.",
				  pMasterContext->numEntries,
                  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));

	/*
       Check if there are allocated Record resources for the context.
    */
    if ((tempStatus = MetaBufIsRecordBufferAllocated(masterConHandle, META_INDEX_FILE, &isBufferAllocated)) != META_SUCCESS)
	{
        /*
          Even though we failed during the call to "MetaBufIsRecordBufferAllocated"
          This is important that we try to close any open resources of the record Buffer,
          as we do not want to leave open files behind.
          We will try and close these resources, but we will not pay attention to its
          return value, as we already have a critical failure on our hands.
        */
        MetaCloseRecordBuffer(masterConHandle, META_INDEX_FILE);
        /*
          We failed during the call to "MetaBufIsRecordBufferAllocated", and we want to
          return this first error.
        */
        status = tempStatus;
        META_PRINT_1  (META_MESSAGE_DEBUG, "MetaIndexCloseRecord: MetaBufIsRecordBufferAllocated returned status %d!", status);
    }
    else if ((tempStatus == META_SUCCESS) && (isBufferAllocated == XTRUE))
    {
        /*
          A buffer was allocated for this recording,
          Try and close this Record Buffer
        */
		status = MetaCloseRecordBuffer(masterConHandle, META_INDEX_FILE);
	}

	/*
	  Close the (minimal) Play Buffer.
	 */
    if ((tempStatus = MetaClosePlayBuffer(masterConInfo.playConHandle, META_INDEX_FILE)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Clear the Play Context handle so that no more operations will be performed 
	  in it.
	 */
	pPlayContext->playConHandle = META_NULL_HANDLE;

	/*
	  If there is no active playback (playbackCounter is 1 because of the MPB) 
	  clear the Master Context handle so that no more operations will be 
	  performed in it.
	 */
	if(   (masterConInfo.contextModes & META_RECORD_MODE)
	   && masterConInfo.playbackCounter == 1)
	{
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, status));
}

/*===========================================================================*/
META_STATUS MetaIndexClosePlay	(META_CONTEXT			playConHandle)
{
	META_STATUS				status;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Closing the play buffer
	 */
	status = MetaClosePlayBuffer(playConHandle, META_INDEX_FILE);

	/*
	  Clear the Play Context handle so that no more operations will be performed 
	  in it.
	 */
	pPlayContext->playConHandle = META_NULL_HANDLE;

	/*
	  If there is no active playbacks and record clear the Master Context handle 
	  so that no more operations will be performed in it.
	 */
	if(   !(masterConInfo.contextModes & META_RECORD_MODE)
	   && masterConInfo.playbackCounter == 1)
	{
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}
	return(releaseContext(playConInfo.masterConHandle, status));
}

/*===========================================================================*/
META_STATUS MetaIndexGetRecordInitialPktAndTime	(META_CONTEXT		masterConHandle,
												 META_PACKET_NUM	*pOffset,
												 META_TIME			*pTime)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if (pOffset != NULL)
	{
		*pOffset	= pMasterContext->recordInitial.offset;
	}
	if (pTime != NULL)
	{
		*pTime	= pMasterContext->recordInitial.time;
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexWasFirstEntryRecordedAfterStart(
								META_CONTEXT	masterConHandle,
								XBOOL			*bFirstEntryWasRecorded)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	Get the Master Context and acquiring the semaphore, returning failure on error.
	*/
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	*bFirstEntryWasRecorded = pMasterContext->bFirstEntryWasRecorded;

	META_PRINT_2(
			moduleDebug, 
			"MetaIndexWasFirstEntryRecordedAfterStart: con=%#x, bFirstEntryWasRecorded=%s",
			pMasterContext->masterConHandle,
			(*bFirstEntryWasRecorded == XTRUE)?"XTRUE":"XFALSE");

	return(releaseContext(masterConHandle, META_SUCCESS));
}

/*===========================================================================*/
META_STATUS MetaIndexDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_STATUS    status;

	status = META_SUCCESS;

	status = MetaBufDeleteBuffer(directoryHandle,
								 META_INDEX_FILE);

	if(status != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_ERROR,
					  "Error in MetaIndexDeleteFiles(dir=%d): "
					  "MetaBufDeleteBuffer(META_INDEX_FILE) "
					  "returned status=%d",
					  directoryHandle,
					  status);
	}

	return(status);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * readContextDesc -- read Master Context Descriptor from its file
 *
 * This function reads in the Context Descriptor from the beginning of an Index
 * File, at the start of Append or Playback.
 *
 * The function initializes the Context Descriptor and reads header information
 * from the beginning of the Index File.  The format of this information must
 * match that read by MetaIndexOpenRecord above!
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		descFileOffset		where to read data from Descriptors or Index File
 *		descFileEnd			end of Descriptors File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pMasterContext			initialized from file, including the following:
 *			masterConHandle
 *			descMsbOff
 *
 ******************************************************************************/
static META_STATUS readContextDesc	(META_CONTEXT			playConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 INDEX_MASTER_CONTEXT  *pMasterContext)
{
	META_STATUS				status;
	XUCHAR					msbBuffer[500];
	META_CONTEXT_FILE		contextDescFile;
	META_FILE_OFF			readOffset;
	META_FILE_OFF			bufferReadLen;
	META_BUFFER_OFF			readLength;
	unsigned int			descHeadLen;
	XLONG					tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	PLAY_CONTEXT_INFO		playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  First determine whether the Context Descriptor is in the Index File or the
	  Descriptors File.  Then read in more than enough data to include the
	  Context Descriptor.
	 */
	if (XI64Equal0(&descFileOffset))
	{
		contextDescFile = META_INDEX_FILE;
	}
	else
	{
		contextDescFile = META_DESC_FILE;
	}

	/*
	  Now window what we can from start of the Context Descriptor MSB.
	 */
    XI64SetLong(&readOffset, 0, 1);
	XI64Add(&readOffset, &readOffset, &descFileOffset);
	if ((status = MetaWindowPlayBuffer(playConHandle, contextDescFile, descFileOffset, readOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Now read as much as we can from start of the Context Descriptor MSB.
	 */
	XI64Sub(&bufferReadLen, &descFileEnd, &descFileOffset);
	XI64GetLong(&bufferReadLen, &tmpHigh, &readLength);
	if (tmpHigh != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ind readContextDesc(con=%#x): descFileOffset=%s, descFileEnd=%s!",
					  MetaUtlXi64ToHex(descFileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(descFileEnd, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}
	if (readLength > sizeof(msbBuffer))
	{
		readLength = sizeof(msbBuffer);
	}
	if (readLength < 1)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ind readContextDesc: File length %u too small!",
					  readLength);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}
	if ((status = MetaReadPlayBuffer(playConHandle, contextDescFile, msbBuffer, readLength, descFileOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Initialize the Context Descriptor, and get its MSB Header.
	 */
	memset(pMasterContext, 0, sizeof(*pMasterContext));
	descHeadLen = msbBuffer[0];
	if (readLength <= descHeadLen)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ind readContextDesc: Read length %u, Descriptor MSB Head length %u!",
					  readLength,
					  descHeadLen);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	/*
	  Now convert the Context Descriptor from MSB format, and check for invalid
	  fields.
	 */
	if ((status = MetaUtlMsbToStruct(&msbBuffer[descHeadLen + 1],
									 &msbBuffer[1],
									 descHeadLen,
									 pMasterContext,
									 contextFieldDescs)) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ind readContextDesc: Context Descriptor MSB error!");
		return(status);
	}
	if (pMasterContext->descVersion < MIN_DESC_VER)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ind readContextDesc: context %#x has Descriptors Version %u!",
					  playConInfo.masterConHandle,
					  pMasterContext->descVersion);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	pMasterContext->masterConHandle = playConInfo.masterConHandle;

	/*
	  Save the offset of the Descriptor MSB, in case we append.
	 */
	XI64SetLong(&pMasterContext->descMsbOff, 0, ((XULONG)descHeadLen + 1U));
	XI64Add(&pMasterContext->descMsbOff, &pMasterContext->descMsbOff, &descFileOffset);

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * setContextEntries -- 
 *
 * This function sets various entry-related information in the Context
 * Descriptor, after it has been read in and the Index Play Buffer has been
 * set up.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		baseOffset			Index File base offset
 *		endOffset			Index File end offset
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pMasterContext			the following fields have been set:
 *			numEntries
 *			firstAvailEnt
 *			lastRecordEnt
 *			firstPostCutEnt
 *
 ******************************************************************************/
static META_STATUS setContextEntries	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_FILE_OFF			baseOffset,
										 META_FILE_OFF			endOffset)
{
	META_STATUS				status;
	XI64					numEntries64;
	XI64	                entryMsbLen64;
	XLONG					xi64High;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	/*
	  Check the end-of-buffer offset and use it to compute the number of entries.
	 */
	if (!XI64GE(&endOffset, &pMasterContext->firstEntryOff))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ind setContextEntries: File length %s too small for First Entry offset %s!",
					  MetaUtlXi64ToHex(endOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstEntryOff, hex64Buffer2));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}
	XI64Sub(&numEntries64, &endOffset, &pMasterContext->firstEntryOff);
	XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pMasterContext->numEntries);
	if (xi64High != 0)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "setContextEntries: Invalid number of entries %s!",
					  MetaUtlXi64ToHex(numEntries64, hex64Buffer));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	/*
	  Set firstAvailEnt to the first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, ((XULONG)pMasterContext->entryMsbLen - 1U));
	XI64Add(&numEntries64, &numEntries64, &baseOffset);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pMasterContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "setContextEntries: Invalid base offset %s!",
					  MetaUtlXi64ToHex(baseOffset, hex64Buffer));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}
	pMasterContext->firstAvailEnt.entryNumber += META_BASE_HANDLE;

	/*
	  Get the First and Last Recorded Entries, and return to the caller.
	 */
	if ((status = readPlaybackEntry(playConHandle,
									pMasterContext, 
									pMasterContext->firstAvailEnt.entryNumber, 
									META_INDEX_TYPE_ANY,
									&pMasterContext->firstAvailEnt.indexEntry)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = readPlaybackEntry(playConHandle,
									pMasterContext, 
									pMasterContext->numEntries, 
									META_INDEX_TYPE_ANY,
									&pMasterContext->lastRecordEnt)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the first entry since the last Cut, if any.
	 */
	if (   (pMasterContext->firstPostCutEnt.entryNumber != META_NULL_HANDLE)
		&& (pMasterContext->firstPostCutEnt.entryNumber <= pMasterContext->numEntries))
	{
		if ((status = readPlaybackEntry(playConHandle,
										pMasterContext, 
										pMasterContext->firstPostCutEnt.entryNumber, 
										META_INDEX_TYPE_ANY,
										&pMasterContext->firstPostCutEnt.indexEntry)) != META_SUCCESS)
		{
			return(status);
		}
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 *  -- truncateLastEntryIfNeeded
 *
 * Fix to CQ453920.
 * Truncate the last entry if it is smaller than the first as can happen
 * because of the RASP bug when getting the last time and packet and
 * because the MDI didn't filter this event and has stored it.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		bShouldAllocRecBuf	whether this is playback and a record buffer
 *							should be allocated in order to truncate
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pMasterContext			the following fields may have been set:
 *			numEntries
 *			lastRecordEnt
 *
 ******************************************************************************/
static META_STATUS truncateLastEntryIfNeeded	(
										META_CONTEXT		   playConHandle,
										INDEX_MASTER_CONTEXT  *pMasterContext,
										XBOOL				   bShouldAllocRecBuf)
{
	META_STATUS				status;
	META_STATUS				tmpStatus;
	XI64					numEntries64;
	XI64	                entryMsbLen64;
	META_FILE_OFF			appendOffset;
	XBOOL					bShouldTruncate;
	XBOOL					bBufferAllocated;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
#endif

	bShouldTruncate		= XFALSE;
	bBufferAllocated	= XFALSE;
	status				= META_SUCCESS;

	if (	(XI64GR(&pMasterContext->firstAvailEnt.indexEntry.offset,
				   &pMasterContext->lastRecordEnt.offset))
		||  (XI64GR(&pMasterContext->firstAvailEnt.indexEntry.time,
				   &pMasterContext->lastRecordEnt.time))
	   )
	{
		bShouldTruncate = XTRUE;

		if (--pMasterContext->numEntries > 0)
		{
			status = readPlaybackEntry( playConHandle, 
										pMasterContext, 
										pMasterContext->numEntries, 
										META_INDEX_TYPE_ANY,
										&pMasterContext->lastRecordEnt);
		}

		/* we only remove one entry */
		if (status == META_SUCCESS)	
		{
			if(	   (XI64GR(&pMasterContext->firstAvailEnt.indexEntry.offset,
						   &pMasterContext->lastRecordEnt.offset))
				|| (XI64GR(&pMasterContext->firstAvailEnt.indexEntry.time,
						   &pMasterContext->lastRecordEnt.time))
			  )
			{
				META_PRINT_5  (
				META_MESSAGE_FATAL, 
				"truncateLastEntryIfNeeded: con=%#x last entry is still smaller"
				" than first entry last's pkt=%s time=%s first's pkt=%s time=%s.",
				pMasterContext->masterConHandle,
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer2),
				MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer3),
				MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer4));

				status = META_FAILURE;
			}
		}
	}

	if (   (status == META_SUCCESS)	
		&& (bShouldTruncate == XTRUE)	
	   )
	{
		/*
		  Truncate the Index File at the correct point.
		 */
		XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
		XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
		XI64Mul(&appendOffset, &numEntries64, &entryMsbLen64);
		XI64Add(&appendOffset, &pMasterContext->firstEntryOff, &appendOffset);

		if (bShouldAllocRecBuf == XTRUE)
		{
			/*
			  We must have record buffer allocated since otherwise the checks
			  in meta_buf will fail when we try to truncate and since we need
			  file handle with write permission.
			*/
			META_PRINT_1  (
				moduleDebug, 
				"truncateLastEntryIfNeeded: con=%#x allocating record buffer for truncate",
				pMasterContext->masterConHandle);

			/*
				setting the buffer to 1536, since it must be bigger than segment (512),
				otherwise there will be pfoblem with the window.
			*/
			status = MetaOpenRecordBuffer(
									pMasterContext->masterConHandle,
									META_INDEX_FILE, 
									1536,
									XTRUE,
									NULL, 
									NULL);
			
			if (status != META_SUCCESS)
			{
				META_PRINT_0  (
					META_MESSAGE_FATAL, 
					"truncateLastEntryIfNeeded: con=%#x error opening record buffer");
			}
			else
			{
				bBufferAllocated = XTRUE;
			}
		}

		if (status == META_SUCCESS)
		{
			status = MetaTruncateRecordBuffer(pMasterContext->masterConHandle, 
											  META_INDEX_FILE, 
											  appendOffset);
			if (status != META_SUCCESS)
			{
				META_PRINT_0  (
					META_MESSAGE_FATAL, 
					"truncateLastEntryIfNeeded: con=%#x error truncating file");
			}
		}

		if (   (bShouldAllocRecBuf == XTRUE)
			&& (bBufferAllocated == XTRUE)
		   )
		{
			tmpStatus = MetaCloseRecordBuffer(pMasterContext->masterConHandle,
											  META_INDEX_FILE);

			if (tmpStatus != META_SUCCESS)
			{
				META_PRINT_0  (
					META_MESSAGE_FATAL, 
					"truncateLastEntryIfNeeded: con=%#x error closing record buffer");

				status = tmpStatus;
			}
		}

		if (status == META_SUCCESS)
		{
			META_PRINT_6  (
			moduleDebug, 
			"truncateLastEntryIfNeeded: con=%#x numEntries = %u after truncating"
			" last entry, new last's pkt=%s time=%s first's pkt=%s time=%s.",
			pMasterContext->masterConHandle,
			pMasterContext->numEntries,
			MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer),
			MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer2),
			MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer3),
			MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer4));
		}
	}

	return(status);
}

/******************************************************************************
 *
 * recordEntry -- records a Content Index Entry
 *
 * This function stores an entry in a Context's Content Index, using the
 * parameters supplied by the caller.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		pIndexEntry			-> Entry to be recorded
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Entry stored,
 *						failure status if not
 *		pMasterContext
 *			numEntries			updated
 *			lastRecordEnt		set to pIndexEntry
 *			firstAvailEnt		if wasn't set, set to pIndexEntry
 *			firstPostCutEnt		if wasn't set, set to pIndexEntry
 *
 ******************************************************************************/
static META_STATUS recordEntry	(INDEX_MASTER_CONTEXT	   *pMasterContext,
								 const META_INDEX_ENTRY	   *pIndexEntry)
{
	META_STATUS				status;
	CONTENT_INDEX_DESC	   *pPlayDsc;
	XUCHAR					msbBuffer[100];
	META_FILE_OFF			entryOffset;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO	    masterConInfo;
	INDEX_PLAY_CONTEXT	   *pPlayContext;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Convert the Entry to MSB format and store it.
	 */
	if ((status = MetaUtlStructToMsb(pIndexEntry,
									 entryFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "recordEntry: Entry MSB error!");
		return(status);
	}
	MetaUtlSetInvalidUI64(&entryOffset);
	if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle, 
										META_INDEX_FILE, 
										msbBuffer, 
										pMasterContext->entryMsbLen, 
										entryOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Make this the most recent Entry, adjusting its time.
	 */
	pMasterContext->lastRecordEnt = *pIndexEntry;
	if (XI64GE(&pMasterContext->lastRecordEnt.time, &pMasterContext->indexTimeBase))
	{
		XI64Sub(&pMasterContext->lastRecordEnt.time, &pMasterContext->lastRecordEnt.time, &pMasterContext->indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->lastRecordEnt.time, 0, 0);
	}

	if(pMasterContext->bFirstEntryWasRecorded == XFALSE)
	{
		pMasterContext->bFirstEntryWasRecorded = XTRUE;
		META_PRINT_0  (moduleDebug, 
					   "recordEntry: First entry was recorded, "
					   "bFirstEntryWasRecorded is set to XTRUE");
	}

	/*
	  Updating the number of entries in the Context.  If this is one of the
	  first, use it to initialize a recent Playback Descriptor.
	 */
	pMasterContext->numEntries++;
	if (pMasterContext->numEntries <= NUM_DESC_PLAYBACK_ENTRIES)
	{
		pPlayDsc				= &pPlayContext->lastPlayDsc[pMasterContext->numEntries-1];
		pPlayDsc->entryNumber	= pMasterContext->numEntries;
		pPlayDsc->indexEntry	= pMasterContext->lastRecordEnt;
	}

	/*
	  If this is the first Entry at all and/or since the last Cut, save it.
	 */
	if (pMasterContext->firstAvailEnt.entryNumber == META_NULL_HANDLE)
	{
		pMasterContext->firstAvailEnt.entryNumber	= pMasterContext->numEntries;
		pMasterContext->firstAvailEnt.indexEntry	= pMasterContext->lastRecordEnt;
	}
	if (pMasterContext->firstPostCutEnt.entryNumber == pMasterContext->numEntries)
	{
		pMasterContext->firstPostCutEnt.indexEntry	= pMasterContext->lastRecordEnt;
		META_PRINT_3  (moduleDebug, "recordEntry: First Post ent %u: time=%s, pkt=%s.",
					  pMasterContext->firstPostCutEnt.entryNumber,
					  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	}

	return(META_SUCCESS);
}

static META_STATUS getFirstAvailEntry(META_CONTEXT		    playConHandle,
									  META_INDEX_ENTRY	   *pIndexEntry)
{
	META_STATUS				metaStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	}

	if(metaStatus == META_SUCCESS)
	{
		if (pIndexEntry != NULL)
		{
			metaStatus = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											pMasterContext->firstAvailEnt.entryNumber, 
											META_INDEX_TYPE_ANY,
											pIndexEntry);
		}
		else
		{
			metaStatus = META_FAILURE;
		}
	}

	return(releaseContext(playConInfo.masterConHandle, metaStatus));
}

/******************************************************************************
 *
 * getEntriesByOffset -- get Index Entries for a specified offset
 *
 * This function returns Descriptors for the Index File Entries that occur
 * immediately before and after a specified packet number.
 * If the specified packet number is after the last entry then the two last
 * entries will be returned.
 * If the specified packet number is before the first entry then the two first
 * entries will be returned.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		offset				packet number within the Content
 *		descsBuffer			2 consecutive Entries
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		descsBuffer		the overlapping entries
 *		ppBeforeEntry		-> Entry before or equal the time, if META_SUCCESS
 *							and the given offset is in the content
 *		ppAfterEntry		-> Entry after the time, if META_SUCCESS
 *							and the given offset is in the content
 *
 ******************************************************************************/
static META_STATUS getEntriesByOffset	(META_CONTEXT		    playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_PACKET_NUM		offset,
										 CONTENT_INDEX_DESC		descsBuffer[2],
										 CONTENT_INDEX_DESC	  **ppBeforeEntry,
										 CONTENT_INDEX_DESC	  **ppAfterEntry)
{
	META_STATUS					metaStatus;
	CONTENT_INDEX_DESC		   *pLowDesc;
	CONTENT_INDEX_DESC		   *pHighDesc;
   	XI64						lowEntryNum64;
	META_INDEX_ENTRY		    lowEntry;
	XI64						highEntryNum64;
	META_INDEX_ENTRY		    highEntry;
	XI64						temp64;
	XLONG						tmpLong;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	XBOOL						isCloseEnough;
	int							negativeResCounter;
#ifdef META_INVALID_INDEX_PFR
	int 						invalidEntriesCounter;
#endif

	if (descsBuffer[0].entryNumber < descsBuffer[1].entryNumber)
	{
	    pLowDesc	= &descsBuffer[0];
	    pHighDesc	= &descsBuffer[1];
	}
	else
	{
	    pLowDesc	= &descsBuffer[1];
	    pHighDesc	= &descsBuffer[0];
	}

	/*
	  Check whether the target offset is very far from the supplied Entries.
	  If the target is far from the supplied Entries, so we'll interpolate to find
	  the approximate new entry number.
	*/
	XI64SetLong(&temp64, 0, OFFSET_MARGIN);
	
	if (isFar(&pLowDesc->indexEntry.offset, &offset, &temp64) == XTRUE)
	{
	    XI64SetLong(&lowEntryNum64, 0, pMasterContext->firstAvailEnt.entryNumber);
	    XI64SetLong(&highEntryNum64, 0, pMasterContext->numEntries);
	    lowEntry	= pMasterContext->firstAvailEnt.indexEntry;
	    highEntry	= pMasterContext->lastRecordEnt;
	    
	    isCloseEnough = XFALSE;
	    negativeResCounter = 0;
#ifdef META_INVALID_INDEX_PFR
	    invalidEntriesCounter = 0;
#endif
	    while(isCloseEnough == XFALSE)
	    {
		if ((metaStatus = getInterpolation(lowEntry.offset,
						   highEntry.offset,
						   offset, 
						   lowEntryNum64,
						   highEntryNum64,
						   &temp64)) != META_SUCCESS)
		{
		    return(metaStatus);
		}
		
		if (XI64Negative(&temp64))
		{
		    negativeResCounter++;
		    if (negativeResCounter == 1)
		    {
			META_PRINT_2  (moduleDebug, 
				       "getEntriesByOffset: getInterpolation for "
				       "offset %s returned negative number %s, "
				       "resetting to 0!",
				       MetaUtlXi64ToHex(offset, hex64Buffer),
				       MetaUtlXi64ToHex(temp64, hex64Buffer2));
			/* 
			   if the interpolation returned a negative number, it means that the time requested was
			   very low, much much lower than the first recording entry.
			   In this case we will treat it as if interpolation returned 0, and WARN_BEFORE_BEGIN will
			   be returned to the caller.
			   also, if this happens - we will stop interpolating 
			*/
			XI64SetLong(&temp64, 0, 0);
		    }
		    else
		    {
			/*
			  This is the second time we get a negative result with interpolation.
			  If we continue restarting from 0, it will be infinite loop, one reason
			  is that the requested value is far beyond EOF (if it was before BOF, the first time
			  we restarted from 0 would have been sufficient).
			  Thus, in order to avoid infinite loop, reset to the last recorded entry.
			  Another reason is corrupted values.
			*/	
			if (XI64GR(&offset,&pMasterContext->lastRecordEnt.offset))
			{
			    META_PRINT_2(META_MESSAGE_FATAL, 
					 "getEntriesByOffset: getInterpolation for "
					 "offset %s returned negative number %s, - twice! "
					 "Setting offset to lastRecordEnt",
					 MetaUtlXi64ToHex(offset, hex64Buffer),
					 MetaUtlXi64ToHex(temp64, hex64Buffer2));
			    isCloseEnough = XTRUE; /* never set to false */
			    offset = pMasterContext->lastRecordEnt.offset;
			    /* make sure that the limit boundaries will be at the EOF */
			    XI64SetLong(&temp64, 0L, pMasterContext->numEntries-1);
			}
			else
			{	
			    META_PRINT_0(META_MESSAGE_FATAL, 
					 "getEntriesByOffset: getInterpolation "
					 "returned negative value twice");
			    return(META_FAIL_INTERNAL);
			}
		    }
		}

		XI64GetLong(&temp64, &tmpLong, &pLowDesc->entryNumber);
		if (tmpLong != 0)
		{
		    /* if we got here it means that the number was too large and we don't allow it */
		    META_PRINT_2  (META_MESSAGE_FATAL, "getEntriesByOffset: getInterpolation for offset %s returned entry %s!",
				   MetaUtlXi64ToHex(offset, hex64Buffer),
				   MetaUtlXi64ToHex(temp64, hex64Buffer2));
		    return(META_FAIL_INTERNAL);
		}
		if (pLowDesc->entryNumber >= pMasterContext->numEntries)
		{
		    pLowDesc->entryNumber = pMasterContext->numEntries - 1;
		}	
		else
		{
		    if (pLowDesc->entryNumber < pMasterContext->firstAvailEnt.entryNumber)
		    {
			pLowDesc->entryNumber = pMasterContext->firstAvailEnt.entryNumber;
		    }
		}
		if ((metaStatus = readPlaybackEntry(playConHandle,
						    pMasterContext, 
						    pLowDesc->entryNumber, 
						    META_INDEX_TYPE_ANY,
						    &pLowDesc->indexEntry)) != META_SUCCESS)
		{
		    return(metaStatus);
		}
		pHighDesc->entryNumber = pLowDesc->entryNumber + 1;
		if ((metaStatus = readPlaybackEntry(playConHandle,
						    pMasterContext, 
						    pHighDesc->entryNumber, 
						    META_INDEX_TYPE_ANY,
						    &pHighDesc->indexEntry)) != META_SUCCESS)
		{
		    return(metaStatus);
		}

		XI64SetLong(&temp64, 0, OFFSET_MARGIN);

#ifdef META_INVALID_INDEX_PFR
		/*CQ#2398969-tatasky workaround to check invalid index entry in indexer file*/	
		META_PRINT_2(META_MESSAGE_WARN,"pLowDesc->entryNumber= %d; phighDesc->entryNumber= %d\n",pLowDesc->entryNumber,pHighDesc->entryNumber);
		META_PRINT_1(META_MESSAGE_DEBUG,"isoffest negative = %d\n",XI64Negative(&pHighDesc->indexEntry.offset));
		META_PRINT_1(META_MESSAGE_DEBUG,"is time is zero = %d\n",XI64Equal0(&pHighDesc->indexEntry.time));
	
		if ((XI64Equal0(&pHighDesc->indexEntry.time) == XTRUE) && (XI64Negative(&pHighDesc->indexEntry.offset) == XTRUE))
		{	
		    /* invalid offset and time entry found in index file,
		     *  interpolated entry is not getting updated and it will cause infinite loop.
		     *  to avoid the same need to check twice if offset is negative and time value is zero, then return with failuer. 
		     */				
		    invalidEntriesCounter++;
				
		    if (invalidEntriesCounter == 1)
		    {		
			META_PRINT_0  (META_MESSAGE_WARN, "time is zero and offset is negative-once");
		    }
		    else
		    {
			META_PRINT_0  (META_MESSAGE_ERROR, "return with failuer as time is zero and offset is negative-twice");
			return (META_FAILURE);
		    }		
		}
		else if (invalidEntriesCounter > 0)
		{	/* if offset and time are valid then not stuck in infite loop, reset the flag to 0  */
		    invalidEntriesCounter = 0;
		    META_PRINT_0  (META_MESSAGE_WARN, "time is not zero and offset is not negative");
		}
#endif
		/*
		  Check if the entries are close enough to the requested offset, if not,
		  the boundaries that are used for the interpolation are updated
		  such that the next interpolation will be more accurate.
		*/
		if (isFar(&pLowDesc->indexEntry.offset, &offset, &temp64) == XFALSE)
		{
		    isCloseEnough = XTRUE;
		}
		else
		{
		    if (XI64GR(&pLowDesc->indexEntry.offset, &offset))
		    {
			/* If we read the first entry, there is no need to interpolate before that */
			if ( pLowDesc->entryNumber == pMasterContext->firstAvailEnt.entryNumber )
			{
			    isCloseEnough = XTRUE;
			}
			else
			{
			    XI64SetLong(&highEntryNum64, 0, pLowDesc->entryNumber);
			    highEntry   = pLowDesc->indexEntry;
			}
		    }
		    else if (XI64GR(&offset, &pHighDesc->indexEntry.offset))
		    {
			/* If we read the last entry, there is no need to interpolate beyond that */
			if ( pHighDesc->entryNumber == pMasterContext->numEntries )
			{
			    isCloseEnough = XTRUE;
			}
			else
			{
			    XI64SetLong(&lowEntryNum64, 0, pHighDesc->entryNumber);
			    lowEntry    = pHighDesc->indexEntry;
			}
		    }
		    /*
		      If we got here then the distance between two entries was bigger
		      than OFFSET_MARGIN but pLowDesc and pHighDesc overlap the offset
		      so we should not perform more interpolations.
		    */
		    else
		    {
			isCloseEnough = XTRUE;
		    }
		} /* else isFar */
	    } /* while */
	}

	/*
	  Move forward until the Higher Entry is after the specified one,
	  or until we reach the last Entry.
	*/
	while ((XI64GE(&offset, &pHighDesc->indexEntry.offset)) && 
	       (pHighDesc->entryNumber < pMasterContext->numEntries))
	{
	    if ((metaStatus = getIndexEntry(playConHandle, 
					    pMasterContext, 
					    &pLowDesc, 
					    &pHighDesc, 
					    (pHighDesc->entryNumber+1))) != META_SUCCESS)
	    {
		return(metaStatus);
	    }
	}

	/*
	  Move backward until the Lower Entry isn't higher than the specified one,
	  or until we reach the first Entry.
	*/
	while ((XI64GR(&pLowDesc->indexEntry.offset, &offset)) && 
	       (pLowDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber)) 
	{
	    if ((metaStatus = getIndexEntry(playConHandle, 
					    pMasterContext,
					    &pHighDesc, 
					    &pLowDesc, 
					    (pLowDesc->entryNumber-1))) != META_SUCCESS)
	    {
		return(metaStatus);
	    }
	}

	*ppBeforeEntry	= pLowDesc;
	*ppAfterEntry	= pHighDesc;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getEntriesByTime -- get Index Entries for a specified time
 *
 * This function returns Descriptors for the Index File Entries that occur
 * immediately before and after a specified time.
 * If the given time is before the first entry's time then the first pair
 * of entries will be returned. 
 * If the given time is after the last entry's time then the last pair
 * of entries will be returned.
 *
 * INPUTS
 *		playConHandle		-> Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		time				time within the Content
 *		descsBuffer			2 consecutive Entries for improved performance
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		descsBuffer		the overlapping entries
 *		ppBeforeEntry		-> Entry before the time, if META_SUCCESS
 *		ppAfterEntry		-> Entry before the time, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getEntriesByTime	(META_CONTEXT			playConHandle,
								     INDEX_MASTER_CONTEXT  *pMasterContext,
									 META_TIME				time,
									 CONTENT_INDEX_DESC		descsBuffer[2],
									 CONTENT_INDEX_DESC	  **ppBeforeEntry,
									 CONTENT_INDEX_DESC	  **ppAfterEntry)
{
	META_STATUS					status;
	CONTENT_INDEX_DESC		   *pLowDesc;
	CONTENT_INDEX_DESC		   *pHighDesc;
    XI64						lowEntryNum64;
	META_INDEX_ENTRY		    lowEntry;
	XI64						highEntryNum64;
	META_INDEX_ENTRY		    highEntry;
	XI64						temp64;
	XLONG						tmpLong;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	META_INDEX_NUM				searchEntry;
	XBOOL						isCloseEnough;
	int							negativeResCounter;

	/*
	  Find the Lower and Higher of the most recent Playback Index Entries.
	 */
	if (descsBuffer[0].entryNumber < descsBuffer[1].entryNumber)
	{
		pLowDesc	= &descsBuffer[0];
		pHighDesc	= &descsBuffer[1];
	}
	else
	{
		pLowDesc	= &descsBuffer[1];
		pHighDesc	= &descsBuffer[0];
	}

    /*  If we're making a large time jump, interpolate to find the approximate new entry
	    number.  Set pLowDesc and pHighDesc entry numbers to the new area 
	 */
	XI64SetLong(&temp64, 0, TIME_MARGIN);

	if (isFar(&pLowDesc->indexEntry.time, &time, &temp64) == XTRUE)
	{
		XI64SetLong(&lowEntryNum64, 0, pMasterContext->firstAvailEnt.entryNumber);
		lowEntry = pMasterContext->firstAvailEnt.indexEntry;

		XI64SetLong(&highEntryNum64, 0, pMasterContext->numEntries);
		highEntry = pMasterContext->lastRecordEnt;

        isCloseEnough = XFALSE;
		negativeResCounter = 0;
		while(isCloseEnough == XFALSE)
		{
			if ((status = getInterpolation(lowEntry.time,
										   highEntry.time,
										   time,
										   lowEntryNum64,
										   highEntryNum64,
									       &temp64)) != META_SUCCESS)
			{
				return(status);
			}

			if (XI64Negative(&temp64))
			{
				negativeResCounter++;			
				if (negativeResCounter == 1)
				{
					META_PRINT_2  (META_MESSAGE_WARN, 
								   "getEntriesByTime: getInterpolation for "
								   "time %s returned negative number %s, "
								   "resetting to 0!",
					MetaUtlXi64ToHex(time, hex64Buffer),
					MetaUtlXi64ToHex(temp64, hex64Buffer2));
					/* 
						if the interpolation returned a negative number, it means that the time requested was
				very low, much much lower than the first recording entry.
				In this case we will treat it as if interpolation returned 0, and WARN_BEFORE_BEGIN will
				be returned to the caller.
				also, if this happens - we will stop interpolating
				*/
				XI64SetLong(&temp64, 0, 0);
			}
				else
				{
					/*
						This is the second time we get a negative result with interpolation.
						If we continue restarting from 0, it will be infinite loop, one reason
						is that the requested value is far beyond EOF (if it was before BOF, the first time
						we restarted from 0 would have been sufficient).
						Thus, in order to avoid infinite loop, reset to the last recorded entry.
						Another reason is corrupted values (in DBS - corrupted last entry and time)
					*/	
					if (XI64GR(&time,&pMasterContext->lastRecordEnt.time))
					{
						META_PRINT_2(META_MESSAGE_WARN, 
								  "getEntriesByTime: getInterpolation for "
								  "time %s returned negative number %s, - twice! "
								  "Setting time to lastRecordEnt!",
								  MetaUtlXi64ToHex(time, hex64Buffer),
								  MetaUtlXi64ToHex(temp64, hex64Buffer2));
						isCloseEnough = XTRUE; /* never set to false */
						time = pMasterContext->lastRecordEnt.time;
						/* make sure that the limit boundaries will be at the EOF */
						XI64SetLong(&temp64, 0L, pMasterContext->numEntries-1);
					}
					else
					{	
						META_PRINT_0(META_MESSAGE_ERROR, 
									 "getEntriesByTime: getInterpolation "
									 "returned negative value twice");
						return(META_FAIL_INTERNAL);
					}
				}
			}

			XI64GetLong(&temp64, &tmpLong, &searchEntry);
			if (tmpLong != 0)
			{
				/* if we got here it means that the value was extremly large, and we don't allow it */
				META_PRINT_2  (META_MESSAGE_FATAL, "getEntriesByTime: getInterpolation for time %s returned entry %s!",
							  MetaUtlXi64ToHex(time, hex64Buffer),
							  MetaUtlXi64ToHex(temp64, hex64Buffer2));
				return(META_FAIL_INTERNAL);
			}


			if (searchEntry >= pMasterContext->numEntries)
			{
				searchEntry = pMasterContext->numEntries - 1;
			}	
			else
			{
				if (searchEntry < pMasterContext->firstAvailEnt.entryNumber)
				{
					searchEntry = pMasterContext->firstAvailEnt.entryNumber;
				}
			}

			/*
			  Now get the new index entries for pLowDesc and pHighDesc; Need to call getIndexEntry twice to get
			  both of them updated properly; Result: pLowDesc entry = searchEntry; pHighDesc entry = searchEntry+1
			 */
			if ((status = getIndexEntry(playConHandle, 
										pMasterContext,
										&pLowDesc,
										&pHighDesc, 
										searchEntry)) != META_SUCCESS)
			{
				return(status);
			}
     		if ((status = getIndexEntry(playConHandle,
										pMasterContext, 
										&pLowDesc, 
										&pHighDesc, 
										searchEntry+1)) != META_SUCCESS)
			{
				return(status);
			}

			XI64SetLong(&temp64, 0, TIME_MARGIN);

			/*
			  Check if the entries are close enough to the requested time, if not,
			  the boundaries that are used for the interpolation are updated
			  such that the next interpolation will be more accurate.
			*/
			if (isFar(&pLowDesc->indexEntry.time, &time, &temp64) == XFALSE)
			{
				isCloseEnough = XTRUE;
			}
			else
			{
                if (XI64GR(&pLowDesc->indexEntry.time, &time))
                {
                    /* If we read the first entry, there is no need to interpolate before that */
                    if ( pLowDesc->entryNumber == pMasterContext->firstAvailEnt.entryNumber )
                    {
                        isCloseEnough = XTRUE;
                    }
                    else
                    {
                        XI64SetLong(&highEntryNum64, 0, pLowDesc->entryNumber);
                        highEntry   = pLowDesc->indexEntry;
                    }
                }
                else if (XI64GR(&time, &pHighDesc->indexEntry.time))
                {
                    /* If we read the last entry, there is no need to interpolate beyond that */
                    if ( pHighDesc->entryNumber == pMasterContext->numEntries )
                    {
                        isCloseEnough = XTRUE;
                    }
                    else
                    {
                        XI64SetLong(&lowEntryNum64, 0, pHighDesc->entryNumber);
                        lowEntry    = pHighDesc->indexEntry;
                    }
                }
                /*
                    If we got here then the distance between two entries was bigger
                    than TIME_MARGIN but pLowDesc and pHighDesc overlap the time so
                    we should not perform more interpolations.
                */
                else
                {
                    isCloseEnough = XTRUE;
                }
            } /* else isFar */
		} /* while */
    } /* if isFar */
	/*
	  Move forward until the Higher Entry is after the specified one,
	  or until we reach the last Entry.
	 */
	while (   (XI64GE(&time, &pHighDesc->indexEntry.time))
		   && (pHighDesc->entryNumber < pMasterContext->numEntries))
	{
		if ((status = getIndexEntry(playConHandle,
									pMasterContext, 
									&pLowDesc, 
									&pHighDesc, 
									(pHighDesc->entryNumber+1))) != META_SUCCESS)
		{
			return(status);
		}
	}

	/*
	  Move backwards until the Lower Entry isn't higher than the specified one,
	  or until we reach the first Entry.
	 */
	while (   (XI64GR(&pLowDesc->indexEntry.time, &time))
		   && (pLowDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber))
	{
		if ((status = getIndexEntry(playConHandle, 
									pMasterContext, 
									&pHighDesc, 
									&pLowDesc, 
									(pLowDesc->entryNumber-1))) != META_SUCCESS)
		{
			return(status);
		}
	}

	*ppBeforeEntry	= pLowDesc;
	*ppAfterEntry	= pHighDesc;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getNextEntryByType -- get the next entry that corresponds to the given type.
 *
 * The returned entry is after the cut point.
 * If the given start entry corresponds to the given type, it will be returned
 * as the next entry. The search is bounded from above by the number of entries
 * in the context and from below by the cut point.
 *
 * INPUTS
 *		pPlayContext	The index play context
 *		pMasterContext	The index master context
 *		pIndexDesc      A context index descriptor from which the search begins 		
 *      type            The type of the entry 
 *
 * OUTPUTS
 *		returns			META_SUCCESS if an entry was found,
 *                      META_FAIL_INDEX_ENTRY_NOT_FOUND if an entry of a suitable
 *                      type was not found.
 *                      failure status otherwise
 *		pIndexDesc      A context index descriptor that contains the requested
 *                      frame if found (META_SUCCESS was returned), otherwise
 *                      should be ignored (the given value may have been changed)
 *
 ******************************************************************************/
static META_STATUS getNextEntryByType	(INDEX_PLAY_CONTEXT    *pPlayContext,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 CONTENT_INDEX_DESC	    *pIndexDesc,
										 META_INDEX_TYPE        type)
{
	META_STATUS	status;
	CONTENT_INDEX_DESC	   descsBuffer[2];
	CONTENT_INDEX_DESC	  *pLowPlayDsc;
	CONTENT_INDEX_DESC	  *pHighPlayDsc;

	/* 
	  If the given index descriptor is lower than the cut point, set it to
	  an entry after the cut point
	*/
	if(XI64GR(&pMasterContext->cutPointPacketNum, &pIndexDesc->indexEntry.offset))
	{
		memcpy(&descsBuffer, &pPlayContext->lastPlayDsc, sizeof(descsBuffer));
		if ((status = getEntriesByOffset(pPlayContext->playConHandle,
										 pMasterContext,
										 pMasterContext->cutPointPacketNum,
										 descsBuffer,
										 &pLowPlayDsc,
										 &pHighPlayDsc)) != META_SUCCESS)
		{
			return(status);
		}
		/* Start searching from the entry after the cut point */
		(*pIndexDesc) = (*pHighPlayDsc);
	}

	/*
	  Move forward until an entry with the correct type is found 
	  or until we reach the last entry.
	 */
	while (   (pIndexDesc->entryNumber < pMasterContext->numEntries)
		   && (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type)))
	{
		pIndexDesc->entryNumber++;
		if ((status = readPlaybackEntry(pPlayContext->playConHandle,
										pMasterContext,
										pIndexDesc->entryNumber,
										type,
										&pIndexDesc->indexEntry)) != META_SUCCESS)
		{
			return(status);
		}
	}

	/* if no entry of the required type was found return error */
	if(!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type))
	{
		return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getPreviousEntryByType -- get the previous entry that corresponds to the
 *							 given type
 * The returned entry is after the cut point and the first available entry.
 * If the given start entry corresponds to the given type, it will be returned
 * as the previous entry. The search is bounded from below by the first
 * available entry in the context and the cut point.
 *
 * INPUTS
 *		playConHandle	The index play context
 *		pMasterContext	The index master context descriptor
 *		pIndexDesc       A context index descriptor from which the search begins 		
 *      type             The type of the entry 
 *
 * OUTPUTS
 *		returns		 META_SUCCESS if an entry was found,
 *                   META_FAIL_INDEX_ENTRY_NOT_FOUND if an entry of a suitable
 *                   type was not found.
 *                   failure status otherwise
 *		pIndexDesc   A context index descriptor that contains the requested frame
 *					 if found (META_SUCCESS was returned), otherwise should be 
 *                   ignored (the given value may have been changed).		
 *
 ******************************************************************************/
static META_STATUS getPreviousEntryByType	(META_CONTEXT		    playConHandle,
											 INDEX_MASTER_CONTEXT  *pMasterContext,
											 CONTENT_INDEX_DESC	    *pIndexDesc,
											 META_INDEX_TYPE        type)
{
	META_STATUS	status;

	/*
	  Move backward until an entry with the correct type is found,
	  or until we reach the minimal entry.
	 */
	while (   (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type))
		   && (pIndexDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber)
		   && (XI64GR(&pIndexDesc->indexEntry.offset, &pMasterContext->cutPointPacketNum))
		  )
	{
		pIndexDesc->entryNumber--;
		if ((status = readPlaybackEntry(playConHandle,
				                        pMasterContext,
										pIndexDesc->entryNumber,
										type,
										&pIndexDesc->indexEntry)) != META_SUCCESS)
		{
			return(status);
		}
	}

	/* if no entry of the required type was found after the cut point, return error */
	if(   !isEntryTypeSuitable(pIndexDesc->indexEntry.type, type)
	   || XI64GR(&pMasterContext->cutPointPacketNum, &pIndexDesc->indexEntry.offset))
	{
		return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getIndexEntry -- get new Playback Index Entry
 *
 * This function gets a new Playback Content Index Entry, retaining one of the two
 * currently stored in the Context Descriptor.  Store the new descriptor where
 * non-retained one used to be, but swap the pointers so that it will be the
 * retained one the next time that this function is called.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> the master context associated with the play context
 *		ppOldPlayDsc		-> -> Descriptor of Entry that will *not* be retained
 *		ppNewPlayDsc		-> -> Descriptor of Entry that *will* be retained
 *		newPlayDscNum		number of Content Index Entry to be fetched
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppOldPlayDsc		-> -> Descriptor of Entry that was retained
 *		ppNewPlayDsc		-> -> Descriptor of Entry that was fetched
 *
 ******************************************************************************/
static META_STATUS getIndexEntry	(META_CONTEXT			playConHandle,
									 INDEX_MASTER_CONTEXT  *pMasterContext,
									 CONTENT_INDEX_DESC	  **ppOldPlayDsc,
									 CONTENT_INDEX_DESC	  **ppNewPlayDsc,
									 META_INDEX_NUM			newPlayDscNum)
{
	META_STATUS				status;
	CONTENT_INDEX_DESC	   *pNewPlayDsc;

	/*
	  Get a pointer for storing the new Entry, and retain the old one.
	 */
	pNewPlayDsc		= *ppOldPlayDsc;
	*ppOldPlayDsc	= *ppNewPlayDsc;
	*ppNewPlayDsc	= pNewPlayDsc;

	/*
	  Fetch the new Entry into the Context Descriptor.
	 */
	pNewPlayDsc->entryNumber = newPlayDscNum;
	if ((status = readPlaybackEntry(playConHandle, 
									pMasterContext, 
									newPlayDscNum, 
									META_INDEX_TYPE_ANY,
									&pNewPlayDsc->indexEntry)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * checkIfAllTimeBaseAndSetTypeAllEnts -- 
 *		This function is called in case the typeAllEnts field is undefind.
 *		It will set it according to the value returned 
 *		from checkIfAllTimeBaseEntries 
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS checkIfAllTimeBaseAndSetTypeAllEnts (
									META_CONTEXT			playConHandle,
									INDEX_MASTER_CONTEXT	*pMasterContext)
{
	META_STATUS				status;
	META_ENTRY_TYPE			entryTypeMask;


	status = getRecordedEntryTypes (playConHandle, pMasterContext, &entryTypeMask);
	if (status == META_SUCCESS)
	{
		if (entryTypeMask & (META_INDEX_TYPE_IFRAME | META_INDEX_TYPE_APOINT))
		{
			/*	Other type than time base was found. */
			pMasterContext->typeAllEnts = IFRAME_RECORD_ENTRY_TYPES;
		}
		else
		{
			/*	only time based entries were found. */
			pMasterContext->typeAllEnts = META_ENTRY_TYPE_TIME;
		}
		if (entryTypeMask & META_INDEX_TYPE_PTS)
		{
			pMasterContext->typeAllEnts |= META_ENTRY_TYPE_PTS;
		}
	}
	else
	{
		META_PRINT_2(
					META_MESSAGE_FATAL, 
					"checkIfAllTimeBaseAndSetTypeAllEnts: checkIfAllTimeBaseEntries"
					" failed, playConHandle=%#x, status=%d",
					playConHandle,
					status);
	}
	
	return(status);
}

/******************************************************************************
*
* getRecordedEntryTypes -- a heuristic check - sets a bitmask with all the entry
* 							types of the 1st NUM_OF_INDEX_ENTRIES entries in the index file
*
* INPUTS
*		playConHandle		Play Context number
*		pMasterContext		-> Master Context Descriptor
*
* OUTPUTS
*		returns					META_SUCCESS if successful,
*								failure status if an error occurred
*		pEntryTypesMask			Bitmask of the entry types found
*
******************************************************************************/
static META_STATUS getRecordedEntryTypes (
										META_CONTEXT			playConHandle,
										INDEX_MASTER_CONTEXT	*pMasterContext,
										XULONG					*pEntryTypesMask)
{
	META_STATUS				metaStatus;
	META_INDEX_ENTRY		indexEntry;
	META_INDEX_NUM			entryNumber;
	int						i;
	MASTER_CONTEXT_INFO	    masterConInfo;

	metaStatus = META_SUCCESS;
	*pEntryTypesMask = META_INDEX_TYPE_UNDEFINED;
	entryNumber	= pMasterContext->firstAvailEnt.entryNumber;

	/* Get the Master Context Info, returning failure on error. */
	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_1(META_MESSAGE_ERROR, "MetaUtlGetMasterContextInfo failed for masterCon=%#x", pMasterContext->masterConHandle);
	}
	else 
	{
		if (((masterConInfo.contextModes & META_RECORD_MODE) == META_RECORD_MODE)
			&&	(pMasterContext->numEntries == 0u))
		{
			META_PRINT_2(	META_MESSAGE_DEBUG,
							"m.con=0x%lx, p.con=0x%lx. play of active record. no entry was recorded",
							pMasterContext->masterConHandle,
							playConHandle);
		}			
		else
		{
			for (i=0;
				 (		(i < NUM_OF_INDEX_ENTRIES)
					&&	(metaStatus == META_SUCCESS)
					&&	(entryNumber <= pMasterContext->numEntries)
				 );
				i++)
			{
				metaStatus = readPlaybackEntry(playConHandle, 
												pMasterContext, 
												entryNumber, 
												META_INDEX_TYPE_ANY,
												&indexEntry);

				if (metaStatus == META_SUCCESS)
				{
					*pEntryTypesMask |= indexEntry.type;

					entryNumber++;
				}
				else
				{
					META_PRINT_2(
							META_MESSAGE_ERROR,
							"readPlaybackEntry for entry number=%d failed!, status=%s",
							entryNumber,
							MetaUtlStatusToString(metaStatus));
				}
			}
			entryNumber--;
		}
	}

	META_PRINT_4(
		moduleDebug,
		"*pEntryTypesMask=%#x, entryNumber=%d, numEntries=%d, metaStatus=%s",
		*pEntryTypesMask,
		entryNumber,
		pMasterContext->numEntries,
		MetaUtlStatusToString(metaStatus));

	return(metaStatus);
}

/******************************************************************************
 *
 * readPlaybackEntry -- read in a Playback Index Entry
 *
 * This function reads the requested playback index entry.
 * 
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		indexNum			number of Content Index Entry to be fetched
 *		type				the requested type
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pIndexEntry		-> Entry that was fetched
 *						If the type of the playback index entry is not the 
 *						requested type, only the type field is initialized.
 *
 ******************************************************************************/
static META_STATUS readPlaybackEntry	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_INDEX_NUM			indexNum,
										 META_INDEX_TYPE        type,
										 META_INDEX_ENTRY	   *pIndexEntry)
{
	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	META_FILE_OFF			indexOffset;
	XI64					temp64;
	XI64					entryMsbLen64;

	/*
	  Compute the offset of the Entry within the file, and read it in.
	  indexOffset = pMasterContext->firstEntryOff + 
	                ((indexNum - 1) * pMasterContext->entryMsbLen); 
	*/
	XI64SetLong(&indexOffset, 0, indexNum-1);
	XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
	XI64Mul(&indexOffset, &indexOffset, &entryMsbLen64);
	XI64Add(&indexOffset, &pMasterContext->firstEntryOff, &indexOffset);

	XI64Add(&temp64, &indexOffset, &entryMsbLen64);
	if ((status = MetaWindowPlayBuffer(playConHandle, 
									   META_INDEX_FILE, 
									   indexOffset, 
									   temp64)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaReadPlayBuffer(playConHandle, 
									 META_INDEX_FILE, 
									 msbBuffer, 
									 pMasterContext->entryMsbLen, 
									 indexOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/* The new fields are initialized with default values for backward compatibility,
	   In case no value is stored in the files, the default values are assumed. 
	   The assumption is that all previous recording were time based.
	*/
	pIndexEntry->type = META_INDEX_TYPE_DEFAULT;
	pIndexEntry->frameLength = 0;

	/*
      If a specific type was requested, getting only the type of the entry,
	  only in case we have a valid offset
    */
	if (   (type != META_INDEX_TYPE_ANY)
		&& (pMasterContext->typeOffset != INVALID_OFFSET))
	{
		/*
		  Convert the Entry Type from MSB format, passing it back to the caller.
		 */
		if ((status = MetaUtlMsbToStruct(msbBuffer + pMasterContext->typeOffset,
										 &RecEntryTypeMsbHead[1],
										 RecEntryTypeMsbHead[0],
										 pIndexEntry,
										 entryTypeFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "meta_ind readPlaybackEntry: Entry Type MSB error!");
			return(status);
		}
	}

	/* 
	  If the type is requested type or the type doesn't matter or we have no 
	  valid offset, read the whole entry.
	*/
	if (   (type == META_INDEX_TYPE_ANY)
		|| (pIndexEntry->type & type)
		|| (pMasterContext->typeOffset == INVALID_OFFSET))
	{
		/*
		  Convert the Entry from MSB format, passing it back to the caller.
		  Report the time offset from the Index Base.
		 */
		if ((status = MetaUtlMsbToStruct(msbBuffer,
										 &pMasterContext->entryMsbHead[1],
										 pMasterContext->entryMsbHead[0],
										 pIndexEntry,
										 entryFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_0  (META_MESSAGE_FATAL, "meta_ind readPlaybackEntry: Entry MSB error!");
			return(status);
		}
		if (XI64GE(&pIndexEntry->time, &pMasterContext->indexTimeBase))
		{
			XI64Sub(&pIndexEntry->time, &pIndexEntry->time, &pMasterContext->indexTimeBase);
		}
		else
		{
			XI64SetLong(&pIndexEntry->time, 0, 0);
		}
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getInterpolation -- performs an interpolation algorithm between 2 endpoints
 *
 * This function performs an interpolation algorithm to obtain a result yDes
 * where points (xBeg, yBeg), (xDes, yDes), (xEnd, yEnd) are all on a linear
 * line.
 *
 * INPUTS
 *		xBeg				start value for 'x'
 *		xEnd			    end value for 'x'
 *		xDes			    desired value of 'x' between xBeg and xEnd 
 *		yBeg				start value for 'y'
 *		yEnd				end value for 'y'
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		yDes			-> desired interpolated value for 'y' between yBeg and yEnd
 *
 ******************************************************************************/
static META_STATUS getInterpolation (XI64		xBeg,
									 XI64		xEnd,
									 XI64		xDes,
									 XI64		yBeg,
									 XI64		yEnd, 
							         XI64	   *yDes)
{
	XI64				temp64;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
#endif	
	
	/* 
	  Interpolation algorithm to get desired result 'yDes'
	  Given: xBeg = beginning value of x,  yBeg = beginning value of y
	         xDes = desired value of x,    yDes = desired interpolated value of y,
	         xEnd = end value of x,        yEnd = end value of y

                  (xDes - xBeg)     (xEnd - xBeg)   
	  Therefore: -------------  =  -------------   
			      (yDes - yBeg)     (yEnd - yBeg)

                                     (xDes - xBeg) * (yEnd - yBeg)
      So the desired result yDes =   -----------------------------  + yBeg
		                                     (xEnd - xBeg)
	 */
	XI64Sub(yDes, &xDes, &xBeg);
	XI64Sub(&temp64, &yEnd, &yBeg);
	XI64Mul(yDes, yDes, &temp64);
	XI64Sub(&temp64, &xEnd, &xBeg);

	if (XI64Equal0(&temp64))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "getInterpolation: Division by zero- xBeg=%s, xEnd=%s",
					  MetaUtlXi64ToHex(xBeg, hex64Buffer),
					  MetaUtlXi64ToHex(xEnd, hex64Buffer2));
		META_PRINT_3  (META_MESSAGE_FATAL, "getInterpolation: xDes=%s, yBeg=%s, yEnd=%s",
					  MetaUtlXi64ToHex(xDes, hex64Buffer),
					  MetaUtlXi64ToHex(yBeg, hex64Buffer2),
					  MetaUtlXi64ToHex(yEnd, hex64Buffer3));
		return(META_FAIL_INTERNAL);
	}
	XI64Div(yDes, yDes, &temp64);
	XI64Add(yDes, yDes, &yBeg);

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * isFar -- returns true if the distance between the given two numbers is
 *			greater than the given distance
 *
 * INPUTS
 *		pNum1				the first number
 *		pNum2				the second number
 *		pMinDist			    the minimal distance
 *
 * OUTPUTS
 *		returns			XTRUE if the distance between num1 and num2 is greater
 *						than minDist, otherwise returns XFALSE
 *
 ******************************************************************************/
static XBOOL isFar(XI64 *pNum1,
				   XI64 *pNum2,
				   XI64 *pMinDist)
{
	XI64 distance;

	if (XI64GE(pNum1, pNum2))
	{
		XI64Sub(&distance, pNum1, pNum2);
	}
	else
	{
		XI64Sub(&distance, pNum2, pNum1);
	}

	if (XI64GR(&distance, pMinDist))
	{
		return(XTRUE);
	}

	return(XFALSE);
}

/******************************************************************************
 *
 * getMasterContext -- get pointer to a Master Context
 *
 * This function returns a pointer to a Master Context Descriptor, after 
 * checking that the Master Context Handle is valid. 
 * It also acquires the Master Context semaphore, to prevent multiple simultaneous 
 * access to the Context.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppMasterContext		-> Context Master Descriptor if successful
 *		semaphore			acquired if META_SUCCESS,
 *							otherwise not
 *
 ******************************************************************************/
static META_STATUS getMasterContext	(META_CONTEXT			masterConHandle,
									 INDEX_MASTER_CONTEXT **ppMasterContext)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Master Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}
	*ppMasterContext = &IndexMasterContext[contextOff];

	return(MetaUtlAcquireContextSem(masterConHandle));
}

/******************************************************************************
 *
 * getPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to a Play Context Descriptor, after 
 * checking that the Play Context Handle is valid. 
 * It MAY also acquire the Descriptor semaphore, to prevent multiple simultaneous 
 * access to the Context.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		masterConHandle		Master Context number, if not META_NULL_HANDLE the 
 *							Descriptor semaphore is acquired
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppPlayContext		-> Context Play Descriptor if successful
 *		semaphore			acquired if META_SUCCESS and masterConHandle is valid,
 *							otherwise not
 *
 ******************************************************************************/
static META_STATUS getPlayContext	(META_CONTEXT			playConHandle,
									 META_CONTEXT			masterConHandle,
									 INDEX_PLAY_CONTEXT	  **ppPlayContext)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Play Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((status = MetaUtlGetPlayContextOffset(playConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}
	*ppPlayContext = &IndexPlayContext[contextOff];

	if(masterConHandle != META_NULL_HANDLE)
	{
		return(MetaUtlAcquireContextSem(masterConHandle));
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * releaseContext -- release the Context
 *
 * This function releases the semaphore controlling access to the Context.
 * It returns a status based on that before the function was called, for use in
 * returning to the caller's caller.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		statusSoFar			return status, before semaphore release
 *
 * OUTPUTS
 *		returns			statusSoFar, if it isn't META_SUCCESS;
 *						otherwise, status of semaphore release
 *
 ******************************************************************************/
static META_STATUS releaseContext	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar)
{
	META_STATUS				status;

	status = MetaUtlReleaseContextSem(masterConHandle);

	if (statusSoFar != META_SUCCESS)
	{
		/*
		  Just making sure that error status will be printed. 
		  META_STATUS_FILES_NOT_CUT, META_WARN_AFTER_END, META_WARN_BEFORE_BEGIN
		  are not errors.
		 */
		if(   (statusSoFar != META_STATUS_FILES_NOT_CUT)
		   && (statusSoFar != META_WARN_AFTER_END)
		   && (statusSoFar != META_WARN_BEFORE_BEGIN))
		{
			META_PRINT_1  (META_MESSAGE_WARN, "meta_ind releaseContext: statusSoFar %u!",
						  statusSoFar);
		}
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
}

/******************************************************************************/
/** @brief prints an entry
*
*/
/******************************************************************************/
void printEntry(META_ENTRY			*pEntryToPrint,
				META_MESSAGE_LEVEL	msgLevel)
{
#ifdef META_NON_DEBUG
	UNUSED_ARGUMENT(pEntryToPrint);
	UNUSED_ARGUMENT(msgLevel);
#else
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;

	META_PRINT_5(msgLevel,
			"Pkt=%s, Time=%s, PTS=%s, type=%#x, len=%d.",
			MetaUtlXi64ToHex(pEntryToPrint->packetNum, hex64Buffer),
			MetaUtlXi64ToHex(pEntryToPrint->time, hex64Buffer2),
			MetaUtlXi64ToHex(pEntryToPrint->pts,hex64Buffer3),
			pEntryToPrint->type,
			pEntryToPrint->frameLength);
#endif

}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaIndexPlayContextStat	(META_CONTEXT		playConHandle,
										 int				fullStat)
{
	META_STATUS				status;
	PLAY_CONTEXT_INFO		playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_2  (moduleDebug, "Index: P.Con %#x, M.Con %#x.",
				  playConHandle,
				  playConInfo.masterConHandle);

	return(MetaIndexRecordContextStat(playConInfo.masterConHandle, fullStat));
}

/*===========================================================================*/
META_STATUS MetaIndexRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(fullStat);

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	META_PRINT_4  (moduleDebug, "Index: M.Con %u, Version %u, %u ents, offset %s.",
				  masterConHandle,
				  pMasterContext->descVersion,
				  pMasterContext->numEntries,
				  MetaUtlXi64ToHex(pMasterContext->firstEntryOff, hex64Buffer));
	META_PRINT_2  (moduleDebug, "       initial Record time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));
	META_PRINT_2  (moduleDebug, "       last Record    time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
	META_PRINT_2  (moduleDebug, "       last Event     time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
	META_PRINT_1  (moduleDebug, "       target Event   time=%s",
				  MetaUtlXi64ToHex(pMasterContext->targetAccessPoint, hex64Buffer));
	META_PRINT_2  (moduleDebug, "       Desc MSB off %s; last Cut at %s",
				  MetaUtlXi64ToHex(pMasterContext->descMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
	META_PRINT_1  (moduleDebug, "       Index Time Base = %s",
				  MetaUtlXi64ToHex(pMasterContext->indexTimeBase, hex64Buffer));
	META_PRINT_3  (moduleDebug, "       First Available %u: time=%s, packet=%s",
				  pMasterContext->firstAvailEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
	META_PRINT_3  (moduleDebug, "       First Post-Cut  %u: time=%s, packet=%s",
				  pMasterContext->firstPostCutEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	META_PRINT_1  (moduleDebug, "       Minimal Play Context Con %u",
				  masterConInfo.playConHandle);
		
	return(releaseContext(masterConHandle, META_SUCCESS));
}


