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
#ifdef META_MFS_PLATFORM
#include "meta_mfs_int.h"
#endif
#include "meta_stb.h"
#include "meta_def_nds.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_buf.h"
#include "meta_ind.h"
#include "meta_sup.h"
#include "meta_man.h"
#include "meta_mit.h"
#include "meta_mem.h"
#include "meta_params.h"

#ifdef META_BUILD_FUSION
#include "systemlocator.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_IND_FILE_ID, "META_IND");

/* in order to enable full module debug (trace)*/
#if 0
#define META_FULL_MODULE_DEBUG
#undef META_PRINT_TRACE_0
#undef META_PRINT_TRACE_1
#undef META_PRINT_TRACE_2
#undef META_PRINT_TRACE_3
#undef META_PRINT_TRACE_4
#undef META_PRINT_TRACE_5
#undef META_PRINT_TRACE_6
#undef META_PRINT_TRACE_7
#undef META_PRINT_TRACE_8
#define META_PRINT_TRACE_0(text)									XDEBUG_TRACE1_0(text)
#define META_PRINT_TRACE_1(text, p1)								XDEBUG_TRACE1_1(text, p1)
#define META_PRINT_TRACE_2(text, p1, p2)							XDEBUG_TRACE1_2(text, p1, p2)
#define META_PRINT_TRACE_3(text, p1, p2, p3)						XDEBUG_TRACE1_3(text, p1, p2, p3)
#define META_PRINT_TRACE_4(text, p1, p2, p3, p4)					XDEBUG_TRACE1_4(text, p1, p2, p3, p4)
#define META_PRINT_TRACE_5(text, p1, p2, p3, p4, p5)				XDEBUG_TRACE1_5(text, p1, p2, p3, p4, p5)
#define META_PRINT_TRACE_6(text, p1, p2, p3, p4, p5, p6)			XDEBUG_TRACE1_6(text, p1, p2, p3, p4, p5, p6)
#define META_PRINT_TRACE_7(text, p1, p2, p3, p4, p5, p6, p7)		XDEBUG_TRACE1_7(text, p1, p2, p3, p4, p5, p6, p7)
#define META_PRINT_TRACE_8(text, p1, p2, p3, p4, p5, p6, p7, p8)	XDEBUG_TRACE1_8(text, p1, p2, p3, p4, p5, p6, p7, p8)
#endif

/* set a base version number for each project */
#if defined (META_BUILD_FUSION) || defined (META_BUILD_MHA)
#define DESCRIPTORS_VER_BASE     1000U
#else
#define DESCRIPTORS_VER_BASE     0U
#endif

#define DESCRIPTORS_VER			(8U + DESCRIPTORS_VER_BASE) /* current Indexing Structures Version */
#define OLD_HDR_DESC_VER		3U	                 /* Version with header in Index File */
#define MIN_DESC_VER			3U	/* oldest Version supported */

/*
  Define the number of Playback Content Index Entries that should be held in the
  Context Descriptor.  This number depends on the algorithm used by the Index
  lookup functions in this module.
 */
#define NUM_DESC_PLAYBACK_ENTRIES	2U

/*
  Define the desired interval, in milliseconds, between Access Points.
 */
#define ACCESS_POINT_INTERVAL_MSEC	500U

/*
  Define the offset and time margin differences beyond which we use
  interpolation to move to a new packet offset or time
  These margins may NOT be the maximal distance between any two adjacent index
  entries.
*/

#define OFFSET_MARGIN				10000U
#define TIME_MARGIN					5000U

/*
	requestedTypes is a bit mask of types. The macro returns true if the given type
	(i.e. checkedType) corresponds to any of the requested types (i.e. requestedTypes).
*/
#define isEntryTypeSuitable(checkedType, requestedTypes) (checkedType & requestedTypes)

/*
  Used when the index entry has no type field.
 */
#define INVALID_OFFSET				-1

/*
	Define the number of entries to "cache" (as a result of calls to
	MetaMfsGetCurrentRecordPosition) to record.
*/
#define MAX_NUM_ENTRIES_TO_CACHE	8

/*	Define a number of index entries to be used for the heuristic code
	that sets a bitmask with all the entry types of
	the first NUM_OF_INDEX_ENTRIES entries in the index file	*/
#define NUM_OF_INDEX_ENTRIES	20

/******************** TYPE DEFINITIONS ****************************************/

/*
META_INDEX_TYPE should receive only the values defined in the below #define list.
META_INDEX_TYPE_ANY should be updated if the type of META_INDEX_TYPE is changed.
*/
typedef XUSHORT META_INDEX_TYPE;

/*
  The type of an Index Entry is defined as a bit mask, since an Entry may be of
  more than one type.
 */
#define META_INDEX_TYPE_UNDEFINED	 (META_INDEX_TYPE)0U
										/* undefined type, shouldn't be used */
#define META_INDEX_TYPE_TIME		(META_INDEX_TYPE)META_ENTRY_TYPE_TIME
										 /* time-based (periodic) generation  */
#define META_INDEX_TYPE_DEFAULT		(META_INDEX_TYPE)META_INDEX_TYPE_TIME
										 /* the default option is time-based  */
#define META_INDEX_TYPE_IFRAME		(META_INDEX_TYPE)META_ENTRY_TYPE_IFRAME
										 /* start of I-frame (GOP)			  */
#define META_INDEX_TYPE_APOINT		(META_INDEX_TYPE)META_ENTRY_TYPE_APOINT
										 /* access point in the stream,
								     identified by random access
								     indicator in MPEG4 */
#define META_INDEX_TYPE_PTS			(META_INDEX_TYPE)META_ENTRY_TYPE_PTS
											 /* entry with a PTS value */
#define META_INDEX_TYPE_ANY			(META_INDEX_TYPE)0xffffU /* any type, type is a bit mask so
								     all the bits are 1 */

#ifndef META_NON_DEBUG
/* index exnty types that are counted during the record */
typedef enum _META_INDEX_ENTRY_TYPE
{
	META_INDEX_ENTRY_TYPE_ALL = 0,
	META_INDEX_ENTRY_TYPE_TIME,
	META_INDEX_ENTRY_TYPE_TIME_PTS,
	META_INDEX_ENTRY_TYPE_IFRAME_APOINT,
	META_INDEX_ENTRY_TYPE_PTS_IFRAME_APOINT,
	META_INDEX_ENTRY_TYPE_LAST,
}META_INDEX_ENTRY_TYPE;
#endif

typedef struct _META_INDEX_ENTRY
{
	META_TIME			time;		/* Time of the index */
	META_PACKET_NUM		offset;		/* Offset within content */
	META_INDEX_TYPE		type;		/* the type of the index entry */
	XULONG				frameLength;    /* the length of the frame in packets */
	META_PTS			pts;			/* the pts of the i frame */
}META_INDEX_ENTRY;

/*
  Define the META_INDEX_ENTRY fields that may be present in an Index File that
  we read, and a type to contain its MSB header.
 */

#define FIELD_ENTRY_TIME		STRUCT_FIELD_INT_BASE
#define FIELD_ENTRY_PACKET		(FIELD_ENTRY_TIME + 1U)
#define FIELD_ENTRY_TYPE		STRUCT_FIELD_OPT_BASE
#define FIELD_ENTRY_LENGTH		(FIELD_ENTRY_TYPE + 1U)
#define FIELD_ENTRY_PTS		(FIELD_ENTRY_LENGTH + 2U)

typedef XUCHAR				ENTRY_MSB_HEAD[32];

typedef struct _CONTENT_INDEX_DESC
{
	META_INDEX_ENTRY		indexEntry;		/* Content Index Entry */
	META_INDEX_NUM			entryNumber;		/* number in array (from 1) */
} CONTENT_INDEX_DESC;

typedef struct _INDEX_MASTER_CONTEXT
{
    META_CONTEXT		masterConHandle;
    unsigned int		descVersion;		/* Indexing Structures Version */
    XUCHAR				expEntryType;		/* expanded Entry protection */
    unsigned int		entryMsbLen;		/* bytes in MSB Entry */
    META_FILE_OFF		firstEntryOff;		/* offset of 1st Entry in file */
    META_FILE_OFF		descMsbOff;			/* offset of Descriptor MSB */
    ENTRY_MSB_HEAD		entryMsbHead;		/* Header for MSB Entries */
    META_INDEX_NUM		numEntries;			/* number of Entries Recorded */
    META_INDEX_ENTRY	recordInitial;		/* start of Record/Append */
    META_INDEX_ENTRY	lastRecordEnt;		/* last Entry Recorded */
    META_INDEX_ENTRY	lastRaspEvent;		/* last RASP Event Received */
    META_TIME			targetAccessPoint;	/* Time of next Access Point */
    META_TIME			indexTimeBase;		/* Index Time reported as 0 */
    META_PACKET_NUM		cutPointPacketNum;	/* last Cut Point */
    CONTENT_INDEX_DESC	firstAvailEnt;		/* first available Entry */
    CONTENT_INDEX_DESC	firstPostCutEnt;	/* first Entry after last Cut */
    int					typeOffset;			/* the offset of the entry type in the index entry */
    META_PACKET_NUM		numPacketsToAdd;	/* number of packets to add to append offset */
	META_INDEX_ENTRY	appendBeforePadding;	/* entry before the NULL padding */
    META_INDEX_ENTRY	entryToRecord[MAX_NUM_ENTRIES_TO_CACHE]; /* cached entries to be recorded */
    int					firstEntryToRecord;	/* index to previous array */
    int					firstFreeEntryToRecord;	/* index to previous array */
    XBOOL				bIsFirstEntryInMblock;  /* is the next entry first in mblock */
    unsigned int		contextMsbLenInFile;    /* bytes in MSB Context that should be saved */
	XBOOL				bExpectRecordFirstEntry; /*TBD NL: is there other fix????*/
	XBOOL				bPacketsAlreadyAdded;	/* XTRUE if null packets have been already added for this append */
	XBOOL				bFirstEntryWasRecorded;	/*	whether first entry was recorded,
													relative to startRecord or append	*/
#ifndef META_NON_DEBUG
	unsigned int		aEntryCounter[META_INDEX_ENTRY_TYPE_LAST]; /* cunter of entries per type */
#endif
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
#define	FIELD_CONTEXT_VERSION		STRUCT_FIELD_INT_BASE
#define	FIELD_CONTEXT_ENTRY_LEN		(STRUCT_FIELD_INT_BASE + 1U)
#define	FIELD_CONTEXT_ENTRY_OFF		(STRUCT_FIELD_INT_BASE + 2U)
#define	FIELD_CONTEXT_TIMES_CUT		(STRUCT_FIELD_INT_BASE + 3U)
#define	FIELD_CONTEXT_CUT_PACKET	(STRUCT_FIELD_INT_BASE + 4U)
#define	FIELD_CONTEXT_BASE_OFFSET	(STRUCT_FIELD_INT_BASE + 5U)
#define	FIELD_CONTEXT_POST_CUT		(STRUCT_FIELD_INT_BASE + 6U)
#define	FIELD_CONTEXT_ENTRY_HEAD	STRUCT_FIELD_VAR_BASE
	/*
	  indexTimeBase is needed for correct Playback of a Chopped and Saved (SFRB)
	  recording.  But we make it optional, so that an older version of the
	  software will be able to play it, even not optimally.
	 */
#define	FIELD_CONTEXT_TIME_BASE		STRUCT_FIELD_OPT_BASE
#define	FIELD_CONTEXT_STORED_TYPES	(STRUCT_FIELD_OPT_BASE + 1U)		/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from R15)*/
	/*
	  expEntryType is used to prevent Playback by Old versions that don't
	  support the META_INDEX_ENTRY used to record here, as described below in
	  MetaIndexOpenRecord.
	 */
#define	FIELD_CONTEXT_EXP_ENTRY		STRUCT_FIELD_OPT0_BASE
#define	FIELD_CONTEXT_TRANSPORT_TYPE		(STRUCT_FIELD_OPT0_BASE + 1U)
				/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from HR20) */
#define	FIELD_CONTEXT_VIDOE_ENCODING_TYPE	(STRUCT_FIELD_OPT0_BASE + 2U)
				/* THIS IS A PLACE HOLDER THAT SHOULD NOT BE USED (from HR20) */


#define META_IND_SET_TO_LAST_CACHED_ENTRY(firstFreeEntryToRecord, lastCachedEntry)	\
{																		\
	if (firstFreeEntryToRecord == 0)									\
	{																	\
		lastCachedEntry = MAX_NUM_ENTRIES_TO_CACHE - 1;					\
	}																	\
	else																\
	{																	\
		lastCachedEntry = firstFreeEntryToRecord - 1;					\
	}																	\
}


typedef XUCHAR				CONTEXT_MSB_HEAD[30];

/******************** LOCAL FUNCTION PROTOTYPES *******************************/
static META_STATUS memoryRequest			(void);

static META_STATUS readContextDesc	(META_CONTEXT			playConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 INDEX_MASTER_CONTEXT  *pMasterContext);

static META_STATUS setContextEntries	(META_CONTEXT			playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_FILE_OFF			baseOffset,
										 META_FILE_OFF			endOffset);

static META_STATUS recordEntry	(INDEX_MASTER_CONTEXT	   *pMasterContext,
								 const META_INDEX_ENTRY *const	pIndexEntry,
								 XBOOL							bIsCachedEntry);

static META_STATUS writeIndexEntry(	INDEX_MASTER_CONTEXT	*pMasterContext,
									const META_INDEX_ENTRY		* const pIndexEntry);
#ifdef META_BUILD_ES_PES_INDEXING
static META_STATUS getFirstAvailEntry(META_CONTEXT		    playConHandle,
									  META_INDEX_ENTRY	   *pIndexEntry);
#endif
static META_STATUS getEntriesByOffset	(META_CONTEXT		    playConHandle,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 META_PACKET_NUM		offset,
										 CONTENT_INDEX_DESC		descsBuffer[2],
										 CONTENT_INDEX_DESC	  **ppBeforeEntry,
										 CONTENT_INDEX_DESC	  **ppAfterEntry);


static META_STATUS getEntriesByTime	(META_CONTEXT			playConHandle,
									 INDEX_MASTER_CONTEXT  *pMasterContext,
									 META_TIME				entryTime,
									 CONTENT_INDEX_DESC		descsBuffer[2],
									 CONTENT_INDEX_DESC	  **ppBeforeEntry,
									 CONTENT_INDEX_DESC	  **ppAfterEntry);

#ifdef META_BUILD_LEGACY
static META_STATUS getNextEntryByType	(INDEX_PLAY_CONTEXT    *pPlayContext,
										 INDEX_MASTER_CONTEXT  *pMasterContext,
										 CONTENT_INDEX_DESC	    *pIndexDesc,
										 META_INDEX_TYPE        type);
#endif

#ifdef META_BUILD_LEGACY
static META_STATUS getPreviousEntryByType	(
				META_CONTEXT						playConHandle,
				const INDEX_MASTER_CONTEXT *const	pMasterContext,
				CONTENT_INDEX_DESC					*pIndexDesc,
				META_INDEX_TYPE						type);
#endif

static META_STATUS getIndexEntry	(
				META_CONTEXT						playConHandle,
				const INDEX_MASTER_CONTEXT *const	pMasterContext,
				CONTENT_INDEX_DESC					**ppOldPlayDsc,
				CONTENT_INDEX_DESC					**ppNewPlayDsc,
				META_INDEX_NUM						newPlayDscNum);

static META_STATUS readPlaybackEntry	(
				META_CONTEXT						playConHandle,
				const INDEX_MASTER_CONTEXT *const	pMasterContext,
				META_INDEX_NUM						indexNum,
				META_INDEX_TYPE						type,
				META_INDEX_ENTRY					*pIndexEntry);

static XBOOL isFar(const XI64 *const	pNum1,
				   const XI64 *const	pNum2,
				   const XI64 *const	pMinDist);

#ifdef META_PRINT_SEMAPHORE
#define getMasterContext(x, y) getMasterContextEx(x, y, FILE_NAME, __LINE__)
#define releaseContext(x, y, z) releaseContextEx(x, y, z, FILE_NAME, __LINE__)

static META_STATUS getMasterContextEx  (META_CONTEXT			masterConHandle,
										INDEX_MASTER_CONTEXT	**ppMasterContext,
										char					*file,
										int						line);

static META_STATUS releaseContextEx	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar,
									 XBOOL					bToPrint,
									 char					*file,
									 int					line);
#else
static META_STATUS getMasterContext	(META_CONTEXT			masterConHandle,
									 INDEX_MASTER_CONTEXT **ppMasterContext);

#ifdef META_PRINT_RELEASE_CONTEXT_LINE
#define releaseContext(x, y, z) releaseContextLine(x, y, z, __LINE__)

static META_STATUS releaseContextLine	(META_CONTEXT		masterConHandle,
										 META_STATUS		statusSoFar,
										 XBOOL				bToPrint,
										 int				line);
#else
static META_STATUS releaseContext	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar,
									 XBOOL					bPrintWarning);
#endif
#endif

static META_STATUS getPlayContext	(META_CONTEXT			playConHandle,
									 META_CONTEXT			masterConHandle,
									 INDEX_PLAY_CONTEXT	  **ppPlayContext);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);

static META_STATUS freeRecordNotify	(META_CONTEXT			masterConHandle);

#ifndef META_NON_DEBUG
static void metaIndexPrintCache(INDEX_MASTER_CONTEXT	*pMasterContext);
#endif

#ifdef META_MFS_PLATFORM
static META_STATUS preparePlayNotify	(META_CONTEXT			playConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);
#endif

static META_STATUS truncateByPacket	(INDEX_MASTER_CONTEXT   *pMasterContext,
									 META_PACKET_NUM		lastPacketNum,
									 META_TIME				lastTime,
									 META_PTS				*pPtsAfterTruncatePkt);

static META_STATUS updateNumEntriesInContext(INDEX_MASTER_CONTEXT	   *pMasterContext,
					     INDEX_PLAY_CONTEXT	   *pPlayContext);

static void setEntryByInfo(  META_INDEX_NUM        inEntryNum,
							 META_PACKET_NUM	   packetNum,
							 META_TIME			   timeMilli,
							 META_PTS				pts,
							 XI64				  *pOutEntryNum64,
  							 META_INDEX_ENTRY	  *pOutEntryIndex);

static META_STATUS getLowAndHighEntries(META_CONTEXT	       playConHandle,
										INDEX_MASTER_CONTEXT  *pMasterContext,
										META_PACKET_NUM        requestedPacketNumber,
										META_TIME              requestedTime,
										XI64                  *pLowEntryNum64,
										META_INDEX_ENTRY      *pLowEntryIndex,
										XI64                  *pHighEntryNum64,
										META_INDEX_ENTRY      *pHighEntryIndex,
										XBOOL				  *pBAdjacentEntries);

static META_STATUS updateLastEntryToLastMblock(INDEX_MASTER_CONTEXT  *pMasterContext);

static META_STATUS getFirstMblockToGc(META_CONTEXT				playConHandle,
									  META_PACKET_NUM			gcStartPacket,
									  META_MIT_INDEX_MBLOCK		*pFirstMblockToGc);

static META_STATUS getLastMblockToGc(META_CONTEXT				playConHandle,
									 META_PACKET_NUM			gcEndPacket,
									 XBOOL						bEndFileGc,
									 META_MIT_INDEX_MBLOCK		*pLastMblockToGc);

static META_STATUS updateIndDataBeginFileGced(INDEX_MASTER_CONTEXT	*pMasterContext,
											  META_CONTEXT			playConHandle,
											  META_MBLOCK_NUM		lastGcedMblockNum);

static META_STATUS updateIndDataEndFileGced(INDEX_MASTER_CONTEXT	*pMasterContext,
											META_CONTEXT			playConHandle,
											META_MBLOCK_NUM			firstGcedMblockNum);

static META_STATUS updateIndContextBeforeGc(META_CONTEXT	masterConHandle,
										  	META_MBLOCK_NUM	startGcMblock,
											META_FILE_OFF	startGcOffset,
											META_PACKET_NUM	startGcPacket,
											META_MBLOCK_NUM	endGcMblock,
											META_FILE_OFF	endGcOffset,
											META_PACKET_NUM endGcPacket);

static META_STATUS truncateIndMitMblockByPacket( META_CONTEXT		masterConHandle,
												 META_CONTEXT		playConHandle,
												 META_PACKET_NUM	lastPacketNum);

static META_STATUS setMblockPropertiesForAppend	(INDEX_MASTER_CONTEXT   *pMasterContext);

static XBOOL metaIndexIsCacheEmpty (INDEX_MASTER_CONTEXT	*pMasterContext);


static META_STATUS metaIndexGetTimeFromCache (INDEX_MASTER_CONTEXT	*pMasterContext,
											  META_PACKET_NUM		 offset,
											  META_TIME				*pTime);

static void metaIndexGetHighestTime (INDEX_MASTER_CONTEXT	*pMasterContext,
												META_TIME			  vfileEndTime,
												META_TIME			  *pTime);

static META_STATUS metaIndexGetOffsetFromCache (INDEX_MASTER_CONTEXT  *pMasterContext,
												META_TIME			   entryTime,
												META_PACKET_NUM	      *pOffset);

static void metaIndexGetHighestOffset (INDEX_MASTER_CONTEXT	*pMasterContext,
											META_PACKET_NUM 			   vfileEndOffset,
											  META_PACKET_NUM				*pOffset);

META_STATUS recordAbsEntry	(INDEX_MASTER_CONTEXT   *pMasterContext,
									 META_TIME				entryTime,
									 META_PACKET_NUM		entryOffset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength,
									 META_PTS				pts);

static META_STATUS getRecordedEntryTypes (
									META_CONTEXT			playConHandle,
									INDEX_MASTER_CONTEXT	*pMasterContext,
									XULONG					*pEntryTypesMask);

#ifdef META_BUILD_ES_PES_INDEXING
META_STATUS convertPtsToTimeAndPacketBackward(
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PACKET_NUM     	startSearchPkt,
					   	XI64					maxSearchTime64,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber);
#endif

#ifdef META_BUILD_ES_PES_INDEXING
META_STATUS convertPtsToTimeAndPacketForward(
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PACKET_NUM     	startSearchPkt,
					   	XI64					maxSearchTime64,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber);
#endif

void printEntry(META_ENTRY			*pEntryToPrint,
				META_MESSAGE_LEVEL	msgLevel);



/******************** MODULE-LEVEL DATA ***************************************/
static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
														NULL,
														prepareRecordNotify,
														NULL,
														NULL,
														freeRecordNotify,
														NULL,
														XFALSE /* Do not wait for callback */
													   };

#ifdef META_MFS_PLATFORM
static META_PLAY_STATE_NOTIFY_FUNCS	playNotifyFuncs	= {
															NULL,
															preparePlayNotify,
															NULL,
															NULL,
															NULL,
															NULL,
															XFALSE /* Do not wait for callback */
														   };
#endif

static INDEX_MASTER_CONTEXT		*IndexMasterContext;
static INDEX_PLAY_CONTEXT		*IndexPlayContext;
static XULONG					*PMaxContexts;

/*
  Define the INDEX_MASTER_CONTEXT fields that we store in an Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		contextFieldDescs[] =
{
	{FIELD_CONTEXT_VERSION,		(XUCHAR)sizeof(IndexMasterContext->descVersion),		 offsetof(INDEX_MASTER_CONTEXT, descVersion)},
	{FIELD_CONTEXT_ENTRY_LEN,	(XUCHAR)sizeof(IndexMasterContext->entryMsbLen),		 offsetof(INDEX_MASTER_CONTEXT, entryMsbLen)},
	{FIELD_CONTEXT_ENTRY_OFF,	(XUCHAR)sizeof(IndexMasterContext->firstEntryOff),	 offsetof(INDEX_MASTER_CONTEXT, firstEntryOff)},
	{FIELD_CONTEXT_CUT_PACKET,	(XUCHAR)sizeof(IndexMasterContext->cutPointPacketNum), offsetof(INDEX_MASTER_CONTEXT, cutPointPacketNum)},
	{FIELD_CONTEXT_POST_CUT,	(XUCHAR)sizeof(IndexMasterContext->firstPostCutEnt.entryNumber),	offsetof(INDEX_MASTER_CONTEXT, firstPostCutEnt) + offsetof(CONTENT_INDEX_DESC, entryNumber)},
	/* the usage  with '&' below is legitimate (entryMsbHead is an array)*/
	/*lint -save -e545 */
	{FIELD_CONTEXT_ENTRY_HEAD,	(XUCHAR)sizeof(IndexMasterContext->entryMsbHead),		 offsetof(INDEX_MASTER_CONTEXT, entryMsbHead)},
	/*lint +e545 */
	{FIELD_CONTEXT_TIME_BASE,	(XUCHAR)sizeof(IndexMasterContext->indexTimeBase),	 offsetof(INDEX_MASTER_CONTEXT, indexTimeBase)},
	{FIELD_CONTEXT_EXP_ENTRY,	(XUCHAR)sizeof(IndexMasterContext->expEntryType),		 offsetof(INDEX_MASTER_CONTEXT, expEntryType)},
	{META_NULL_HANDLE,0U,0U}
};
static XULONG						RecContextMsbLen;
static CONTEXT_MSB_HEAD				RecContextMsbHead;

/*
  Define the META_INDEX_ENTRY fields that we store in an Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		entryFieldDescs[] =
{
	{FIELD_ENTRY_TIME,		(XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.time),			offsetof(META_INDEX_ENTRY, time)},
	{FIELD_ENTRY_PACKET,	(XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.offset),		offsetof(META_INDEX_ENTRY, offset)},
	{FIELD_ENTRY_TYPE,      (XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.type),			offsetof(META_INDEX_ENTRY, type)},
	{FIELD_ENTRY_LENGTH,    (XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.frameLength),  offsetof(META_INDEX_ENTRY, frameLength)},
	{FIELD_ENTRY_PTS,		(XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.pts),  			offsetof(META_INDEX_ENTRY, pts)},
	{META_NULL_HANDLE,0U,0U}
};

static const STRUCT_FIELD_DESC		entryTypeFieldDescs[] =
{
	{FIELD_ENTRY_TYPE, (XUCHAR)sizeof(IndexMasterContext->lastRecordEnt.type), offsetof(META_INDEX_ENTRY,	type)},
	{META_NULL_HANDLE,0U,0U}
};

static unsigned int					EntryMsbLen;
static ENTRY_MSB_HEAD				EntryMsbHead;

static unsigned int					EntryTypeMsbLen;
static ENTRY_MSB_HEAD				EntryTypeMsbHead;

static META_TIME				AccessPointInterval;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaIndexInit	(unsigned int		   *pDescLength)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexInit");

	META_STATUS				status;
	XULONG					headLen;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
		UNUSED_ARGUMENT(helloString);
#endif

	if ((status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaParGetParameter returned status %d", status);
		return(status);
	}

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(INDEX_MASTER_CONTEXT)));

	META_PRINT_DEBUG_2(	"sizeof(INDEX_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(INDEX_MASTER_CONTEXT), (*PMaxContexts * sizeof(INDEX_MASTER_CONTEXT)));

	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(INDEX_PLAY_CONTEXT)));

	META_PRINT_DEBUG_2(	"sizeof(INDEX_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(INDEX_PLAY_CONTEXT), (*PMaxContexts * sizeof(INDEX_PLAY_CONTEXT)));

	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	XI64SetLong(&AccessPointInterval, 0, ACCESS_POINT_INTERVAL_MSEC);

	/*
	  Get the Descriptor and Entry MSB lengths and headers.
	 */
	status = MetaUtlStructToMsbHead(contextFieldDescs,
										 &RecContextMsbHead[1],
					(sizeof(RecContextMsbHead) - 1U),
					(unsigned int*)&headLen,
					(unsigned int*)&RecContextMsbLen);
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Descriptor Head MSB error!");
		return(status);
	}
	RecContextMsbHead[0] = (XUCHAR) headLen;
	status = MetaUtlStructToMsbHead(entryFieldDescs,
										 &EntryMsbHead[1],
		(sizeof(EntryMsbHead) - 1U),
		(unsigned int*)&headLen,
		(unsigned int*)&EntryMsbLen);
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Entry Head MSB error!");
		return(status);
	}
	EntryMsbHead[0] = (XUCHAR) headLen;

	status = MetaUtlStructToMsbHead(entryTypeFieldDescs,
										 &EntryTypeMsbHead[1],
										 (sizeof(EntryTypeMsbHead) - 1U),
										 (unsigned int*)&headLen,
										 &EntryTypeMsbLen);
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Entry Type Head MSB error!");
		return(status);
	}
	EntryTypeMsbHead[0] = (XUCHAR) headLen;

	status = MetaRegAppRecordNotify(&recNotifyFuncs);
	if (status != META_SUCCESS)
	{
		return(status);
	}


#ifdef META_MFS_PLATFORM
	status = MetaRegAppPlayNotify(&playNotifyFuncs);
	if (status != META_SUCCESS)
	{
		return(status);
	}
#endif
	/*
	  Return the length of the data that we'll write to the Descriptors File.
	 */
	*pDescLength = (unsigned int) RecContextMsbHead[0] + (unsigned int)RecContextMsbLen + 1U;

	/* allocate the memory for this module */
	if (status == META_SUCCESS)
	{
		status = memoryRequest();

		if (status != META_SUCCESS)
		{
			META_PRINT_ERROR_0 ("memoryRequest failed");
		}
	}

META_EXIT_POINT:
	return(status);
}

/*===========================================================================*/
META_STATUS MetaIndexSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexSecondInit");

	META_STATUS					status;
	unsigned int				i;

	/*	  Allocate and initialize the IndexMasterContext and IndexPlayContext.	 */
	status = META_MEM_ALLOC((*PMaxContexts * sizeof(INDEX_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &IndexMasterContext);

	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	status = META_MEM_ALLOC((*PMaxContexts * sizeof(INDEX_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &IndexPlayContext);

	META_GO_ERROR_1(status == META_SUCCESS, "META_MEM_ALLOC returned status %d", status);

	for (i = 0U; i < *PMaxContexts; i++)
	{
		IndexMasterContext[i].masterConHandle = META_NULL_HANDLE;
		IndexPlayContext[i].playConHandle	  = META_NULL_HANDLE;
	}

META_EXIT_POINT:
	return (status);
}

/*===========================================================================*/
META_STATUS MetaIndexOpenRecord	(META_CONTEXT			masterConHandle,
				 META_FILE_OFF			descFileOffset,
				 META_INDEX_NUM			bufferEntries)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexOpenRecord");

	META_STATUS		status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	XUCHAR			msbBuffer[200];
	META_BUFFER_OFF		bufferWidth;
	XULONG					headLen;
	META_FILE_OFF		baseOffset;
	MASTER_CONTEXT_INFO	masterConInfo;
	int			i;
	META_MBLOCK_NUM         mblockNumber;

	/*
	  Get the Master Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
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
	pMasterContext->bPacketsAlreadyAdded = XFALSE;
	pMasterContext->descVersion	= DESCRIPTORS_VER;
	pMasterContext->expEntryType	= 1U;
	/* save the size of the descriptor itself - required while
	   parsing the descriptors file */
	pMasterContext->contextMsbLenInFile = (unsigned int) RecContextMsbHead[0] + (unsigned int)RecContextMsbLen + 1U;

	/*
	  Initializing the minimal play context
	 */
	memset(pPlayContext, 0, sizeof(*pPlayContext));
	pPlayContext->playConHandle		= masterConInfo.playConHandle;

	/*
	  Put the Entry MSB length and header in the Context Descriptor.
	 */
	pMasterContext->entryMsbLen	= EntryMsbLen;

	/* the usage  with '&' below is legitimate */
	/*lint -save -e545 */
	memcpy(&pMasterContext->entryMsbHead, &EntryMsbHead, sizeof(pMasterContext->entryMsbHead));
	/*lint +e545 */

	/*
	  Getting the offset of the type in the index entry
	 */
	status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
										 (unsigned int)pMasterContext->entryMsbHead[0],
					     FIELD_ENTRY_TYPE,
										 (unsigned int *)&pMasterContext->typeOffset);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Write the Context Descriptor MSB Header to the Descriptors File Buffer.
	 */
	headLen	= (XULONG) RecContextMsbHead[0] + 1U;

	/* the usage  with '&' below is legitimate */
	/*lint -save -e545 */
	status = MetaWriteRecordBuffer(masterConHandle,
					    META_DESC_FILE,
					    &RecContextMsbHead,
					    headLen,
					    descFileOffset);
	/*lint +e545 */

	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	   If the file format is multiple, need to create a new mblock for this
	   record.
	*/
	if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE) /* New file format */
	{
	    /* Create the first MBlock for this record */

	    mblockNumber = META_INVALID_MBLOCK_NUM;
	    if ((status = MetaMitCreateIndexMblock(masterConHandle,
						 1U, /*firstIndEntry*/
						 Zero64, /*firstIndOffset*/
						 &mblockNumber)) != META_SUCCESS)
	    {
			META_PRINT_FATAL_0( "Failed to create new mblock.");
			return(releaseContext(masterConHandle, status, XTRUE));
	    }

	    /*
	       Set the descriptor flag for first entry in MBlock, so at the first
	       recordEntry of the new mblock we know to set the correct values.
	    */
	    pMasterContext->bIsFirstEntryInMblock = XTRUE;

	}
	else /* fileFormat != META_FILE_FORMAT_MULTIPLE */
	{
	    /* if the file format is not multiple, don't need to handle
	       a new mblock, but still make sure that the value is initialized
	       correctly */
	    pMasterContext->bIsFirstEntryInMblock = XFALSE;
	}

	/*
	  Convert the Context Descriptor to MSB format, and write it to the Buffer.
	 */
	XI64SetLong(&pMasterContext->descMsbOff, 0, headLen);
	XI64Add(&pMasterContext->descMsbOff, &pMasterContext->descMsbOff, &descFileOffset);
	status = MetaUtlStructToMsb(pMasterContext,
								contextFieldDescs,
								msbBuffer,
								sizeof(msbBuffer));
	if (status != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Descriptor MSB error!");
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	status = MetaWriteRecordBuffer(masterConHandle,
										META_DESC_FILE,
										msbBuffer,
										RecContextMsbLen,
										pMasterContext->descMsbOff);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Open a Record Buffer large enough for max Entries.  Also open a Play
	  Buffer, of minimal size, to allow entries to be read efficiently.
	 */
	bufferWidth = bufferEntries * pMasterContext->entryMsbLen;
	META_PRINT_DEBUG_3( "(con=0x%lx, entries=%lu): buffer width %lu.",
				  masterConHandle,
				  bufferEntries,
				  bufferWidth);
	XI64SetLong(&baseOffset, 0, 0U);
	status = MetaCreateRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, baseOffset, XFALSE);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	status = MetaOpenPlayBuffer(masterConInfo.playConHandle, META_INDEX_FILE, 0U, NULL, NULL);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);
	pMasterContext->firstEntryToRecord = 0;
	pMasterContext->firstFreeEntryToRecord = 0;
	pMasterContext->bExpectRecordFirstEntry = XTRUE;
	for (i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
	{
		MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].time);
		MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].offset);
		MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].pts);
	}

	pMasterContext->bFirstEntryWasRecorded = XFALSE;

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaIndexOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_INDEX_NUM			bufferEntries,
								 META_PACKET_NUM		initialPacketNum)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexOpenAppend");

	META_STATUS		status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	META_FILE_OFF		baseOffset;
	META_FILE_OFF		endOffset;
	META_BUFFER_OFF		bufferWidth;
	MASTER_CONTEXT_INFO	masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64		hex64Buffer;
	META_HEX64		hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext);
	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  If we're not already Playing this Context, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		status = readContextDesc(masterConInfo.playConHandle,
									  descFileOffset,
									  descFileEnd,
									  pMasterContext);
		if (status != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}

		/*
		  Getting the offset of the type in the index entry
		 */
		if ((status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
											 (unsigned int)pMasterContext->entryMsbHead[0],
											 FIELD_ENTRY_TYPE,
											 (unsigned int *)&pMasterContext->typeOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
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
	if (bufferEntries > 0U)
	{
		bufferWidth = bufferEntries * pMasterContext->entryMsbLen;
		META_PRINT_DEBUG_3( "(con=0x%lx, entries=%lu): buffer width %lu.",
					  masterConHandle,
					  bufferEntries,
					  bufferWidth);
		if ((status = MetaOpenRecordBuffer(masterConHandle, META_INDEX_FILE, bufferWidth, XFALSE, NULL, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	/*
	  Open a Play Buffer, of minimal size, to allow entries to be read
	  efficiently.
	 */
	if ((status = MetaOpenPlayBuffer(masterConInfo.playConHandle,
									 META_INDEX_FILE,
									 0U,
									 &baseOffset,
									 &endOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  If we're not already Playing this Context, set the Entries information.
	  playbackCounter is 1 because of the minimal play buffer.
	 */
	if (   (masterConInfo.contextModes & META_RECORD_MODE)
		&& (masterConInfo.playbackCounter == 1U))
	{
		if ((status = setContextEntries(masterConInfo.playConHandle,
										pMasterContext,
										baseOffset,
										endOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	/*
	  If we won't be adding Entries, we're all done.
	 */
	if (bufferEntries == 0U)
	{
		return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
	}

	/*
	  We shouldn't try to append to a recording with a different Decriptors
	  Version.
	 */
	if (pMasterContext->descVersion != DESCRIPTORS_VER)
	{
		META_PRINT_FATAL_2( "Context %lu has Descriptors Version %u!",
					  masterConHandle,
					  pMasterContext->descVersion);
		return(releaseContext(masterConHandle, META_FAIL_INVALID_DESCRIPTOR, XTRUE));
	}

	/*
	  Now find the last Entry before the truncate point, and compute the Index
	  File length accordingly.
	 */
	if (MetaUtlTestInvalidUI64(&initialPacketNum) == XFALSE)
	{
		/*
			The time in truncateByPacket is used to update the recordInitial.
			But the recordInitial will be updated below so we can pass the
			time as invalid and we don't need to compute it.
		*/
		if ((status = truncateByPacket(pMasterContext, initialPacketNum, Invalid64, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	pMasterContext->recordInitial.type			= META_INDEX_TYPE_UNDEFINED;
	pMasterContext->recordInitial.frameLength	= 0U;
	/*
		In Fusion the actual initialPacketNum of the append is only known at a later stage,
		so for append, this function is called with value of INVALID for initialPacketNum
		(and will be updated later by a call to MetaIndexSetNumPacketsToAdd).
		Since we know that INVALID value is for append in Darwin, set the initialPacketNum to be
		the last recorded packet number.

		In MHA initialPacketNum is set to invalid because the actual append offset given to
		MDI is NOT to be used (it is the cFile append offset and not the Grec's append offset)
	*/
	if(MetaUtlTestInvalidUI64(&initialPacketNum))
	{
		pMasterContext->recordInitial.offset		= pMasterContext->lastRecordEnt.offset;
		pMasterContext->recordInitial.time			= pMasterContext->lastRecordEnt.time;
#ifdef META_BUILD_MHA
			/*	The append should start from one packet after the end of what was ALREADY
				recorded on disk - thus need to add one to packet and time */
			XI64Add(&pMasterContext->recordInitial.offset, &pMasterContext->recordInitial.offset, &One64);
			XI64Add(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &One64);

			META_PRINT_DEBUG_2(
				"Adding one to recordInitial packet and time, so start of append"
				"will be after what was alreay recorded on disk: recordInitial.offset=%s, "
				"recordInitial.time=%s",
				MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer2));
#endif
	}
	else
	{
		pMasterContext->recordInitial.offset		= initialPacketNum;

		/*
		  If we retained no entries, the initial time is the Index Time Base.
		 */
		if (pMasterContext->numEntries == 0U)
		{
			pMasterContext->recordInitial.time = pMasterContext->indexTimeBase;
		}
		/*
		  If the time or offset of the last entry is 0, the initial time is 1 more
		  (adjusted for the Index Time Base).
		 */
		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		else if ((XI64Equal0(&pMasterContext->lastRecordEnt.offset)) ||
				 (XI64Equal0(&pMasterContext->lastRecordEnt.time)))
		/*lint +esym(960, 12.4) */
		{
			XI64SetLong(&pMasterContext->recordInitial.time, 0, 1U);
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
	}

	pMasterContext->appendBeforePadding.offset	= pMasterContext->recordInitial.offset;
	pMasterContext->appendBeforePadding.time		= pMasterContext->recordInitial.time;

	META_PRINT_DEBUG_2( "initial time %s, packet %s.",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));

	MetaUtlSetInvalidUI64(&pMasterContext->lastRaspEvent.time);

	/* bExpectRecordFirstEntry is set to false since an index entry is allready stored at lastRecordEnt */
	pMasterContext->bExpectRecordFirstEntry = XFALSE;

	pMasterContext->bPacketsAlreadyAdded = XFALSE;

    pMasterContext->bFirstEntryWasRecorded = XFALSE;

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

#ifdef META_BUILD_FUSION
/*===========================================================================*/
META_STATUS MetaIndexSetNumPacketsToAdd		(	META_CONTEXT		masterConHandle,
												META_PACKET_NUM		lastOrigRecordedPkt,
												META_PACKET_NUM     numPktsToAdd,
												META_PACKET_NUM    *pLastPktBeforePadding,
												META_PACKET_NUM    *pLastPktAfterPadding)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexSetNumPacketsToAdd");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	XI64					totalNumPkts;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		if (pMasterContext->bPacketsAlreadyAdded == XTRUE)
		{
			META_PRINT_WARN_1( "con=0x%lx: "
				"bPacketsAlreadyAdded is XTRUE - NOT ADDING MORE PACKETS",
				masterConHandle);
		}
		else
		{
			/*
				SANITY CHECK: make sure that lastOrigRecordedPkt that was passed to
				us is the same as what we have (to ensure we are in sync with
				mediastreamer)
			*/
			if(pLastPktBeforePadding)
			{
				XI64Set(pLastPktBeforePadding, &pMasterContext->lastRecordEnt.offset);
			}

			if (XI64Equal(&pMasterContext->lastRecordEnt.offset, &lastOrigRecordedPkt) != XTRUE)
			{
				META_PRINT_WARN_3( "con=0x%lx: "
					"value of lastOrigRecordedPkt=%s differs from value of "
					"pMasterContext->lastRecordEnt.offset = %s",
					masterConHandle,
					MetaUtlXi64ToHex(lastOrigRecordedPkt, hex64Buffer),
					MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2)
					);
				/*
					Set numPacketsToAdd to be the number we have to add to our total
					in order to get to the MS total
				*/
				XI64Add(&totalNumPkts, &lastOrigRecordedPkt, &numPktsToAdd);
				XI64Sub(&pMasterContext->numPacketsToAdd,&totalNumPkts,&pMasterContext->lastRecordEnt.offset);

				META_PRINT_DEBUG_5( "con=0x%lx: "
					"Requested to add %s pkts to lastOrigRecordedPkt=%s. Really adding %s pkts to "
					"pMasterContext->lastRecordEnt.offset = %s",
					masterConHandle,
					MetaUtlXi64ToHex(numPktsToAdd, hex64Buffer),
					MetaUtlXi64ToHex(lastOrigRecordedPkt, hex64Buffer2),
					MetaUtlXi64ToHex(pMasterContext->numPacketsToAdd, hex64Buffer3),
					MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer4)
					);
			}
			else
			{
				pMasterContext->numPacketsToAdd = numPktsToAdd;
			}

			/*
				Note that if this was called after prepareRecordNotify, recordInitial was
				already updated to lastRecordEnt.  But lastRecordEnt hasn't changed
				since then, thus it is ok to do the addition below.
			*/

			XI64Add(&(pMasterContext->recordInitial.offset),
					&(pMasterContext->lastRecordEnt.offset),
					&(pMasterContext->numPacketsToAdd));


			if(pLastPktAfterPadding)
			{
				XI64Set(pLastPktAfterPadding, &pMasterContext->recordInitial.offset);
			}

			META_PRINT_DEBUG_3(
				" mCon[0x%lx]"
				"LastPktBeforePadding %s, "
				"LastPktAfterPadding  %s",
				pMasterContext->masterConHandle,
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer3),
				MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer4));


			/*
				New time should be old time + 1, since the null packets that
				are added are not played, so the next "played" time of the
				append is the last time + 1. it should be done only if numPacketToAdd != 0
			*/
			if (XI64GR(&(pMasterContext->numPacketsToAdd), &Zero64))
			{
				XI64Add(&(pMasterContext->recordInitial.time), &(pMasterContext->lastRecordEnt.time),&One64);
			}
			else
			{
				pMasterContext->recordInitial.time = pMasterContext->lastRecordEnt.time;
			}


			META_PRINT_DEBUG_5(
							"Con 0x%lx updated recordInitial.offset to %s "
							"(lastRecordEnt.offset=%s + pMasterContext->numPacketsToAdd=%s)"
							" pMasterContext->recordInitial.time=%s",
							masterConHandle,
							MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
							MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2),
							MetaUtlXi64ToHex(pMasterContext->numPacketsToAdd, hex64Buffer3),
							MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer4));

			/*
				Set numPacketsToAdd to be 0 so that it will be cleared for next time
				around.
			*/
			XI64SetLong(&pMasterContext->numPacketsToAdd,0,0U);
			pMasterContext->bPacketsAlreadyAdded = XTRUE;
		}

		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return(status);
}
#endif /* META_BUILD_FUSION */

#ifdef META_BUILD_MHA
/*===========================================================================*/
META_STATUS MetaIndexUpdateRecInitialPktAndTime(META_CONTEXT		masterConHandle,
												META_PACKET_NUM		recInitialPkt,
												META_TIME			recInitialTime)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*	Get the Context, returning failure on error. */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		XI64Set(&(pMasterContext->recordInitial.offset), &recInitialPkt);
		XI64Set(&(pMasterContext->recordInitial.time), &recInitialTime);

		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return status;
}
#endif /* META_BUILD_MHA */

/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeByMaster(
												 META_CONTEXT		masterConHandle,
												 META_PACKET_NUM	*pLastPacket,
												 META_TIME			*pLastTime)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	  Get the Context, returning failure on error.
	 */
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
		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return status;
}

#ifdef META_BUILD_UNUSED
/*===========================================================================*/
META_STATUS MetaIndexGetLastRecordedPacketAndTimeWithPaddingByMaster(
										META_CONTEXT		masterConHandle,
										META_PACKET_NUM		*pLastPacket,
										META_TIME			*pLastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetLastRecordedPacketAndTimeWithPaddingByMaster");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_PACKET_NUM			lastPacket;
	META_TIME				lastTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	/*
	Get the Context, returning failure on error.
	*/
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		if(XI64GR(&pMasterContext->recordInitial.offset, &pMasterContext->lastRecordEnt.offset))
		{
			META_PRINT_WARN_2(
				"recordInitial.offset=%s is greater "
				"than lastRecordEnt.offset=%s, returning recordInitial.offset",
				MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));

			XI64Set(&lastPacket, &(pMasterContext->recordInitial.offset));
			XI64Set(&lastTime, &(pMasterContext->recordInitial.time));
		}
		else
		{
			XI64Set(&lastPacket, &(pMasterContext->lastRecordEnt.offset));
			XI64Set(&lastTime, &(pMasterContext->lastRecordEnt.time));
		}
		if(pLastPacket)
		{
			XI64Set(pLastPacket, &lastPacket);
		}
		if(pLastTime)
		{
			XI64Set(pLastTime, &lastTime);
		}
		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return status;
}
#endif /* META_BUILD_FUSION */


/*===========================================================================*/
META_STATUS MetaIndexIsEntrySaved(META_CONTEXT	masterConHandle,
								  XBOOL	       *pbEntryHasBeenSaved)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);
	if (status == META_SUCCESS)
	{
		if(pMasterContext->numEntries == 0U)
		{
			*pbEntryHasBeenSaved = XFALSE;
		}
		else
		{
			*pbEntryHasBeenSaved = XTRUE;
		}
	}

	if(status == META_SUCCESS)
	{
		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return status;
}

/*===========================================================================*/
META_STATUS MetaIndexTruncateByPacket(META_CONTEXT			masterConHandle,
									  META_PACKET_NUM		lastPacketNum,
									  META_TIME				lastTime)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexTruncateByPacket");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	XBOOL					bSemaphoreAcquired;
	META_PTS				ptsAfterTruncatePkt;
	META_INDEX_TYPE			entryType;

	/*
	  Get the Context
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status != META_SUCCESS)
	{
		bSemaphoreAcquired = XFALSE;
	}
	else
	{
		bSemaphoreAcquired = XTRUE;
		status = MetaIndexFlushRecord(masterConHandle);
		if (META_SUCCESS != status)
		{
			META_PRINT_ERROR_2(
				"(con=0x%lx) : MetaIndexFlushRecord failed!, StatusCode=0x%x",
				masterConHandle,
				status);
		}
		else
		{
			MetaUtlSetInvalidUI64(&ptsAfterTruncatePkt);
			status = truncateByPacket(pMasterContext, lastPacketNum, lastTime, &ptsAfterTruncatePkt);
		}
	}


	if (status == META_SUCCESS)
	{
		if (!XI64Equal(&lastPacketNum, &Zero64))
		{
			entryType = META_ENTRY_TYPE_TIME;
			if (!MetaUtlTestInvalidUI64(&ptsAfterTruncatePkt))
			{
				entryType |= META_ENTRY_TYPE_PTS;
			}
			status =  recordAbsEntry(pMasterContext,
									 lastTime,  /* time */
									 lastPacketNum,  /* offset */
									 entryType,
									 0U,
									 ptsAfterTruncatePkt);

			if (status != META_SUCCESS)
			{
				META_PRINT_ERROR_2(
					"recordAbsEntry con=0x%lx returned error = %d",
					masterConHandle,
					status);
			}
		}
	}


	if (bSemaphoreAcquired == XTRUE)
	{
		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaIndexOpenPlay	(META_CONTEXT   playConHandle,
								 META_FILE_OFF	descFileOffset,
								 META_FILE_OFF	descFileEnd,
								 META_INDEX_NUM	bufferEntries)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexOpenPlay");

    META_STATUS		    status;
    INDEX_PLAY_CONTEXT	   *pPlayContext;
    INDEX_MASTER_CONTEXT   *pMasterContext;
    CONTENT_INDEX_DESC	   *pPlayDsc;
    META_FILE_OFF	    baseOffset;
    META_FILE_OFF	    endOffset;
    META_BUFFER_OFF	    bufferWidth;
	unsigned int			i;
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
	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
    }

    /*
      Make buffer large enough for max Entries, and open it.  Assume that an
      Entry in MSB format will be no larger than one that this version writes.
    */
    bufferWidth = bufferEntries * EntryMsbLen;
    META_PRINT_DEBUG_3( "(con=0x%lx, entries=%lu) using buffer width %lu.",
		   playConHandle,
		   bufferEntries,
		   bufferWidth);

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
		    return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}


		/*
		  We must open the play buffer, after reading the context descriptor, since MetaOpenPlayBuffer
		  depends on meta_mit, and meta_mit depends on context descriptor.
		*/
		if ((status = MetaOpenPlayBuffer(playConHandle,
							 META_INDEX_FILE,
							 bufferWidth,
							 &baseOffset,
							 &endOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}


		/*
		  Set the Entries information.
		*/
		if ((status = setContextEntries(playConHandle, pMasterContext, baseOffset, endOffset)) != META_SUCCESS)
		{
		    return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}

		/*
		  Getting the offset of the type in the index entry.
		  If this is an old recording that has no index entry type then
		  the offset is invalidated. This is done for backward compatibility.
		*/
		if ((status = MetaUtlGetFieldOffset (&pMasterContext->entryMsbHead[1],
											 (unsigned int)(pMasterContext->entryMsbHead[0]),
						     FIELD_ENTRY_TYPE,
						     (unsigned int *)&pMasterContext->typeOffset)) != META_SUCCESS)
		{
		    META_PRINT_DEBUG_0( "playback has no type field in the index entry!");
		    pMasterContext->typeOffset = INVALID_OFFSET;
		}
    }
	else
	{
		/*
		  We must open the play buffer, after reading the context descriptor, since MetaOpenPlayBuffer
		  depends on meta_mit, and meta_mit depends on context descriptor.
		*/
		if ((status = MetaOpenPlayBuffer(playConHandle,
							 META_INDEX_FILE,
							 bufferWidth,
							 &baseOffset,
							 &endOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
		for (i = 1U;
		        (i < NUM_DESC_PLAYBACK_ENTRIES)
			 && ((pMasterContext->firstAvailEnt.entryNumber + i)
				 <= pMasterContext->numEntries);
			 i++)
		{
		    pPlayDsc = &pPlayContext->lastPlayDsc[i];
		    pPlayDsc->entryNumber = pMasterContext->firstAvailEnt.entryNumber + i;
		    if ((status = readPlaybackEntry(playConHandle,
						    pMasterContext,
						    pPlayDsc->entryNumber,
						    META_INDEX_TYPE_ANY,
						    &pPlayDsc->indexEntry)) != META_SUCCESS)
		    {
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		    }
		}
    }

    return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaIndexDivideRecord	(META_CONTEXT			srcMstrConHandle,
									 META_CONTEXT			dstMstrConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_PACKET_NUM		sourcePacket)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexDivideRecord");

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
	XULONG						headLen;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO			srcMstrConInfo;
	MASTER_CONTEXT_INFO			dstMstrConInfo;

	/*
	  First compute the Destination's Index Time Base.
	 */
	XI64SetLong(&packetNum, 0, 0U);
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
		return(releaseContext(srcMstrConHandle, metaStatus, XTRUE));
	}

	/*
	  Get the source Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(srcMstrConInfo.playConHandle, META_NULL_HANDLE, &pSrcPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus, XTRUE));
	}

	/*
	  We shouldn't try to divide a recording with a different Decriptors
	  Version.
	 */
	if (pSrcMstrContext->descVersion != DESCRIPTORS_VER)
	{
		META_PRINT_FATAL_2( "Context %u has Descriptors Version %u!",
					  srcMstrConHandle,
					  pSrcMstrContext->descVersion);
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_DESCRIPTOR, XTRUE));
	}

	/*
	  Check that the Divide Point isn't before latest Cut Point or after the
	  current end of the recording.
	 */
	if (!XI64GE(&sourcePacket, &pSrcMstrContext->cutPointPacketNum))
	{
		META_PRINT_FATAL_2( "Source start %s before Cut Point %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
	}
	if (XI64GE(&sourcePacket, &pSrcMstrContext->lastRecordEnt.offset))
	{
		META_PRINT_FATAL_2( "Source start %s not before recording end %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->lastRecordEnt.offset, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
	}

	/*
	  Check that we have at least 2 Entries in srcMstrConHandle.
	 */
	if (pSrcMstrContext->numEntries < 2)
	{
		META_PRINT_FATAL_1( "Only %u entries in source Index File!",
					  pSrcMstrContext->numEntries);
		return(releaseContext(srcMstrConHandle, META_FAILURE, XTRUE));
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
		return(releaseContext(srcMstrConHandle, metaStatus, XTRUE));
	}

	/*
	  Get the Destination Context, returning failure on error.  Initialize it
	  from the Source Context, modifying fields as required.
	 */
	if ((metaStatus = getMasterContext(dstMstrConHandle, &pDstMstrContext)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus, XTRUE));
	}

	/*
	  Get the destination Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(dstMstrConHandle, XFALSE, &dstMstrConInfo)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Get the destination Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(dstMstrConInfo.playConHandle, META_NULL_HANDLE, &pDstPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	memcpy(pDstMstrContext, pSrcMstrContext, sizeof(*pDstMstrContext));
	pDstMstrContext->masterConHandle = dstMstrConHandle;
	/*
	  Initializing the minimal play context of the destination
	 */
	memset(pDstPlayContext, 0, sizeof(*pDstPlayContext));
	pDstPlayContext->playConHandle	= dstMstrConInfo.playConHandle;

	pDstMstrContext->numEntries	= pLowScanDsc->entryNumber - 1U;
	if (   (pDstMstrContext->firstPostCutEnt.entryNumber > pDstMstrContext->numEntries)
		|| (pDstMstrContext->firstPostCutEnt.entryNumber == META_NULL_HANDLE))
	{
		pDstMstrContext->firstPostCutEnt.entryNumber = pDstMstrContext->numEntries + 1U;
	}

	XI64Add(&pDstMstrContext->indexTimeBase, &pDstMstrContext->indexTimeBase, &indexTimeBase);

	/*
	  Write the Destination Context Descriptor MSB Header to the Descriptors File
	  Buffer, followed by the Descriptor itself in MSB format.
	 */
	headLen	= RecContextMsbHead[0] + 1U;
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle,
											META_DESC_FILE,
											&RecContextMsbHead,
											headLen,
											descFileOffset)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaUtlStructToMsb(pDstMstrContext,
										 contextFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle,
											META_DESC_FILE,
											msbBuffer,
											RecContextMsbLen,
											pDstMstrContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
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
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaOpenPlayBuffer(dstMstrConInfo.playConHandle, META_INDEX_FILE, 0, NULL, NULL)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Cut the Source Context at the Divide Point, setting firstAvailEnt to the
	  first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, ((XULONG)(pDstMstrContext->entryMsbLen) - 1U));
	XI64Add(&numEntries64, &numEntries64, &sourceBase);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pSrcMstrContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		META_PRINT_FATAL_1( "Invalid Source base offset %s!",
					  MetaUtlXi64ToHex(sourceBase, hex64Buffer));
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_FAILURE, XTRUE), XTRUE));
	}
	pSrcMstrContext->cutPointPacketNum = sourcePacket;
	pSrcMstrContext->firstAvailEnt.entryNumber += META_BASE_HANDLE;
	if ((metaStatus = readPlaybackEntry(pSrcPlayContext->playConHandle,
										pSrcMstrContext,
										pSrcMstrContext->firstAvailEnt.entryNumber,
										META_INDEX_TYPE_ANY,
										&pSrcMstrContext->firstAvailEnt.indexEntry)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if (pSrcMstrContext->firstPostCutEnt.entryNumber <= pLowScanDsc->entryNumber)
	{
		pSrcMstrContext->firstPostCutEnt.entryNumber = pSrcMstrContext->numEntries + 1U;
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
		META_PRINT_FATAL_0( "Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaWriteRecordBuffer(srcMstrConHandle,
											META_DESC_FILE,
											msbBuffer,
											RecContextMsbLen,
											pDstMstrContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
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
		if ((metaStatus = recordEntry(pDstMstrContext, &pLowScanDsc->indexEntry, XFALSE)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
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
		if((metaStatus = MetaIndexGetInterpolation(pLowScanDsc->indexEntry.offset,
										  pHighScanDsc->indexEntry.offset,
										  indexEntry.offset,
										  pLowScanDsc->indexEntry.time,
										  pHighScanDsc->indexEntry.time,
										  &indexEntry.time)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
		}
		if ((metaStatus = recordEntry(pDstMstrContext, &indexEntry, XFALSE)) != META_SUCCESS)
		{
			return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
		}
	}

	return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,META_SUCCESS, XTRUE), XTRUE));
}
#endif

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaIndexResetTimeBase	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexResetTimeBase");

	META_STATUS					metaStatus;
	INDEX_MASTER_CONTEXT	   *pMasterContext;
	INDEX_PLAY_CONTEXT		   *pPlayContext;
	CONTENT_INDEX_DESC		   *pPlayDsc;
	XUCHAR						msbBuffer[200];
	META_PACKET_NUM				packetNum;
	META_TIME					indexTimeBase;
	META_INDEX_NUM				i;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
#endif
	MASTER_CONTEXT_INFO		    masterConInfo;

	/*
	  First compute the change in the recording's Time Base.
	 */
	XI64SetLong(&packetNum, 0, 0U);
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
		return(releaseContext(masterConHandle, metaStatus, XTRUE));
	}

	/*
	  If there an active playback this is an error
	 */
	if (   (   (masterConInfo.contextModes & META_RECORD_MODE)
			&& (masterConInfo.playbackCounter > 1U))
		|| (   (!(masterConInfo.contextModes & META_RECORD_MODE))
			&& (masterConInfo.playbackCounter >= 1U)))
	{
		META_PRINT_FATAL_0( "Currently playing!");
		return(releaseContext(masterConHandle, META_FAILURE, XTRUE));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, metaStatus, XTRUE));
	}

	/*
	  Update the recording's Time Base and dependent fields.
	 */
	META_PRINT_DEBUG_3( "(con=0x%lx): Adding %s to base %s.",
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
		XI64SetLong(&pMasterContext->lastRecordEnt.time, 0, 0U);
	}
	if (XI64GE(&pMasterContext->firstAvailEnt.indexEntry.time, &indexTimeBase))
	{
		XI64Sub(&pMasterContext->firstAvailEnt.indexEntry.time, &pMasterContext->firstAvailEnt.indexEntry.time, &indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->firstAvailEnt.indexEntry.time, 0, 0U);
	}
	if (XI64GE(&pMasterContext->firstPostCutEnt.indexEntry.time, &indexTimeBase))
	{
		XI64Sub(&pMasterContext->firstPostCutEnt.indexEntry.time, &pMasterContext->firstPostCutEnt.indexEntry.time, &indexTimeBase);
	}
	else
	{
		XI64SetLong(&pMasterContext->firstPostCutEnt.indexEntry.time, 0, 0U);
	}
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		i = pMasterContext->numEntries;
	}
	else
	{
		i = NUM_DESC_PLAYBACK_ENTRIES;
	}
	while (--i >= 0U)
	{
		pPlayDsc = &pPlayContext->lastPlayDsc[i];

		if (XI64GE(&pPlayDsc->indexEntry.time, &indexTimeBase))
		{
			XI64Sub(&pPlayDsc->indexEntry.time, &pPlayDsc->indexEntry.time, &indexTimeBase);
		}
		else
		{
			XI64SetLong(&pPlayDsc->indexEntry.time, 0U, 0U);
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
		META_PRINT_FATAL_0( "Descriptor MSB error!");
		return(releaseContext(masterConHandle, metaStatus, XTRUE));
	}
	if ((metaStatus = MetaWriteRecordBuffer(masterConHandle,
											META_DESC_FILE,
											msbBuffer,
											RecContextMsbLen,
											pMasterContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, metaStatus, XTRUE));
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}
#endif
/*===========================================================================*/
META_STATUS MetaIndexRaspEvent	(META_CONTEXT			masterConHandle,
								 META_TIME				eventTime,
								 META_PACKET_NUM		eventOffset,
								 META_PTS				pts)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexRaspEvent");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_INDEX_ENTRY		indexEntry;
	META_TIME				timeSinceTarget;
	META_TIME				precedingBeforeTarget;
	MASTER_CONTEXT_INFO 	masterConInfo;
	META_INDEX_ENTRY		tmpIndexEntry;
	META_ERROR_REASON		errorReason;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		status = MetaUtlGetMasterContextInfo(masterConHandle,XFALSE,&masterConInfo);
		if (status != META_SUCCESS)
		{
			META_PRINT_WARN_3  ("MetaUtlGetMasterContextInfo failed (status= %d %s), context 0x%lx",
								status,
								MetaUtlStatusToString(status),
								masterConHandle);
			return(status);
		}
	}

	if	(	(status == META_SUCCESS)
		&&	(META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		)
	{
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
		indexEntry.frameLength = 0U;		        /* the length of the frame is not known */
		indexEntry.pts = pts;

		/*
		  If this is the first event in the recording, record this as an Entry and
		  initialize the target for the next one.
		 */
		if (MetaUtlTestInvalidUI64(&pMasterContext->lastRaspEvent.time))
		{
			/*	Check if the first entry we are about to save is at packet zero/ append point -
				if not create one at packet zero, time zero / append point	*/
			if (!XI64Equal0(&eventOffset))
			{
				META_PRINT_WARN_5(	"(con=0x%lx): 1st entry is not at packet zero: eventOffset=%s, eventTime=%s, "
									"saving an entry at: recordInitial.offset=%s, recordInitial.time=%s",
									masterConHandle,
									MetaUtlXi64ToHex(eventOffset, hex64Buffer),
									MetaUtlXi64ToHex(eventTime, hex64Buffer2),
									MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer3),
									MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer4));

				XI64Set(&tmpIndexEntry.time, &pMasterContext->recordInitial.time);
				XI64Set(&tmpIndexEntry.offset, &pMasterContext->recordInitial.offset);
				tmpIndexEntry.type	= META_INDEX_TYPE_TIME;
				tmpIndexEntry.frameLength = 0U;
				MetaUtlSetInvalidUI64(&tmpIndexEntry.pts);

				status = recordEntry(pMasterContext, &tmpIndexEntry, XFALSE);
			}

			status = recordEntry(pMasterContext, &indexEntry, XFALSE);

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
				META_PRINT_ERROR_2(
					"Packet %s not after previous %s!",
					MetaUtlXi64ToHex(indexEntry.offset, hex64Buffer),
					MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
				return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
			}
			if (!XI64GE(&indexEntry.time, &pMasterContext->lastRaspEvent.time))
			{
				META_PRINT_ERROR_2(
					"Time %s before previous %s!",
					MetaUtlXi64ToHex(indexEntry.time, hex64Buffer),
					MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.time, hex64Buffer2));
				return(releaseContext(masterConHandle, META_FAIL_INVALID_TIME, XTRUE));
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
				/* the below condition doesn't have side effect in the right hand */
				/*lint -save -esym(960, 12.4) */
				if (	(XI64GE(&precedingBeforeTarget, &timeSinceTarget))
					||	(XI64Equal(&pMasterContext->lastRaspEvent.offset, &pMasterContext->lastRecordEnt.offset))
					||	(XI64Equal(&pMasterContext->lastRaspEvent.time, &pMasterContext->lastRecordEnt.time))
				   )
				/*lint +esym(960, 12.4) */
				{
					status = recordEntry(pMasterContext, &indexEntry, XFALSE);
				}
				else
				{
					status = recordEntry(pMasterContext, &pMasterContext->lastRaspEvent, XFALSE);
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
			META_PRINT_WARN_2( "New target %s before rasp event %s!",
						  MetaUtlXi64ToHex(pMasterContext->targetAccessPoint, hex64Buffer),
						  MetaUtlXi64ToHex(indexEntry.time, hex64Buffer2));
			/*
			 If lastRaspEvent recorded, record also the new event.
			 */

			/* the below condition doesn't have side effect in the right hand */
			/*lint -save -esym(960, 12.4) */
			if (!(XI64Equal(&indexEntry.offset, &pMasterContext->lastRecordEnt.offset)) &&
			   (!(XI64Equal(&indexEntry.time, &pMasterContext->lastRecordEnt.time))))
			/*lint +esym(960, 12.4) */
			{
				status = recordEntry(pMasterContext, &indexEntry, XFALSE);

			}
			XI64Add(&pMasterContext->targetAccessPoint, &indexEntry.time, &AccessPointInterval);
		}

		pMasterContext->lastRaspEvent = indexEntry;

	}

	status = releaseContext(masterConHandle, status, XTRUE);

	/*
	  	wp85.1 specifies to raise MSSI object for disk_write and disk_out_of_space errors
		and any other fatal error must fail the activity
		MetaReportRecordError will call meta_prp which will raise the MSSI object or fail
		the activity accordingly
	*/
	if (status != META_SUCCESS)
	{
		if (	(status == META_FAIL_DISK_READ)
			 ||	(status == META_FAIL_DISK_WRITE)
			 ||	(status == META_FAIL_DISK_OUT_OF_SPACE)
		   )
		{
			errorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		}
		else
		{
			errorReason = META_ERROR_REASON_INTERNAL_FAILURE;
		}

		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e534 */
		MetaReportRecordError(	masterConHandle,
								META_ERROR_CONTEXT_FAILURE,
								status,
								eventOffset,
								eventTime,
								errorReason
								);
		/*lint +e534 */
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaIndexRecordUniqueAbsEntry	(META_CONTEXT			masterConHandle,
										 META_TIME				entryTime,
										 META_PACKET_NUM		entryOffset,
										 META_ENTRY_TYPE		entryType,
											 XULONG					frameLength)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexRecordUniqueAbsEntry");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	int						indexOfEntryToRecord;
	int						indexOfLastCachedEntry;
	XBOOL					bSaveEntry;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	META_PRINT_DEBUG_3(
					"con 0x%lx  entryTime %s  entryOffset %s",
					masterConHandle,
					MetaUtlXi64ToHex(entryTime, hex64Buffer),
					MetaUtlXi64ToHex(entryOffset, hex64Buffer2)
					);
	bSaveEntry 				= XFALSE;
	indexOfEntryToRecord	= 0;  /* initialized to prevent lint warning */
	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		/*
			if this entry packet is bigger than lastRecordedEntry then save
			it in our cache, otherwise ignore it and do nothing
		*/
		if (XI64GR(&entryOffset,&(pMasterContext->lastRecordEnt.offset)))
		{
			/* Find entry in cache to save it in */
			indexOfEntryToRecord = pMasterContext->firstFreeEntryToRecord;

			/*
				Check to make sure that the entry we are about to save is larger than
				anything saved so far in the cache.  Since the cache is in ascending order,
				just check that it is larger than the last entry.
			*/
			/*	Get the index of the last entry that was recorded */
			META_IND_SET_TO_LAST_CACHED_ENTRY(indexOfEntryToRecord, indexOfLastCachedEntry);

			/*	Make sure there was really an entry cached in that spot */
			if (!(MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[indexOfLastCachedEntry].offset))))
			{
				/* make sure this entry is really greater than the last cached entry */
				if (XI64GR(&entryOffset,&(pMasterContext->entryToRecord[indexOfLastCachedEntry].offset)))
				{
					/*
						Check to make sure that the entry we are about to use is not being used.
						If it is being used, it means we have wrapped around
						and the cache is full.
					*/
					if (!(MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset))))
					{
						/*
						  The entry is used. The cache is full.  So record the first entry of the cache to
						  make room in the cache for this entry.  If a real rasp event comes in later that
						  has offset less than the one we recorded, then we will "drop" that rasp event
						  and not notify about it.
						*/
						META_PRINT_WARN_4(
									"con 0x%lx entryTime %s entryOffset %s"
									"Cache of %d is full, recording first entry of cache!",
									masterConHandle,
									MetaUtlXi64ToHex(entryTime, hex64Buffer),
									MetaUtlXi64ToHex(entryOffset, hex64Buffer2),
									MAX_NUM_ENTRIES_TO_CACHE
									);
						/*
						  call recordEntry to save first entry of cache
						*/
						status = recordEntry(pMasterContext, &(pMasterContext->entryToRecord[indexOfEntryToRecord]), XTRUE);
						if (status != META_SUCCESS)
						{
							META_PRINT_ERROR_1(
									"failed call to recordEntry, status = 0x%x",
									status);
						}
						else
						{
							/*updating the firstEntryToRecord since it not updated at recordEntry in case of saving cache entry */
							pMasterContext->firstEntryToRecord = (pMasterContext->firstEntryToRecord+1)%MAX_NUM_ENTRIES_TO_CACHE;
						}
					}
					/* save the entry in the cache */
					if (status == META_SUCCESS)
					{
						bSaveEntry = XTRUE;
					}
				}
				else
				{
					META_PRINT_DEBUG_2(
								"packet %s is NOT bigger "
								"than last entry saved in cache %s; not saving it",
								MetaUtlXi64ToHex(entryOffset, hex64Buffer),
								MetaUtlXi64ToHex(pMasterContext->entryToRecord[indexOfLastCachedEntry].offset, hex64Buffer2)
								);
				}
			}
			else
			{
				/* There are no entries yet.  Save this entry in the cache */
				bSaveEntry = XTRUE;
			}



		}
		else
		{
			/*
				If we got here, it means that a new rasp entry has been recorded since
				the calling function called here.  In this case we return a specific status
				so the calling function will know to call MetaIndexGetLastRecordedPacketAndTimeByMaster
				to get the packet and time.
				This does NOT indicate error.
			*/
			META_PRINT_DEBUG_0(
						"packet is NOT bigger "
						"than lastRecordedEntry; returning META_FAIL_INVALID_PACKET_NUM");
			status = META_FAIL_INVALID_PACKET_NUM;
		}

		if (	(status == META_SUCCESS)
			 &&	(bSaveEntry == XTRUE)
			 )
		{
			/* save entry at indexOfEntryToRecord */
			XI64Set(&(pMasterContext->entryToRecord[indexOfEntryToRecord].time), &entryTime);
			XI64Set(&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset), &entryOffset);
			pMasterContext->entryToRecord[indexOfEntryToRecord].type		  = (META_INDEX_TYPE)entryType;
			pMasterContext->entryToRecord[indexOfEntryToRecord].frameLength = frameLength;
			META_PRINT_DEBUG_3(
						"saving in entryToRecord[%d], time=%s, pkt=%s",
						indexOfEntryToRecord,
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[indexOfEntryToRecord].time, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[indexOfEntryToRecord].offset, hex64Buffer2));

			/*
				Update firstFreeEntryToRecord, wrapping around in cyclic array if needed
			*/
			pMasterContext->firstFreeEntryToRecord = (pMasterContext->firstFreeEntryToRecord + 1)%MAX_NUM_ENTRIES_TO_CACHE;
		}

		if (status == META_FAIL_INVALID_PACKET_NUM)
		{
			status = releaseContext(masterConHandle, status, XFALSE);
		}
		else
		{
			status = releaseContext(masterConHandle, status, XTRUE);
		}
	}

	return(status);
}


/*===========================================================================*/
META_STATUS MetaIndexRecordEntry	(META_CONTEXT			masterConHandle,
									 META_TIME				entryTime,
									 META_PACKET_NUM		entryOffset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength,
									 META_PTS				pts)
{
	META_STATUS				status;
	META_STATUS				newStatus;
	META_STATUS				statusToReturn;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	META_INDEX_ENTRY		indexEntry;
	META_ERROR_REASON		errorReason;

	newStatus = META_SUCCESS;
	/*
	  Get the Context, returning failure on error.
	 */
	status = getMasterContext(masterConHandle, &pMasterContext);

	if (status == META_SUCCESS)
	{
		/*
		  Generate an Index Entry from the parameters, converting them to be from
		  the start of the initial Recording.
		 */
		XI64Add(&indexEntry.time, &entryTime, &pMasterContext->recordInitial.time);
		XI64Add(&indexEntry.offset, &entryOffset, &pMasterContext->recordInitial.offset);
		indexEntry.type		   = (META_INDEX_TYPE)entryType;
		/*
			!!!!! 11/08/11 Workaround for MSCQ738273 - IFrame TM not working in DRM on appended recording !!!!!

			This workaround is only relevant for DRM project (where there is no NDS CA).
			In DRM, there is secondary scrambling which "prevents" the MS from saving the last partial LCM.
			Saving this partial LCM will force the MS to add null padding, but the null padding will not have
			secondary scrambling and this will result in having "garbage" during playback. So, in DRM the
			last partial LCM is discarded.

			In DRM in case of append we don't expect MS to add null padding (because they are already LCM aligned).
			BUT this can also be the case in NON DRM platforms in case by chance the recording ends LCM aligned.
			When recording is closed and MDI is called to truncate, MS subtract 1 packet from the truncate offset
			before it gives the offset to MDI. After that MS calls MFSUTIL_SetShrecEnd but MS gives 1 packet more
			than the truncate offset it gave MDI. MFS calls MDI but gets (offset-1) and thus saving the offset that way.
			When an Append starts and MS calls MFS to get the offset - it gets (offset-1) which is 1 packet short from
			being LCM aligned. As a result MS calls MDI with 1 null padding but with offset which is minus 2 packets
			from original offset (MS always subtract 1 packet before calling MDI).
			In this case MDI's lastRecordedEntry is already (offset-1) which is equal to (offset -2 + 1 null padding) -
			thus the value of RecordInitial and lastRecordedEntry doesn't change and both are THE SAME.
			So, when index entry is saved it is saved in one packet BEFORE its original offset.
			Since in DRM mpeg2 indexing is very accurate and each I-frame length is accurate -
			this is resulting in reporting the frame to end one packet before its real end.
			It is not seen in NON DRM platforms because the Iframe indexing is not accurate
			and usually the frame length is longer than it really is (we wait for RAI + PUSI + PUSI) -
			thus not having the problem of "shortening" the end of iframe by saving its beginning in one packet before....
		*/
#ifdef META_BUILD_ES_PES_INDEXING
		if (frameLength > 0)
		{
			frameLength = frameLength + 1;
		}
#endif
		indexEntry.frameLength = frameLength;
		indexEntry.pts		 = pts;

		status = recordEntry(pMasterContext, &indexEntry, XFALSE);

		/*
		 Recalculate the targetAccessPoint for the next access point and set the lastRaspEvent.
		 This is done in case the I-Frame detection module decides to have the rasp generate
		 the access points and not perform I-Frame detection.
		 */
		XI64Add(&pMasterContext->targetAccessPoint, &indexEntry.time, &AccessPointInterval);

		pMasterContext->lastRaspEvent = indexEntry;

		newStatus = releaseContext(masterConHandle, status, XTRUE);
	}

	/* return the "last" bad status if there was */
	if (newStatus != META_SUCCESS)
	{
		statusToReturn = newStatus;
	}
	else
	{
		statusToReturn = status;
	}

	/*
	  	wp85.1 specifies to raise MSSI object for disk_write and disk_out_of_space errors
		and any other fatal error must fail the activity
		MetaReportRecordError will call meta_prp which will raise the MSSI object or fail
		the activity accordingly
	*/
	if (status != META_SUCCESS)
	{
		if (	(status == META_FAIL_DISK_READ)
			 ||	(status == META_FAIL_DISK_WRITE)
			 ||	(status == META_FAIL_DISK_OUT_OF_SPACE)
		   )
		{
			errorReason = META_ERROR_REASON_LOW_LEVEL_DRIVER_FATAL_FAILURE;
		}
		else
		{
			errorReason = META_ERROR_REASON_INTERNAL_FAILURE;
		}

		/* We don't need the function's return value, so we ignore it */
		/*lint -save -e534 */
		MetaReportRecordError(	masterConHandle,
								META_ERROR_CONTEXT_FAILURE,
								status,
								entryOffset,
								entryTime,
								errorReason);
		/*lint +e534 */
	}

	/* the variable 'statusToReturn' was initialized */
	/*lint -save -e645 */
	return(statusToReturn);
	/*lint +e645 */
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
	META_DEBUG_DEFINE_FUNC("MetaIndexGetTime");

	META_STATUS				status;
	META_STATUS				endStatus;
	META_STATUS				tmpStatus;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	PLAY_CONTEXT_INFO	    playConInfo;
#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO	   masterConInfo;
	META_PACKET_NUM        startPkt;
	META_TIME		       startTime;
	META_PACKET_NUM        endPkt;
#endif
	META_TIME			   endTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	tmpStatus = META_SUCCESS;

	/*
		Initialize the following variables so that if it is not a real
		playback, the end boundaries will be treated as infinite
	*/

	MetaUtlSetInvalidUI64(&endTime);
#ifdef META_MFS_PLATFORM
	MetaUtlSetInvalidUI64(&endPkt);
	startPkt = Zero64;
	startTime = Zero64;
#endif

	META_PRINT_DEBUG_2(
					 "con 0x%lx offset %s",
					 playConHandle,
					 MetaUtlXi64ToHex(offset, hex64Buffer)
					 );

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
		META_PRINT_FATAL_2( "called on Context=0x%lx playback type=%d!",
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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

#ifdef META_MFS_PLATFORM
		/*
		  Get the Master Context Info, returning failure on error.
		 */
		if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}

		if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		{
#ifdef META_BUILD_MHA
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
														XFALSE,
														&offset,
														NULL,
														&startPkt,
														&startTime,
														&endPkt,
														&endTime)) != META_SUCCESS)
#else
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
														XTRUE,
														NULL,
														NULL,
														&startPkt,
														&startTime,
														&endPkt,
														&endTime)) != META_SUCCESS)
#endif
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}
#endif

	/*
	  If we don't yet have enough Entries to perform the algorithm, just return
	  a time of 0.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		XI64SetLong(pTime, 0, 0U);
		if (	(XI64GR(&offset, &Zero64))
#ifdef META_MFS_PLATFORM
			&&	(!XI64Equal(&startPkt, &offset))
#endif
			)
		{
			META_PRINT_DEBUG_2( "not enough entries to perform algorithm"
						" (need %d, have %lu), searching for an entry in cache",
						NUM_DESC_PLAYBACK_ENTRIES,
						pMasterContext->numEntries);
			/*
			If we don't have enough entries to perform algorithm, and we have entries in cache
			Search for the offset requested in the cache.
			*/
			status = metaIndexGetTimeFromCache(pMasterContext, offset, pTime);
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
		else
		{
			status = META_SUCCESS;
#ifdef META_MFS_PLATFORM
			*pTime = startTime;
			if (	XI64GR(&startPkt, &Zero64)
				&&	XI64Equal0(&offset))
			{
				status = META_WARN_BEFORE_BEGIN;
			}
#endif
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
	}

	/*
	  If the caller specified 'Invalid Value' and we have a valid "Last Recorded
	  Entry", return its time.
	 */

	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if (   (MetaUtlTestInvalidUI64(&offset))
		&& (!XI64Equal0(&pMasterContext->lastRecordEnt.offset))
	   )
	/*lint +esym(960, 12.4) */
	{
#ifdef META_MFS_PLATFORM
		/* If we have a valid end time than use it */
		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -e645 -esym(960, 12.4)*/
		if (   (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
			&& (!MetaUtlTestInvalidUI64(&endTime))
			&& (XI64GE(&(pMasterContext->lastRecordEnt.time),&endTime))
		   )
	   /*lint +esym(960, 12.4) */
		{
			*pTime = endTime;
		}
		else
		{
			/*
				The following print is to see that we got to the case of
				CQ 515957 - MDI: Black screen after trickmodes in RB on HD
				channel with recordings on 2 HD channels in background
			*/
			if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
				 && (XI64GR(&startTime, &(pMasterContext->lastRecordEnt.time)))
			   )
			{
				META_PRINT_DEBUG_3("CQ515957: con=0x%lx, startTime=%s is greater than lastRecordEnt.time = %s ",
								pMasterContext->masterConHandle,
								MetaUtlXi64ToHex(startTime, hex64Buffer),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer2));
			}

			metaIndexGetHighestTime(pMasterContext, endTime, pTime);

			/*lint -save -esym(960, 12.4) the below condition doesn't have side effect in the right hand*/
			if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
				 &&	(XI64GR(&endTime, pTime)
				 &&	(!MetaUtlTestInvalidUI64(&endTime)))
			   )
			/*lint +esym(960, 12.4) */
			{
				META_PRINT_ERROR_4( "con=0x%lx Time of vfile_end=%s is greater than shrec_end=%s (lastRecordEnt=%s)",
								playConHandle,
								MetaUtlXi64ToHex(endTime, hex64Buffer),
								MetaUtlXi64ToHex(*pTime, hex64Buffer2),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer3));
			}
		}
#else
		metaIndexGetHighestTime(pMasterContext, endTime, pTime);
#endif
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		/* the variable 'endPkt' was initialized */
		/*lint -save -e645 */
		if (!MetaUtlTestInvalidUI64(&endPkt))
		/*lint +e645 */
		{
			if (XI64GR(&offset, &endPkt))
			{
				META_PRINT_DEBUG_2(
						"offset %s is beyond end packet %s"
						" returning META_WARN_AFTER_END",
						MetaUtlXi64ToHex(offset, hex64Buffer),
						MetaUtlXi64ToHex(endPkt, hex64Buffer2));

				metaIndexGetHighestTime(pMasterContext, endTime, pTime);

				/*
					The following condition should never be true, as the function
					metaIndexGetHighestTime will return the greatest value <=endTime.  Since
					there will always be an entry (real or cache) at endTime, we expect it to
					return endTime, and thus the following condition will never be true.
				*/
				if (XI64GR(&endTime,pTime))
				{
					META_PRINT_ERROR_4( "con=0x%lx Time of vfile_end=%s is greater than shrec_end=%s, lastRecordEnt.offset=%s",
										playConHandle,
										MetaUtlXi64ToHex(endTime, hex64Buffer),
								MetaUtlXi64ToHex(*pTime, hex64Buffer2),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer3));
				}

				return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END, XTRUE));
			}
			else if (XI64Equal(&offset, &endPkt))
			{
				if (XI64GE(&(pMasterContext->lastRecordEnt.time),&endTime))
				{
					*pTime = endTime;
				}
				else
				{
					metaIndexGetHighestTime(pMasterContext, endTime, pTime);

					/*
						The following condition should never be true, as the function
						metaIndexGetHighestTime will return the greatest value <=endTime.
						Since there will always be an entry (real or cache) at endTime, we expect it to
						return endTime, and thus the following condition will never be true.
					*/
					if (XI64GR(&endTime,pTime))
					{
						META_PRINT_ERROR_4( "con=0x%lx Time of vfile_end=%s is greater than shrec_end=%s, lastRecordEnt.offset=%s",
								playConHandle,
								MetaUtlXi64ToHex(endTime, hex64Buffer),
								MetaUtlXi64ToHex(*pTime, hex64Buffer2),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer3));
					}
				}
				return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
			}
			else
			{
				/*
				  There is no any special care for this case
				  But Misra demands to add else after if-else-if statement
				*/
			}
		}
		/* the variables 'startPkt' and 'startTime' was initialized */
		/*lint -save -e645 */
		if (XI64GR(&startPkt, &offset))
		{
			if (XI64GE(&startTime, &(pMasterContext->firstAvailEnt.indexEntry.time)))
			/*lint +e645 */
			{
			*pTime = startTime;
			}
			else
			{
				META_PRINT_ERROR_3( "con=0x%lx Time of vfile_start=%s is less than shrec_start=%s",
									playConHandle,
									MetaUtlXi64ToHex(startTime, hex64Buffer),
									MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer2));
				*pTime = pMasterContext->firstAvailEnt.indexEntry.time;
			}
			return(releaseContext(playConInfo.masterConHandle, META_WARN_BEFORE_BEGIN, XTRUE));
		}
		else if (XI64Equal(&startPkt, &offset))
		{
			if (XI64GE(&startTime, &(pMasterContext->firstAvailEnt.indexEntry.time)))
			{
			*pTime = startTime;
			}
			else
			{
				META_PRINT_ERROR_3( "con=0x%lx Time of vfile_start=%s is less than shrec_start=%s",
									playConHandle,
									MetaUtlXi64ToHex(startTime, hex64Buffer),
									MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer2));
				*pTime = pMasterContext->firstAvailEnt.indexEntry.time;
			}
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
		}
		else
		{
			/*
			  There is no any special care for this case
			  But Misra demands to add else after if-else-if statement
			*/
		}
	}
#endif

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

	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if (!XI64GE(&offset, &pMasterContext->firstAvailEnt.indexEntry.offset) &&
		XI64Equal0(&pMasterContext->cutPointPacketNum))
	/*lint +esym(960, 12.4) */
	{
		status = MetaIndexGetInterpolation(pMasterContext->cutPointPacketNum,
		     					  pMasterContext->firstAvailEnt.indexEntry.offset,
								  offset,
								  pMasterContext->cutPointPacketNum,
								  pMasterContext->firstAvailEnt.indexEntry.time,
								  pTime);

		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
			META_PRINT_DEBUG_2(
					"offset %s is greater than highest offset %s"
					" returning META_WARN_AFTER_END",
					MetaUtlXi64ToHex(offset, hex64Buffer),
					MetaUtlXi64ToHex(pHighPlayDsc->indexEntry.offset, hex64Buffer2));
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

		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		if (XI64GR(&pMasterContext->indexTimeBase, &Zero64)	&&
		   !XI64GE(&pLowPlayDsc->indexEntry.offset, &pMasterContext->cutPointPacketNum) &&
            XI64Equal0(&pLowPlayDsc->indexEntry.time))
		/*lint +esym(960, 12.4) */
		{
			if ((status = MetaIndexGetInterpolation(pMasterContext->cutPointPacketNum,
										   pHighPlayDsc->indexEntry.offset,
										   offset,
										   Zero64,
										   pHighPlayDsc->indexEntry.time,
										   pTime)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}
		else
		{
			if ((status = MetaIndexGetInterpolation(pLowPlayDsc->indexEntry.offset,
										   pHighPlayDsc->indexEntry.offset,
										   offset,
										   pLowPlayDsc->indexEntry.time,
										   pHighPlayDsc->indexEntry.time,
										   pTime)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
			META_PRINT_ERROR_0(
			  "both tmpStatus and status are not META_SUCCESS!");
		}
	}

	/*
	If offset received was after end, and we have entries in cache
	Search for the offset requested in the cache.
	*/
	if(META_WARN_AFTER_END == status)
	{
		status = metaIndexGetTimeFromCache(pMasterContext, offset, pTime);
	}

	/*
		If release context succeed, return one of the two warnings "before begin" or
		"after end", otherwise return the releaseContext returned value.
		The two warnings will notify the caller that the returned time doesn't
		match the offset it gave.
	 */
	if ((endStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE)) == META_SUCCESS )
	{
		endStatus = status;
	}

	if (	(status == META_SUCCESS)
		||	(status == META_WARN_BEFORE_BEGIN)
		||	(status == META_WARN_AFTER_END)
	   )
	{
		META_PRINT_DEBUG_4(
						"con 0x%lx offset %s returned %s time %s ",
						playConHandle,
						MetaUtlXi64ToHex(offset, hex64Buffer),
						(status == META_SUCCESS)?"SUCCESS":((status == META_WARN_BEFORE_BEGIN)?"BEFORE_BEGIN":"AFTER_END"),
						MetaUtlXi64ToHex(*pTime, hex64Buffer2)
						);
	}

	return(endStatus);
}

/*===========================================================================*/
META_STATUS MetaIndexGetNextEntries		(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY		       *pEntryArray,
										 unsigned int		   *pReturnedCount)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetNextEntries");

	META_STATUS				status;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	META_INDEX_ENTRY		indexEntry;
	META_INDEX_NUM			entryNumber;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_INDEX_TYPE         indexType;
	XBOOL                   continueLoop;

#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO		masterConInfo;
	META_PACKET_NUM			startPkt;
	META_PACKET_NUM			endPkt;
	META_TIME				endTime;
	META_PACKET_NUM			endEntryOffset;
	XI64					frameLength64;
#endif
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer3;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_4( "con=0x%lx offset=%s requestedCount=%d type=%d",
					playConHandle,
					MetaUtlXi64ToHex(offset, hex64Buffer),
					requestedCount,
					type);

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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		*pReturnedCount = 0U;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
#ifdef META_BUILD_MHA
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XFALSE,
													&offset,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													&endTime)) != META_SUCCESS)
#else
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XTRUE,
													NULL,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													&endTime)) != META_SUCCESS)
#endif
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
	}
#endif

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
		META_PRINT_DEBUG_2( "offset=%s is past lastRecordEnt.offset=%s"
						" returning 0 entries and SUCCESS",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/* If we have a valid end time and this is a playback,
	   check that the caller didn't give a position which past the
	   end of the playback.
	 */

	/* the variable 'endPkt' was initialized */
	/*lint -save -e645 */
	if (   (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		&& (!MetaUtlTestInvalidUI64(&endPkt)))
/*lint +e645 */
	{
		if (!XI64GE(&endPkt, &offset))
		{
			META_PRINT_WARN_2( "offset=%s is past end of playback endPkt=%s"
							"returning 0 entries and SUCCESS",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(endPkt, hex64Buffer2));
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
		}
	}
#endif

	/* If the given offset equals the last entry's offset, don't return any */
	if(XI64Equal(&pMasterContext->lastRecordEnt.offset, &offset))
	{
		*pReturnedCount = 0U;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/* If we have a valid end time and this is a playback,
	   if the given offset is equal to the end offset of the
	   playback, don't return any entry.
	 */
	if (   (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		&& (!MetaUtlTestInvalidUI64(&endPkt)))
	{
		if (XI64Equal(&endPkt, &offset))
		{
			*pReturnedCount = 0U;
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
		}
	}
#endif

	/*
	  If the caller specified a position before the most recent Cut Point, use
	  that Cut Point.
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		META_PRINT_WARN_2( "offset=%s is before cutPointPacketNum=%s,"
						" will search from cutPointPacketNum",
						MetaUtlXi64ToHex(offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		offset = pMasterContext->cutPointPacketNum;
	}

#ifdef META_MFS_PLATFORM
	/* If this is a playback and the given offset is before the start offset
	   of the playback, use the start offset.
	 */
	if ((MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo)))
	{
	/* the variable 'StartPkt' was initialized */
	/*lint -save -e645 */
		if (!XI64GE(&offset, &startPkt))
	/*lint +e645 */
		{
			META_PRINT_WARN_2( "offset=%s is before startPkt=%s,"
							" will search from startPkt",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(startPkt, hex64Buffer2));
			offset = startPkt;
		}
	}
#endif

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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
	*pReturnedCount = 0U;

	if((requestedCount > 0U) && (entryNumber <= pMasterContext->numEntries))
	{
		continueLoop = XTRUE;
	}
	else
	{
		continueLoop = XFALSE;
	}

#ifdef META_MFS_PLATFORM
	/* If this is a playback, the end is valid and the entry is
	   after the end of the playback, don't use this entry.	 */

	XI64SetLong(&frameLength64, 0, indexEntry.frameLength);
 	XI64Add(&endEntryOffset, &indexEntry.offset, &frameLength64);

	if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		&&	(!MetaUtlTestInvalidUI64(&endPkt))
		&&	(XI64GR(&endEntryOffset, &endPkt)))
	{
		continueLoop = XFALSE;
	}
#endif

	while (continueLoop == XTRUE)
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
			META_PRINT_TRACE_5( "con=0x%lx, return entry number %d: time=%s pkt=%s pts=%s",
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
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}

		if((requestedCount > 0U) && (entryNumber <= pMasterContext->numEntries))
		{
			continueLoop = XTRUE;
		}
		else
		{
			continueLoop = XFALSE;
		}

#ifdef META_MFS_PLATFORM
		/* If this is a playback, the end is valid and the entry is after the end of the playback, don't use this entry.
		    If the entry type is not matching , the frame length will be faulty (zero) but the entry won't be returned  */
		XI64SetLong(&frameLength64, 0, indexEntry.frameLength);
	 	XI64Add(&endEntryOffset, &indexEntry.offset, &frameLength64);
		if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
			&&	(!MetaUtlTestInvalidUI64(&endPkt))
			&&	(XI64GR(&endEntryOffset, &endPkt)))
		{
			continueLoop = XFALSE;
		}
#endif
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaIndexGetPreviousEntries	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		offset,
										 unsigned int			requestedCount,
										 META_ENTRY_TYPE        type,
										 META_ENTRY		       *pEntryArray,
										 unsigned int		   *pReturnedCount)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetPreviousEntries");

	META_STATUS				status;
	INDEX_PLAY_CONTEXT     *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	META_INDEX_ENTRY		indexEntry;
	META_INDEX_NUM			entryNumber;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_INDEX_TYPE         indexType;
	XBOOL                   continueLoop;

#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO		masterConInfo;
	META_PACKET_NUM			startPkt;
	META_PACKET_NUM			endPkt;
	META_TIME			 	endTime;
	META_PACKET_NUM			endEntryOffset;
	XI64					frameLength64;
#endif
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer3;
#endif
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_4( "con=0x%lx offset=%s requestedCount=%d type=%d",
					playConHandle,
					MetaUtlXi64ToHex(offset, hex64Buffer),
					requestedCount,
					type);

	/* Get the Play Context Info, returning failure on error. */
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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm, don't return
	  any.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		*pReturnedCount = 0U;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
#ifdef META_BUILD_MHA
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XFALSE,
													&offset,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													&endTime)) != META_SUCCESS)
#else
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XTRUE,
													NULL,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													&endTime)) != META_SUCCESS)
#endif
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
	}
#endif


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
		META_PRINT_DEBUG_2( "offset=%s is past lastRecordEnt.offset=%s"
							" starting search from lastRecordEnt.offset",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
		offset = pMasterContext->lastRecordEnt.offset;
	}

#ifdef META_MFS_PLATFORM
	/* If we have a valid end time and this is a playback,
	   check that the caller didn't give a position which past the
	   end of the playback.
	 */
	/* the variable 'endPkt' was initialized */
	/*lint -save -e645 */
	if (   (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		&& (!MetaUtlTestInvalidUI64(&endPkt)))
	/*lint +e645 */
	{
		if (!XI64GE(&endPkt, &offset))
		{
			META_PRINT_ERROR_2( "offset=%s is past endPkt=%s "
							"starting search from endPkt",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(endPkt, hex64Buffer2));
			offset = endPkt;
		}
	}
#endif

	/*
	  If the caller specified a position before the most recent Cut Point,
	  return 0 and SUCCESS
	 */
	if (!XI64GE(&offset, &pMasterContext->cutPointPacketNum))
	{
		*pReturnedCount = 0U;
		META_PRINT_WARN_2( "offset=%s is before cutPointPacketNum=%s"
						" returning 0 entries and SUCCESS",
						MetaUtlXi64ToHex(offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/*
	   If this is a playback and the given offset is before the start offset
	   of the playback, return 0 entries and SUCCESS.  This is to be consistent with the case
	   of GetNextEntries when offset is past endPkt.
	 */
	if ((MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo)))
	{
	/* the variable 'startPkt' was initialized */
	/*lint -save -e645 */
		if (!XI64GE(&offset, &startPkt))
	/*lint +e645 */
		{
			*pReturnedCount = 0U;
			META_PRINT_WARN_2( "offset=%s is before startPkt=%s"
							" returning 0 entries and SUCCESS",
							MetaUtlXi64ToHex(offset, hex64Buffer),
							MetaUtlXi64ToHex(startPkt, hex64Buffer2));
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
		}
	}
#endif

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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}
	if (!XI64GE(&offset, &pLowPlayDsc->indexEntry.offset))
	{
		*pReturnedCount = 0U;
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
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
	*pReturnedCount = 0U;

	if (   (XI64GE(&indexEntry.offset, &pMasterContext->cutPointPacketNum))
		&& (requestedCount > 0U)
	 && (entryNumber >= pMasterContext->firstAvailEnt.entryNumber)
	   )
	{
		continueLoop = XTRUE;
	}
	else
	{
		continueLoop = XFALSE;
	}


#ifdef META_MFS_PLATFORM
	/*
		If this is a playback, and the entry is before the start of the vfile,
		don't return that entry as it is out of the boundaries.
	*/
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		if (!XI64GE(&(indexEntry.offset), &startPkt))
		{
			META_PRINT_DEBUG_2( "indexEntry.offset=%s is before startPkt=%s"
							" NOT CONTINUING LOOP",
							MetaUtlXi64ToHex(indexEntry.offset, hex64Buffer),
							MetaUtlXi64ToHex(startPkt, hex64Buffer2));
			continueLoop = XFALSE;
		}
	}
#endif

	while (continueLoop == XTRUE)
	{
		if(isEntryTypeSuitable(indexEntry.type, indexType))
		{
#ifdef META_MFS_PLATFORM
			/* If this is a playback, the end is valid and the entry is after the end of the playback, don't use this entry. */
			XI64SetLong(&frameLength64, 0, indexEntry.frameLength);
			XI64Add(&endEntryOffset, &indexEntry.offset, &frameLength64);
			if (	(!MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
				||	(MetaUtlTestInvalidUI64(&endPkt))
				||	(XI64GE(&endPkt, &endEntryOffset)))
#endif
			{
				pEntryArray->time			= indexEntry.time;
				pEntryArray->packetNum		= indexEntry.offset;
				pEntryArray->frameLength	= indexEntry.frameLength;
				pEntryArray->type			= (META_ENTRY_TYPE)indexEntry.type;
				pEntryArray->pts			= indexEntry.pts;
				pEntryArray++;
				requestedCount--;
				(*pReturnedCount)++; /* updating the number of Entries copied into the caller's array */
				META_PRINT_TRACE_5( "con=0x%lx, return entry number %d: time=%s pkt=%s pts=%s",
									playConHandle,
									*pReturnedCount,
									MetaUtlXi64ToHex(pEntryArray->time, hex64Buffer),
									MetaUtlXi64ToHex(pEntryArray->packetNum, hex64Buffer2),
									MetaUtlXi64ToHex(pEntryArray->pts, hex64Buffer3));
			}
		}
		if ((--entryNumber) >= pMasterContext->firstAvailEnt.entryNumber)
		{
			if ((status = readPlaybackEntry(playConHandle,
											pMasterContext,
											entryNumber,
											indexType,
											&indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}

		if ( XI64GE(&indexEntry.offset, &pMasterContext->cutPointPacketNum)
			&&	(requestedCount > 0U)
			&& (entryNumber >= pMasterContext->firstAvailEnt.entryNumber) )
		{
			continueLoop = XTRUE;
		}
		else
		{
			continueLoop = XFALSE;
		}

#ifdef META_MFS_PLATFORM
		/* If this is a playback and the entry is before
		   the start of the playback, don't use this entry.
		 */
		if ((MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo)))
		{
			if (!XI64GE(&(indexEntry.offset), &startPkt))
			{
				continueLoop = XFALSE;
			}
		}
#endif
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaIndexGetEntryByTimeType	(META_CONTEXT			playConHandle,
										 META_TIME				entryTime,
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
	META_TIME				validEntryTime;

#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO	   masterConInfo;
	META_TIME		       startTime;
	META_TIME			   endTime;
#endif

	XI64SetLong(&pEntry->time,	 0, 0U);
	XI64SetLong(&pEntry->packetNum, 0, 0U);
	pEntry->type		= META_ENTRY_TYPE_UNDEFINED;
	pEntry->frameLength = 0U;
	validEntryTime		= entryTime;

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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  If we don't yet have enough Entries to perform the algorithm return an error code.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INDEX_ENTRY_NOT_FOUND, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XTRUE,
													NULL,
													NULL,
													NULL,
													&startTime,
													NULL,
													&endTime)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
		/*
			we need to call getEntriesByTime with valid time so use the boundaries
			to ensure this

		*/
		if (MetaUtlTestInvalidUI64(&endTime))
		{
			if(XI64GR(&validEntryTime, &pMasterContext->lastRecordEnt.time))
			{
				validEntryTime = pMasterContext->lastRecordEnt.time;
			}
		}
		else
		{
			if (XI64GR(&validEntryTime, &endTime))
			{
				validEntryTime = endTime;
			}
		}
		if (XI64GR(&startTime, &validEntryTime))
		{
			validEntryTime = startTime;
		}
	}
#endif

	/* If we got here we must have a valid "Last Recorded Entry". */

	/*
	  Now find the Entries bracketing the given time
	 */
	/* the usage  with '&' below is legitimate */
	/*lint -save -e545 */
	memcpy(&scanDscs, &pPlayContext->lastPlayDsc, sizeof(scanDscs));
	/*lint +e545 */
	if ((status = getEntriesByTime(playConHandle,
								   pMasterContext,
								   validEntryTime,
								   scanDscs,
								   &pLowPlayDsc,
								   &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  If the given time equals or greater than the last entry's time, start
	  searching from the last entry
	*/
	if(XI64GE(&validEntryTime, &pHighPlayDsc->indexEntry.time))
	{
		(*pLowPlayDsc) = (*pHighPlayDsc);
	}

	/* Converting the given entry type to index type */
	indexType = (META_INDEX_TYPE)type;

	/*
	  Move backwards until the Lower Entry is of a suitable type or until we
	  reach the cut point or the first available entry. In case of MFS it could be
	  until we reach the start boundary of the playback.
	 */
	status = getPreviousEntryByType(playConHandle, pMasterContext, pLowPlayDsc, indexType);
	/* if an error occurred */
	if(   (status != META_SUCCESS)
	   && (status != META_FAIL_INDEX_ENTRY_NOT_FOUND))
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  Move forward until the Higher Entry is of a suitable type and
	  equal or after the cut point, or until we reach the last Entry.
	  In case of MFS it could be until we reach the end boundary of
	  the playback.
	 */
	statusNext = getNextEntryByType(pPlayContext, pMasterContext, pHighPlayDsc, indexType);
	/* if an error occurred */
	if(   (statusNext != META_SUCCESS)
	   && (statusNext != META_FAIL_INDEX_ENTRY_NOT_FOUND))
	{
		return(releaseContext(playConInfo.masterConHandle, statusNext, XTRUE));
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
		if(pHighPlayDsc->entryNumber != (pLowPlayDsc->entryNumber + 1U))
		{
			/* if pLowPlayDsc points to the last entry */
			if(pLowPlayDsc->entryNumber == pMasterContext->numEntries)
			{
				pPlayContext->lastPlayDsc[0].entryNumber = pLowPlayDsc->entryNumber - 1U;
				if ((status = readPlaybackEntry(playConHandle,
												pMasterContext,
												pPlayContext->lastPlayDsc[0].entryNumber,
												META_INDEX_TYPE_ANY,
												&pPlayContext->lastPlayDsc[0].indexEntry)) != META_SUCCESS)
				{
					return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
				}
				pPlayContext->lastPlayDsc[1] = *pLowPlayDsc;
			}
			else
			{
				pPlayContext->lastPlayDsc[0] = *pLowPlayDsc;
				pPlayContext->lastPlayDsc[1].entryNumber = pLowPlayDsc->entryNumber + 1U;
				if ((status = readPlaybackEntry(playConHandle,
												pMasterContext,
												pPlayContext->lastPlayDsc[1].entryNumber,
												META_INDEX_TYPE_ANY,
												&pPlayContext->lastPlayDsc[1].indexEntry)) != META_SUCCESS)
				{
					return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
				}
			}
		}
		else
		{
			pPlayContext->lastPlayDsc[0] = (*pLowPlayDsc);
			pPlayContext->lastPlayDsc[1] = (*pHighPlayDsc);
		}

		/* if the given time is before the first entry */
		if (!XI64GE(&entryTime, &pMasterContext->firstAvailEnt.indexEntry.time))
		{
			status = META_WARN_BEFORE_BEGIN;
		}

		/* if the given time is after the last suitable entry */
		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		else if (   XI64GR(&entryTime, &pMasterContext->lastRecordEnt.time)
				 || (   (statusNext == META_FAIL_INDEX_ENTRY_NOT_FOUND)
				     && XI64GR(&entryTime, &pLowPlayDsc->indexEntry.time))
				)
		/*lint +esym(960, 12.4) */
		{
			status = META_WARN_AFTER_END;
		}
		else
		{
			/*
			  There is no any special care for this case
			  But Misra demands to add else after if-else-if statement
			*/
		}

#ifdef META_MFS_PLATFORM

		/* if the status isn't already one of the warnings
		   BEFORE_BEGIN or AFTER_END, check if the given time
		   is before the start or end offset of the playback
		   and return the appropriate warning.
		*/
		if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		{

			/* the variables 'endTime' and 'startTime' was initialized */
			/*lint -save -e645 */
			if (!XI64GE(&entryTime, &startTime))
			{
				status = META_WARN_BEFORE_BEGIN;
			}
			else if(XI64GR(&entryTime, &endTime))
			/*lint +e645 */
			{
				status = META_WARN_AFTER_END;
			}
			else
			{
				/*
				  There is no any special care for this case
				  But Misra demands to add else after if-else-if statement
				*/
			}
		}
#endif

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
			return(releaseContext(playConInfo.masterConHandle, statusNext, XTRUE));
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
		if(pLowPlayDsc->entryNumber != (pHighPlayDsc->entryNumber - 1U))
		{
			pLowPlayDsc->entryNumber = pHighPlayDsc->entryNumber - 1U;
			if ((status = readPlaybackEntry(playConHandle,
											pMasterContext,
											pLowPlayDsc->entryNumber,
											META_INDEX_TYPE_ANY,
											&pLowPlayDsc->indexEntry)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}
		/* Updating pPlayContext->lastPlayDsc to point at the correct position */
		pPlayContext->lastPlayDsc[0] = (*pLowPlayDsc);
		pPlayContext->lastPlayDsc[1] = (*pHighPlayDsc);

		status = META_WARN_BEFORE_BEGIN;
	}

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}
#endif

#ifdef META_BUILD_UNUSED
/*===========================================================================*/
META_STATUS MetaIndexGetOffsetByMaster(META_CONTEXT			masterConHandle,
									   META_TIME				entryTime,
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
	status = MetaIndexGetOffset(masterConInfo.playConHandle, entryTime, pOffset);

	if (( status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}

	return(META_SUCCESS);
}
#endif
/*===========================================================================*/
META_STATUS MetaIndexGetOffset	(META_CONTEXT			playConHandle,
								 META_TIME				entryTime,
								 META_PACKET_NUM	   *pOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetOffset");

	META_STATUS				status;
	META_STATUS				endStatus;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	CONTENT_INDEX_DESC	   *pLowPlayDsc;
	CONTENT_INDEX_DESC	   *pHighPlayDsc;
	PLAY_CONTEXT_INFO	    playConInfo;
	int						i;
#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO	    masterConInfo;
	META_PACKET_NUM         startPkt;
	META_TIME			    startTime;
	META_TIME			    endTime;
	XI64					temp64;
#endif
	META_PACKET_NUM         endPkt;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	/*
		Initialize the following variables so that if it is not a real
		playback, the end boundaries will be treated as infinite
	*/
#ifdef META_MFS_PLATFORM
	startPkt = Zero64;
	startTime = Zero64;
	MetaUtlSetInvalidUI64(&endTime);
#endif
	MetaUtlSetInvalidUI64(&endPkt);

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
		META_PRINT_FATAL_2( "called on Context=0x%lx playback type=%d!",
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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

#ifdef META_MFS_PLATFORM
		/*
		  Get the Master Context Info, returning failure on error.
		 */
		if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
		if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		{
#ifdef META_BUILD_MHA
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
														XFALSE,
														NULL,
														&entryTime,
														&startPkt,
														&startTime,
														&endPkt,
														&endTime)) != META_SUCCESS)
#else
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
														XTRUE,
														NULL,
														NULL,
														&startPkt,
														&startTime,
														&endPkt,
														&endTime)) != META_SUCCESS)
#endif
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}
#endif

	/*
	  If we don't yet have enough Entries to perform the algorithm, just return
	  an offset of 0.
	 */
	if (pMasterContext->numEntries < NUM_DESC_PLAYBACK_ENTRIES)
	{
		XI64SetLong(pOffset, 0, 0U);
		if (	(XI64GR(&entryTime, &Zero64))
#ifdef META_MFS_PLATFORM
			&&	(!XI64Equal(&entryTime, &startTime))
#endif
			)
		{
			META_PRINT_DEBUG_2( "not enough entries to perform algorithm"
						" (need %d, have %lu), searching for an entry in cache",
						NUM_DESC_PLAYBACK_ENTRIES,
						pMasterContext->numEntries);
			/*
			If we don't have enough entries to perform algorithm, and we have entries in cache
			Search for the offset requested in the cache.
			*/
			status = metaIndexGetOffsetFromCache(pMasterContext, entryTime, pOffset);

			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
		else
		{
			status = META_SUCCESS;
#ifdef META_MFS_PLATFORM
			*pOffset = startPkt;
			if (	XI64GR(&startTime, &Zero64)
				&&	XI64Equal0(&entryTime))
			{
				status = META_WARN_BEFORE_BEGIN;
			}
#endif
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
	}

	/*
	  If the caller specified InvalidUI64 and we have a valid "Last Recorded
	  Entry", return its offset.
	 */

	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if ((MetaUtlTestInvalidUI64(&entryTime)) &&
		(!XI64Equal0(&pMasterContext->lastRecordEnt.time)))
	/*lint +esym(960, 12.4) */
	{
#ifdef META_MFS_PLATFORM
		/* If we have a valid end packet than use it */
		/* the variable 'endPkt' was initialized */
		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -e645 -esym(960, 12.4) */
		if (   (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
			&& (!MetaUtlTestInvalidUI64(&endPkt))
			&& (XI64GE(&(pMasterContext->lastRecordEnt.offset),&endPkt))
		   )
	   /*lint +e645 +esym(960, 12.4) */
		{
			*pOffset = endPkt;
		}
		else
		{
			/*
				The following print is to see that we got to the case of
				CQ 515957 - MDI: Black screen after trickmodes in RB on HD
				channel with recordings on 2 HD channels in background
			*/
			if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
				 && (XI64GR(&startPkt, &(pMasterContext->lastRecordEnt.offset)))
			   )
			{
				META_PRINT_DEBUG_3("CQ515957: con=0x%lx, startPkt=%s is greater than lastRecordEnt.offset = %s ",
								pMasterContext->masterConHandle,
								MetaUtlXi64ToHex(startPkt, hex64Buffer),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
			}

			metaIndexGetHighestOffset(pMasterContext, endPkt, pOffset);

			if (	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
				 &&	(XI64GR(&endPkt, pOffset)
				 &&	(!MetaUtlTestInvalidUI64(&endPkt)))
			   )
			{
				META_PRINT_ERROR_4( "con=0x%lx Packet of vfile_end=%s is greater than shrec_end=%s (lastRecordEnt=%s)",
								playConHandle,
								MetaUtlXi64ToHex(endPkt, hex64Buffer),
								MetaUtlXi64ToHex(*pOffset, hex64Buffer2),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer3));
			}
		}
#else
		metaIndexGetHighestOffset(pMasterContext, endPkt, pOffset);
#endif
		return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END, XTRUE));
	}

#ifdef META_MFS_PLATFORM
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		/* the variable 'endTime' was initialized */
		/*lint -save -e645 */
		if (!MetaUtlTestInvalidUI64(&endTime))
		/*lint +e645 */
		{
			if (XI64GR(&entryTime, &endTime))
			{
				META_PRINT_DEBUG_2(
						"time %s is beyond end time %s"
						" returning META_WARN_AFTER_END",
						MetaUtlXi64ToHex(entryTime, hex64Buffer),
						MetaUtlXi64ToHex(endTime, hex64Buffer2));

				metaIndexGetHighestOffset(pMasterContext, endPkt, pOffset);

				/*
					The following condition should never be true, as the function
					metaIndexGetHighestOffset will return the greatest value <=endPkt.
					Since there will always be an entry (real or cache) at endPkt, we expect it to
					return endPkt, and thus the following condition will never be true.
				*/
				if (XI64GR(&endPkt,pOffset))
				{
					META_PRINT_ERROR_4( "con=0x%lx Packet of vfile_end=%s is greater than shrec_end=%s, lastRecordEnt.offset=%s",
								playConHandle,
								MetaUtlXi64ToHex(endPkt, hex64Buffer),
								MetaUtlXi64ToHex(*pOffset, hex64Buffer2),
								MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer3));
				}

				return(releaseContext(playConInfo.masterConHandle, META_WARN_AFTER_END, XTRUE));
			}
			else if (XI64Equal(&entryTime, &endTime))
			{
				if (XI64GE(&(pMasterContext->lastRecordEnt.offset),&endPkt))
				{
					*pOffset = endPkt;
				}
				else
				{
					metaIndexGetHighestOffset(pMasterContext, endPkt, pOffset);

					/*
						The following condition should never be true, as the function
						metaIndexGetHighestOffset will return the greatest value <=endPkt.
						Since there will always be an entry (real or cache) at endPkt, we expect it to
						return endPkt, and thus the following condition will never be true.
					*/
					if (XI64GR(&endPkt,pOffset))
					{
						/*	There is a known bug/issue (the +/- 1 issue) that sometimes we
							will be off by 1 with the MFS/MS.
						*/
						XI64Sub(&temp64, &endPkt, pOffset);
						if (XI64Equal(&temp64, &One64))
						{
							META_PRINT_WARN_7( "con=0x%lx Packet of vfile_end=%lx_%08lx is greater than "
												"shrec_end=%lx_%08lx, lastRecordEnt.offset=%lx_%08lx",
												playConHandle,
												MetaUtlGetHighFromXi64(&endPkt),
												MetaUtlGetLowFromXi64(&endPkt),
												MetaUtlGetHighFromXi64(pOffset),
												MetaUtlGetLowFromXi64(pOffset),
												MetaUtlGetHighFromXi64(&pMasterContext->lastRecordEnt.offset),
												MetaUtlGetLowFromXi64(&pMasterContext->lastRecordEnt.offset));
						}
						else
						{
							META_PRINT_ERROR_7( "con=0x%lx Packet of vfile_end=%lx_%08lx is greater than "
												"shrec_end=%lx_%08lx, lastRecordEnt.offset=%lx_%08lx",
												playConHandle,
												MetaUtlGetHighFromXi64(&endPkt),
												MetaUtlGetLowFromXi64(&endPkt),
												MetaUtlGetHighFromXi64(pOffset),
												MetaUtlGetLowFromXi64(pOffset),
												MetaUtlGetHighFromXi64(&pMasterContext->lastRecordEnt.offset),
												MetaUtlGetLowFromXi64(&pMasterContext->lastRecordEnt.offset));
#ifndef META_NON_DEBUG
							metaIndexPrintCache(pMasterContext);
#endif
						}

					}
				}
				return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
			}
			else
			{
				/*
				  There is no any special care for this case
				  But Misra demands to add else after if-else-if statement
				*/
			}
		}
		/* the variable 'startTime' was initialized */
		/*lint -save -e645 */
		if (XI64GR(&startTime, &entryTime))
		/*lint +e645 */
		{
			/* the variable 'startPkt' was initialized */
			/*lint -save -e645 */
			if (XI64GE(&startPkt, &(pMasterContext->firstAvailEnt.indexEntry.offset)))
			/*lint +e645 */
			{
				*pOffset = startPkt;
			}
			else
			{
				META_PRINT_ERROR_3( "con=0x%lx Packet of vfile_start=%s is less than than shrec_start=%s",
								playConHandle,
								MetaUtlXi64ToHex(startPkt, hex64Buffer),
								MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
				*pOffset = pMasterContext->firstAvailEnt.indexEntry.offset;
			}
			return(releaseContext(playConInfo.masterConHandle, META_WARN_BEFORE_BEGIN, XTRUE));
		}
		/* the variable 'startTime' was initialized */
		/*lint -save -e645 */
		else if (XI64Equal(&startTime, &entryTime))
		/*lint +e645 */
		{
			if (XI64GE(&startPkt, &(pMasterContext->firstAvailEnt.indexEntry.offset)))
			{
			*pOffset = startPkt;
			}
			else
			{
				META_PRINT_ERROR_3( "con=0x%lx Packet of vfile_start=%s is less than than shrec_start=%s",
								playConHandle,
								MetaUtlXi64ToHex(startPkt, hex64Buffer),
								MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
				*pOffset = pMasterContext->firstAvailEnt.indexEntry.offset;
			}
			return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
		}
		else
		{
			/*
			  There is no any special care for this case
			  But Misra demands to add else after if-else-if statement
			*/
		}
	}
#endif

	/*
	  The caller specified a time before the First Available Entry
	 */
	if (!XI64GE(&entryTime, &pMasterContext->firstAvailEnt.indexEntry.time))
	{
		/*
		  If the Index File starts at (0,0) just interpolate between (0,0) and the first Entry.
		 */
		if (XI64Equal0(&pMasterContext->cutPointPacketNum))
		{
			status = MetaIndexGetInterpolation(pMasterContext->cutPointPacketNum,
									  pMasterContext->firstAvailEnt.indexEntry.time,
									  entryTime,
									  pMasterContext->cutPointPacketNum,
									  pMasterContext->firstAvailEnt.indexEntry.offset,
									  pOffset);
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
		/*
		  ELSE , return the Cut Point. The cut point is not 0 so its packet number
		  is greater than pContext->firstAvailEnt. And thus the requested time
		  is before the cut point.
		*/
		*pOffset = pMasterContext->cutPointPacketNum;
		return(releaseContext(playConInfo.masterConHandle, META_WARN_BEFORE_BEGIN, XTRUE));
	}

	/*
	  Now find the Entries bracketing the offset.
	 */
	if ((status = getEntriesByTime(playConHandle,
								   pMasterContext,
								   entryTime,
								   pPlayContext->lastPlayDsc,
								   &pLowPlayDsc,
								   &pHighPlayDsc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  If the specified time is greater than that of the Highest one, return
	  the offset of the Highest.
	 */
	if (XI64GE(&entryTime, &pHighPlayDsc->indexEntry.time))
	{
		*pOffset = pHighPlayDsc->indexEntry.offset;

		if (XI64GR(&entryTime, &pHighPlayDsc->indexEntry.time))
		{
			status = META_WARN_AFTER_END;
		}
	}
	/*
	  If the specified time is less than or equal to that of the Lowest one,
	  return the offset of the Lowest.
	 */
	else if (XI64GE(&pLowPlayDsc->indexEntry.time, &entryTime))
	{
		*pOffset = pLowPlayDsc->indexEntry.offset;

		if (XI64GR(&pLowPlayDsc->indexEntry.time, &entryTime))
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

		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		if (    (XI64GR(&pMasterContext->indexTimeBase, &Zero64))
			&&	(!XI64GE(&pLowPlayDsc->indexEntry.offset,
					     &pMasterContext->cutPointPacketNum))
			&&	(XI64Equal0(&pLowPlayDsc->indexEntry.time))
		   )
		/*lint +esym(960, 12.4) */
		{
			if ((status = MetaIndexGetInterpolation(Zero64,
										   pHighPlayDsc->indexEntry.time,
										   entryTime,
										   pMasterContext->cutPointPacketNum,
										   pHighPlayDsc->indexEntry.offset,
										   pOffset)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}

		}
		else
		{
			if ((status = MetaIndexGetInterpolation(pLowPlayDsc->indexEntry.time,
										   pHighPlayDsc->indexEntry.time,
										   entryTime,
										   pLowPlayDsc->indexEntry.offset,
										   pHighPlayDsc->indexEntry.offset,
										   pOffset)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
	If time received was after end, and we have entries in cache
	Search for the time requested in the cache.
	*/
	if(META_WARN_AFTER_END == status)
	{
		status = metaIndexGetOffsetFromCache(pMasterContext, entryTime, pOffset);
	}
	else if (	(META_SUCCESS == status)
			&&	(XI64Equal(&entryTime,&pMasterContext->lastRecordEnt.time))
			&&	(metaIndexIsCacheEmpty(pMasterContext) == XFALSE))
	{
		for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
		{
			/* Only relate to valid entries look for exact match */
			if (	(!MetaUtlTestInvalidUI64(&pMasterContext->entryToRecord[i].time))
				&&	(XI64Equal(&entryTime, &pMasterContext->entryToRecord[i].time)))
			{
				META_PRINT_DEBUG_4(
						"mCon=0x%lx same time at the cache and last recording entry, returning from cache "
						"time=%s, packet=%s and META_SUCCESS (last recording entry packet=%s)",
						pMasterContext->masterConHandle,
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[i].time, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[i].offset, hex64Buffer3),
						MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));

				*pOffset = pMasterContext->entryToRecord[i].offset;
				break;
			}
		}
	}

	/*
		If release context succeed, return one of the two warnings "before begin" or
		"after end", otherwise return the releaseContext returned value.
		The two warnings will notify the caller that the returned time doesn't
		match the offset it gave.
	 */
	if ((endStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE)) == META_SUCCESS )
	{
		endStatus = status;
	}

	if (	(status == META_SUCCESS)
		||	(status == META_WARN_BEFORE_BEGIN)
		||	(status == META_WARN_AFTER_END)
		)
	{
		META_PRINT_DEBUG_4(
			"con 0x%lx time %s returned %s offset %s ",
			playConHandle,
			MetaUtlXi64ToHex(entryTime, hex64Buffer),
			(status == META_SUCCESS)?"SUCCESS":((status == META_WARN_BEFORE_BEGIN)?"BEFORE_BEGIN":"AFTER_END"),
			MetaUtlXi64ToHex(*pOffset, hex64Buffer2)
			);
	}


	return(endStatus);
}
#ifdef META_BUILD_ES_PES_INDEXING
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
	META_DEBUG_DEFINE_FUNC("MetaIndexConvertPtsToTimeAndPacket");

	META_STATUS				metaStatus;
	XI64					maxSearchTime64;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_4("con=0x%lx, *pPts=%s, startSearchPkt=%s, maxSearchTime=%lu",
					playConHandle,
					MetaUtlXi64ToHex(*pPts, hex64Buffer),
					MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
					maxSearchTime);

	metaStatus 	= META_SUCCESS;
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
        metaStatus = convertPtsToTimeAndPacketBackward (
									playConHandle,
									pPts,
									startSearchPkt,
									maxSearchTime64,
									pOutTime,
									pOutPacketNumber);
	}
    else
    {
        metaStatus = convertPtsToTimeAndPacketForward (
									playConHandle,
									pPts,
									startSearchPkt,
									maxSearchTime64,
									pOutTime,
									pOutPacketNumber);
    }

	return(metaStatus);
}
#endif
/*===========================================================================*/
META_STATUS MetaIndexWasFirstEntryRecordedAfterStart(
							META_CONTEXT	masterConHandle,
							XBOOL			*bFirstEntryWasRecorded)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexWasFirstEntryRecordedAfterStart");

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

	META_PRINT_DEBUG_2(
				"con=0x%lx, bFirstEntryWasRecorded=%s",
				pMasterContext->masterConHandle,
				(*bFirstEntryWasRecorded == XTRUE)?"XTRUE":"XFALSE");

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaIndexCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexCutRecordStart");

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
		META_PRINT_FATAL_2( "Cut Point %s, previous %s!",
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
	}
	pMasterContext->cutPointPacketNum	= packetNumber;

	/*
	  If there haven't been any entries since the last Cut, no files have to be
	  cut now.
	 */
	if (pMasterContext->firstPostCutEnt.entryNumber  > pMasterContext->numEntries)
	{
		META_PRINT_DEBUG_2( "(con=0x%lx, pkt=%s): No entries since last Cut.",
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
		META_PRINT_DEBUG_3( "MetaIndexCutRecStart(con=0x%lx,pkt=%s): <= post-cut %s.",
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
			return(releaseContext(masterConHandle, status, XTRUE));
		}
		if ((status = MetaCutBuffer(masterConHandle, META_INDEX_FILE, NULL)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
		if (pMasterContext->firstPostCutEnt.entryNumber > META_BASE_HANDLE)
		{
			pMasterContext->firstAvailEnt = pMasterContext->firstPostCutEnt;
		}
		pMasterContext->firstPostCutEnt.entryNumber = pMasterContext->numEntries + 1U;
		META_PRINT_DEBUG_3( "MetaIndexCutRecStart: new firstAvail %u: tim=%s,pkt=%s.",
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
		META_PRINT_FATAL_0( "Descriptor MSB error!");
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	if ((status = MetaWriteRecordBuffer(masterConHandle,
										META_DESC_FILE,
										msbBuffer,
										RecContextMsbLen,
										pMasterContext->descMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	return(releaseContext(masterConHandle, successStatus, XTRUE));
}
#endif
/*===========================================================================*/
META_STATUS MetaIndexFlushRecord	(META_CONTEXT			masterConHandle)
{

	return(MetaFlushRecordBuffer(masterConHandle, META_INDEX_FILE, NULL));
}

/*===========================================================================*/
META_STATUS MetaIndexCloseRecord	(META_CONTEXT		masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexCloseRecord");

    META_STATUS				status;
    META_STATUS             tempStatus;
    INDEX_MASTER_CONTEXT   *pMasterContext;
    INDEX_PLAY_CONTEXT     *pPlayContext;
    XBOOL                   isBufferAllocated;
    MASTER_CONTEXT_INFO	    masterConInfo;
#ifndef META_NON_DEBUG
    META_HEX64				hex64Buffer;
    META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

    isBufferAllocated = XFALSE;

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
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	META_PRINT_DEBUG_3( "%lu entries; last time=%s, pkt=%s.",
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
          return the first error occurs.
        */
        if(status == META_SUCCESS)
        {
        	status = tempStatus;
        }
        META_PRINT_DEBUG_1( "MetaBufIsRecordBufferAllocated returned status %d!", status);
    }
	else if ((tempStatus == META_SUCCESS) && (isBufferAllocated == XTRUE))
	{
        /*
          A buffer was allocated for this recording,
          Try and close this Record Buffer
        */
		tempStatus = MetaCloseRecordBuffer(masterConHandle, META_INDEX_FILE);
        if(status == META_SUCCESS)
        {
        	status = tempStatus;
        }
	}
	else
	{
		/*
		  There is no any special care for this case
		  But Misra demands to add else after if-else-if statement
		*/
	}

	/*
	  Close the (minimal) Play Buffer.
	 */
	if ((tempStatus = MetaClosePlayBuffer(masterConInfo.playConHandle, META_INDEX_FILE)) != META_SUCCESS)
	{
        if (status == META_SUCCESS)
        {
        	status = tempStatus;
        }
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
	   && (masterConInfo.playbackCounter == 1U)	)
	{
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, status, XTRUE));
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
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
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
	if(   (!(masterConInfo.contextModes & META_RECORD_MODE))
	   && (masterConInfo.playbackCounter == 1U)	)
	{
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}
	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaIndexGetRecordInitialPosByMaster	(
											 META_CONTEXT		masterConHandle,
											 META_PACKET_NUM   *pOffset,
											 META_TIME		   *pTimeOffset)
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
	if(NULL != pOffset)
	{
		*pOffset = pMasterContext->recordInitial.offset;
	}
	if (NULL != pTimeOffset)
	{
		*pTimeOffset = pMasterContext->recordInitial.time;
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

#ifdef META_BUILD_FUSION
/*===========================================================================*/
META_STATUS MetaIndexGetRecordAppendPointBeforePaddingByMaster	(
	META_CONTEXT		masterConHandle,
	META_PACKET_NUM	   *pOffset,
	META_TIME		   *pTimeOffset)
{
	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	Get the Master Context and acquiring the semaphore, returning failure on error.
	*/
	status = getMasterContext(masterConHandle, &pMasterContext);
	if (status == META_SUCCESS)
	{
		if(NULL != pOffset)
		{
			*pOffset = pMasterContext->appendBeforePadding.offset;
		}
		if (NULL != pTimeOffset)
		{
			*pTimeOffset = pMasterContext->appendBeforePadding.time;
		}
		status = releaseContext(masterConHandle, META_SUCCESS, XTRUE);
	}

	return status;
}
#endif

/*===========================================================================*/
META_STATUS MetaIndexDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexDeleteFiles");

	META_STATUS    status;

	status = META_SUCCESS;

	status = MetaBufDeleteBufferByDir(directoryHandle,
									  META_INDEX_FILE);

	if(status != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
					  "MetaBufDeleteBufferByDir(META_INDEX_FILE) "
					  "returned status=%d directoryHandle=%s",
					  status,
					  (char*)directoryHandle);
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaIndexRefreshMblock(	META_CONTEXT  	masterConHandle,
									XULONG			indexWinWid)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexRefreshMblock");

    META_STATUS             status = META_SUCCESS;
    INDEX_MASTER_CONTEXT   *pMasterContext;
    META_MBLOCK_NUM         mblockNumber;
    MASTER_CONTEXT_INFO	    masterConInfo;
	XI64					numEntries64;
	XI64					entryMsbLen64;
	XI64					firstIndexFileOff;
	META_FILE_OFF			newCurrentBaseOffset;
    META_MIT_INDEX_MBLOCK   lastMblockProperties;
	XUSHORT					numIndexEntries;
    XBOOL					bRefresh;

	META_PRINT_WARN_1(
		"Milestone : MetaIndexRefreshMblock for con=0x%lx has been called",
		masterConHandle);

	bRefresh = XTRUE;
    /* Get the Context, returning failure on error */
    status = getMasterContext(masterConHandle, &pMasterContext);

    if (status == META_SUCCESS)
    {
		status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo);
		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Failed to get master info.");
		}
    }

    if (   (status == META_SUCCESS)
		&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE) /*lint !e644 the variable masterConInfo was initialized */
	   )
    {
		/* verify that there is need to refresh */

		/* Get the last Mblock number, in order to update its entry */
		status = MetaMitGetLastIndexMblockByMaster(pMasterContext->masterConHandle,
							  (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
							  (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
							  &lastMblockProperties);

		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Failed to get last mblock by master.");
		}

		if	(	(status == META_SUCCESS)
			&&	((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0U))
		{
			/* it is illegal that the last-current-recording mblock is GCED */
			META_PRINT_FATAL_1(
				 "Given mblock %u was GCED! Cannot update!",
				lastMblockProperties.mblockNum);
			status = META_FAILURE;
		}

		if (status == META_SUCCESS)
		{
			numIndexEntries = (XUSHORT)((pMasterContext->numEntries - lastMblockProperties.firstIndexEntry) + 1U);

			/*	we want to be sure that the mblock is at least twice the size of  buffer WinWid
				if the mblock is small (usually in clear record) no need to refresh.
				The mblock need to be twice the buffer in order to avoid trying to read
				3 file simultaneously.
				the reason for twice to since the buffer is bigger than the WinWid due to
				alignment consideration. */
			if (numIndexEntries < (indexWinWid*2))
			{
				META_PRINT_DEBUG_2(
					"Mblock too small NOT REFRESHING META ind: "
					"indexWinWid=%lu, numIndexEntries in mblock=%d",
					indexWinWid,
					numIndexEntries);

				bRefresh = XFALSE;
			}
			else
			{
		        status = updateLastEntryToLastMblock(pMasterContext);
				if (status != META_SUCCESS)
				{
					META_PRINT_WARN_0(
						"Failed to set last mblock properties.");
				}
			}
		}

		if	(	(status == META_SUCCESS)
			&&	(bRefresh == XTRUE))
		{
			/* Create a new MBlock for this record */

			/* calculate the offset of entry in the index file
			   offset = num entries * entry size	*/
			XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
			XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
			XI64Mul(&firstIndexFileOff, &numEntries64, &entryMsbLen64);

			mblockNumber = META_INVALID_MBLOCK_NUM;
			status = MetaMitCreateIndexMblock(pMasterContext->masterConHandle,
											pMasterContext->numEntries + 1U,
											firstIndexFileOff,
											&mblockNumber);
			if (status != META_SUCCESS)
			{
				META_PRINT_ERROR_0(
					"Failed to create new mblock.");
			}
		}

		if	(	(status == META_SUCCESS)
			&&	(bRefresh == XTRUE))
		{
			/*
			  Set the descriptor flag for first entry in the current MBlock,
			  in order to update the first entry in the first recordEntry
			*/
			pMasterContext->bIsFirstEntryInMblock = XTRUE;

			status = MetaIndexFlushRecord(masterConHandle);
			if (status != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					" MetaIndexFlushRecord(con=0x%lx) index failed!",
					masterConHandle);
			}
		}

		if	(	(status == META_SUCCESS)
			&&	(bRefresh == XTRUE))
		{
			status = MetaCutBuffer(masterConHandle, META_INDEX_FILE, &newCurrentBaseOffset);
			if(status != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					" MetaCutBuffer(con=0x%lx) index failed!",
					masterConHandle);
			}
		}

    }

    return(releaseContext(masterConHandle, status, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaIndexConvertEntryToFileOffset(
										META_CONTEXT      masterConHandle,
										XBOOL			  bShouldAcquireSem,
									    META_INDEX_NUM    indexEntry,
									    META_FILE_OFF    *pFileOffsetStart,
									    META_FILE_OFF    *pFileOffsetEnd)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaIndexConvertEntryToFileOffset");
#endif

    META_STATUS             status;
    INDEX_MASTER_CONTEXT   *pMasterContext;
    XI64                    entryMsbLen64;
    XI64                    indexEntry64;
    XI64                    endOffset;
	META_CONTEXT_OFF		contextOff;

    status = META_SUCCESS;
    XI64SetLong(&endOffset, 0, 0U);

	if (bShouldAcquireSem == XTRUE)
	{
		status = getMasterContext(masterConHandle, &pMasterContext);
	}
	else
	{
		/* Get the Context ***without*** acquiring the semaphore */
		status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);

		if (status == META_SUCCESS)
		{
			pMasterContext = &IndexMasterContext[contextOff];
		}
	}

	META_PRINT_TRACE_2(
				 "indexEntry[%d], pMasterContext->entryMsbLen[%d]",
				 indexEntry,
				 pMasterContext->entryMsbLen);


	if (status == META_SUCCESS)
	{
		/* The end offset calculation is INCLUSSIVE:
		   start offset = the first byte of this index entry
		   end offset   = the first byte of the NEXT index entry

			end = entry_index * entry_len - 1
		   start = end - entry_len
		*/

		XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen); /*lint !e644 the variable pMasterContext was initialized */
		XI64SetLong(&indexEntry64, 0, indexEntry);
		XI64Mul(&endOffset, &entryMsbLen64, &indexEntry64);

		if (pFileOffsetStart != NULL)
		{
			XI64Sub(pFileOffsetStart, &endOffset, &entryMsbLen64);
		}
		if (pFileOffsetEnd != NULL)
		{
			XI64Sub(pFileOffsetEnd, &endOffset, &One64);
		}
	}

	if (bShouldAcquireSem == XTRUE)
	{
		status = releaseContext(masterConHandle, status, XTRUE);
	}

    return(status);
}

/*===========================================================================*/
META_STATUS MetaIndexGetLastMblockDuration(META_CONTEXT   masterConHandle,
					   XULONG        *pLastMblockDuration)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetLastMblockDuration");

    META_STATUS             status;
    INDEX_MASTER_CONTEXT   *pMasterContext;
    XI64                    lastIndexTimeDelta64;
    XLONG		    		tmpHigh;
    META_MIT_INDEX_MBLOCK   lastMblockProperties;

    status = META_SUCCESS;

    /* Get the Context, returning failure on error */
    status = getMasterContext(masterConHandle, &pMasterContext);

    if (status == META_SUCCESS)
    {
		/* Get the last Mblock number, in order to update its entry */
		status = MetaMitGetLastIndexMblockByMaster(pMasterContext->masterConHandle,
							 (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
							 (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
							 &lastMblockProperties);
		if (status != META_SUCCESS)
		{
		    META_PRINT_FATAL_0( "Failed to get last mblock by master.");
		}
    }

    if (status == META_SUCCESS)
    {
		/*
		   Assume that it is illegal that last mblock is GCED, since truncate
		   should have happened before the append.
		   If the last mblock in the record was GCED, this record cannot be appended
		   truncate should have happened before
		*/
		if ((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0U) /*lint !e644 the variable lastMblockProperties was initialized */
		{
		    META_PRINT_FATAL_1(
				 "Given mblock %u was GCED! Cannot update!",
				 lastMblockProperties.mblockNum);
		    status = META_FAILURE;
		}
    }

    if (status == META_SUCCESS)
    {
		if (MetaUtlTestInvalidUI64(&(lastMblockProperties.firstIndexTime)))
		{
		    META_PRINT_FATAL_0( "last mblock first time invalid!");
		    status = META_FAILURE;
		}
		if (MetaUtlTestInvalidUI64(&(pMasterContext->lastRecordEnt.time)))
		{
		    META_PRINT_FATAL_0( "context last record entry time invalid!");
		    status = META_FAILURE;
		}
    }

    if (status == META_SUCCESS)
    {
		/* mblock duration = end - start + 1 */
		XI64Sub(&lastIndexTimeDelta64,
			&(pMasterContext->lastRecordEnt.time),
			&(lastMblockProperties.firstIndexTime));
		XI64Add(&lastIndexTimeDelta64,
			&lastIndexTimeDelta64,
			&One64);
		tmpHigh = 0;
		XI64GetLong(&lastIndexTimeDelta64,
			    &tmpHigh,
			    pLastMblockDuration);
		if (tmpHigh != 0)
		{
		    META_PRINT_FATAL_1(
				 "Error while calculating time delta, tmpHigh=%lu",
				 tmpHigh);
		    status = META_FAILURE;
		}
    }

    return(releaseContext(masterConHandle, status, XTRUE));
}

/*=========================================================================*/
META_STATUS MetaIndexGc	(META_CONTEXT		masterConHandle,
						 META_PACKET_NUM	gcStartPacket,
						 META_PACKET_NUM	gcEndPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGc");

	META_STATUS					metaStatus;
	INDEX_MASTER_CONTEXT		*pMasterContext;
	META_MIT_INDEX_MBLOCK		firstMblockToGc;
	META_MIT_INDEX_MBLOCK		lastMblockToGc;
	MASTER_CONTEXT_INFO			masterConInfo;
	XBOOL						bSemaphoreAcquired;
	XBOOL						bFileStartGced;
	XBOOL						bFileEndGced;
	META_TIME					tempTime;
	XBOOL						bShouldGC;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_3(
		"(masterConHandle=0x%lx, gcStartPacket=%s, gcEndPacket=%s)",
		masterConHandle,
		MetaUtlXi64ToHex(gcStartPacket, hex64Buffer),
		MetaUtlXi64ToHex(gcEndPacket, hex64Buffer2));

	bSemaphoreAcquired = XFALSE;
	bFileStartGced = XFALSE;
	bFileEndGced = XFALSE;
	bShouldGC = XTRUE;

	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_1(
			"getMasterContext return metaStatus=%u",
			metaStatus);
	}
	else
	{
		bSemaphoreAcquired = XTRUE;

		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_1(
				"MetaUtlGetMasterContextInfo return metaStatus=%u",
				metaStatus);
		}
	}

	if (META_SUCCESS == metaStatus)
	{
		/*check if we are doing GC at beginning or end of shrec */
		if (XI64Equal0(&gcStartPacket))
		{
			bFileStartGced = XTRUE;
		}
		if (XI64GE(&gcEndPacket, &(pMasterContext->lastRecordEnt.offset)))
		{
			bFileEndGced = XTRUE;
		}

		metaStatus = getFirstMblockToGc(
							masterConInfo.playConHandle, /*lint !e644 the variable masterConInfo was initialized */
							gcStartPacket,
							&firstMblockToGc);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_WARN_1("getFirstMblockToGc return metaStatus=%u", metaStatus);

			/*	MSCQ594505: In case first entry is not zero but the time is VERY small (less than 5 seconds)
				it means there was a problem during recording ((0,0) entry was not saved) but
				we don't want to return an error, just exit without doing a GC */
			XI64SetLong(&tempTime, 0, 5000U);

			if (	(metaStatus == META_WARN_BEFORE_BEGIN)
				&&	(XI64Equal0(&gcStartPacket))
				&&	(XI64GR(&pMasterContext->firstAvailEnt.indexEntry.offset, &Zero64))
				&&	(!XI64GE(&pMasterContext->firstAvailEnt.indexEntry.time, &tempTime))
				)
			{
				metaStatus = META_SUCCESS;
				bShouldGC = XFALSE;

				META_PRINT_WARN_3(
							"getFirstMblockToGc returned META_WARN_BEFORE_BEGIN, not performing GC, "
							"returning SUCCESS, masterconHandle=0x%lx, firstAvailEnt packet=%s, time =%s",
							masterConHandle,
							MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer),
							MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer2));
			}
		}
	}

	if (	(META_SUCCESS == metaStatus)
		&&	(bShouldGC == XTRUE)
		)
	{
		metaStatus = getLastMblockToGc(masterConInfo.playConHandle,
			gcEndPacket,
			bFileEndGced,
			&lastMblockToGc);

		if (META_SUCCESS != metaStatus)
		{

			META_PRINT_ERROR_1(
				"getLastMblockToGc return metaStatus=%u",
				metaStatus);
		}
	}


	/*
	  Perform GC if got valid mblocks and the start<= lastMblock
	  & the GC is not all file which currently not supported

	  The third condition is to exclude a case where the gc is
	  within the mblock.  In this case, (for example if it is
	  in mblock 3), first would return 4 and last would return
	  2, then we don't want to do GC.
	*/
	if (	(META_SUCCESS == metaStatus)
		&&	(bShouldGC == XTRUE)
		&&	(META_INVALID_MBLOCK_NUM != firstMblockToGc.mblockNum)  /*lint !e644 the variable firstMblockToGc was initialized */
		&&	(firstMblockToGc.mblockNum <= lastMblockToGc.mblockNum)  /*lint !e644 the variables firstMblockToGc and lastMblockToGc were initialized */
		&&	(	(XFALSE == bFileStartGced)
			||	(XFALSE	== bFileEndGced)
			)
		)
	{
		/*
		  We first mark the mblocks as GCed in MIT table, and then call
		  updateIndContextBeforeGc, as it will call updatePlayFiles, and
		  we don't want it to open a file that we intend to GC
		*/

		metaStatus = MetaMitSetIndexMblockRangeAttributes(
													masterConHandle,
													firstMblockToGc.mblockNum,
													lastMblockToGc.mblockNum,
													META_MIT_ATTRIBUTE_WAS_GCED);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_1(
				"MetaMitSetIndMblockRangeAttributes return metaStatus=%u",
				metaStatus);
		}
		else
		{
			/*
				for PFR support do flush after mark the files in MIT as GC'ed and
				before delete
			*/
			metaStatus = MetaManFlushRecordSemAleradyAcquired(
													masterConHandle,
													META_NUM_CONTEXT_FILES);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
					"MetaManFlushRecordSemAleradyAcquired status=%d,"
					" masterConHandle=0x%lx",
					metaStatus,
					masterConHandle);
			}

		}
		if (META_SUCCESS == metaStatus)
		{
			metaStatus = updateIndContextBeforeGc(masterConHandle,
												firstMblockToGc.mblockNum,
												firstMblockToGc.firstIndexFileOff,
												firstMblockToGc.firstIndexPacket,
												lastMblockToGc.mblockNum,
												lastMblockToGc.lastIndexFileOff,
												lastMblockToGc.lastIndexPacket);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_1(
					"updateIndContextBeforeGc return metaStatus=%u",
					metaStatus);
			}
		}


		if(META_SUCCESS == metaStatus)
		{
			metaStatus = MetaBufDeleteGcFiles(masterConHandle,
											  META_INDEX_FILE,
											  firstMblockToGc.mblockNum,
											  lastMblockToGc.mblockNum);
			if (META_SUCCESS != metaStatus)
			{

				META_PRINT_ERROR_1(
					"MetaBufDeleteGcFiles return metaStatus=%u",
					metaStatus);
			}
		}

		if (XTRUE == bFileStartGced)
		{
			metaStatus = updateIndDataBeginFileGced(pMasterContext,
													masterConInfo.playConHandle,
													lastMblockToGc.mblockNum);

			if (META_SUCCESS != metaStatus)
			{

				META_PRINT_ERROR_1(
					"MetaBufDeleteGcFiles return metaStatus=%u",
					metaStatus);
			}
		}
		if (XTRUE == bFileEndGced)
		{
			metaStatus = updateIndDataEndFileGced(pMasterContext,
												  masterConInfo.playConHandle,
												  firstMblockToGc.mblockNum);
			if (META_SUCCESS != metaStatus)
			{

				META_PRINT_ERROR_2(
					"updateIndDataEndFileGced return metaStatus=%u m.Con=0x%lx",
					metaStatus,
					pMasterContext->masterConHandle);
			}
			else
			{
				metaStatus = MetaBufUpdateMstrFilesAfterGcEndFile(masterConHandle,
																  META_INDEX_FILE);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_2(
						"MetaBufUpdateMstrFilesAfterGcEndFile return"
						" metaStatus=%u m.Con=0x%lx",
						metaStatus,
						masterConHandle);

				}
			}
		}

	}
	else if (	(META_SUCCESS == metaStatus)
			&&	(bShouldGC == XTRUE)
			&&	(XTRUE == bFileEndGced)
			&&	(XTRUE == bFileStartGced)
			)
	{
		META_PRINT_WARN_1(
			"THE GC HOLE CONTAIN ALL THE SHREC - NOT SUPPORTED NOT"
			" DOING GC, masterconHandle=0x%lx",
			masterConHandle);
	}
	else
	{
		/* MISRA requires else at the end of if-else if statements */
	}

	if (XTRUE == bSemaphoreAcquired)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_1(
				"releaseContext return metaStatus=%u",
				metaStatus);
		}
	}

	return (metaStatus);
}

/*========================================================================*/
META_STATUS MetaIndTruncatePreGcHandling(META_CONTEXT		masterConHandle,
							  META_PACKET_NUM	truncatePoint,
							  XBOOL				*pBGcNeeded )
{
	META_DEBUG_DEFINE_FUNC("MetaIndTruncatePreGcHandling");

	META_STATUS				metaStatus;
	META_MIT_INDEX_MBLOCK	indexMblock;
	unsigned int			mblockToDelete;

	mblockToDelete = 0U;

	metaStatus = MetaMitGetLastIndexMblockByMaster(masterConHandle,
		META_MIT_ATTRIBUTE_UNDEFINED,
		META_MIT_ATTRIBUTE_WAS_GCED,
		&indexMblock);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaMitGetLastIndexMblockByMaster return"
			"tmpStatus=%u, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}

	if(META_SUCCESS == metaStatus)
	{
		/*
			if truncatePoint < indexMblock.firstIndexPacket GC needed because
			the truncate is not in the last mblock since the truncate packet
			should be thrown but if the truncate point is 0 no need to do GC
			if the truncate is at packet 0 we can't do GC at begin & end file.
			since the mit is inclusive and the truncate throws the truncate packet
			the second condition is GE and inc case of 0 we are not doing GC
			in advance the firstIndexPacket might not be stored yet in case of signal failure
			without streaming
		*/
		if (	(!XI64Equal0(&truncatePoint))
			&&	(XI64GE(&(indexMblock.firstIndexPacket), &truncatePoint ))
			)
		{
			*pBGcNeeded = XTRUE;
		}
		else
		{
			*pBGcNeeded = XFALSE;
		}
       	/*
			support PFR try to delete the last MBLOCK+1
		*/
		mblockToDelete = indexMblock.mblockNum + 1U;

		/*
			support PFR try to delete the last MBLOCK+1
		*/
		if (0U != mblockToDelete)
		{

			metaStatus = MetaBufDeleteGcFiles(masterConHandle,
											  META_INDEX_FILE,
											  (META_MBLOCK_NUM)mblockToDelete,
											  (META_MBLOCK_NUM)mblockToDelete);
		}
	}
	META_PRINT_DEBUG_2(
		"masterConHandle=0x%lx, *pBGcNeeded=%s",
		masterConHandle,
		(XTRUE == *pBGcNeeded)?"XTRUE":"XFALSE");



	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaIndexSetMblockPropertiesForAppend	(META_CONTEXT   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexSetMblockPropertiesForAppend");

	META_STATUS 						status;
	META_STATUS 						contextStatus;
	INDEX_MASTER_CONTEXT				*pMasterContext;

	status = META_SUCCESS;

	contextStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (contextStatus == META_SUCCESS)
	{
		status = setMblockPropertiesForAppend (pMasterContext);
	}
	else
	{
		META_PRINT_ERROR_1( "failed to getMasterContext, masterConHandle: 0x%lx",
			masterConHandle);
	}

	if (contextStatus == META_SUCCESS)
	{
		contextStatus = releaseContext(masterConHandle, status, XTRUE);
	}

	if (	(contextStatus != META_SUCCESS)
		&&	(status == META_SUCCESS)
		)
	{
		status = contextStatus;
	}




	return (status);
}

/*===========================================================================*/
META_STATUS MetaIndexUpdateLastEntryToLastMblock	(META_CONTEXT   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexUpdateLastEntryToLastMblock");

	META_STATUS 						status;
	META_STATUS 						contextStatus;
	INDEX_MASTER_CONTEXT				*pMasterContext;

	status = META_SUCCESS;

	contextStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (contextStatus == META_SUCCESS)
	{
		status = updateLastEntryToLastMblock (pMasterContext);
	}
	else
	{
		META_PRINT_ERROR_1(
			"failed to getMasterContext, masterConHandle: 0x%lx",
			masterConHandle);
	}

	if (contextStatus == META_SUCCESS)
	{
		contextStatus = releaseContext(masterConHandle, status, XTRUE);
	}

	if (	(contextStatus != META_SUCCESS)
		&&	(status == META_SUCCESS)	)
	{
		status = contextStatus;
	}


	return (status);
}


/*===========================================================================*/
META_STATUS MetaIndexGetLastCachedEntry	(META_CONTEXT   masterConHandle,
												 META_TIME		   *pTime,
												 META_PACKET_NUM   *pPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetLastCachedEntry");

	META_STATUS				metaStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	int 					indexOfLastCachedEntry;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Context, returning failure on error.
	 */
	metaStatus = getMasterContext(masterConHandle, &pMasterContext);

	if (metaStatus == META_SUCCESS)
	{
		/*
		 Find the last cached entry in cahce
		*/
		META_IND_SET_TO_LAST_CACHED_ENTRY(pMasterContext->firstFreeEntryToRecord,indexOfLastCachedEntry);

		/*
		 Make sure there was really an entry cached in that spot
		*/
		if (!(MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[indexOfLastCachedEntry].offset))))
		{
			*pTime			= pMasterContext->entryToRecord[indexOfLastCachedEntry].time;
			*pPacketNumber	= pMasterContext->entryToRecord[indexOfLastCachedEntry].offset;

			META_PRINT_DEBUG_3(
						 "mcon=0x%lx: returning entry from cache"
						 " Time[%s], Packet[%s]",
						 masterConHandle,
						 MetaUtlXi64ToHex(*pTime, hex64Buffer),
						 MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2));
		}
		else
		{
			*pTime = pMasterContext->lastRecordEnt.time;
			*pPacketNumber = pMasterContext->lastRecordEnt.offset;

			META_PRINT_DEBUG_3(
						 "mcon=0x%lx: returning entry from lastRecordEnt"
						 " Time[%s], Packet[%s]",
						 masterConHandle,
						 MetaUtlXi64ToHex(*pTime, hex64Buffer),
						 MetaUtlXi64ToHex(*pPacketNumber, hex64Buffer2));
		}

		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}

	return metaStatus;
}

#ifdef META_BUILD_UNUSED
/*===========================================================================*/
META_STATUS MetaIndexGetFirstEntry	(META_CONTEXT   	playConHandle,
									 META_TIME		   *pTime,
									 META_PACKET_NUM   *pPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetFirstEntry");

	META_STATUS 		metaStatus;
	META_INDEX_ENTRY	indexEntry;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = getFirstAvailEntry(playConHandle, &indexEntry);

	if (metaStatus == META_SUCCESS)
	{
		if (pTime != NULL)
		{
			*pTime = indexEntry.time;
		}
		if (pPacket != NULL)
		{
			*pPacket = indexEntry.offset;
		}
		META_PRINT_DEBUG_3 ("con play=0x%lx, time=%s, packet=%s",
			playConHandle,
			MetaUtlXi64ToHex(indexEntry.time, hex64Buffer),
			MetaUtlXi64ToHex(indexEntry.offset, hex64Buffer2));
	}
	else
	{
		META_PRINT_ERROR_3 ("con play=0x%lx, failed. return status %s [%d]",
			playConHandle,
			MetaUtlStatusToString(metaStatus),
			metaStatus);
	}
	return metaStatus;
}
#endif
/*===========================================================================*/
META_STATUS MetaIndexGetInterpolation (XI64		xBeg,
									 XI64		xEnd,
									 XI64		xDes,
									 XI64		yBeg,
									 XI64		yEnd,
							         XI64	   *yDes)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetInterpolation");

	XI64				temp64;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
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
		META_PRINT_FATAL_2( "Division by zero- xBeg=%s, xEnd=%s",
					  MetaUtlXi64ToHex(xBeg, hex64Buffer),
					  MetaUtlXi64ToHex(xEnd, hex64Buffer2));
		META_PRINT_FATAL_3( "xDes=%s, yBeg=%s, yEnd=%s",
					  MetaUtlXi64ToHex(xDes, hex64Buffer),
					  MetaUtlXi64ToHex(yBeg, hex64Buffer2),
					  MetaUtlXi64ToHex(yEnd, hex64Buffer3));
		return(META_FAIL_INTERNAL);
	}
	XI64Div(yDes, yDes, &temp64);
	XI64Add(yDes, yDes, &yBeg);

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaIndexGetRecordedEntryTypes (META_CONTEXT		playConHandle,
											META_ENTRY_TYPE		*pEntryTypeMask)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexGetRecordedEntryTypes");

	META_STATUS				metaStatus;
	INDEX_MASTER_CONTEXT	*pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	XBOOL					bSemAcquired;

	*pEntryTypeMask = META_ENTRY_TYPE_UNDEFINED;
	bSemAcquired = XFALSE;

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO(metaStatus == META_SUCCESS);

	metaStatus = getMasterContext(playConInfo.masterConHandle, &pMasterContext);
	META_GO(metaStatus == META_SUCCESS);

	bSemAcquired = XTRUE;
	metaStatus = getRecordedEntryTypes (playConHandle, pMasterContext,(XULONG*)pEntryTypeMask);
	META_GO_ERROR_2(metaStatus == META_SUCCESS,
					"getRecordedEntryTypes failed, playConHandle=0x%lx, metaStatus=%s",
					playConHandle,
					MetaUtlStatusToString(metaStatus));

META_EXIT_POINT:

	if (bSemAcquired == XTRUE)
	{
		/*	Release the semaphore, returning failed status (if any).	*/
		metaStatus = releaseContext(playConInfo.masterConHandle, metaStatus, XTRUE);
	}

	META_PRINT_DEBUG_3(	"Returns: playConHandle=0x%lx, metaStatus=%s, pEntryTypeMask=0x%x",
					playConHandle,
					MetaUtlStatusToString(metaStatus),
					*pEntryTypeMask);

	return(metaStatus);

}
/******************** LOCAL FUNCTIONS *****************************************/


/******************************************************************************
 *
 * memoryRequest -- request the memory that needed to be allocate for this module
 *				this function called during the stb init
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successful,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS memoryRequest			(void)
{
	META_DEBUG_DEFINE_FUNC("memoryRequest");

	XULONG					minPlayBufferSize;
	XULONG					playbackBufferSize;
	XULONG					clearPlaybackBufferSize;
	XULONG					recordBufferSize;
	XULONG					pdlBufferSize;
	META_STATUS				status;
	STB_RECORD_PARAMS const *pStbStdRecordParams;
	STB_RECORD_PARAMS const *pStbStdPDLParams;
	STB_PLAY_PARAMS const 	*pStbStdPlayParams;
	STB_PLAY_PARAMS const 	*pStbStdClearPlayParams;

	/* get the parameters for calculate the memory needs */
	status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_RECORD_PARAMS,(void**)&pStbStdRecordParams);

	if (status == META_SUCCESS)
	{
		status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PDL_PARAMS, (void**)&pStbStdPDLParams);
	}
	if (status == META_SUCCESS)
	{
		status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PLAY_PARAMS, (void**)&pStbStdPlayParams);
	}
	if (status == META_SUCCESS)
	{
 		status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS, (void**)&pStbStdClearPlayParams);
	}

	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("MetaParGetParameter failed");
	}

	/* mark the needed memory per connection type*/
	if (status == META_SUCCESS)
	{
		/* MASTER */
		MetaBufCalcRecBufSize(pStbStdRecordParams->indexWinWid*EntryMsbLen, XFALSE, &recordBufferSize);
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordBufferSize);

		if (status == META_SUCCESS)
		{
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordBufferSize);
		}

		if (status == META_SUCCESS)
		{
			MetaBufCalcRecBufSize(pStbStdPDLParams->indexWinWid*EntryMsbLen, XFALSE, &pdlBufferSize);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,pdlBufferSize);
		}

		/* PLAY */
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,minPlayBufferSize);
		}
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,minPlayBufferSize);
		}
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,minPlayBufferSize);
		}
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,minPlayBufferSize);
		}
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdPlayParams->indexWinWid*EntryMsbLen, &playbackBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playbackBufferSize);
		}
		if (status == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdClearPlayParams->indexWinWid*EntryMsbLen, &clearPlaybackBufferSize, NULL);
			status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,clearPlaybackBufferSize);
		}
		if (status != META_SUCCESS)
		{
			META_PRINT_ERROR_0 ("MetaMemRequest failed");
		}
	}

	return(status);
}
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
	META_DEBUG_DEFINE_FUNC("readContextDesc");

	META_STATUS				status;
	XUCHAR					msbBuffer[500];
	META_CONTEXT_FILE		contextDescFile;
	META_FILE_OFF			readOffset;
	META_FILE_OFF			bufferReadLen;
	META_BUFFER_OFF			readLength;
	XULONG					descHeadLen;
	XLONG					tmpHigh;
	PLAY_CONTEXT_INFO		playConInfo;
	int 					i;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/* Get the Play Context Info, returning failure on error. */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if (status != META_SUCCESS)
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
    XI64SetLong(&readOffset, 0, 1U);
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
		META_PRINT_FATAL_2( "descFileOffset=%s, descFileEnd=%s!",
					  MetaUtlXi64ToHex(descFileOffset, hex64Buffer),
					  MetaUtlXi64ToHex(descFileEnd, hex64Buffer2));
		return(META_FAIL_INTERNAL);
	}
	if (readLength > sizeof(msbBuffer))
	{
		readLength = sizeof(msbBuffer);
	}
	if (readLength < 1U)
	{
		META_PRINT_FATAL_1( "File length %lu too small!",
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
		META_PRINT_FATAL_2( "Read length %lu, Descriptor MSB Head length %lu!",
					  readLength,
					  descHeadLen);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	/*
	  Now convert the Context Descriptor from MSB format, and check for invalid
	  fields.
	 */
	if ((status = MetaUtlMsbToStruct(&msbBuffer[descHeadLen + 1U],
									 &msbBuffer[1],
									 descHeadLen,
									 pMasterContext,
									 contextFieldDescs)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Context Descriptor MSB error!");
		return(status);
	}
	if (pMasterContext->descVersion < MIN_DESC_VER)
	{
		META_PRINT_FATAL_2( "Context %lu has Descriptors Version %u!",
					  playConInfo.masterConHandle,
					  pMasterContext->descVersion);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	pMasterContext->masterConHandle = playConInfo.masterConHandle;

	/*
	  Save the offset of the Descriptor MSB, in case we append.
	 */
	XI64SetLong(&pMasterContext->descMsbOff, 0, (descHeadLen + 1U));
	XI64Add(&pMasterContext->descMsbOff, &pMasterContext->descMsbOff, &descFileOffset);

	pMasterContext->firstEntryToRecord = 0;
	pMasterContext->firstFreeEntryToRecord = 0;
	for (i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
	{
		MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].time);
		MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].offset);
	}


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
	META_DEBUG_DEFINE_FUNC("setContextEntries");

	META_STATUS				status;
	XI64					numEntries64;
	XI64	                entryMsbLen64;
	XLONG					xi64High;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	/*
	  Check the end-of-buffer offset and use it to compute the number of entries.
	 */
	if (!XI64GE(&endOffset, &pMasterContext->firstEntryOff))
	{
		META_PRINT_FATAL_2( "File length %s too small for First Entry offset %s!",
					  MetaUtlXi64ToHex(endOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->firstEntryOff, hex64Buffer2));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}
	XI64Sub(&numEntries64, &endOffset, &pMasterContext->firstEntryOff);
	XI64SetLong(&entryMsbLen64, 0, (XULONG)(pMasterContext->entryMsbLen));
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pMasterContext->numEntries);
	if (xi64High != 0)
	{
		META_PRINT_FATAL_1( "Invalid number of entries %s!",
					  MetaUtlXi64ToHex(numEntries64, hex64Buffer));
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	/*
	  Set firstAvailEnt to the first complete Entry in the Index File.
	 */
	XI64SetLong(&numEntries64, 0, ((XULONG)(pMasterContext->entryMsbLen) - 1U));
	XI64Add(&numEntries64, &numEntries64, &baseOffset);
	XI64Div(&numEntries64, &numEntries64, &entryMsbLen64);
	XI64GetLong(&numEntries64, &xi64High, &pMasterContext->firstAvailEnt.entryNumber);
	if (xi64High != 0)
	{
		META_PRINT_FATAL_1( "Invalid base offset %s!",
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

	META_PRINT_DEBUG_5( "firstAvailEnt=%lu, firstAvailEnt.indexEntry.offset=%s "
		"pMasterContext->lastRecordEnt.offset=%s, firstPostCutEnt.entryNumber=%lu, numEntries=%lu ",
		pMasterContext->firstAvailEnt.entryNumber,
		MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer),
		MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2),
		pMasterContext->firstPostCutEnt.entryNumber,
		pMasterContext->numEntries);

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
 *		bIsCachedEntry		is chched entry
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
								 const META_INDEX_ENTRY *const	pIndexEntry,
								 XBOOL							bIsCachedEntry)
{
	META_DEBUG_DEFINE_FUNC("recordEntry");

	META_STATUS				status;

	MASTER_CONTEXT_INFO	    masterConInfo;
	INDEX_PLAY_CONTEXT	    *pPlayContext;
	int						indexOfEntryToRecord;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	   we check that the packet doesn't exist in the index file.
	   if yes, we will drop the second one.
	   if last, it means that it is the first packet and
	   in this case we will store it.

	*/
	if( (pMasterContext->numEntries != 0U )
		&& XI64Equal(&(pMasterContext->lastRecordEnt.time),&(pIndexEntry->time))
		&& XI64Equal(&(pMasterContext->lastRecordEnt.offset),&(pIndexEntry->offset)))
	{
		META_PRINT_DEBUG_2(
			"pIndexEntry->offset=%s ,pIndexEntry->time=%s"
			"Already exist in the index file",
			MetaUtlXi64ToHex(pIndexEntry->offset, hex64Buffer),
			MetaUtlXi64ToHex(pIndexEntry->time, hex64Buffer2));
		return(META_SUCCESS);

		pMasterContext->bExpectRecordFirstEntry = XFALSE;
	}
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
	  If the cache was full and another entry was to be cached, then the first entry
	  in the cache was already recorded.  Thus it is possible that the entry coming
	  in here has an offset SMALLER than the offset of the last entry recorded.  If this
	  is the case, then "drop" the new entry - don't save it.
	  Print a warning message, but return successful status.
	  if the index entry offset
	*/
	if(		(XFALSE == pMasterContext->bExpectRecordFirstEntry)
		&&	(XI64GE(&(pMasterContext->lastRecordEnt.offset),&(pIndexEntry->offset))))
	{
		META_PRINT_WARN_2(
						"pIndexEntry->offset=%s is not greater "
						"than pMasterContext->lastRecordEnt.offset=%s: "
						"Discarding and not recording pIndexEntry ",
						MetaUtlXi64ToHex(pIndexEntry->offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
		return(META_SUCCESS);
	}
	/*
		TBD Netanel: review this fix it is quite patch the first entry is discarded without this fix since
		pMasterContext->lastRecordEnt.offset == pIndexEntry->offset
	*/
	pMasterContext->bExpectRecordFirstEntry = XFALSE;

	/*
		if this entry is bigger than what we have in cache, do it (record the entry) for both cache and this
		else do it for just this and (erase cache if they were the same)
	*/

	/* if entryToRecord has data, AND IT DIDN'T come from cache */
	if (	(bIsCachedEntry == XFALSE)
		&&	(!(MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[pMasterContext->firstEntryToRecord].offset))))
	   )
	{
	    /*
	       Go through all entries in entryToRecord.
	       if this entry packet is bigger than the given entryToRecord then
	       record the entryToRecord and invalidate it
	       The entries in entryToRecord are in incremental order by packet,
	       so exit the "while" at the first entryToRecord that is larger than
	       the entry packet.
	    */
	    indexOfEntryToRecord = pMasterContext->firstEntryToRecord;

		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		while (		(!(MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset))))
				&&	(XI64GR(&(pIndexEntry->offset),&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset)))
			   )
		/*lint +esym(960, 12.4) */
		{
			if (	XI64GE (&pMasterContext->lastRecordEnt.offset, &(pMasterContext->entryToRecord[indexOfEntryToRecord].offset))
				||	XI64GE (&pMasterContext->lastRecordEnt.time, &(pMasterContext->entryToRecord[indexOfEntryToRecord].time)))
			{
		        META_PRINT_ERROR_5(
						        "[m.con=0x%lx] Entries not sequential. Entry was not saved! "
						        "lastRecordEnt.offset=%s , entryToRecord.offset=%s ,lastRecordEnt.time=%s,entryToRecord.time=%s ",
								pMasterContext->masterConHandle,
						        MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer),
						        MetaUtlXi64ToHex(pMasterContext->entryToRecord[indexOfEntryToRecord].offset, hex64Buffer2),
						        MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer3),
						        MetaUtlXi64ToHex(pMasterContext->entryToRecord[indexOfEntryToRecord].time, hex64Buffer4));
				/* CQMSCQ1558668: In this case the entery was not saved but we are not returning error status because of the repercussion this could cause to the calling functions */
			}
			else
			{
				status = writeIndexEntry(pMasterContext, &(pMasterContext->entryToRecord[indexOfEntryToRecord]));
				if (status != META_SUCCESS)
				{
					META_PRINT_FATAL_0( "writeIndexEntry failed");
					return(status);
				}
				pMasterContext->lastRecordEnt = pMasterContext->entryToRecord[indexOfEntryToRecord];
				status = updateNumEntriesInContext(pMasterContext, pPlayContext);
				if (status != META_SUCCESS)
				{
					META_PRINT_FATAL_0( "Failed to update num entries!");
					return(status);
				}
			}

			/* Invalidate the cache entry that was recorded */
			MetaUtlSetInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset));
			MetaUtlSetInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].time));

			/*
			  Move on to the next cache entry for next while loop, wrapping around
			  cyclic array if necessary.
			*/
			indexOfEntryToRecord = (indexOfEntryToRecord+1)%MAX_NUM_ENTRIES_TO_CACHE;
		} /* while */

	    /*
	      Upon exiting the while loop, all cached entries that are smaller than
	      the current entry have been recorded and invalidated.
	    */

	    /*
	       If this entry packet is equal to entryToRecord then
	       just invalidate entryToRecord and set firstEntryToRecord to be indexOfEntryToRecord +1
	    */
	    if (XI64Equal(&(pIndexEntry->offset),&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset)))
	    {
			MetaUtlSetInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].offset));
			MetaUtlSetInvalidUI64(&(pMasterContext->entryToRecord[indexOfEntryToRecord].time));
			/*
			  Set firstEntryToRecord to be indexOfEntryToRecord +1 (wrap around in cyclic array
			  if needed), since indexOfEntryToRecord was invalidated, and the next one
			  (if it exists) is yet to be recorded.
			*/
			pMasterContext->firstEntryToRecord = (indexOfEntryToRecord +1)%MAX_NUM_ENTRIES_TO_CACHE;
	    }
	    else
	    {
			/*
			  Set firstEntryToRecord to be indexOfEntryToRecord, as this is the first one
			  that has not yet been recorded.
			*/
			pMasterContext->firstEntryToRecord = indexOfEntryToRecord;
	    }
	} /* if entryToRecord has data */


	/*
	  At this point, all cache entries that need to be recorded have
	  been recorded.  Now record the given entry.
	*/
	if (	XI64GR(&(pMasterContext->lastRecordEnt.time), &(pIndexEntry->time))
		|| 	XI64GR(&(pMasterContext->lastRecordEnt.offset),&(pIndexEntry->offset)))
	{
		META_PRINT_ERROR_4( "Entries not sequential. Entry was not saved! "
							"lastRecordEnt.time = %s , pIndexEntry->time %s , "
							"lastRecordEnt.offset = %s ,pIndexEntry->offset = %s ",
							MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
							MetaUtlXi64ToHex(pIndexEntry->time, hex64Buffer2),
							MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer3),
							MetaUtlXi64ToHex(pIndexEntry->offset, hex64Buffer4));
		/* CQMSCQ1558668: In this case the entery was not saved but we are not returning error status because of the repercussion this could cause to the calling functions */
	}
	else
	{
		status = writeIndexEntry(pMasterContext, pIndexEntry);
		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "writeIndexEntry failed");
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
			XI64SetLong(&pMasterContext->lastRecordEnt.time, 0, 0U);
		}

		status = updateNumEntriesInContext(pMasterContext, pPlayContext);
		if (status != META_SUCCESS)
		{
		    META_PRINT_FATAL_0( "Failed to update num entries at end!");
		    return(status);
		}

		if(pMasterContext->bFirstEntryWasRecorded == XFALSE)
		{
			pMasterContext->bFirstEntryWasRecorded = XTRUE;
			META_PRINT_DEBUG_0  ("First entry was recorded, bFirstEntryWasRecorded is set to XTRUE");
		}
	}

	return(META_SUCCESS);
}

/******************************************************************************
*
* writeIndexEntry -- write index entry to the disk
*
*
* INPUTS
*		playConHandle	-> Master Context Descriptor
*		pIndexEntry		-> the entry entry to write
*
* OUTPUTS
*		returns			META_SUCCESS if entry was written,
*						failure status if not
*
******************************************************************************/
static META_STATUS writeIndexEntry(	INDEX_MASTER_CONTEXT	*pMasterContext,
									const META_INDEX_ENTRY 		* const pIndexEntry)
{
	META_DEBUG_DEFINE_FUNC("writeIndexEntry");

	XUCHAR				msbBuffer[100];
	META_STATUS			metaStatus;

	/* Convert the Entry to MSB format and store it */
	metaStatus = MetaUtlStructToMsb(pIndexEntry,
				 entryFieldDescs,
				 msbBuffer,
				 sizeof(msbBuffer));

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "Entry MSB error!");
	}
	else
	{
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
						META_INDEX_FILE,
						msbBuffer,
						(META_BUFFER_OFF)(pMasterContext->entryMsbLen),
						Invalid64);
		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "MetaWriteRecordBuffer error!");
		}
	}

#ifndef META_NON_DEBUG
	if (metaStatus == META_SUCCESS)
	{
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_ALL]++;

		if (pIndexEntry->type == META_INDEX_TYPE_TIME)
		{
			pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_TIME]++;
		}
		else if (pIndexEntry->type == (META_INDEX_TYPE_TIME | META_INDEX_TYPE_PTS))
		{
			pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_TIME_PTS]++;
		}
		else if (pIndexEntry->type == (META_INDEX_TYPE_IFRAME | META_INDEX_TYPE_APOINT))
		{
			pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_IFRAME_APOINT]++;
		}
		else if (pIndexEntry->type == (META_INDEX_TYPE_IFRAME | META_INDEX_TYPE_APOINT | META_INDEX_TYPE_PTS))
		{
			pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_PTS_IFRAME_APOINT]++;
		}
		else
		{
			META_PRINT_DEBUG_1( "unexpected index type %d", pIndexEntry->type);
		}
	}
#endif
	return(metaStatus);
}

#ifdef META_BUILD_ES_PES_INDEXING
/******************************************************************************
*
* getFirstAvailEntry -- returns the first available index entry in the index file
*
*
* INPUTS
*		playConHandle		-> Master Context Descriptor

* OUTPUTS
*		returns			META_SUCCESS if entry was read,
*						failure status if not
*		pIndexEntry		the first available entry
*
******************************************************************************/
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

	return(releaseContext(playConInfo.masterConHandle, metaStatus, XTRUE));
}
#endif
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
	META_DEBUG_DEFINE_FUNC("getEntriesByOffset");

	META_STATUS					metaStatus;
	CONTENT_INDEX_DESC		   *pLowDesc;
	CONTENT_INDEX_DESC		   *pHighDesc;
   	XI64						lowEntryNum64;
	META_INDEX_ENTRY		    lowEntry;
	XI64						highEntryNum64;
	META_INDEX_ENTRY		    highEntry;
	XI64						temp64;
	XLONG						tmpLong;
	XBOOL						isCloseEnough;
	int							negativeResCounter;
	XI64                        invalidTime;
	XBOOL						bAdjacentEntries;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	bAdjacentEntries = XFALSE;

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

	/*
		In case the cache entries are not adjacent reload them.
		it might happened if previously we return entries based on MIT where GC preform
	*/
	if (	(isFar(&pLowDesc->indexEntry.offset, &offset, &temp64) == XTRUE)
		||	((pHighDesc->entryNumber - pLowDesc->entryNumber) > 1U)
		)
	{
	    MetaUtlSetInvalidUI64(&invalidTime);
		if ((metaStatus = getLowAndHighEntries(playConHandle,
						   pMasterContext,
						   offset,
						   invalidTime,
						   &lowEntryNum64,
						   &lowEntry,
						   &highEntryNum64,
						   &highEntry,
						   &bAdjacentEntries)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Failed to get low and high entries.");
			return(metaStatus);
		}

		if(bAdjacentEntries == XTRUE)
		{
			XI64GetLong(&lowEntryNum64, &tmpLong, &(pLowDesc->entryNumber));
			XI64Set(&(pLowDesc->indexEntry.offset), &(lowEntry.offset));
			XI64Set(&(pLowDesc->indexEntry.time), &(lowEntry.time));

			XI64GetLong(&highEntryNum64, &tmpLong, &(pHighDesc->entryNumber));
			XI64Set(&(pHighDesc->indexEntry.offset), &(highEntry.offset));
			XI64Set(&(pHighDesc->indexEntry.time), &(highEntry.time));
		}
		else
		{
		    isCloseEnough = XFALSE;
			negativeResCounter = 0;
		    while(isCloseEnough == XFALSE)
			{
				if ((metaStatus = MetaIndexGetInterpolation(lowEntry.offset,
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
						META_PRINT_DEBUG_2  (
									   "MetaIndexGetInterpolation for "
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
						XI64SetLong(&temp64, 0, 0U);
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
							META_PRINT_ERROR_2(
									  "MetaIndexGetInterpolation for "
									  "offset %s returned negative number %s, - twice! "
									  "Setting offset to lastRecordEnt",
									  MetaUtlXi64ToHex(offset, hex64Buffer),
									  MetaUtlXi64ToHex(temp64, hex64Buffer2));
							isCloseEnough = XTRUE; /* never set to false */
							offset = pMasterContext->lastRecordEnt.offset;
							/* make sure that the limit boundaries will be at the EOF */
							XI64SetLong(&temp64, 0L, pMasterContext->numEntries-1U);
						}
						else
						{
							META_PRINT_ERROR_0(
										 "MetaIndexGetInterpolation "
										 "returned negative value twice");
							return(META_FAIL_INTERNAL);
						}
					}
				}

				XI64GetLong(&temp64, &tmpLong, &pLowDesc->entryNumber);
				if (tmpLong != 0)
				{
					/* if we got here it means that the number was too large and we don't allow it */
					META_PRINT_FATAL_2( "MetaIndexGetInterpolation for offset %s returned entry %s!",
								  MetaUtlXi64ToHex(offset, hex64Buffer),
								  MetaUtlXi64ToHex(temp64, hex64Buffer2));
					return(META_FAIL_INTERNAL);
				}
				if (pLowDesc->entryNumber >= pMasterContext->numEntries)
				{
					pLowDesc->entryNumber = pMasterContext->numEntries - 1U;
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
				pHighDesc->entryNumber = pLowDesc->entryNumber + 1U;
				if ((metaStatus = readPlaybackEntry(playConHandle,
													pMasterContext,
													pHighDesc->entryNumber,
													META_INDEX_TYPE_ANY,
													&pHighDesc->indexEntry)) != META_SUCCESS)
				{
					return(metaStatus);
				}

				XI64SetLong(&temp64, 0, OFFSET_MARGIN);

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
	}

	if(bAdjacentEntries == XFALSE)
	{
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
										(pHighDesc->entryNumber+1U))) != META_SUCCESS)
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
										(pLowDesc->entryNumber-1U))) != META_SUCCESS)
			{
				return(metaStatus);
			}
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
				META_TIME							entryTime,
				CONTENT_INDEX_DESC					descsBuffer[2],
				CONTENT_INDEX_DESC					**ppBeforeEntry,
				CONTENT_INDEX_DESC					**ppAfterEntry)
{
	META_DEBUG_DEFINE_FUNC("getEntriesByTime");

    META_STATUS					status;
    CONTENT_INDEX_DESC		   *pLowDesc;
    CONTENT_INDEX_DESC		   *pHighDesc;
    XI64						lowEntryNum64;
    META_INDEX_ENTRY		    lowEntry;
    XI64						highEntryNum64;
    META_INDEX_ENTRY		    highEntry;
    XI64						temp64;
    XLONG						tmpLong;
    META_INDEX_NUM				searchEntry;
    XBOOL						isCloseEnough;
	int							negativeResCounter;
    XI64                            invalidOffset;
	XBOOL						bAdjacentEntries;
	XULONG 						loopCounter;
#ifndef META_NON_DEBUG
    META_HEX64					hex64Buffer;
    META_HEX64					hex64Buffer2;
    META_HEX64					hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	bAdjacentEntries = XFALSE;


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

	/*
		In case the cache entries are not adjacent reload them.
		it might happened if previously we return entries based on MIT where GC preform
	*/
	if (	(isFar(&pLowDesc->indexEntry.time, &entryTime, &temp64) == XTRUE)
		||	((pHighDesc->entryNumber - pLowDesc->entryNumber) > 1U)
		)
	{
		MetaUtlSetInvalidUI64(&invalidOffset);
		if ((status = getLowAndHighEntries(playConHandle,
						   pMasterContext,
						   invalidOffset,
						   entryTime,
						   &lowEntryNum64,
						   &lowEntry,
						   &highEntryNum64,
						   &highEntry,
						   &bAdjacentEntries)) != META_SUCCESS)
		{
		    META_PRINT_FATAL_0( "Failed to get low and high entries.");
		    return(status);
		}

		if(bAdjacentEntries == XTRUE)
		{
			XI64GetLong(&lowEntryNum64, &tmpLong, &(pLowDesc->entryNumber));
			XI64Set(&(pLowDesc->indexEntry.offset), &(lowEntry.offset));
			XI64Set(&(pLowDesc->indexEntry.time), &(lowEntry.time));

			XI64GetLong(&highEntryNum64, &tmpLong, &(pHighDesc->entryNumber));
			XI64Set(&(pHighDesc->indexEntry.offset), &(highEntry.offset));
			XI64Set(&(pHighDesc->indexEntry.time), &(highEntry.time));
		}
		else
		{
			isCloseEnough = XFALSE;
			negativeResCounter = 0;
			loopCounter = 0U;
			while(isCloseEnough == XFALSE)
			{
				loopCounter++;
				/*
					The number of interpolations necessary should
					be less than the number of index entries in the
					file.  If the file is corrupt, an infinite loop
					may occur here, so exit with error after numEntries
					times in the loop so not to get stuck infinitely.
				*/
				if (loopCounter > (pMasterContext->numEntries + 10U))
				{
					META_PRINT_ERROR_4	(
									"In While loop %lu times, exiting with error to prevent "
									" infinite loop!  entryTime=%s, "
								   "highEntryTime=%s, lowEntryTime=%s",
									loopCounter,
									MetaUtlXi64ToHex(entryTime, hex64Buffer),
									MetaUtlXi64ToHex(highEntry.time, hex64Buffer2),
									MetaUtlXi64ToHex(lowEntry.time, hex64Buffer3));
					META_PRINT_ERROR_2 (
									"highEntryNum64=%s, lowEntryNum64=%s",
									MetaUtlXi64ToHex(highEntryNum64, hex64Buffer),
									MetaUtlXi64ToHex(lowEntryNum64, hex64Buffer2));

					return(META_FAILURE);
				}

				if ((status = MetaIndexGetInterpolation(lowEntry.time,
							   highEntry.time,
							   entryTime,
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
						META_PRINT_DEBUG_2  (
										"MetaIndexGetInterpolation for "
									   "time %s returned negative number %s, "
									   "resetting to 0!",
						MetaUtlXi64ToHex(entryTime, hex64Buffer),
						MetaUtlXi64ToHex(temp64, hex64Buffer2));
						/*
							if the interpolation returned a negative number, it means that the time requested was
						   very low, much much lower than the first recording entry.
						   In this case we will treat it as if interpolation returned 0, and WARN_BEFORE_BEGIN will
						   be returned to the caller.
						   also, if this happens - we will stop interpolating
						*/
						XI64SetLong(&temp64, 0, 0U);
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
						if (XI64GR(&entryTime,&pMasterContext->lastRecordEnt.time))
						{
							META_PRINT_ERROR_2(
									  "MetaIndexGetInterpolation for "
									  "time %s returned negative number %s, - twice! "
									  "Setting time to lastRecordEnt!",
									  MetaUtlXi64ToHex(entryTime, hex64Buffer),
									  MetaUtlXi64ToHex(temp64, hex64Buffer2));
							isCloseEnough = XTRUE; /* never set to false */
							entryTime = pMasterContext->lastRecordEnt.time;
							/* make sure that the limit boundaries will be at the EOF */
							XI64SetLong(&temp64, 0L, pMasterContext->numEntries-1U);
						}
						else
						{
							META_PRINT_ERROR_0(
										 "MetaIndexGetInterpolation "
										 "returned negative value twice");
							return(META_FAIL_INTERNAL);
						}
					}
				}

				XI64GetLong(&temp64, &tmpLong, &searchEntry);
				if (tmpLong != 0)
				{
					/* if we got here it means that the value was extremly large, and we don't allow it */
					META_PRINT_ERROR_2(
						"MetaIndexGetInterpolation for entryTime %s returned"
						" entry %s!",
						MetaUtlXi64ToHex(entryTime, hex64Buffer),
						MetaUtlXi64ToHex(temp64, hex64Buffer2));
					return(META_FAIL_INTERNAL);
				}


				if (searchEntry >= pMasterContext->numEntries)
				{
					searchEntry = pMasterContext->numEntries - 1U;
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
							searchEntry+1U)) != META_SUCCESS)
				{
					return(status);
				}

				XI64SetLong(&temp64, 0, TIME_MARGIN);

				/*
				  Check if the entries are close enough to the requested time, if not,
				  the boundaries that are used for the interpolation are updated
				  such that the next interpolation will be more accurate.
				*/
				if (isFar(&pLowDesc->indexEntry.time, &entryTime, &temp64) == XFALSE)
				{
					isCloseEnough = XTRUE;
				}
				else
				{
					if (XI64GR(&pLowDesc->indexEntry.time, &entryTime))
					{
						/* If we read the first entry, there is no need to interpolate before that */
						if ( pLowDesc->entryNumber == pMasterContext->firstAvailEnt.entryNumber )
						{
							isCloseEnough = XTRUE;
						}
						else
						{
							XI64SetLong(&highEntryNum64, 0, pLowDesc->entryNumber);
							highEntry	= pLowDesc->indexEntry;
						}
					}
					else if (XI64GR(&entryTime, &pHighDesc->indexEntry.time))
					{
						/* If we read the last entry, there is no need to interpolate beyond that */
						if ( pHighDesc->entryNumber == pMasterContext->numEntries )
						{
							isCloseEnough = XTRUE;
						}
						else
						{
							XI64SetLong(&lowEntryNum64, 0, pHighDesc->entryNumber);
							lowEntry	= pHighDesc->indexEntry;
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
		}
	} /* if isFar */

	if(bAdjacentEntries == XFALSE)
	{
	    /*
	      Move forward until the Higher Entry is after the specified one,
	      or until we reach the last Entry.
	      */
	    while (   (XI64GE(&entryTime, &pHighDesc->indexEntry.time))
		      && (pHighDesc->entryNumber < pMasterContext->numEntries))
	    {
			if ((status = getIndexEntry(playConHandle,
						    pMasterContext,
						    &pLowDesc,
						    &pHighDesc,
									(pHighDesc->entryNumber+1U))) != META_SUCCESS)
			{
			    return(status);
			}
	    }

	    /*
	      Move backwards until the Lower Entry isn't higher than the specified one,
	      or until we reach the first Entry.
		*/
	    while (   (XI64GR(&pLowDesc->indexEntry.time, &entryTime))
		      && (pLowDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber))
	    {
			if ((status = getIndexEntry(playConHandle,
						    pMasterContext,
						    &pHighDesc,
						    &pLowDesc,
									(pLowDesc->entryNumber-1U))) != META_SUCCESS)
			{
			    return(status);
			}
	    }
	}

    *ppBeforeEntry	= pLowDesc;
    *ppAfterEntry	= pHighDesc;
    return(META_SUCCESS);
}

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * getNextEntryByType -- get the next entry that corresponds to the given type.
 *
 * The returned entry is after the cut point and in case of MFS it's also after
 * the start boundary of the playback and before the end boundary.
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
	XBOOL                  continueLoop;

#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO	   masterConInfo;
	PLAY_CONTEXT_INFO	   playConInfo;
	META_PACKET_NUM        startPkt;
	META_PACKET_NUM        endPkt;
#endif

	/*
	  If the given index descriptor is lower than the cut point, set it to
	  an entry after the cut point
	*/
	if(XI64GR(&pMasterContext->cutPointPacketNum, &pIndexDesc->indexEntry.offset))
	{
		/* the use of & in the command below is legal */
		/*lint -save -e545 */
		memcpy(&descsBuffer, &pPlayContext->lastPlayDsc, sizeof(descsBuffer));
		/*lint +e545 */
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

#ifdef META_MFS_PLATFORM

	if ((status = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}
		/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if (masterConInfo.playConHandle != pPlayContext->playConHandle)
	{
		if ((status = MetaMfsGetPlaybackBoundaries (pPlayContext->playConHandle,
													XTRUE,
													NULL,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													NULL)) != META_SUCCESS)
		{
			return(status);
		}

		/*
		   If the given index descriptor is lower than the start offset of the playback,
		   set it to an entry after the start offset.
		*/
		if(XI64GR(&startPkt, &pIndexDesc->indexEntry.offset))
		{
			/* the use of & in the command below is legal */
			/*lint -save -e545 */
			memcpy(&descsBuffer, &pPlayContext->lastPlayDsc, sizeof(descsBuffer));
			/*lint +e545 */
			if ((status = getEntriesByOffset(pPlayContext->playConHandle,
											 pMasterContext,
											 startPkt,
											 descsBuffer,
											 &pLowPlayDsc,
											 &pHighPlayDsc)) != META_SUCCESS)
			{
				return(status);
			}
			/* Start searching from the entry after the start point */
			(*pIndexDesc) = (*pHighPlayDsc);
		}
	}

#endif

	if((pIndexDesc->entryNumber < pMasterContext->numEntries)
	&& (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type)))
	{
		continueLoop = XTRUE;
	}
	else
	{
		continueLoop = XFALSE;
	}

#ifdef META_MFS_PLATFORM

	if (masterConInfo.playConHandle != pPlayContext->playConHandle)
	{
		if(XI64GR(&pIndexDesc->indexEntry.offset, &endPkt))
		{
			continueLoop = XFALSE;
		}

	}

#endif

	/*
	  Move forward until an entry with the correct type is found
	  or until we reach the last entry.
	 */
	while (continueLoop == XTRUE)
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

		if((pIndexDesc->entryNumber < pMasterContext->numEntries)
		&& (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type)))
		{
			continueLoop = XTRUE;
		}
		else
		{
			continueLoop = XFALSE;
		}

#ifdef META_MFS_PLATFORM

		if (masterConInfo.playConHandle != pPlayContext->playConHandle)
		{
			if(XI64GR(&pIndexDesc->indexEntry.offset, &endPkt))
			{
				continueLoop = XFALSE;
			}
		}

#endif

	}

	/* if no entry of the required type was found return error */
	if(!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type))
	{
		return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
	}

#ifdef META_MFS_PLATFORM
	/* the variable endPkt was initialized */
	/*lint -save -e645 */
	if(XI64GR(&pIndexDesc->indexEntry.offset, &endPkt))
	/*lint +e645 */
	{
		return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
	}
#endif

	return(META_SUCCESS);

}
#endif

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * getPreviousEntryByType -- get the previous entry that corresponds to the
 *							 given type
 * The returned entry is after the cut point and the first available entry and
 * in case of MFS it's also after the start boundary of the playback.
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
static META_STATUS getPreviousEntryByType	(
			META_CONTEXT						playConHandle,
			const INDEX_MASTER_CONTEXT *const	pMasterContext,
			CONTENT_INDEX_DESC					*pIndexDesc,
			META_INDEX_TYPE						type)
{
	META_STATUS		status;
	XBOOL           continueLoop;

#ifdef META_MFS_PLATFORM
	MASTER_CONTEXT_INFO	   masterConInfo;
	PLAY_CONTEXT_INFO	   playConInfo;
	META_PACKET_NUM        startPkt;
#endif


#ifdef META_MFS_PLATFORM

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
													XTRUE,
													NULL,
													NULL,
													&startPkt,
													NULL,
													NULL,
													NULL)) != META_SUCCESS)
		{
			return(status);
		}
	}

#endif
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(   (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type))
	   && (pIndexDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber)
	   && (XI64GR(&pIndexDesc->indexEntry.offset, &pMasterContext->cutPointPacketNum))
	  )
	/*lint +esym(960, 12.4) */
	{
		continueLoop = XTRUE;
	}
	else
	{
		continueLoop = XFALSE;
	}


#ifdef META_MFS_PLATFORM

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		if(!(XI64GR(&pIndexDesc->indexEntry.offset, &startPkt)))
		{
			continueLoop = XFALSE;
		}


	}

#endif

	/*
	  Move backward until an entry with the correct type is found,
	  or until we reach the minimal entry.
	 */
	while (continueLoop == XTRUE)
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

		/* the below condition doesn't have side effect in the right hand */
		/*lint -save -esym(960, 12.4) */
		if(   (!isEntryTypeSuitable(pIndexDesc->indexEntry.type, type))
		   && (pIndexDesc->entryNumber > pMasterContext->firstAvailEnt.entryNumber)
		   && (XI64GR(&pIndexDesc->indexEntry.offset, &pMasterContext->cutPointPacketNum))
		  )
		/*lint +esym(960, 12.4) */
		{
			continueLoop = XTRUE;
		}
		else
		{
			continueLoop = XFALSE;
		}


#ifdef META_MFS_PLATFORM

		if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
		{
			if(!(XI64GR(&pIndexDesc->indexEntry.offset, &startPkt)))
			{
				continueLoop = XFALSE;
			}
		}

#endif

	}

	/* if no entry of the required type was found after the cut point, return error */
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(   !isEntryTypeSuitable(pIndexDesc->indexEntry.type, type)
	   || XI64GR(&pMasterContext->cutPointPacketNum, &(pIndexDesc->indexEntry.offset)))
	/*lint +esym(960, 12.4) */
	{
		return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
	}

#ifdef META_MFS_PLATFORM

	/* if this is a playback and no entry of the required type
	   was found after the start playback, return error. */
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		/* the variable msgHandle was initialized */
		/*lint -save -e645 */
		if(XI64GR(&startPkt, &pIndexDesc->indexEntry.offset))
		/*lint +e645 */
		{
			return(META_FAIL_INDEX_ENTRY_NOT_FOUND);
		}
	}
#endif

	return(META_SUCCESS);
}
#endif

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
static META_STATUS getIndexEntry	(
						META_CONTEXT						playConHandle,
						const INDEX_MASTER_CONTEXT *const	pMasterContext,
						CONTENT_INDEX_DESC					**ppOldPlayDsc,
						CONTENT_INDEX_DESC					**ppNewPlayDsc,
						META_INDEX_NUM						newPlayDscNum)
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
static META_STATUS readPlaybackEntry	(
				META_CONTEXT						playConHandle,
				const INDEX_MASTER_CONTEXT *const	pMasterContext,
				META_INDEX_NUM						indexNum,
				META_INDEX_TYPE						type,
				META_INDEX_ENTRY					*pIndexEntry)
{
	META_DEBUG_DEFINE_FUNC("readPlaybackEntry");

	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	META_FILE_OFF			indexOffset;
	XI64					temp64;
	XI64					entryMsbLen64;

	if (	(indexNum > pMasterContext->numEntries)
		||	(indexNum < pMasterContext->firstAvailEnt.entryNumber)
		||	(pMasterContext->firstAvailEnt.entryNumber == 0u)) /* no entry was saved */
	{
	     META_PRINT_ERROR_4( "playConHandle=%lx, indexNum=%lu! "
                   "pMasterContext->numEntries=%lu, firstAvailEnt.entryNumber=%lu",
                    playConHandle,
                    indexNum,
                    pMasterContext->numEntries,
                    pMasterContext->firstAvailEnt.entryNumber);

		 return(META_FAIL_INTERNAL);
	}
	/*
	  Compute the offset of the Entry within the file, and read it in.
	  indexOffset = pMasterContext->firstEntryOff +
	                ((indexNum - 1) * pMasterContext->entryMsbLen);
	*/
	XI64SetLong(&indexOffset, 0, indexNum-1U);
	XI64SetLong(&entryMsbLen64, 0, (XULONG)(pMasterContext->entryMsbLen));
	XI64Mul(&indexOffset, &indexOffset, &entryMsbLen64);
	/*
	  We always receive a global indexNum (starting from 0 of first mblock, even
	  if it is GCed) , thus don't add firstEntryOff
	*/
	/*XI64Add(&indexOffset, &pMasterContext->firstEntryOff, &indexOffset);*/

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
									 (META_BUFFER_OFF)(pMasterContext->entryMsbLen),
									 indexOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/* The new fields are initialized with default values for backward compatibility,
	   In case no value is stored in the files, the default values are assumed.
	   The assumption is that all previous recording were time based.
	*/
	pIndexEntry->type = META_INDEX_TYPE_DEFAULT;
	pIndexEntry->frameLength = 0U;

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
										 &EntryTypeMsbHead[1],
										 (unsigned int)EntryTypeMsbHead[0],
										 pIndexEntry,
										 entryTypeFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Entry Type MSB error!");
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
										 (unsigned int)(pMasterContext->entryMsbHead[0]),
										 pIndexEntry,
										 entryFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Entry MSB error!");
			return(status);
		}
		if (XI64GE(&pIndexEntry->time, &pMasterContext->indexTimeBase))
		{
			XI64Sub(&pIndexEntry->time, &pIndexEntry->time, &pMasterContext->indexTimeBase);
		}
		else
		{
			XI64SetLong(&pIndexEntry->time, 0, 0U);
		}
	}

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
static XBOOL isFar(const XI64 *const	pNum1,
				   const XI64 *const	pNum2,
				   const XI64 *const	pMinDist)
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

#ifdef META_PRINT_SEMAPHORE
static META_STATUS getMasterContextEx  (META_CONTEXT			masterConHandle,
										INDEX_MASTER_CONTEXT **ppMasterContext,
										char *file,
										int line)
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

	return(MetaUtlAcquireContextSemEx(masterConHandle, file, line));
}

static META_STATUS releaseContextEx	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar,
									 XBOOL					bToPrint,
									 char					*file,
									 int					line)
{
	META_DEBUG_DEFINE_FUNC("releaseContextEx");

	META_STATUS				status;

	status = MetaUtlReleaseContextSemEx(masterConHandle, file, line);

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
			if (bToPrint == XTRUE)
			{
				META_PRINT_WARN_3( "meta_ind releaseContext: con=0x%lx, statusSoFar %u!, called from line %d",
									masterConHandle,
									statusSoFar,
									line);
			}
		}
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
}
#else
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

#ifdef META_PRINT_RELEASE_CONTEXT_LINE
static META_STATUS releaseContextLine	(META_CONTEXT		masterConHandle,
										 META_STATUS		statusSoFar,
										 XBOOL				bToPrint,
										 int				line)
{
	META_DEBUG_DEFINE_FUNC("releaseContextLine");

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
			if (bToPrint == XTRUE)
			{
				META_PRINT_WARN_3( "con=0x%lx, statusSoFar %u!, called from line %d",
									masterConHandle,
									statusSoFar,
									line);
			}
		}
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
}

#else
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
									 META_STATUS			statusSoFar,
									 XBOOL					bToPrint)
{
	META_DEBUG_DEFINE_FUNC("releaseContext");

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
			if (bToPrint == XTRUE)
			{
				META_PRINT_WARN_2( "meta_ind releaseContext: con=0x%lx, statusSoFar %u!",
									masterConHandle,
									statusSoFar);
			}
		}
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
}
#endif
#endif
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
 * prepareRecordNotify -- notification function for prepare of Recording
 *
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/
static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("prepareRecordNotify");

    META_STATUS 			status;
	META_STATUS 			tempStatus;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	int						i;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	status = META_SUCCESS;
	tempStatus = META_SUCCESS;


	if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_INDEX_FILES)
	{
		/*
		Get the Context, returning failure on error.
		*/
		if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
		{
			META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
			return(status);
		}

		/* TBD - this is only done for darwin; think what to do for other projects */
#ifdef META_BUILD_FUSION
		/*
			It is possible that the call to SetNumberOfAddedPackets will be before this
			or after this or not at all...

			If the packets have not yet been added, so update recordInitial here (but
			if the packets have already been added, recordInitial has already been updated
			so don't do it here).
		*/
		if (pMasterContext->bPacketsAlreadyAdded == XFALSE)
		{
			pMasterContext->recordInitial.offset		= pMasterContext->lastRecordEnt.offset;
			pMasterContext->recordInitial.time			= pMasterContext->lastRecordEnt.time;
			pMasterContext->appendBeforePadding.offset	= pMasterContext->lastRecordEnt.offset;
			pMasterContext->appendBeforePadding.time	= pMasterContext->lastRecordEnt.time;

			META_PRINT_DEBUG_3(
						"Con 0x%lx updated recordInitial and appendBeforePadding to "
						"lastRecordEnt packet=%s time=%s",
						masterConHandle,
						MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer2));
		}
#endif
		pMasterContext->firstEntryToRecord = 0;
		pMasterContext->firstFreeEntryToRecord = 0;
		for (i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
		{
			MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].time);
			MetaUtlSetInvalidUI64(&pMasterContext->entryToRecord[i].offset);
		}

		pMasterContext->bFirstEntryWasRecorded = XFALSE;

		tempStatus = releaseContext(masterConHandle, status, XTRUE);
		if (	(META_SUCCESS != tempStatus)
			&&	(META_SUCCESS == status))
		{
			status = tempStatus;
		}
	}


	if(status != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
					   "failed status=%d",
					   status);
	}

	return(status);
}



/******************************************************************************
 *
 * setMblockPropertiesForAppend -- function for setting last mblock for append
 * NOTE : This function assums that context semaphore has been taken before.
 *
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/
static META_STATUS setMblockPropertiesForAppend	(INDEX_MASTER_CONTEXT   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("setMblockPropertiesForAppend");

    META_STATUS 			status;
	MASTER_CONTEXT_INFO	                masterConInfo;
	META_MIT_INDEX_MBLOCK               lastMblockProperties;


	status = META_SUCCESS;

	/* If the file format is multiple, need to update the current
	   Mblock's attribute for append  */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0(
			"MetaUtlGetMasterContextInfo failed.");
		return(status);
	}

	if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	{
	    /* Get the last Mblock number, in order to update its entry */
	    if ((status = MetaMitGetLastIndexMblockByMaster(
								pMasterContext->masterConHandle,
							    META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
							    META_MIT_ATTRIBUTE_WAS_GCED, /* negative */
							    &lastMblockProperties)) != META_SUCCESS)
	    {
			META_PRINT_ERROR_0(
				"Failed to get last mblock by master.");
			return(status);
	    }

	    /* Assume that it is illegal to append a GCED mblock, since truncate
	       should have happened before the append.
	       If the last mblock in the record was GCED, this record cannot be appended
               truncate should have happened before
			TBD Netanel: since we open append in order to do truncate we need to get the last not GCEd and update it*/
	    if ((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0U)
	    {
			META_PRINT_WARN_1(
				"Given mblock %u was GCED! Cannot update!",
				lastMblockProperties.mblockNum);

			return(status);
	    }

	    /*
		  Update the mblock props
	      Note: set the last entry values to be default-infinite, since in
		  the close record we have set these values to the last recorded entry.
		*/

	    /* Note: at append record, don't set the bIsFirstEntryInMblock flag, since the
	       append do not open a new mblock. */
	    lastMblockProperties.attributes &= (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_CONTAINS_APPEND;
	    MetaUtlSetInvalidUI64(&lastMblockProperties.lastIndexPacket);
	    MetaUtlSetInvalidUI64(&lastMblockProperties.lastIndexTime);
	    MetaUtlSetInvalidUI64(&lastMblockProperties.lastIndexFileOff);
	    /* infinite-default value from meta_mit */
	    lastMblockProperties.numIndexEntries      = (XUSHORT)0xFFFF;
	    lastMblockProperties.lastIndexPacketDelta = (XULONG)META_INVALID_DELTA_VAL;
	    lastMblockProperties.lastIndexTimeDelta   = (XULONG)META_INVALID_DELTA_VAL;

	    /* Set the last Mblock properties - entry details */
	    if ((status = MetaMitSetIndexMblockProperties(
							pMasterContext->masterConHandle,
							&lastMblockProperties)) != META_SUCCESS)
	    {
			META_PRINT_ERROR_0(
				"Failed to set last mblock properties.");
			return(status);
	    }

	} /* fileFormat == META_FILE_FORMAT_MULTIPLE */

	return(status);
}

/******************************************************************************
 *
 * metaIndexIsCacheEmpty -- returns XTRUE if the meta_ind cache is empty, XFALSE otherwise
 *
 * INPUTS
 *		pMasterContext		pointer to master context for the recording
 *
 * OUTPUTS
 *
 ******************************************************************************/
static XBOOL metaIndexIsCacheEmpty (INDEX_MASTER_CONTEXT	*pMasterContext)
{
	XBOOL bIsCacheEmpty;

	if	(	(pMasterContext->firstEntryToRecord == pMasterContext->firstFreeEntryToRecord)
		  && (MetaUtlTestInvalidUI64(&(pMasterContext->entryToRecord[pMasterContext->firstFreeEntryToRecord].offset)))
		)
	{
		bIsCacheEmpty = XTRUE;
	}
	else
	{
		bIsCacheEmpty = XFALSE;
	}

	return (bIsCacheEmpty);
}


/******************************************************************************
 *
 * metaIndexGetTimeFromCache -- search for a given time in cached index entries.
 * NOTE : In case the given time will be greather then all cached entries, AFTER_END status
 * 		will be returned
 *
 * INPUTS
 *		pMasterContext		pointer to master context for the recording
 *		offset				offset which we are looking for
 *
 * OUTPUTS
 *		pTime				time corresponding to the given offset
 *
 ******************************************************************************/
static META_STATUS metaIndexGetTimeFromCache (INDEX_MASTER_CONTEXT	*pMasterContext,
											  META_PACKET_NUM		 offset,
											  META_TIME				*pTime)
{
	META_DEBUG_DEFINE_FUNC("metaIndexGetTimeFromCache");

	int i;
	META_STATUS				status;
	META_STATUS				metaStatus;
	META_PACKET_NUM			lowOffset;
	META_PACKET_NUM			highOffset;
	META_TIME				lowTime;
	META_TIME				highTime;
	META_TIME				interpolatedTime;
	XBOOL					bExactMatchFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif

	status = META_WARN_AFTER_END;
	bExactMatchFound = XFALSE;

	META_PRINT_DEBUG_2(
				 "Mcon=0x%lx offset=%s",
				 pMasterContext->masterConHandle,
				 MetaUtlXi64ToHex(offset, hex64Buffer));

	if(metaIndexIsCacheEmpty(pMasterContext) == XFALSE)
	{
#ifndef META_NON_DEBUG
        metaIndexPrintCache(pMasterContext);
#endif
		META_PRINT_DEBUG_0("Cache is not empty");
		/*
			In case interpolation is needed:  lowOffset/Time will
			be the highest offset/time (lastRecorded or cache) that is lower
			than the requested offset/time;	highOffset/Time will be the lowest
			offset/time that is higher than the requested offset/time (if there
			is no higher one, it will be INVALID).
		*/
		lowOffset = pMasterContext->lastRecordEnt.offset;
		lowTime = pMasterContext->lastRecordEnt.time;
		MetaUtlSetInvalidUI64(&highOffset);
		MetaUtlSetInvalidUI64(&highTime);

		/*metaIndexPrintCache(pMasterContext);*/

		for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
		{
			/* Only relate to valid entries */
			if(!MetaUtlTestInvalidUI64(&pMasterContext->entryToRecord[i].time))
			{
				/* First check if the entry is an exact match */
				if (XI64Equal(&offset, &pMasterContext->entryToRecord[i].offset) == XTRUE)
				{
					bExactMatchFound = XTRUE;
					XI64Set(pTime, &(pMasterContext->entryToRecord[i].time));
					status = META_SUCCESS;
					META_PRINT_DEBUG_4(
						"mCon=0x%lx entryOffset=%s"
						" is greater than last recorded offset=%s,"
						" found entryTime in indexCache[%d],"
						" returning entry from cache and META_SUCCESS",
						pMasterContext->masterConHandle,
						MetaUtlXi64ToHex(offset, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer1),
						i);
					break;
				}
				else
				{
					/*
						if this entry is greater than lowOffset but still less than the requested
						offset, update lowOffset and lowTime
					*/
					META_PRINT_DEBUG_5(
						"pMasterContext->entryToRecord[%d].offset=%s, lowOffset=%s, offset=%s, highOffset=%s",
						i,
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[i].offset, hex64Buffer),
						MetaUtlXi64ToHex(lowOffset, hex64Buffer1),
						MetaUtlXi64ToHex(offset, hex64Buffer2),
						MetaUtlXi64ToHex(highOffset, hex64Buffer3));

					if (	(XI64GR(&pMasterContext->entryToRecord[i].offset, &lowOffset) == XTRUE)
						&&	(XI64GR(&offset, &pMasterContext->entryToRecord[i].offset) == XTRUE)
						)
					{
						/* updating low offset and time*/
						META_PRINT_DEBUG_0("updating low offset and time");
						XI64Set(&lowOffset, &(pMasterContext->entryToRecord[i].offset));
						XI64Set(&lowTime, &(pMasterContext->entryToRecord[i].time));
					}
					/*
						if this entry is less than highOffset but still greater than the requested
						offset, update highOffset and highTime
					*/
					if (	(XI64GR(&highOffset, &pMasterContext->entryToRecord[i].offset) == XTRUE)
						&&	(XI64GR(&pMasterContext->entryToRecord[i].offset, &offset) == XTRUE)
						)
					{
						/* updating high offset and time*/
						META_PRINT_DEBUG_0("updating high offset and time");
						XI64Set(&highOffset, &(pMasterContext->entryToRecord[i].offset));
						XI64Set(&highTime, &(pMasterContext->entryToRecord[i].time));
					}
				}
			}
		}

		/* If no match was found, check if interpolation is needed */
		if (bExactMatchFound == XFALSE)
		{
			META_PRINT_DEBUG_0("bExactMatchFound == XFALSE");
			/*
				If highOffset is INVALID, it means that there is
				no cache entry >= the requested offset, so just return
				AFTER_END and highest cache time [we must do that because maybe
                we already took it into account in a previous interpolation
                from cache].
				Otherwise, lowOffset and highOffset contain the two
				"surrounding" values for the requested offset, so perform
				interpolation between them.
			*/
			if (MetaUtlTestInvalidUI64(&highOffset))
			{
				status = META_WARN_AFTER_END;

                XI64Set(pTime, &lowTime);
				META_PRINT_DEBUG_1("highOffset is INVALID, returning highest cached "
                                   "entry time=%s, and META_WARN_AFTER_END",
                                   MetaUtlXi64ToHex(lowTime, hex64Buffer));

			}
			else
			{
				if((metaStatus = MetaIndexGetInterpolation(lowOffset,
												  highOffset,
												  offset,
												  lowTime,
												  highTime,
												  &interpolatedTime)) != META_SUCCESS)
				{
					/* Interpolation error - just ignore cache and return AFTER_END */
					META_PRINT_ERROR_2(
						"MetaIndexGetInterpolation failed!! mCon=0x%lx status = %s",
						pMasterContext->masterConHandle,
						MetaUtlStatusToString(metaStatus));
					META_PRINT_ERROR_5(
						"lowOffset=%s, highOffset=%s, offset=%s, lowTime=%s, highTime=%s",
						MetaUtlXi64ToHex(lowOffset, hex64Buffer),
						MetaUtlXi64ToHex(highOffset, hex64Buffer1),
						MetaUtlXi64ToHex(offset, hex64Buffer2),
						MetaUtlXi64ToHex(lowTime, hex64Buffer3),
						MetaUtlXi64ToHex(highTime, hex64Buffer4));
					status = META_WARN_AFTER_END;
				}
				else
				{
					/* interpolation was successful - return the interpolated value */
					status = META_SUCCESS;
					XI64Set(pTime, &interpolatedTime);

                    META_PRINT_WARN_7(" Milestone : mCon=0x%lx got result from interpolation "
                        "lowOffset=%s, highOffset=%s, offset=%s, lowTime=%s, highTime=%s, pTime=%s",
						pMasterContext->masterConHandle,
						MetaUtlXi64ToHex(lowOffset, hex64Buffer),
						MetaUtlXi64ToHex(highOffset, hex64Buffer1),
						MetaUtlXi64ToHex(offset, hex64Buffer2),
						MetaUtlXi64ToHex(lowTime, hex64Buffer3),
						MetaUtlXi64ToHex(highTime, hex64Buffer4),
						MetaUtlXi64ToHex(*pTime, hex64Buffer5));
				}
			}
		}
	}
	else
	{
		META_PRINT_DEBUG_0("Cache is empty");
	}

	return status;
}


/******************************************************************************
 *
 * metaIndexGetHighestTime -- returns the highest time that is less than or equal to
 *							vfileEndTime.  If vfileEndTime is greater than lastRecordEnt.time
 *							then it will search in cache for higher entries that are within
 *							the vfile boundaries, and if none exist then it will return
 * 							lastRecordEnt.time
 *
 * INPUTS
 *		pMasterContext		pointer to master context for the recording
 *		vfileEndTime			the end time of the vfile for which we are getting the highest
 *							time    NOTE: IT IS  ASSUMED THAT vfileEndTime IS GREATER
 *							THAN OR EQUAL TO  lastRecordEnt.time
 *
 * OUTPUTS
 *		pTime				highest time in cache
 *
 ******************************************************************************/
static void metaIndexGetHighestTime (INDEX_MASTER_CONTEXT	*pMasterContext,
											META_TIME			vfileEndTime,
											META_TIME				*pTime)
{
	META_DEBUG_DEFINE_FUNC("metaIndexGetHighestTime");

	int 					i;
	META_TIME				timeToReturn;
	int 					thisEntry;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	/*
		If vfileEndTime is less than lastRecordEnt.time, return vfileEndTime
	*/
	if (XI64GE(&(pMasterContext->lastRecordEnt.time), &vfileEndTime))
	{

        META_PRINT_WARN_3(
					"Milestome : mCon=0x%lx "
					" lastRecordEnt.time=%s is greater than vfileEndTime=%s"
					" returning vfileEndTime ",
					pMasterContext->masterConHandle,
					MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
					MetaUtlXi64ToHex(vfileEndTime, hex64Buffer2));

		XI64Set(&timeToReturn, &(vfileEndTime));
	}
	else
	{
		XI64Set(&timeToReturn, &(pMasterContext->lastRecordEnt.time));

		if(metaIndexIsCacheEmpty(pMasterContext) == XFALSE)
		{
			for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
			{
				thisEntry = (pMasterContext->firstEntryToRecord + i)%MAX_NUM_ENTRIES_TO_CACHE;

				if	(!MetaUtlTestInvalidUI64(&pMasterContext->entryToRecord[thisEntry].time))
				{
					if (XI64GE(&vfileEndTime, &pMasterContext->entryToRecord[thisEntry].time))
					{
						XI64Set(&timeToReturn, &(pMasterContext->entryToRecord[thisEntry].time));
					}
					else
					{
						/*
							We got to a cache entry that is bigger than vfileEnd, so break out
							of the loop and return what we have so far
						*/
						META_PRINT_DEBUG_4(
									"This is the case of MSCQ216666!!!"
									" mCon=0x%lx "
									" entry %d of cache = %s is greater than vfileEndTime = %s,"
									" breaking out of loop",
									pMasterContext->masterConHandle,
									thisEntry,
									MetaUtlXi64ToHex(pMasterContext->entryToRecord[thisEntry].time, hex64Buffer),
									MetaUtlXi64ToHex(vfileEndTime, hex64Buffer2));
						break;
					}
				}
				else
				{
					/*
						We got to an invalid cache entry.  Since we assume that all the used cache
						entries are consecutive and at the beginning of the cache, if we got here then
						there are no more entries to check, so break out of loop
					*/
					META_PRINT_TRACE_2(
								"mCon=0x%lx "
								" entry %d of cache is invalid,"
								" breaking out of loop",
								pMasterContext->masterConHandle,
								thisEntry);
					break;
				}
			}
			/*
				timeToReturn has been set with the proper time to return
				NOTE: this time is the greatest time (lastRecordEnt or from cache)
				that is <= vfileEndTime
			*/
		}
		else
		{
			/* There are no entries in cache */
			META_PRINT_TRACE_1(
						"mCon=0x%lx "
						" there are no entries in cache  ",
						pMasterContext->masterConHandle);
		}
	}

	XI64Set(pTime, &timeToReturn);

	META_PRINT_WARN_4(
				"Milestone : mCon=0x%lx "
				" vfileEndTime = %s, lastRecordEnt.time = %s, returning *pTime = %s",
				pMasterContext->masterConHandle,
				MetaUtlXi64ToHex(vfileEndTime, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer2),
				MetaUtlXi64ToHex(*pTime, hex64Buffer3));

}

/******************************************************************************
 *
 * metaIndexGetOffsetFromCache -- search for a given offset in cached index entries.
 * NOTE : In case the given offset will be greather then all cached entries, AFTER_END status
 * 		will be returned
 *
 * INPUTS
 *		pMasterContext		pointer to master context for the recording
 *		entryTime			time entry which we are looking for
 *
 * OUTPUTS
 *		pOffset				offset corresponding to the given time
 *
 ******************************************************************************/
static META_STATUS metaIndexGetOffsetFromCache (INDEX_MASTER_CONTEXT  *pMasterContext,
												META_TIME			   entryTime,
												META_PACKET_NUM	      *pOffset)
{
	META_DEBUG_DEFINE_FUNC("metaIndexGetOffsetFromCache");


	int i;
	META_STATUS 			status;
	META_STATUS 			metaStatus;
	META_PACKET_NUM 		lowOffset;
	META_PACKET_NUM 		highOffset;
	META_TIME				lowTime;
	META_TIME				highTime;
	META_TIME				interpolatedOffset;
	XBOOL					bExactMatchFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
#endif
	status = META_WARN_AFTER_END;
	bExactMatchFound = XFALSE;

	META_PRINT_DEBUG_2(
				 "Mcon=0x%lx entryTime=%s",
				 pMasterContext->masterConHandle,
				 MetaUtlXi64ToHex(entryTime, hex64Buffer));


	if(metaIndexIsCacheEmpty(pMasterContext) == XFALSE)
	{
		META_PRINT_DEBUG_0("Cache is not empty");
		/*
			In case interpolation is needed:  lowOffset/Time will
			be the highest offset/time (lastRecorded or cache) that is lower
			than the requested offset/time;	highOffset/Time will be the lowest
			offset/time that is higher than the requested offset/time (if there
			is no higher one, it will be INVALID).
		*/
		lowOffset = pMasterContext->lastRecordEnt.offset;
		lowTime = pMasterContext->lastRecordEnt.time;
		MetaUtlSetInvalidUI64(&highOffset);
		MetaUtlSetInvalidUI64(&highTime);

		/*metaIndexPrintCache(pMasterContext);*/

		for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
		{
			/* Only relate to valid entries */
			if(!MetaUtlTestInvalidUI64(&pMasterContext->entryToRecord[i].time))
			{
				/* First check if the entry is an exact match */
				if (XI64Equal(&entryTime, &pMasterContext->entryToRecord[i].time) == XTRUE)
				{
					bExactMatchFound = XTRUE;
					XI64Set(pOffset, &(pMasterContext->entryToRecord[i].offset));
					status = META_SUCCESS;
					META_PRINT_DEBUG_4(
						"mCon=0x%lx entryTime=%s"
						" is greater than last recorded time=%s,"
						" found entryTime in indexCache[%d],"
						" returning entry from cache and META_SUCCESS",
						pMasterContext->masterConHandle,
						MetaUtlXi64ToHex(entryTime, hex64Buffer),
						MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer1),
						i);
					break;
				}
				else
				{
					/*
						if this entry is greater than lowTime but still less than the requested
						time, update lowOffset and lowTime
					*/
					META_PRINT_DEBUG_5(
						"pMasterContext->entryToRecord[%d].time=%s, lowTime=%s, entryTime=%s, highTime=%s",
						i,
						MetaUtlXi64ToHex(pMasterContext->entryToRecord[i].time, hex64Buffer),
						MetaUtlXi64ToHex(lowTime, hex64Buffer1),
						MetaUtlXi64ToHex(entryTime, hex64Buffer2),
						MetaUtlXi64ToHex(highTime, hex64Buffer3));

					if (	(XI64GR(&pMasterContext->entryToRecord[i].time, &lowTime) == XTRUE)
						&&	(XI64GR(&entryTime, &pMasterContext->entryToRecord[i].time) == XTRUE)
						)
					{
						/* updating low offset and time*/
						META_PRINT_DEBUG_0("updating low offset and time");
						XI64Set(&lowOffset, &(pMasterContext->entryToRecord[i].offset));
						XI64Set(&lowTime, &(pMasterContext->entryToRecord[i].time));
					}
					/*
						if this entry is less than highTime but still greater than the requested
						time, update highOffset and highTime
					*/
					if (	(XI64GR(&highTime, &pMasterContext->entryToRecord[i].time) == XTRUE)
						&&	(XI64GR(&pMasterContext->entryToRecord[i].time, &entryTime) == XTRUE)
						)
					{
						/* updating high offset and time*/
						META_PRINT_DEBUG_0("updating high offset and time");
						XI64Set(&highOffset, &(pMasterContext->entryToRecord[i].offset));
						XI64Set(&highTime, &(pMasterContext->entryToRecord[i].time));
					}
				}
			}
		}

		/* If no match was found, check if interpolation is needed */
		if (bExactMatchFound == XFALSE)
		{
			META_PRINT_DEBUG_0("bExactMatchFound == XFALSE");
			/*
				If highTime is INVALID, it means that there is
				no cache entry >= the requested time, so just return
				AFTER_END and highest cache time [we must do that because maybe
                we already took it into account in a previous interpolation
                from cache].
				Otherwise, lowTime and highTime contain the two
				"surrounding" values for the requested time, so perform
				interpolation between them.
			*/
			if (MetaUtlTestInvalidUI64(&highTime))
			{
				status = META_WARN_AFTER_END;
                XI64Set(pOffset, &lowOffset);
				META_PRINT_DEBUG_1("highTime is INVALID, returning highest cached "
                                   "entry offset=%s, and META_WARN_AFTER_END",
                                   MetaUtlXi64ToHex(lowOffset, hex64Buffer));
			}
			else
			{
				if((metaStatus = MetaIndexGetInterpolation(lowTime,
												  highTime,
												  entryTime,
												  lowOffset,
												  highOffset,
												  &interpolatedOffset)) != META_SUCCESS)
				{
					/* Interpolation error - just ignore cache and return AFTER_END */
					META_PRINT_ERROR_2(
						"MetaIndexGetInterpolation failed!! mCon=0x%lx status = %s",
						pMasterContext->masterConHandle,
						MetaUtlStatusToString(metaStatus));
					META_PRINT_ERROR_5(
						"lowTime=%s, highTime=%s entryTime=%s lowOffset=%s, highOffset=%s",
						MetaUtlXi64ToHex(lowTime, hex64Buffer),
						MetaUtlXi64ToHex(highTime, hex64Buffer1),
						MetaUtlXi64ToHex(entryTime, hex64Buffer2),
						MetaUtlXi64ToHex(lowOffset, hex64Buffer3),
						MetaUtlXi64ToHex(highOffset, hex64Buffer4));
					status = META_WARN_AFTER_END;
				}
				else
				{
					/* interpolation was successful - return the interpolated value */
					status = META_SUCCESS;
					XI64Set(pOffset, &interpolatedOffset);
					META_PRINT_DEBUG_1(
						"mCon=0x%lx got result from interpolation",
						pMasterContext->masterConHandle);
					META_PRINT_DEBUG_6(
						"lowTime=%s, highTime=%s entryTime=%s lowOffset=%s, highOffset=%s, pOffset=%s",
						MetaUtlXi64ToHex(lowTime, hex64Buffer),
						MetaUtlXi64ToHex(highTime, hex64Buffer1),
						MetaUtlXi64ToHex(entryTime, hex64Buffer2),
						MetaUtlXi64ToHex(lowOffset, hex64Buffer3),
						MetaUtlXi64ToHex(highOffset, hex64Buffer4),
						MetaUtlXi64ToHex(*pOffset, hex64Buffer5));
				}
			}
		}
	}
	else
	{
		META_PRINT_DEBUG_0("Cache is empty");
	}

	return status;
}


/******************************************************************************
 *
 * metaIndexGetHighestOffset -- returns the highest offset that is less than or equal to
 *							vfileEndOffset.  If vfileEndOffset is greater than lastRecordEnt.offset
 *							then it will search in cache for higher entries that are within
 *							the vfile boundaries, and if none exist then it will return
 * 							lastRecordEnt.offset
 *
 * INPUTS
 *		pMasterContext		pointer to master context for the recording
 *		vfileEndOffset			the end offset of the vfile for which we are getting the highest
 *							offset
 * OUTPUTS
 *		pOffset				time corresponding to the given offset
 *
 ******************************************************************************/
static void metaIndexGetHighestOffset (INDEX_MASTER_CONTEXT	*pMasterContext,
											 META_PACKET_NUM				vfileEndOffset,
											  META_PACKET_NUM				*pOffset)
{
	META_DEBUG_DEFINE_FUNC("metaIndexGetHighestOffset");

	int 					i;
	META_TIME				offsetToReturn;
	int 					thisEntry;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	/*
		If vfileEndTime is less than lastRecordEnt.time, return vfileEndTime
	*/
	if (XI64GE(&(pMasterContext->lastRecordEnt.offset), &vfileEndOffset))
	{
		META_PRINT_TRACE_3(
					"mCon=0x%lx "
					" lastRecordEnt.offset=%s is greater than vfileEndOffset=%s"
					" returning vfileEndOffset ",
					pMasterContext->masterConHandle,
					MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer),
					MetaUtlXi64ToHex(vfileEndOffset, hex64Buffer2));

		XI64Set(&offsetToReturn, &(vfileEndOffset));
	}
	else
	{
		XI64Set(&offsetToReturn, &(pMasterContext->lastRecordEnt.offset));

		if(metaIndexIsCacheEmpty(pMasterContext) == XFALSE)
		{
			for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
			{
				thisEntry = (pMasterContext->firstEntryToRecord + i)%MAX_NUM_ENTRIES_TO_CACHE;

				if	(!MetaUtlTestInvalidUI64(&pMasterContext->entryToRecord[thisEntry].offset))
				{
					if (XI64GE(&vfileEndOffset, &pMasterContext->entryToRecord[thisEntry].offset))
					{
						XI64Set(&offsetToReturn, &(pMasterContext->entryToRecord[thisEntry].offset));
					}
					else
					{
						/*
							We got to a cache entry that is bigger than vfileEnd, so break out
							of the loop and return what we have so far
						*/
						META_PRINT_DEBUG_4(
									"This is the case of MSCQ216666!!!"
									" mCon=0x%lx "
									" entry %d of cache = %s is greater than vfileEndOffset = %s,"
									" breaking out of loop",
									pMasterContext->masterConHandle,
									thisEntry,
									MetaUtlXi64ToHex(pMasterContext->entryToRecord[thisEntry].offset, hex64Buffer),
									MetaUtlXi64ToHex(vfileEndOffset, hex64Buffer2));
						break;
					}
				}
				else
				{
					/*
						We got to an invalid cache entry.  Since we assume that all the used cache
						entries are consecutive and at the beginning of the cache, if we got here then
						there are no more entries to check, so break out of loop
					*/
					META_PRINT_TRACE_2(
								"mCon=0x%lx "
								" entry %d of cache is invalid,"
								" breaking out of loop",
								pMasterContext->masterConHandle,
								thisEntry);
					break;
				}
			}
			/*
				offsetToReturn has been set with the proper time to return
				NOTE: this time is the greatest time (lastRecordEnt or from cache)
				that is <= vfileEndOffset
			*/
		}
		else
		{
			/* There are no entries in cache */
			META_PRINT_TRACE_1(
						"mCon=0x%lx "
						" there are no entries in cache  ",
						pMasterContext->masterConHandle);
		}
	}

	XI64Set(pOffset, &offsetToReturn);

	META_PRINT_DEBUG_4(
				"mCon=0x%lx "
				" vfileEndOffset = %s, lastRecordEnt.offset = %s, returning *pOffset = %s",
				pMasterContext->masterConHandle,
				MetaUtlXi64ToHex(vfileEndOffset, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2),
				MetaUtlXi64ToHex(*pOffset, hex64Buffer3));
}

#ifndef META_NON_DEBUG
static void metaIndexPrintCache(INDEX_MASTER_CONTEXT	*pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaIndexPrintCache");

	int i;

	META_PRINT_WARN_7(
					"Milestone : Printing cache of con=0x%lx firstEntryToRecord=%d firstFreeEntryToRecord = %d. last recorded entry packet=%lx_%08lx time=%lx_%08lx",
					pMasterContext->masterConHandle,
					pMasterContext->firstEntryToRecord,
					pMasterContext->firstFreeEntryToRecord,
                    MetaUtlGetHighFromXi64(&(pMasterContext->lastRecordEnt.offset)),
                    MetaUtlGetLowFromXi64(&(pMasterContext->lastRecordEnt.offset)),
                    MetaUtlGetHighFromXi64(&(pMasterContext->lastRecordEnt.time)),
                    MetaUtlGetLowFromXi64(&(pMasterContext->lastRecordEnt.time)));

	for(i=0; i<MAX_NUM_ENTRIES_TO_CACHE; i++)
	{
		META_PRINT_WARN_5("Milestone : Cache: index %d: packet=%lx_%08lx time=%lx_%08lx",
				i,
				MetaUtlGetHighFromXi64(&(pMasterContext->entryToRecord[i].offset)),
				MetaUtlGetLowFromXi64(&(pMasterContext->entryToRecord[i].offset)),
				MetaUtlGetHighFromXi64(&(pMasterContext->entryToRecord[i].time)),
				MetaUtlGetLowFromXi64(&(pMasterContext->entryToRecord[i].time)));
	}
}
#endif
/******************************************************************************
 *
 * freeRecordNotify -- notification function for free of Recording
 *
 *
 * INPUTS
 *		masterConHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/
static META_STATUS freeRecordNotify	(META_CONTEXT			masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("freeRecordNotify");

	META_STATUS 			status;
	INDEX_MASTER_CONTEXT   *pMasterContext;

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1("getMasterContext failed on con=0x%lx", masterConHandle);
		return(status);
	}

	META_PRINT_WARN_6("Milestone : [con=0x%lx] %d entries were recorded. types: time=%d, time&PTS=%d, Iframe=%d, Iframe&PTS=%d",
		masterConHandle,
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_ALL],
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_TIME],
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_TIME_PTS],
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_IFRAME_APOINT],
		pMasterContext->aEntryCounter[META_INDEX_ENTRY_TYPE_PTS_IFRAME_APOINT]);

	memset(&(pMasterContext->lastRaspEvent),
			0,
			sizeof(pMasterContext->lastRaspEvent));
	MetaUtlSetInvalidUI64(&(pMasterContext->lastRaspEvent.time));

	memset(&(pMasterContext->targetAccessPoint),
		   0,
		   sizeof(pMasterContext->targetAccessPoint));

	pMasterContext->bPacketsAlreadyAdded = XFALSE;

	return(releaseContext(masterConHandle, status, XTRUE));
}


#ifdef META_MFS_PLATFORM
/******************************************************************************
 *
 * preparePlayNotify -- notification function for prepare of Playback
 *
 *
 * INPUTS
 *		playConHandle		Metadata Context for the playback
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/

static META_STATUS preparePlayNotify	(META_CONTEXT			playConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity)
{
	META_DEBUG_DEFINE_FUNC("preparePlayNotify");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	INDEX_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	CONTENT_INDEX_DESC	  *pLowPlayDsc;
	CONTENT_INDEX_DESC	  *pHighPlayDsc;
	META_PACKET_NUM        startPkt;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaUtlGetPlayContextInfo failed for p.con 0x%lx!", playConHandle);
		return(status);
	}

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_2( "getMasterContext failed for p.con 0x%lx m.con 0x%lx!",
		                    playConHandle,
		                    playConInfo.masterConHandle);
		return(status);
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "getPlayContext failed for p.con 0x%lx!", playConHandle);
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
												XTRUE,
												NULL,
												NULL,
												&startPkt,
												NULL,
												NULL,
												NULL)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "MetaMfsGetPlaybackBoundaries failed for p.con 0x%lx!", playConHandle);
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if ((status = getEntriesByOffset(
							 playConHandle,
							 pMasterContext,
							 startPkt,
							 pPlayContext->lastPlayDsc,
							 &pLowPlayDsc,
							 &pHighPlayDsc)) != META_SUCCESS)
	{
		META_PRINT_ERROR_1( "getEntriesByOffset failed for p.con 0x%lx!", playConHandle);
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/* Updating the lastPlayDsc to be the entries bracketing the vfile start */
	pPlayContext->lastPlayDsc[0] = *pLowPlayDsc;
	pPlayContext->lastPlayDsc[1] = *pHighPlayDsc;

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}
#endif


/******************************************************************************
 *
 * truncateByPacket -- truncate files based on packet number
 *
 *
 * INPUTS
 *		pMasterContext		Metadata Context for the recording
 *		lastPacketNum		Packet number after which to truncate
 *		lastTime			Time after which to truncate
 *
 * OUTPUTS
 *		pPtsAfterTruncatePkt	A pointer to PTS value of the next PTS index
 *								entry that is after the truncate point, if exist.
 *		returns					void
 *
 *
 ******************************************************************************/
static META_STATUS truncateByPacket	(INDEX_MASTER_CONTEXT   *pMasterContext,
									 META_PACKET_NUM		lastPacketNum,
									 META_TIME				lastTime,
									 META_PTS				*pPtsAfterTruncatePkt)
{
	META_DEBUG_DEFINE_FUNC("truncateByPacket");

	unsigned int			i;
	XI64					numEntries64;
	XI64					entryMsbLen64;
	META_STATUS				status;
	META_FILE_OFF			appendOffset;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	INDEX_PLAY_CONTEXT		*pPlayContext;
	CONTENT_INDEX_DESC		*pPlayDsc;
	XBOOL					bGreaterThanTrunPt;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo);

	/*
	  Now find the last Entry before the truncate point, and compute the Index
	  File length accordingly.
	 */
	/*lint -save -esym(960, 12.4) the below condition doesn't have side effect in the right hand*/
	while (		(pMasterContext->numEntries > 0U)
		    &&	(XI64GE(&pMasterContext->lastRecordEnt.offset, &lastPacketNum))
			&&	(status == META_SUCCESS)
		  )
	/*lint +esym(960, 12.4) */
	{
		if (	(pMasterContext->lastRecordEnt.type & META_INDEX_TYPE_PTS)
			&&	(!MetaUtlTestInvalidUI64(&pMasterContext->lastRecordEnt.pts))
			)
		{
			*pPtsAfterTruncatePkt = pMasterContext->lastRecordEnt.pts;
		}
		if (--pMasterContext->numEntries > 0U)
		{
			status = readPlaybackEntry(masterConInfo.playConHandle,
											pMasterContext,
											pMasterContext->numEntries,
											META_INDEX_TYPE_ANY,
											&pMasterContext->lastRecordEnt);
		}
	}

	/*
	  Truncate the Index File at the correct point.
	 */
	if (status == META_SUCCESS)
	{
		if (pMasterContext->numEntries == 0U)
		{
			pMasterContext->bExpectRecordFirstEntry = XTRUE;
		}

		XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
		XI64SetLong(&entryMsbLen64, 0, (XULONG)(pMasterContext->entryMsbLen));
		XI64Mul(&appendOffset, &numEntries64, &entryMsbLen64);
		XI64Add(&appendOffset, &pMasterContext->firstEntryOff, &appendOffset);
		META_PRINT_DEBUG_1(
						"calling MetaTruncateRecordBuffer "
						" with appendOffset =%s.",
						MetaUtlXi64ToHex(appendOffset, hex64Buffer));
		status = MetaTruncateRecordBuffer(pMasterContext->masterConHandle, META_INDEX_FILE, appendOffset);
	}

	if (status == META_SUCCESS)
	{
		/*
			updating the record initial if needed -
			e.g. the truncate is happened between open and prepare
		*/
		if	(	(XI64GR(&pMasterContext->recordInitial.offset, &lastPacketNum))
			&&	(!MetaUtlTestInvalidUI64(&lastTime))
			&&	(!MetaUtlTestInvalidUI64(&lastPacketNum)))
		{
			XI64Set(&pMasterContext->recordInitial.time, &lastTime);
			XI64Set(&pMasterContext->recordInitial.offset, &lastPacketNum);
#ifdef META_BUILD_MHA
			/*	The append should start from one packet after the end of what was ALREADY
				recorded on disk - thus need to add one to packet and time */
			XI64Add(&pMasterContext->recordInitial.offset, &pMasterContext->recordInitial.offset, &One64);
			XI64Add(&pMasterContext->recordInitial.time, &pMasterContext->recordInitial.time, &One64);

			META_PRINT_DEBUG_2(
				"Adding one to recordInitial packet and time, so start of append"
				"will be after what was alreay recorded on disk: recordInitial.offset=%s, "
				"recordInitial.time=%s",
				MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer2));
#endif
			XI64Set(&pMasterContext->appendBeforePadding.time, &lastTime);
			XI64Set(&pMasterContext->appendBeforePadding.offset, &lastPacketNum);

		    META_PRINT_DEBUG_2(
			    "updated recordInitial and the appendBeforePadding to truncate "
			    "point: recordInitial.offset=%s, recordInitial.time=%s",
			    MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer),
			    MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer2));
		}

		/*
			Go thru all play contexts and initialize the lastPlayDsc if it
			has values after the truncate point
		*/
		contextOff = 0U;
		status = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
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

					for (i = 0U; (i < NUM_DESC_PLAYBACK_ENTRIES) && (bGreaterThanTrunPt == XFALSE); i++)
					{
						pPlayDsc = &pPlayContext->lastPlayDsc[i];
						if (XI64GR(&(pPlayDsc->indexEntry.offset), &lastPacketNum))
						{
							META_PRINT_DEBUG_1(
										   "(con=0x%lx) updating playContext->lastPlayDsc",
										   pPlayContext->playConHandle);
							bGreaterThanTrunPt = XTRUE;
						}
					}

					if (bGreaterThanTrunPt == XTRUE)
					{
						if (pMasterContext->numEntries >= NUM_DESC_PLAYBACK_ENTRIES)
						{
							for (i = 0U; (i < NUM_DESC_PLAYBACK_ENTRIES)  && (status == META_SUCCESS); i++)
							{
								pPlayDsc = &pPlayContext->lastPlayDsc[i];
								pPlayDsc->entryNumber =
									(pMasterContext->numEntries -
									(META_INDEX_NUM)NUM_DESC_PLAYBACK_ENTRIES) +
									((META_INDEX_NUM)1 + (META_INDEX_NUM)i);
								status = readPlaybackEntry(playConHandle,
																pMasterContext,
																pPlayDsc->entryNumber,
																META_INDEX_TYPE_ANY,
																&pPlayDsc->indexEntry);
							}
						}
						else
						{
							META_PRINT_WARN_3(
								"m.con=0x%lx, p.con=0x%lx"
								" pMasterContext->numEntries=%lu is"
								" less than NUM_DESC_PLAYBACK_ENTRIES resetting"
								" pPlayContext->lastPlayDsc",
								pMasterContext->masterConHandle,
								playConHandle,
    							pMasterContext->numEntries);
							for (i = 0U; i < NUM_DESC_PLAYBACK_ENTRIES; ++i)
							{
								memset(&(pPlayContext->lastPlayDsc[i]),
									   0,
									   sizeof(pPlayContext->lastPlayDsc[i]));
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
			}
		} /* while */
		if (status == META_FAIL_NO_AVAIL_CONTEXT)
		{
			status = META_SUCCESS;
		}
	}
	if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE) /* New file format */
	{
		if ((META_SUCCESS == status) && (!XI64Equal0(&lastPacketNum)) )
		{
			status = truncateIndMitMblockByPacket(
										pMasterContext->masterConHandle,
										masterConInfo.playConHandle,
										   lastPacketNum);
		}
	}

	return(status);
}

/******************************************************************************
 *
 * updateNumEntriesInContext -- notification function for start of Playback
 *
 *
 * INPUTS
 *		pMasterContext		Metadata Context for the recording
 *		pPlayContext		Metadata Context for the minimal playback
 *
 * OUTPUTS
 *		returns			void
 *
 ******************************************************************************/
static META_STATUS updateNumEntriesInContext(INDEX_MASTER_CONTEXT	   *pMasterContext,
										     INDEX_PLAY_CONTEXT	   *pPlayContext)
{
	META_DEBUG_DEFINE_FUNC("updateNumEntriesInContext");

	CONTENT_INDEX_DESC	   *pPlayDsc;
	META_STATUS             metaStatus;
	META_MIT_INDEX_MBLOCK   lastMblockProperties;
	MASTER_CONTEXT_INFO	    masterConInfo; /* for file format */
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif /* META_NON_DEBUG */

	metaStatus = META_SUCCESS;

	/*
	  Updating the number of entries in the Context.  If this is one of the
	  first, use it to initialize a recent Playback Descriptor.
	*/
	pMasterContext->numEntries++;
	if (pMasterContext->numEntries <= NUM_DESC_PLAYBACK_ENTRIES)
	{
		pPlayDsc				= &pPlayContext->lastPlayDsc[pMasterContext->numEntries-1U];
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
	    META_PRINT_DEBUG_3(
			"First Post ent %lu: time=%s, pkt=%s.",
			pMasterContext->firstPostCutEnt.entryNumber,
			MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
			MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	}

	/* If this is the first entry in the MBlock, update the entry's properties */
	if (pMasterContext->bIsFirstEntryInMblock == XTRUE)
	{
	    if ((metaStatus = MetaUtlGetMasterContextInfo(
										pMasterContext->masterConHandle,
										XFALSE,
										&masterConInfo)) != META_SUCCESS)
	    {
			META_PRINT_FATAL_0(
				"Failed to get master context.");
			return(metaStatus);
	    }

	    if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	    {
			/* Get the last Mblock number, in order to update its entry */
			if ((metaStatus = MetaMitGetLastIndexMblockByMaster(
									pMasterContext->masterConHandle,
									META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
									META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
									&lastMblockProperties)) != META_SUCCESS)
			{
				META_PRINT_FATAL_0(
					"Failed to get last mblock by master.");
				return(metaStatus);
			}

			if ((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0U)
			{
				META_PRINT_FATAL_1(
					 "Given mblock %u was GCED! Cannot update!",
					 lastMblockProperties.mblockNum);
				return(metaStatus);
			}

			/* Update the last Mblock properties - first entry details */
			lastMblockProperties.firstIndexPacket     = pMasterContext->lastRecordEnt.offset;
			lastMblockProperties.firstIndexTime       = pMasterContext->lastRecordEnt.time;

			/* Set the last Mblock properties - entry details */
			if ((metaStatus = MetaMitSetIndexMblockProperties(
									pMasterContext->masterConHandle,
									&lastMblockProperties)) != META_SUCCESS)
			{
				META_PRINT_FATAL_0(
					"Failed to set last mblock properties.");
				return(metaStatus);
			}

			if (metaStatus == META_SUCCESS)
			{
				/* update the context flag - not first entry anymore */
				pMasterContext->bIsFirstEntryInMblock = XFALSE;
			}
	    } /* fileFormat == META_FILE_FORMAT_MULTIPLE */

	} /* bIsFirstEntryInMblock == XTRUE */

	return(metaStatus);
}


/******************************************************************************
 *
 * setEntryByInfo -- set the entry by info given
 *
 * This function sets given entry by given info
 *
 * INPUTS
 *      inEntryNum			in entry num
 *		packetNum				in offset
 *		timeMilli				in time
 *
 * OUTPUTS
 *		returns			void
 *              pOutEntryNum64       entry num
 *              pOutEntryIndex         entry index
 *
 ******************************************************************************/
static void setEntryByInfo(  META_INDEX_NUM        inEntryNum,
							 META_PACKET_NUM	   packetNum,
							 META_TIME			   timeMilli,
							 META_PTS				pts,
							 XI64				  *pOutEntryNum64,
  							 META_INDEX_ENTRY	  *pOutEntryIndex)
{
	XI64SetLong(pOutEntryNum64, 0, inEntryNum);
	XI64Set(&(pOutEntryIndex->offset), &packetNum);
	XI64Set(&(pOutEntryIndex->time), &timeMilli);
	XI64Set(&(pOutEntryIndex->pts), &pts);
	pOutEntryIndex->frameLength = 0U;
	pOutEntryIndex->type = META_INDEX_TYPE_DEFAULT;
}


/******************************************************************************
 *
 * getLowAndHighEntries -- get the lowest and highest entries
 * in current mblock, according to given offset (packet number) or time.
 *
 * This function returns the lowest and highest entries in the required
 * segment.
 * FILE_FORMAT_OLD: return the first and last entries of the record.
 * FILE_FORMAT_MULTIPLE:
 * If the given entry is:
 * a) in the middle of mblock - return the first and last entries of this mblock
 * b) between 2 mblocks - return low=last entry from prev mblock
 *                               high=first entry from current mblock
 * IMPORTANT NOTE:
 * This function must NOT get requested packet or time after end OR before begin.
 * In this case it returns error, since there is no way to calculate
 * the "low" (before begin) or "high" (after end) entry.
 *
 * INPUTS
 *              playConHandle           Playback context handle
 *		pMasterContext		-> Master Context Descriptor
 * One of the following must be valid:
 *              requestedPacketNumber   required packet number in the record
 *              requestedTime           required time in the record
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *					failure status if an error occurred
 *              pLowEntryIndex          low entry
 *              pLowEntryNum64          low entry number
 *              pHighEntryIndex         high entry
 *              pHighEntryNum64         high entry number
 *
 ******************************************************************************/
static META_STATUS getLowAndHighEntries(META_CONTEXT	     playConHandle,
					INDEX_MASTER_CONTEXT  *pMasterContext,
					META_PACKET_NUM        requestedPacketNumber,
					META_TIME              requestedTime,
					XI64                  *pLowEntryNum64,
					META_INDEX_ENTRY      *pLowEntryIndex,
					XI64                  *pHighEntryNum64,
					META_INDEX_ENTRY      *pHighEntryIndex,
					XBOOL				  *pBAdjacentEntries)
{
	META_DEBUG_DEFINE_FUNC("getLowAndHighEntries");

    META_STATUS            metaStatus;
	META_STATUS            tempMetaStatus;
    MASTER_CONTEXT_INFO	   masterConInfo; /* for file format */
	PLAY_CONTEXT_INFO	   playConInfo; /*for is real playback*/
    META_MIT_INDEX_MBLOCK  indMblock;
    META_MIT_INDEX_MBLOCK  indNextMblock;
    XBOOL                  bIsPacketValid;
    XBOOL                  bIsTimeValid;
    META_INDEX_NUM         lastMblockIndexEntry;
    META_INDEX_NUM         lowEntryNum;
    META_INDEX_NUM         highEntryNum;
    XBOOL                  bIsLowEntryNum;
    XBOOL                  bIsHighEntryNum;
	XBOOL                  bIsMblockGCED;
	XBOOL                  bAdjacentEntries;
	int					   caseNumber;

	metaStatus 			= META_SUCCESS;
    bIsPacketValid 		= XFALSE;
    bIsTimeValid 		= XFALSE;
	bAdjacentEntries 	= XFALSE;
	lowEntryNum 		= 0U;
	highEntryNum 		= 0U;

    /* boolean required since there are no invalid default values
       for META_INDEX_NUM.
       To change that ? */
    bIsLowEntryNum = XFALSE;
    bIsHighEntryNum = XFALSE;
	bIsMblockGCED = XFALSE;
	caseNumber = 0xff;
	/* set invalid values */
	MetaUtlSetInvalidUI64(pLowEntryNum64);
	MetaUtlSetInvalidUI64(pHighEntryNum64);

    /*
      Get the Master Context Info, returning failure on error.
      Required in order to get the file format.
    */
	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo);
 	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_2( "pCon = 0x%lx, mCon= 0x%lx, Failed to get master context.",
							playConHandle,
							pMasterContext->masterConHandle);
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaUtlGetPlayContextInfo return"
				"metaStatus=%u, playConHandle=0x%lx",
				metaStatus,
				playConHandle);
		}
	}
    /*
       Set the entries according to file format
    */
    if (   (metaStatus == META_SUCCESS)
		&& (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
	   )
    {
		/*
		  If the file format is old, the low and high entries are the edges of the
		  record.
		*/
		XI64SetLong(pLowEntryNum64, 0, pMasterContext->firstAvailEnt.entryNumber);
		*pLowEntryIndex = pMasterContext->firstAvailEnt.indexEntry;

		XI64SetLong(pHighEntryNum64, 0, pMasterContext->numEntries);
		*pHighEntryIndex = pMasterContext->lastRecordEnt;
    }
	else if (    (metaStatus == META_SUCCESS)
	     	  && (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE) /* New file format */
	     	)
	{
		/* set invalid values */
		MetaUtlSetInvalidUI64(pLowEntryNum64);
		MetaUtlSetInvalidUI64(pHighEntryNum64);

		/* get the last mblock according to the valid input - packet or time */
		if (!MetaUtlTestInvalidUI64(&requestedPacketNumber))
		{
		    metaStatus = MetaMitGetIndexMblockByPacket(playConHandle,
							     requestedPacketNumber,
							     &indMblock);
		    if (metaStatus != META_SUCCESS)
			{
		    	if (metaStatus == META_WARN_BEFORE_BEGIN)
		    	{
					META_PRINT_WARN_1( "pCon=0x%lx: MetaMitGetIndexMblockByPacket returned META_WARN_BEFORE_BEGIN.",
										playConHandle);
		    	}
				else if (metaStatus == META_WARN_AFTER_END)
				{
					META_PRINT_WARN_1( "pCon=0x%lx: MetaMitGetIndexMblockByPacket returned META_WARN_AFTER_END.",
										playConHandle);
				}
				else
				{
					META_PRINT_ERROR_2( "pCon=0x%x: MetaMitGetIndexMblockByPacket returned %lu.",
										metaStatus,
										playConHandle);
				}
		    }
		    else
			{
				/*
				  If we got here, it means that the packet is inside an mblock or between two mblocks
				*/
				if (indMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED)
				{
					bIsMblockGCED = XTRUE;
				}

				bIsPacketValid = XTRUE;
				bIsTimeValid = XFALSE;
		    }
		}
		else if (!MetaUtlTestInvalidUI64(&requestedTime))
		{
		    metaStatus = MetaMitGetIndexMblockByTime(playConHandle,
							   requestedTime,
							   &indMblock);
		    if (metaStatus != META_SUCCESS)
			{
		    	if (metaStatus == META_WARN_BEFORE_BEGIN)
		    	{
					META_PRINT_WARN_1( "pCon=0x%lx: MetaMitGetIndMblockByTime returned META_WARN_BEFORE_BEGIN.",
										playConHandle);
				}
				else if (metaStatus == META_WARN_AFTER_END)
				{
					META_PRINT_WARN_1( "pCon=0x%lx: MetaMitGetIndMblockByTime returned META_WARN_AFTER_END.",
										playConHandle);
				}
				else
				{
					META_PRINT_ERROR_2( "pCon=0x%x: MetaMitGetIndMblockByTime returned %lu.",
										metaStatus,
										playConHandle);
				}
		    }
		    else
		    {
			    /*
				  If we got here, it means that the time is inside an mblock or between two mblocks
				*/
				if (indMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED)
				{
		    		bIsMblockGCED = XTRUE;
				}

				bIsPacketValid = XFALSE;
				bIsTimeValid = XTRUE;
		    }
		}
		else
		{
		    META_PRINT_FATAL_1( "pCon=0x%lx: both packet and time are invalid! cannot get entries.",
								playConHandle);

		    bIsPacketValid = XFALSE;
		    bIsTimeValid = XFALSE;

		    /* Return an error, since this case shouldn't happen at all, and may lead
		       to wrong conversions while working with mblocks. */
		    metaStatus = META_FAILURE;
		}

		/* CASE 0:
		   The mblock returned is invalid.
		   The meta_mit returns BEFORE_BEGIN status and first mblock in case the
		   given packet / time is before ALL mblocks, i.e. before begin.
		   At this case - return BEFORE_BEGIN with low and high being the first entry
		   in the first mblock.
		*/
		if (metaStatus == META_WARN_BEFORE_BEGIN)
		{
			caseNumber = 0;
			/*
			  Don't force a read from the file - we return the info from MIT table of first mblock.
			  Since it is BEFORE_BEGIN, give low and high both the same value of the first
			  entry in the first mblock. it can't happend in real playback since we are validate
			  the boundaries before getting here. we will get to here only with valid offset/Time
			*/
			bAdjacentEntries = XTRUE;
			bIsLowEntryNum = XFALSE; /* so not to try to read the entry below */
			setEntryByInfo(indMblock.firstIndexEntry,  /*lint !e644 the variable indMblock was initialized */
						   indMblock.firstIndexPacket, /*lint !e644 the variable indMblock was initialized */
						   indMblock.firstIndexTime,   /*lint !e644 the variable indMblock was initialized */
						   Invalid64, /* TBD: what pts? */
						   pLowEntryNum64,
						   pLowEntryIndex);

			bIsHighEntryNum = XFALSE; /* so not to try to read the entry below */
			setEntryByInfo(indMblock.firstIndexEntry,
						   indMblock.firstIndexPacket,
						   indMblock.firstIndexTime,
						   Invalid64, /* TBD: what pts? */
						   pHighEntryNum64,
						   pHighEntryIndex);

		}

		/* CASE 1:
		   if the last index of the block is invalid, it means that we're still recording it.
		   low = first in mblock
		   high = context last entry
		   it is not GC'ed since it is currently recording (lastIndexPacket = Invalid)
		   */
		else if (    (metaStatus == META_SUCCESS)
		    	  && (MetaUtlTestInvalidUI64(&indMblock.lastIndexPacket))
		    	)
		{
			caseNumber = 1;
			bAdjacentEntries = XFALSE;
			/* in case it is not real playback no need to read the entry from disk'
				since the type is not used
			*/
			if (MetaUtlIsRealPlayback(
							playConHandle,
							&playConInfo, /*lint !e645 the variable playConInfo does not need to be initialized */
							&masterConInfo) == XTRUE)
			{
				bIsLowEntryNum = XTRUE;
				lowEntryNum = indMblock.firstIndexEntry;
				XI64SetLong(pLowEntryNum64, 0, indMblock.firstIndexEntry);
			}
			else
			{
				bIsLowEntryNum = XFALSE; /* Since we have the data in the MIT don't try to read the entry below */
				setEntryByInfo(indMblock.firstIndexEntry,
					indMblock.firstIndexPacket,
					indMblock.firstIndexTime,
					Invalid64, /* TBD: what pts? */
					pLowEntryNum64,
					pLowEntryIndex);
			}

			bIsHighEntryNum = XFALSE; /* Since we have the data in the Master context  don't try to read the entry below */
			XI64SetLong(pHighEntryNum64, 0, pMasterContext->numEntries);
			*pHighEntryIndex = pMasterContext->lastRecordEnt;

		}

		/* CASE 2:
		   requested packet is not invalid and is bigger than the end of the block, OR
		   requested time   is not invalid and is bigger than the end of mblock
		   ==> it means that we're between 2 mblocks. In this case:
		   low = end of mblock
		   high = start of next mblock
		*/
		else if (    (metaStatus == META_SUCCESS)
		    	  && (    (   (bIsPacketValid == XTRUE)
		    	           && XI64GR(&requestedPacketNumber, &indMblock.lastIndexPacket)
		    	          )
		              ||  (   (bIsTimeValid   == XTRUE)
		                   && XI64GR(&requestedTime, &indMblock.lastIndexTime )
		                  )
		             )
		        )
		{
			caseNumber = 2;
		    metaStatus = MetaMitGetNextIndexMblock(playConHandle,
							 indMblock.mblockNum,
							 (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
							 (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
							 &indNextMblock);
		    if (metaStatus != META_SUCCESS)
		    {
				META_PRINT_FATAL_1( "con=0x%lx: failed to get next mblock.",
									playConHandle);
		    }

		    if (   (metaStatus == META_SUCCESS)
				&& (indNextMblock.mblockNum == META_INVALID_MBLOCK_NUM)
			   )
		    {
				/* Assume that the call to get next mblock must return
				   a valid mblock always, otherwise there is no way to calculate
				   the "high" entry.
				   This means that the function cannot handle convert of packet or time
				   that are after end */
				META_PRINT_FATAL_1( "con=0x%lx: next mblock returned with invalid number.",
									playConHandle);
				metaStatus = META_FAILURE;
		    }

		    if (metaStatus == META_SUCCESS)
		    {

		    	/*
					CQ421762:
					We might arrive here after refresh has occurred but before there is an actual
					entry in the new refreshed mblock (note that this can only happen for an IND
					mblock, not a VAR mblock, as the VAR mblocks have all the refreshed
					entries created at the refresh time)
					This case can be identified if pMasterContext->numEntries is less than
					the firstIndexEntry of the next mblock (since firstIndexEntry is updated
					during refresh time, before the actual arrival of the entry)
					If this happens, we want to return the last and second-to-last entries
					in the last mblock.  Read the second-to-last entry from disk (don't read
					last entry since we have it in lastRecordedEntry).
				*/
				if (pMasterContext->numEntries < indNextMblock.firstIndexEntry)
				{
					/*
						If the difference between numEntries and indNextMblock.firstIndexEntry
						is more than 1, it is an error.  Print the error but continue as if the
						difference was 1.
					*/
					if ((indNextMblock.firstIndexEntry - pMasterContext->numEntries) > 1U)
					{
						META_PRINT_ERROR_4(
								"con=0x%lx, firstIndexEntry=%lu of mblock %d "
								"is greater tha pMasterContext->numEntries=%lu + 1",
								playConHandle,
								indNextMblock.firstIndexEntry,
								indNextMblock.mblockNum,
								pMasterContext->numEntries);
					}
					else
					{
						META_PRINT_DEBUG_4(
								"getLowAndHighEntries: con=0x%lx, firstIndexEntry=%lu of mblock %d "
								"is greater than pMasterContext->numEntries=%lu",
								playConHandle,
								indNextMblock.firstIndexEntry,
								indNextMblock.mblockNum,
								pMasterContext->numEntries);
					}

					bAdjacentEntries = XTRUE;

					/* the end entry number in mblock is: first + num entries - 1 */

					/*
						read low (second-to-last) entry from the disk
					*/
					bIsLowEntryNum = XTRUE;
					lowEntryNum = pMasterContext->numEntries - 1U;
					XI64SetLong(pLowEntryNum64, 0, lowEntryNum);

					/*
						No need to read high (last entry) from the disk as it is in lastRecordEntry
					*/
					bIsHighEntryNum = XFALSE;
					highEntryNum 	= pMasterContext->numEntries;
					XI64SetLong(pHighEntryNum64, 0, highEntryNum);
					*pHighEntryIndex = pMasterContext->lastRecordEnt;

					metaStatus = META_WARN_AFTER_END;
				}
				else  /*  case 2*/
				{
					/* the end entry number in mblock is: first + num entries - 1 */
					lastMblockIndexEntry = (indMblock.firstIndexEntry + indMblock.numIndexEntries) - 1U;

					bAdjacentEntries = XTRUE;

					/*if the mblock not gced read the enry from disk else read from MIT table*/
					if (	((indMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0U)
						&&	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo) == XTRUE)
						)
					{
						bIsLowEntryNum = XTRUE;
						lowEntryNum = lastMblockIndexEntry;
						XI64SetLong(pLowEntryNum64, 0, lastMblockIndexEntry);

					}
					else
					{
						bIsLowEntryNum = XFALSE; /* so not to try to read the entry below*/
						setEntryByInfo(lastMblockIndexEntry,
									   indMblock.lastIndexPacket,
									   indMblock.lastIndexTime,
										Invalid64, /* TBD: what pts? */
									   pLowEntryNum64,
									   pLowEntryIndex);
					}

					/*if the mblock not gced read the enry from disk else read from MIT table*/
					if (	((indNextMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0U)
						&&	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo) == XTRUE))
					{
						bIsHighEntryNum = XTRUE;
						highEntryNum = indNextMblock.firstIndexEntry;
						XI64SetLong(pHighEntryNum64, 0, indNextMblock.firstIndexEntry);


					}
					else
					{
						bIsHighEntryNum = XFALSE; /* so not to try to read the entry below*/
						setEntryByInfo(indNextMblock.firstIndexEntry,
									   indNextMblock.firstIndexPacket,
									   indNextMblock.firstIndexTime,
										Invalid64, /* TBD: what pts? */
									   pHighEntryNum64,
									   pHighEntryIndex);
					}
				}
			}
		}
		/* CASE 3:
		   requested packet or time is within the current mblock, and the mblock was closed
		   already (last values are updated).
		   return the mblock boundaries.
		*/
		else if (metaStatus == META_SUCCESS)
		{
			caseNumber = 3;
			/*
			  In case mblock was GCED, the data is read from the block itself
			  so don't force a read from the file.

			  in case it is not real playback no need to read the entry from disk'
			  since the type is not used

			*/

			if(		(bIsMblockGCED == XTRUE)
				||	(MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo) == XFALSE)
			)

			{
				if (XTRUE == bIsMblockGCED)
				{
					bAdjacentEntries = XTRUE;
				}
				else
				{
					bAdjacentEntries = XFALSE;
				}
				bIsLowEntryNum = XFALSE;
				setEntryByInfo(indMblock.firstIndexEntry,
							   indMblock.firstIndexPacket,
							   indMblock.firstIndexTime,
								Invalid64, /* TBD: what pts? */
							   pLowEntryNum64,
							   pLowEntryIndex);

				bIsHighEntryNum = XFALSE;
				lastMblockIndexEntry = (indMblock.firstIndexEntry + indMblock.numIndexEntries) - 1U;
				setEntryByInfo(lastMblockIndexEntry,
							   indMblock.lastIndexPacket,
							   indMblock.lastIndexTime,
								Invalid64, /* TBD: what pts? */
							   pHighEntryNum64,
							   pHighEntryIndex);

			}
			else
			{
				bAdjacentEntries = XFALSE;
			    XI64SetLong(pLowEntryNum64, 0, indMblock.firstIndexEntry);
			    lowEntryNum = indMblock.firstIndexEntry;
			    bIsLowEntryNum = XTRUE;

			    lastMblockIndexEntry = (indMblock.firstIndexEntry + indMblock.numIndexEntries) - 1U;
			    XI64SetLong(pHighEntryNum64, 0, lastMblockIndexEntry);
			    highEntryNum = lastMblockIndexEntry;
			    bIsHighEntryNum = XTRUE;
			}
		}
		/* CASE 4:
		   requested packet or time is past the end of the last mblock.
		   return META_WARN_AFTER_END but give the boundaries of
		   the last mblock.
		*/
		else if (metaStatus == META_WARN_AFTER_END)
		{
			caseNumber = 4;
			/*
			  Don't force a read from the file - we return the info from MIT table of first mblock.
			  Since it is AFTER_END, give low and high both the same value of the last
			  entry in the last mblock.
			*/
				bAdjacentEntries = XTRUE;



				/* the end entry number in mblock is: first + num entries - 1 */
				lastMblockIndexEntry = (indMblock.firstIndexEntry + indMblock.numIndexEntries) - 1U;

				/*
					no need to read from the disk since we will not get to here in real playback
					since in real playback we will call this function with valid time/offset and
					when converting the type is not used
				*/
				bIsLowEntryNum = XFALSE;
				setEntryByInfo(lastMblockIndexEntry,
							   indMblock.lastIndexPacket,
							   indMblock.lastIndexTime,
								Invalid64, /* TBD: what pts? */
							   pLowEntryNum64,
							   pLowEntryIndex);

				bIsHighEntryNum = XFALSE;
				setEntryByInfo(lastMblockIndexEntry,
							   indMblock.lastIndexPacket,
							   indMblock.lastIndexTime,
								Invalid64, /* TBD: what pts? */
							   pHighEntryNum64,
							   pHighEntryIndex);
		}
		else
		{
			/* MISRA requires else at the end of 'if ... else if' chain */
		}

		/* Get the low and high entries */
		if(		(	 (metaStatus == META_SUCCESS)
				  || (metaStatus == META_WARN_BEFORE_BEGIN)
		   		  || (metaStatus == META_WARN_AFTER_END)
				)
		    && (bIsLowEntryNum == XTRUE)
		  )
		{
		    tempMetaStatus = readPlaybackEntry(playConHandle,
						   pMasterContext,
						   lowEntryNum,
						   META_INDEX_TYPE_ANY,
						   pLowEntryIndex);
		    if (tempMetaStatus != META_SUCCESS)
		    {
				META_PRINT_FATAL_2( "con=0x%lx: failed to read low entry %lu.", playConHandle, lowEntryNum);
				metaStatus = tempMetaStatus;
		    }
		}

		if(		(	 (metaStatus == META_SUCCESS)
				  || (metaStatus == META_WARN_BEFORE_BEGIN)
		   		  || (metaStatus == META_WARN_AFTER_END)
				)
		    && (bIsHighEntryNum == XTRUE)
		  )
		{
		    tempMetaStatus = readPlaybackEntry(playConHandle,
						   pMasterContext,
						   highEntryNum,
						   META_INDEX_TYPE_ANY,
						   pHighEntryIndex);
		    if (tempMetaStatus != META_SUCCESS)
		    {
				META_PRINT_FATAL_2( "con=0x%lx: failed to read high entry %lu.", playConHandle, highEntryNum);
				metaStatus = tempMetaStatus;
		    }
		}
	}
	else /* undefined file format */
	{
		META_PRINT_FATAL_2(
			     "con=0x%lx: file format %d undefined.",
			     playConHandle,
			     masterConInfo.fileFormat);

		/* set invalid values */
		MetaUtlSetInvalidUI64(pLowEntryNum64);
		MetaUtlSetInvalidUI64(pHighEntryNum64);

		metaStatus = META_FAILURE;
	}

	if(	 (metaStatus == META_WARN_BEFORE_BEGIN)
	   || (metaStatus == META_WARN_AFTER_END)
	  )
	{
		/* TBD: should this function return before_begin/after_end??? */
		metaStatus = META_SUCCESS;
	}

	if(		(bAdjacentEntries == XFALSE)
		&&	(XI64Equal(pLowEntryNum64,pHighEntryNum64))
	  )
	{
		META_PRINT_WARN_3(
					 "con=0x%lx : Low and High entries are equal,"
					 " and bAdjacentEntries==XFALSE after handlinc case=%d. force it to XTRUE status=%d",
					 playConHandle,
					 caseNumber,
					 metaStatus);

		bAdjacentEntries = XTRUE;
	}

	*pBAdjacentEntries = bAdjacentEntries;

    return metaStatus;
}/*lint !e550 the variable caseNumber is accessed in DIAG prints */

/******************************************************************************
 *
 * updateLastEntryToLastMblock -- updates the last recorded entry from the
 * record context to the last mblock properties.
* NOTE : This function assums that context semaphore has been taken before.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS updateLastEntryToLastMblock(INDEX_MASTER_CONTEXT  *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("updateLastEntryToLastMblock");

    META_STATUS             status;
    MASTER_CONTEXT_INFO	    masterConInfo;
    XI64                    lastIndexPacketDelta64;
    XI64                    lastIndexTimeDelta64;
    XLONG					tmpHigh;
    XI64                    numEntries64;
    XI64                    entryMsbLen64;
    META_MIT_INDEX_MBLOCK   lastMblockProperties;


    status = META_SUCCESS;

    if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
    {
		return(status);
    }

    if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
    {
		/* Get the last Mblock number, in order to update its entry */
		if ((status = MetaMitGetLastIndexMblockByMaster(pMasterContext->masterConHandle,
						      (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
						      (META_MIT_ATTRIBUTES)META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
						      &lastMblockProperties)) != META_SUCCESS)
		{
		    META_PRINT_FATAL_0( "Failed to get last mblock by master.");
		    return(status);
		}

		/* it is illegal that the last-current-recording mblock is GCED */
		if ((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0U)
		{
			META_PRINT_FATAL_1(
				 "Given mblock %u was GCED! Cannot update!",
				lastMblockProperties.mblockNum);
			status = META_FAILURE;

			return(status);
		}

		/* Update the last Mblock properties - last entry details */
		lastMblockProperties.numIndexEntries      = (XUSHORT)((pMasterContext->numEntries - lastMblockProperties.firstIndexEntry) + 1U);
		lastMblockProperties.lastIndexPacket      = pMasterContext->lastRecordEnt.offset;
		lastMblockProperties.lastIndexTime        = pMasterContext->lastRecordEnt.time;
		/* calculate the offset of entry in the index file */
		/* last entry offset = (num_entries * entry_size)-1 Inclusive! */
		/*
		If pMasterContext->numEntries is 0, we will set the last to be the same as
		the first and the delta to be 0
		*/
		if (pMasterContext->numEntries == 0U)
		{
			XI64Set(&(lastMblockProperties.lastIndexFileOff), &(lastMblockProperties.firstIndexFileOff));
			XI64Set(&(lastMblockProperties.lastIndexPacket), &(lastMblockProperties.firstIndexPacket));
			lastMblockProperties.lastIndexPacketDelta = 0U;
			XI64Set(&(lastMblockProperties.lastIndexTime), &(lastMblockProperties.firstIndexTime));
			lastMblockProperties.lastIndexTimeDelta = 0U;
		}
		else
		{
			/*
				CQ434458:
				If no index events have arrived since the last refresh, firstIndexPacket will still
				be invalid.  We do not want to do not want to update the mblock properties in
				such a case nor to do refresh.
			*/
			if ((MetaUtlTestInvalidUI64(&lastMblockProperties.firstIndexPacket)) == XTRUE)
			{
				META_PRINT_WARN_0(
					 "firstIndexPacket is invalid, not updating");
				status = META_FAILURE;

				return(status);
			}
			XI64SetLong(&numEntries64, 0, pMasterContext->numEntries);
			XI64SetLong(&entryMsbLen64, 0, pMasterContext->entryMsbLen);
			XI64Mul(&(lastMblockProperties.lastIndexFileOff), &numEntries64, &entryMsbLen64);
			XI64Sub(&(lastMblockProperties.lastIndexFileOff), &(lastMblockProperties.lastIndexFileOff), &One64);
			/* set the delta from first to last entry:
			delta = last - first */
			XI64Sub(&lastIndexPacketDelta64,
				&lastMblockProperties.lastIndexPacket,
				&lastMblockProperties.firstIndexPacket);
			tmpHigh = 0;
			XI64GetLong(&lastIndexPacketDelta64,
					&tmpHigh,
					&lastMblockProperties.lastIndexPacketDelta);
			if (tmpHigh != 0)
			{
				META_PRINT_FATAL_1(
					"Error while calculating packet delta, tmpHigh=%ld",
					tmpHigh);
				status = META_FAILURE;
				return(status);
			}

			XI64Sub(&lastIndexTimeDelta64,
				&lastMblockProperties.lastIndexTime,
				&lastMblockProperties.firstIndexTime);
			tmpHigh = 0;
			XI64GetLong(&lastIndexTimeDelta64,
					&tmpHigh,
					&lastMblockProperties.lastIndexTimeDelta);
			if (tmpHigh != 0)
			{
				META_PRINT_FATAL_1(
					"Error while calculating time delta, tmpHigh=%ld",
					tmpHigh);
				status = META_FAILURE;
				return(status);
			}
		}

		/* Set the last Mblock properties - entry details */
		if ((status = MetaMitSetIndexMblockProperties(pMasterContext->masterConHandle,
								&lastMblockProperties)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "Failed to set last mblock properties.");
			return(status);
		}

    } /* fileFormat == META_FILE_FORMAT_MULTIPLE */

    return(status);
}

/******************************************************************************
*
* getFirstMblockToGc -- return the first mblock that should be GCed
*
* INPUTS
*		playConHandle		the record play context
*		gcStartPacket		the GC hole start packet
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*		pFirstMblockToGc the first mblock to be GC'ed
*
******************************************************************************/
static META_STATUS getFirstMblockToGc(META_CONTEXT				playConHandle,
									  META_PACKET_NUM			gcStartPacket,
									  META_MIT_INDEX_MBLOCK		*pFirstMblockToGc)
{
	META_DEBUG_DEFINE_FUNC("getFirstMblockToGc");

	META_STATUS metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif



	metaStatus = MetaMitGetIndexMblockByPacket(playConHandle, gcStartPacket, pFirstMblockToGc);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaMitGetIndexMblockByPacket return metaStatus=%u, playConHandle=0x%lx",
			metaStatus,
			playConHandle);
	}
	else
	{
		if (	(pFirstMblockToGc->mblockNum != META_INVALID_MBLOCK_NUM)
			&&	(	(XI64GR(&gcStartPacket, &(pFirstMblockToGc->firstIndexPacket)))
			     ||	(pFirstMblockToGc->attributes & META_MIT_ATTRIBUTE_WAS_GCED)
			    )
			)
		{
			metaStatus = MetaMitGetNextIndexMblock(playConHandle,
				pFirstMblockToGc->mblockNum,
				META_MIT_ATTRIBUTE_UNDEFINED,
				META_MIT_ATTRIBUTE_WAS_GCED,
				pFirstMblockToGc);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_3(
					"MetaMitGetNextIndexMblock return"
					"metaStatus=%u, playConHandle=0x%lx, mblockNum=%u",
					metaStatus,
					playConHandle,
					pFirstMblockToGc->mblockNum);
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			META_PRINT_DEBUG_3(
				"playConHandle=0x%lx, gcStartPacket=%s, pFirstMblockToGc->mblockNum=%u",
				playConHandle,
				MetaUtlXi64ToHex(gcStartPacket, hex64Buffer),
				pFirstMblockToGc->mblockNum);

		}
	}

	return (metaStatus);
}


/******************************************************************************
*
* getLastMblockToGc -- return the last mblock that should be GCed
*
* INPUTS
*		playConHandle		the record play context
*		gcEndPacket			the GC hole start packet
*		bEndFileGc			indicates that the GC is at the end of file
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*		pLastMblockToGc the last mblock to be GC'ed
*
******************************************************************************/
static META_STATUS getLastMblockToGc(META_CONTEXT				playConHandle,
									 META_PACKET_NUM			gcEndPacket,
									 XBOOL						bEndFileGc,
									 META_MIT_INDEX_MBLOCK		*pLastMblockToGc)
{
	META_DEBUG_DEFINE_FUNC("getLastMblockToGc");

	META_STATUS metaStatus;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	if (XTRUE == bEndFileGc)
	{
		metaStatus = MetaMitGetLastIndexMblock(playConHandle,
			META_MIT_ATTRIBUTE_UNDEFINED,
			META_MIT_ATTRIBUTE_WAS_GCED,
			pLastMblockToGc);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaMitGetLastIndexMblock return metaStatus=%u, playConHandle=0x%lx",
				metaStatus,
				playConHandle);
		}

	}
	else
	{
		metaStatus = MetaMitGetIndexMblockByPacket(playConHandle, gcEndPacket, pLastMblockToGc);

		if (META_SUCCESS == metaStatus)
		{
			if (	(pLastMblockToGc->mblockNum != META_INVALID_MBLOCK_NUM)
				&&	(	(XI64GE(&(pLastMblockToGc->lastIndexPacket), &gcEndPacket))
					 ||	(pLastMblockToGc->attributes & META_MIT_ATTRIBUTE_WAS_GCED)
					)
				)
			{
				metaStatus = MetaMitGetPrevIndexMblock(playConHandle,
					pLastMblockToGc->mblockNum,
					META_MIT_ATTRIBUTE_UNDEFINED,
					META_MIT_ATTRIBUTE_WAS_GCED,
					pLastMblockToGc);

				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_3(
						"MetaMitGetPrevIndexMblock return"
						"metaStatus=%u, playConHandle=0x%lx, mblockNum=%u",
						metaStatus,
						playConHandle,
						pLastMblockToGc->mblockNum);
				}
			}
		}
	}


	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_3(
			"playConHandle=0x%lx, gcEndPacket=%s, *pLastMblockToGc=%u",
			playConHandle,
			MetaUtlXi64ToHex(gcEndPacket, hex64Buffer),
			pLastMblockToGc->mblockNum);

	}

	return (metaStatus);
}



/******************************************************************************
*
* updateIndDataBeginFileGced -- updating the following data in descriptors in case of
*								GC at beginning of file:
*							pMasterContext->firstAvailEnt,
*							pMasterContext->firstPostCutEnt
*
* INPUTS
*		pMasterContext		the record master descriptor
*		masterConInfo		the record play descriptor
*		lastMblockToGc		last mblock number that was GCed
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*		pLastMblockToGc the last mblock to be GC'ed
*
******************************************************************************/
static META_STATUS updateIndDataBeginFileGced(INDEX_MASTER_CONTEXT	*pMasterContext,
											  META_CONTEXT			playConHandle,
											  META_MBLOCK_NUM		lastGcedMblockNum)
{
	META_DEBUG_DEFINE_FUNC("updateIndDataBeginFileGced");

	META_STATUS				metaStatus;
	META_MIT_INDEX_MBLOCK	updateMblock;


	metaStatus = MetaMitGetNextIndexMblock(playConHandle,
		lastGcedMblockNum,
		META_MIT_ATTRIBUTE_UNDEFINED,
		META_MIT_ATTRIBUTE_WAS_GCED,
		&updateMblock);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(
			"MetaMitGetNextIndexMblock return"
			" metaStatus=%u, playConHandle=0x%lx, lastGcedMblockNum=%u",
			metaStatus,
			playConHandle,
			lastGcedMblockNum);
	}
	else
	{
		metaStatus = readPlaybackEntry(playConHandle,
			pMasterContext,
			updateMblock.firstIndexEntry,
			META_INDEX_TYPE_ANY,
			&pMasterContext->firstAvailEnt.indexEntry);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_4(
				"readPlaybackEntry return"
				"metaStatus=%u, playConHandle=0x%lx, masterConHandle=0x%lx,"
				"updateMblock.firstIndexEntry=%lu",
				metaStatus,
				playConHandle,
				pMasterContext->masterConHandle,
				updateMblock.firstIndexEntry);
		}
		else
		{
			pMasterContext->firstAvailEnt.entryNumber = updateMblock.firstIndexEntry;
			pMasterContext->firstPostCutEnt.entryNumber = updateMblock.firstIndexEntry;
			pMasterContext->firstPostCutEnt.indexEntry = pMasterContext->firstAvailEnt.indexEntry;

		}
	}
	return(metaStatus);
}


/******************************************************************************
*
* updateIndDataEndFileGced -- updating the following data in descriptors in case of
*								GC at end of file:
*								pMasterContext->numEntries
*								pMasterContext->lastRecordEnt
*
*
* INPUTS
*		pMasterContext		the record master descriptor
*		masterConInfo		the record play descriptor
*		firstGcedMblockNum	first mblock number that was GCed
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*		pLastMblockToGc the last mblock to be GC'ed
*
******************************************************************************/
static META_STATUS updateIndDataEndFileGced(INDEX_MASTER_CONTEXT	*pMasterContext,
											META_CONTEXT			playConHandle,
											META_MBLOCK_NUM			firstGcedMblockNum)
{
	META_DEBUG_DEFINE_FUNC("updateIndDataEndFileGced");

	META_STATUS				metaStatus;
	META_MIT_INDEX_MBLOCK	updateMblock;


	metaStatus = MetaMitGetPrevIndexMblock(playConHandle,
		firstGcedMblockNum,
		META_MIT_ATTRIBUTE_UNDEFINED,
		META_MIT_ATTRIBUTE_WAS_GCED,
		&updateMblock);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(
			"MetaMitGetPrevIndexMblock return"
			"metaStatus=%u, playConHandle=0x%lx, firstGcedMblockNum=%u",
			metaStatus,
			playConHandle,
			firstGcedMblockNum);
	}
	else
	{
		pMasterContext->numEntries = (updateMblock.firstIndexEntry + updateMblock.numIndexEntries) - 1U;

		metaStatus = readPlaybackEntry(playConHandle,
			pMasterContext,
			pMasterContext->numEntries,
			META_INDEX_TYPE_ANY,
			&(pMasterContext->lastRecordEnt));

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_4(
				"MetaMitGetPrevIndexMblock return"
				"metaStatus=%u, playConHandle=0x%lx, masterConHandle=0x%lx pMasterContext->numEntries=%lu",
				metaStatus,
				playConHandle,
				pMasterContext->masterConHandle,
				pMasterContext->numEntries);
		}
	}
	return(metaStatus);
}



/******************************************************************************
*
* updateContextBeforeGc -- ensure that the play buffers not include the GC data
*
*
* INPUTS
*		masterConHandle		the record master context
*		startGcMblock		the gc hole start Mblock
*		startGcOffset		the gc hole start offset
*		startGcPacket		the gc hole start packet
*		endGcMblock		the gc hole end Mblock
*		endGcOffset			the gc hole end offset
*		endGcPacket			the gc hole end packet
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*
*
******************************************************************************/
static META_STATUS updateIndContextBeforeGc(META_CONTEXT	masterConHandle,
										  	META_MBLOCK_NUM	startGcMblock,
											META_FILE_OFF	startGcOffset,
											META_PACKET_NUM	startGcPacket,
											META_MBLOCK_NUM	endGcMblock,
											META_FILE_OFF	endGcOffset,
											META_PACKET_NUM endGcPacket)
{
	META_DEBUG_DEFINE_FUNC("updateIndContextBeforeGc");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		masterConInfo;
	PLAY_CONTEXT_INFO		playConInfo;
	META_CONTEXT_OFF		contextOff;
	XBOOL					bRealPlay;
	META_PACKET_NUM			currentPlayPosition;
	META_GC_PLAY_POSITION	gcPlayPosition;
	META_MIT_INDEX_MBLOCK	validMblock;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	contextOff = 0U;
	gcPlayPosition = META_GC_PLAY_POSITION_UNDEF;
	validMblock.mblockNum = META_INVALID_MBLOCK_NUM;

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaUtlGetMasterContextInfo return"
			"metaStatus=%u, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}

	tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
		&contextOff,
		&playConHandle);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(
			"MetaUtlGetNextPlayContext return"
			"tempStatus=%u, masterConHandle=0x%lx, contextOff=%u",
			tempStatus,
			masterConHandle,
			contextOff);
	}

	while(   (metaStatus == META_SUCCESS)
		&& (tempStatus == META_SUCCESS)
		)
	{
		metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaUtlGetPlayContextInfo return"
				"metaStatus=%u, playConHandle=0x%lx",
				metaStatus,
				playConHandle);
		}
		else
		{
			/*check if this is a real playback and get current position if it is*/
			bRealPlay = MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo);

			if (XTRUE == bRealPlay)
			{
				metaStatus = MetaSupGetPlaybackPosition(playConHandle, &currentPlayPosition, NULL);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_2(
						"MetaSupGetPlaybackPosition return"
						"metaStatus=%u, playConHandle=0x%lx",
						metaStatus,
						playConHandle);
				}
			}
			else
			{
				MetaUtlSetInvalidUI64(&currentPlayPosition);
			}

			if(META_SUCCESS == metaStatus)
			{
				if (XTRUE == MetaUtlTestInvalidUI64(&currentPlayPosition))
				{
					/*
					  Since we didn't yet mark the GC mblock range as GCed in MIT,
					  We need to find out manualy the first non GCED mblock
					  that isn't in our new GC range.
					*/
					META_PRINT_TRACE_2(
						"Searching for first"
						" non GCED mblock that is not in GC range"
						" startGCPacket=%s, endGCPacket=%s",
						MetaUtlXi64ToHex(startGcPacket, hex64Buffer),
						MetaUtlXi64ToHex(endGcPacket, hex64Buffer2));

					metaStatus = MetaMitGetFirstIndexMblock(playConHandle,
						META_MIT_ATTRIBUTE_UNDEFINED,
						META_MIT_ATTRIBUTE_WAS_GCED,
						&validMblock);

					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_2(
							"MetaMitGetFirstIndexMblock return"
							"metaStatus=%u, playConHandle=0x%lx",
							metaStatus,
							playConHandle);
					}

					if(validMblock.mblockNum == META_INVALID_MBLOCK_NUM)
					{

						META_PRINT_ERROR_0(
							"valid Mblock wasn't found");

						META_ASSERT;
					}
				}
				else
				{

					/*check where the current playback according to the GC hole*/
					if (XI64GR(&startGcPacket, &currentPlayPosition))
					{
						gcPlayPosition = META_GC_PLAY_POSITION_BEFORE_GC;
					}
					if (XI64GE(&currentPlayPosition, &endGcPacket))
					{
						gcPlayPosition = META_GC_PLAY_POSITION_AFTER_GC;
					}
					metaStatus = MetaMitGetIndexMblockByPacket(playConHandle,
						currentPlayPosition,
						&validMblock);
					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_3(
							"MetaMitGetIndexMblockByPacket return"
							"metaStatus=%u, playConHandle=0x%lx, currentPlayPosition=%s",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(currentPlayPosition, hex64Buffer));
					}



				}
			}
			if (META_SUCCESS == metaStatus)
			{
				metaStatus = MetaBufUpdatePlayBeforeGc(playConHandle,
					masterConHandle,
					META_INDEX_FILE,
					startGcMblock,
					endGcMblock,
					startGcOffset,
					endGcOffset,
					gcPlayPosition,
					validMblock.firstIndexFileOff);

				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_5(
						"MetaBufUpdatePlayBeforeGc return"
						"metaStatus=%u, playConHandle=0x%lx, startGcOffset=%s, endGcOffset=%s, gcPlayPosition=%s",
						metaStatus,
						playConHandle,
						MetaUtlXi64ToHex(startGcOffset, hex64Buffer),
						MetaUtlXi64ToHex(endGcOffset, hex64Buffer2),
						MetaUtlXi64ToHex(currentPlayPosition, hex64Buffer3));
				}
			}
		}
		contextOff++;
		tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
			&contextOff,
			&playConHandle);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaUtlGetNextPlayContext return"
				"tempStatus=%u, masterConHandle=0x%lx, contextOff=%u",
				tempStatus,
				masterConHandle,
				contextOff);
		}

	} /* while */

	return(metaStatus);
}

/******************************************************************************
*
* truncateIndMitMblockByPacket -- call to MIT to truncate the index table if necessary
*
*
* INPUTS
*		masterConHandle		the record master context
*		lastPacketNum		The packet at which the truncate should start

* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*
*
******************************************************************************/
static META_STATUS truncateIndMitMblockByPacket( META_CONTEXT		masterConHandle,
												 META_CONTEXT		playConHandle,
												 META_PACKET_NUM	lastPacketNum)
{
	META_DEBUG_DEFINE_FUNC("truncateIndMitMblockByPacket");

	META_STATUS				metaStatus;
	META_MIT_INDEX_MBLOCK	truncateMblock;
	META_MIT_INDEX_MBLOCK	lastMblock;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = META_SUCCESS;
	/*
		If we get here via openAppend in Darwin, then lastPacketNum is
		passed as INVALID.  If this is the case, we don't want to do
		anything here.
	*/

	if(!(MetaUtlTestInvalidUI64(&lastPacketNum)))
	{

		metaStatus = MetaMitGetIndexMblockByPacket(playConHandle, lastPacketNum, &truncateMblock);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaMitGetIndMblockByPacket return"
				"metaStatus=%s, playConHandle=0x%lx, lastPacketNum=%s",
				MetaUtlStatusToString(metaStatus),
				playConHandle,
				MetaUtlXi64ToHex(lastPacketNum, hex64Buffer));

		}
		else
		{
			metaStatus = MetaMitGetLastIndexMblockByMaster(masterConHandle,
														 META_MIT_ATTRIBUTE_UNDEFINED,
														 META_MIT_ATTRIBUTE_UNDEFINED,
														 &lastMblock);

			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
					"MetaMitGetLastIndexMblockByMaster return"
					"metaStatus=%u, masterConHandle=0x%lx",
					metaStatus,
					playConHandle);

			}

		}
		if (	(META_SUCCESS == metaStatus)
			&&	(truncateMblock.mblockNum < lastMblock.mblockNum) /*lint !e644 the variable lastMblock was initialized */
		   )
		{
			metaStatus = MetaMitIndexTruncateFromMblock(masterConHandle, (META_MBLOCK_NUM)(truncateMblock.mblockNum + 1U));

			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_3(
					"MetaMitIndexTruncateFromMblock return"
					"metaStatus=%u, masterConHandle=0x%lx, mblockNum=%u",
					metaStatus,
					playConHandle,
					truncateMblock.mblockNum + 1);

			}
		}
	}

	return(metaStatus);
}


/******************************************************************************/
/** @brief Records an absolute index access point entry
 *
 *   This function is called at Record time, whenever an access point is to be
 *   written to the index file. This function is a wrapper function for recordEntry
 *   for other Metadata components (for ex. the I-Frame detection module)
 *
 *   The given time and packet are absolute, the append point is NOT added to
 *   the given values
 *
 *	NOTE: It is assumed this is called with the context semaphore already
 *		   acquired
 *
 *   @param[in] pMasterContext	    master context
 *
 *	 @param[in] entryTime			Time of the Entry, from start of Record or Append
 *
 *	 @param[in] entryOffset			Offset within the Content, from same start
 *
 *	 @param[in] entryType			type of Entry (if any)
 *
 *	 @param[in] frameLength			length of frame starting at this position;
 *						            	0 if Entry does not mark start of a frame
 *
 *   @return META_SUCCESS if Event processed successfully,
 *						failure status if an error occurred
 *
 */
/******************************************************************************/
META_STATUS recordAbsEntry	(INDEX_MASTER_CONTEXT   *pMasterContext,
									 META_TIME				entryTime,
									 META_PACKET_NUM		entryOffset,
									 META_ENTRY_TYPE		entryType,
									 XULONG					frameLength,
									 META_PTS				pts)
{
	META_STATUS				status;
	META_INDEX_ENTRY		indexEntry;

	/*
	  Generate an Index Entry from the parameters, converting them to be from
	  the start of the initial Recording.
	 */
	XI64Set(&indexEntry.time, &entryTime);
	XI64Set(&indexEntry.offset, &entryOffset);
	indexEntry.type		   = (META_INDEX_TYPE)entryType;
	indexEntry.frameLength = frameLength;
	indexEntry.pts 		   = pts;

	status = recordEntry(pMasterContext, &indexEntry, XFALSE);

	/*
	 Recalculate the targetAccessPoint for the next access point and set the lastRaspEvent.
	 This is done in case the I-Frame detection module decides to have the rasp generate
	 the access points and not perform I-Frame detection.
	 */
	XI64Add(&pMasterContext->targetAccessPoint, &indexEntry.time, &AccessPointInterval);

	/*
		CQUK201363
		This function is currently called only after truncate, which is either after our
		free of the original recording or before run of the append.  We identify the first
		rasp event (in MetaIndexRaspEvent) by lastRaspEvent.time being invalid, and we
		set it to invalid in freeRecordNotify, so that way for append we will know also
		that it is the first rasp event and to store an entry.  The line below was
		overwriting the value so that it was not invalid, and as a result no entry
		was recorded at the append point.
		Thus the line below was removed.
	*/

	/*pMasterContext->lastRaspEvent = indexEntry;*/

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
	META_DEBUG_DEFINE_FUNC("getRecordedEntryTypes");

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
	META_GO(metaStatus == META_SUCCESS);

	if (	((masterConInfo.contextModes & META_RECORD_MODE) == META_RECORD_MODE)
		&&	(pMasterContext->numEntries == 0u))
	{
		META_PRINT_DEBUG_2(	"m.con=0x%lx, p.con=0x%lx. play of active record. no entry was recorded",
							pMasterContext->masterConHandle,
							playConHandle);
		META_GO_IMMEDIATE();
	}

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

		META_GO_ERROR_2(metaStatus == META_SUCCESS,
						"readPlaybackEntry for entry number=%lu failed!, status=%s",
						entryNumber,
						MetaUtlStatusToString(metaStatus));

		*pEntryTypesMask |= indexEntry.type;

		entryNumber++;
	}
	entryNumber--;
META_EXIT_POINT:

	META_PRINT_DEBUG_4(
		"*pEntryTypesMask=0x%lx, entryNumber=%lu, numEntries=%lu, metaStatus=%s",
			*pEntryTypesMask,
			entryNumber,
			pMasterContext->numEntries,
			MetaUtlStatusToString(metaStatus));

	return(metaStatus);
}

#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
META_STATUS convertPtsToTimeAndPacketBackward (
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PACKET_NUM     	startSearchPkt,
					   	XI64					maxSearchTime64,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("convertPtsToTimeAndPacketBackward");

	META_STATUS				metaStatus;
	META_ENTRY				highEntry;
	META_ENTRY				lowEntry;
	META_ENTRY				currentEntry;
	META_ENTRY				entryArray[3];
	META_ENTRY				prevEntry;
	META_ENTRY				tempEntry;
	META_INDEX_ENTRY		firstAvailEntry;
	META_INDEX_TYPE         indexType;
	unsigned int 			numEntriesReturned;
	META_TIME				timeLimit;
	XBOOL					ptsFound;
	XI64					outTime;
	XI64					outPacketNum;
	META_PACKET_NUM			currEntryPacket;
	META_PACKET_NUM			startSearchPacketMinusOne;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	ptsFound = XFALSE;
	/*	Check if startSearchPkt is equal / smaller than firstAvailEntry
		and handle such cases	*/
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
					META_PRINT_WARN_0("reached 1st entry - no match found");
					META_PRINT_WARN_4("firstAvailEntry type=%d pkt=%s time=%s pts=%s",
									  firstAvailEntry.type,
									  MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
									  MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
									  MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
					META_PRINT_WARN_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
									  MetaUtlXi64ToHex(*pPts, hex64Buffer),
									  MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));

					metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
				}
			}
			else
			{
				META_PRINT_ERROR_2(
							"startSearchPkt=%s < firstAvailEnt=%s!!",
							MetaUtlXi64ToHex(startSearchPkt, hex64Buffer),
							MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer2));

				metaStatus = META_FAILURE;
			}
		}
	}
	else
	{
		META_PRINT_ERROR_0("couldn't get 1st entry, can't search backward");
		metaStatus = META_FAILURE;
	}

	if (    (metaStatus == META_SUCCESS)
		&&	(ptsFound == XFALSE)
		)
	{
		/*
			Get the entry of startSearchPkt.  If there is not an exact entry,
			get the closest one with a higher packet number.
		*/
		XI64Sub(&startSearchPacketMinusOne, &startSearchPkt, &One64);

		/*	Workaround (MSCQ702783)we ask for the next 3 PTS entries instead of 1:
			in case we need to convert a PTS between the last
			injection point and last saved PTS, we will start the search from 3 entries forward.
			Possible correct handling:
				MS informs MDI of which point in file to search, not last injection point */
		metaStatus = MetaIndexGetNextEntries(
							playConHandle,
							startSearchPacketMinusOne,
							3U,
							META_ENTRY_TYPE_PTS,	/*	Although today PTSs are only on iframe,
														in the future they might be saved separately,
														and maybe not every iframe will have a PTS */
							entryArray,
							&numEntriesReturned);

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_1( "MetaIndexGetNextEntries returned status = %d",
						  metaStatus);
		}
		else if (numEntriesReturned == 0U)
		{
			metaStatus = MetaIndexGetPreviousEntries(
								playConHandle,
								startSearchPacketMinusOne,
								1U, /* get one entry */
								META_ENTRY_TYPE_PTS,
								&currentEntry,
								&numEntriesReturned);

			if (metaStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
					"MetaIndexConvertPtsToTimeAndPacket: "
					"MetaIndexGetPreviousEntries returned status = %d",
					metaStatus);
			}
			else if (numEntriesReturned == 0U)
			{
				META_PRINT_ERROR_0(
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
			currentEntry = entryArray[numEntriesReturned-1U];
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
					XI64Sub(&currEntryPacket, &currentEntry.packetNum, &One64);

					metaStatus = MetaIndexGetPreviousEntries(
									playConHandle,
									currEntryPacket,
									1U, /* get one entry */
									META_ENTRY_TYPE_PTS,
									&prevEntry,
									&numEntriesReturned);
					if (metaStatus != META_SUCCESS)
					{
						META_PRINT_ERROR_1( "MetaIndexGetPreviousEntries returned status = %d",
									  metaStatus);
					}
					else if (numEntriesReturned == 0U)
					{
						/*
					 		If no entries were returned, it means that all the PTSs starting from
					 		startSearchPkt were lower than *pPts, so we are unable to do the convert.
						*/
						META_PRINT_WARN_0("MetaIndexGetPreviousEntries returned 0 entries");
						META_PRINT_WARN_0("Started search from entry: ");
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
							META_PRINT_WARN_0("reached 1st entry - no match found");
							META_PRINT_WARN_4("firstAvailEntry type=%d pkt=%s time=%s pts=%s",
											  firstAvailEntry.type,
											  MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
											  MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
											  MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
							META_PRINT_WARN_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
											  MetaUtlXi64ToHex(*pPts, hex64Buffer),
											  MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
							META_PRINT_WARN_0("Started search from entry: ");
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
				META_PRINT_WARN_0("maxSearchTime has passed and no matching entry has been found. ");
				META_PRINT_WARN_0("Started search from entry: ");
				printEntry(&tempEntry, META_MESSAGE_WARN);
				META_PRINT_WARN_0("currentEntry: ");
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
				XI64Sub(&currEntryPacket, &currentEntry.packetNum, &One64);

				metaStatus = MetaIndexGetPreviousEntries(
								playConHandle,
								currEntryPacket,
								1U, /* get one entry */
								META_ENTRY_TYPE_PTS,
								&prevEntry,
								&numEntriesReturned);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1( "MetaIndexGetPreviousEntries returned status = %d",
								  metaStatus);
				}
				else if (numEntriesReturned == 0U)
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
						META_PRINT_WARN_0( "MetaIndexGetPreviousEntries returned 0 entries");
						META_PRINT_WARN_0("Started search from entry: ");
						printEntry(&tempEntry, META_MESSAGE_WARN);

						metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
					}
				}
				else
				{
                    if (XI64GR(&prevEntry.packetNum, &currentEntry.packetNum))
					{
						META_PRINT_ERROR_3("[p.con=0x%lx] request packet=%s, requested pTPts=%s, currentEntry, prevEntry",
							playConHandle,
							MetaUtlXi64ToHex(currEntryPacket, hex64Buffer2),
							MetaUtlXi64ToHex(*pPts, hex64Buffer));

				        printEntry(&currentEntry, META_MESSAGE_ERROR);
				        printEntry(&prevEntry, META_MESSAGE_ERROR);
					}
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
						META_PRINT_WARN_0("reached 1st entry - no match found");
						META_PRINT_WARN_4("firstAvailEntry type=%d pkt=%s time=%s pts=%s",
										  firstAvailEntry.type,
										  MetaUtlXi64ToHex(firstAvailEntry.offset, hex64Buffer),
										  MetaUtlXi64ToHex(firstAvailEntry.time, hex64Buffer2),
										  MetaUtlXi64ToHex(firstAvailEntry.pts, hex64Buffer3));
						META_PRINT_WARN_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
											  MetaUtlXi64ToHex(*pPts, hex64Buffer),
										  MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
						META_PRINT_WARN_0("Started search from entry: ");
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
			META_PRINT_WARN_0("maxSearchTime has passed and no matching entry has been found. ");
			META_PRINT_WARN_0("Started search from entry: ");
			printEntry(&tempEntry, META_MESSAGE_WARN);
			META_PRINT_WARN_0("currentEntry: ");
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
					META_PRINT_ERROR_0( "lowEntry.pts >= highEntry.pts");
					META_PRINT_ERROR_0( "LowEntry:");
					printEntry(&lowEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_0( "HighEntry:");
					printEntry(&highEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
									MetaUtlXi64ToHex(*pPts, hex64Buffer),
									MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
					META_PRINT_ERROR_0("Started search from entry: ");
					printEntry(&tempEntry, META_MESSAGE_ERROR);

					metaStatus = META_FAILURE;
				}
				else
				{
				/* do interpolation */
					if (pOutPacketNumber != NULL)
					{
						metaStatus = MetaIndexGetInterpolation(
										lowEntry.pts,
									   	highEntry.pts,
									   	*pPts,
									   	lowEntry.packetNum,
									   	highEntry.packetNum,
									   	&outPacketNum);
						if (metaStatus != META_SUCCESS)
						{
							META_PRINT_ERROR_1( "MetaIndexGetInterpolation for pkt failed with status %d", metaStatus);
							META_PRINT_ERROR_0( "LowEntry:");
							printEntry(&lowEntry, META_MESSAGE_ERROR);
							META_PRINT_ERROR_0( "HighEntry:");
							printEntry(&highEntry, META_MESSAGE_ERROR);
							META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
											MetaUtlXi64ToHex(*pPts, hex64Buffer),
											MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
							META_PRINT_ERROR_0("Started search from entry: ");
							printEntry(&tempEntry, META_MESSAGE_ERROR);
						}
					}
					if (metaStatus == META_SUCCESS)
					{
						if (pOutTime != NULL)
						{
							metaStatus = MetaIndexGetInterpolation(
										lowEntry.pts,
									   	highEntry.pts,
									   	*pPts,
									   	lowEntry.time,
									   	highEntry.time,
									   	&outTime);
							if (metaStatus != META_SUCCESS)
							{
								META_PRINT_ERROR_1( "MetaIndexGetInterpolation for time failed with status %d", metaStatus);
								META_PRINT_ERROR_0( "LowEntry:");
								printEntry(&lowEntry, META_MESSAGE_ERROR);
								META_PRINT_ERROR_0( "HighEntry:");
								printEntry(&highEntry, META_MESSAGE_ERROR);
								META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
												MetaUtlXi64ToHex(*pPts, hex64Buffer),
												MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
								META_PRINT_ERROR_0("Started search from entry: ");
								printEntry(&tempEntry, META_MESSAGE_ERROR);

							}
						}
					}
				}
			}
		}
	}

	if (ptsFound == XTRUE)
	{
		/* The desired packet/time is in the highEntry */
		outTime = highEntry.time;
		outPacketNum = highEntry.packetNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_2("time=%s, packetNumber=%s",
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
	else if(metaStatus == META_FAILURE)
	{
		META_PRINT_ERROR_5("returned status %d, con=0x%lx, Original request was to convert "
							"*pPts=%s, startSearchPkt=%s, maxSearchTime=%s",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(*pPts, hex64Buffer),
							MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
							MetaUtlXi64ToHex(maxSearchTime64, hex64Buffer3));
		META_PRINT_ERROR_0("Started search from entry: ");
		printEntry(&tempEntry, META_MESSAGE_ERROR);
	}
	else
	{
		META_PRINT_WARN_5("returned status %d, con=0x%lx, *pPts=%s, "
						  "startSearchPkt=%s, maxSearchTime=%s",
						  metaStatus,
						  playConHandle,
						  MetaUtlXi64ToHex(*pPts, hex64Buffer),
						  MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
						  MetaUtlXi64ToHex(maxSearchTime64, hex64Buffer3));
	}
	return(metaStatus);
}
#endif

#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
META_STATUS convertPtsToTimeAndPacketForward(
						META_CONTEXT        	playConHandle,
					   	META_PTS               	*pPts,
					   	META_PACKET_NUM     	startSearchPkt,
					   	XI64					maxSearchTime64,
					   	META_TIME          		*pOutTime,
					   	META_PACKET_NUM    		*pOutPacketNumber)
{
	META_DEBUG_DEFINE_FUNC("convertPtsToTimeAndPacketForward");

	META_STATUS				metaStatus;
	META_ENTRY				lowEntry;
	META_ENTRY				highEntry;
	META_ENTRY				currentEntry;
	META_ENTRY				nextEntry;
	META_ENTRY				startSearchEntry;
	unsigned int 			numEntriesReturned;
	META_TIME				timeLimit;
	XBOOL					ptsFound;
	XI64					outTime;
	XI64					outPacketNum;
	META_PACKET_NUM			currEntryPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	ptsFound = XFALSE;

	/* 	Get the entry of startSearchPkt.  If there is not an exact entry,
		get the closest one with a lowest packet number. */
	metaStatus = MetaIndexGetPreviousEntries(
						playConHandle,
						startSearchPkt,
						1U, /*request count*/
						META_ENTRY_TYPE_PTS,
						&currentEntry,
						&numEntriesReturned);
	META_GO_ERROR_1(metaStatus == META_SUCCESS,
					"MetaIndexGetPreviousEntries returned status = %d",
					metaStatus);

	if (numEntriesReturned == 0U)
	{
		metaStatus = MetaIndexGetNextEntries(
							playConHandle,
							startSearchPkt,
							1U, /* get one entry */
							META_ENTRY_TYPE_PTS,
							&currentEntry,
							&numEntriesReturned);

		META_GO_ERROR_1(metaStatus == META_SUCCESS,
						"MetaIndexGetNextEntries returned status = %d",
						metaStatus);

		META_GO_SET_ERROR_0(numEntriesReturned != 0U, metaStatus, META_FAILURE,	"NO PTS entries were found");
	}

	startSearchEntry = currentEntry;	/* For printing this value in case of PTS not found */

	/*	currentEntry now has the first PTS entry with pkt number <= startSearchPkt (no any entry before startSearchPkt, currentEntry > startSearchPkt).
		go thru one by one to get the highst entry with a PTS lower than *pPts
		while making sure not to pass maxSearchTime.

		This loop made to jump over non relevant values that exist in the file due to discontinuity or wrap around

 		This is not exactly accurate, since we are adding
		maxSearchTime64 from the higher entry, and not
		from the requested point.
		We will ignore this for now, since the maximum difference
		is the difference between two entries, and since we have
		entries on iframes, the maximum "mistake" is GOP size
		(assumed to be 500 milli).  If we have maxSearchTime less
		than 500 milli, this may return "not found" when really
		it should have been found.

		Even if timeLimit will be a negative value - we will not
		pass EOF. The call to MetaIndexGetNextEntries
		will return 0 entries and we'll change the status
		to META_FAILURE, which will result in existing the
		while loop	*/
	XI64Add(&timeLimit, &currentEntry.time, &maxSearchTime64);

	/*	if the PTS of currentEntry is HIGHER than *pPts, go thru the next entries
		one by one until we get to an entry that has a pts lower than *pPts, while
		making sure not to pass maxSearchTime and the EOF.
		Note that such a situation (where there are lower PTSs after higher PTSs) can
		be caused by PTS discontinuity or PTS wrap around.	*/
	while ( 	(metaStatus == META_SUCCESS)
			&&	(XI64GE(&timeLimit, &currentEntry.time))	/* we haven't exceeded maxSearchTime  */
			&&	(XI64GR(&currentEntry.pts, pPts))			/* currentEntry has a PTS > pPts */
		  )
	{
		XI64Add(&currEntryPacket, &currentEntry.packetNum, &One64);

		metaStatus = MetaIndexGetNextEntries(
						playConHandle,
						currEntryPacket,
						1U, /* get one entry */
						META_ENTRY_TYPE_PTS,
						&nextEntry,
						&numEntriesReturned);

		META_GO_ERROR_1(metaStatus == META_SUCCESS,
						"MetaIndexGetNextEntries returned status = %d",
						metaStatus);

		if (numEntriesReturned == 0U)
		{
			/*
		 		If no entries were returned, it means that all the PTSs starting from
		 		startSearchPkt were lower than *pPts, so we are unable to do the convert.
			*/
			META_PRINT_WARN_0("MetaIndexGetNextEntries returned 0 entries");
			META_PRINT_WARN_0("Started search from entry: ");
			printEntry(&startSearchEntry, META_MESSAGE_WARN);

			metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;

			META_GO_IMMEDIATE();
		}
		else
		{
			currentEntry = nextEntry;
		}
	}

	if (XI64GR(&currentEntry.time, &timeLimit))
	{
		/* We have passed the maxSearchTime and haven't found an entry */
		META_PRINT_WARN_0("maxSearchTime has passed and no matching entry has been found. ");
		META_PRINT_WARN_0("Started search from entry: ");
		printEntry(&startSearchEntry, META_MESSAGE_WARN);
		META_PRINT_WARN_0("currentEntry: ");
		printEntry(&currentEntry, META_MESSAGE_WARN);

		metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
		META_GO_IMMEDIATE();
	}

	/*	If the above while loop was exited with a successful status, that means that
		currentEntry now has a PTS lower than or equal to pPts. */
	lowEntry = currentEntry;

	if (XI64Equal(&lowEntry.pts, pPts))
	{
		/* lowEntry is an entry with the exact PTS that we are looking for */
		ptsFound = XTRUE;
	}

	/*	At this point, lowEntry has a PTS lower than *pPTS.
		Go thru to get the higest entry that has a PTS that is still lower than pPts.
	*/
	while (		(XI64GE(&timeLimit, &currentEntry.time))	 /* we haven't exceeded maxSearchTime  */
			&&	(XI64GR(pPts, &currentEntry.pts))			/* currentEntry has a PTS < pPts 			*/
			&& 	(ptsFound == XFALSE)						/* the exact PTS has not been found 		*/
		  )
	{
		XI64Add(&currEntryPacket, &currentEntry.packetNum, &One64);

		metaStatus = MetaIndexGetNextEntries(
						playConHandle,
						currEntryPacket,
						1U, /* get one entry */
						META_ENTRY_TYPE_PTS,
						&nextEntry,
						&numEntriesReturned);

		META_GO_ERROR_1(metaStatus==META_SUCCESS,
						"MetaIndexGetNextEntries returned status = %d",
						metaStatus);

		if (numEntriesReturned == 0U)
		{
			/*	If no entries were returned, first check if currentEntry is
				the entry we were looking for - it can be in case the last
				entry is the one with the matching PTS and there are no next entries
				so we'll get zero numEntriesReturned.
				else
				it means that all the higher PTSs
				have been too high, so we are unable to do the convert.
			*/
			if (XI64Equal(&currentEntry.pts, pPts))
			{
				ptsFound = XTRUE;
				lowEntry = currentEntry;
			}
			else
			{
				META_PRINT_WARN_0( "MetaIndexGetNextEntries returned 0 entries");
				META_PRINT_WARN_0("Started search from entry: ");
				printEntry(&startSearchEntry, META_MESSAGE_WARN);

				metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
				META_GO_IMMEDIATE();
			}
		}
		else
		{
			lowEntry = currentEntry;  /* keep the entry with the highest PTS that is still lower than *pPts */
			currentEntry = nextEntry;
		}
	}

	/*
		If we exited the above loop because we passed the time
		limit, if currentEntry.pts is lower than pPts, then
		we didn't find an entry should return FAILURE.

		Otherwise  lowEntry < pPts <= currentEntry.
		we want currentEntry for interpolation, even currentEntry
		is beyond the time limit.  This will ensure that if
		pPts was in the time limit, we will return the
		proper value.  We may additionally return values (instead
		of FAILURE) for conversions a little beyond the
		time limit, but we assume that the caller would prefer
		to get the value of such interpolations of edge cases
		instead of getting FAILURE.
	*/
	if (	(ptsFound == XFALSE)
		&&	(XI64GR(&currentEntry.time, &timeLimit))
		&&	(XI64GR(pPts, &currentEntry.pts))
		)
	{
		/* We have passed the maxSearchTime and haven't found an entry */
		META_PRINT_WARN_0("maxSearchTime has passed and no matching entry has been found. ");
		META_PRINT_WARN_0("Started search from entry: ");
		printEntry(&startSearchEntry, META_MESSAGE_WARN);
		META_PRINT_WARN_0("currentEntry: ");
		printEntry(&currentEntry, META_MESSAGE_WARN);

		metaStatus = META_FAIL_INDEX_ENTRY_NOT_FOUND;
		META_GO_IMMEDIATE();
	}

	/* lowEntry < pPts <= currentEntry */
	if (ptsFound == XFALSE)
	{
		if (XI64Equal(&currentEntry.pts, pPts))
		{
			/*	currentEntry is an entry with the exact PTS that we are looking for,
				saveing it at low entry, since usually lowEntry contain the match */

			lowEntry = currentEntry;
			ptsFound = XTRUE;
		}

		if (ptsFound == XFALSE)
		{
			/*	lowEntry < pPts < currentEntry,
				need to do interpolation between lowEntry	and highEntry */
			highEntry = currentEntry;

			/* Sanity check before interpolation, We don't expect this ever to really happen */
			if (XI64GE(&lowEntry.pts, &highEntry.pts))
			{
				/* For some reason the algorithm didn't work - HELP!!! */
				META_PRINT_ERROR_0( "highEntry.pts <= lowEntry.pts");
				META_PRINT_ERROR_0( "highEntry:");
				printEntry(&highEntry, META_MESSAGE_ERROR);
				META_PRINT_ERROR_0( "lowEntry:");
				printEntry(&lowEntry, META_MESSAGE_ERROR);
				META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
								MetaUtlXi64ToHex(*pPts, hex64Buffer),
								MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
				META_PRINT_ERROR_0("Started search from entry: ");
				printEntry(&startSearchEntry, META_MESSAGE_ERROR);

				metaStatus = META_FAILURE;
				META_GO_IMMEDIATE();
			}

			if (pOutPacketNumber != NULL)
			{
				metaStatus = MetaIndexGetInterpolation(
							   	lowEntry.pts,
								highEntry.pts,
							   	*pPts,
							   	lowEntry.packetNum,
								highEntry.packetNum,
							   	&outPacketNum);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1( "MetaIndexGetInterpolation for pkt failed with status %d", metaStatus);
					META_PRINT_ERROR_0( "highEntry:");
					printEntry(&highEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_0( "lowEntry:");
					printEntry(&lowEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
									MetaUtlXi64ToHex(*pPts, hex64Buffer),
									MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
					META_PRINT_ERROR_0("Started search from entry: ");
					printEntry(&startSearchEntry, META_MESSAGE_ERROR);
					META_GO_IMMEDIATE();
				}
			}

			if (pOutTime != NULL)
			{
				metaStatus = MetaIndexGetInterpolation(
						   	lowEntry.pts,
							highEntry.pts,
						   	*pPts,
						   	lowEntry.time,
							highEntry.time,
						   	&outTime);
				if (metaStatus != META_SUCCESS)
				{
					META_PRINT_ERROR_1( "MetaIndexGetInterpolation for time failed with status %d", metaStatus);
					META_PRINT_ERROR_0( "highEntry:");
					printEntry(&highEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_0( "lowEntry:");
					printEntry(&lowEntry, META_MESSAGE_ERROR);
					META_PRINT_ERROR_2("Original request was to convert *pPts=%s, startSearchPkt=%s",
									MetaUtlXi64ToHex(*pPts, hex64Buffer),
									MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2));
					META_PRINT_ERROR_0("Started search from entry: ");
					printEntry(&startSearchEntry, META_MESSAGE_ERROR);
					META_GO_IMMEDIATE();
				}
			}
		}
	}

	if (ptsFound == XTRUE)
	{
		/* The desired packet/time is in the lowEntry */
		outTime = lowEntry.time;
		outPacketNum = lowEntry.packetNum;
	}

META_EXIT_POINT:
	if (metaStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_2("time=%s, packetNumber=%s",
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
	else if(metaStatus == META_FAILURE)
	{
		META_PRINT_ERROR_5("returned status %d, con=0x%lx, Original request was to convert "
							"*pPts=%s, startSearchPkt=%s, maxSearchTime=%s",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(*pPts, hex64Buffer),
							MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
							MetaUtlXi64ToHex(maxSearchTime64, hex64Buffer3));
		META_PRINT_ERROR_0("Started search from entry: ");
		printEntry(&startSearchEntry, META_MESSAGE_ERROR);
	}
	else
	{
		META_PRINT_WARN_5("returned status %d, con=0x%lx, *pPts=%s, "
						  "startSearchPkt=%s, maxSearchTime=%s",
						  metaStatus,
						  playConHandle,
						  MetaUtlXi64ToHex(*pPts, hex64Buffer),
						  MetaUtlXi64ToHex(startSearchPkt, hex64Buffer2),
						  MetaUtlXi64ToHex(maxSearchTime64, hex64Buffer3));
	}

	return(metaStatus);
}
#endif
/******************************************************************************/
/** @brief prints an entry
 *
 *   This function prints an entry
 *
 *   @param[in] pEntryToPrint	    pointer to the entry to print tart of a frame
 *
 *   @return
 */
/******************************************************************************/
void printEntry(META_ENTRY			*pEntryToPrint,
				META_MESSAGE_LEVEL	msgLevel)
{
	META_DEBUG_DEFINE_FUNC("printEntry");

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	switch (msgLevel)
	{
		case META_MESSAGE_WARN:
			META_PRINT_WARN_5( "Pkt=%s, Time=%s, PTS=%s, type=0x%x, len=%lu.",
				MetaUtlXi64ToHex(pEntryToPrint->packetNum, hex64Buffer),
				MetaUtlXi64ToHex(pEntryToPrint->time, hex64Buffer2),
				MetaUtlXi64ToHex(pEntryToPrint->pts,hex64Buffer3),
				pEntryToPrint->type,
				pEntryToPrint->frameLength);
			break;
		case META_MESSAGE_ERROR:
			META_PRINT_ERROR_5( "Pkt=%s, Time=%s, PTS=%s, type=0x%x, len=%lu.",
				MetaUtlXi64ToHex(pEntryToPrint->packetNum, hex64Buffer),
				MetaUtlXi64ToHex(pEntryToPrint->time, hex64Buffer2),
				MetaUtlXi64ToHex(pEntryToPrint->pts,hex64Buffer3),
				pEntryToPrint->type,
				pEntryToPrint->frameLength);
			break;
		case META_MESSAGE_DEBUG:
			META_PRINT_DEBUG_5( "Pkt=%s, Time=%s, PTS=%s, type=0x%x, len=%lu.",
				MetaUtlXi64ToHex(pEntryToPrint->packetNum, hex64Buffer),
				MetaUtlXi64ToHex(pEntryToPrint->time, hex64Buffer2),
				MetaUtlXi64ToHex(pEntryToPrint->pts,hex64Buffer3),
				pEntryToPrint->type,
				pEntryToPrint->frameLength);
			break;
		case META_MESSAGE_FATAL:
			META_PRINT_FATAL_5( "Pkt=%s, Time=%s, PTS=%s, type=0x%x, len=%lu.",
				MetaUtlXi64ToHex(pEntryToPrint->packetNum, hex64Buffer),
				MetaUtlXi64ToHex(pEntryToPrint->time, hex64Buffer2),
				MetaUtlXi64ToHex(pEntryToPrint->pts,hex64Buffer3),
				pEntryToPrint->type,
				pEntryToPrint->frameLength);
			break;
		default:
			META_PRINT_ERROR_1( "Wrong msgLevel=%d, can't print the index entry", msgLevel);
			break;
	}

}

/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaIndexPlayContextStat	(META_CONTEXT		playConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexPlayContextStat");

	META_STATUS				status;
	PLAY_CONTEXT_INFO		playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_DEBUG_2( "Index: P.Con 0x%lx, M.Con 0x%lx.",
				  playConHandle,
				  playConInfo.masterConHandle);

	return(MetaIndexRecordContextStat(playConInfo.masterConHandle, fullStat));
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaIndexRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaIndexRecordContextStat");

	META_STATUS				status;
	INDEX_MASTER_CONTEXT   *pMasterContext;
	MASTER_CONTEXT_INFO	    masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	META_PRINT_DEBUG_1( "%s", helloString);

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
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	META_PRINT_DEBUG_4( "Index: M.Con %lu, Version %u, %lu ents, offset %s.",
				  masterConHandle,
				  pMasterContext->descVersion,
				  pMasterContext->numEntries,
				  MetaUtlXi64ToHex(pMasterContext->firstEntryOff, hex64Buffer));
	META_PRINT_DEBUG_2( "       initial Record time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->recordInitial.offset, hex64Buffer2));
	META_PRINT_DEBUG_2( "       last Record    time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRecordEnt.offset, hex64Buffer2));
	META_PRINT_DEBUG_2( "       last Event     time=%s, packet=%s",
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->lastRaspEvent.offset, hex64Buffer2));
	META_PRINT_DEBUG_1( "       target Event   time=%s",
				  MetaUtlXi64ToHex(pMasterContext->targetAccessPoint, hex64Buffer));
	META_PRINT_DEBUG_2( "       Desc MSB off %s; last Cut at %s",
				  MetaUtlXi64ToHex(pMasterContext->descMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
	META_PRINT_DEBUG_1( "       Index Time Base = %s",
				  MetaUtlXi64ToHex(pMasterContext->indexTimeBase, hex64Buffer));
	META_PRINT_DEBUG_3( "       First Available %lu: time=%s, packet=%s",
				  pMasterContext->firstAvailEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstAvailEnt.indexEntry.offset, hex64Buffer2));
	META_PRINT_DEBUG_3( "       First Post-Cut  %lu: time=%s, packet=%s",
				  pMasterContext->firstPostCutEnt.entryNumber,
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.time, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->firstPostCutEnt.indexEntry.offset, hex64Buffer2));
	META_PRINT_DEBUG_1( "       Minimal Play Context Con %lu",
				  masterConInfo.playConHandle);

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}
#endif



