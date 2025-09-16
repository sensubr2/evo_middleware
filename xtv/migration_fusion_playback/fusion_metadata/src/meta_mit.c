/******************************************************************************
 *
 * meta_mit.c -- Meta MBlock Indexing Table source file
 *
 * This file contains the source code that implements the Meta Manager's MBlock
 * Indexing facility.
 *
 *  RONNI - TBD - check if these comments below are true!
 *** Many functions within this module contain "critical sections" of code,
 *** which are executed under the protection of the Context Semaphore.  This
 *** Semaphore is acquired by the call to function metaMitGetMasterContext/metaMitGetPlayContext,
 *** and any subsequent return must be done via a call to releaseContext to release it.
 ***
 *** Moreover, none of the global functions in this module may be called from a
 *** function which itself has acquired the Context Semaphore!  Such a call
 *** would result in a system deadlock.
 *
 * Copyright (C) 2008 NDS.  All rights reserved.
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_mit.c"
static const char *helloString		= FILE_NAME;
#endif


/* TBD - check which include files are needed */
#include "meta_mit.h"
#include "meta_buf.h"
#include "meta_var.h"
#include "meta_params.h"
#include "meta_mem.h"

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_MIT_FILE_ID, "META_MIT");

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

#define MAX_MBLOCK_TIME_MINUTES           71582U  /* mblock size in minutes
												      must be less than 71582 minutes,
												      so that the convert to milli will
												      fit into 32 bit variable */
/*#define GET_NEXT_PREV_MOVE_CURRENT*/


/******************** GENERAL DEFINITIONS ************************************/

#define DESCRIPTORS_VER			1U	/* current MBlock Indexing Structures Version */
#define SEARCH_DIRECTION_FORWARD	1U
#define SEARCH_DIRECTION_BACKWARD	2U
#define END_OF_SEARCH(curIndex, endSearch, direction) 						\
						(	(	((direction) == SEARCH_DIRECTION_FORWARD)		\
						 	 &&	((curIndex) > (endSearch)))						\
						 ||(	((direction) == SEARCH_DIRECTION_BACKWARD)	\
						 	 &&	((curIndex) < (endSearch))))

#define CHECK_POSITIVE(mBlockAttr, posAttr)	\
						(((mBlockAttr) & (posAttr)) == (posAttr))

#define CHECK_NEGATIVE(mBlockAttr, negaAttr)	\
						(((mBlockAttr) & (negaAttr)) == 0U)

#define FIRST_MBLOCK_NUMBER			1U
#define LAST_MBLOCK_NUMBER			0xFFFFU


#define MBLOCK_NUM_BASE_OFFSET(x)	((x)-FIRST_MBLOCK_NUMBER)

#define DEFAULT_MBLOCK_DURATION		50U


/*
  Define the MIT_MASTER_CONTEXT fields that may be present in an MIT File that
  we read, and a type to contain its MSB header.
 */
#define 	FIELD_CONTEXT_VERSION 				(STRUCT_FIELD_INT_BASE)
#define 	FIELD_CONTEXT_INDEX_MBLOCK_LEN		(STRUCT_FIELD_INT_BASE+1U)
#define 	FIELD_CONTEXT_ASSIGN_MBLOCK_LEN 	(STRUCT_FIELD_INT_BASE+2U)
#define 	FIELD_CONTEXT_CON_MSB_OFF			(STRUCT_FIELD_INT_BASE+3U)
#define 	FIELD_CONTEXT_DESC_LEN 				(STRUCT_FIELD_INT_BASE+4U)
#define 	FIELD_CONTEXT_INDEX_FIRST_NON_GCED	(STRUCT_FIELD_INT_BASE+5U)
#define 	FIELD_CONTEXT_ASSIGN_FIRST_NON_GCED	(STRUCT_FIELD_INT_BASE+6U)


#define 	FIELD_CONTEXT_INDEX_MBLOCK_HEAD 	(STRUCT_FIELD_VAR_BASE)
#define 	FIELD_CONTEXT_ASSIGN_MBLOCK_HEAD	(STRUCT_FIELD_VAR_BASE+1U)



/******************** VARIABLES  *********************************************/
static XULONG MitMblockTimeMinutes = 0U;



/******************** TYPE DEFINITIONS ***************************************/

/*
  Define the META_MIT_INDEX_MBLOCK fields that may be present in a Mit
  Index File that we read, and a type to contain its MSB header.
 */
#define	FIELD_INDEX_MBLOCK_NUM						(STRUCT_FIELD_INT_BASE)
#define	FIELD_INDEX_MBLOCK_FIRST_INDEX_ENTRY		(STRUCT_FIELD_INT_BASE+1U)
#define	FIELD_INDEX_MBLOCK_FIRST_INDEX_PACKET		(STRUCT_FIELD_INT_BASE+2U)
#define	FIELD_INDEX_MBLOCK_FIRST_INDEX_TIME			(STRUCT_FIELD_INT_BASE+3U)
#define	FIELD_INDEX_MBLOCK_ATTRIBUTES				(STRUCT_FIELD_INT_BASE+4U)
#define	FIELD_INDEX_MBLOCK_NUM_INDEX_ENTRIES		(STRUCT_FIELD_INT_BASE+5U)
#define	FIELD_INDEX_MBLOCK_LAST_INDEX_PACKET_DELTA	(STRUCT_FIELD_INT_BASE+6U)
#define	FIELD_INDEX_MBLOCK_LAST_INDEX_TIME_DELTA	(STRUCT_FIELD_INT_BASE+7U)


/*
  Define the META_MIT_ASSIGN_MBLOCK fields that may be present in a
  Mit Assigments File that we read, and a type to contain its MSB header.
 */
#define		FIELD_ASSIGN_MBLOCK_NUM						(STRUCT_FIELD_INT_BASE)
#define		FIELD_ASSIGN_MBLOCK_FIRST_ASSIGN			(STRUCT_FIELD_INT_BASE+1U)
#define		FIELD_ASSIGN_MBLOCK_NUM_ASSIGNS				(STRUCT_FIELD_INT_BASE+2U)
#define		FIELD_ASSIGN_MBLOCK_REFRESH_PACKET_NUM		(STRUCT_FIELD_INT_BASE+3U)
#define		FIELD_ASSIGN_MBLOCK_ATTRIBUTES				(STRUCT_FIELD_INT_BASE+4U)
#define		FIELD_ASSIGN_MBLOCK_FIRST_VALUE_OFFSET		(STRUCT_FIELD_INT_BASE+5U)
#define		FIELD_ASSIGN_MBLOCK_LAST_VALUE_OFFSET_DELTA	(STRUCT_FIELD_INT_BASE+6U)


typedef XUCHAR				MBLOCK_MSB_HEAD[32];

typedef struct _MIT_MASTER_CONTEXT
{
	META_CONTEXT			masterConHandle;
	/* The following are stored in the descriptor file */
	unsigned int			descVersion;					/* MIT Structures Version					*/
	unsigned int			indexMblockMsbLen;				/* bytes in MSB Entry of Index MIT			*/
	unsigned int			assignMblockMsbLen;				/* bytes in MSB Entry of Assignments MIT		*/
	MBLOCK_MSB_HEAD			indexMblockMsbHead;				/* Header for Index Mblcok MSB Entries		*/
	MBLOCK_MSB_HEAD			assignMblockMsbHead;			/* Header for AssignmentsMblock MSB Entries	*/
	META_FILE_OFF			contextMsbOff;					/* offset of Descriptor MSB					*/
	unsigned int			contextMsbLen;					/* bytes in MSB Context 					*/
	META_MBLOCK_NUM			firstIndexNonGcedMblockNum;		/* first non GCED index mblock num			*/
	META_MBLOCK_NUM			firstAssignNonGcedMblockNum;	/* first non GCED assign mblock num			*/

	/* The following are not stored in the descriptor file */
	XBOOL					bLoadCache;
	XBOOL					bMitMstrDescUpdated;
	META_MBLOCK_NUM			indexFirstMblockNum;	/* first index block num					*/	/*TBD*/
	META_MBLOCK_NUM			indexLastMblockNum;		/* last index block num					*/
	META_MBLOCK_NUM			assignFirstMblockNum;	/* first assignment block num			*/	/*TBD*/
	META_MBLOCK_NUM			assignLastMblockNum;	/* last assignment block num			*/

	META_MIT_INDEX_MBLOCK	currentMitIndexMblock;	/* cache of current index mblock			*/
	META_MIT_INDEX_MBLOCK	prevMitIndexMblock;		/* cache of previous index mblock		*/
	META_MIT_ASSIGN_MBLOCK	currentMitAssignMblock;	/* cache of current assignments mblock	*/
	META_MIT_ASSIGN_MBLOCK	prevMitAssignMblock;	/* cache of previous assignments mblock	*/

	META_MIT_INDEX_MBLOCK	firstIndexNonGcedMblock;	/*first NON GCED index mblock*/
	META_MIT_ASSIGN_MBLOCK	firstAssignNonGcedMblock;	/*first NON GCED assignment mblock*/
} MIT_MASTER_CONTEXT;


typedef struct _MIT_PLAY_CONTEXT
{
	META_CONTEXT			playConHandle;
	META_MIT_INDEX_MBLOCK	currentMitIndexMblock;	/* cache of current index mblock			*/
	META_MIT_INDEX_MBLOCK	prevMitIndexMblock;		/* cache of previous index mblock		*/
	META_MIT_ASSIGN_MBLOCK	currentMitAssignMblock;	/* cache of current assignments mblock	*/
	META_MIT_ASSIGN_MBLOCK	prevMitAssignMblock;	/* cache of previous assignments mblock	*/
} MIT_PLAY_CONTEXT;



typedef XUCHAR				CONTEXT_MSB_HEAD[30];


/******************** LOCAL FUNCTION PROTOTYPES ******************************/
static META_STATUS memoryRequest			(void);

static META_STATUS metaMitReadContextDesc	(
						META_CONTEXT				playConHandle,
						META_FILE_OFF				descFileOffset,
						META_FILE_OFF				descFileEnd,
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_FILE_OFF			   *pDescEndOffset);


static META_STATUS metaMitGetMasterContext	(
						META_CONTEXT				masterConHandle,
						MIT_MASTER_CONTEXT		  **ppMasterContext);


static META_STATUS metaMitGetPlayContext	(
						META_CONTEXT				playConHandle,
						META_CONTEXT				masterConHandle,
						MIT_PLAY_CONTEXT		  **ppPlayContext);


static META_STATUS metaMitGetNewIndexMblockNumber(
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_MBLOCK_NUM			   *pNewMblockNum);


static META_STATUS metaMitGetNewAssignMblockNumber(
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_MBLOCK_NUM			   *pNewMblockNum);



static META_STATUS metaMitComputeIndexMblockExtFields(
						META_MIT_INDEX_MBLOCK	   *pIndexMblock,
						const MIT_MASTER_CONTEXT   *pMasterContext);


static META_STATUS metaMitComputeAssignMblockExtFields(
						META_MIT_ASSIGN_MBLOCK	   *pAssignMblock,
						const MIT_MASTER_CONTEXT   *pMasterContext);


static META_STATUS metaMitSearchForIndexMblock(
						const MIT_MASTER_CONTEXT   *pMasterContext,
						META_CONTEXT				playConHandle,
						META_MIT_ATTRIBUTES			positiveAttributes,
						META_MIT_ATTRIBUTES			negativeAttributes,
						META_MBLOCK_NUM				startMblockNum,
						META_MBLOCK_NUM				endMblockNum,
						XUSHORT						direction,
						META_MIT_INDEX_MBLOCK      *pIndexMblock);


static META_STATUS metaMitSearchForAssignMblock(
						const MIT_MASTER_CONTEXT   *pMasterContext,
						META_CONTEXT				playConHandle,
						META_MIT_ATTRIBUTES			positiveAttributes,
						META_MIT_ATTRIBUTES			negativeAttributes,
						META_MBLOCK_NUM				startMblockNum,
						META_MBLOCK_NUM				endMblockNum,
						XUSHORT						direction,
						META_MIT_ASSIGN_MBLOCK	   *pIndexMblock);


static META_STATUS metaMitWriteAssignMblock (
						const MIT_MASTER_CONTEXT	   *pMasterContext,
						const META_MIT_ASSIGN_MBLOCK   *pAssignMblock,
						XBOOL							bNewEntry);


static META_STATUS metaMitWriteIndexMblock (
						const MIT_MASTER_CONTEXT	   *pMasterContext,
						const META_MIT_INDEX_MBLOCK	   *pIndexMblock,
						XBOOL							bNewEntry);


static META_STATUS metaMitLoadParameters(void);


static META_STATUS metaMitReleaseRecResources(
						META_CONTEXT				masterConHandle,
						const MIT_MASTER_CONTEXT   *pMasterContext,
						const MASTER_CONTEXT_INFO  *pMasterConInfo,
						META_CONTEXT_FILE			fileType);


static void metaMitResetAssignMblock(META_MIT_ASSIGN_MBLOCK *pAssignMblock);


static void metaMitResetIndexMblock(META_MIT_INDEX_MBLOCK *pIndexMblock);


static void metaMitGetAssignMblockFromCache(
				const MIT_PLAY_CONTEXT		   *playContext,
				const MIT_MASTER_CONTEXT	   *pMasterContext,
				META_MBLOCK_NUM					mBlockNum,
				META_MIT_ASSIGN_MBLOCK		   *pAssignMblock);


static void metaMitGetIndexMblockFromCache(
				const MIT_PLAY_CONTEXT		   *playContext,
				const MIT_MASTER_CONTEXT	   *pMasterContext,
				META_MBLOCK_NUM					mBlockNum,
				META_MIT_INDEX_MBLOCK		   *pIndexMblock);


static META_STATUS metaMitUpdateAssignMblockInCache(
 				MIT_MASTER_CONTEXT			   *pMasterContext,
				const META_MIT_ASSIGN_MBLOCK   *pAssignMblock);


static META_STATUS metaMitUpdateIndexMblockInCache(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				const META_MIT_INDEX_MBLOCK	   *pIndexMblock);


static META_STATUS metaMitSetCurrentAssignMblock(
						META_CONTEXT					playConHandle,
						const META_MIT_ASSIGN_MBLOCK   *pAssignCurrMblock);


static META_STATUS metaMitSetCurrentIndexMblock(
						META_CONTEXT					playConHandle,
						const META_MIT_INDEX_MBLOCK	   *pIndexCurrMblock);

static META_STATUS metaMitSetAssignContextEntries(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				META_FILE_OFF					baseOffset,
				META_FILE_OFF					endOffset);


static void metaMitSetIndexContextEntries(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				META_FILE_OFF					baseOffset,
				META_FILE_OFF					endOffset);


static META_STATUS metaMitLoadMstrAssignCurrentPrev(
						MIT_MASTER_CONTEXT			   *pMasterContext);

static META_STATUS metaMitLoadMstrIndexCurrentPrev(
						MIT_MASTER_CONTEXT			   *pMasterContext);

static META_STATUS metaMitResetAssignCache(MIT_MASTER_CONTEXT     *pMasterContext);

static META_STATUS metaMitResetIndexCache(MIT_MASTER_CONTEXT     *pMasterContext);


static void metaMitPrintIndexMblock(const META_MIT_INDEX_MBLOCK  *pMblock);
#ifndef META_NON_DEBUG
static void metaMitPrintIndexMblockHeader(META_CONTEXT conHandle);
static void metaMitPrintIndexMblockData(const META_MIT_INDEX_MBLOCK  *pMblock);
#endif

static void metaMitPrintAssignMblock(const META_MIT_ASSIGN_MBLOCK	*pMblock);
#ifndef META_NON_DEBUG
static void metaMitPrintAssignMblockHeader(META_CONTEXT conHandle);
static void metaMitPrintAssignMblockData(const META_MIT_ASSIGN_MBLOCK  *pMblock);
#endif

/******************** MODULE-LEVEL DATA ***************************************/

static MIT_MASTER_CONTEXT	*MitMasterContext;
static MIT_PLAY_CONTEXT		*MitPlayContext;
static XULONG				*PMaxContexts;

/*
  Define the INDEX_MASTER_CONTEXT fields that we store in an Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		contextFieldDescs[] =
{
	{FIELD_CONTEXT_VERSION,					(XUCHAR)sizeof(MitMasterContext->descVersion),				offsetof(MIT_MASTER_CONTEXT, descVersion)},
	{FIELD_CONTEXT_INDEX_MBLOCK_LEN,		(XUCHAR)sizeof(MitMasterContext->indexMblockMsbLen),			offsetof(MIT_MASTER_CONTEXT, indexMblockMsbLen)},
	{FIELD_CONTEXT_ASSIGN_MBLOCK_LEN,		(XUCHAR)sizeof(MitMasterContext->assignMblockMsbLen),			offsetof(MIT_MASTER_CONTEXT, assignMblockMsbLen)},
	{FIELD_CONTEXT_CON_MSB_OFF,				(XUCHAR)sizeof(MitMasterContext->contextMsbOff)	  ,			offsetof(MIT_MASTER_CONTEXT, contextMsbOff)},
	{FIELD_CONTEXT_DESC_LEN,				(XUCHAR)sizeof(MitMasterContext->contextMsbLen)	  ,			offsetof(MIT_MASTER_CONTEXT, contextMsbLen)},
	{FIELD_CONTEXT_INDEX_FIRST_NON_GCED,	(XUCHAR)sizeof(MitMasterContext->firstIndexNonGcedMblockNum),	offsetof(MIT_MASTER_CONTEXT, firstIndexNonGcedMblockNum)},
	{FIELD_CONTEXT_ASSIGN_FIRST_NON_GCED,	(XUCHAR)sizeof(MitMasterContext->firstAssignNonGcedMblockNum),offsetof(MIT_MASTER_CONTEXT, firstAssignNonGcedMblockNum)},
	{FIELD_CONTEXT_INDEX_MBLOCK_HEAD,		(XUCHAR)sizeof(MitMasterContext->indexMblockMsbHead),			offsetof(MIT_MASTER_CONTEXT, indexMblockMsbHead)},
	{FIELD_CONTEXT_ASSIGN_MBLOCK_HEAD,		(XUCHAR)sizeof(MitMasterContext->assignMblockMsbHead),		offsetof(MIT_MASTER_CONTEXT, assignMblockMsbHead)},
	{META_NULL_HANDLE,(XUCHAR)0U,(XUSHORT)0U},
};

static unsigned int					RecMitContextMsbLen;
static CONTEXT_MSB_HEAD				RecMitContextMsbHead;

/*
  Define the META_INDEX_MBLOCK fields that we store in an MIT Index File, and define
  variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		indexMblockFieldDescs[] =
{
	{(XUCHAR)FIELD_INDEX_MBLOCK_NUM,					(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.mblockNum),			offsetof(META_MIT_INDEX_MBLOCK, mblockNum)},
	{FIELD_INDEX_MBLOCK_FIRST_INDEX_ENTRY,		(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.firstIndexEntry),		offsetof(META_MIT_INDEX_MBLOCK, firstIndexEntry)},
	{FIELD_INDEX_MBLOCK_FIRST_INDEX_PACKET,		(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.firstIndexPacket),		offsetof(META_MIT_INDEX_MBLOCK, firstIndexPacket)},
	{FIELD_INDEX_MBLOCK_FIRST_INDEX_TIME,		(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.firstIndexTime),		offsetof(META_MIT_INDEX_MBLOCK, firstIndexTime)},
	{FIELD_INDEX_MBLOCK_ATTRIBUTES,				(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.attributes),			offsetof(META_MIT_INDEX_MBLOCK, attributes)},
	{FIELD_INDEX_MBLOCK_NUM_INDEX_ENTRIES,		(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.numIndexEntries),		offsetof(META_MIT_INDEX_MBLOCK, numIndexEntries)},
	{FIELD_INDEX_MBLOCK_LAST_INDEX_PACKET_DELTA,(XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.lastIndexPacketDelta),	offsetof(META_MIT_INDEX_MBLOCK, lastIndexPacketDelta)},
	{FIELD_INDEX_MBLOCK_LAST_INDEX_TIME_DELTA,  (XUCHAR)sizeof(MitMasterContext->currentMitIndexMblock.lastIndexTimeDelta),	offsetof(META_MIT_INDEX_MBLOCK, lastIndexTimeDelta)},
	{META_NULL_HANDLE,(XUCHAR)0,(XUSHORT)0}
};

static unsigned int					RecIndexMblockMsbLen;
static MBLOCK_MSB_HEAD				RecIndexMblockMsbHead;

static const STRUCT_FIELD_DESC		assignMblockFieldDescs[] =
{
	{FIELD_ASSIGN_MBLOCK_NUM,						(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.mblockNum),			offsetof(META_MIT_ASSIGN_MBLOCK, mblockNum)},
	{FIELD_ASSIGN_MBLOCK_FIRST_ASSIGN,				(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.firstAssign),			offsetof(META_MIT_ASSIGN_MBLOCK, firstAssign)},
	{FIELD_ASSIGN_MBLOCK_NUM_ASSIGNS,				(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.numAssigns),			offsetof(META_MIT_ASSIGN_MBLOCK, numAssigns)},
	{FIELD_ASSIGN_MBLOCK_REFRESH_PACKET_NUM,		(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.refreshPacketNum),	offsetof(META_MIT_ASSIGN_MBLOCK, refreshPacketNum)},
	{FIELD_ASSIGN_MBLOCK_ATTRIBUTES,				(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.attributes),			offsetof(META_MIT_ASSIGN_MBLOCK, attributes)},
	{FIELD_ASSIGN_MBLOCK_FIRST_VALUE_OFFSET,		(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.firstValFileOff),	offsetof(META_MIT_ASSIGN_MBLOCK, firstValFileOff)},
	{FIELD_ASSIGN_MBLOCK_LAST_VALUE_OFFSET_DELTA,	(XUCHAR)sizeof(MitMasterContext->currentMitAssignMblock.lastValFileOffsetDelta),offsetof(META_MIT_ASSIGN_MBLOCK, lastValFileOffsetDelta)},
	{META_NULL_HANDLE,(XUCHAR)0,(XUSHORT)0}
};


static unsigned int					RecAssignMblockMsbLen;
static MBLOCK_MSB_HEAD				RecAssignMblockMsbHead;

/******************** GLOBAL FUNCTIONS ****************************************/


/*===========================================================================*/
META_STATUS MetaMitInit	(unsigned int		   *pDescLength)
{
	META_DEBUG_DEFINE_FUNC("MetaMitInit");

	META_STATUS				metaStatus;
	unsigned int			headLen;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

	metaStatus = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaParGetParameter returned status %d", metaStatus);

	/*	  Request memory block for FilesMasterContext and FilesPlayContext.	 */
	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MIT_MASTER_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(MIT_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(MIT_MASTER_CONTEXT), (*PMaxContexts * sizeof(MIT_MASTER_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(MIT_PLAY_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(MIT_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(MIT_PLAY_CONTEXT), (*PMaxContexts * sizeof(MIT_PLAY_CONTEXT)));
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	metaStatus = metaMitLoadParameters();
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMemRequest returned status %d", metaStatus);

	/*
	  Get the Descriptor and Entry MSB lengths and headers.
	 */
	metaStatus = MetaUtlStructToMsbHead(
						contextFieldDescs,
						&(RecMitContextMsbHead[1]),
						(sizeof(RecMitContextMsbHead) - 1U),
						&headLen,
						&RecMitContextMsbLen);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMitInit: Descriptor Head MSB error, status = %d!", metaStatus);

	RecMitContextMsbHead[0] = (XUCHAR) headLen; /*lint !e644 variable headLen has been initialized */
	metaStatus = MetaUtlStructToMsbHead(
						indexMblockFieldDescs,
						&(RecIndexMblockMsbHead[1]),
						(sizeof(RecIndexMblockMsbHead) - 1U),
						&headLen,
						&RecIndexMblockMsbLen);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMitInit: Index Mblock Head MSB error!, status = %d!", metaStatus);

	RecIndexMblockMsbHead[0] = (XUCHAR) headLen;
	metaStatus = MetaUtlStructToMsbHead(
						assignMblockFieldDescs,
						&(RecAssignMblockMsbHead[1]),
						(sizeof(RecAssignMblockMsbHead) - 1U),
						&headLen,
						&RecAssignMblockMsbLen);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "MetaMitInit: Assign Mblock Head MSB error!, status = %d!", metaStatus);

	RecAssignMblockMsbHead[0] = (XUCHAR) headLen;

	/*
	  Return the length of the data that we'll write to the Descriptors File.
	 */
	*pDescLength = (unsigned int) RecMitContextMsbHead[0] +
									   RecMitContextMsbLen + 1U;

	metaStatus = memoryRequest();
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "memoryRequest failed, status = %d!", metaStatus);

META_EXIT_POINT:
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaMitSecondInit	(void)
{
	META_DEBUG_DEFINE_FUNC("MetaMitSecondInit");

	META_STATUS					metaStatus;
	unsigned int				i;

	/*	  Allocate and initialize the MitMasterContext and MitPlayContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MIT_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &MitMasterContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(MIT_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &MitPlayContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (i = 0U; i < *PMaxContexts; i++)
	{
		MitPlayContext[i].playConHandle	  = META_NULL_HANDLE;
		MitMasterContext[i].masterConHandle = META_NULL_HANDLE;
		MitMasterContext[i].bLoadCache = XFALSE;
		MitMasterContext[i].bMitMstrDescUpdated = XFALSE;
		MitMasterContext[i].firstIndexNonGcedMblockNum = META_INVALID_MBLOCK_NUM;
		MitMasterContext[i].firstAssignNonGcedMblockNum = META_INVALID_MBLOCK_NUM;

		metaMitResetIndexMblock(&MitMasterContext[i].currentMitIndexMblock);
		metaMitResetIndexMblock(&MitMasterContext[i].prevMitIndexMblock);
		metaMitResetAssignMblock(&MitMasterContext[i].prevMitAssignMblock);
		metaMitResetAssignMblock(&MitMasterContext[i].currentMitAssignMblock);

		metaMitResetIndexMblock(&MitPlayContext[i].currentMitIndexMblock);
		metaMitResetIndexMblock(&MitPlayContext[i].prevMitIndexMblock);
		metaMitResetAssignMblock(&MitPlayContext[i].currentMitAssignMblock);
		metaMitResetAssignMblock(&MitPlayContext[i].prevMitAssignMblock);
	}

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
META_STATUS	MetaMitRecoverFiles(META_FILE_DIR	directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMitRecoverFiles");

	META_STATUS		status;
	META_STATUS		tmpStatus;
	META_FILE_OFF	backupFileLength;


	/* check if ASSIGNMENTS2 file exists */
	status = MetaBufGetFileLengthByDir(directoryHandle,
										META_MIT_ASSIGN2_FILE,
										&backupFileLength);

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_0(
					"MetaMitRecoverFiles: backup mit assignments file exists");

		if (!XI64Equal0(&backupFileLength))
		{
			/* rename the backup file to be the mit assignment file */
			status = MetaBufRecoverFileByDir(directoryHandle,
											META_MIT_ASSIGN2_FILE,
											META_MIT_ASSIGN_FILE);

			if (status != META_SUCCESS)
			{

				META_PRINT_ERROR_1(
					"MetaMitRecoverFiles: MetaRecoverFileByDir for mit assignment file returned error = %d",
					status);
			}
		}
	}
	else
	{
		status = META_SUCCESS;
	}

	/* check if MIT_INDEX2 file exists */
	tmpStatus = MetaBufGetFileLengthByDir(directoryHandle,
										META_MIT_INDEX2_FILE,
										&backupFileLength);

	if (tmpStatus == META_SUCCESS)
	{
		META_PRINT_DEBUG_0(
					"MetaMitRecoverFiles: backup mit index file exists");

		if (!XI64Equal0(&backupFileLength))
		{
			/* rename the backup file to be the mit index file */
			tmpStatus = MetaBufRecoverFileByDir(directoryHandle,
												META_MIT_INDEX2_FILE,
												META_MIT_INDEX_FILE);
			if (tmpStatus != META_SUCCESS)
			{

				META_PRINT_ERROR_1(
					"MetaMitRecoverFiles: MetaRecoverFileByDir for mit index file"
					" returned error = %d",
					tmpStatus);
			}
		}
	}
	else
	{
		tmpStatus = META_SUCCESS;
	}

	if (META_SUCCESS == status)
	{
		status = tmpStatus;
	}

	return (status);
}

/*===========================================================================*/
META_STATUS MetaMitOpenRecord	(
				META_CONTEXT			masterConHandle,
				META_FILE_OFF			descFileOffset,
				XULONG					indexBufferEntries,
				XULONG					assignBufferEntries)
{
	META_DEBUG_DEFINE_FUNC("MetaMitOpenRecord");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	XUCHAR					msbBuffer[100];
	META_BUFFER_OFF			bufferWidth;
	XULONG					headLen;
	META_FILE_OFF			baseOffset;
	MASTER_CONTEXT_INFO	    masterConInfo;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	META_PRINT_DEBUG_2(
				   "MetaMitOpenRecord : con=0x%lx, descFileOff=%s",
				   masterConHandle,
				   MetaUtlXi64ToHex(descFileOffset, hex64Buffer));

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitOpenRecord: MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
		 										  XFALSE,
		 										  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: "
						   "MetaUtlGetMasterContextInfo error!");
 		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, print failure on error.
		 */
		/*the variable masterConInfo was initialized*/
		/*lint -save -e644*/
		metaStatus = metaMitGetPlayContext(masterConInfo.playConHandle,
		 							 META_NULL_HANDLE,
		 							 &pPlayContext);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: metaMitGetPlayContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Initializing the master context
		 */
		memset(pMasterContext, 0, sizeof(*pMasterContext));
		pMasterContext->masterConHandle = masterConHandle;
		pMasterContext->descVersion		= DESCRIPTORS_VER;

		/*
		  Initializing the minimal play context
		 */
		/*the variable pPlayContext was initialized*/
		/*lint -save -e644*/
		memset(pPlayContext, 0, sizeof(*pPlayContext));
		/*lint -save +e644*/
		pPlayContext->playConHandle		= masterConInfo.playConHandle;
		/*
		  Reset minimal play context next/prev descriptors
		*/
		metaMitResetIndexMblock((&pPlayContext->prevMitIndexMblock));
		metaMitResetIndexMblock((&pPlayContext->currentMitIndexMblock));
		metaMitResetAssignMblock((&pPlayContext->prevMitAssignMblock));
		metaMitResetAssignMblock((&pPlayContext->currentMitAssignMblock));

		/*
		  Put the Index Mblock MSB length and header in the Context Descriptor.
		 */
		pMasterContext->indexMblockMsbLen	= RecIndexMblockMsbLen;
		memcpy((void*)(pMasterContext->indexMblockMsbHead),
			   (void*)RecIndexMblockMsbHead,
			   sizeof(pMasterContext->indexMblockMsbHead));

		/*
		  Put the Assign Mblock MSB length and header in the Context Descriptor.
		 */
		pMasterContext->assignMblockMsbLen	= RecAssignMblockMsbLen;
		memcpy((void*)(pMasterContext->assignMblockMsbHead),
			   (void*)RecAssignMblockMsbHead,
			   sizeof(pMasterContext->assignMblockMsbHead));

		/*
		  Write the Context Descriptor MSB Header to the Descriptors File Buffer.
		 */
		headLen	= (XULONG)(RecMitContextMsbHead[0]) + 1U;
		metaStatus = MetaWriteRecordBuffer(masterConHandle,
										   META_DESC_FILE,
										   &(RecMitContextMsbHead[0]),
										   headLen,
										   descFileOffset);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaWriteRecordBuffer error!");
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Convert the Context Descriptor to MSB format, and write it to the Buffer.
		 */
		/*the variable headLen was initialized*/
		/*lint -save -e644*/
		XI64SetLong(&(pMasterContext->contextMsbOff), 0, headLen);
		/*lint -save +e644*/
		XI64Add(&(pMasterContext->contextMsbOff),
				&(pMasterContext->contextMsbOff),
				&descFileOffset);
		pMasterContext->contextMsbLen = RecMitContextMsbLen;
		metaStatus = MetaUtlStructToMsb(
							pMasterContext,
							contextFieldDescs,
							msbBuffer,
							sizeof(msbBuffer));
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: Descriptor MSB error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*the variable pMasterContext was initialized*/
		/*lint -save -e645*/
		metaStatus = MetaWriteRecordBuffer(masterConHandle,
										   META_DESC_FILE,
										   msbBuffer,
										   (XULONG)RecMitContextMsbLen,
										   pMasterContext->contextMsbOff);
		/*lint -save +e645*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaWriteRecordBuffer error!");
		}
	}


	/*
	  Open a Record Buffer large enough for max Entries.  Also open a Play
	  Buffer, of minimal size, to allow entries to be read efficiently.
	 */
	bufferWidth = indexBufferEntries * pMasterContext->indexMblockMsbLen;
	META_PRINT_DEBUG_4(
				   "MetaMitOpenRecord(con=0x%lx, index entries=%lu): "
				   "buffer width %lu, indexMblockMsbLen=%u.",
				   masterConHandle,
				   indexBufferEntries,
				   bufferWidth,
				   pMasterContext->indexMblockMsbLen);
	XI64SetLong(&baseOffset, 0, 0U);

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaCreateRecordBuffer(masterConHandle,
											META_MIT_INDEX_FILE,
											bufferWidth,
											baseOffset,
											XFALSE);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaCreateRecordBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaOpenPlayBuffer(masterConInfo.playConHandle,
										META_MIT_INDEX_FILE,
										0U,
										NULL,
										NULL);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaOpenPlayBuffer error!");
		}
	}


	bufferWidth = assignBufferEntries * pMasterContext->assignMblockMsbLen;

	META_PRINT_DEBUG_4(
				   "MetaMitOpenRecord(con=0x%lx, assign entries=%lu): "
				   "buffer width %lu, assignMblockMsbLen=%u.",
				   masterConHandle,
				   assignBufferEntries,
				   bufferWidth,
				   pMasterContext->assignMblockMsbLen);

	XI64SetLong(&baseOffset, 0, 0U);

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaCreateRecordBuffer(masterConHandle,
											META_MIT_ASSIGN_FILE,
											bufferWidth,
											baseOffset,
											XFALSE);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaCreateRecordBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = MetaOpenPlayBuffer(masterConInfo.playConHandle,
										META_MIT_ASSIGN_FILE,
										0U,
										NULL,
										NULL);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenRecord: MetaOpenPlayBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Reset first mblock num for the new recording
		*/
		metaMitSetIndexContextEntries(pMasterContext,
								 	Zero64,
								 	Zero64);

		metaStatus = metaMitSetAssignContextEntries(pMasterContext,
											 	   Zero64,
											 	   Zero64);
		META_GO_FATAL_0(metaStatus == META_SUCCESS,"metaMitSetAssignContextEntries had faild");


		/*
		  Reset last mblock num for the new recording
		*/
		pMasterContext->indexLastMblockNum		= META_INVALID_MBLOCK_NUM;
		pMasterContext->assignLastMblockNum		= META_INVALID_MBLOCK_NUM;


		/*
		  Reset first non GCED fields.
		*/
		pMasterContext->firstIndexNonGcedMblockNum 	= META_INVALID_MBLOCK_NUM;
		pMasterContext->firstAssignNonGcedMblockNum = META_INVALID_MBLOCK_NUM;


		/*
		  Reset first NON GCED for the new recording
		*/
		metaMitResetIndexMblock((&pMasterContext->firstIndexNonGcedMblock));
		metaMitResetAssignMblock((&pMasterContext->firstAssignNonGcedMblock));

		/*
		  Set is append flag as 0
		*/
		pMasterContext->bLoadCache = XFALSE;
		pMasterContext->bMitMstrDescUpdated = XFALSE;
	}

META_EXIT_POINT:

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitOpenAppend	(
				META_CONTEXT			masterConHandle,
				META_FILE_OFF			descFileOffset,
				META_FILE_OFF			descFileEnd,
				XULONG					indexMblocksInBuffer,
				XULONG					assignMblocksInBuffer,
				META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaMitOpenAppend");

	META_STATUS					metaStatus;
	MIT_MASTER_CONTEXT	   	   *pMasterContext;
	MIT_PLAY_CONTEXT	   	   *pPlayContext;
	META_BUFFER_OFF				bufferWidth;
	MASTER_CONTEXT_INFO	    	masterConInfo;
	META_FILE_OFF				baseOffset;
	META_FILE_OFF				endOffset;
	META_BUFFER_OFF				dataLen;
	XLONG						tmpHigh;
	XBOOL						bIsActiveContext;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = META_SUCCESS;
	bIsActiveContext = XTRUE;

	META_PRINT_DEBUG_3( "MetaMitOpenAppend : "
								"con=0x%lx, descFileOff=%s, descFileEnd=%s",
								masterConHandle,
								MetaUtlXi64ToHex(descFileOffset, hex64Buffer1),
								MetaUtlXi64ToHex(descFileEnd, hex64Buffer2));


	if(		(indexMblocksInBuffer == 0U)
		||  (assignMblocksInBuffer == 0U))
	{
		META_PRINT_ERROR_2(
					   "MetaMitOpenRecord: Incorrect Params,"
					   "indexMblocksInBuffer[%lu], assignBufferEntries[%lu]",
					   indexMblocksInBuffer, assignMblocksInBuffer);
		metaStatus = META_FAILURE;
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Context, print failure on error.
		*/
		metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
		 										  XFALSE,
		 										  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, print failure on error.
		 */
		 /*the variable masterConInfo was initialized*/
		 /*lint -save -e644*/
		 metaStatus = metaMitGetPlayContext(masterConInfo.playConHandle,
		 							 META_NULL_HANDLE,
		 							 &pPlayContext);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: metaMitGetPlayContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  If we're not already Playing this Context, read in the Descriptor.
		 */
		bIsActiveContext = XFALSE;
		/*the variable pMasterContext was initialized*/
		/*lint -save -e644*/
		if (pMasterContext->masterConHandle == META_NULL_HANDLE)
		/*lint -save +e644*/
		{
			metaStatus = metaMitReadContextDesc(
							masterConInfo.playConHandle,
							descFileOffset,
							descFileEnd,
							pMasterContext,
							pDescEndOffset);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitOpenAppend: "
							   "metaMitReadContextDesc error!");
			}
		}
		else
		{
			XI64SetLong(pDescEndOffset, 0, ((XULONG)pMasterContext->contextMsbLen));
			XI64Add(pDescEndOffset, pDescEndOffset, &(pMasterContext->contextMsbOff));
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Initializing the minimal play context
		*/
		/*the variable pPlayContext was initialized*/
		/*lint -save -e644*/
		memset(pPlayContext, 0, sizeof(*pPlayContext));
		/*lint -save +e644*/
		pPlayContext->playConHandle		= masterConInfo.playConHandle;
		/*
		  Reset minimal play context next/prev descriptors
		*/
		metaMitResetIndexMblock((&pPlayContext->prevMitIndexMblock));
		metaMitResetIndexMblock((&pPlayContext->currentMitIndexMblock));
		metaMitResetAssignMblock((&pPlayContext->prevMitAssignMblock));
		metaMitResetAssignMblock((&pPlayContext->currentMitAssignMblock));


		/*
		  If we'll be adding MIT Index Mblocks, open a Record Buffer large enough for max
		  Entries.
		 */
		bufferWidth = indexMblocksInBuffer * pMasterContext->indexMblockMsbLen;
		META_PRINT_DEBUG_3(
					   "MetaMitOpenAppend(con=0x%lx, entries=%lu): "
					   "buffer width %lu.",
					   masterConHandle,
					   indexMblocksInBuffer,
					   bufferWidth);

		metaStatus = MetaOpenRecordBuffer(masterConHandle,
										  META_MIT_INDEX_FILE,
										  bufferWidth,
										  XFALSE,
										  NULL,
										  NULL);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: MetaOpenRecordBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Open mit index Play Buffer, of minimal size, to allow entries to be read
		  efficiently.
		 */
		 metaStatus = MetaOpenPlayBuffer(masterConInfo.playConHandle,
		 								 META_MIT_INDEX_FILE,
		 								 0U,
		 								 &baseOffset,
		 								 &endOffset);
		 if (metaStatus == META_SUCCESS)
		 {
			 XI64GetLong(&endOffset, &tmpHigh, &dataLen);
			 if (tmpHigh != 0)
			 {
				 META_PRINT_ERROR_2(
					 "MetaMitOpenAppend(m.ConHandle=0x%lx): Invalid end MIT_INDEX"
					 " file offset %s!",
					 masterConHandle,
					 MetaUtlXi64ToHex(descFileEnd, hex64Buffer1));
				 metaStatus = META_FAIL_INTERNAL;
			 }
		 }

		 if (metaStatus == META_SUCCESS)
		 {
			 /* Make sure descriptor is in memory and set its start offset to beginning of file to avoid error */
			 /* the variable dataLen was initialized */
			 /*lint -save -e645 -e644 */
			 metaStatus = MetaReadFileIntoMemory(masterConHandle,
												META_MIT_INDEX_FILE,
												Zero64,
												dataLen);
			 /*lint +e645 +e644 */
		 }

		if(metaStatus == META_SUCCESS)
		{
			if(bIsActiveContext == XFALSE)
			{
				metaMitSetIndexContextEntries(pMasterContext,
									 	baseOffset,
									 	endOffset);
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: MetaOpenPlayBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  If we'll be adding MIT Assign Mblocks, open a Record Buffer large enough for max
		  Entries.
		 */
		bufferWidth = assignMblocksInBuffer *
					  pMasterContext->assignMblockMsbLen;
		META_PRINT_DEBUG_3(
					   "MetaMitOpenAppend(con=0x%lx, entries=%lu): "
					   "buffer width %lu.",
					   masterConHandle,
					   assignMblocksInBuffer,
					   bufferWidth);

		metaStatus = MetaOpenRecordBuffer(masterConHandle,
										  META_MIT_ASSIGN_FILE,
										  bufferWidth,
										  XFALSE,
										  NULL,
										  NULL);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: MetaOpenRecordBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Open mit assign Play Buffer, of minimal size, to allow entries to be read
		  efficiently.
		*/
	 	metaStatus = MetaOpenPlayBuffer(masterConInfo.playConHandle,
	 									META_MIT_ASSIGN_FILE,
	 									0U,
	 								    &baseOffset,
	 								    &endOffset);
		if (metaStatus == META_SUCCESS)
		{
			XI64GetLong(&endOffset, &tmpHigh, &dataLen);
			if (tmpHigh != 0)
			{
				META_PRINT_ERROR_2(
					"MetaMitOpenAppend(m.conHandle=0x%lx): Invalid end MIT_ASSIGN"
					" file offset %s!",
					masterConHandle,
					MetaUtlXi64ToHex(descFileEnd, hex64Buffer1));
				metaStatus = META_FAIL_INTERNAL;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			/* Make sure descriptor is in memory and set its start offset to beginning of file to avoid error */
			metaStatus = MetaReadFileIntoMemory(masterConHandle,
												META_MIT_ASSIGN_FILE,
												Zero64,
												dataLen);
		}
		if(metaStatus == META_SUCCESS)
		{
			if(bIsActiveContext == XFALSE)
			{
				metaStatus = metaMitSetAssignContextEntries(pMasterContext,
									 	   baseOffset,
									 	   endOffset);
				META_GO_FATAL_0(metaStatus == META_SUCCESS,"metaMitSetAssignContextEntries had faild");
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenAppend: MetaOpenPlayBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Set bLoadCache flag as 1.
		  Please note that since MIT calls before var and ind modules,
		  we can't initialize current and prev on master context
		  (because we need var and ind for intialization of some fileds
		  in current/prev descriptor).
		  As a result, we are setting the flag here, and in first accessing
		  to mblock information we will read the current/prev.
		*/
		pMasterContext->bLoadCache = XTRUE;

		/*
		  Reset current /prev assign and index mblocks
		*/
		metaMitResetIndexMblock((&pMasterContext->currentMitIndexMblock));
		metaMitResetAssignMblock((&pMasterContext->currentMitAssignMblock));
		metaMitResetIndexMblock((&pMasterContext->prevMitIndexMblock));
		metaMitResetAssignMblock((&pMasterContext->prevMitAssignMblock));

		/*
		  Reset first NON GCED for the new recording
		*/
		metaMitResetIndexMblock((&pMasterContext->firstIndexNonGcedMblock));
		metaMitResetAssignMblock((&pMasterContext->firstAssignNonGcedMblock));
	}

META_EXIT_POINT:
	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitOpenPlay	(
				META_CONTEXT			playConHandle,
				META_FILE_OFF			descFileOffset,
				META_FILE_OFF			descFileEnd,
				XULONG					indexMblocksInBuffer,
				XULONG					assignMblocksInBuffer,
				META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaMitOpenPlay");

	META_STATUS					metaStatus;
	MIT_PLAY_CONTEXT		   *pPlayContext;
	MIT_MASTER_CONTEXT     	   *pMasterContext;
	META_FILE_OFF				baseOffset;
	META_FILE_OFF				endOffset;
	META_BUFFER_OFF				bufferWidth;
	PLAY_CONTEXT_INFO	    	playConInfo;
	XBOOL						bIsActiveContext;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	bIsActiveContext = XTRUE;


	META_PRINT_DEBUG_3(
				   "MetaMitOpenPlay : "
				   "playCon=0x%lx, descFileOff=%s, descFileEnd=%s",
				   playConHandle,
				   MetaUtlXi64ToHex(descFileOffset, hex64Buffer1),
				   MetaUtlXi64ToHex(descFileEnd, hex64Buffer2));

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitOpenPlay: MetaUtlGetPlayContextInfo error!");
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context, print failure on error.
		*/
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if (metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenPlay: MetaMitGetMasterContext error!");
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, print failure on error.
		*/
		metaStatus = metaMitGetPlayContext(playConHandle,
								 	META_NULL_HANDLE,
								    &pPlayContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenPlay: metaMitGetPlayContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  If we're not already Recording this Context, read in the Descriptor.
		*/
		/*the variable pMasterContext was initialized*/
		/*lint -save -e644*/
		if (pMasterContext->masterConHandle == META_NULL_HANDLE)
		/*lint -save +e644*/
		{
			bIsActiveContext = XFALSE;
			metaStatus = metaMitReadContextDesc(playConHandle,
										 		descFileOffset,
										 		descFileEnd,
										 		pMasterContext,
										 		pDescEndOffset);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitOpenPlay: "
							   "metaMitReadContextDesc error!");
			}
		}
		else
		{
			XI64SetLong(pDescEndOffset, 0, (XULONG)pMasterContext->contextMsbLen);
			XI64Add(pDescEndOffset, pDescEndOffset, &(pMasterContext->contextMsbOff));
		}
	}

	/*
	  Open mit assign Play Buffer
	*/
	if(metaStatus == META_SUCCESS)
	{
		/*
		  Make buffer large enough for max Entries, and open it.  Assume that an
		  Entry in MSB format will be no larger than one that this version writes.
		*/
		bufferWidth = assignMblocksInBuffer *
					  pMasterContext->assignMblockMsbLen;
		META_PRINT_DEBUG_3(
					   "MetaMitOpenPlay(con=0x%lx, entries=%lu) "
					   "using buffer width %lu.",
					   playConHandle,
					   indexMblocksInBuffer,
					   bufferWidth);

		metaStatus = MetaOpenPlayBuffer(playConHandle,
										META_MIT_ASSIGN_FILE,
										bufferWidth,
									    &baseOffset,
									    &endOffset);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenPlay: MetaOpenPlayBuffer "
						   "for MIT assign file error!");
		}

		if(		(metaStatus == META_SUCCESS)
			&&	(bIsActiveContext == XFALSE)
		  )
		{
			metaStatus = metaMitSetAssignContextEntries(pMasterContext,
												 	   baseOffset,
												 	   endOffset);
			META_GO_FATAL_0(metaStatus == META_SUCCESS,"metaMitSetAssignContextEntries had faild");

		}
	}


	/*
	  Open mit index Play Buffer
	*/
	if(metaStatus == META_SUCCESS)
	{
		/*
		  Make buffer large enough for max Entries, and open it.  Assume that an
		  Entry in MSB format will be no larger than one that this version writes.
		*/
		bufferWidth = indexMblocksInBuffer * pMasterContext->indexMblockMsbLen;
		META_PRINT_DEBUG_3(
					   "MetaMitOpenPlay(con=0x%lx, entries=%lu) "
					   "using buffer width %lu.",
					   playConHandle,
					   indexMblocksInBuffer,
					   bufferWidth);

		metaStatus = MetaOpenPlayBuffer(playConHandle,
										META_MIT_INDEX_FILE,
										bufferWidth,
									    &baseOffset,
									    &endOffset);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitOpenPlay: MetaOpenPlayBuffer "
						   "for MIT index file error!");
		}

		if(		(metaStatus == META_SUCCESS)
			&&	(bIsActiveContext == XFALSE)
		  )
		{
			metaMitSetIndexContextEntries(pMasterContext,
									 	baseOffset,
									 	endOffset);
		}


	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Initializing other play & master contexts fields
		*/
		/*the variable pPlayContext was initialized*/
		/*lint -save -e644*/
		memset(pPlayContext, 0, sizeof(*pPlayContext));
		/*lint -save +e644*/
		pPlayContext->playConHandle		= playConHandle;
		metaMitResetIndexMblock((&pPlayContext->prevMitIndexMblock));
		metaMitResetIndexMblock((&pPlayContext->currentMitIndexMblock));
		if(bIsActiveContext == XFALSE)
		{
			metaMitResetIndexMblock((&pMasterContext->firstIndexNonGcedMblock));
			metaMitResetAssignMblock((&pMasterContext->firstAssignNonGcedMblock));
			pMasterContext->bLoadCache = XFALSE;
		}
		metaMitResetAssignMblock((&pPlayContext->prevMitAssignMblock));
		metaMitResetAssignMblock((&pPlayContext->currentMitAssignMblock));

		/*
		  DON'T initialize next/prev for assignment and index, since MDI init called first,
		  and initialization of assignments and indexes required information from
		  meta_ind.c and meta_var.c
		*/
	}
META_EXIT_POINT:
	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitAssignTruncateFromMblock(
				META_CONTEXT			masterConHandle,
				META_MBLOCK_NUM			startMblockNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMitAssignTruncateFromMblock");

	META_STATUS 			tmpStatus;
	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT     *pMasterContext;
	XI64					entryMsbLen64;
	XI64					numEntries64;
	XI64					endOffset;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif



	META_PRINT_DEBUG_2(
				   "MetaMitAssignTruncateFromMblock:"
				   " con=0x%lx, startMblockNum[%u]",
				   masterConHandle,
				   startMblockNum);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitAssignTruncateFromMblock: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		if(startMblockNum > pMasterContext->assignLastMblockNum)
		{
			META_PRINT_ERROR_2(
							 "MetaMitAssignTruncateFromMblock: "
						 	 "startMblockNum[%u], > lastMblockNum[%u]"
						 	 "No truncation needed for META_MIT_ASSIGN_FILE",
						 	 startMblockNum,
						 	 pMasterContext->assignLastMblockNum);
			metaStatus = META_FAILURE;
		}
		else
		{
			/*
			  startMblockNum is before the last mlock.
			  1. Truncate record buffer
			  2. Reduce assignLastMblockNum
			*/
			XI64SetLong(&entryMsbLen64, 0, (XULONG)pMasterContext->assignMblockMsbLen);
			XI64SetLong(&numEntries64, 0, MBLOCK_NUM_BASE_OFFSET((XULONG)startMblockNum));
  			XI64Mul(&endOffset, &numEntries64, &entryMsbLen64);
			metaStatus = MetaTruncateRecordBuffer(pMasterContext->masterConHandle,
												  META_MIT_ASSIGN_FILE,
												  endOffset);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_1(
							   "MetaMitAssignTruncateFromMblock: "
							   "MetaTruncateRecordBuffer failed"
							   "for offset-%s",
							   MetaUtlXi64ToHex(endOffset, hex64Buffer));
			}

			if(metaStatus == META_SUCCESS)
			{
				pMasterContext->assignLastMblockNum = startMblockNum - FIRST_MBLOCK_NUMBER;
			}

			/*
			  Reset cache
			*/
			tmpStatus = metaMitResetAssignCache(pMasterContext);
			if(tmpStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
							   "MetaMitAssignTruncateFromMblock: "
							   "metaMitResetAssignCache failed, metaStatus=0x%x",
							   tmpStatus);
				if(metaStatus == META_SUCCESS)
				{
					metaStatus = tmpStatus;
				}
			}
		}
	}

	return metaStatus;

}


/*===========================================================================*/
META_STATUS MetaMitIndexTruncateFromMblock(
				META_CONTEXT			masterConHandle,
				META_MBLOCK_NUM			startMblockNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMitIndexTruncateFromMblock");

	META_STATUS 			tmpStatus;
	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT     *pMasterContext;
	XI64					entryMsbLen64;
	XI64					numEntries64;
	XI64					endOffset;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	META_PRINT_DEBUG_2(
				   "MetaMitIndexTruncateFromMblock:"
				   " con=0x%lx, startMblockNum[%u]",
				   masterConHandle,
				   startMblockNum);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitIndexTruncateFromMblock: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		if(startMblockNum > pMasterContext->indexLastMblockNum)
		{
			META_PRINT_DEBUG_2(
							 "MetaMitIndexTruncateFromMblock: "
						 	 "startMblockNum[%u], > lastMblockNum[%u]"
						 	 "No truncation needed for META_MIT_INDEX_FILE",
						 	 startMblockNum,
						 	 pMasterContext->indexLastMblockNum);
			metaStatus = META_FAILURE;
		}
		else
		{
			/*
			  startMblockNum is before the last mlock.
			  1. Truncate record buffer
			  2. Reduce indexLastMblockNum
			*/
			XI64SetLong(&entryMsbLen64, 0, (XULONG)pMasterContext->indexMblockMsbLen);
			XI64SetLong(&numEntries64, 0, MBLOCK_NUM_BASE_OFFSET((XULONG)startMblockNum));
  			XI64Mul(&endOffset, &numEntries64, &entryMsbLen64);
			metaStatus = MetaTruncateRecordBuffer(pMasterContext->masterConHandle,
												  META_MIT_INDEX_FILE,
												  endOffset);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_1(
							   "MetaMitIndexTruncateFromMblock: "
							   "MetaTruncateRecordBuffer failed"
							   "for offset-%s",
							   MetaUtlXi64ToHex(endOffset, hex64Buffer));
			}

			if(metaStatus == META_SUCCESS)
			{
				pMasterContext->indexLastMblockNum = startMblockNum - FIRST_MBLOCK_NUMBER;
			}

			tmpStatus = metaMitResetIndexCache(pMasterContext);
			if(tmpStatus != META_SUCCESS)
			{
				META_PRINT_ERROR_1(
							   "MetaMitIndexTruncateFromMblock: "
							   "metaMitResetIndexCache failed, metaStatus=0x%x",
							   metaStatus);
				if(metaStatus == META_SUCCESS)
				{
					metaStatus = tmpStatus;
				}
			}
		}
	}

	return metaStatus;
}


/*===========================================================================*/
META_STATUS MetaMitSetAssignMblockRangeAttributes(
	META_CONTEXT				masterConHandle,
	META_MBLOCK_NUM				startMblock,
	META_MBLOCK_NUM				endMblock,
	META_MIT_ATTRIBUTES			attributes)
{
	META_DEBUG_DEFINE_FUNC("MetaMitSetAssignMblockRangeAttributes");

	META_STATUS				metaStatus;
	META_MBLOCK_NUM			currentMblockNum;
	MIT_MASTER_CONTEXT     *pMasterContext;
	MASTER_CONTEXT_INFO	    masterConInfo;
	META_MIT_ASSIGN_MBLOCK	curMblockInfo;

	META_PRINT_DEBUG_1(
				   "MetaMitSetAssignMblockRangeAttributes: con=0x%lx",
				   masterConHandle);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitSetAssignMblockRangeAttributes: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												  XFALSE,
												  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitSetAssignMblockRangeAttributes: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	for(	currentMblockNum = startMblock;
			(	(currentMblockNum <= endMblock)
		 	 &&	(metaStatus == META_SUCCESS)
			);
			currentMblockNum++
		)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetAssignMblock(
						masterConInfo.playConHandle,
						currentMblockNum,
						&curMblockInfo);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "MetaMitSetAssignMblockRangeAttributes: "
						   "MetaMitGetAssignMblock for mblockNum[%u]failed !",
						   currentMblockNum);
		}

		if(metaStatus == META_SUCCESS)
		{
			curMblockInfo.attributes |= attributes;
			metaStatus = MetaMitSetAssignMblockProperties(
							masterConHandle,
							&curMblockInfo);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_1(
							   "MetaMitSetAssignMblockRangeAttributes: "
							   "MetaMitSetAssignMblockProperties for mblockNum[%u]failed !",
							   currentMblockNum);
			}
		}
	}


	return metaStatus;
}


/*===========================================================================*/
META_STATUS MetaMitSetIndexMblockRangeAttributes(
	META_CONTEXT				masterConHandle,
	META_MBLOCK_NUM				startMblock,
	META_MBLOCK_NUM				endMblock,
	META_MIT_ATTRIBUTES			attributes)
{
	META_DEBUG_DEFINE_FUNC("MetaMitSetIndexMblockRangeAttributes");

	META_STATUS				metaStatus;
	META_MBLOCK_NUM			currentMblockNum;
	MIT_MASTER_CONTEXT     *pMasterContext;
	MASTER_CONTEXT_INFO	    masterConInfo;
	META_MIT_INDEX_MBLOCK	curMblockInfo;

	META_PRINT_DEBUG_1(
				   "MetaMitSetIndexMblockRangeAttributes: con=0x%lx",
				   masterConHandle);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitSetIndexMblockRangeAttributes: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												  XFALSE,
												  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitSetIndexMblockRangeAttributes: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	for(	currentMblockNum = startMblock;
			(	(currentMblockNum <= endMblock)
		 	 &&	(metaStatus == META_SUCCESS)
			);
			currentMblockNum++
		)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetIndexMblock(
						masterConInfo.playConHandle,
						currentMblockNum,
						&curMblockInfo);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "MetaMitSetIndexMblockRangeAttributes: "
						   "MetaMitGetIndexMblock for mblockNum[%u]failed !",
						   currentMblockNum);
		}

		if(metaStatus == META_SUCCESS)
		{
			curMblockInfo.attributes |= attributes;
			metaStatus = MetaMitSetIndexMblockProperties(
							masterConHandle,
							&curMblockInfo);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_1(
							   "MetaMitSetIndexMblockRangeAttributes: "
							   "MetaMitSetIndexMblockProperties for mblockNum[%u]failed !",
							   currentMblockNum);
			}
		}
	}


	return metaStatus;

}



/*===========================================================================*/
META_STATUS MetaMitCloseRecord	(META_CONTEXT		masterConHandle)

{
	META_DEBUG_DEFINE_FUNC("MetaMitCloseRecord");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT     *pMasterContext;
	MIT_PLAY_CONTEXT       *pPlayContext;
	MASTER_CONTEXT_INFO	    masterConInfo;


	META_PRINT_DEBUG_1(
				   "MetaMitCloseRecord : con=0x%lx",
				   masterConHandle);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitCloseRecord: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												  XFALSE,
												  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCloseRecord: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
			Flush the Record data but don't backup, since we delete
			the mit backup files after this call
			(calling MetaBufDeleteFile for META_MIT_ASSIGN2_FILE
			and META_MIT_INDEX2_FILE below).

			Continue if it fails at any stage.
		*/
		metaStatus = MetaMitFlushRecord(masterConHandle, XFALSE);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCloseRecord: MetaMitFlushRecord "
						   "for MIT assigment resources error!");
		}

		/*the variable pMasterContext was initialized*/
		/*lint -save -e645*/
		metaStatus = metaMitReleaseRecResources(masterConHandle,
											   pMasterContext,
											   &masterConInfo,
											   META_MIT_ASSIGN_FILE);
		/*lint -save +e645*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCloseRecord: metaMitReleaseRecResources "
						   "for MIT assigment resources error!");
		}

		/* delete the backup file, the recording is complete and safe.*/
		metaStatus = MetaBufDeleteFile(masterConHandle,
									   META_MIT_ASSIGN2_FILE);
		if(META_FAIL_FILE_SYSTEM == metaStatus)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
				"MetaMitCloseRecord: MetaBufDeleteFile "
				"for MIT assigment backup error!");

		}
		else
		{
			metaStatus = META_SUCCESS;
		}

		metaStatus = metaMitReleaseRecResources(masterConHandle,
											   pMasterContext,
											   &masterConInfo,
											   META_MIT_INDEX_FILE);

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCloseRecord: metaMitReleaseRecResources "
						   "for MIT index resources error!");
		}

		/* delete the backup file, the recording is complete and safe.*/
		metaStatus = MetaBufDeleteFile(masterConHandle,
									   META_MIT_INDEX2_FILE);
		if(META_FAIL_FILE_SYSTEM == metaStatus)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
				"MetaMitCloseRecord: MetaBufDeleteFile "
				"for MIT index backup error!");

		}
		else
		{
			metaStatus = META_SUCCESS;
		}


		if(metaStatus == META_SUCCESS)
		{
			/*
			  Get the Play Context, print failure on error.
			 */
			 metaStatus = metaMitGetPlayContext(masterConInfo.playConHandle,
										 META_NULL_HANDLE,
										 &pPlayContext);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitCloseRecord: "
							   "metaMitGetPlayContext error!");
			}
		}

		if(metaStatus == META_SUCCESS)
		{
			/*
			  Clear the Play Context handle so that no more operations will be performed
			  in it.
			*/
			/*the variable pPlayContext was initialized*/
			/*lint -save -e644*/
			pPlayContext->playConHandle = META_NULL_HANDLE;
			/*lint -save +e644*/

			/* seting bLoadCache in order to avoid updaing the master's current and prev (mblocks)
					during playback of this context */
			pMasterContext->bLoadCache = XFALSE;

			/*
			  If there is no active playback (playbackCounter is 1 because of the MPB)
			  clear the Master Context handle so that no more operations will be
			  performed in it.
			 */
			if(   (masterConInfo.contextModes & META_RECORD_MODE)
			   && (masterConInfo.playbackCounter == 1U))
			{
				pMasterContext->masterConHandle = META_NULL_HANDLE;
			}
		}
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitClosePlay	(META_CONTEXT			playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMitClosePlay");

	META_STATUS				metaStatus;
	MIT_PLAY_CONTEXT       *pPlayContext;
	MIT_MASTER_CONTEXT     *pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;


	META_PRINT_DEBUG_1(
				   "MetaMitClosePlay : playCon=0x%lx",
				   playConHandle);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,"MetaMitOpenPlay: MetaUtlGetPlayContextInfo error!");

	/*
	  Get the Master Context, print failure and exit on error.
	*/
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,&pMasterContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitOpenPlay: MetaMitGetMasterContext error!");
	/*  Get the Play Context, print failure and exit on error.	*/
	metaStatus = metaMitGetPlayContext(playConHandle,
									 	META_NULL_HANDLE,
									    &pPlayContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitOpenPlay: metaMitGetPlayContext error!");
	/*
	  Get the Master Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											 XFALSE,
											 &masterConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitClosePlay: MetaUtlGetMasterContextInfo error!");

	/*
	  Closing the MIT assign play buffer
	 */
	metaStatus = MetaClosePlayBuffer(playConHandle, META_MIT_ASSIGN_FILE);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitClosePlay: "
					   "MetaClosePlayBuffer of MIT assign error!");
	}

	/*
	  Closing the MIT index play buffer,
	  (even though closing of assign buffer failed).
	 */
	metaStatus = MetaClosePlayBuffer(playConHandle, META_MIT_INDEX_FILE);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitClosePlay: "
					   "MetaClosePlayBuffer of MIT index error!");
	}



	/*
	  Clear the Play Context handle so that no more operations will be performed
	  in it.
	 */
	/*lint -save -e644*/
	/*the variable pPlayContext was initialized*/
	pPlayContext->playConHandle = META_NULL_HANDLE;
	/*lint -save +e644*/

	/*
	  If there is no active playbacks and record clear the Master Context handle
	  so that no more operations will be performed in it.
	 */
	/*lint -save -e644*/
	/*the variable masterConInfo was initialized*/
	if(   !(masterConInfo.contextModes & META_RECORD_MODE)
	   && (masterConInfo.playbackCounter == 1U))
	{

		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}
	/*lint -save +e644*/

META_EXIT_POINT:
	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitFlushRecord	(META_CONTEXT			masterConHandle,
								 XBOOL					bShouldBackup)
{
	META_DEBUG_DEFINE_FUNC("MetaMitFlushRecord");

	META_STATUS			metaStatus;
	MIT_MASTER_CONTEXT *pMasterContext;
	XUCHAR				msbBuffer[100];
	XBOOL				bBufferFlushed;


	META_PRINT_DEBUG_2(
				   "MetaMitFlushRecord : con=0x%lx, bShouldBackup=%s",
				   masterConHandle,
				   (bShouldBackup == XTRUE)? "XTRUE" : "XFALSE");

	bBufferFlushed = XTRUE;

	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitFlushRecord: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		if(pMasterContext->bMitMstrDescUpdated == XTRUE)
		{
			metaStatus = MetaUtlStructToMsb(
								pMasterContext,
								contextFieldDescs,
								msbBuffer,
								sizeof(msbBuffer));

			if(metaStatus != META_SUCCESS)
			{
				META_PRINT_FATAL_1(
							   "MetaMitFlushRecord: MetaUtlStructToMsb failed!"
							   "metaStatus=0x%x",
							   metaStatus);
			}

			if(metaStatus == META_SUCCESS)
			{
				/*the variable pMasterContext was initialized*/
				/*lint -save -e645*/
				metaStatus = MetaWriteRecordBuffer(
									masterConHandle,
									META_DESC_FILE,
									msbBuffer,
									(XULONG)RecMitContextMsbLen,
									pMasterContext->contextMsbOff);
				/*lint -save +e645*/

				if(metaStatus != META_SUCCESS)
				{
					META_PRINT_FATAL_1(
								   "MetaMitFlushRecord: MetaWriteRecordBuffer"
								   " failed! metaStatus=0x%x",
								   metaStatus);
				}
			}
			pMasterContext->bMitMstrDescUpdated = XFALSE;
		}
	}

	metaStatus = MetaFlushRecordBuffer(masterConHandle, META_MIT_INDEX_FILE, &bBufferFlushed);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					  "Error in MetaMitFlushRecord(con=0x%lx): "
					  "MetaFlushRecordBuffer(META_MIT_INDEX_FILE) "
					  "returned status=%d",
					  masterConHandle,
					  metaStatus);
	}

	/*
		We want to backup in the following cases:
		1. MetaFlushRecordBuffer succeeded and buffer was flushed
		2. MetaFlushRecordBuffer failed
	*/
	if (	(bShouldBackup == XTRUE)
		&&	(	(bBufferFlushed == XTRUE)
			 ||	(metaStatus != META_SUCCESS)
			)
		)
	{
		/* backup descriptors file, ignore any error other than file system error */
		if ((metaStatus = MetaBufBackupFile(
									masterConHandle,
									META_MIT_INDEX_FILE,
									META_MIT_INDEX2_FILE,
									META_MIT_INDEX3_FILE)) == META_FAIL_FILE_SYSTEM)
		{
			META_PRINT_ERROR_2(
				"Error in MetaBufBackupFile(con=0x%lx): "
				"META_MIT_INDEX_FILE returned status=%d",
				masterConHandle,
				metaStatus);

		}
	}

	metaStatus = MetaFlushRecordBuffer(masterConHandle, META_MIT_ASSIGN_FILE, &bBufferFlushed);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					  "Error in MetaMitFlushRecord(con=0x%lx): "
					  "MetaFlushRecordBuffer(META_MIT_ASSIGN_FILE) "
					  "returned status=%d",
					  masterConHandle,
					  metaStatus);

	}

	/*
		We want to backup in the following cases:
		1. MetaFlushRecordBuffer succeeded and buffer was flushed
		2. MetaFlushRecordBuffer failed
	*/
	if (	(bShouldBackup == XTRUE)
		&&	(	(bBufferFlushed == XTRUE)
			 ||	(metaStatus != META_SUCCESS)
			)
		)
	{
		/* backup descriptors file, ignore any error other than file system error */
		if ((metaStatus = MetaBufBackupFile(
								masterConHandle,
								META_MIT_ASSIGN_FILE,
								META_MIT_ASSIGN2_FILE,
								META_MIT_ASSIGN3_FILE)) == META_FAIL_FILE_SYSTEM)
		{
			META_PRINT_ERROR_2(
				"Error in MetaBufBackupFile(con=0x%lx): "
				"META_MIT_ASSIGN_FILE returned status=%d",
				masterConHandle,
				metaStatus);
		}
	}
	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaMitDeleteFiles");

	META_STATUS		metaStatus;
	META_STATUS		tempStatus;

	META_PRINT_DEBUG_1(
				   "MetaMitDeleteFiles : dirHandle=0x%lx",
				   directoryHandle);

	metaStatus = MetaBufDeleteBufferByDir(directoryHandle,
										  META_MIT_INDEX_FILE);

	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					  "Error in MetaMitDeleteFiles(dir=%s): "
					  "MetaBufDeleteBufferByDir(META_MIT_INDEX_FILE) "
					  "returned status=%d",
					  (char*)directoryHandle,
					  metaStatus);
	}

	tempStatus = MetaBufDeleteBufferByDir(directoryHandle,
										  META_MIT_ASSIGN_FILE);

	if(tempStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					  "Error in MetaMitDeleteFiles(dir=%s): "
					  "MetaBufDeleteBufferByDir(META_MIT_ASSIGN_FILE) "
					  "returned status=%d",
					  (char*)directoryHandle,
					  tempStatus);
		metaStatus = tempStatus;
	}

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitCreateAssignMblock(
				META_CONTEXT			masterConHandle,
				META_PACKET_NUM 		refreshPacketNum,
				META_ASSIGNMENT 		firstAssign,
				META_FILE_OFF			firstAssignFileOff,
				META_FILE_OFF			firstValFileOff,
				META_MBLOCK_NUM 	   *pMblockNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMitCreateAssignMblock");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	META_MIT_ASSIGN_MBLOCK	newAssignMblock;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif


	META_PRINT_DEBUG_5(
				   "MetaMitCreateAssignMblock : "
				   "con=0x%lx, refreshPacketNum=%s, firstAssign=0x%lx, "
				   "firstAssignFileOff=%s, firstValFileOff=%s",
				   masterConHandle,
				   MetaUtlXi64ToHex(refreshPacketNum, hex64Buffer1),
				   firstAssign,
				   MetaUtlXi64ToHex(firstAssignFileOff, hex64Buffer2),
				   MetaUtlXi64ToHex(firstValFileOff, hex64Buffer3));

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitCreateAssignMblock: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
	  	  Initialize the new assign mblock.
		*/
		metaMitResetAssignMblock(&newAssignMblock);
		newAssignMblock.firstAssign				= firstAssign;
		newAssignMblock.firstAssignFileOff		= firstAssignFileOff;
		newAssignMblock.refreshPacketNum 		= refreshPacketNum;
		newAssignMblock.firstValFileOff			= firstValFileOff;
		metaStatus = metaMitGetNewAssignMblockNumber(
										pMasterContext,
						   				&(newAssignMblock.mblockNum));
	}

	if(metaStatus == META_SUCCESS)
	{
		/*the variable pMasterContext was initialized*/
		/*lint -save -e645*/
		metaStatus = metaMitWriteAssignMblock(
										pMasterContext,
										&newAssignMblock,
										XTRUE);
		/*lint -save +e645*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCreateAssignMblock: "
						   "metaMitWriteAssignMblock error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Change current and prev assign mblocks on the pMastercontext.
		*/
		pMasterContext->prevMitAssignMblock = pMasterContext->currentMitAssignMblock;
		pMasterContext->currentMitAssignMblock = newAssignMblock;

		/*
		  Set assignLastMblockNum field
		*/
		pMasterContext->assignLastMblockNum = newAssignMblock.mblockNum;

		/*
		  return mblock number allocated
		*/
		*pMblockNum = newAssignMblock.mblockNum;

		META_PRINT_DEBUG_2(
					   "MetaMitCreateAssignMblock : "
					   "con=0x%lx, NewMblockNumber=%d",
					   masterConHandle, *pMblockNum);

		META_PRINT_DEBUG_4(
					   "PrevAssign		mBlocknum=%d, Attr=0x%lx "
					   "CurrentAssign	mBlocknum=%d, Attr=0x%lx ",
					   pMasterContext->prevMitAssignMblock.mblockNum,
					   pMasterContext->prevMitAssignMblock.attributes,
					   pMasterContext->currentMitAssignMblock.mblockNum,
					   pMasterContext->currentMitAssignMblock.attributes);

		/*Set first NON GCED assign mblock for future use*/
		if(newAssignMblock.mblockNum == pMasterContext->assignFirstMblockNum)
		{
			pMasterContext->firstAssignNonGcedMblock = newAssignMblock;
		}
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitCreateIndexMblock(
				META_CONTEXT		masterConHandle,
				META_INDEX_NUM		firstIndEntry,
				META_FILE_OFF		firstIndexFileOff,
				META_MBLOCK_NUM	   *pMblockNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMitCreateIndexMblock");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	META_MIT_INDEX_MBLOCK	newIndMblock;


	META_PRINT_DEBUG_1(
				   "MetaMitCreateIndexMblock : con=0x%lx",
				   masterConHandle);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitCreateIndexMblock: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
	  	  Initialize the new index mblock.
		*/
		metaMitResetIndexMblock(&newIndMblock);
		newIndMblock.firstIndexEntry = firstIndEntry;
		newIndMblock.firstIndexFileOff = firstIndexFileOff;
		metaStatus = metaMitGetNewIndexMblockNumber(pMasterContext,
						   							&(newIndMblock.mblockNum));
	}

	if(metaStatus == META_SUCCESS)
	{
		/*the variable pMasterContext was initialized*/
		/*lint -save -e645*/
		metaStatus = metaMitWriteIndexMblock(pMasterContext,
									&newIndMblock,
									XTRUE);
		/*lint -save +e645*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitCreateIndexMblock: metaMitWriteIndexMblock error!");
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Change current and prev index mblocks on the pMastercontext.
		*/
		pMasterContext->prevMitIndexMblock = pMasterContext->currentMitIndexMblock;
		pMasterContext->currentMitIndexMblock = newIndMblock;

		/*
		  Set indexLastMblockNum field
		*/
		pMasterContext->indexLastMblockNum = newIndMblock.mblockNum;

		/*
		  return mblock number allocated
		*/
		*pMblockNum = newIndMblock.mblockNum;

		META_PRINT_DEBUG_2( "MetaMitCreateIndexMblock : "
									"con=0x%lx, NewMblockNumber=%d",
									masterConHandle, *pMblockNum);

		META_PRINT_DEBUG_4( "PrevInd		mBlocknum=%d, Attr=0x%lx "
									"CurrentInd		mBlocknum=%d, Attr=0x%lx ",
									pMasterContext->prevMitIndexMblock.mblockNum,
									pMasterContext->prevMitIndexMblock.attributes,
									pMasterContext->currentMitIndexMblock.mblockNum,
									pMasterContext->currentMitIndexMblock.attributes);

		/*Set first NON GCED index mblock for future use*/
		if(newIndMblock.mblockNum == pMasterContext->indexFirstMblockNum)
		{
			pMasterContext->firstIndexNonGcedMblock = newIndMblock;
		}
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitSetAssignMblockProperties(
				META_CONTEXT					masterConHandle,
				const META_MIT_ASSIGN_MBLOCK   *pMblock)

{
	META_DEBUG_DEFINE_FUNC("MetaMitSetAssignMblockProperties");

	META_STATUS					metaStatus;
	MIT_MASTER_CONTEXT	   	   *pMasterContext;


	META_PRINT_DEBUG_1(
				   "MetaMitSetAssignMblockProperties con=0x%lx:",
				   masterConHandle);

	metaMitPrintAssignMblock(pMblock);
	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitSetAssignMblockProperties: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitWriteAssignMblock(pMasterContext,
											  pMblock,
											  XFALSE);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitSetAssignMblockProperties: "
						   "metaMitWriteAssignMblock error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitUpdateAssignMblockInCache(pMasterContext,
										 			  pMblock);
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitSetIndexMblockProperties(
				META_CONTEXT					masterConHandle,
				const META_MIT_INDEX_MBLOCK	   *pMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitSetIndexMblockProperties");

	META_STATUS					metaStatus;
	MIT_MASTER_CONTEXT	   	   *pMasterContext;


	META_PRINT_DEBUG_1(
				   "MetaMitSetIndexMblockProperties : con=0x%lx",
				   masterConHandle);

	metaMitPrintIndexMblock(pMblock);

	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitSetIndexMblockProperties: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitWriteIndexMblock(pMasterContext,
										   pMblock,
										   XFALSE);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitSetIndexMblockProperties: "
						   "metaMitWriteIndexMblock error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitUpdateIndexMblockInCache(pMasterContext,
													 pMblock);
	}


	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetLastAssignMblockByMaster(
				META_CONTEXT				masterConHandle,
				META_MIT_ATTRIBUTES			positiveAttributes,
				META_MIT_ATTRIBUTES			negativeAttributes,
				META_MIT_ASSIGN_MBLOCK	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastAssignMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetLastAssignMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetLastAssignMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetLastAssignMblock(masterConInfo.playConHandle,
												positiveAttributes,
												negativeAttributes,
												pAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetLastAssignMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastAssignMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetLastAssignMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetLastAssignMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		metaStatus = metaMitSearchForAssignMblock(pMasterContext,
					 playConHandle,
					 positiveAttributes,
					 negativeAttributes,
					 pMasterContext->assignLastMblockNum,
					 pMasterContext->assignFirstMblockNum,
					 SEARCH_DIRECTION_BACKWARD,
					 pAssignMblock);
		/*lint -save +e644*/

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_WARN_0(
						   "MetaMitGetLastAssignMblock: "
						   "metaMitSearchForAssignMblock error!");
		}
	}

	META_PRINT_DEBUG_5(
				   "MetaMitGetLastAssignMblock : playCon=0x%lx,"
				   " positiveAttributes=0x%lx, negativeAttributes=0x%lx,"
				   " Returns Status[0x%x], mBlockNum[%u]",
				   playConHandle,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pAssignMblock->mblockNum);

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetLastIndexMblockByMaster(
				META_CONTEXT				masterConHandle,
				META_MIT_ATTRIBUTES			positiveAttributes,
				META_MIT_ATTRIBUTES			negativeAttributes,
				META_MIT_INDEX_MBLOCK  	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastIndexMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetLastIndexMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetLastIndexMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetLastIndexMblock(masterConInfo.playConHandle,
											 positiveAttributes,
											 negativeAttributes,
											 pIndexMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetLastIndexMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_INDEX_MBLOCK  *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastIndexMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetLastIndexMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetLastIndexMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		metaStatus = metaMitSearchForIndexMblock(
										pMasterContext,
										playConHandle,
										positiveAttributes,
										negativeAttributes,
										pMasterContext->indexLastMblockNum,
										pMasterContext->indexFirstMblockNum,
										SEARCH_DIRECTION_BACKWARD,
										pIndexMblock);
		/*lint -save +e644*/

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_WARN_0(
						   "MetaMitGetLastIndexMblock: "
						   "metaMitSearchForIndexMblock error!");
		}
	}

	META_PRINT_DEBUG_5(
				   "MetaMitGetLastIndexMblock : playCon=0x%lx,"
				   " positiveAttributes=0x%lx, negativeAttributes=0x%lx,"
				   " Returns Status[0x%x], mBlockNum[%u]",
				   playConHandle,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pIndexMblock->mblockNum);


	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetFirstAssignMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetFirstAssignMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetFirstAssignMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetFirstAssignMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetFirstAssignMblock(masterConInfo.playConHandle,
												 positiveAttributes,
												 negativeAttributes,
												 pAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetFirstAssignMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetFirstAssignMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetFirstAssignMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetFirstAssignMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		metaStatus = metaMitSearchForAssignMblock(pMasterContext,
										   playConHandle,
										   positiveAttributes,
										   negativeAttributes,
										   pMasterContext->assignFirstMblockNum,
										   pMasterContext->assignLastMblockNum,
										   SEARCH_DIRECTION_FORWARD,
										   pAssignMblock);
		/*lint -save +e644*/

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_WARN_0(
						   "MetaMitGetFirstAssignMblock: "
						   "metaMitSearchForAssignMblock error!");
		}
	}

	META_PRINT_TRACE_5(
				   "MetaMitGetFirstAssignMblock : playCon=0x%lx,"
				   " positiveAttributes=0x%lx, negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pAssignMblock->mblockNum);


	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetFirstIndexMblockByMaster(
				META_CONTEXT			masterConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_INDEX_MBLOCK  *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetFirstIndexMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetFirstIndexMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetFirstIndexMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetFirstIndexMblock(masterConInfo.playConHandle,
											  positiveAttributes,
											  negativeAttributes,
											  pIndexMblock);
		/*lint -save +e644*/
	}


	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetFirstIndexMblock(
				META_CONTEXT			playConHandle,
				META_MIT_ATTRIBUTES		positiveAttributes,
				META_MIT_ATTRIBUTES		negativeAttributes,
				META_MIT_INDEX_MBLOCK  *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetFirstIndexMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetFirstIndexMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetFirstIndexMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		metaStatus = metaMitSearchForIndexMblock(pMasterContext,
										playConHandle,
										positiveAttributes,
										negativeAttributes,
										pMasterContext->indexFirstMblockNum,
										pMasterContext->indexLastMblockNum,
										SEARCH_DIRECTION_FORWARD,
										pIndexMblock);
		/*lint -save +e644*/

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_WARN_0(
						   "MetaMitGetFirstIndexMblock: "
						   "metaMitSearchForIndexMblock error!");
		}
	}

	META_PRINT_TRACE_5(
				   "MetaMitGetFirstIndexMblock : playCon=0x%lx,"
				   " positiveAttributes=0x%lx, negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pIndexMblock->mblockNum);


	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				assignByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblockByOffsetByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetAssignMblockByOffsetByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblockByOffset: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	/* OHAD - TBD, we need to check if the relevan offset is cached in pMAsterContext as current/prev/last */
	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetAssignMblockByOffset(masterConInfo.playConHandle,
												 	assignByteOffset,
												 	pAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				assignByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblockByOffset");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_ASSIGN_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pAssignMblock);

	bFound = XFALSE;

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitGetAssignMblockByOffset: MetaUtlGetPlayContextInfo error!");

	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
										 &pMasterContext);

	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitGetAssignMblockByOffset: metaMitGetMasterContext error!");

	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstAssignNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&assignByteOffset, &(pMasterContext->firstAssignNonGcedMblock.firstAssignFileOff)))
	  )
	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstAssignNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   "MetaMitGetAssignMblockByOffset :"
					   " playCon=0x%lx, assignByteOffset=%s,"
					   " Start searching from mBlockNum[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(assignByteOffset, hex64Buffer),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->assignFirstMblockNum;
	}


	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext(	playConHandle,
											META_NULL_HANDLE,
		 									&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&assignByteOffset, &(pPlayContext->currentMitAssignMblock.firstAssignFileOff)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		if (!XI64GR(&assignByteOffset, &(pPlayContext->currentMitAssignMblock.lastAssignFileOff)))
		{
			*pAssignMblock = pPlayContext->currentMitAssignMblock;
			bFound = XTRUE;
		}
		else
		{
			/*	start scannig from the current mblock */
			currentMblockNum = pPlayContext->currentMitAssignMblock.mblockNum;
		}
	}

	/*
	  Search the mblock
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	while(	(currentMblockNum <= pMasterContext->assignLastMblockNum)
			&&	(metaStatus == META_SUCCESS)
	 		&&	(bFound == XFALSE))
	 /*lint -save +e644*/
	{
		metaStatus = MetaMitGetAssignMblock(playConHandle,
											currentMblockNum,
											&currMblockInfo);

		if(metaStatus == META_SUCCESS)
		{
			/* firstAssignFileOff and lastAssignFileOff are inclusive */
			/*lint -esym(960,12.4) Suppressing MISRA warning 12.4 as XI64GR has no side-effects. */
			if(		(XI64GE(&assignByteOffset, &(currMblockInfo.firstAssignFileOff)))
				&&	!(XI64GR(&assignByteOffset, &(currMblockInfo.lastAssignFileOff)))
			  )
			{
				*pAssignMblock = currMblockInfo;
				bFound = XTRUE;
			}
			/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblockByOffset: "
						   "MetaMitGetAssignMblock error!");
		}
		currentMblockNum++;
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(pAssignMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  Update current assign mblock on the play context
		*/
		metaStatus = metaMitSetCurrentAssignMblock(playConHandle,
												   pAssignMblock);
	}

META_EXIT_POINT:
	META_PRINT_TRACE_4(
				   "MetaMitGetAssignMblockByOffset :"
				   " playCon=0x%lx, assignByteOffset=%s,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(assignByteOffset, hex64Buffer),
				   metaStatus,
				   pAssignMblock->mblockNum);



	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByValueOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				valueByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblockByValueOffsetByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetAssignMblockByValueOffsetByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblockByValueOffsetByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetAssignMblockByValueOffset(masterConInfo.playConHandle,
												 		 valueByteOffset,
												 		 pAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByValueOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				valueByteOffset,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblockByValueOffset");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_ASSIGN_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
#endif


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pAssignMblock);

	bFound = XFALSE;

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitGetAssignMblockByValueOffset: MetaUtlGetPlayContextInfo error!");
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
										 &pMasterContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"MetaMitGetAssignMblockByValueOffset: metaMitGetMasterContext error!");

	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstAssignNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&valueByteOffset, &(pMasterContext->firstAssignNonGcedMblock.firstValFileOff)))
	  )
 	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstAssignNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   "MetaMitGetAssignMblockByValueOffset :"
					   " playCon=0x%lx, valueByteOffset=%s,"
					   " Start searching from mBlockNum[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(valueByteOffset, hex64Buffer),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->assignFirstMblockNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext( playConHandle,
											META_NULL_HANDLE,
											&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&valueByteOffset, &(pPlayContext->currentMitAssignMblock.firstValFileOff)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		if (!XI64GR(&valueByteOffset, &(pPlayContext->currentMitAssignMblock.lastValFileOff)))
		{
			*pAssignMblock = pPlayContext->currentMitAssignMblock;
			bFound = XTRUE;
		}
		else
		{
			/*	start scannig from the current mblock */
			currentMblockNum = pPlayContext->currentMitAssignMblock.mblockNum;
		}
	}

	/*
	  Search the mblock
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/*currentMblockNum was initilized before */
	while (	(currentMblockNum <= pMasterContext->assignLastMblockNum)
	   		&&	(metaStatus == META_SUCCESS)
	   		&&	(bFound == XFALSE))
	/*lint -save +e644*/
	{
		metaStatus = MetaMitGetAssignMblock(playConHandle,
											currentMblockNum,
											&currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			/* firstAssignFileOff and lastAssignFileOff are inclusive */
			/*lint -esym(960,12.4) Suppressing MISRA warning 12.4 as XI64GR has no side-effects. */
			if(		(XI64GE(&valueByteOffset, &(currMblockInfo.firstValFileOff)))
				&&	!(XI64GR(&valueByteOffset, &(currMblockInfo.lastValFileOff)))
			  )
			{
				*pAssignMblock = currMblockInfo;
				bFound = XTRUE;
			}
			/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblockByValueOffset: "
						   "MetaMitGetAssignMblock error!");
		}
		currentMblockNum++;
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(pAssignMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  Update current assign mblock on the play context
		*/
		metaStatus = metaMitSetCurrentAssignMblock(playConHandle,
												   pAssignMblock);
	}

META_EXIT_POINT:
	META_PRINT_TRACE_4(
				   "MetaMitGetAssignMblockByValueOffset :"
				   " playCon=0x%lx, valueByteOffset=%s,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(valueByteOffset, hex64Buffer),
				   metaStatus,
				   pAssignMblock->mblockNum);



	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblockByPacket(
				META_CONTEXT				playConHandle,
				META_PACKET_NUM 			packetNum,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)

{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblockByPacket");

	META_STATUS 			metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM 		currentMblockNum;
	META_MIT_ASSIGN_MBLOCK	prevMblockInfo;
	META_MIT_ASSIGN_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pAssignMblock);
	metaMitResetAssignMblock(&prevMblockInfo);
	metaMitResetAssignMblock(&currMblockInfo);

	bFound = XFALSE;

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,"MetaMitGetAssignMblockByPacket: MetaUtlGetPlayContextInfo error!");

	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);

	META_GO_FATAL_0(metaStatus == META_SUCCESS,"MetaMitGetAssignMblockByPacket: metaMitGetMasterContext error!");


	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstAssignNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&packetNum, &(pMasterContext->firstAssignNonGcedMblock.refreshPacketNum)))
	  )
	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstAssignNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   "MetaMitGetAssignMblockByPacket :"
					   " playCon=0x%lx, packetNum=%s,"
					   " Start searching from mBlockNum[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(packetNum, hex64Buffer1),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->assignFirstMblockNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext( playConHandle,
											META_NULL_HANDLE,
											&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&packetNum, &(pPlayContext->currentMitAssignMblock.refreshPacketNum)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		currentMblockNum = pPlayContext->currentMitAssignMblock.mblockNum;
	}

	/*
	  Search the mblock
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	while(	(currentMblockNum <= pMasterContext->assignLastMblockNum)
	   		&&	(metaStatus == META_SUCCESS)
	  	 	&&	(bFound == XFALSE))
	/*lint -save +e644*/
	{
		metaStatus = MetaMitGetAssignMblock(playConHandle,
											currentMblockNum,
											&currMblockInfo);

		META_PRINT_TRACE_3( "MetaMitGetAssignMblockByPacket currentMblockNum=%d,packetNum=%s,refreshPacketNum=%s",
					currentMblockNum,
					MetaUtlXi64ToHex(packetNum, hex64Buffer1),
					MetaUtlXi64ToHex(currMblockInfo.refreshPacketNum, hex64Buffer2));

		if(metaStatus == META_SUCCESS)
		{
			if(XI64GR(&packetNum, &(currMblockInfo.refreshPacketNum)))
			{
				/*
				  packetNum is greater then refresh packet number in iMblock.
				  save iMblock as prev and continue to the next iteration.
				*/
				prevMblockInfo = currMblockInfo;
			}
			else if(!XI64GE(&packetNum, &(currMblockInfo.refreshPacketNum)))
			{
				if(currentMblockNum == pMasterContext->assignFirstMblockNum)
				{
					/*
					  The Mblock requested is before the first one
					  Return an invalid Mblock
					*/
					metaStatus = META_FAILURE;
					pAssignMblock->mblockNum = META_INVALID_MBLOCK_NUM;

					META_PRINT_ERROR_2(
						"MetaMitGetAssignMblockByPacket: Packet[%s]"
						"Is before first packet of first Mblock[%s]",
						MetaUtlXi64ToHex(packetNum, hex64Buffer1),
						MetaUtlXi64ToHex(currMblockInfo.refreshPacketNum, hex64Buffer2));
				}
				else
				{
					/*
					  packetNum is lower then refresh packet number in iMblock
					  so it is located before iMblock OR between iMblock and prev Mblock
					  so return prev Mblock.
					*/
					/*lint -save -e644*/
					/*the variable prevMblockInfo was initialized*/
					*pAssignMblock = prevMblockInfo;
					/*lint -save +e644*/
					bFound = XTRUE;
				}
			}
			else
			{
				/*
				  packetNum is equal to refresh packet number in iMblock
				  so return it.
				*/
				*pAssignMblock = currMblockInfo;
				bFound = XTRUE;
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblockByPacket: "
						   "MetaMitGetAssignMblock error!");
		}
		currentMblockNum++;
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(bFound == XFALSE)
	  )
	{
		/*
		  In case packet number wasn't found till the last mblock,
		  we treat last mblock as it has an infinite end packet.
		*/
		*pAssignMblock = prevMblockInfo;
		bFound = XTRUE;
	}

	if(bFound == XFALSE)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					   "MetaMitGetAssignMblockByPacket:"
					   " Mblock for PacketNum[%s] didn't Found!"
					   " metaStatus[0x%x]",
					   MetaUtlXi64ToHex(packetNum, hex64Buffer1),
					   metaStatus);
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(pAssignMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  Update current assign mblock on the play context
		*/
		metaStatus = metaMitSetCurrentAssignMblock(playConHandle,
												   pAssignMblock);
	}
META_EXIT_POINT:

	META_PRINT_DEBUG_4(
				   "MetaMitGetAssignMblockByPacket :"
				   " playCon=0x%lx, packetNum=%s,"
				   " Returns Status[0x%x], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(packetNum, hex64Buffer1),
				   metaStatus,
				   pAssignMblock->mblockNum);




	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			mblockNum,
				META_MIT_ASSIGN_MBLOCK 	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetAssignMblock");

	META_STATUS				metaStatus;
	XUCHAR					msbBuffer[100];
	MIT_MASTER_CONTEXT	   *pMasterContext;
	META_FILE_OFF			readFileOffset;
	XI64					mBlockMsbLen64;
	XI64					mBlockNum64;
	XI64					endReadPos64;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pAssignMblock);

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetAssignMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, print failure on error.
		 */
		 metaStatus = metaMitGetPlayContext(playConHandle,
		 							 		META_NULL_HANDLE,
		 							 		&pPlayContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblock: "
						   "metaMitGetPlayContext error!");
		}

	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Try to load the mblock from context's cache
		*/
		/*lint -save -e644*/
		/*the variable pPlayContext was initialized*/
		metaMitGetAssignMblockFromCache(pPlayContext,
										pMasterContext,
										mblockNum,
										pAssignMblock);
		/*lint -save +e644*/
	}

	/*
	  In case target mblock wasn't exists in the cache, read it from file.
	*/
	if(		(metaStatus == META_SUCCESS)
		&&	(pAssignMblock->mblockNum == META_INVALID_MBLOCK_NUM))
	{
		/*
		  Compute target entry offset in the file
		*/
		XI64SetLong(&mBlockMsbLen64, 0, (XULONG)pMasterContext->assignMblockMsbLen);
		XI64SetLong(&mBlockNum64, 0, MBLOCK_NUM_BASE_OFFSET((XULONG)mblockNum));
		XI64Mul(&readFileOffset, &mBlockMsbLen64, &mBlockNum64);

		if(metaStatus == META_SUCCESS)
		{
			XI64Add(&endReadPos64, &readFileOffset, &mBlockMsbLen64);
			metaStatus = MetaWindowPlayBuffer(playConHandle,
											  META_MIT_ASSIGN_FILE,
											  readFileOffset,
											  endReadPos64);

		}

		/*
		  Read the relevant entry from file.
		*/
		metaStatus = MetaReadPlayBuffer(playConHandle,
										META_MIT_ASSIGN_FILE,
										msbBuffer,
										(XULONG)pMasterContext->assignMblockMsbLen,
										readFileOffset);

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetAssignMblock:"
						   " MetaReadPlayBuffer error!");
		}

		if(metaStatus == META_SUCCESS)
		{
			/*
			  Convert the From to MSB format.
			*/
			metaStatus = MetaUtlMsbToStruct(
								msbBuffer,
								&pMasterContext->assignMblockMsbHead[1],
								(unsigned int)(pMasterContext->assignMblockMsbHead[0]),
								pAssignMblock,
								assignMblockFieldDescs);

			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitGetAssignMblock:"
							   " Descriptor MSB error!");
			}
		}

		if(metaStatus == META_SUCCESS)
		{
			metaStatus = metaMitComputeAssignMblockExtFields(pAssignMblock,
															 pMasterContext);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitGetAssignMblock:"
							   " metaMitComputeAssignMblockExtFields error!");
			}
		}
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetNextAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pNextAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetNextAssignMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pNextAssignMblock);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetNextAssignMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetNextAssignMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  In case this is not the last Mblock, search for the next one.
		*/
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		if(curMblockNum < pMasterContext->assignLastMblockNum)
		/*lint -save +e644*/
		{
			metaStatus = metaMitSearchForAssignMblock(
							pMasterContext,
							playConHandle,
							positiveAttributes,
							negativeAttributes,
							(META_MBLOCK_NUM)(curMblockNum+1U),
							pMasterContext->assignLastMblockNum,
							SEARCH_DIRECTION_FORWARD,
							pNextAssignMblock);

			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_WARN_0(
							   "MetaMitGetNextAssignMblock: "
							   "metaMitSearchForAssignMblock error!");
			}
		}
	}

#ifdef	GET_NEXT_PREV_MOVE_CURRENT
	if(		(metaStatus == META_SUCCESS)
		&&	(pNextAssignMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  In case no mblock skipped, Update current assign mblock on the play context
		*/
		if((pNextAssignMblock->mblockNum-1U) == curMblockNum)
		{
			metaStatus = metaMitSetCurrentAssignMblock(playConHandle,
													   pNextAssignMblock);
		}
	}
#endif

	META_PRINT_TRACE_6(
				   "MetaMitGetNextAssignMblock : playCon=0x%lx,"
				   " curMblockNum=%d, positiveAttributes=0x%lx,"
				   " negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   curMblockNum,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pNextAssignMblock->mblockNum);



	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetNextAssignMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pNextAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetNextAssignMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetPrevAssignMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetPrevAssignMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetNextAssignMblock(masterConInfo.playConHandle,
												curMblockNum,
												positiveAttributes,
												negativeAttributes,
												pNextAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetPrevAssignMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pPrevAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetPrevAssignMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Reset pAssignMblock to default values
	*/
	metaMitResetAssignMblock(pPrevAssignMblock);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetPrevAssignMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetPrevAssignMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  In case this is not the first Mblock, search for the prev one.
		*/
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		if(curMblockNum > pMasterContext->assignFirstMblockNum)
		/*lint -save +e644*/
		{
			metaStatus = metaMitSearchForAssignMblock(pMasterContext,
						 playConHandle,
						 positiveAttributes,
						 negativeAttributes,
						 (META_MBLOCK_NUM)(curMblockNum-1U),
						 pMasterContext->assignFirstMblockNum,
						 SEARCH_DIRECTION_BACKWARD,
						 pPrevAssignMblock);

			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_WARN_0(
							   "MetaMitGetPrevAssignMblock: "
							   "metaMitSearchForAssignMblock error!");
			}
		}
	}

#ifdef	GET_NEXT_PREV_MOVE_CURRENT
	if(		(metaStatus == META_SUCCESS)
		&&	(pPrevAssignMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  In case no mblock skipped, update current assign  mblock on the paly context
		*/
		if((pPrevAssignMblock->mblockNum+1U) == curMblockNum)
		{
			metaStatus = metaMitSetCurrentAssignMblock(playConHandle,
													   pPrevAssignMblock);
		}
	}
#endif

	META_PRINT_TRACE_6(
				   "MetaMitGetPrevAssignMblock : playCon=0x%lx,"
				   " curMblockNum=%d, positiveAttributes=0x%lx,"
				   " negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   curMblockNum,
				   playConHandle,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pPrevAssignMblock->mblockNum);

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetPrevAssignMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_ASSIGN_MBLOCK 	   *pPrevAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetPrevAssignMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0(
					   "MetaMitGetPrevAssignMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetPrevAssignMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetPrevAssignMblock(masterConInfo.playConHandle,
												curMblockNum,
												positiveAttributes,
												negativeAttributes,
												pPrevAssignMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);

}


/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByOffsetByMaster(
				META_CONTEXT				masterConHandle,
				META_FILE_OFF				byteOffset,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetIndexMblockByOffsetByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;



	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetIndexMblockByOffsetByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetIndexMblockByOffsetByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetIndexMblockByOffset(masterConInfo.playConHandle,
												 byteOffset,
												 pIndexMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByOffset(
				META_CONTEXT				playConHandle,
				META_FILE_OFF				byteOffset,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetIndexMblockByOffset");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_INDEX_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
#endif


	/*
	  Reset pIndexMblock to default values
	*/
	metaMitResetIndexMblock(pIndexMblock);

	bFound = XFALSE;

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,"MetaMitGetIndexMblockByOffset: MetaUtlGetPlayContextInfo error!");
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
										 &pMasterContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,"MetaMitGetIndexMblockByOffset: metaMitGetMasterContext error!");

	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstIndexNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&byteOffset, &(pMasterContext->firstIndexNonGcedMblock.firstIndexFileOff)))
	  )
	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstIndexNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   "MetaMitGetIndexMblockByOffset :"
					   " playCon=0x%lx, byteOffset=%s,"
					   " Start searching from mBlockNum[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(byteOffset, hex64Buffer1),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->indexFirstMblockNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext(	playConHandle,
											META_NULL_HANDLE,
		 									&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&byteOffset, &(pPlayContext->currentMitIndexMblock.firstIndexFileOff)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		if (!XI64GR(&byteOffset, &(pPlayContext->currentMitIndexMblock.lastIndexFileOff)))
		{
			*pIndexMblock = pPlayContext->currentMitIndexMblock;
			bFound = XTRUE;
		}
		else
		{
			/*	start scannig from the current mblock */
			currentMblockNum = pPlayContext->currentMitIndexMblock.mblockNum;
		}
	}

	/*
	  Search the mblock
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	while(	(currentMblockNum <= pMasterContext->indexLastMblockNum)
	   	&&	(metaStatus == META_SUCCESS)
	   	&&	(bFound == XFALSE))
	/*lint -save +e644*/
	{
		metaStatus = MetaMitGetIndexMblock(playConHandle,
										 currentMblockNum,
										 &currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			/* firstIndexFileOff and lastIndexFileOff are inclusive */
			/*lint -esym(960,12.4) Suppressing MISRA warning 12.4 as XI64GR has no side-effects. */
			if(		(XI64GE(&byteOffset, &(currMblockInfo.firstIndexFileOff)))
				&&	!(XI64GR(&byteOffset, &(currMblockInfo.lastIndexFileOff)))
			  )
			{
				*pIndexMblock = currMblockInfo;
				bFound = XTRUE;
			}
			else
			{
				/* Print Corresponding status*/
				META_PRINT_TRACE_4(
							   "MetaMitGetIndexMblockByOffset: Skipping mBlock[%d], "
							   "currMblockInfo.firstIndexFileOff=%s, "
							   "currMblockInfo.lastIndexFileOff=%s "
							   "pMasterContext->indexLastMblockNum = %d",
							   currMblockInfo.mblockNum,
							   MetaUtlXi64ToHex(currMblockInfo.firstIndexFileOff, hex64Buffer1),
							   MetaUtlXi64ToHex(currMblockInfo.lastIndexFileOff, hex64Buffer2),
							   pMasterContext->indexLastMblockNum);
			}
			/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
		}
		else
		{
			META_PRINT_FATAL_0(
						   "MetaMitGetIndexMblockByOffset: "
						   "MetaMitGetIndexMblock error!");
		}
		currentMblockNum++;
	}

	if(		(metaStatus == META_SUCCESS)
		&&	(pIndexMblock->mblockNum != META_INVALID_MBLOCK_NUM)
	  )
	{
		/*
		  update current index mblock on the paly context
		*/
 		metaStatus = metaMitSetCurrentIndexMblock(playConHandle, pIndexMblock);
	}

META_EXIT_POINT:

	META_PRINT_TRACE_4(
				   "MetaMitGetIndexMblockByOffset :"
				   " playCon=0x%lx, byteOffset=%s,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(byteOffset, hex64Buffer1),
				   metaStatus,
				   pIndexMblock->mblockNum);


	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByPacket(
				META_CONTEXT				playConHandle,
				META_PACKET_NUM				packetNum,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetIndexMblockByPacket");

	META_STATUS 			tmpStatus;
	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_INDEX_MBLOCK	prevMblockInfo;
	META_MIT_INDEX_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	/*
	  Reset pIndexMblock to default values
	*/
	metaMitResetIndexMblock(pIndexMblock);
	metaMitResetIndexMblock(&prevMblockInfo);
	metaMitResetIndexMblock(&currMblockInfo);

	bFound = XFALSE;


	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_1(metaStatus == META_SUCCESS,
					"con=0x%lx MetaUtlGetPlayContextInfo error!",
					playConHandle);

	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
										 &pMasterContext);

	META_GO_FATAL_1(metaStatus == META_SUCCESS,
						"con=0x%lx metaMitGetMasterContext error!",
						playConHandle);

	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstIndexNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&packetNum, &(pMasterContext->firstIndexNonGcedMblock.firstIndexPacket)))
	  )
	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstIndexNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   " playCon=0x%lx, packetNum=%s,"
					   " Start searching from mblock[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(packetNum, hex64Buffer1),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->indexFirstMblockNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext(	playConHandle,
											META_NULL_HANDLE,
		 									&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitAssignMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&packetNum, &(pPlayContext->currentMitIndexMblock.firstIndexPacket)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		if (!XI64GR(&packetNum, &(pPlayContext->currentMitIndexMblock.lastIndexPacket)))
		{
			*pIndexMblock = pPlayContext->currentMitIndexMblock;
			bFound = XTRUE;
		}
		else
		{
			/*	start scannig from the current mblock */
			currentMblockNum = pPlayContext->currentMitIndexMblock.mblockNum;
		}
	}
	/*
	  Search the mblock
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	while(	(currentMblockNum <= pMasterContext->indexLastMblockNum)
	   	&&	(metaStatus == META_SUCCESS)
	   	&&	(bFound == XFALSE))

	/*lint -save +e644*/
	{
		metaStatus = MetaMitGetIndexMblock(playConHandle,
										 currentMblockNum,
										 &currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			if(XI64GR(&packetNum, &(currMblockInfo.lastIndexPacket)))
			{
				/*
				  packetNum is greater then last packet in iMblock.
				  save iMblock as prev and continue to the next iteration.
				*/
				prevMblockInfo = currMblockInfo;
			}
			else if(!XI64GE(&packetNum, &(currMblockInfo.firstIndexPacket)))
			{
				if(currentMblockNum == pMasterContext->indexFirstMblockNum)
				{
					/*  if there are no valid mblocks as can happen in prepare-free-prepare */
					if (MetaUtlTestInvalidUI64(&(currMblockInfo.firstIndexPacket)))
					{
						META_PRINT_DEBUG_0(
								"MetaMitGetIndMblockByPacket: there is no valid"
								" Mblock");
						metaStatus = META_FAIL_FILE_NOT_FOUND;
					}
					/*
					  The Mblock requested is before the first one
					  Return an invalid Mblock
					*/
					else
					{
						META_PRINT_WARN_2(
							"MetaMitGetIndMblockByPacket: Packet[%s] "
							"Is before first packet of first Mblock[%s] "
							"Returning an INVALID packet number",
							MetaUtlXi64ToHex(packetNum, hex64Buffer1),
							MetaUtlXi64ToHex(currMblockInfo.firstIndexPacket, hex64Buffer2));
						*pIndexMblock = currMblockInfo;
						metaStatus = META_WARN_BEFORE_BEGIN;
					}
				}
				else
				{
					/*
					  packetNum is lower  than first and last packet in currMblockInfo
					  so it is located between currMblockInfo and prev Mblock
					  so return prev Mblock.
					*/
					/*lint -save -e644*/
					/*the variable prevMblockInfo was initialized*/
					*pIndexMblock = prevMblockInfo;
					/*lint -save +e644*/
					bFound = XTRUE;
				}
			}
			else
			{
				/*
				  packetNum is lower  than last packet in currMblockInfo
				  and greather then first packet in currMblockInfo
				  so return it.
				*/
				*pIndexMblock = currMblockInfo;
				bFound = XTRUE;
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_2(
						   "con=0x%lx "
						   "MetaMitGetIndexMblock failed, metaStatus[0x%x]!",
						   playConHandle,
						   metaStatus);
		}
		currentMblockNum++;
	}

	if(		(bFound == XFALSE)
		&&	(metaStatus == META_SUCCESS)
	  )
	{
		/*
			We didn't find the mblock.  If we have searched all
			mblocks, that means that the value passed was
			AFTER_END.  Still return the last mblock we found.
			We add 1 to the indexLastMblockNum because of the for loop.
		*/
		if (currentMblockNum == (pMasterContext->indexLastMblockNum + 1U))
		{
			metaStatus = META_WARN_AFTER_END;
			/*lint -save -e771*/
			*pIndexMblock = currMblockInfo;
			/*lint -save +e771*/
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		META_PRINT_WARN_2(
					   "con=0x%lx Mblock for PacketNum[%s] "
					   "not Found!",
					   playConHandle,
					   MetaUtlXi64ToHex(packetNum, hex64Buffer1));

	}

	if(		(	 (metaStatus == META_SUCCESS)
			  || (metaStatus == META_WARN_BEFORE_BEGIN)
	   		  || (metaStatus == META_WARN_AFTER_END)
			)
		&&	(pIndexMblock->mblockNum != META_INVALID_MBLOCK_NUM)
	  )
	{
		/*
		  update current index mblock on the paly context
		*/
		tmpStatus = metaMitSetCurrentIndexMblock(playConHandle, pIndexMblock);
		if(tmpStatus != META_SUCCESS)
		{
			metaStatus = tmpStatus;
			META_PRINT_ERROR_1(
					   "con=0x%lx "
					   "metaMitSetCurrentIndexMblock failed!",
					   playConHandle);
		}
	}

META_EXIT_POINT:

	META_PRINT_DEBUG_4(
				   " playCon=0x%lx, packetNum=%s,"
				   " Returns Status[0x%x], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(packetNum, hex64Buffer1),
				   metaStatus,
				   pIndexMblock->mblockNum);

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetIndexMblockByTime(
				META_CONTEXT				playConHandle,
				META_TIME					searchTime,
				META_MIT_INDEX_MBLOCK	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetIndexMblockByTime");

	META_STATUS 			tmpStatus;
	META_STATUS 			metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM 		currentMblockNum;
	META_MIT_INDEX_MBLOCK	prevMblockInfo;
	META_MIT_INDEX_MBLOCK	currMblockInfo;
	XBOOL					bFound;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif


	/*
	  Reset pIndexMblock to default values
	*/
	metaMitResetIndexMblock(pIndexMblock);
	metaMitResetIndexMblock(&prevMblockInfo);
	metaMitResetIndexMblock(&currMblockInfo);

	bFound = XFALSE;

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle,
										   &playConInfo);
	META_GO_FATAL_1(metaStatus == META_SUCCESS,
					"con=0x%lx: MetaUtlGetPlayContextInfo error!",
					playConHandle);
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
	META_GO_FATAL_1(metaStatus == META_SUCCESS,
					"con=0x%lx metaMitGetMasterContext error!",
					playConHandle);

	/*
	  For better performance (especially in RB functionality), we are validating if we HAVE to
	  start the searching from the first mblock.
	*/
	/*lint -save -e644*/
	/*the variable pMasterContext was initialized*/
	/* the below condition doesn't have side effect in the right hand */
	/*lint -save -esym(960, 12.4) */
	if(		(pMasterContext->firstIndexNonGcedMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&searchTime, &(pMasterContext->firstIndexNonGcedMblock.firstIndexTime)))
	  )
	/*lint +esym(960,12.4) Re-enabling MISRA warning 12.4. */
	/*lint -save +e644*/
	{
		currentMblockNum = pMasterContext->firstIndexNonGcedMblock.mblockNum;
		META_PRINT_TRACE_3(
					   " playCon=0x%lx, searchTime=%s,"
					   " Start searching from mBlockNum[%u]",
					   playConHandle,
					   MetaUtlXi64ToHex(searchTime, hex64Buffer1),
					   currentMblockNum);
	}
	else
	{
		currentMblockNum = pMasterContext->indexFirstMblockNum;
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetPlayContext(	playConHandle,
											META_NULL_HANDLE,
		 									&pPlayContext);
	}

	/* firstAssignFileOff and lastAssignFileOff are inclusive */
	/*lint -save -e645 -e644 -esym(960, 12.4) the variable pPlayContext was initialized, the below condition doesn't have side effect in the right hand */
	if (	(metaStatus == META_SUCCESS)
		&&	(pPlayContext->currentMitIndexMblock.mblockNum != META_INVALID_MBLOCK_NUM)
		&&	(XI64GE(&searchTime, &(pPlayContext->currentMitIndexMblock.firstIndexTime)))
		)
		/*lint +e645 +e644 +esym(960, 12.4) */
	{
		if (!XI64GR(&searchTime, &(pPlayContext->currentMitIndexMblock.lastIndexTime)))
		{
			*pIndexMblock = pPlayContext->currentMitIndexMblock;
			bFound = XTRUE;
		}
		else
		{
			/*	start scannig from the current mblock */
			currentMblockNum = pPlayContext->currentMitIndexMblock.mblockNum;
		}
	}

	/*
	  Search the mblock
	*/

	while(	(currentMblockNum <= pMasterContext->indexLastMblockNum)
	   	&&	(metaStatus == META_SUCCESS)
	   	&&	(bFound == XFALSE))

	{
		metaStatus = MetaMitGetIndexMblock(playConHandle,
										 currentMblockNum,
										 &currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			if(XI64GR(&searchTime, &(currMblockInfo.lastIndexTime)))
			{
				/*
				  packetNum is greater then last time in currentMblock.
				  save currentMblock as prev and continue to the next iteration.
				*/
				prevMblockInfo = currMblockInfo;
			}
			else if(!XI64GE(&searchTime, &(currMblockInfo.firstIndexTime)))
			{
				if(currentMblockNum == pMasterContext->indexFirstMblockNum)
				{
					/*
					  The Mblock requested is before the first one
					  Return an invalid Mblock
					*/
					META_PRINT_WARN_3 (
						"con=0x%lx Time[%s]"
						"Is before first time of first Mblock[%s]",
						playConHandle,
						MetaUtlXi64ToHex(searchTime, hex64Buffer1),
						MetaUtlXi64ToHex(currMblockInfo.firstIndexTime, hex64Buffer2));

					metaStatus = META_WARN_BEFORE_BEGIN;
					*pIndexMblock = currMblockInfo;
				}
				else
				{
					/*
					  packetNum is lower  then first time in currentMblock
					  so it is located between iMblock and prev Mblock
					  so return prev Mblock.
					*/
					/*lint -save -e644*/
					/*the variable prevMblockInfo was initialized*/
					*pIndexMblock = prevMblockInfo;
					/*lint -save +e644*/
					bFound = XTRUE;
				}
			}
			else
			{
				/*
				  packetNum is lower  then last time in iMblock
				  and greather then first time in iMblock
				  so return it.
				*/
				*pIndexMblock = currMblockInfo;
				bFound = XTRUE;
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "con=0x%lx "
						   "MetaMitGetIndexMblock error!",
						   playConHandle);
		}
		currentMblockNum++;
	}

	if(		(bFound == XFALSE)
		&&	(metaStatus == META_SUCCESS)
	  )
	{
		/*
			We didn't find the mblock.  If we have searched all
			mblocks, that means that the value passed was
			AFTER_END.
			We add 1 to the indexLastMblockNum because of the for loop.
		*/
		if (currentMblockNum == (pMasterContext->indexLastMblockNum + 1U))
		{
			metaStatus = META_WARN_AFTER_END;
			/*lint -save -e771*/
			*pIndexMblock = currMblockInfo;
			/*lint -save +e771*/
		}
		else
		{
			metaStatus = META_FAILURE;
		}
		META_PRINT_WARN_2(
					   "con=0x%lx: Mblock for time[%s] "
					   "not Found!",
					   playConHandle,
					   MetaUtlXi64ToHex(searchTime,
					   hex64Buffer1));
	}

	if(		(	 (metaStatus == META_SUCCESS)
			  || (metaStatus == META_WARN_BEFORE_BEGIN)
	   		  || (metaStatus == META_WARN_AFTER_END)
			)
		&&	(pIndexMblock->mblockNum != META_INVALID_MBLOCK_NUM)
	  )
	{
		/*
		  update current index mblock on the paly context
		*/
		tmpStatus = metaMitSetCurrentIndexMblock(playConHandle, pIndexMblock);
		if(tmpStatus != META_SUCCESS)
		{
			metaStatus = tmpStatus;
			META_PRINT_ERROR_1(
					   "con=0x%lx: "
					   "metaMitSetCurrentIndexMblock failed!",
					   playConHandle);
		}
	}

META_EXIT_POINT:
	META_PRINT_DEBUG_4(
				   "MetaMitGetIndexMblockByTime :"
				   " playCon=0x%lx, searchTime=%s,"
				   " Returns Status[0x%x], mBlockNum[%u]",
				   playConHandle,
				   MetaUtlXi64ToHex(searchTime, hex64Buffer1),
				   metaStatus,
				   pIndexMblock->mblockNum);



	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			mblockNum,
				META_MIT_INDEX_MBLOCK 	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetIndexMblock");

	META_STATUS				metaStatus;
	XUCHAR					msbBuffer[100];
	MIT_MASTER_CONTEXT	   *pMasterContext;
	META_FILE_OFF			readFileOffset;
	PLAY_CONTEXT_INFO		playConInfo;
	XI64					mBlockMsbLen64;
	XI64					mBlockNum64;
	XI64					endReadPos64;
	MIT_PLAY_CONTEXT	   *pPlayContext;


	META_PRINT_TRACE_2(
				   "MetaMitGetIndexMblock : "
				   "playCon=0x%lx, mblockNum=%d",
				   playConHandle,
				   mblockNum);

	metaMitResetIndexMblock(pIndexMblock);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetIndexMblock: MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_0(
						   "MetaMitGetIndexMblock: metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, print failure on error.
		 */
		 metaStatus = metaMitGetPlayContext(playConHandle,
		 							 		META_NULL_HANDLE,
		 							 		&pPlayContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetIndexMblock: metaMitGetPlayContext error!");
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Try to load the mblock from context's cache
		*/
		/*lint -save -e644*/
		/*the variable pPlayContext was initialized*/
		metaMitGetIndexMblockFromCache(pPlayContext,
									 pMasterContext,
									 mblockNum,
									 pIndexMblock);
		/*lint -save +e644*/
	}

	/*
	  In case target mblock wasn't exists in the cache, read it from file.
	*/
	if(		(metaStatus == META_SUCCESS)
		&&	(pIndexMblock->mblockNum == META_INVALID_MBLOCK_NUM))

	{
		/*
		  Compute target entry offset in the file
		*/
		XI64SetLong(&mBlockMsbLen64, 0, (XULONG)pMasterContext->indexMblockMsbLen);
		XI64SetLong(&mBlockNum64, 0, MBLOCK_NUM_BASE_OFFSET((XULONG)mblockNum));
		XI64Mul(&readFileOffset, &mBlockMsbLen64, &mBlockNum64);

		if(metaStatus == META_SUCCESS)
		{
			XI64Add(&endReadPos64, &readFileOffset, &mBlockMsbLen64);
			metaStatus =MetaWindowPlayBuffer(playConHandle,
											 META_MIT_INDEX_FILE,
											 readFileOffset,
											 endReadPos64);

		}

		/*
		  Read the relevant entry from file.
		*/
		metaStatus = MetaReadPlayBuffer(playConHandle,
										META_MIT_INDEX_FILE,
										(void*)msbBuffer,
										(XULONG)pMasterContext->indexMblockMsbLen,
										readFileOffset);

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetIndexMblock:"
						   " MetaReadPlayBuffer error!");
		}

	 	if(metaStatus == META_SUCCESS)
		{
			 /*
			   Convert the From to MSB format.
			 */
			 metaStatus = MetaUtlMsbToStruct(
			 					msbBuffer,
			 					&pMasterContext->indexMblockMsbHead[1],
			 					(unsigned int)(pMasterContext->indexMblockMsbHead[0]),
			 					(void*)pIndexMblock,
			 					indexMblockFieldDescs);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitGetIndexMblock:"
							   " Descriptor MSB error!");
			}
		}

		if(metaStatus == META_SUCCESS)
		{
			metaStatus = metaMitComputeIndexMblockExtFields(pIndexMblock,
														  pMasterContext);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							  "MetaMitGetIndexMblock:"
							  " metaMitComputeIndexMblockExtFields error!");
			}
		}
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetNextIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM				curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pNextIndMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetNextIndexMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Reset pIndexMblock to default values
	*/
	metaMitResetIndexMblock(pNextIndMblock);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetNextIndexMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetNextIndexMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  In case this is not the last Mblock, search for the next one.
		*/
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		if(curMblockNum < pMasterContext->indexLastMblockNum)
		/*lint -save +e644*/
		{
			metaStatus = metaMitSearchForIndexMblock(pMasterContext,
						 playConHandle,
						 positiveAttributes,
						 negativeAttributes,
						 (META_MBLOCK_NUM)(curMblockNum+1U),
						 pMasterContext->indexLastMblockNum,
						 SEARCH_DIRECTION_FORWARD,
						 pNextIndMblock);

			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_WARN_0(
							   "MetaMitGetNextIndexMblock: "
							   "metaMitSearchForIndexMblock error!");
			}
		}
	}

#ifdef	GET_NEXT_PREV_MOVE_CURRENT
	if( 	(metaStatus == META_SUCCESS)
		&&	(pNextIndMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  In case no mblock skipped, update current index mblock on the paly context
		*/
		if((pNextIndMblock->mblockNum-1U) == curMblockNum)
		{
			metaStatus = metaMitSetCurrentIndexMblock(playConHandle, pNextIndMblock);
		}
	}
#endif

	META_PRINT_TRACE_6(
				   "MetaMitGetNextIndexMblock : playCon=0x%lx,"
				   " curMblockNum=%d, positiveAttributes=0x%lx,"
				   " negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   curMblockNum,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pNextIndMblock->mblockNum);

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetNextIndexMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pNextIndMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetNextIndexMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetNextIndexMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetNextIndexMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetNextIndexMblock (masterConInfo.playConHandle,
											  curMblockNum,
											  positiveAttributes,
											  negativeAttributes,
											  pNextIndMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetPrevIndexMblock (
				META_CONTEXT				playConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pPrevIndMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetPrevIndexMblock");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Reset pIndexMblock to default values
	*/
	metaMitResetIndexMblock(pPrevIndMblock);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitGetPrevIndexMblock: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle, &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetPrevIndexMblock: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  In case this is not the first Mblock, search for the prev one.
		*/
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		if(curMblockNum > pMasterContext->indexFirstMblockNum)
		/*lint -save +e644*/
		{
			metaStatus = metaMitSearchForIndexMblock(pMasterContext,
						 playConHandle,
						 positiveAttributes,
						 negativeAttributes,
						 (META_MBLOCK_NUM)(curMblockNum-1U),
						 pMasterContext->indexFirstMblockNum,
						 SEARCH_DIRECTION_BACKWARD,
						 pPrevIndMblock);

			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_WARN_0(
							   "MetaMitGetPrevIndexMblock: "
							   "metaMitSearchForIndexMblock error!");
			}
		}
	}

#ifdef	GET_NEXT_PREV_MOVE_CURRENT
	if( 	(metaStatus == META_SUCCESS)
		&&	(pPrevIndMblock->mblockNum != META_INVALID_MBLOCK_NUM))
	{
		/*
		  In case no mblock skipped, update current index mblock on the paly context
		*/
		if((pPrevIndMblock->mblockNum+1U) == curMblockNum)
		{
			metaStatus = metaMitSetCurrentIndexMblock(playConHandle, pPrevIndMblock);
		}
	}
#endif

	META_PRINT_TRACE_6(
				   "MetaMitGetPrevIndexMblock : playCon=0x%lx,"
				   " curMblockNum=%u, positiveAttributes=0x%lx,"
				   " negativeAttributes=0x%lx,"
				   " Returns Status[0x%lx], mBlockNum[%u]",
				   playConHandle,
				   curMblockNum,
				   positiveAttributes,
				   negativeAttributes,
				   metaStatus,
				   pPrevIndMblock->mblockNum);


	return (metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetPrevIndexMblockByMaster (
				META_CONTEXT				masterConHandle,
				META_MBLOCK_NUM 			curMblockNum,
				META_MIT_ATTRIBUTES 		positiveAttributes,
				META_MIT_ATTRIBUTES 		negativeAttributes,
				META_MIT_INDEX_MBLOCK 	   *pPrevIndMblock)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetPrevIndexMblockByMaster");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO	    masterConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;


	/*
	  Get the Master Context, print failure on error.
	*/
	metaStatus = metaMitGetMasterContext(masterConHandle, &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_0(
					   "MetaMitGetPrevIndexMblockByMaster: "
					   "MetaMitGetMasterContext error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitGetPrevIndexMblockByMaster: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable masterConInfo was initialized*/
		metaStatus = MetaMitGetPrevIndexMblock (masterConInfo.playConHandle,
											  curMblockNum,
											  positiveAttributes,
											  negativeAttributes,
											  pPrevIndMblock);
		/*lint -save +e644*/
	}

	return (metaStatus);
}

/*===========================================================================*/
META_FILE_OFF  MetaMitGetFirstOffsetInAssignMblock(
				   META_CONTEXT_FILE				contextBuffer,
				   const META_MIT_ASSIGN_MBLOCK    *pAssignMblock)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaMitGetFirstOffsetInAssignMblock");
#endif

	META_FILE_OFF		offset;

	META_PRINT_TRACE_2(
				   "MetaMitGetFirstOffsetInAssignMblock : "
				   "contextBuffer=0x%lx, mBlockNum=%d",
				   contextBuffer,
				   pAssignMblock->mblockNum);

	if (IS_ASSIGN_FILE(contextBuffer))
	{
		offset = pAssignMblock->firstAssignFileOff;
	}
	else
	{
		offset = pAssignMblock->firstValFileOff;
	}

	return offset;
}


/*===========================================================================*/
META_FILE_OFF  MetaMitGetLastOffsetInAssignMblock(
				   META_CONTEXT_FILE				contextBuffer,
				   const META_MIT_ASSIGN_MBLOCK	   *pAssignMblock)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastOffsetInAssignMblock");
#endif

	META_FILE_OFF		offset;

	META_PRINT_TRACE_2(
				   "MetaMitGetLastOffsetInAssignMblock : "
				   "contextBuffer=0x%lx, mBlockNum=%d",
				   contextBuffer,
				   pAssignMblock->mblockNum);


	if (IS_ASSIGN_FILE(contextBuffer))
	{
		offset = pAssignMblock->lastAssignFileOff;
	}
	else
	{
		offset = pAssignMblock->lastValFileOff;
	}

	return offset;
}

/*===========================================================================*/
META_STATUS  MetaMitGetLastMblockNum(
									META_CONTEXT					playConHandle,
									META_CONTEXT_FILE				contextBuffer,
									META_MBLOCK_NUM 				*pLastMblockNum)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetLastMblockNum");

	META_STATUS				metaStatus;
	PLAY_CONTEXT_INFO		playConInfo;
	MIT_MASTER_CONTEXT	   *pMasterContext;

	META_PRINT_TRACE_2(
				   "MetaMitGetLastMblockNum : "
				   "con=#%x, contextBuffer=0x%lx",
				   playConHandle, contextBuffer);

	/*
	  Get the Play Context Info, print failure on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_0(
					   "MetaMitGetLastMblockNum: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle, &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_ERROR_0(
						   "MetaMitGetLastMblockNum: "
						   "metaMitGetMasterContext error!");
		}

		if(metaStatus == META_SUCCESS)
		{
			if (IS_ASSIGN_MBLOCK(contextBuffer))
			{
				*pLastMblockNum = pMasterContext->assignLastMblockNum;
			}
			else if (IS_INDEX_MBLOCK(contextBuffer))
			{
				*pLastMblockNum = pMasterContext->indexLastMblockNum;
			}
			else
			{
				metaStatus = META_FAILURE;
			}
		}
	}

	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaMitGetMblockDuration(XULONG *pMblockDuration)
{
	META_DEBUG_DEFINE_FUNC("MetaMitGetMblockDuration");

	META_STATUS         metaStatus;

	META_PRINT_TRACE_0( "MetaMitGetMblockDuration");


	metaStatus = META_SUCCESS;

	if (MitMblockTimeMinutes > 0U)
	{
		/* MitMblockTimeMinutes must be less than 71582 minutes
		    so that the convert to milli will fit into long variable */

		/* convert from minutes to milli seconds */
		*pMblockDuration = MitMblockTimeMinutes*60U*1000U;
	}
	else
	{
		*pMblockDuration = 0U;
		META_PRINT_ERROR_0( "MetaMitGetMblockDuration :"
										 " mblock time undefined");
		metaStatus = META_FAILURE;
	}

	return (metaStatus);
}


/******************** LOCAL FUNCTIONS *****************************************/
/******************************************************************************
 *
 * memMark -- mark the memory that needed to be allocate for this module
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

	META_STATUS				metaStatus;
	XULONG					minPlayBufferSize;
	XULONG					playbackMtiBufferSize;
	XULONG					clearPlaybackMtiBufferSize;
	XULONG					recordMtiBufferSize;
	XULONG					pdlMtiBufferSize;
	XULONG					playbackMtaBufferSize;
	XULONG					clearPlaybackMtaBufferSize;
	XULONG					recordMtaBufferSize;
	XULONG					pdlMtaBufferSize;
	STB_RECORD_PARAMS const *pStbStdRecordParams;
	STB_RECORD_PARAMS const *pStbStdPDLParams;
	STB_PLAY_PARAMS const 	*pStbStdPlayParams;
	STB_PLAY_PARAMS const 	*pStbStdClearPlayParams;

	/* get the parameters for calculate the memory needs */
	metaStatus = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_RECORD_PARAMS,(void**)&pStbStdRecordParams);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PDL_PARAMS, (void**)&pStbStdPDLParams);
	}
	if (metaStatus == META_SUCCESS)
	{
 		metaStatus = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PLAY_PARAMS, (void**)&pStbStdPlayParams);
	}
	if (metaStatus == META_SUCCESS)
	{
 		metaStatus = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS, (void**)&pStbStdClearPlayParams);
	}

	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("MetaParGetParameter failed");
	}

	/* mark the needed memory per connection type*/
	if (metaStatus == META_SUCCESS)
	{
		/* mti buffers */
		/* MASTER */
		MetaBufCalcRecBufSize(pStbStdRecordParams->indexMblocksInBuffer*RecIndexMblockMsbLen, XFALSE, &recordMtiBufferSize);
		MetaMemUpdateMaxRecordDescriptorSize(recordMtiBufferSize);
		metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordMtiBufferSize);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordMtiBufferSize);
		}

		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcRecBufSize(pStbStdPDLParams->indexMblocksInBuffer*RecIndexMblockMsbLen, XFALSE, &pdlMtiBufferSize);/*lint !e644 the variable pStbStdPDLParams was initialized*/
			MetaMemUpdateMaxRecordDescriptorSize(pdlMtiBufferSize);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,pdlMtiBufferSize);
		}

		/* mti buffers */
		/* PLAY */
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0U, &minPlayBufferSize, NULL);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,minPlayBufferSize);/*lint !e644 variable minPlayBufferSize has been initialized */
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdPlayParams->indexMblocksInBuffer*RecIndexMblockMsbLen, &playbackMtiBufferSize, NULL); /*lint !e644 the variable pStbStdPlayParams was initialized*/
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playbackMtiBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdClearPlayParams->indexMblocksInBuffer*RecIndexMblockMsbLen, &clearPlaybackMtiBufferSize, NULL); /*lint !e644 the variable pStbStdClearPlayParams was initialized*/
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,clearPlaybackMtiBufferSize);
		}

		/* mta buffers */
		/* MASTER */
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcRecBufSize(pStbStdRecordParams->assignMblocksInBuffer*RecAssignMblockMsbLen, XFALSE, &recordMtaBufferSize);
			MetaMemUpdateMaxRecordDescriptorSize(recordMtaBufferSize);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordMtaBufferSize);
		}

		if (metaStatus == META_SUCCESS)
		{
 			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordMtaBufferSize); /*lint !e644 the variable recordMtaBufferSize was initialized*/
		}

		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcRecBufSize(pStbStdPDLParams->assignMblocksInBuffer*RecAssignMblockMsbLen, XFALSE, &pdlMtaBufferSize);
			MetaMemUpdateMaxRecordDescriptorSize(pdlMtaBufferSize);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,pdlMtaBufferSize);
		}

		/* mta buffers */
		/* PLAY */
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(0U, &minPlayBufferSize, NULL);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,minPlayBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdPlayParams->assignMblocksInBuffer*RecAssignMblockMsbLen, &playbackMtaBufferSize, NULL);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playbackMtaBufferSize);
		}
		if (metaStatus == META_SUCCESS)
		{
			MetaBufCalcPlayBufSize(pStbStdClearPlayParams->assignMblocksInBuffer*RecAssignMblockMsbLen, &clearPlaybackMtaBufferSize, NULL);
			metaStatus = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,clearPlaybackMtaBufferSize);
		}

		if (metaStatus != META_SUCCESS)
		{
			META_PRINT_ERROR_0 ("MetaMemRequest failed");
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * metaMitReadContextDesc -- read Master Context Descriptor from its file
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
 *			contextMsbOff
 *
 ******************************************************************************/
static META_STATUS metaMitReadContextDesc	(
						META_CONTEXT				playConHandle,
						META_FILE_OFF				descFileOffset,
						META_FILE_OFF				descFileEnd,
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_FILE_OFF			   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("metaMitReadContextDesc");

	META_STATUS				metaStatus;
	XUCHAR					msbBuffer[100];
	META_CONTEXT_FILE		contextDescFile;
	META_FILE_OFF			readOffset;
	META_FILE_OFF			bufferReadLen;
	META_BUFFER_OFF			readLength;
	unsigned int			descHeadLen;
	XLONG					tmpHigh;
	PLAY_CONTEXT_INFO		playConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Play Context Info, print failure on error.
	 */
	 metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "metaMitReadContextDesc: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		contextDescFile = META_DESC_FILE;


		/*
		  Now window what we can from start of the Context Descriptor MSB.
		 */
	    XI64SetLong(&readOffset, 0, 1U);
		XI64Add(&readOffset, &readOffset, &descFileOffset);
		metaStatus = MetaWindowPlayBuffer(playConHandle,
										  contextDescFile,
										  descFileOffset,
										  readOffset);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitReadContextDesc: "
						   "MetaWindowPlayBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Now read as much as we can from start of the Context Descriptor MSB.
		 */
		XI64Sub(&bufferReadLen, &descFileEnd, &descFileOffset);
		XI64GetLong(&bufferReadLen, &tmpHigh, &readLength);
		if (tmpHigh != 0)
		{
			META_PRINT_FATAL_4(
						   "(pCon=0x%lx mCon=0x%lx), rdescFileOffset=%s, descFileEnd=%s!",
						   playConHandle,
						   playConInfo.masterConHandle,
						   MetaUtlXi64ToHex(descFileOffset, hex64Buffer),
						   MetaUtlXi64ToHex(descFileEnd, hex64Buffer2));
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable readLength was initialized*/
		if (readLength > sizeof(msbBuffer))
		/*lint -save +e644*/
		{
			readLength = sizeof(msbBuffer);
		}
		if (readLength < 1U)
		{
			META_PRINT_FATAL_1(
						   "meta_ind metaMitReadContextDesc: "
						   "File length %lu too small!",
						   readLength);
			metaStatus = META_FAIL_INVALID_DESCRIPTOR;
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*lint -save -e644*/
		/*the variable readLength was initialized*/
		metaStatus = MetaReadPlayBuffer(playConHandle,
										contextDescFile,
										msbBuffer,
										readLength,
										descFileOffset);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitReadContextDesc: MetaReadPlayBuffer error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Initialize the Context Descriptor, and get its MSB Header.
		 */
		memset(pMasterContext, 0, sizeof(*pMasterContext));
		/*lint -save -e644*/
		/*the variable msbBuffer was initialized*/
		descHeadLen = msbBuffer[0];
		/*lint -save +e644*/
		if (readLength <= descHeadLen)
		{
			META_PRINT_FATAL_2(
						   "meta_ind metaMitReadContextDesc: Read length %lu,"
						   " Descriptor MSB Head length %u!",
						   readLength,
						   descHeadLen);
			metaStatus = META_FAIL_INVALID_DESCRIPTOR;
		}
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  Now convert the Context Descriptor from MSB format, and check for invalid
		  fields.
		 */
		 /*lint -save -e644*/
		/*the variable msbBuffer was initialized*/
		 metaStatus = MetaUtlMsbToStruct(
		 					&msbBuffer[descHeadLen + 1U],
							&msbBuffer[1],
							descHeadLen,
							(void*)pMasterContext,
							contextFieldDescs);
		/*lint -save +e644*/
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "meta_ind metaMitReadContextDesc: "
						   "Context Descriptor MSB error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		pMasterContext->masterConHandle = playConInfo.masterConHandle;

		XI64SetLong(pDescEndOffset, 0, (XULONG)pMasterContext->contextMsbLen);
		XI64Add(pDescEndOffset, pDescEndOffset, &(pMasterContext->contextMsbOff));
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * metaMitGetMasterContext -- get pointer to a Master Context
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
static META_STATUS metaMitGetMasterContext	(
						META_CONTEXT				masterConHandle,
						MIT_MASTER_CONTEXT		  **ppMasterContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	metaStatus = META_SUCCESS;

	/*
	  Get the Master Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	 metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);
	if(metaStatus == META_SUCCESS)
	{
		*ppMasterContext = &(MitMasterContext[contextOff]);
	}

	/*
		Note that we do not acquire semaphore here as it is assumed that all
		calls to MetaMit are already with the semaphore if it is needed.
	*/
	return(metaStatus);
}


/******************************************************************************
 *
 * metaMitGetPlayContext -- get pointer to a Play Context
 *
 * This function returns a pointer to a Play Context Descriptor, after
 * checking that the Play Context Handle is valid.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		masterConHandle		Master Context number, not semaphore is acquired
 *							since  all calls to here already have
 *							semaphore protection if needed
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppPlayContext		-> Context Play Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS metaMitGetPlayContext	(
						META_CONTEXT				playConHandle,
						META_CONTEXT				masterConHandle,
						MIT_PLAY_CONTEXT		  **ppPlayContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Play Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	 metaStatus = MetaUtlGetPlayContextOffset(playConHandle, &contextOff);
	if(metaStatus == META_SUCCESS)
	{
		*ppPlayContext = &(MitPlayContext[contextOff]);
	}

	return(metaStatus);
}




/******************************************************************************
 *
 * metaMitGetNewIndexMblockNumber -- Get a new index mblock number
 *
 * This function is responsible for allocating index Mblock number's for an active recording.
 *
 * INPUTS
 * 		pMasterContext		MIT master context of the recording
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pNewMblockNum		New Mblock number if successful
 *******************************************************************************/
static META_STATUS metaMitGetNewIndexMblockNumber(
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_MBLOCK_NUM 		   *pNewMblockNum)
{
	META_STATUS 			metaStatus;

	metaStatus = META_SUCCESS;

	if(pMasterContext->indexFirstMblockNum == META_INVALID_MBLOCK_NUM)
	{
		/*
		  Creation of the first mblock
		*/
		pMasterContext->indexFirstMblockNum = FIRST_MBLOCK_NUMBER;
		pMasterContext->indexLastMblockNum = FIRST_MBLOCK_NUMBER;

		/*
		  Update first NON GCED field, and force update of master context.
		*/
		pMasterContext->bMitMstrDescUpdated = XTRUE;
		pMasterContext->firstIndexNonGcedMblockNum = FIRST_MBLOCK_NUMBER;
	}
	else
	{
		pMasterContext->indexLastMblockNum++;
	}
	*pNewMblockNum = pMasterContext->indexLastMblockNum;

	return(metaStatus);
}


/******************************************************************************
 *
 * metaMitGetNewAssignMblockNumber -- Get a new Assign mblock number
 *
 * This function is responsible for allocating Assign Mblock number's for an active recording.
 *
 * INPUTS
 * 		pMasterContext		MIT master context of the recording
 *
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pNewMblockNum		New Mblock number if successful
 *******************************************************************************/
static META_STATUS metaMitGetNewAssignMblockNumber(
						MIT_MASTER_CONTEXT		   *pMasterContext,
						META_MBLOCK_NUM 		   *pNewMblockNum)
{
	META_STATUS 			metaStatus;

	metaStatus = META_SUCCESS;


	if(pMasterContext->assignFirstMblockNum == META_INVALID_MBLOCK_NUM)
	{
		/*
		  Creation of the first mblock
		*/
		pMasterContext->assignFirstMblockNum = FIRST_MBLOCK_NUMBER;
		pMasterContext->assignLastMblockNum = FIRST_MBLOCK_NUMBER;

		/*
		  Update first NON GCED field, and force update of master context.
		*/
		pMasterContext->bMitMstrDescUpdated = XTRUE;
		pMasterContext->firstAssignNonGcedMblockNum = FIRST_MBLOCK_NUMBER;
	}
	else
	{
		pMasterContext->assignLastMblockNum++;
	}
	*pNewMblockNum = pMasterContext->assignLastMblockNum;

	return(metaStatus);
}


/******************************************************************************
 *
 * metaMitComputeIndexMblockExtFields -- Compute Index Mblock extra fields
 *
 * This function is responsible for computing extended fileds for a given index mblock.
 *
 * INPUTS
 * 		pIndexMblock			Index mblock with a basic parameters initialized
 *		pMasterContext		MIT master context of the recording
 *
 *
 * OUTPUTS
*		pIndexMblock		Index mblock with extended parameters initialized
 *******************************************************************************/
static META_STATUS metaMitComputeIndexMblockExtFields(
						META_MIT_INDEX_MBLOCK	   *pIndexMblock,
						const MIT_MASTER_CONTEXT   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitComputeIndexMblockExtFields");

	META_STATUS				metaStatus;
	META_INDEX_NUM			lastEntryNum;
	XI64					timeDelta64;
	XI64					packetDelta64;


	/*
	  Retrieve -firstIndexFileOff- field
	*/
	metaStatus = MetaIndexConvertEntryToFileOffset(
					pMasterContext->masterConHandle,
					XFALSE,
					pIndexMblock->firstIndexEntry,
				    (&pIndexMblock->firstIndexFileOff),
					NULL);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_1(
					   "metaMitComputeIndexMblockExtFields: "
					   "MetaIndexConvertEntryToFileOffset "
					   "failed for indexEntryNum[0x%lx]",
					   pIndexMblock->firstIndexEntry);
	}


	if(pIndexMblock->numIndexEntries != META_INVALID_NUM_ENTRIES)
	{
		/*
		  Retrieve -lastIndexFileOff- field
		*/
		lastEntryNum = (pIndexMblock->firstIndexEntry +
					   (XULONG)(pIndexMblock->numIndexEntries)) - 1U;
		metaStatus = MetaIndexConvertEntryToFileOffset(
						pMasterContext->masterConHandle,
						XFALSE,
						lastEntryNum,
						NULL,
					    (&pIndexMblock->lastIndexFileOff));
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_ERROR_1(
						   "metaMitComputeIndexMblockExtFields: "
						   "MetaIndexConvertEntryToFileOffset "
						   "failed for indexEntryNum[0x%lx]",
						   lastEntryNum);
		}


		/*
		  Compute -lastIndexTime- field
		*/
		XI64SetLong(&timeDelta64, 0, pIndexMblock->lastIndexTimeDelta);
		XI64Add(&(pIndexMblock->lastIndexTime),
				&(pIndexMblock->firstIndexTime),
				&timeDelta64);


		/*
		  Compute -lastIndexPacket- field
		*/
		XI64SetLong(&packetDelta64, 0, pIndexMblock->lastIndexPacketDelta);
		XI64Add(&(pIndexMblock->lastIndexPacket),
				&(pIndexMblock->firstIndexPacket),
				&packetDelta64);
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitComputeAssignMblockExtFields -- Compute Assign Mblock extra fields
 *
 * This function is responsible for computing extended fileds for a given index mblock.
 *
 * INPUTS
 * 		pAssignMblock			Assign mblock with a basic parameters initialized
 *		pMasterContext		MIT master context of the recording
 *
 *
 * OUTPUTS
 *	   	returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		pAssignMblock		Assign mblock with extended parameters initialized
 *******************************************************************************/
static META_STATUS metaMitComputeAssignMblockExtFields(
						META_MIT_ASSIGN_MBLOCK	   *pAssignMblock,
						const MIT_MASTER_CONTEXT   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitComputeAssignMblockExtFields");

	META_STATUS				metaStatus;
	META_ASSIGNMENT			lastAssignNum;

	XI64					tmp64;

	/*
	  Compute -firstAssignFileOff- field
	*/
	metaStatus = MetaVarConvertAssignToFileOffset(
					pMasterContext->masterConHandle,
					XFALSE,
					pAssignMblock->firstAssign,
	   			    &(pAssignMblock->firstAssignFileOff),
					NULL);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_1(
					   "metaMitComputeAssignMblockExtFields: "
					   "MetaVarConvertAssignToFileOffset "
					   "failed for assignHandle[0x%lx]",
					   pAssignMblock->firstAssign);
	}


	/*
	  Compute -lastAssignFileOff- field
	*/
	if(pAssignMblock->numAssigns != META_INVALID_NUM_ENTRIES)
	{
		/*
		  When meta_var.c  updates the mblock fields, it saves lastAssignNum field as
		  (pMasterContext->numAssigns - lastMblock.firstAssign + 1U).
		*/
		lastAssignNum = (pAssignMblock->firstAssign +
						(XULONG)(pAssignMblock->numAssigns)) - 1U;
		metaStatus = MetaVarConvertAssignToFileOffset(
						pMasterContext->masterConHandle,
						XFALSE,
						lastAssignNum,
						NULL,
		   			    &(pAssignMblock->lastAssignFileOff));
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_ERROR_1(
						   "metaMitComputeAssignMblockExtFields: "
						   "MetaVarConvertAssignToFileOffset "
						   "failed for assignHandle[0x%lx]",
						   lastAssignNum);
		}

		/*
		  Compute -lastValFileOff- field
		*/
		XI64SetLong(&tmp64, 0, pAssignMblock->lastValFileOffsetDelta);
		XI64Add(&(pAssignMblock->lastValFileOff), &(pAssignMblock->firstValFileOff), &tmp64);
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitSearchForIndexMblock -- Search an Index mblock with appropriate attributes
 *
 * This function is responsible for computing extended fileds for a given index mblock.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 *		playConHandle		Play Context number
 *		positiveAttributes		Positive attribute required for the mblock
 *		negativeAttributes		Negative attribute required for the mblock
 *		startMblockNum		Block number for start the searching (including)
 *		endMblockNum		Block number for end the searching  (including)
 *		direction				Direction of searching
 *
 * OUTPUTS
 *	   	returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pIndexMblock			Index mblock Found
 *******************************************************************************/
static META_STATUS metaMitSearchForIndexMblock(
						const MIT_MASTER_CONTEXT   *pMasterContext,
						META_CONTEXT				playConHandle,
						META_MIT_ATTRIBUTES 		positiveAttributes,
						META_MIT_ATTRIBUTES 		negativeAttributes,
						META_MBLOCK_NUM 			startMblockNum,
						META_MBLOCK_NUM 			endMblockNum,
						XUSHORT 					direction,
						META_MIT_INDEX_MBLOCK	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitSearchForIndexMblock");

	META_STATUS				metaStatus;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_INDEX_MBLOCK	currMblockInfo;
	XBOOL					bFound;

	metaStatus = META_SUCCESS;
	bFound = XFALSE;

	currentMblockNum  =  startMblockNum;

	while(	 (!END_OF_SEARCH(currentMblockNum, endMblockNum, direction))
		  && (metaStatus == META_SUCCESS)
		  && (bFound == XFALSE)
		 )
	{
		metaStatus = MetaMitGetIndexMblock(playConHandle, currentMblockNum, &currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			if(   (CHECK_POSITIVE(currMblockInfo.attributes, positiveAttributes))
			   && (CHECK_NEGATIVE(currMblockInfo.attributes, negativeAttributes))
			  )
			{
				bFound = XTRUE;
				*pIndexMblock = currMblockInfo;
			}
			else
			{
				/* Print Corresponding status */
				META_PRINT_TRACE_4(
							   "metaMitSearchForIndexMblock: Skipping mBlock[%d]"
							   "MblockAttr[0x%lx], Pos[0x%lx], Nega[0x%lx]",
							   currMblockInfo.mblockNum,
							   currMblockInfo.attributes,
							   positiveAttributes,
							   negativeAttributes);
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitSearchForIndexMblock: "
						   "MetaMitGetIndexMblock error!");
		}

		if(direction == SEARCH_DIRECTION_FORWARD)
		{
			currentMblockNum += 1U;
		}
		else
		{
			currentMblockNum -= 1U;
		}
	}


	if((bFound == XFALSE) && (metaStatus == META_SUCCESS))
	{
		pIndexMblock->mblockNum = META_INVALID_MBLOCK_NUM;
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitSearchForAssignMblock -- Search an assign mblock with appropriate attributes
 *
 * This function is responsible for computing extended fileds for a given index mblock.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 *		playConHandle		Play Context number
 *		positiveAttributes		Positive attribute required for the mblock
 *		negativeAttributes		Negative attribute required for the mblock
 *		startMblockNum		Block number for start the searching
 *		endMblockNum		Block number for stop the searching
 *		direction				Direction of searching
 *
 * OUTPUTS
 *	   	returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pIndexMblock			Assign mblock Found
 *******************************************************************************/
static META_STATUS metaMitSearchForAssignMblock(
						const MIT_MASTER_CONTEXT   *pMasterContext,
						META_CONTEXT				playConHandle,
						META_MIT_ATTRIBUTES 		positiveAttributes,
						META_MIT_ATTRIBUTES 		negativeAttributes,
						META_MBLOCK_NUM 			startMblockNum,
						META_MBLOCK_NUM 			endMblockNum,
						XUSHORT 					direction,
						META_MIT_ASSIGN_MBLOCK	   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitSearchForAssignMblock");

	META_STATUS				metaStatus;
	META_MBLOCK_NUM			currentMblockNum;
	META_MIT_ASSIGN_MBLOCK	currMblockInfo;
	XBOOL					bFound;

	META_PRINT_TRACE_4(
				   "metaMitSearchForAssignMblock : playCon=0x%lx, "
				   "startMblockNum=%d, endMblockNum=%d, "
				   "direction=%d",
				   playConHandle,
				   startMblockNum,
				   endMblockNum,
				   direction);

	bFound = XFALSE;
	metaStatus = META_SUCCESS;

	currentMblockNum  =  startMblockNum;

	while(	 (!END_OF_SEARCH(currentMblockNum, endMblockNum, direction))
		  && (metaStatus == META_SUCCESS)
		  && (bFound == XFALSE)
		 )
	{
		metaStatus = MetaMitGetAssignMblock(playConHandle,
											currentMblockNum,
											&currMblockInfo);
		if(metaStatus == META_SUCCESS)
		{
			if(   (CHECK_POSITIVE(currMblockInfo.attributes, positiveAttributes))
			   && (CHECK_NEGATIVE(currMblockInfo.attributes, negativeAttributes))
			  )
			{
				META_PRINT_TRACE_4(
							   "metaMitSearchForAssignMblock: found suitable "
							   "mBlock[%d], MblockAttr[0x%lx], "
							   "Pos[0x%lx], Nega[0x%lx]",
							   currMblockInfo.mblockNum,
							   currMblockInfo.attributes,
							   positiveAttributes,
							   negativeAttributes);

				bFound = XTRUE;
				*pAssignMblock = currMblockInfo;
			}
			else
			{
				/* Print Corresponding status */
				META_PRINT_TRACE_4(
							   "metaMitSearchForAssignMblock: "
							   "Skipping mBlock[%d], MblockAttr[0x%lx], "
							   "Pos[0x%lx], Nega[0x%lx]",
							   currMblockInfo.mblockNum,
							   currMblockInfo.attributes,
							   positiveAttributes,
							   negativeAttributes);
			}
		}
		else
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitSearchForAssignMblock: "
						   "MetaMitGetIndexMblock error!");
		}

		if(direction == SEARCH_DIRECTION_FORWARD)
		{
			currentMblockNum += 1U;
		}
		else
		{
			currentMblockNum -= 1U;
		}
	}

	if((bFound == XFALSE) && (metaStatus == META_SUCCESS))
	{
		pAssignMblock->mblockNum = META_INVALID_MBLOCK_NUM;
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitWriteAssignMblock -- Write an assign mblock
 *
 * This function is responsible for writing assign mblock entries.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 *		pAssignMblock			The assign mblock entry for writing
 *		bNewEntry			XTRUE if it is a new entry
 *
 * OUTPUTS
 *	   	returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *******************************************************************************/
static META_STATUS metaMitWriteAssignMblock (
						const MIT_MASTER_CONTEXT	   *pMasterContext,
						const META_MIT_ASSIGN_MBLOCK   *pAssignMblock,
						XBOOL							bNewEntry)
{
	META_DEBUG_DEFINE_FUNC("metaMitWriteAssignMblock");

	META_STATUS				metaStatus;
	XUCHAR					msbBuffer[100];
	XULONG					writeOffset;
	META_FILE_OFF			writeOffset64;

	if(bNewEntry == XTRUE)
	{
		/*
		  Use invalid offset for new enrtry,
		  so it will be writen in the end of the file
		*/
		MetaUtlSetInvalidUI64(&writeOffset64);
	}
	else
	{
		/*
		  Calculate file offset for the updated entry
		*/
		writeOffset = pMasterContext->assignMblockMsbLen *
					  MBLOCK_NUM_BASE_OFFSET((XULONG)(pAssignMblock->mblockNum));
		XI64SetLong(&writeOffset64, 0, writeOffset);
	}


	/*
	  Convert the Entry to MSB format.
	 */
	metaStatus = MetaUtlStructToMsb(
						pAssignMblock,
						assignMblockFieldDescs,
						msbBuffer,
						sizeof(msbBuffer));
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "metaMitWriteAssignMblock: "
					   "Descriptor MSB error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Write the updated  index entry to the file
		*/
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
											META_MIT_ASSIGN_FILE,
											(const void*)msbBuffer,
											(XULONG)(pMasterContext->assignMblockMsbLen),
											writeOffset64);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitWriteAssignMblock: "
						   "MetaWriteRecordBuffer error!");
		}
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * MetaMitWriteIndexMblock -- Write an index mblock
 *
 * This function is responsible for writing index mblock entries.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 *		pIndexMblock			The index mblock entry for writing
 *		bNewEntry			XTRUE if it is a new entry
 *
 * OUTPUTS
 *	   	returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *******************************************************************************/
static META_STATUS metaMitWriteIndexMblock (
						const MIT_MASTER_CONTEXT	   *pMasterContext,
						const META_MIT_INDEX_MBLOCK	   *pIndexMblock,
						XBOOL							bNewEntry)
{
	META_DEBUG_DEFINE_FUNC("metaMitWriteIndexMblock");

	META_STATUS				metaStatus;
	XUCHAR					msbBuffer[100];
	XULONG					writeOffset;
	META_FILE_OFF			writeOffset64;

	if(bNewEntry == XTRUE)
	{
		/*
		  Use invalid offset for new enrtry,
		  so it will be writen in the end of the file
		*/
		MetaUtlSetInvalidUI64(&writeOffset64);
	}
	else
	{
		/*
		  Calculate file offset for the updated entry
		*/
		writeOffset = pMasterContext->indexMblockMsbLen *
					  MBLOCK_NUM_BASE_OFFSET((XULONG)(pIndexMblock->mblockNum));
		XI64SetLong(&writeOffset64, 0, writeOffset);
	}

	/*
	  Convert the Entry to MSB format.
	 */
	metaStatus = MetaUtlStructToMsb(
						pIndexMblock,
						indexMblockFieldDescs,
						msbBuffer,
									 sizeof(msbBuffer));
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "metaMitWriteIndexMblock: "
					   "Descriptor MSB error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Write the updated  index entry to the file
		*/
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
										   META_MIT_INDEX_FILE,
										   (const void*)msbBuffer,
										   (XULONG)(pMasterContext->indexMblockMsbLen),
										   writeOffset64);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitWriteIndexMblock: "
						   "MetaWriteRecordBuffer error!");
		}
	}

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitLoadParameters -- Load MIT parameter from mdi_parms
 *
 * This function is responsible loading MitMblockTimeMinutes
 *
 * INPUTS
 *
 *
 * OUTPUTS
 *	   	returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *******************************************************************************/
static META_STATUS metaMitLoadParameters(void)
{
	META_DEBUG_DEFINE_FUNC("metaMitLoadParameters");

	META_STATUS         metaStatus;
	XULONG			*pMblockTimeMinutes;

	metaStatus = META_SUCCESS;

	metaStatus = MetaParGetParameter (META_PARAMS_TYPE_MBLOCK_MIN_TIME_MINUTES ,(void**)&pMblockTimeMinutes);

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
					 "MetaParGetParameter Failed. metaStatus = [0x%x]",
					 metaStatus);
	}
	else
	{
		/* MitMblockTimeMinutes must be less than 71582 minutes
		    so that the convert to milli will fit into 32 bit variable */
		if (*pMblockTimeMinutes > MAX_MBLOCK_TIME_MINUTES)
		{
			META_PRINT_FATAL_2(
						 "pMblockTimeMinutes is bigger than MAX_MBLOCK_TIME_MINUTES [%lu>%d].",
						 *pMblockTimeMinutes,
						 MAX_MBLOCK_TIME_MINUTES);
			metaStatus = META_FAILURE;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		MitMblockTimeMinutes = *pMblockTimeMinutes;
	}

	META_PRINT_DEBUG_1("MitMblockTimeMinutes = %lu", MitMblockTimeMinutes);

	return (metaStatus);
}


/******************************************************************************
 *
 * metaMitReleaseRecResources -- release recording resources
 *
 * This function releases all resources allocated for the recording
 * checking that the Play Context Handle is valid.
 *
 * INPUTS
 *		masterConHandle		Master Context number, not semaphore is acquired
 *							since  all calls to here already have
 *							semaphore protection if needed
 *		pMasterContext		MIT master context of the recording
 *		pMasterConInfo		MIT master context information of the recording
  *		fileType				File type for releasing its resources (assign/index)
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitReleaseRecResources(
						META_CONTEXT				masterConHandle,
						const MIT_MASTER_CONTEXT   *pMasterContext,
						const MASTER_CONTEXT_INFO  *pMasterConInfo,
						META_CONTEXT_FILE			fileType)
{
	META_DEBUG_DEFINE_FUNC("metaMitReleaseRecResources");

	META_STATUS				metaStatus;
	XBOOL                   bIsBufferAllocated;

	metaStatus = MetaBufIsRecordBufferAllocated(masterConHandle,
												fileType,
												&bIsBufferAllocated);
	if(metaStatus != META_SUCCESS)
	{
		/*
		  We failed during the call to "MetaBufIsRecordBufferAllocated", and we want to
		  print this first error.
		*/
    	META_PRINT_TRACE_1(
    				   "metaMitReleaseRecResources: "
    				   "MetaBufIsRecordBufferAllocated returned status %d!",
    				   metaStatus);

		/*
	         Even though we failed during the call to "MetaBufIsRecordBufferAllocated"
	         This is important that we try to close any open resources of the record Buffer,
	         as we do not want to leave open files behind.
	         We will try and close these resources, but we will not pay attention to its
	         return value, as we already have a critical failure on our hands.
		*/
    	metaStatus = MetaCloseRecordBuffer(masterConHandle, fileType);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitReleaseRecResources: "
						   "MetaCloseRecordBuffer error!");
		}
	}

	if (	(metaStatus == META_SUCCESS)
		 &&	(bIsBufferAllocated == XTRUE)
	   )
	{
		/*
		  A buffer was allocated for this recording,
		  Try and close this Record Buffer
		*/
		metaStatus = MetaCloseRecordBuffer(masterConHandle, fileType);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitReleaseRecResources: "
						   "MetaCloseRecordBuffer error!");
		}
	}

	/*
	  Close the (minimal) Play Buffer.
	 */
	metaStatus = MetaClosePlayBuffer(pMasterConInfo->playConHandle, fileType);
	if (metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "metaMitReleaseRecResources: "
					   "MetaClosePlayBuffer (minimal play buffer) error!");
	}

	return	(metaStatus);
}


/******************************************************************************
 *
 * metaMitResetAssignMblock -- reset an assign mblock to default values
 *
 * This function is responsible for setting default values for a given assign mblock
 *
 * INPUTS
 *		pAssignMblock			Assign mblock before initialization
 *
 * OUTPUTS
 *
 ******************************************************************************/
static void metaMitResetAssignMblock(META_MIT_ASSIGN_MBLOCK *pAssignMblock)
{
	pAssignMblock->attributes			= META_MIT_ATTRIBUTE_UNDEFINED;
	pAssignMblock->firstAssign			= 0U;
	MetaUtlSetInvalidUI64(&(pAssignMblock->firstAssignFileOff));
	MetaUtlSetInvalidUI64(&(pAssignMblock->firstValFileOff));
	MetaUtlSetInvalidUI64(&(pAssignMblock->lastAssignFileOff));
	MetaUtlSetInvalidUI64(&(pAssignMblock->lastValFileOff));
	pAssignMblock->lastValFileOffsetDelta = META_INVALID_DELTA_VAL;
	pAssignMblock->mblockNum			= META_INVALID_MBLOCK_NUM;
	pAssignMblock->numAssigns 			= META_INVALID_NUM_ENTRIES;
	MetaUtlSetInvalidUI64(&(pAssignMblock->refreshPacketNum));

	return;
}

/******************************************************************************
 *
 * metaMitResetIndexMblock -- reset an index mblock to default values
 *
 * This function is responsible for setting default values for a given assign mblock
 *
 * INPUTS
 *		pIndexMblock			index mblock before initialization
 *
 * OUTPUTS
 *
 ******************************************************************************/
static void metaMitResetIndexMblock(META_MIT_INDEX_MBLOCK *pIndexMblock)
{
	pIndexMblock->attributes				= META_MIT_ATTRIBUTE_UNDEFINED;
	pIndexMblock->firstIndexEntry			= META_INVALID_INDEX_ENTRY;
	MetaUtlSetInvalidUI64(&(pIndexMblock->firstIndexFileOff));
	MetaUtlSetInvalidUI64(&(pIndexMblock->firstIndexPacket));
	MetaUtlSetInvalidUI64(&(pIndexMblock->firstIndexTime));
	MetaUtlSetInvalidUI64(&(pIndexMblock->lastIndexFileOff));
	MetaUtlSetInvalidUI64(&(pIndexMblock->lastIndexPacket));
	pIndexMblock->lastIndexPacketDelta	= META_INVALID_DELTA_VAL;
	MetaUtlSetInvalidUI64(&(pIndexMblock->lastIndexTime));
	pIndexMblock->lastIndexTimeDelta		= META_INVALID_DELTA_VAL;
	pIndexMblock->mblockNum				= META_INVALID_MBLOCK_NUM;
	pIndexMblock->numIndexEntries			= META_INVALID_NUM_ENTRIES;

	return;
}


/******************************************************************************
 *
 * metaMitGetAssignMblockFromCache -- Get assign mblock of mBLockNum from cache
 *
 * This function is responsible for get assign mBlock information for mBLockNum
 * from context's cache.
 *
 * INPUTS
 *		playContext			Context Play Descriptor for searching in
 *		pMasterContext		Master context Descriptor for searching in
 *		mBlockNum			Required mBlock num
 *		pAssignMblock			pAssignMblock for output
 *
 * OUTPUTS
 *		pAssignMblock			foun assign mblock info on success
 *							if assign mblock wasn't found in cache,
 *							an META_INVALID_MBLOCK_NUM will be set in mblockNum field
 *
 ******************************************************************************/
static void metaMitGetAssignMblockFromCache(
				const MIT_PLAY_CONTEXT		   *playContext,
				const MIT_MASTER_CONTEXT	   *pMasterContext,
				META_MBLOCK_NUM 				mBlockNum,
				META_MIT_ASSIGN_MBLOCK		   *pAssignMblock)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaMitGetAssignMblockFromCache");
#endif

	/*search for mBlockNum in playContext, then in masterContext*/
	if(playContext->prevMitAssignMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d] "
					   "found in playContext->prevMitAssignMblock",
					   mBlockNum);
		*pAssignMblock = playContext->prevMitAssignMblock;
	}
	else if(playContext->currentMitAssignMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d] "
					   "found in playContext->currentMitAssignMblock",
					   mBlockNum);
		*pAssignMblock = playContext->currentMitAssignMblock;
	}
	else if(pMasterContext->firstAssignNonGcedMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->firstAssignNonGcedMblock",
					   mBlockNum);
		*pAssignMblock = pMasterContext->firstAssignNonGcedMblock;
	}
	else if(pMasterContext->prevMitAssignMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->prevMitAssignMblock",
					   mBlockNum);
		*pAssignMblock = pMasterContext->prevMitAssignMblock;
	}
	else if(pMasterContext->currentMitAssignMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->currentMitAssignMblock",
					   mBlockNum);
		*pAssignMblock = pMasterContext->currentMitAssignMblock;
	}
	else
	{
		META_PRINT_TRACE_1(
					   "metaMitGetAssignMblockFromCache : mBlockNum[%d]"
					   "wasn't found in cache",
					   mBlockNum);
		pAssignMblock->mblockNum = META_INVALID_MBLOCK_NUM;
	}

	return;
}


/******************************************************************************
 *
 * metaMitGetIndexMblockFromCache -- Get index mblock of mBLockNum from cache
 *
 * This function is responsible for get assign mBlock information for mBLockNum
 * from context's cache.
 *
 * INPUTS
 *		playContext			Context Play Descriptor for searching in
 *		pMasterContext		Master context Descriptor for searching in
 *		mBlockNum			Required mBlock num
 *		pIndexMblock			pIndexMblock for output
 *
 * OUTPUTS
 *		pAssignMblock			foun index mblock info on success
 *							if index mblock wasn't found in cache,
 *							an META_INVALID_MBLOCK_NUM will be set in mblockNum field
 *
 ******************************************************************************/
static void metaMitGetIndexMblockFromCache(
				const MIT_PLAY_CONTEXT		   *playContext,
				const MIT_MASTER_CONTEXT	   *pMasterContext,
				META_MBLOCK_NUM 				mBlockNum,
				META_MIT_INDEX_MBLOCK		   *pIndexMblock)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("metaMitGetIndexMblockFromCache");
#endif

	/*search for mBlockNum in playContext, then in masterContext*/
	if(playContext->prevMitIndexMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "found in playContext->prevMitIndexMblock",
					   mBlockNum);
		*pIndexMblock = playContext->prevMitIndexMblock;
	}
	else if(playContext->currentMitIndexMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "found in playContext->currentMitIndexMblock",
					   mBlockNum);
		*pIndexMblock = playContext->currentMitIndexMblock;
	}
	else if(pMasterContext->firstIndexNonGcedMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->firstIndexNonGcedMblock",
					   mBlockNum);
		*pIndexMblock = pMasterContext->firstIndexNonGcedMblock;
	}
	else if(pMasterContext->prevMitIndexMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->prevMitIndexMblock",
					   mBlockNum);
		*pIndexMblock = pMasterContext->prevMitIndexMblock;
	}
	else if(pMasterContext->currentMitIndexMblock.mblockNum == mBlockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "found in pMasterContext->currentMitIndexMblock",
					   mBlockNum);
		*pIndexMblock = pMasterContext->currentMitIndexMblock;
	}
	else
	{
		META_PRINT_TRACE_1(
					   "metaMitGetIndexMblockFromCache : mBlockNum[%d] "
					   "wasn't found in cache",
					   mBlockNum);
		pIndexMblock->mblockNum = META_INVALID_MBLOCK_NUM;
	}

	return;
}


/******************************************************************************
 *
 * metaMitUpdateAssignMblockInCache -- update assign mBLockNum if exist in cache
 *
 * This function is responsible for updating assign mBLockNum if exist in cache
 * Even though an error will happends, we are trying to update all fields.
 *
 * INPUTS
 *		pMasterContext		Master context Descriptor for searching in
 *		pAssignMblock			pAssignMblock for input
 *
 * OUTPUTS
 *
 *
 ******************************************************************************/
static META_STATUS metaMitUpdateAssignMblockInCache(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				const META_MIT_ASSIGN_MBLOCK   *pAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitUpdateAssignMblockInCache");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MIT_PLAY_CONTEXT		*pPlayContext;

	metaStatus = META_SUCCESS;

	/*
	  Update Master context first.
	*/
	if(pMasterContext->firstAssignNonGcedMblock.mblockNum == pAssignMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateAssignMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->firstAssignNonGcedMblock",
					   pAssignMblock->mblockNum);

		if(pAssignMblock->attributes & META_MIT_ATTRIBUTE_WAS_GCED)
		{
			metaStatus = MetaMitGetNextAssignMblockByMaster(
							pMasterContext->masterConHandle,
							pAssignMblock->mblockNum,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&pMasterContext->firstAssignNonGcedMblock);
			if(		(metaStatus == META_SUCCESS)
				&&	(pMasterContext->firstAssignNonGcedMblock.mblockNum
					 != META_INVALID_MBLOCK_NUM)
			  )
			{
				/*
				  Update last non GCED mblock num on master context
				*/
				pMasterContext->bMitMstrDescUpdated = XTRUE;
				pMasterContext->firstAssignNonGcedMblockNum =
				pMasterContext->firstAssignNonGcedMblock.mblockNum;
			}
			else
			{
				META_PRINT_ERROR_1(
							 "metaMitUpdateAssignMblockInCache :"
							 " MetaMitGetFirstAssignMblockByMaster failed"
							 " by searching first non GCRD mblock"
							 " metaStatus[0x%x]",
							 metaStatus);
			}
		}
		else
		{
			pMasterContext->firstAssignNonGcedMblock = *pAssignMblock;
		}
	}

	if(pMasterContext->prevMitAssignMblock.mblockNum == pAssignMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateAssignMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->prevMitAssignMblock",
					   pAssignMblock->mblockNum);
		pMasterContext->prevMitAssignMblock = *pAssignMblock;
	}

	if(pMasterContext->currentMitAssignMblock.mblockNum == pAssignMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateAssignMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->currentMitAssignMblock",
					   pAssignMblock->mblockNum);
		pMasterContext->currentMitAssignMblock = *pAssignMblock;
	}

	/*
		Go thru all play contexts and initialize the lastPlayDsc if it
		has values after the truncate point
	*/
	contextOff = 0U;
	tmpStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
										   &contextOff,
										   &playConHandle);

	while(tmpStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, returning failure on error.
		*/
		tmpStatus = metaMitGetPlayContext(playConHandle,
										   META_NULL_HANDLE,
										   &pPlayContext);

		if (tmpStatus == META_SUCCESS)
		{
			if (pPlayContext->playConHandle != META_NULL_HANDLE)
			{
				/*search for mBlockNum in playContext, then in masterContext*/
				if(pPlayContext->prevMitAssignMblock.mblockNum == pAssignMblock->mblockNum)
				{
					META_PRINT_TRACE_1(
								   "metaMitUpdateAssignMblockInCache : mBlockNum[%d] "
								   "found in playContext->prevMitAssignMblock",
								   pAssignMblock->mblockNum);
					pPlayContext->prevMitAssignMblock = *pAssignMblock;
				}

				if(pPlayContext->currentMitAssignMblock.mblockNum == pAssignMblock->mblockNum)
				{
					META_PRINT_TRACE_1(
								   "metaMitUpdateAssignMblockInCache : mBlockNum[%d] "
								   "found in playContext->currentMitAssignMblock",
								   pAssignMblock->mblockNum);
					pPlayContext->currentMitAssignMblock = *pAssignMblock;
				}

			}
		}
		if (tmpStatus == META_SUCCESS)
		{
			contextOff++;
			tmpStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
												   &contextOff,
												   &playConHandle);
		}
	} /* while */

	/*
	  Verify to return the first error occurs
	*/
	if (	(tmpStatus != META_FAIL_NO_AVAIL_CONTEXT)
		&&	(metaStatus == META_SUCCESS)
	   )
	{
		metaStatus = tmpStatus;
	}

	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_1(
					 "metaMitUpdateAssignMblockInCache : Error occurs !!!"
					 "metaStatus[0x%x]",
					 metaStatus);
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaMitUpdateIndexMblockInCache -- update index mBLockNum if exist in cache
 * Even though an error will happends, we are trying to update all fields.
 *
 * This function is responsible for updating assign mBLockNum if exist in cache
 *
 * INPUTS
 *		pMasterContext		Master context Descriptor for searching in
 *		pIndexMblock			pAssignMblock for input
 *
 * OUTPUTS
 *
 *
 ******************************************************************************/
static META_STATUS metaMitUpdateIndexMblockInCache(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				const META_MIT_INDEX_MBLOCK	   *pIndexMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitUpdateIndexMblockInCache");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MIT_PLAY_CONTEXT		*pPlayContext;

	metaStatus = META_SUCCESS;

	/*
	  Update Master context first.
	*/
	if(pMasterContext->firstIndexNonGcedMblock.mblockNum == pIndexMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateIndexMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->firstIndexNonGcedMblock",
					   pIndexMblock->mblockNum);

		if(pIndexMblock->attributes & META_MIT_ATTRIBUTE_WAS_GCED)
		{
			metaStatus = MetaMitGetNextIndexMblockByMaster(
							pMasterContext->masterConHandle,
							pIndexMblock->mblockNum,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&pMasterContext->firstIndexNonGcedMblock);

			if(		(metaStatus == META_SUCCESS)
				&&	(pMasterContext->firstIndexNonGcedMblock.mblockNum
					 != META_INVALID_MBLOCK_NUM)
			  )
			{
				/*
				  Update last non GCED mblock num on master context
				*/
				pMasterContext->bMitMstrDescUpdated = XTRUE;
				pMasterContext->firstIndexNonGcedMblockNum =
				pMasterContext->firstIndexNonGcedMblock.mblockNum;
			}
			else
			{
				META_PRINT_ERROR_1(
							 "metaMitUpdateIndexMblockInCache :"
							 " MetaMitGetFirstAssignMblockByMaster failed"
							 " by searching first non GCRD mblock"
							 " metaStatus[0x%x]",
							 metaStatus);
			}
		}
		else
		{
			pMasterContext->firstIndexNonGcedMblock = *pIndexMblock;
		}
	}

	if(pMasterContext->prevMitIndexMblock.mblockNum == pIndexMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateIndexMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->prevMitIndexMblock",
					   pIndexMblock->mblockNum);
		pMasterContext->prevMitIndexMblock = *pIndexMblock;
	}

	if(pMasterContext->currentMitIndexMblock.mblockNum == pIndexMblock->mblockNum)
	{
		META_PRINT_TRACE_1(
					   "metaMitUpdateIndexMblockInCache : mBlockNum[%d] "
					   "found in pMasterContext->currentMitIndexMblock",
					   pIndexMblock->mblockNum);
		pMasterContext->currentMitIndexMblock = *pIndexMblock;
	}

	/*
		Go thru all play contexts and initialize the lastPlayDsc if it
		has values after the truncate point
	*/
	contextOff = 0U;
	tmpStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
										   &contextOff,
										   &playConHandle);

	while(tmpStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, returning failure on error.
		*/
		tmpStatus = metaMitGetPlayContext(playConHandle,
										   META_NULL_HANDLE,
										   &pPlayContext);

		if (tmpStatus == META_SUCCESS)
		{
			if (pPlayContext->playConHandle != META_NULL_HANDLE)
			{
				/*search for mBlockNum in playContexts, then in masterContext*/
				if(pPlayContext->prevMitIndexMblock.mblockNum == pIndexMblock->mblockNum)
				{
					META_PRINT_TRACE_1(
								   "metaMitUpdateIndexMblockInCache : mBlockNum[%d] "
								   "found in playContext->prevMitIndexMblock",
								   pIndexMblock->mblockNum);
					pPlayContext->prevMitIndexMblock = *pIndexMblock;
				}

				if(pPlayContext->currentMitIndexMblock.mblockNum == pIndexMblock->mblockNum)
				{
					META_PRINT_TRACE_1(
								   "metaMitUpdateIndexMblockInCache : mBlockNum[%d] "
								   "found in playContext->currentMitIndexMblock",
								   pIndexMblock->mblockNum);
					pPlayContext->currentMitIndexMblock = *pIndexMblock;
				}
			}
		}
		if (tmpStatus == META_SUCCESS)
		{
			contextOff++;
			tmpStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
												   &contextOff,
												   &playConHandle);
		}
	} /* while */

	/*
	  Verify to return the first error occurs
	*/
	if (	(tmpStatus != META_FAIL_NO_AVAIL_CONTEXT)
		&&	(metaStatus == META_SUCCESS)
	   )
	{
		metaStatus = tmpStatus;
	}


	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_1(
					 "metaMitUpdateIndexMblockInCache : Error occurs !!!"
					 "metaStatus[0x%x]",
					 metaStatus);
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaMitSetCurrentAssignMblock -- Set the current assignment mblock on play context
 *
 * This function is responsible for setting the current assignment on the the play context,
 * and change the prev assignment mblock accordingly.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pAssignMblock			The new current pAssignMblock
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitSetCurrentAssignMblock(
						META_CONTEXT					playConHandle,
						const META_MIT_ASSIGN_MBLOCK   *pAssignCurrMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitSetCurrentAssignMblock");

	META_STATUS				metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_MBLOCK_NUM			mBlock2BRead;


	mBlock2BRead = META_INVALID_MBLOCK_NUM;

	META_PRINT_TRACE_2(
				   "metaMitSetCurrentAssignMblock: "
				   "mblocknum=%d, Attr=0x%lx",
				   pAssignCurrMblock->mblockNum,
				   pAssignCurrMblock->attributes);

	/*
	  Get the Play Context, print failure and exit on error.
	 */
	 metaStatus = metaMitGetPlayContext(playConHandle,
								 		META_NULL_HANDLE,
								 		&pPlayContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentAssignMblock: metaMitGetPlayContext error!");

	/*
	  Get the Play Context Info, print failure and exit on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentAssignMblock: MetaUtlGetPlayContextInfo error!");


	/*lint -save -e644*/
	/*the variable playConInfo was initialized*/
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle, &pMasterContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentAssignMblock: metaMitGetMasterContext error!");

	/*lint -save +e644*/
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "metaMitSetCurrentAssignMblock: metaMitGetMasterContext error!");
	}


	if(metaStatus == META_SUCCESS)
	{
		/*
		  In case NEW current mblock is next to the OLD current
		  Move old current to prev, and set new current as current.
		*/
		if(pAssignCurrMblock->mblockNum ==
		   (pPlayContext->currentMitAssignMblock.mblockNum + 1U)
		  )
		{
			pPlayContext->prevMitAssignMblock = pPlayContext->currentMitAssignMblock;
			pPlayContext->currentMitAssignMblock = *pAssignCurrMblock;
			META_PRINT_TRACE_2(
						   "metaMitSetCurrentAssignMblock: "
						   "Current changed to mblocknum=%d, Attr=0x%lx",
						   pAssignCurrMblock->mblockNum,
						   pAssignCurrMblock->attributes);
		}
		/*
		  In case NEW current mblock is the same as previous mblock
		*/
		else if(pAssignCurrMblock->mblockNum == pPlayContext->prevMitAssignMblock.mblockNum)
		{
			/*
			  if the NEW mblock ISN'T THE first mblock
			  Move prev to current, and load a new previous mblock.
			*/
			/*lint -save -e644*/
			/*the variable pMasterContext was initialized*/
			if(pAssignCurrMblock->mblockNum > pMasterContext->assignFirstMblockNum)
			 /*lint -save +e644*/
			{
				pPlayContext->currentMitAssignMblock = *pAssignCurrMblock;
				mBlock2BRead = pAssignCurrMblock->mblockNum - 1U;
			}
			/*
			else
			{

			  	  if the NEW current mblock IS THE first mblock, and we have more then one mblock,
				  we need to leave the first one as the previous, and the second one as the current.
 			}
 			*/
		}
		 /*
		   We need to set the new Current, and load a new Prev.
		 */
		else if(pAssignCurrMblock->mblockNum !=
		   		pPlayContext->currentMitAssignMblock.mblockNum)
		{
			pPlayContext->currentMitAssignMblock = *pAssignCurrMblock;
			mBlock2BRead = pAssignCurrMblock->mblockNum - 1U;
		}
		else
		{
		 	/*
		  	  Current mBlock wassn't changed, do nothing.
		  	*/
		}
	}


	if( 	(metaStatus == META_SUCCESS)
		&&	(mBlock2BRead != META_INVALID_MBLOCK_NUM)
	  )
	{
		/*
		  read a NEW prev mblock from file, since current was changed
		*/
		metaStatus = MetaMitGetAssignMblock(
						playConHandle,
						mBlock2BRead,
						&(pPlayContext->prevMitAssignMblock));

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "metaMitSetCurrentAssignMblock: "
						   "MetaMitGetIndexMblock for mBlock[%u]failed!",
						   mBlock2BRead);
		}
		else
		{
			/* Print Corresponding status */
			META_PRINT_DEBUG_2(
						   "metaMitSetCurrentAssignMblock: "
						   "newCurrentMblocknum=%d, newPrevMblocknum=%d,",
						   pPlayContext->currentMitAssignMblock.mblockNum,
						   pPlayContext->prevMitAssignMblock.mblockNum);
		}
	}

	/*
	    We can't load mblock's information in some of API routines (OpenRecord/OpenPlay etc...),
	    since meta_var.c and meta_ind API routines calls after mit,
	    and the initialization of mblock required information from meta_ind and meta_var.
	    for this reason we are trying to load them here.
	*/
	if(pMasterContext->firstAssignNonGcedMblock.mblockNum == META_INVALID_MBLOCK_NUM)
	{
		/*
		  If firstAssignNonGcedMblockNum is INVALID, print a warning,
		  and search for it in the assign mblock table.
		*/
		if(pMasterContext->firstAssignNonGcedMblockNum == META_INVALID_MBLOCK_NUM)
		{
			META_PRINT_WARN_0(
						   "metaMitSetCurrentAssignMblock:"
						   " firstAssignNonGcedMblockNum is invalid,"
						   " search for it");

			metaStatus = MetaMitGetFirstAssignMblock(
							pPlayContext->playConHandle ,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&pMasterContext->firstAssignNonGcedMblock);

			if(metaStatus == META_SUCCESS)
			{
				/* Print Corresponding status */
				META_PRINT_DEBUG_1(
							 "metaMitSetCurrentAssignMblock : firstAssignNonGcedMblock"
							 " have been updated to mblockNum[%u]",
							 pMasterContext->firstAssignNonGcedMblock.mblockNum);

				/*
				  Update firstAssignNonGcedMblockNum on master context
				*/
				pMasterContext->bMitMstrDescUpdated = XTRUE;
				pMasterContext->firstAssignNonGcedMblockNum =
				pMasterContext->firstAssignNonGcedMblock.mblockNum;
			}
			else
			{
				META_PRINT_WARN_1(
						   "metaMitSetCurrentAssignMblock:"
						   " MetaMitGetFirstAssignMblock failed,"
						   " metaStatus=0x%x",
						   metaStatus);
			}
		}
		/*
		  firstAssignNonGcedMblockNum is VALID, read it.
		*/
		else
		{
			metaStatus = MetaMitGetAssignMblock(
							pPlayContext->playConHandle,
							pMasterContext->firstAssignNonGcedMblockNum,
							&pMasterContext->firstAssignNonGcedMblock);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding status */
				META_PRINT_DEBUG_1(
							 "metaMitSetCurrentAssignMblock : failed to load"
							 " first non GCED mblockNum[%u]",
							 pMasterContext->firstAssignNonGcedMblockNum);
			}
		}
	}

	/*
	  We are in append and current/prev didn't loaded yet, so load them.
	  NOTE : If currentMitIndexMblock is INVALID, prevMitIndexMblock is also INVALID
	*/
	if(		(pMasterContext->bLoadCache == XTRUE)
		&&	(pMasterContext->currentMitAssignMblock.mblockNum ==
			 META_INVALID_MBLOCK_NUM)
	  )
	{
		metaStatus = metaMitLoadMstrAssignCurrentPrev(pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitLoadMstrAssignCurrentPrev: "
						   "metaMitLoadMstrAssignCurrentPrev failed!");
		}
	}

META_EXIT_POINT:
	return metaStatus;
}


/******************************************************************************
 *
 * metaMitSetIndCurrentMblock -- Set the current index mblock on play context
 *
 * This function is responsible for setting the current index on the the play context,
 * and change the prev index mblock accordingly.
 *
 * INPUTS
 *		playConHandle		Play Context number
 *		pIndexMblock			The new current pIndexMblock
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitSetCurrentIndexMblock(
						META_CONTEXT					playConHandle,
						const META_MIT_INDEX_MBLOCK	   *pIndexCurrMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitSetCurrentIndexMblock");

	META_STATUS 			metaStatus;
	MIT_MASTER_CONTEXT	   *pMasterContext;
	MIT_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO		playConInfo;
	META_MBLOCK_NUM			mBlock2BRead;


	mBlock2BRead = META_INVALID_MBLOCK_NUM;

	/*
	  Get the Play Context, print failure and exit on error.
	 */
	 metaStatus = metaMitGetPlayContext(playConHandle,
										META_NULL_HANDLE,
										&pPlayContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentIndexMblock: "
					"metaMitGetPlayContext error!");


	/*
	  Get the Play Context Info, print failure and exit on error.
	*/
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentIndexMblock: "
					"MetaUtlGetPlayContextInfo error!");
	/*lint -save -e644*/
	/*the variable playConInfo was initialized*/
	metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
										 &pMasterContext);
	META_GO_FATAL_0(metaStatus == META_SUCCESS,
					"metaMitSetCurrentIndexMblock: metaMitGetMasterContext error!");


	/*
	  In case NEW current mblock is next to the OLD current
	  Move old current to prev, and set new current as current.
	*/
	if(pIndexCurrMblock->mblockNum ==
	   (pPlayContext->currentMitIndexMblock.mblockNum + 1U)
	  )
	{
		pPlayContext->prevMitIndexMblock = pPlayContext->currentMitIndexMblock;
		pPlayContext->currentMitIndexMblock = *pIndexCurrMblock;
		META_PRINT_DEBUG_2(
					   "metaMitSetCurrentIndexMblock: "
					   "Current changed to mblocknum=%d, Attr=0x%lx",
					   pIndexCurrMblock->mblockNum,
					   pIndexCurrMblock->attributes);
	}
	/*
	  In case NEW current mblock is the same as previous mblock
	*/
	else if(pIndexCurrMblock->mblockNum == pPlayContext->prevMitIndexMblock.mblockNum)
	{
		/*
		  if the NEW mblock ISN'T THE first mblock
		  Move prev to current, and load a new previous mblock.
		*/
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		if(pIndexCurrMblock->mblockNum > pMasterContext->indexFirstMblockNum)
		/*lint -save +e644*/
		{
			pPlayContext->currentMitIndexMblock = *pIndexCurrMblock;
			mBlock2BRead = pIndexCurrMblock->mblockNum - 1U;
		}
		/*
		  else
		  {
		  	if the NEW current mblock IS THE first mblock, and we have more then one mblock,
			we need to leave the first one as the previous, and the second one as the current.
		  }
		*/
	}
	/*
	  We need to set the new Current, and load a new Prev.
	*/
	else if(pIndexCurrMblock->mblockNum !=
	   		pPlayContext->currentMitIndexMblock.mblockNum)
	{
		pPlayContext->currentMitIndexMblock = *pIndexCurrMblock;
		mBlock2BRead = pIndexCurrMblock->mblockNum - 1U;
	}
	else
	{
	 	/*
	  	  Current mBlock wassn't changed, do nothing.
	  	*/
	}

	if( 	(metaStatus == META_SUCCESS)
		&&	(mBlock2BRead != META_INVALID_MBLOCK_NUM)
	  )
	{
		/*
		  read a NEW prev mblock from file, since current was changed
		*/
		metaStatus = MetaMitGetIndexMblock(
						playConHandle,
						mBlock2BRead,
						&(pPlayContext->prevMitIndexMblock));

		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "metaMitSetCurrentIndexMblock: "
						   "MetaMitGetIndexMblock for mBlock[%u]failed!",
						   mBlock2BRead);
		}
		else
		{
			/* Print Corresponding status */
			META_PRINT_DEBUG_2(
						   "metaMitSetCurrentIndexMblock: "
						   "newCurrentMblocknum=%d, newPrevMblocknum=%d,",
						   pPlayContext->currentMitIndexMblock.mblockNum,
						   pPlayContext->prevMitIndexMblock.mblockNum);
		}
	}


	/*
	    We can't load mblock's information in some of API routines (OpenRecord/OpenPlay etc...),
	    since meta_var.c and meta_ind API routines calls after mit,
	    and the initialization of mblock required information from meta_ind and meta_var.
	    for this reason we are trying to load them here.
	*/
	if(pMasterContext->firstIndexNonGcedMblock.mblockNum == META_INVALID_MBLOCK_NUM)
	{
		/*
		  If firstIndexNonGcedMblockNum is INVALID, print a warning,
		  and search for it in the Index mblock table.
		*/
		if(pMasterContext->firstIndexNonGcedMblockNum == META_INVALID_MBLOCK_NUM)
		{
			META_PRINT_WARN_0(
						   "metaMitSetCurrentIndexMblock:"
						   " firstIndexNonGcedMblockNum is invalid,"
						   " search for it");

			metaStatus = MetaMitGetFirstIndexMblock(
							pPlayContext->playConHandle ,
							META_MIT_ATTRIBUTE_UNDEFINED,
							META_MIT_ATTRIBUTE_WAS_GCED,
							&pMasterContext->firstIndexNonGcedMblock);

			if(metaStatus == META_SUCCESS)
			{
				/* Print Corresponding status */
				META_PRINT_DEBUG_1(
							 "metaMitSetCurrentIndexMblock : firstIndexNonGcedMblock"
							 " have been updated to mblockNum[%u]",
							 pMasterContext->firstIndexNonGcedMblock.mblockNum);

				/*
				  Update firstIndexNonGcedMblockNum on master context
				*/
				pMasterContext->bMitMstrDescUpdated = XTRUE;
				pMasterContext->firstIndexNonGcedMblockNum =
				pMasterContext->firstIndexNonGcedMblock.mblockNum;
			}
			else
			{
				META_PRINT_WARN_1(
						   "metaMitSetCurrentIndexMblock:"
						   " MetaMitGetFirstIndexMblock failed,"
						   " metaStatus=0x%x",
						   metaStatus);
			}
		}
		/*
		  firstIndexNonGcedMblockNum is VALID, read it.
		*/
		else
		{
			metaStatus = MetaMitGetIndexMblock(
							pPlayContext->playConHandle,
							pMasterContext->firstIndexNonGcedMblockNum,
							&pMasterContext->firstIndexNonGcedMblock);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding status */
				META_PRINT_DEBUG_1(
							 "metaMitSetCurrentIndexMblock : failed to load"
							 " first non GCED mblockNum[%u]",
							 pMasterContext->firstIndexNonGcedMblockNum);
			}
		}
	}


	/*
	  We are in append and current/prev didn't loaded yet, so load them.
	  NOTE : If currentMitIndexMblock is INVALID, prevMitIndexMblock is also INVALID
	*/
	if(		(pMasterContext->bLoadCache == XTRUE)
		&&	(pMasterContext->currentMitIndexMblock.mblockNum ==
			 META_INVALID_MBLOCK_NUM)
	  )
	{
		metaStatus = metaMitLoadMstrIndexCurrentPrev(pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitSetCurrentIndexMblock: "
						   "metaMitLoadMstrIndexCurrentPrev failed!");
		}
	}
META_EXIT_POINT:

	return metaStatus;
}


/******************************************************************************
 *
 * metaMitSetAssignContextEntries	-- Set the assignments context entries
 *
 * This function is responsible for calculate and set the master context
 *  first and last assign mblocks
 * NOTE : We assume that we don't need to compute the first mblock
 *		 It is set to FIRST_MBLOCK_NUMBER.
 * 		 The last mblock number is calculated using file length.
 * INPUTS
 *		pMasterContext		Play Context number
 *		baseOffset			The start offset of data in the MIT assignments file
 *		endOffset				The end offset of data in the MIT assignments file
 *
 * OUTPUTS
 *
 ******************************************************************************/
static META_STATUS metaMitSetAssignContextEntries(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				META_FILE_OFF					baseOffset,
				META_FILE_OFF					endOffset)

{
	META_DEBUG_DEFINE_FUNC("metaMitSetAssignContextEntries");

	XULONG		numEntLow;
	XLONG		numEntHigh;
	XI64		numEntries64;
	XI64		entryMsbLen64;
	META_STATUS	metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = META_SUCCESS;

	if(XI64Equal0(&endOffset))
	{
		/*
		  We don't have any mblock, set first and last as invalid
		*/
		pMasterContext->assignFirstMblockNum = META_INVALID_MBLOCK_NUM;
		pMasterContext->assignLastMblockNum = META_INVALID_MBLOCK_NUM;
	}
	else
	{
		/*
		  Set first as one
		*/
		pMasterContext->assignFirstMblockNum = FIRST_MBLOCK_NUMBER;

		/*
		  Calculate LastMblockNum
		*/

		/* we added this validation to avoid core dump in case fs returns incorrect values with a status success */
		META_GO_SET_ERROR_0((pMasterContext->assignMblockMsbLen != 0U),
							metaStatus,
							META_FAILURE,
							"Unexpected value for: pMasterContext->assignMblockMsbLen, assignMblockMsbLen=0");

		XI64SetLong(&entryMsbLen64, 0, (XULONG)pMasterContext->assignMblockMsbLen);
		XI64Div(&numEntries64, &endOffset, &entryMsbLen64);
		XI64GetLong(&numEntries64, &numEntHigh, &numEntLow);

		pMasterContext->assignLastMblockNum = (META_MBLOCK_NUM)numEntLow;
	}

	META_PRINT_DEBUG_3(
				   "metaMitSetAssignContextEntries :"
				   ": StartOffset[%s], EndOffset[%s], NumEntries[%d]",
				   MetaUtlXi64ToHex(baseOffset, hex64Buffer1),
				   MetaUtlXi64ToHex(endOffset, hex64Buffer2),
				   pMasterContext->assignLastMblockNum);

META_EXIT_POINT:
	return metaStatus;
}


/******************************************************************************
 *
 * metaMitSetIndexContextEntries	-- Set the index context entries
 *
 * This function is responsible for calculate and set the master context
 *  first and last index mblocks
 * NOTE : We assume that we don't need to compute the first mblock
 *		 It is set to FIRST_MBLOCK_NUMBER.
 * 		 The last mblock number is calculated using file length.
 * INPUTS
 *		pMasterContext		Play Context number
 *		baseOffset			The start offset of data in the MIT assignments file
 *		endOffset				The end offset of data in the MIT assignments file
 *
 * OUTPUTS
 *
 ******************************************************************************/
static void metaMitSetIndexContextEntries(
				MIT_MASTER_CONTEXT			   *pMasterContext,
				META_FILE_OFF					baseOffset,
				META_FILE_OFF					endOffset)
{
	META_DEBUG_DEFINE_FUNC("metaMitSetIndexContextEntries");

	XULONG	numEntLow;
	XLONG	numEntHigh;
	XI64	numEntries64;
	XI64	entryMsbLen64;

#ifndef META_NON_DEBUG
		META_HEX64				hex64Buffer1;
		META_HEX64				hex64Buffer2;
		UNUSED_ARGUMENT(hex64Buffer1);
		UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if(XI64Equal0(&endOffset))
	{
		/*
		  We don't have any mblock, set first and last as invalid
		*/
		pMasterContext->indexFirstMblockNum = META_INVALID_MBLOCK_NUM;
		pMasterContext->indexLastMblockNum = META_INVALID_MBLOCK_NUM;
	}
	else
	{
		/*
		  Set first as one
		*/
		pMasterContext->indexFirstMblockNum = FIRST_MBLOCK_NUMBER;

		/*
		  Calculate LastMblockNum
		*/
		XI64SetLong(&entryMsbLen64, 0, (XULONG)pMasterContext->indexMblockMsbLen);
		XI64Div(&numEntries64, &endOffset, &entryMsbLen64);
		XI64GetLong(&numEntries64, &numEntHigh, &numEntLow);

		pMasterContext->indexLastMblockNum = (META_MBLOCK_NUM)numEntLow;
	}

	META_PRINT_DEBUG_3(
				   "metaMitSetIndexContextEntries :"
				   " StartOffset[%s], EndOffset[%s], NumEntries[%d]",
				   MetaUtlXi64ToHex(baseOffset, hex64Buffer1),
				   MetaUtlXi64ToHex(endOffset, hex64Buffer2),
				   pMasterContext->indexLastMblockNum);

	return;
}


/******************************************************************************
 *
 * metaMitLoadMstrAssignCurrentPrev -- loads current and prev assignment mblocks to master context
 *
 * This function is respondible for loading the current and prev on the master context.
 *		it in use in during append.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitLoadMstrAssignCurrentPrev(
						MIT_MASTER_CONTEXT			   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitLoadMstrAssignCurrentPrev");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO 	masterConInfo;
	META_MIT_ASSIGN_MBLOCK	tmpAssignMblock;

	metaStatus = META_SUCCESS;

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
		 										  XFALSE,
		 										  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitLoadMstrAssignCurrentPrev: "
						   "MetaUtlGetMasterContextInfo error!");
 		}
	}

	/*
	  Load current assign mblock into memory
	*/
	metaStatus = MetaMitGetAssignMblock(
						masterConInfo.playConHandle,
						pMasterContext->assignLastMblockNum,
						&tmpAssignMblock);
	if( 	(metaStatus != META_SUCCESS)
		||	(tmpAssignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
	  )
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_1(
					   "metaMitLoadMstrAssignCurrentPrev: %s",
					   (metaStatus != META_SUCCESS) ?
					   "MetaMitGetAssignMblock failed" :
					   "Invalid last Mlbock in assign MIT table");
	}
	else
	{
		pMasterContext->currentMitAssignMblock = tmpAssignMblock;
	}

	/*
	  If exists, load prev index mblock into memory
	*/
	if( 	(metaStatus == META_SUCCESS)
		&&	(pMasterContext->assignLastMblockNum >
			 pMasterContext->assignFirstMblockNum)
	  )
	{
		metaStatus = MetaMitGetAssignMblock(
							masterConInfo.playConHandle,
							(META_MBLOCK_NUM)(pMasterContext->assignLastMblockNum-1U),
							&tmpAssignMblock);

		if( 	(metaStatus != META_SUCCESS)
			||	(tmpAssignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		  )
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "metaMitLoadMstrAssignCurrentPrev: %s",
						   (metaStatus != META_SUCCESS) ?
						   "MetaMitGetAssignMblock failed" :
						   "Invalid prev to last Mlbock "
							"in assign MIT table");
		}
		else
		{
			/*
			  Set prev mblock
			*/
			pMasterContext->prevMitAssignMblock = tmpAssignMblock;
		}
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaMitLoadMstrIndexCurrentPrev -- loads current and prev index mblocks to master context
 *
 * This function is respondible for loading the current and prev on the master context.
 *		it in use in during append.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitLoadMstrIndexCurrentPrev(
						MIT_MASTER_CONTEXT			   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitLoadMstrIndexCurrentPrev");

	META_STATUS				metaStatus;
	MASTER_CONTEXT_INFO 	masterConInfo;
	META_MIT_INDEX_MBLOCK	tmpIndexMblock;

	metaStatus = META_SUCCESS;

	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		 */
		 metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
		 										  XFALSE,
		 										  &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "metaMitLoadMstrIndexCurrentPrev: "
						   "MetaUtlGetMasterContextInfo error!");
 		}
	}

	/*
	  Load current index mblock into memory
	*/
	metaStatus = MetaMitGetIndexMblock(
						masterConInfo.playConHandle,
						pMasterContext->indexLastMblockNum,
						&tmpIndexMblock);
	if( 	(metaStatus != META_SUCCESS)
		||	(tmpIndexMblock.mblockNum == META_INVALID_MBLOCK_NUM)
	  )
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_1(
					   "metaMitLoadMstrIndexCurrentPrev: %s",
					   (metaStatus != META_SUCCESS) ?
					   "MetaMitGetIndexMblock failed" :
					   "Invalid last Mlbock in index MIT table");
	}
	else
	{
		pMasterContext->currentMitIndexMblock = tmpIndexMblock;
	}

	/*
	  If exists, load prev index mblock into memory
	*/
	if( 	(metaStatus == META_SUCCESS)
		&&	(pMasterContext->indexLastMblockNum >
			 pMasterContext->indexFirstMblockNum)
	  )
	{
		metaStatus = MetaMitGetIndexMblock(
							masterConInfo.playConHandle,
							(META_MBLOCK_NUM)(pMasterContext->indexLastMblockNum-1U),
							&tmpIndexMblock);

		if( 	(metaStatus != META_SUCCESS)
			||	(tmpIndexMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		  )
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_1(
						   "metaMitLoadMstrIndexCurrentPrev: %s",
						   (metaStatus != META_SUCCESS) ?
						   "MetaMitGetIndexMblock failed" :
						   "Invalid prev to last Mlbock "
							"in index MIT table");
		}
		else
		{
			/*
			  Set prev mblock
			*/
			pMasterContext->prevMitIndexMblock = tmpIndexMblock;
		}
	}

	return metaStatus;

}


/******************************************************************************
 *
 * metaMitResetAssignCache --Resets all cached assign mblocks
 *
 * This function is respondible for resets all cached assign mblocks for a given master context.
 *		it is in used, when truncating the assign mit file, and assign mblock's are trucated.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitResetAssignCache(MIT_MASTER_CONTEXT     *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitResetContext");

	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MIT_PLAY_CONTEXT		*pPlayContext;

	META_PRINT_DEBUG_1(
				   "con=0x%lx",
				   pMasterContext->masterConHandle);

	metaStatus = META_SUCCESS;

	/*
	  Reset current /prev assign mblocks
	*/
	metaMitResetAssignMblock((&pMasterContext->currentMitAssignMblock));
	metaMitResetAssignMblock((&pMasterContext->prevMitAssignMblock));

	/*
	  	Reset first NON GCED
	  	This is necessary since truncate might have changed the end offsets in the
	  	first NON GCED so we need to make sure that the cache is in sync
	*/
	metaMitResetAssignMblock((&pMasterContext->firstAssignNonGcedMblock));

	pMasterContext->bLoadCache = XTRUE;

	/*
		Go thru all play contexts and reset their caches
	*/
	contextOff = 0U;
	metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
										   &contextOff,
										   &playConHandle);

	while(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, returning failure on error.
		*/
		metaStatus = metaMitGetPlayContext(playConHandle,
										   META_NULL_HANDLE,
										   &pPlayContext);

		if (metaStatus == META_SUCCESS)
		{
			if (pPlayContext->playConHandle != META_NULL_HANDLE)
			{
				META_PRINT_TRACE_1("Found playConHandle=0x%lx, reset assign mblock cache",
									pPlayContext->playConHandle);
				metaMitResetAssignMblock((&pPlayContext->prevMitAssignMblock));
				metaMitResetAssignMblock((&pPlayContext->currentMitAssignMblock));
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			contextOff++;
			metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
												   &contextOff,
												   &playConHandle);
		}
	} /* while */

	/*
	  Verify to return the correct status
	*/
	if (metaStatus == META_FAIL_NO_AVAIL_CONTEXT)
	{
		metaStatus = META_SUCCESS;
	}

	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					" con=0x%lx  Error occurred, "
					"metaStatus[0x%x]",
					 pMasterContext->masterConHandle,
					 metaStatus);
	}

	return metaStatus;
}


/******************************************************************************
 *
 * metaMitResetIndexCache --Resets all cached index mblocks
 *
 * This function is respondible for resets all cached index mblocks for a given master context.
 *		it is in used, when truncating the index mit file, and index mblock's are trucated.
 *
 * INPUTS
 *		pMasterContext		MIT master context of the recording
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS metaMitResetIndexCache(MIT_MASTER_CONTEXT     *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("metaMitResetContext");

	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	MIT_PLAY_CONTEXT		*pPlayContext;

	META_PRINT_DEBUG_1(
				   " con=0x%lx",
				   pMasterContext->masterConHandle);

	metaStatus = META_SUCCESS;

	/*
	  Reset current /prev index mblocks
	*/
	metaMitResetIndexMblock((&pMasterContext->currentMitIndexMblock));
	metaMitResetIndexMblock((&pMasterContext->prevMitIndexMblock));

	/*
	  	Reset first NON GCED
		This is necessary since truncate might have changed the end offsets in the
		first NON GCED so we need to make sure that the cache is in sync
	*/
	metaMitResetIndexMblock((&pMasterContext->firstIndexNonGcedMblock));

	pMasterContext->bLoadCache = XTRUE;
	/*
		Go thru all play contexts and reset their caches
	*/
	contextOff = 0U;
	metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
										   &contextOff,
										   &playConHandle);

	while(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Play Context, returning failure on error.
		*/
		metaStatus = metaMitGetPlayContext(playConHandle,
										   META_NULL_HANDLE,
										   &pPlayContext);

		if (metaStatus == META_SUCCESS)
		{
			if (pPlayContext->playConHandle != META_NULL_HANDLE)
			{
				META_PRINT_TRACE_1("Found playConHandle=0x%lx, reset index mblock cache",
									pPlayContext->playConHandle);
				metaMitResetIndexMblock((&pPlayContext->prevMitIndexMblock));
				metaMitResetIndexMblock((&pPlayContext->currentMitIndexMblock));
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			contextOff++;
			metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
												   &contextOff,
												   &playConHandle);
		}
	} /* while */

	/*
	  Verify to return the correct status
	*/
	if (metaStatus == META_FAIL_NO_AVAIL_CONTEXT)
	{
		metaStatus = META_SUCCESS;
	}

	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_ERROR_2(
					" con=0x%lx  Error occurred, "
					"metaStatus[0x%x]",
					 pMasterContext->masterConHandle,
					 metaStatus);
	}

	return metaStatus;
}


/******************************************************************************/
static void metaMitPrintIndexMblock(const META_MIT_INDEX_MBLOCK   *pMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintIndexMblock");

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	/* Print Corresponding info */
	META_PRINT_DEBUG_6(
				   "metaMitPrintIndexMblock I:"
				   " MblockNumber=%d, Attr=0x%lx, firstEnt=%lu, firstOff=%s,"
				   " firstPkt=%s, firstTime=%s",
				   pMblock->mblockNum,
				   pMblock->attributes,
				   pMblock->firstIndexEntry,
				   MetaUtlXi64ToHex(pMblock->firstIndexFileOff, hex64Buffer1),
				   MetaUtlXi64ToHex(pMblock->firstIndexPacket, hex64Buffer2),
				   MetaUtlXi64ToHex(pMblock->firstIndexTime, hex64Buffer3));



	META_PRINT_DEBUG_4(
				   "metaMitPrintIndexMblock II: numEntries=%u"
				   " lastOff=%s, lastPkt=%s, lastTime=%s",
				   pMblock->numIndexEntries,
				   MetaUtlXi64ToHex(pMblock->lastIndexFileOff, hex64Buffer1),
				   MetaUtlXi64ToHex(pMblock->lastIndexPacket, hex64Buffer2),
				   MetaUtlXi64ToHex(pMblock->lastIndexTime, hex64Buffer3));

	return;
}


/******************************************************************************/
#ifndef META_NON_DEBUG
static void metaMitPrintIndexMblockHeader(META_CONTEXT conHandle)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintIndexMblockHeader");

	/* Print Corresponding info */

	META_PRINT_DEBUG_1( "PrintMblock: INDEX MBLOCKS: (con=0x%lx)",conHandle);
	META_PRINT_DEBUG_0(
				   "PrintMblock: #    Attr FrstEnt FirstIndexFileOff FirstIndexPacket  "
				   "FirstIndexTime    #Ent  LastIndexFileOff  LastIndexPacket   LastIndexTime    ");

	META_PRINT_DEBUG_0(
				   "PrintMblock:|----|----|-------|-----------------|-----------------|"
				   "-----------------|-----|-----------------|-----------------|-----------------|");

	return;
}
#endif

/******************************************************************************/
#ifndef META_NON_DEBUG
static void metaMitPrintIndexMblockData(const META_MIT_INDEX_MBLOCK  *pMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintIndexMblockData");

		META_HEX64				hex64Buffer1;
		META_HEX64				hex64Buffer2;
		META_HEX64				hex64Buffer3;
		META_HEX64				hex64Buffer4;
		META_HEX64				hex64Buffer5;
		META_HEX64				hex64Buffer6;
		char					printBuffer[500];

	/* Print Corresponding info */

	sprintf(printBuffer,
						"%4d|%4lx|%7lu|%17s|%17s|"
						"%17s|%5u|%17s|%17s|%17s|",
						pMblock->mblockNum,
						pMblock->attributes,
						pMblock->firstIndexEntry,
						MetaUtlXi64ToHex(pMblock->firstIndexFileOff, hex64Buffer1),
						MetaUtlXi64ToHex(pMblock->firstIndexPacket, hex64Buffer2),
						MetaUtlXi64ToHex(pMblock->firstIndexTime, hex64Buffer3),
						pMblock->numIndexEntries,
						MetaUtlXi64ToHex(pMblock->lastIndexFileOff, hex64Buffer4),
						MetaUtlXi64ToHex(pMblock->lastIndexPacket, hex64Buffer5),
						MetaUtlXi64ToHex(pMblock->lastIndexTime, hex64Buffer6));

	META_PRINT_DEBUG_1("PrintMblock:|%s",printBuffer);

	return;
}
#endif

/******************************************************************************/
static void metaMitPrintAssignMblock(const META_MIT_ASSIGN_MBLOCK	*pMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintAssignMblock");

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer5);
#endif

	/* Print Corresponding info */

	META_PRINT_DEBUG_4(
				   "metaMitPrintAssignMblock I : "
				   "mblockNumber=%d, Attr=0x%lx, "
				   "firstAssign=%lu, numAssigns=%d",
				   pMblock->mblockNum,
				   pMblock->attributes,
				   pMblock->firstAssign,
				   pMblock->numAssigns);

	META_PRINT_DEBUG_6(
				   "metaMitPrintAssignMblock II : "
				   "firstAssignFileOff=%s, lastAssignFileOff=%s, "
				   "firstValFileOff=%s, lastValFileOff=%s, "
				   "lastValFileOffsetDelta=%lu, refreshPacketNum=%s",
				   MetaUtlXi64ToHex(pMblock->firstAssignFileOff, hex64Buffer1),
				   MetaUtlXi64ToHex(pMblock->lastAssignFileOff, hex64Buffer2),
				   MetaUtlXi64ToHex(pMblock->firstValFileOff, hex64Buffer3),
				   MetaUtlXi64ToHex(pMblock->lastValFileOff, hex64Buffer4),
				   pMblock->lastValFileOffsetDelta,
				   MetaUtlXi64ToHex(pMblock->refreshPacketNum, hex64Buffer5));

	return;
}

/******************************************************************************/
#ifndef META_NON_DEBUG
static void metaMitPrintAssignMblockHeader(META_CONTEXT conHandle)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintAssignMblockHeader");

	/* Print Corresponding info */
	META_PRINT_DEBUG_1( "PrintMblock: ASSIGN MBLOCKS: (con=0x%lx)", conHandle);
	META_PRINT_DEBUG_0(
				   "PrintMblock: #    Attr FrstAsgn #Asgn FirstAssignFilOff "
				   "LastAssignFileOff FirstValFileOff   LastValFileOff    LastValFilOffDelta RefreshPacketNum");

	META_PRINT_DEBUG_0(
				   "PrintMblock:|----|----|--------|-----|-----------------|"
				   "-----------------|-----------------|-----------------|-----------------|----------------|");

	return;
}
#endif

/******************************************************************************/
#ifndef META_NON_DEBUG
static void metaMitPrintAssignMblockData(const META_MIT_ASSIGN_MBLOCK	*pMblock)
{
	META_DEBUG_DEFINE_FUNC("metaMitPrintAssignMblockData");

	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	char					printBuffer[500];

	/* Print Corresponding info */

	sprintf(printBuffer,
					"|%4d|%4lx|%8lu|%5d|%17s|"
					"%17s|%17s|%17s|%17lu|%17s|",
					pMblock->mblockNum,
					pMblock->attributes,
					pMblock->firstAssign,
					pMblock->numAssigns,
					MetaUtlXi64ToHex(pMblock->firstAssignFileOff, hex64Buffer1),
					MetaUtlXi64ToHex(pMblock->lastAssignFileOff, hex64Buffer2),
					MetaUtlXi64ToHex(pMblock->firstValFileOff, hex64Buffer3),
					MetaUtlXi64ToHex(pMblock->lastValFileOff, hex64Buffer4),
					pMblock->lastValFileOffsetDelta,
					MetaUtlXi64ToHex(pMblock->refreshPacketNum, hex64Buffer5));

	META_PRINT_DEBUG_1("PrintMblock:%s",printBuffer);

	return;
}

#endif

/******************** TEST FUNCTIONS ******************************************/
#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaMitPlayContextStat	(META_CONTEXT		playConHandle,
									 	 int				fullStat)

{
	META_DEBUG_DEFINE_FUNC("MetaMitPlayContextStat");

	META_STATUS  			metaStatus;
	PLAY_CONTEXT_INFO 		playConInfo;
	MIT_MASTER_CONTEXT		*pMasterContext;
	META_MIT_ASSIGN_MBLOCK 	assignMblock;
	META_MIT_INDEX_MBLOCK 	indexMblock;
	META_MBLOCK_NUM			i;

	META_PRINT_DEBUG_0( "MetaMitPlayContextStat");

	/*
	  Get the Play Context Info, print failure on error.
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitPlayContextStat: "
					   "MetaUtlGetPlayContextInfo error!");
	}

	if(metaStatus == META_SUCCESS)
	{
		metaStatus = metaMitGetMasterContext(playConInfo.masterConHandle,
											 &pMasterContext);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitPlayContextStat: "
						   "metaMitGetMasterContext error!");
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaMitPrintAssignMblockHeader(playConHandle);
		/*lint -save -e644*/
		/*the variable pMasterContext was initialized*/
		for (i=pMasterContext->assignFirstMblockNum; i<=pMasterContext->assignLastMblockNum; i++)
		/*lint -save +e644*/
		{
			metaStatus = MetaMitGetAssignMblock(playConHandle, i, &assignMblock);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitPlayContextStat: "
							   "MetaMitGetAssignMblock error!");
			}
			else
			{
				metaMitPrintAssignMblockData(&assignMblock);
			}
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaMitPrintIndexMblockHeader(playConHandle);
		for (i=pMasterContext->indexFirstMblockNum; i<=pMasterContext->indexLastMblockNum; i++)
		{
			metaStatus = MetaMitGetIndexMblock(playConHandle, i, &indexMblock);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitPlayContextStat: "
							   "MetaMitGetIndexMblock error!");
			}
			else
			{
				metaMitPrintIndexMblockData(&indexMblock);
			}
		}
	}
	return META_SUCCESS;
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaMitRecordContextStat	(META_CONTEXT		masterConHandle,
											 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaMitRecordContextStat");

	META_STATUS  			metaStatus;
	META_MIT_ASSIGN_MBLOCK 	assignMblock;
	META_MIT_INDEX_MBLOCK 	indexMblock;
	MIT_MASTER_CONTEXT		*pMasterContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_MBLOCK_NUM			i;

	META_PRINT_DEBUG_0( "MetaMitRecordContextStat");

	metaStatus = metaMitGetMasterContext(masterConHandle,
										 &pMasterContext);
	if(metaStatus != META_SUCCESS)
	{
		/* Print Corresponding error */
		META_PRINT_FATAL_0(
					   "MetaMitRecordContextStat: "
					   "metaMitGetMasterContext error!");
	}
	if(metaStatus == META_SUCCESS)
	{
		/*
		  Get the Master Context Info, print failure on error.
		*/
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if(metaStatus != META_SUCCESS)
		{
			/* Print Corresponding error */
			META_PRINT_FATAL_0(
						   "MetaMitRecordContextStat: "
						   "MetaUtlGetMasterContextInfo error!");
		}
	}



	if(metaStatus == META_SUCCESS)
	{
		metaMitPrintAssignMblockHeader(masterConHandle);
		for (i=pMasterContext->assignFirstMblockNum; i<=pMasterContext->assignLastMblockNum; i++)
		{
			/*lint -save -e644*/
			/*the variable masterConInfo was initialized*/
			metaStatus = MetaMitGetAssignMblock(masterConInfo.playConHandle, i, &assignMblock);
			/*lint -save +e644*/
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitPlayContextStat: "
							   "MetaMitGetAssignMblock error!");
			}
			else
			{
				metaMitPrintAssignMblockData(&assignMblock);
			}
		}
	}

	if(metaStatus == META_SUCCESS)
	{
		metaMitPrintIndexMblockHeader(masterConHandle);
		for (i=pMasterContext->indexFirstMblockNum; i<=pMasterContext->indexLastMblockNum; i++)
		{
			metaStatus = MetaMitGetIndexMblock(masterConInfo.playConHandle, i, &indexMblock);
			if(metaStatus != META_SUCCESS)
			{
				/* Print Corresponding error */
				META_PRINT_FATAL_0(
							   "MetaMitPlayContextStat: "
							   "MetaMitGetIndexMblock error!");
			}
			else
			{
				metaMitPrintIndexMblockData(&indexMblock);
			}
		}
	}
	return META_SUCCESS;
}
#endif

