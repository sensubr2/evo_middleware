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

#define FILE_NAME			"$Workfile: Meta_ind.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include <string.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_buf.h"
#include "meta_ind.h"
#include "meta_sup.h"


#define DESCRIPTORS_VER			5	/* current Indexing Structures Version */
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
*/

#define OFFSET_MARGIN				10000
#define TIME_MARGIN					10000

/*
	requestedTypes is a bit mask of types. The macro returns true if the given type
	(i.e. checkedType) corresponds to any of the requested types (i.e. requestedTypes).
*/
#define isEntryTypeSuitable(checkedType, requestedTypes) (checkedType & requestedTypes) 

	                                         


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
	META_INDEX_TYPE_ANY         = 0xffff /* any type, type is a bit mask so
										    all the bits are 1		          */
};

/* 
  META_INDEX_TYPE should receive only the values defined in the above enum.
  META_INDEX_TYPE_ANY should be updated if the type of META_INDEX_TYPE is 
  changed.
 */
typedef XUSHORT META_INDEX_TYPE; 

typedef struct
{
	META_TIME			time;		/* Time of the index					*/
	META_PACKET_NUM		offset;		/* Offset within content				*/
	META_INDEX_TYPE		type;		/* the type of the index entry			*/
	XULONG				frameLength;/* the length of the frame in packets	*/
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
	FIELD_ENTRY_LENGTH
};

typedef XUCHAR				ENTRY_MSB_HEAD[32];

typedef struct
{
	META_INDEX_ENTRY		indexEntry;			/* Content Index Entry */
	META_INDEX_NUM			entryNumber;		/* number in array (from 1) */
} CONTENT_INDEX_DESC;

typedef struct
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
	META_TRANSPORT_STREAM_TYPE	transportStreamType;		/* transport stream type */
	META_ENCODING_STREAM_TYPE	videoEncodingStreamType;	/* encoding stream type */
} INDEX_MASTER_CONTEXT;

typedef struct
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
	/*
	  expEntryType is used to prevent Playback by Old versions that don't
	  support the META_INDEX_ENTRY used to record here, as described below in
	  MetaIndexOpenRecord.
	 */
	FIELD_CONTEXT_EXP_ENTRY = STRUCT_FIELD_OPT0_BASE,
	FIELD_CONTEXT_TRANSPORT_TYPE,
	FIELD_CONTEXT_VIDOE_ENCODING_TYPE,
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

static META_STATUS recordEntry	(INDEX_MASTER_CONTEXT	   *pMasterContext,
								 const META_INDEX_ENTRY	   *pIndexEntry);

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

static META_STATUS readPlaybackEntry	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_INDEX_NUM			indexNum,
										 META_INDEX_ENTRY	   *pIndexEntry);

static META_STATUS getInterpolation		(XI64		xBeg,
										 XI64		xEnd,
										 XI64		xDes,
										 XI64		yBeg,
										 XI64		yEnd, 
										 XI64	   *yDes);

static META_STATUS getMasterContext	(META_CONTEXT			masterConHandle,
									 INDEX_MASTER_CONTEXT **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT			playConHandle,
									 META_CONTEXT			masterConHandle,
									 INDEX_PLAY_CONTEXT	  **ppPlayContext);

static META_STATUS releaseContext	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar);

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			directoryHandle);


/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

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
	{FIELD_CONTEXT_TRANSPORT_TYPE,		sizeof(IndexMasterContext[0].transportStreamType),		offsetof(INDEX_MASTER_CONTEXT, transportStreamType)},
	{FIELD_CONTEXT_VIDOE_ENCODING_TYPE,	sizeof(IndexMasterContext[0].videoEncodingStreamType),	offsetof(INDEX_MASTER_CONTEXT, videoEncodingStreamType)},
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
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecEntryMsbLen;
static ENTRY_MSB_HEAD				RecEntryMsbHead;

static META_TIME				AccessPointInterval;

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaIndexInit -- module initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within the module.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pDescLength			-> length of data that will be written to
 *							Descriptors file by MetaIndexOpenRecord
 *
 ******************************************************************************/

META_STATUS MetaIndexInit	(unsigned int		   *pDescLength)
{
	META_STATUS				status;
	int						i;
	unsigned int			headLen;

	MetaUtlPrintf(moduleDebug, helloString);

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexInit: Descriptor Head MSB error!");
		return(status);
	}
	RecContextMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(entryFieldDescs,
										 &RecEntryMsbHead[1],
										 (sizeof(RecEntryMsbHead) - 1),
										 &headLen,
										 &RecEntryMsbLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexInit: Entry Head MSB error!");
		return(status);
	}
	RecEntryMsbHead[0] = (XUCHAR) headLen;

#ifndef META_BUILD_HN_CLIENT
	if ((status = MetaRegAppRecordNotify(startRecordNotify, NULL)) != META_SUCCESS)
	{
		return(status);
	}
#endif
	/*
	  Return the length of the data that we'll write to the Descriptors File.
	 */
	*pDescLength = (unsigned int) RecContextMsbHead[0] + RecContextMsbLen + 1;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaIndexOpenRecord -- open Content Index for Recording
 *
 * This function starts a new Content Index for a program that is about to be
 * recorded.
 *
 * The function initializes the Master Context Descriptor and writes header 
 * information at the beginning of the Descriptors File.  The format of this 
 * information must match that read by readContextDesc below!
 *
 * INPUTS
 *		masterConHandle		Context number
 *		descFileOffset		where to write data into Descriptors File
 *		bufferEntries		max Index Entries in buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Content Index created,
 *						failure status if not
 *		Context Descriptor	fields have been initialized:
 *			descVersion
 *			entryMsbLen
 *			firstEntryOff
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexOpenRecord: Descriptor MSB error!");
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
	MetaUtlPrintf(moduleDebug, "MetaIndexOpenRecord(con=%x, entries=%u): buffer width %u.",
				  masterConHandle,
				  bufferEntries,
				  bufferWidth);
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaOpenPlayBuffer(masterConInfo.playConHandle, META_INDEX_FILE, 0, NULL, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);
	
	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaIndexOpenAppend -- open Content Index for Appending to a Recording
 *
 * This function opens an existing Content Index for a program that is about to
 * be appended to.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		descFileOffset		where to read data from Descriptors File
 *		descFileEnd			end of Descriptors File
 *		bufferEntries		max Index Entries in Record buffer,
 *							or 0 if no Entries will be added
 *		initialPacketNum	number of packets in existing program to be appended
 *							to
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Content Index opened,
 *						failure status if not
 *
 ******************************************************************************/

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
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	XI64					numEntries64;
	XI64					entryMsbLen64;
	MASTER_CONTEXT_INFO	    masterConInfo;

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
		MetaUtlPrintf(moduleDebug, "MetaIndexOpenAppend(con=%x, entries=%u): buffer width %u.",
					  masterConHandle,
					  bufferEntries,
					  bufferWidth);
		if ((status = MetaOpenRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, NULL, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
	}

	/*
	  Open a Play Buffer, of minimal size, to allow entries to be read 
	  efficiently.
	 */
	if ((status = MetaOpenPlayBuffer(masterConInfo.playConHandle, 
									 META_INDEX_FILE, 
									 0, 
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexOpenAppend: Context %u has Descriptors Version %u!",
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
	MetaUtlPrintf(moduleDebug, "MetaIndexOpenAppend: retain %u entries; last's time=%s, pkt=%s.",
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
	MetaUtlPrintf(moduleDebug, "MetaIndexOpenAppend: initial time %s, packet %s.",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);
	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaIndexOpenPlay -- open a Content Index for Playback
 *
 * This function opens an existing Content Index for a program that is about to
 * be played, or allows an already open Index to be read.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		descFileOffset		where to read data from Index File (if zero)
 *							or Descriptors File (if non-zero)
 *		descFileEnd			end of Descriptors File
 *		bufferEntries		max Index Entries in buffer
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Content Index opened,
 *						failure status if not
 *
 ******************************************************************************/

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
	MetaUtlPrintf(moduleDebug, "MetaIndexOpenPlay(con=%x, entries=%u) using buffer width %u.",
				  playConHandle,
				  bufferEntries,
				  bufferWidth);

	if ((status = MetaOpenPlayBuffer(playConHandle, 
									 META_INDEX_FILE, 
									 bufferWidth, 
									 &baseOffset, 
									 &endOffset)) != META_SUCCESS)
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
											&pPlayDsc->indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaIndexDivideRecord -- Divides a Recording's Index File in two
 *
 * This function is called when a Metadata Context open for recording is divided
 * in two, splitting off its beginning into a new Context.  The function splits
 * the Index File as required, setting up a new Content Index.
 *
 * INPUTS
 *		srcMstrConHandle		currently recording Context
 *		dstMstrConHandle		new recording Context
 *		descFileOffset			The offset within the descriptors file of the 
 *								index context
 *		sourcePacket			position, within srcMstrConHandle, of the Divide
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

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
	META_PACKET_NUM				packetNum;
	META_TIME					indexTimeBase;
	META_FILE_OFF				sourceOffset;
	META_FILE_OFF				sourceBase;
	XI64						entryMsbLen64;
	XI64						numEntries64;
	XLONG						xi64High;
	unsigned int				headLen;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Context %u has Descriptors Version %u!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Source start %s before Cut Point %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM));
	}
	if (XI64GE(&sourcePacket, &pSrcMstrContext->lastRecordEnt.offset))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Source start %s not before recording end %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->lastRecordEnt.offset, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM));
	}

	/*
	  Check that we have at least 2 Entries in srcMstrConHandle.
	 */
	if (pSrcMstrContext->numEntries < 2)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Only %u entries in source Index File!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Descriptor MSB error!");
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
	if ((metaStatus = MetaOpenPlayBuffer(dstMstrConInfo.playConHandle, META_INDEX_FILE, 0, NULL, NULL)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	/*
	  Cut the Source Context at the Divide Point, setting firstAvailEnt to the
	  first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, (pDstMstrContext->entryMsbLen - 1));
	XI64Add(&numEntries64, &numEntries64, &sourceBase);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pSrcMstrContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Invalid Source base offset %s!",
					  MetaUtlXi64ToHex(sourceBase, hex64Buffer));
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_FAILURE)));
	}
	pSrcMstrContext->cutPointPacketNum = sourcePacket;
	pSrcMstrContext->firstAvailEnt.entryNumber += META_BASE_HANDLE;
	if ((metaStatus = readPlaybackEntry(pSrcPlayContext->playConHandle, 
										pSrcMstrContext, 
										pSrcMstrContext->firstAvailEnt.entryNumber, 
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexDivideRecord: Descriptor MSB error!");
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
	  Copy the overlapping Entries to the Destination, adjusting for Index Time
	  Base.
	 */
	XI64Add(&pLowScanDsc->indexEntry.time, &pLowScanDsc->indexEntry.time, &pSrcMstrContext->indexTimeBase);
	if ((metaStatus = recordEntry(pDstMstrContext, &pLowScanDsc->indexEntry)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	XI64Add(&pHighScanDsc->indexEntry.time, &pHighScanDsc->indexEntry.time, &pSrcMstrContext->indexTimeBase);
	if ((metaStatus = recordEntry(pDstMstrContext, &pHighScanDsc->indexEntry)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}

	return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_SUCCESS)));
}


/******************************************************************************
 *
 * MetaIndexResetTimeBase -- Reset Time Base for a recording
 *
 * This function sets a recording's Time Base, the point at which its time is 0,
 * to the current start of the recording.  Any portion that has been Cut is
 * considered to have happened before then.
 *
 * INPUTS
 *		masterConHandle		Master Context open for recording
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaIndexResetTimeBase	(META_CONTEXT			masterConHandle)
{
	META_STATUS					metaStatus;
	INDEX_MASTER_CONTEXT	   *pMasterContext;
	INDEX_PLAY_CONTEXT		   *pPlayContext;
	CONTENT_INDEX_DESC		   *pPlayDsc;
	XUCHAR						msbBuffer[200];
	META_PACKET_NUM				packetNum;
	META_TIME					indexTimeBase;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexResetTimeBase: Currently playing!");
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
	MetaUtlPrintf(moduleDebug, "MetaIndexResetTimeBase(con=%x): Adding %s to base %s.",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexResetTimeBase: Descriptor MSB error!");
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


/******************************************************************************
 *
 * MetaIndexRaspEvent -- process a RASP Event
 *
 * This function is called at Record time, whenever an Event has been received
 * from the RASP.  If it is time to generate an Access Point, based on the
 * information received, it calls a function to do so.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		time				Time of the Entry, from start of Record or Append
 *		offset				Offset within the Content, from same start
 *		eventDescriptor		bit-mask describing the Event
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaIndexRaspEvent	(META_CONTEXT			masterConHandle,
								 META_TIME				time,
								 META_PACKET_NUM		offset,
								 XULONG					eventDescriptor)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_INDEX_ENTRY		indexEntry;
	META_TIME				timeSinceTarget;
	META_TIME				precedingBeforeTarget;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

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
	indexEntry.type	= META_INDEX_TYPE_TIME; /* if we got here, then the entries are time based */
	indexEntry.frameLength = 0;		        /* the length of the frame is not known */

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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexRaspEvent: Packet %s not after previous %s!",
						MetaUtlXi64ToHex(indexEntry.offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
			return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM));
		}
		if (!XI64GE(&indexEntry.time, &pMasterContext->lastRaspEvent.time)) 
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexRaspEvent: Time %s before previous %s!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexRaspEvent: New target %s before rasp event %s!",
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


/******************************************************************************
 *
 * MetaIndexRecordEntry -- records an index access point entry
 *
 * This function is called at Record time, whenever an access point is to be
 * written to the index file. This function is a wrapper function for recordEntry
 * for other Metadata components (for ex. the I-Frame detection module)
 *
 * INPUTS
 *		masterConHandle		Context number
 *		time				Time of the Entry, from start of Record or Append
 *		offset				Offset within the Content, from same start
 *		entryType			type of Entry (if any)
 *		frameLength			length of frame starting at this position;
 *							0 if Entry does not mark start of a frame
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *
 ******************************************************************************/

META_STATUS MetaIndexRecordEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				time,
									 META_PACKET_NUM		offset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength)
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

/******************************************************************************
 *
 * MetaIndexGetTimeByMaster -- get Index Time for corresponding Offset by a Master
 *							   Context
 *
 * The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		offset				Offset within the Content,
 *							or 'Invalid Value' to indicate its end
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Time returned,
 *						failure status if not
 *		pTime				-> Time corresponding to the specified Offset
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaIndexGetTime -- get Index Time for corresponding Offset
 *
 * The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		offset				Offset within the Content,
 *							or 'Invalid Value' to indicate its end
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the requested time is returned,
 *						META_WARN_AFTER_END if the requested offset was
 *						greater than the last entry.
 *						META_WARN_BEFORE_BEGIN if the requested offset was
 *						smaller than the first entry.
 *						failure status if not
 *		pTime				-> Time corresponding to the specified Offset
 *
 ******************************************************************************/

META_STATUS MetaIndexGetTime	(META_CONTEXT			playConHandle,
								 META_PACKET_NUM		offset,
								 META_TIME			   *pTime)
{
	META_STATUS				status;
	META_STATUS				endStatus;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	PLAY_CONTEXT_INFO	    playConInfo;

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexGetTime: called on Context=%x playback type=%d!",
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
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified 'Invalid Value' and we have a valid "Last Recorded
	  Entry", return its time.
	 */
	if ((MetaUtlTestInvalidUI64(&offset)) &&
		!XI64Equal0(&pMasterContext->lastRecordEnt.offset))
	{
		*pTime = pMasterContext->lastRecordEnt.time;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified a position before the most recent Cut Point, use
	  that Cut Point.
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		offset = pMasterContext->cutPointPacketNum;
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


/******************************************************************************
 *
 * MetaIndexGetNextEntries -- get the next Index entries for a specified Offset
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		offset				Offset within the Content,
 *		requestedCount		Requested entries 
 *      type                the type of the required entries
 *
 * OUTPUTS
 *		returns			META_SUCCESS if entries returned,
 *						failure status if not
 *		pEntryArray				-> Array of the returned entries
 *		pReturnedCount			-> The number of returned entries
 *
 * NOTE
 *		The function sets the lastPlayDsc entries so that they bracket the specified offset.
 *
 ******************************************************************************/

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
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{	
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified a position past the end of the recording, we can't
	  know what to return.
	 */
	if (!XI64GE(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_PACKET_NUM));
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
			pEntryArray++;
			requestedCount--;
			(*pReturnedCount)++; /* updating the number of Entries copied into the caller's array */
		}
		if ((++entryNumber) <= pMasterContext->numEntries)
		{
			if ((status = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											entryNumber, 
											&indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaIndexGetPreviousEntries -- get the previous Index entries for a specified 
 *								  Offset
 * The given offset may be included if it corresponds to an entry  
 *
 * INPUTS
*		playConHandle		Play Context number
 *		offset				Offset within the Content,
 *		requestedCount		Requested entries 
 *      type                the type of the required entries
 *
 * OUTPUTS
 *		returns			META_SUCCESS if entries returned,
 *						failure status if not
 *		pEntryArray				-> Array of the returned entries
 *		pReturnedCount			-> The number of returned entries
 *
 * NOTE
 *		The function sets the lastPlayDsc entries so that they bracket the specified offset.
 *
 ******************************************************************************/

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
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		*pReturnedCount = 0;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified a position past the end of the recording, we can't
	  know what to return.
	 */
	if (!XI64GE(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_PACKET_NUM));
	}

	/*
	  If the caller specified a position before the most recent Cut Point, use
	  that Cut Point.
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		offset = pMasterContext->cutPointPacketNum;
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
			pEntryArray++;
			requestedCount--;
			(*pReturnedCount)++; /* updating the number of Entries copied into the caller's array */
		}
		if ((--entryNumber) >= pMasterContext->firstAvailEnt.entryNumber)
		{
			if ((status = readPlaybackEntry(playConHandle, 
											pMasterContext, 
											entryNumber, 
											&indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status));
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaIndexGetEntryByTimeType -- get Index Entry for corresponding Time and type
 *
 * The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 * If a suitable entry is not found lastPlayDsc are not changed
 * InvalidUI64 is always bigger than the last recorded time so it is handled 
 * at the same way a given time which is after the last time is handled.
 *
 * INPUTS
 *		playConHandle	Play Context number
 *		time			Time within the Content,
 *						or InvalidUI64 to indicate its end
 *      type            The type of the entry
 *
 * OUTPUTS
 *		returns		META_SUCCESS if entry for the given time is returned,
 *					META_WARN_BEFORE_BEGIN if entry is returned but the given time
 *					is before the first entry or before the cut point, or the
 *					first suitable entry is after the given time.
 *					META_WARN_AFTER_END if entry is returned but the given time
 *					is after the last suitable entry
 *                  META_FAIL_INDEX_ENTRY_NOT_FOUND if the requested type was not found
 *                  failure status otherwise
 *						
 *		pEntry	    -> Entry returned if META_SUCCESS, META_WARN_BEFORE_BEGIN or
 *					META_FAIL_INDEX_ENTRY_NOT_FOUND
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaIndexGetOffsetByMaster -- get Index Offset for corresponding Time by 
 *							     a Master Context
 *
 * The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *		time				Time within the Content,
 *							or InvalidUI64 to indicate its end
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Offset returned,
 *						failure status if not
 *		pOffset				-> Offset returned
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaIndexGetOffset -- get Index Offset for corresponding Time
 *
 * The algorithm assumes that on entry to and exit from the function, the
 * lastPlayDsc entries are adjacent.  Either may be the lower
 * of the two.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		time				Time within the Content,
 *							or InvalidUI64 to indicate its end
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Offset whcih correspond to the 
 *						requested time is returned,
 *						META_WARN_AFTER_END if the requested time was
 *						greater than the last entry.
 *						META_WARN_BEFORE_BEGIN if the requested time was
 *						smaller than the first entry.	
 *						failure status if not
 *		pOffset				-> Offset returned
 *
 ******************************************************************************/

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexGetOffset: called on Context=%x playback type=%d!",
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
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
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
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	/*
	  If the caller specified a time before the First Available Entry, return
	  the Cut Point.
	 */
	if (!XI64GE(&time, &pMasterContext->firstAvailEnt.indexEntry.time))
	{
		*pOffset = pMasterContext->cutPointPacketNum;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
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

	/*
	  If the position is before the most recent Cut Point, use that Cut Point.
	 */
	if (!XI64GE(pOffset, &pMasterContext->cutPointPacketNum))
	{
		*pOffset = pMasterContext->cutPointPacketNum;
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


/******************************************************************************
 *
 * MetaIndexCutRecordStart -- perform Review Buffer cut
 *
 * This function may be called, during a Record session, to cut the recording
 * as part of Review Buffer maintenance.
 *
 * INPUTS
 *		masterConHandle			Master Context handle
 *		packetNumber			point at which to cut
 *
 * OUTPUTS
 *		returns				META_SUCCESS if files were cut,
 *							META_STATUS_FILES_NOT_CUT if parameters OK,
 *								but files didn't have to be cut yet
 *							failure status if error occurred
 *
 ******************************************************************************/

META_STATUS MetaIndexCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_STATUS				status;
	META_STATUS				successStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	XUCHAR					msbBuffer[200];
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexCutRecordStart: Cut Point %s, previous %s!",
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
		MetaUtlPrintf(moduleDebug, "MetaIndexCutRecordStart(con=%x, pkt=%s): No entries since last Cut.",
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
		MetaUtlPrintf(moduleDebug, "MetaIndexCutRecStart(con=%x,pkt=%s): <= post-cut %s.",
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
		MetaUtlPrintf(moduleDebug, "MetaIndexCutRecStart: new firstAvail %u: tim=%s,pkt=%s.",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaIndexCutRecordStart: Descriptor MSB error!");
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


/******************************************************************************
 *
 * MetaIndexFlushRecord -- flush recording's Index data
 *
 * This function is called periodically, during a Record session, to flush the
 * accumulated data to disk.
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successfully written,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaIndexFlushRecord	(META_CONTEXT			masterConHandle)
{

	return(MetaFlushRecordBuffer(masterConHandle, META_INDEX_FILE));
}


/******************************************************************************
 *
 * MetaIndexCloseRecord -- close a Content Index for Record
 *
 * This function closes an Content Index for a program that was being recorded.
 * We close the Record Buffer and (unless we're also playing) the Play Buffer.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Content Index closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaIndexCloseRecord	(META_CONTEXT		masterConHandle)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	MASTER_CONTEXT_INFO	    masterConInfo;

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

	MetaUtlPrintf(moduleDebug, "MetaIndexCloseRecord: %u ent; last tim=%s, pkt=%s.",
				  pMasterContext->numEntries,
                  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));

	/*
	  Close the Record Buffer, if we opened it for adding Entries.
	 */
    if (!XI64Equal0(&pMasterContext->lastRaspEvent.time))
	{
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


/******************************************************************************
 *
 * MetaIndexClosePlay -- close a Content Index for Playback
 *
 * This function closes an Content Index for a program that was being played.
 * If we're also recording, we replace the Play Buffer with a minimal one.
 * Otherwise, we simply close the buffer.
 *
 * INPUTS
 *		playConHandle	Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Content Index closed,
 *						failure status if not
 *
 ******************************************************************************/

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

/******************************************************************************
 *
 * MetaIndexGetTransportStreamType -- get transport type of record context
 *
 * This function returns the transport stream type of a context.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *		pTransportStreamType -> transport stream type if successful
 *
 ******************************************************************************/

META_STATUS MetaIndexGetTransportStreamType (META_CONTEXT					playConHandle,
											 META_TRANSPORT_STREAM_TYPE    *pTransportStreamType)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;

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

	*pTransportStreamType = pMasterContext->transportStreamType;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}

/******************************************************************************
 *
 * MetaIndexGetVideoEncodingType -- get video encoding type of record context
 *
 * This function returns the video encoding type of a context.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *		pVideoEncodingType -> encoding stream type if successful
 *
 ******************************************************************************/

META_STATUS MetaIndexGetVideoEncodingType (META_CONTEXT					playConHandle,
										   META_ENCODING_STREAM_TYPE   *pVideoEncodingType)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;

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

	*pVideoEncodingType = pMasterContext->videoEncodingStreamType;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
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
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readContextDesc(con=%x): descFileOffset=%s, descFileEnd=%s!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readContextDesc: File length %u too small!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readContextDesc: Read length %u, Descriptor MSB Head length %u!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readContextDesc: Context Descriptor MSB error!");
		return(status);
	}
	if (pMasterContext->descVersion < MIN_DESC_VER)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readContextDesc: Context %u has Descriptors Version %u!",
					  playConInfo.masterConHandle,
					  pMasterContext->descVersion);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	pMasterContext->masterConHandle = playConInfo.masterConHandle;

	/*
	  Save the offset of the Descriptor MSB, in case we append.
	 */
	XI64SetLong(&pMasterContext->descMsbOff, 0, (descHeadLen + 1));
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
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	/*
	  Check the end-of-buffer offset and use it to compute the number of entries.
	 */
	if (!XI64GE(&endOffset, &pMasterContext->firstEntryOff))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind setContextEntries: File length %s too small for First Entry offset %s!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "setContextEntries: Invalid number of entries %s!",
					  MetaUtlXi64ToHex(numEntries64, hex64Buffer));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	/*
	  Set firstAvailEnt to the first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, (pMasterContext->entryMsbLen - 1));
	XI64Add(&numEntries64, &numEntries64, &baseOffset);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pMasterContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "setContextEntries: Invalid base offset %s!",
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
									&pMasterContext->firstAvailEnt.indexEntry)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = readPlaybackEntry(playConHandle,
									pMasterContext, 
									pMasterContext->numEntries, 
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
										&pMasterContext->firstPostCutEnt.indexEntry)) != META_SUCCESS)
		{
			return(status);
		}
	}

	return(META_SUCCESS);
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
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "recordEntry: Entry MSB error!");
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
		MetaUtlPrintf(moduleDebug, "recordEntry: First Post ent %u: time=%s, pkt=%s.",
					  pMasterContext->firstPostCutEnt.entryNumber,
					  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	}

	return(META_SUCCESS);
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
    META_PACKET_NUM				distToTarget;
	XI64						firstEntry64;
	XI64						numEntries64;
	XI64						temp64;
	XLONG						tmpLong;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

	/*
	  Check whether the target offset is very far from the supplied Entries.
	  If not, set pLowPlayDsc and pHighPlayDsc to the Lower and Higher,
	  respectively, of the supplied Entries.
	 */
	if (XI64GE(&descsBuffer[0].indexEntry.offset, &offset))
	{
        XI64Sub(&distToTarget, &descsBuffer[0].indexEntry.offset, &offset);
	}
	else
	{
		XI64Sub(&distToTarget, &offset, &descsBuffer[0].indexEntry.offset);
	}
	XI64SetLong(&temp64, 0, OFFSET_MARGIN);
	if (XI64GE(&temp64, &distToTarget))
	{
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
	}

	/*
	  The target is far from the supplied Entries, so we'll interpolate to find
	  the approximate new entry number.  Set pLowDesc and pHighDesc to
	  consecutive entries there.
	 */
	else
	{
		XI64SetLong(&firstEntry64, 0, pMasterContext->firstAvailEnt.entryNumber);
		XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
		if ((metaStatus = getInterpolation(pMasterContext->firstAvailEnt.indexEntry.offset, 
										   pMasterContext->lastRecordEnt.offset, 
										   offset, 
										   firstEntry64, 
										   numEntries64, 
										   &temp64)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		pLowDesc	= &descsBuffer[0];
		pHighDesc	= &descsBuffer[1];
		XI64GetLong(&temp64, &tmpLong, &pLowDesc->entryNumber);
		if (tmpLong != 0)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getEntriesByOffset: getInterpolation for offset %s returned entry %s!",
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
											&pLowDesc->indexEntry)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		pHighDesc->entryNumber = pLowDesc->entryNumber + 1;
		if ((metaStatus = readPlaybackEntry(playConHandle,
											pMasterContext, 
											pHighDesc->entryNumber, 
											&pHighDesc->indexEntry)) != META_SUCCESS)
		{
			return(metaStatus);
		}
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
    META_TIME					distance;
	XI64						firstEntry64;
	XI64						numEntries64;
	XI64						temp64;
	XLONG						tmpLong;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_INDEX_NUM				searchEntry;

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
	if (XI64GR(&pHighDesc->indexEntry.time, &time))
	{
        XI64Sub(&distance, &pHighDesc->indexEntry.time, &time);
	}
	else
	{
		XI64Sub(&distance, &time, &pHighDesc->indexEntry.time);
	}
	XI64SetLong(&temp64, 0, TIME_MARGIN);
	/*	if (distance > TIME_MARGIN) */
	if (XI64GR(&distance, &temp64))
	{
		XI64SetLong(&firstEntry64, 0, pMasterContext->firstAvailEnt.entryNumber);
		XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
		if ((status = getInterpolation(pMasterContext->firstAvailEnt.indexEntry.time,
									   pMasterContext->lastRecordEnt.time,
									   time,
									   firstEntry64,
									   numEntries64,
									   &temp64)) != META_SUCCESS)
		{
			return(status);
		}
        XI64GetLong(&temp64, &tmpLong, &searchEntry);
		if (tmpLong != 0)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "getEntriesByTime: getInterpolation for time %s returned entry %s!",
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
	}
   	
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
									&pNewPlayDsc->indexEntry)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * readPlaybackEntry -- read in a Playback Index Entry
 *
 * This function ...
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pMasterContext		-> Master Context Descriptor
 *		indexNum			number of Content Index Entry to be fetched
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pIndexEntry			-> Entry that was fetched
 *
 ******************************************************************************/

static META_STATUS readPlaybackEntry	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_INDEX_NUM			indexNum,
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
	  Convert the Entry from MSB format, passing it back to the caller.
	  Report the time offset from the Index Base.
	 */
	if ((status = MetaUtlMsbToStruct(msbBuffer,
									 &pMasterContext->entryMsbHead[1],
									 pMasterContext->entryMsbHead[0],
									 pIndexEntry,
									 entryFieldDescs)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind readPlaybackEntry: Entry MSB error!");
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
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	
	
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "getInterpolation: Division by zero- xBeg=%s, xEnd=%s",
					  MetaUtlXi64ToHex(xBeg, hex64Buffer),
					  MetaUtlXi64ToHex(xEnd, hex64Buffer2));
		MetaUtlPrintf(META_MESSAGE_ERROR, "getInterpolation: xDes=%s, yBeg=%s, yEnd=%s",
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
		  META_STATUS_FILES_NOT_CUT is not an error.
		 */
		if(statusSoFar != META_STATUS_FILES_NOT_CUT)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind releaseContext: statusSoFar %u!",
						  statusSoFar);
		}
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
}


/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaIndexPlayContextStat -- print information about a play context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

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

	MetaUtlPrintf(moduleDebug, "Index: P.Con %x, M.Con %x.",
				  playConHandle,
				  playConInfo.masterConHandle);

	return(MetaIndexRecordContextStat(playConInfo.masterConHandle, fullStat));
}

/******************************************************************************
 *
 * MetaIndexRecordContextStat -- print information about a record context
 *
 * This function shows the current status of a context.
 *
 * INPUTS
 *		masterConHandle		Master Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaIndexRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	MASTER_CONTEXT_INFO	    masterConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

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

	MetaUtlPrintf(moduleDebug, "Index: M.Con %u, Version %u, %u ents, offset %s.",
				  masterConHandle,
				  pMasterContext->descVersion,
				  pMasterContext->numEntries,
				  MetaUtlXi64ToHex(pMasterContext->firstEntryOff, hex64Buffer));
	MetaUtlPrintf(moduleDebug, "       initial Record time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       last Record    time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       last Event     time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       target Event   time=%s",
				  MetaUtlXi64ToHex(pMasterContext->targetAccessPoint, hex64Buffer));
	MetaUtlPrintf(moduleDebug, "       Desc MSB off %s; last Cut at %s",
				  MetaUtlXi64ToHex(pMasterContext->descMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       Index Time Base = %s",
				  MetaUtlXi64ToHex(pMasterContext->indexTimeBase, hex64Buffer));
	MetaUtlPrintf(moduleDebug, "       First Available %u: time=%s, packet=%s",
				  pMasterContext->firstAvailEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       First Post-Cut  %u: time=%s, packet=%s",
				  pMasterContext->firstPostCutEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "       Minimal Play Context Con %u",
				  masterConInfo.playConHandle);
		
	return(releaseContext(masterConHandle, META_SUCCESS));
}

#ifndef META_BUILD_HN_CLIENT
/******************************************************************************
 *
 * startRecordNotify -- notification function for start of Recording
 *
 * This function is called at the start of Recording.  The function
 * sends a message to this effect to the task, which will do all necessary
 * processing.
 *
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *		connectionHandle	X-Connection for the Record
 *		directoryHandle		platform-specific handle for opening files, or NULL
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT			masterConHandle,
								 XCONNECTION			connectionHandle,
								 META_FILE_DIR			directoryHandle)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	XUCHAR					msbBuffer[200];


	/*
	  Get the Master Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind:startRecordNotify: invalid context %x", masterConHandle);
		return;
	}

	/* obtain static stream properties & release context semaphore */
	if ((status = MetaMwGetTransportStreamType(masterConHandle, &pMasterContext->transportStreamType)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind:startRecordNotify: can't get streamtype for context %x", masterConHandle);
	}

	if ((status = MetaMwGetEncodingStreamType(masterConHandle, &pMasterContext->videoEncodingStreamType)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_ind:startRecordNotify: can't get encoding type for context %x", masterConHandle);
	}
	releaseContext(masterConHandle, META_SUCCESS);

	/*
	  Convert the Context Descriptor to MSB format, and write it to the Buffer.
	 */
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "startRecordNotify: Descriptor MSB error!");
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

	return;
}

#endif
