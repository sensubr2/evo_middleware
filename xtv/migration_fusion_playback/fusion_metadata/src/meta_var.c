/******************************************************************************
 *
 * meta_var.c -- Meta Data Variables source file
 *
 * This file contains the functions that provide access to the Meta Manager's
 * Meta Data Variables.  These include the global functions of the XTV Meta
 * Manager API, and also local functions called from within the module.
 *
 *** Many functions within this module contain "critical sections" of code,
 *** which are executed under the protection of the Context Semaphore.  This
 *** Semaphore is acquired by the call to function getMasterContextAndSem/getPlayContext,
 *** and any subsequent return must be done via a call to releaseContext to release it.
 ***
 *** Moreover, none of the global functions in this module may be called from a
 *** function which itself has acquired the Context Semaphore!  Such a call
 *** would result in a system deadlock.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 27-07-04 9:28 $
 *					 $Revision: 93 $
 *
 ******************************************************************************/

#include <stddef.h>
#include <string.h>
#include <limits.h>
#include "meta_def.h"
#include "meta_def_nds.h"
#ifdef META_MFS_PLATFORM
#include "meta_mfs_int.h"
#endif
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_buf.h"
#include "meta_var.h"
#include "meta_sup.h"
#include "meta_man.h"
#include "meta_mit.h"
#include "meta_rsp.h"
#include "meta_params.h"
#include "meta_mem.h"

#ifdef META_MBLOCK_TEST
#include "meta_test.h"
#endif
#if defined(META_MFS_PLATFORM) && defined(META_BUILD_FUSION)
#include "systemlocator.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_FUSION_META_VAR_FILE_ID, "META_VAR");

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

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_var.c"
static const char *helloString		= FILE_NAME;
#endif

#define DESCRIPTORS_VER		DARWIN_DESC_VER + 1	/* current Descriptors Structures Version */
#define DARWIN_DESC_VER		100	/* current Descriptors Structures Version */
#define OLD_HDR_DESC_VER	4	/* Version with Index header in Index File */
#define MIN_DESC_VER		4	/* oldest Version supported */
/******************** TYPE DEFINITIONS ****************************************/

/*
  The following INT_xxx types are defined for internal storage of values passed
  in to functions as larger types.  The functions receiving the values must
  check that their values are within the specified limits.
 */
typedef	XUSHORT				INT_NAME_LENGTH;	/* Group/Variable name len	*/
#define MAX_NAME_LENGTH		USHRT_MAX
typedef	XUSHORT				INT_VALUE_LENGTH;	/* Assignment Value length	*/
#define MAX_VALUE_LENGTH	USHRT_MAX

#define NUM_ASSIGNS_TO_PRINT	50U

/* 	At x30, the gap between two calls to MetaSetPlaybackPacketNumber is 4 seconds (content time).
	The highest video bit rate is 20Mbps. We add factor of 10. The calculation is: 20,000,000/8/188*4*10 */
#define MAX_PACKETS_BETWEEN_SET_PACKET 	532000U

typedef struct _ASSIGNMENT_DLINK
{
	META_ASSIGNMENT			next;			/* -> next Assignment in list */
	META_ASSIGNMENT			prev;			/* -> previous Assignment in list */
} ASSIGNMENT_DLINK;

typedef struct _VAR_GROUP_MSTR_LOOKUP
{
	META_NAME_BLOCK_OFF		nameOff;		/* -> name (in name block) */
	INT_NAME_LENGTH			nameLength;		/* length of name */
	META_GROUP				parentGroup;	/* parent group */
} VAR_GROUP_MSTR_LOOKUP;

/* data that is relevant for variables and groups, data that relevant only for variable is defined at VAR_PLAY_DESC */
typedef struct _VAR_GROUP_PLAY_LOOKUP
{
	META_FN_ASSIGN_NOTIFY		fnAssignInEffectNotify;	/* Assignment notification func */
} VAR_GROUP_PLAY_LOOKUP;


/*
  Define the VAR_GROUP_MSTR_LOOKUP fields that may be present in a Descriptors File
  that we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_LOOKUP_NAME_OFF = STRUCT_FIELD_INT_BASE,
	FIELD_LOOKUP_NAME_LEN,
	FIELD_LOOKUP_PARENT
};
typedef XUCHAR				LOOKUP_MSB_HEAD[20];

typedef struct _ASSIGNMENT_DESC
{
	META_PACKET_NUM			assignPacket;		/* packet number when assigned */
	META_PACKET_NUM			origAssignPacket;	/* the original packet number of the assignment */
	META_FILE_OFF			valueOff;			/* offset of Value in Block */
	INT_VALUE_LENGTH		valueLength;		/* length of Value */
	META_VARIABLE			variableHandle;		/* -> Variable's Descriptor */
	ASSIGNMENT_DLINK		contextDLink;		/* Context assignments list head */
	ASSIGNMENT_DLINK		varDLink;			/* Variable assignments list head */
} ASSIGNMENT_DESC;

/*
  Define the ASSIGNMENT_DESC fields that may be present in a Descriptors File
  that we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_ASSIGN_PACKET = STRUCT_FIELD_INT_BASE,
	FIELD_ASSIGN_VAL_OFF,
	FIELD_ASSIGN_VAL_LEN,
	FIELD_ASSIGN_VARIABLE,
	FIELD_ASSIGN_CON_NEXT,
	FIELD_ASSIGN_CON_PREV,
	FIELD_ASSIGN_VAR_NEXT,
	FIELD_ASSIGN_VAR_PREV,
	FIELD_ASSIGN_ORIG_PACKET = STRUCT_FIELD_OPT_BASE
};
typedef XUCHAR				ASSIGN_MSB_HEAD[32];

typedef struct _VAR_MASTER_DESC
{
	ASSIGNMENT_DESC			latestAssignDesc;	/* record time: most recent */
	ASSIGNMENT_DLINK		assignListHead;		/* Var's Assigns list header */
	META_ASSIGNMENT			firstPostCutAssign;	/* record: first after next cut */
	XBOOL					bDescUpdated;		/*
													indicates if the last assignment
													was updated in the descriptor during
													truncate (for prepare-run-free-prepare scenario)
													or it should be updated in prepare stage
												*/

} VAR_MASTER_DESC;

/* data that is relevant only for variable, data that is also relevant to group is defined at VAR_GROUP_PLAY_LOOKUP */
typedef struct _VAR_PLAY_DESC
{
	META_ASSIGNMENT				currentAssign;		/* play time: current */
	META_VARIABLE				nextChanged;		/* next in Changed Vars list */
	META_PACKET_NUM				lastOrigNotifiedPkt;/* the original packet of the last notified assignment */
#ifdef META_AD_SMART
	META_FN_BUF_CHANGED_NOTIFY	fnBufChangedNotify; /* buffer change notification function */
	META_PACKET_NUM				currentAssignPacket;/* the packet of currentAssign */
	META_PACKET_NUM	 			firstNotifiedPkt;		/* lowest assignment that was notified at the last notification */
	META_PACKET_NUM	 			lastNotifiedPkt;		/* highest assignment that was notified at the last notification */
	META_ASSIGNMENT				nextOfCurrentAssign;/* the next of the current assignment */
#endif
	META_FN_ASSIGN_NOTIFY		fnNewAssignStoredNotify;	/* new assignment stored notification function */
} VAR_PLAY_DESC;

/*
  Define the VAR_MASTER_DESC fields that may be present in a Descriptors File
  that we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_VAR_NEXT = STRUCT_FIELD_INT_BASE,
	FIELD_VAR_PREV,
	/*
	  firstPostCutAssign should be saved for a possible Append.  But if it isn't
	  present, because the recording was made with an older version of the
	  Metadata, that shouldn't prevent normal Playback.
	 */
	FIELD_VAR_FIRST_POST = STRUCT_FIELD_OPT_BASE
};
typedef XUCHAR				VAR_MSB_HEAD[20];

typedef struct _VAR_MASTER_CONTEXT
{
	META_CONTEXT			masterConHandle;    /* The master context handle */
	XULONG					descVersion;		/* structures version */
	unsigned int			contextMsbHeadLen;	/* bytes in MSB Context Header */
	unsigned int			contextMsbLen;		/* bytes in MSB Context */
	META_FILE_OFF			contextMsbOff;		/* offset of MSB Context */
	META_FILE_OFF			contextArraysOff;	/* offset of Context Desc Arrays */
	unsigned int			conversionCount;	/* # times files were converted */
	META_GROUP_LEVEL		groupLevels;		/* max group hierarchy levels */
	META_GROUP				maxGroups;			/* max Groups that may define */
	META_GROUP				numGroups;			/* num Groups defined so far */
	VAR_GROUP_MSTR_LOOKUP  *aGroupMstrLookup;	/* Groups Master lookup array */
	LOOKUP_MSB_HEAD			lookupMsbHead;		/* Header for MSB Lookup */
	unsigned int			lookupMsbLen;		/* bytes in MSB Lookup */
	META_VARIABLE			maxVars;			/* max Variables that may define */
	META_VARIABLE			numVars;			/* num Variables defined so far */
	META_ASSIGNMENT			numAssigns;			/* num Assignments so far */
	VAR_GROUP_MSTR_LOOKUP  *aVarMstrLookup;		/* Variables Master lookup array */
	VAR_MASTER_DESC		   *aVarMstrDesc;		/* Variables Master Descriptors array */
	VAR_MSB_HEAD			variableMsbHead;	/* Header for MSB Variable */
	unsigned int			variableMsbLen;		/* bytes in MSB Variable */
	char				   *pNameBlock;			/* Group and Variable Names */
	META_NAME_BLOCK_OFF		nameBlockLen;		/* max length of Names Block */
	META_NAME_BLOCK_OFF		nameBlockNext;		/* -> next Name in Block */
	ASSIGNMENT_DLINK		assignListHead;		/* Assignments linked list head */
	ASSIGN_MSB_HEAD			assignMsbHead;		/* Header for MSB Assignment */
	unsigned int			assignMsbLen;		/* bytes in MSB Assignment */
	META_PACKET_NUM			cutPointPacketNum;	/* last Cut Point */
	META_ASSIGNMENT			firstAssign;		/* first that hasn't been Cut */
	META_ASSIGNMENT			firstPostCutAssign;	/* first after last Cut */
	META_ASSIGNMENT			oldstPostCutAssign;	/* first to keep after next Cut */
	/* Record-time fields */
	META_CONTEXT_FILE		assignsRecBuffer;	/* Assignments Record buffer */
	META_CONTEXT_FILE		valuesRecBuffer;	/* Values Record buffer */
	ASSIGNMENT_DESC		   *aRecAssignBuffer;	/* Record Assign Desc buffer */
	META_ASSIGNMENT			recAssignBufLen;	/* buffer length in Assigns */
	META_ASSIGNMENT			firstRecAssign;		/* first currently in buffer */
	META_ASSIGNMENT			recAssignsFlushed;	/* number last flushed to disk */
	META_BUFFER_OFF			valRecWinWid;		/* Values Record Window width */
	META_FILE_OFF			valueBlockNext;		/* -> next Value in Block */
	META_PACKET_NUM			appPacketOff;		/* packet at Record/Append start */
	META_PACKET_NUM			pktBeforePadding;	/* packet number before NULL padding */
	META_ASSIGNMENT			convertAssign;		/* Assignment being Converted */
	META_FILE_OFF			nextConvertValue;	/* -> next Convert Assign's Value */
	META_PACKET_NUM			lastRefreshPkt;		/* number of last refresh packet */
	ASSIGNMENT_DESC		   *aGcAssignBuffer;	/* Gc Assign Desc buffer */
	XBOOL					bGcBufferAllocated;	/* flag that points if the GC Assign buffer was allocated */
	XBOOL					bPacketsAlreadyAdded; /* XTRUE if null packets have been already added for this append */
} VAR_MASTER_CONTEXT;


typedef struct _VAR_PLAY_CONTEXT
{
	META_CONTEXT				playConHandle;      /* The play context handle */
	VAR_PLAY_DESC		  	   *aVarPlayDesc;		/* Variables Play Descriptors array */
	VAR_GROUP_PLAY_LOOKUP 	   *aGroupPlayLookup;	/* Groups Play lookup array */
	VAR_GROUP_PLAY_LOOKUP 	   *aVarPlayLookup;		/* Variables Play lookup array */
	META_CONTEXT_FILE			assignsPlayBuffer;	/* Assignments Play buffer */
	META_CONTEXT_FILE			valuesPlayBuffer;	/* Values Play buffer */
	META_BUFFER_OFF				valPlayWinWid;		/* width of Values Play Window */
	META_BUFFER_OFF				assignPlayWinWid;	/* width of Assigns Play Window */
	META_PACKET_NUM				currentPacket;		/* Current Packet Number */
	ASSIGNMENT_DLINK			currentPos;			/* Current Position */
	META_FILE_OFF				currentAssignStart;	/* Current Assigns' Descriptors */
	META_FILE_OFF				currentAssignEnd;	/* Current Assigns' Descriptors */
	META_FILE_OFF				currentValueStart;	/* Current Assigns' Values */
	META_FILE_OFF				currentValueEnd;	/* Current Assigns' Values */
	META_VARIABLE				firstChanged;		/* -> first in Changed Vars list */
	META_PACKET_NUM				startPkt;			/* value of startPkt as returned by MetaMfsGetPlaybackBoundaries,
												   updated every call to setCurrentPosition */
	META_PACKET_NUM				endPkt;				/* value of endPkt as returned by MetaMfsGetPlaybackBoundaries,
												   updated every call to setCurrentPosition */
	XBOOL						bSetPositionCalled;
} VAR_PLAY_CONTEXT;


/*
  Define the VAR_MASTER_CONTEXT fields that may be present in a Descriptors File
  that we read, and a type to contain its MSB header.
 */
enum
{
	FIELD_CONTEXT_VERSION = STRUCT_FIELD_INT_BASE,
	FIELD_CONTEXT_DESC_HEAD_LEN,
	FIELD_CONTEXT_DESC_LEN,
	FIELD_CONTEXT_GROUP_LEVELS,
	FIELD_CONTEXT_MAX_GROUPS,
	FIELD_CONTEXT_NUM_GROUPS,
	FIELD_CONTEXT_LOOKUP_LEN,
	FIELD_CONTEXT_MAX_VARS,
	FIELD_CONTEXT_NUM_VARS,
	FIELD_CONTEXT_NUM_ASSIGNS,
	FIELD_CONTEXT_VAR_LEN,
	FIELD_CONTEXT_NAME_LEN,
	FIELD_CONTEXT_NAME_NEXT,
	FIELD_CONTEXT_ASSIGN_NEXT,
	FIELD_CONTEXT_ASSIGN_PREV,
	FIELD_CONTEXT_ASSIGN_LEN,
	FIELD_CONTEXT_VAL_REC_WID,
	FIELD_CONTEXT_VAL_NEXT,
	FIELD_CONTEXT_CON_MSB_OFF,
	FIELD_CONTEXT_CON_FLUSH_OFF,
	FIELD_CONTEXT_TIMES_CUT,
	FIELD_CONTEXT_CUT_PACKET,
	FIELD_CONTEXT_ASSIGN_BASE_OFF,
	FIELD_CONTEXT_VAL_BASE_OFF,
	FIELD_CONTEXT_FIRST_POST,
	FIELD_CONTEXT_OLDST_POST,
	FIELD_CONTEXT_LOOKUP_HEAD = STRUCT_FIELD_VAR_BASE,
	FIELD_CONTEXT_VAR_HEAD,
	FIELD_CONTEXT_ASSIGN_HEAD,
	/*
	  firstAssign should be saved for Chop (with or without Save).  But if it
	  isn't present, because the recording was made with an older version of the
	  Metadata, that shouldn't prevent normal Playback.
	 */
	FIELD_CONTEXT_FIRST_ASSIGN = STRUCT_FIELD_OPT_BASE,
	/*
	  conversionCount should be saved if the Assignments and Values files have
	  been converted.  But a value of 0 indicates no conversion, and an older
	  version of the Metadata will have no trouble playing them.
	 */
	FIELD_CONTEXT_CONVERT_CT = 	STRUCT_FIELD_OPT0_BASE
	/*
	  Don't use STRUCT_FIELD_OPT0_PLACE_HOLDER1 and STRUCT_FIELD_OPT0_PLACE_HOLDER2!!!
	 */
};
typedef XUCHAR				CONTEXT_MSB_HEAD[100];

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

#ifdef META_AD_SMART
static void notifyChangedBuffer	(META_CONTEXT	   		playConHandle,
								 META_CONTEXT_FILE	  	contextBuffer);
#endif
#ifdef META_AD_SMART
static META_STATUS getVariableCachedAnchor(	VAR_PLAY_CONTEXT		*pPlayContext,
											VAR_MASTER_CONTEXT		*pMasterContext,
											META_VARIABLE			variableHandle,
											ASSIGNMENT_DESC 		*pAnchorAssignmentDesc);
#endif

static META_STATUS requestMemForAllMasterConnections (XULONG allocationSize);

static META_STATUS requestMemForAllPlayConnections (XULONG allocationSize);

static META_STATUS memoryRequest (META_NAME_BLOCK_OFF	nameBlockLen);

static META_STATUS writeDescriptorsFile	(VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS readContext	(META_CONTEXT			playConHandle,
								 VAR_MASTER_CONTEXT	   *pMasterContext,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_FILE_OFF		   *pDescEndOffset);

static META_STATUS initPlayContext	(META_CONTEXT			playConHandle,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_BUFFER_OFF		valPlayWinWid,
									 META_BUFFER_OFF		assignPlayWinWid,
									 VAR_PLAY_CONTEXT	   *pPlayContext);

static void truncatePlaybacks	(VAR_MASTER_CONTEXT	   *pMasterContext,
								 META_PACKET_NUM		lastPacketNum);

static META_STATUS trimAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_PACKET_NUM		initialPacketNum,
									 XBOOL				   *pbFirstRecAssignChanged);

#ifdef META_BUILD_LEGACY
static META_STATUS prepDestPreDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext);

static META_STATUS findAssignsDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext,
										 META_ASSIGNMENT		   *pPostDivAssign,
										 ASSIGNMENT_DESC		   *pPostDivAssignDesc);

static META_STATUS divideBuffers	(VAR_MASTER_CONTEXT		   *pSrcMstrContext,
									 VAR_MASTER_CONTEXT		   *pDstMstrContext);

static META_STATUS updAssignsPostDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_PLAY_CONTEXT		   *pDstPlayContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext);
#endif

static META_STATUS getContextAssignDesc	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 ASSIGNMENT_DESC	   *pAssignDesc);

static META_STATUS setCurrentPosition	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber);

static META_STATUS moveCurrentForward	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS moveCurrentBackward	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS windowCurrentRange	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS notifyChangedAssign	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle,
										 VAR_PLAY_DESC	       *pVarPlayDesc);

static META_STATUS getVariableFirstAssign	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_ASSIGNMENT	   *pAssignHandle);

static META_STATUS getVariableStartAssignNewFormat	(
									META_CONTEXT			playConHandle,
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_ASSIGNMENT			currAssignHandle,
									META_PACKET_NUM			assignPacket,
									META_ASSIGNMENT		   *pAssignHandle);

static META_STATUS getGroupOrVarHandle	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 const char			   *name,
										 META_NAME_LENGTH		nameLength,
										 META_GROUP				parentGroup,
										 VAR_GROUP_MSTR_LOOKUP *aMstrLookup,
										 VAR_GROUP_PLAY_LOOKUP *aPlayLookup,
										 META_GROUP_OR_VAR		numGroupOrVar,
										 META_GROUP_OR_VAR		maxGroupOrVar,
										 META_GROUP_OR_VAR	   *pGroupOrVarId);

static VAR_GROUP_MSTR_LOOKUP *getMstrLookupEntry	(VAR_GROUP_MSTR_LOOKUP *aMstrLookup,
										 META_GROUP_OR_VAR		groupOrVarHandle,
										 META_GROUP_OR_VAR		numGroupsOrVars);

static VAR_GROUP_PLAY_LOOKUP *getPlayLookupEntry	(VAR_GROUP_PLAY_LOOKUP *aPlayLookup,
													 META_GROUP_OR_VAR		groupOrVarHandle,
													 META_GROUP_OR_VAR		numGroupsOrVars);

#ifdef META_BUILD_LEGACY
static META_STATUS updAssignsBeforeCut	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_PACKET_NUM		newCutPacket);

#endif

static META_STATUS assignValueByPacket (
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_VALUE_LENGTH		valueLength,
									const void			   *pValue,
									META_PACKET_NUM			assignPacket,
									META_STORE_POLICY		storePolicy,
									XBOOL					bAbsolutePkt);

static META_STATUS createAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength,
							 META_STORE_POLICY		storePolicy,
							 XBOOL					bIsRefreshedAssign,
							 XBOOL					bIsFirstRefreshedAssign);

static META_STATUS replaceRefreshedAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_ASSIGNMENT		assignHandle,
							 ASSIGNMENT_DESC	   *pAssignDesc,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength);

static META_STATUS handleLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength);

static META_STATUS updatePlayDataForLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_FILE_OFF			playEndAssignOffset,
							 META_FILE_OFF			playEndValueOffset,
							 META_FILE_OFF			valueLength64,
							 META_ASSIGNMENT		lateAssign,
							 META_PACKET_NUM		assignPacket);

static META_STATUS updateMitAndBufferOff	(
							VAR_MASTER_CONTEXT		   *pMasterContext,
							META_MIT_ASSIGN_MBLOCK	   *pLastMblock,
							META_MIT_ASSIGN_MBLOCK	   *pPreLastMblock,
							META_ASSIGNMENT				lateAssign,
							META_VALUE_LENGTH			valueLength);

static META_STATUS updateMasterDataForLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_ASSIGNMENT		lateAssign,
							 META_FILE_OFF			valueLength64);

static META_STATUS storeLateAssignment	(
									VAR_MASTER_CONTEXT		   *pMasterContext,
									META_VARIABLE				variableHandle,
									META_MIT_ASSIGN_MBLOCK	   *pLastMblock,
									META_MIT_ASSIGN_MBLOCK	   *pPreLastMblock,
									META_ASSIGNMENT				lateAssign,
									META_PACKET_NUM				assignPacket,
									META_PACKET_NUM				origAssignPacket,
									const void				   *pValue,
									META_VALUE_LENGTH			valueLength,
									META_FILE_OFF				valueOffset);

static META_ASSIGNMENT getNewRecAssign	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_PACKET_NUM		assignPacket,
							 XBOOL					bIsFirstRefreshedAssign);

static META_STATUS flushRecAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS writeAssignDesc	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc);

static META_STATUS getNextContextAssign	(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									META_ASSIGNMENT			assignHandle,
									META_ASSIGNMENT		   *pNextAssignHandle);

static META_STATUS getPrevContextAssign	(
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pPrevAssignHandle);

#ifdef META_AD_SMART
static META_STATUS getNextCachedAssign(	VAR_PLAY_CONTEXT	   *pPlayContext,
										VAR_MASTER_CONTEXT	   *pMasterContext,
										META_VARIABLE			variableHandle,
										META_ASSIGNMENT			nextAssignHandle,
										META_PACKET_NUM 		currentAssignPacket,
										META_ASSIGNMENT 	   *pNextAssignHandle,
										ASSIGNMENT_DESC 	   *pNextAssignDesc);
#endif

#ifdef META_AD_SMART
static META_STATUS getPrevCachedAssign(	VAR_PLAY_CONTEXT	   *pPlayContext,
										VAR_MASTER_CONTEXT	   *pMasterContext,
										const ASSIGNMENT_DESC  *pCurrentVariableDes,
										ASSIGNMENT_DESC 	   *pPrevAssignDesc);
#endif

static META_STATUS getNextRealVarAssign(META_CONTEXT		playConHandle,
										ASSIGNMENT_DESC	   *pAssignDesc,
										XBOOL				bShouldSkipGCed,
										META_ASSIGNMENT	   *pNextAssignHandle,
										ASSIGNMENT_DESC	   *pNextAssignDesc);

static META_STATUS getAssignInEffectByVarAtBoundaryByMblock(
										VAR_PLAY_CONTEXT	*pPlayContext,
										VAR_MASTER_CONTEXT	*pMasterContext,
										META_ASSIGNMENT		mblockStartAssignHandle,
										ASSIGNMENT_DESC		*pMblockStartAssignDesc,
										META_PACKET_NUM		boundaryStartPkt,
										META_ASSIGNMENT	   *pAssignHandle);

static META_STATUS varDlinkGetNextAssign(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									META_VARIABLE			variableHandle,
									META_ASSIGNMENT 		nextAssignHandle,
									META_PACKET_NUM 		currentAssignPacket,
									XBOOL					bShouldSkipGCed,
									XBOOL					bReadingFromDiskAllowed,
									META_ASSIGNMENT	       *pNextAssignHandle,
									ASSIGNMENT_DESC	       *pNextAssignDesc);

static META_STATUS getFirstVarAssignInMblock(
								VAR_PLAY_CONTEXT	      *pPlayContext,
								VAR_MASTER_CONTEXT	      *pMasterContext,
								META_VARIABLE			   varHandle,
								META_MIT_ASSIGN_MBLOCK	  *pAssignMblock,
								XBOOL					   bReadingFromDiskAllowed,
								META_ASSIGNMENT		      *pFirstAssignHandle,
								ASSIGNMENT_DESC		      *pFirstAssignDesc);

static META_STATUS getFirstVarAssignInMblockInBoundaries(
								VAR_PLAY_CONTEXT	      *pPlayContext,
								VAR_MASTER_CONTEXT	      *pMasterContext,
								META_VARIABLE			   varHandle,
								META_MIT_ASSIGN_MBLOCK	  *pAssignMblock,
								META_ASSIGNMENT		      *pFirstAssignHandle,
								ASSIGNMENT_DESC		      *pFirstAssignDesc);

static META_STATUS contextDlinkGetNextAssign(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									ASSIGNMENT_DESC		   *pAssignDesc,
									META_ASSIGNMENT	       *pNextAssignHandle,
									ASSIGNMENT_DESC	       *pNextAssignDesc);

#ifdef META_AD_SMART
static META_STATUS calcAssignmentOffsetsInFile(	VAR_MASTER_CONTEXT	*pMasterContext,
									 		META_ASSIGNMENT		assignHandle,
											META_FILE_OFF		*assignStartOffset,
											XI64				*assignEndOffset);
#endif
#ifdef META_AD_SMART
static META_STATUS getCachedAssignDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_ASSIGNMENT		assignHandle,
										 ASSIGNMENT_DESC	   *pAssignDesc);
#endif

#ifdef META_AD_SMART
static META_STATUS getCachedAssignDescIfValueCached(VAR_PLAY_CONTEXT		*pPlayContext,
													VAR_MASTER_CONTEXT	 	*pMasterContext,
													META_ASSIGNMENT			assignHandle,
													ASSIGNMENT_DESC			*pAssignDesc);
#endif

static META_STATUS getAssignDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc);

#ifdef META_AD_SMART
static META_STATUS checkAssignValueInBuffer(VAR_PLAY_CONTEXT		*pPlayContext,
								  			META_FILE_OFF			valueOff,
								  			INT_VALUE_LENGTH		valueLength);
#endif

static META_STATUS getValueByAssignHandle	(META_CONTEXT			playConHandle,
								     PLAY_CONTEXT_INFO		*playConInfo,
								     VAR_MASTER_CONTEXT		*pMasterContext,
								     META_ASSIGNMENT		assignHandle,
								     META_VALUE_LENGTH		bufferLength,
								     XBOOL					bReadFromDiskAllowed,
								     ASSIGNMENT_DESC		*pAssignDesc,
								     void					*valueBuffer,
								     META_VALUE_LENGTH		*pValueLength);

static META_STATUS getValueByAssignDesc	(
								VAR_PLAY_CONTEXT	   *pPlayContext,
								PLAY_CONTEXT_INFO	   *pPlayConInfo,
								ASSIGNMENT_DESC 	   *pAssignDesc,
								META_VALUE_LENGTH		bufferLength,
								XBOOL					bReadFromDiskAllowed,
								void				   *pValueBuffer,
								META_VALUE_LENGTH	   *pValueLength);

#ifdef META_AD_SMART
static META_STATUS getCachedAssignValue(VAR_PLAY_CONTEXT		*pPlayContext,
										META_FILE_OFF			valueOff,
										INT_VALUE_LENGTH		valueLength,
										void					*pValue);
#endif

static META_STATUS getAssignValue(VAR_PLAY_CONTEXT	   *pPlayContext,
								  MASTER_CONTEXT_INFO  *pMasterConInfo,
								  META_FILE_OFF			valueOff,
								  INT_VALUE_LENGTH		valueLength,
								  void				   *pValue);

static ASSIGNMENT_DESC *getRecAssignPtr	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_ASSIGNMENT		assignHandle);

static VAR_MASTER_DESC *getVarMasterDesc	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle);

static VAR_PLAY_DESC *getVarPlayDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle);

static META_STATUS setWindowRange	(VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_CONTEXT_FILE		contextBuffer,
									 META_BUFFER_OFF		bufferWidth,
									 META_FILE_OFF			rangeStart,
									 META_FILE_OFF			rangeEnd,
									 META_FILE_OFF			optionalStart,
									 META_BUFFER_OFF		optionalLength);




#ifdef META_PRINT_SEMAPHORE
#define getMasterContextAndSem(x, y) getMasterContextEx(x, y, FILE_NAME, __LINE__)
#define releaseContext(x, y, z) releaseContextEx(x, y, z, FILE_NAME, __LINE__)

static META_STATUS getMasterContextEx  (META_CONTEXT			masterConHandle,
										VAR_MASTER_CONTEXT **ppMasterContext,
										char *file,
										int line);

static META_STATUS releaseContextEx	(META_CONTEXT			masterConHandle,
									 META_STATUS			statusSoFar,
									 XBOOL					bToPrint,
									 char					*file,
									 int					line);
#else
static META_STATUS getMasterContextAndSem	(META_CONTEXT		  masterConHandle,
									 VAR_MASTER_CONTEXT **ppMasterContext);

#ifdef META_PRINT_RELEASE_CONTEXT_LINE
#define releaseContext(x, y, z) releaseContextLine(x, y, z, __LINE__)

static META_STATUS releaseContextLine	(META_CONTEXT		masterConHandle,
										 META_STATUS		statusSoFar,
										 XBOOL				bToPrint,
										 int				line);
#else
static META_STATUS releaseContext	(META_CONTEXT		masterConHandle,
									 META_STATUS		statusSoFar,
									 XBOOL				bToPrint);
#endif
#endif


static META_STATUS getPlayContext	(META_CONTEXT		  playConHandle,
									 META_CONTEXT		  masterConHandle,
									 VAR_PLAY_CONTEXT   **ppPlayContext);



static META_STATUS opMasterContextArrays	(VAR_MASTER_CONTEXT	   *pMasterContext,
											 OP_CONTEXT_ARRAY		op);

static META_STATUS opPlayContextArrays	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 OP_CONTEXT_ARRAY		op);

static META_STATUS updateLinkedListAfterTrim(VAR_MASTER_CONTEXT	   *pMasterContext,
											 VAR_PLAY_CONTEXT	   *pPlayContext,
											 XBOOL					bFirstRecAssignChanged);

static META_STATUS prepareRecordNotify	(META_CONTEXT			masterConHandle,
										 META_PREPARE_ACTIVITY	prepareActivity);

static META_STATUS freeRecordNotify	(META_CONTEXT			masterConHandle);


static META_STATUS getFirstNotGcedGcMblock(META_CONTEXT				playConHandle,
										   META_PACKET_NUM			gcStartPacket,
										   META_MIT_ASSIGN_MBLOCK	*pFirstGcAssignMblock);

static META_STATUS getFirstMblockAfterGcHole(META_CONTEXT				playConHandle,
											 META_PACKET_NUM			gcEndPacket,
											 META_MIT_ASSIGN_MBLOCK	*pFirstAfterGcAssignMblock);

static META_STATUS handleGcStartFile(VAR_MASTER_CONTEXT		*pMasterContext,
									 VAR_PLAY_CONTEXT			*pPlayContext,
									 META_MIT_ASSIGN_MBLOCK		*pfirstMblockAfterGc);

static META_STATUS handleGcEndFile(VAR_MASTER_CONTEXT		*pMasterContext,
								   VAR_PLAY_CONTEXT			*pPlayContext,
								   META_MIT_ASSIGN_MBLOCK	*pfirstMblockToGc);

static META_STATUS handleGcMiddleFile(VAR_MASTER_CONTEXT		*pMasterContext,
									  VAR_PLAY_CONTEXT			*pPlayContext,
									  META_MIT_ASSIGN_MBLOCK	*pfirstMblockToGc,
									  META_MIT_ASSIGN_MBLOCK	*pfirstMblockAfterGc);

static META_STATUS updateVarContextBeforeGc(VAR_MASTER_CONTEXT   *pMasterContext,
											META_MIT_ASSIGN_MBLOCK	   *pfirstMblockToGc,
											META_MIT_ASSIGN_MBLOCK	   *pfirstMblockAfterGc,
											META_PACKET_NUM				lastRecordedPacket,
											XBOOL						bFileEndGced);


static META_STATUS updatePlayContextBeforeGc(META_CONTEXT		masterConHandle,
											 META_MBLOCK_NUM	startGcMblock,
											 META_MBLOCK_NUM	endGcMblock,
											 META_FILE_OFF		startGcAssignOffset,
											 META_FILE_OFF		endGcAssignOffset,
											 META_FILE_OFF		startGcValOffset,
											 META_FILE_OFF		endGcValOffset,
											 META_PACKET_NUM	startGcPacket,
											 META_PACKET_NUM	endGcPacket);

static META_STATUS truncateVarMitMblockByPacket(META_CONTEXT		masterConHandle,
												META_CONTEXT		playConHandle,
												META_PACKET_NUM	lastPacketNum);

static META_STATUS updateLastEntryToLastMblock(VAR_MASTER_CONTEXT		   *pMasterContext);


#ifndef META_NON_DEBUG
static void printAssign	(META_ASSIGNMENT			assignHandle,
						 ASSIGNMENT_DESC		   *pAssignDesc);
#endif

#ifndef META_NON_DEBUG
static META_STATUS playContextStatOldFiles	(META_CONTEXT		playConHandle,
											VAR_MASTER_CONTEXT	*pMasterContext,
									 	 	int					fullStat);
#endif

#ifndef META_NON_DEBUG
static META_STATUS playContextStatNewFiles	(META_CONTEXT		playConHandle,
											VAR_MASTER_CONTEXT	*pMasterContext,
									 	 	int					fullStat);
#endif

#ifndef META_NON_DEBUG
static META_STATUS printAssignsAtRefreshPacket(
								VAR_MASTER_CONTEXT		*pMasterContext,
								VAR_PLAY_CONTEXT		*pPlayContext,
								META_MIT_ASSIGN_MBLOCK	*pAssignMblock,
								META_ASSIGNMENT			*assignHandle);
#endif

#ifndef META_NON_DEBUG
static META_STATUS getRelativeAssignHandleByPacket (
							META_PACKET_NUM			xBeg,
							META_PACKET_NUM			xEnd,
							META_ASSIGNMENT			yBeg,
							META_ASSIGNMENT			yEnd,
							META_PACKET_NUM			xDes,
							META_ASSIGNMENT			*pyDes);
#endif

#ifndef META_NON_DEBUG
static void	setWindowAndPrintAssigns(
									 VAR_PLAY_CONTEXT		*pPlayContext,
									 VAR_MASTER_CONTEXT		*pMasterContext,
									 META_FILE_OFF			windowStart,
									 META_FILE_OFF			windowEnd,
									 META_ASSIGNMENT		firstAssignToPrint,
									 META_ASSIGNMENT		lastAssignToPrint);
#endif

#ifndef META_NON_DEBUG
static META_STATUS printVfileAssignments(
								VAR_MASTER_CONTEXT		*pMasterContext,
								VAR_PLAY_CONTEXT		*pPlayContext);
#endif

static void updateAssignInEffect(VAR_MASTER_CONTEXT	   *pMasterContext,
								    VAR_PLAY_CONTEXT			*pPlayContext);

static META_STATUS setMblockPropertiesForAppend	(VAR_MASTER_CONTEXT   *pMasterContext);


/******************** MODULE-LEVEL DATA ***************************************/
static VAR_MASTER_CONTEXT		*VariablesMasterContext;
static VAR_PLAY_CONTEXT			*VariablesPlayContext;
static XULONG					*PMaxContexts;

static META_REC_STATE_NOTIFY_FUNCS	recNotifyFuncs	= {
														NULL,
														prepareRecordNotify,
														NULL,
														NULL,
														freeRecordNotify,
														NULL,
														XFALSE /* do not wait for callback */
													   };

#ifdef META_MBLOCK_TEST
static META_TEST_FN_VAR_REFRESH_NOTIFY  FnRefreshNotify;
#endif
/*
  Define the VAR_MASTER_CONTEXT fields that we store in a Descriptors File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		contextFieldDescs[] =
{
	{FIELD_CONTEXT_VERSION,			sizeof(VariablesMasterContext->descVersion),			offsetof(VAR_MASTER_CONTEXT, descVersion)},
	{FIELD_CONTEXT_DESC_HEAD_LEN,	sizeof(VariablesMasterContext->contextMsbHeadLen),	offsetof(VAR_MASTER_CONTEXT, contextMsbHeadLen)},
	{FIELD_CONTEXT_DESC_LEN,		sizeof(VariablesMasterContext->contextMsbLen),		offsetof(VAR_MASTER_CONTEXT, contextMsbLen)},
	{FIELD_CONTEXT_CONVERT_CT,		sizeof(VariablesMasterContext->conversionCount),		offsetof(VAR_MASTER_CONTEXT, conversionCount)},
	{FIELD_CONTEXT_GROUP_LEVELS,	sizeof(VariablesMasterContext->groupLevels),			offsetof(VAR_MASTER_CONTEXT, groupLevels)},
	{FIELD_CONTEXT_MAX_GROUPS,		sizeof(VariablesMasterContext->maxGroups),			offsetof(VAR_MASTER_CONTEXT, maxGroups)},
	{FIELD_CONTEXT_NUM_GROUPS,		sizeof(VariablesMasterContext->numGroups),			offsetof(VAR_MASTER_CONTEXT, numGroups)},
	{FIELD_CONTEXT_LOOKUP_HEAD,		sizeof(VariablesMasterContext->lookupMsbHead),		offsetof(VAR_MASTER_CONTEXT, lookupMsbHead)},
	{FIELD_CONTEXT_LOOKUP_LEN,		sizeof(VariablesMasterContext->lookupMsbLen),			offsetof(VAR_MASTER_CONTEXT, lookupMsbLen)},
	{FIELD_CONTEXT_MAX_VARS,		sizeof(VariablesMasterContext->maxVars),				offsetof(VAR_MASTER_CONTEXT, maxVars)},
	{FIELD_CONTEXT_NUM_VARS,		sizeof(VariablesMasterContext->numVars),				offsetof(VAR_MASTER_CONTEXT, numVars)},
	{FIELD_CONTEXT_NUM_ASSIGNS,		sizeof(VariablesMasterContext->numAssigns),			offsetof(VAR_MASTER_CONTEXT, numAssigns)},
	{FIELD_CONTEXT_VAR_HEAD,		sizeof(VariablesMasterContext->variableMsbHead),		offsetof(VAR_MASTER_CONTEXT, variableMsbHead)},
	{FIELD_CONTEXT_VAR_LEN,			sizeof(VariablesMasterContext->variableMsbLen),		offsetof(VAR_MASTER_CONTEXT, variableMsbLen)},
	{FIELD_CONTEXT_NAME_LEN,		sizeof(VariablesMasterContext->nameBlockLen),			offsetof(VAR_MASTER_CONTEXT, nameBlockLen)},
	{FIELD_CONTEXT_NAME_NEXT,		sizeof(VariablesMasterContext->nameBlockNext),		offsetof(VAR_MASTER_CONTEXT, nameBlockNext)},
	{FIELD_CONTEXT_ASSIGN_NEXT,		sizeof(VariablesMasterContext->assignListHead.next),	(offsetof(VAR_MASTER_CONTEXT, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_CONTEXT_ASSIGN_PREV,		sizeof(VariablesMasterContext->assignListHead.prev),	(offsetof(VAR_MASTER_CONTEXT, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{FIELD_CONTEXT_ASSIGN_HEAD,		sizeof(VariablesMasterContext->assignMsbHead),		offsetof(VAR_MASTER_CONTEXT, assignMsbHead)},
	{FIELD_CONTEXT_ASSIGN_LEN,		sizeof(VariablesMasterContext->assignMsbLen),			offsetof(VAR_MASTER_CONTEXT, assignMsbLen)},
	{FIELD_CONTEXT_CUT_PACKET,		sizeof(VariablesMasterContext->cutPointPacketNum),	offsetof(VAR_MASTER_CONTEXT, cutPointPacketNum)},
	{FIELD_CONTEXT_FIRST_ASSIGN,	sizeof(VariablesMasterContext->firstAssign),			offsetof(VAR_MASTER_CONTEXT, firstAssign)},
	{FIELD_CONTEXT_FIRST_POST,		sizeof(VariablesMasterContext->firstPostCutAssign),	offsetof(VAR_MASTER_CONTEXT, firstPostCutAssign)},
	{FIELD_CONTEXT_OLDST_POST,		sizeof(VariablesMasterContext->oldstPostCutAssign),	offsetof(VAR_MASTER_CONTEXT, oldstPostCutAssign)},
	{FIELD_CONTEXT_VAL_REC_WID,		sizeof(VariablesMasterContext->valRecWinWid),			offsetof(VAR_MASTER_CONTEXT, valRecWinWid)},
	{FIELD_CONTEXT_VAL_NEXT,		sizeof(VariablesMasterContext->valueBlockNext),		offsetof(VAR_MASTER_CONTEXT, valueBlockNext)},
	{FIELD_CONTEXT_CON_MSB_OFF,		sizeof(VariablesMasterContext->contextMsbOff),		offsetof(VAR_MASTER_CONTEXT, contextMsbOff)},
	{FIELD_CONTEXT_CON_FLUSH_OFF,	sizeof(VariablesMasterContext->contextArraysOff),		offsetof(VAR_MASTER_CONTEXT, contextArraysOff)},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecContextMsbLen;
static CONTEXT_MSB_HEAD				RecContextMsbHead;

/*
  Define the VAR_GROUP_MSTR_LOOKUP fields that we store in a Descriptors File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		lookupFieldDescs[] =
{
	{FIELD_LOOKUP_NAME_OFF,	sizeof(VariablesMasterContext->aGroupMstrLookup->nameOff),	 offsetof(VAR_GROUP_MSTR_LOOKUP, nameOff)},
	{FIELD_LOOKUP_NAME_LEN,	sizeof(VariablesMasterContext->aGroupMstrLookup->nameLength),	 offsetof(VAR_GROUP_MSTR_LOOKUP, nameLength)},
	{FIELD_LOOKUP_PARENT,	sizeof(VariablesMasterContext->aGroupMstrLookup->parentGroup), offsetof(VAR_GROUP_MSTR_LOOKUP, parentGroup)},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecLookupMsbLen;
static LOOKUP_MSB_HEAD				RecLookupMsbHead;

/*
  Define the ASSIGNMENT_DESC fields that we store in an Assignments File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		assignFieldDescs[] =
{
	{FIELD_ASSIGN_PACKET,	sizeof(VariablesMasterContext->aRecAssignBuffer->assignPacket),		offsetof(ASSIGNMENT_DESC, assignPacket)},
	{FIELD_ASSIGN_ORIG_PACKET, sizeof(VariablesMasterContext->aRecAssignBuffer->origAssignPacket),offsetof(ASSIGNMENT_DESC, origAssignPacket)},
	{FIELD_ASSIGN_VAL_OFF,	sizeof(VariablesMasterContext->aRecAssignBuffer->valueOff),			offsetof(ASSIGNMENT_DESC, valueOff)},
	{FIELD_ASSIGN_VAL_LEN,	sizeof(VariablesMasterContext->aRecAssignBuffer->valueLength),		offsetof(ASSIGNMENT_DESC, valueLength)},
	{FIELD_ASSIGN_VARIABLE,	sizeof(VariablesMasterContext->aRecAssignBuffer->variableHandle),		offsetof(ASSIGNMENT_DESC, variableHandle)},
	{FIELD_ASSIGN_CON_NEXT,	sizeof(VariablesMasterContext->aRecAssignBuffer->contextDLink.next),	(offsetof(ASSIGNMENT_DESC, contextDLink)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_ASSIGN_CON_PREV,	sizeof(VariablesMasterContext->aRecAssignBuffer->contextDLink.prev),	(offsetof(ASSIGNMENT_DESC, contextDLink)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{FIELD_ASSIGN_VAR_NEXT,	sizeof(VariablesMasterContext->aRecAssignBuffer->varDLink.next),		(offsetof(ASSIGNMENT_DESC, varDLink)		+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_ASSIGN_VAR_PREV,	sizeof(VariablesMasterContext->aRecAssignBuffer->varDLink.prev),		(offsetof(ASSIGNMENT_DESC, varDLink)		+ offsetof(ASSIGNMENT_DLINK, prev))},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					AssignMsbLen;
static ASSIGN_MSB_HEAD				AssignMsbHead;

/*
  Define the VAR_MASTER_DESC fields that we store in a Descriptors File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		variableFieldDescs[] =
{
	{FIELD_VAR_FIRST_POST,	sizeof(VariablesMasterContext->aVarMstrDesc->firstPostCutAssign),	 offsetof(VAR_MASTER_DESC, firstPostCutAssign)},
	{FIELD_VAR_NEXT,		sizeof(VariablesMasterContext->aVarMstrDesc->assignListHead.next), (offsetof(VAR_MASTER_DESC, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_VAR_PREV,		sizeof(VariablesMasterContext->aVarMstrDesc->assignListHead.prev), (offsetof(VAR_MASTER_DESC, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					VariableMsbLen;
static VAR_MSB_HEAD					VariableMsbHead;
static META_GROUP					MaxGroups;
static META_VARIABLE				MaxVars;
static unsigned int					*PMaxVarNameLen;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaVarInit	(META_GROUP				maxGroups,
						 META_VARIABLE			maxVars,
						 META_NAME_BLOCK_OFF	nameBlockLen,
						 unsigned int		   *pDescLength,
						 unsigned int		   *pFlushMaxLength)
{
	META_DEBUG_DEFINE_FUNC("MetaVarInit");

	META_STATUS				status;
	unsigned int			headLen;

	META_PRINT_DEBUG_1( "%s", helloString);
#ifndef META_NON_DEBUG
	UNUSED_ARGUMENT(helloString);
#endif

#ifdef META_MBLOCK_TEST
	MetaTestRegVarRefreshNotify(NULL);
#endif

	status = MetaParGetParameter(META_PARAMS_TYPE_CONTEXTS_AMOUNT, (void **)&PMaxContexts);
	META_GO_ERROR_1(status == META_SUCCESS, "MetaParGetParameter returned status %d", status);

	/*	  Request memory block for ContextRecordDesc, ContextPlayDesc and SessionDesc.	 */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(VAR_MASTER_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(VAR_MASTER_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(VAR_MASTER_CONTEXT), (*PMaxContexts * sizeof(VAR_MASTER_CONTEXT)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, (*PMaxContexts * sizeof(VAR_PLAY_CONTEXT)));
	META_PRINT_DEBUG_2(	"sizeof(VAR_PLAY_CONTEXT) = %lu, total requested: %lu", (unsigned long)sizeof(VAR_PLAY_CONTEXT), (*PMaxContexts * sizeof(VAR_PLAY_CONTEXT)));
	META_GO_ERROR_1(status == META_SUCCESS, "MetaMemRequest returned status %d", status);

	MaxGroups	= maxGroups;
	MaxVars		= maxVars;
	status = MetaParGetParameter (META_PARAMS_TYPE_MAX_VAR_NAME_LEN, (void**)&PMaxVarNameLen);
	if (status != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaRegAppRecordNotify(&recNotifyFuncs)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Save the various MSB lengths and headers, for use in recording.
	 */
	if ((status = MetaUtlStructToMsbHead(contextFieldDescs,
										 &RecContextMsbHead[1],
										 (sizeof(RecContextMsbHead) - 1),
										 &headLen,
										 &RecContextMsbLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarInit: Context Head MSB error!");
		return(status);
	}
	RecContextMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(lookupFieldDescs,
										 &RecLookupMsbHead[1],
										 (sizeof(RecLookupMsbHead) - 1),
										 &headLen,
										 &RecLookupMsbLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarInit: Lookup Head MSB error!");
		return(status);
	}
	RecLookupMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(assignFieldDescs,
										 &AssignMsbHead[1],
										 (sizeof(AssignMsbHead) - 1),
										 &headLen,
										 &AssignMsbLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarInit: Assignments Head MSB error!");
		return(status);
	}
	AssignMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(variableFieldDescs,
										 &VariableMsbHead[1],
										 (sizeof(VariableMsbHead) - 1),
										 &headLen,
										 &VariableMsbLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarInit: Variables Head MSB error!");
		return(status);
	}
	VariableMsbHead[0] = (XUCHAR) headLen;

	/*
	  Return the lengths of the data that we'll write to the Descriptors File.
	  writeDescriptorsFile flushes
		- each Group's Lookup Descriptor;
		- each Variable's Lookup and Variable Descriptors; and
		- the Name Block.
	 */

	*pDescLength		= (unsigned int) RecContextMsbHead[0] + RecContextMsbLen + 1;
	*pFlushMaxLength	= ((unsigned int) MaxGroups * RecLookupMsbLen) +
						  ((unsigned int) MaxVars * (RecLookupMsbLen + VariableMsbLen) +
						  (unsigned int) nameBlockLen);

	status = memoryRequest (nameBlockLen);
	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("memoryRequest failed");
	}

META_EXIT_POINT:
	return(status);
}

/*===========================================================================*/
META_STATUS MetaVarSecondInit(void)
{
	META_DEBUG_DEFINE_FUNC("MetaVarSecondInit");

	META_STATUS 		metaStatus;
	META_CONTEXT_OFF	contextOff;

	/*	  Allocate and initialize the VariablesMasterContext and VariablesPlayContext.	 */
	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(VAR_MASTER_CONTEXT)), META_NULL_HANDLE, (void **) &VariablesMasterContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	metaStatus = META_MEM_ALLOC((*PMaxContexts * sizeof(VAR_PLAY_CONTEXT)), META_NULL_HANDLE, (void **) &VariablesPlayContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS, "META_MEM_ALLOC returned status %d", metaStatus);

	for (contextOff = 0U; contextOff < *PMaxContexts; contextOff++)
	{
		VariablesMasterContext[contextOff].masterConHandle	= META_NULL_HANDLE;
		VariablesPlayContext[contextOff].playConHandle	= META_NULL_MODE;
	}

META_EXIT_POINT:
	return (metaStatus);
}

/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarCheckBufferListener(	META_CONTEXT			playConHandle,
										META_VARIABLE				variableHandle,
										XBOOL 				*pBHasListener)
{
	META_DEBUG_DEFINE_FUNC("MetaVarCheckBufferListener");

	META_STATUS 			status;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_DESC			*pVarPlayDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	META_STATUS 			tmpStatus;
	XBOOL					bSemAcquired;

	bSemAcquired = XFALSE;
	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaUtlGetPlayContextInfo failed for playConHandle = 0x%lx", playConHandle);

	/* Get the Master Context and acquiring the semaphore */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getMasterContextAndSem failed master con= 0x%lx", playConInfo.masterConHandle);
	bSemAcquired = XTRUE;

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_1(pVarPlayDesc != NULL, status, META_FAIL_INTERNAL,
						"getVarPlayDesc failed for variableHandle = %u", variableHandle);

	if (pVarPlayDesc->fnBufChangedNotify == NULL)
	{
		*pBHasListener = XFALSE;
	}
	else
	{
		*pBHasListener = XTRUE;
	}
META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((status == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			status = tmpStatus;
		}
	}
	return (status);
}
#endif
/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarRegisterBufferListener(	META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle,
											META_FN_BUF_CHANGED_NOTIFY	bufChangeListener)
{
	META_DEBUG_DEFINE_FUNC("MetaVarRegisterBufferListener");

	META_STATUS 			status;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_DESC			*pVarPlayDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	META_STATUS 			tmpStatus;
	XBOOL					bSemAcquired;

	status = META_SUCCESS;
	bSemAcquired = XFALSE;

	META_PRINT_DEBUG_1("Starting for playConHandle = 0x%lx", playConHandle);

	META_GO_SET_ERROR_1(bufChangeListener != NULL, status, META_FAILURE, "Null listener, playConHandle = 0x%lx", playConHandle);

	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaUtlGetPlayContextInfo failed for playConHandle = 0x%lx", playConHandle);

	/* Get the Master Context and acquiring the semaphore */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getMasterContextAndSem failed for playConHandle = 0x%lx", playConHandle);
	bSemAcquired = XTRUE;

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_1(pVarPlayDesc != NULL, status, META_FAIL_INTERNAL,
						"getVarPlayDesc failed for variableHandle = %u", variableHandle);

	META_GO_SET_ERROR_1(pVarPlayDesc->fnBufChangedNotify == NULL,
						status,	META_FAILURE,
						"Listener already registerd for masterConHandle = 0x%lx", playConInfo.masterConHandle);

	pVarPlayDesc->fnBufChangedNotify = bufChangeListener;
	pVarPlayDesc->firstNotifiedPkt	= Invalid64;
	pVarPlayDesc->lastNotifiedPkt	= Zero64;

	status = MetaBufRegisterWindowListener(playConHandle, pPlayContext->assignsPlayBuffer, notifyChangedBuffer);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaBufRegisterWindowListener (assign) failed for playConHandle = 0x%lx", playConHandle);

	status = MetaBufRegisterWindowListener(playConHandle, pPlayContext->valuesPlayBuffer, notifyChangedBuffer);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaBufRegisterWindowListener (value) failed for playConHandle = 0x%lx", playConHandle);

	META_PRINT_DEBUG_0("registration complete");

META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((status == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			status = tmpStatus;
		}
	}
	return (status);
}
#endif
/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarUnRegisterBufferListener(META_CONTEXT				playConHandle,
											META_VARIABLE				variableHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarUnRegisterBufferListener");

	META_STATUS 			status;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_DESC			*pVarPlayDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	META_STATUS 			tmpStatus;
	XBOOL					bSemAcquired;

	status = META_SUCCESS;
	bSemAcquired = XFALSE;

	META_PRINT_DEBUG_1("Starting for playConHandle = 0x%lx", playConHandle);

	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaUtlGetPlayContextInfo failed for playConHandle = 0x%lx", playConHandle);

	/* Get the Master Context and acquiring the semaphore */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getMasterContextAndSem failed for playConHandle = 0x%lx", playConHandle);
	bSemAcquired = XTRUE;

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_1(pVarPlayDesc != NULL, status, META_FAIL_INTERNAL,
						"getVarPlayDesc failed for variableHandle = %u", variableHandle);

	pVarPlayDesc->fnBufChangedNotify = NULL;
	pVarPlayDesc->firstNotifiedPkt	= Invalid64;
	pVarPlayDesc->lastNotifiedPkt	= Zero64;

	status = MetaBufUnRegisterWindowListener(playConHandle, pPlayContext->assignsPlayBuffer);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaBufUnRegisterWindowListener (assign) failed for playConHandle = 0x%lx", playConHandle);

	status = MetaBufUnRegisterWindowListener(playConHandle, pPlayContext->valuesPlayBuffer);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaBufUnRegisterWindowListener (value) failed for playConHandle = 0x%lx", playConHandle);

	META_PRINT_DEBUG_0("unregistration complete");

META_EXIT_POINT:
	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((status == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			status = tmpStatus;
		}
	}
	return (status);
}
#endif
/*===========================================================================*/
META_STATUS MetaVarOpenRecord	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			flushFileOffset,
								 META_GROUP_LEVEL		groupLevels,
								 META_GROUP				maxGroups,
								 META_VARIABLE			maxVars,
								 META_NAME_BLOCK_OFF	nameBlockLen,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 const char			   *versionId)
{
	META_DEBUG_DEFINE_FUNC("MetaVarOpenRecord");

	META_STATUS				status;
	VAR_MASTER_CONTEXT   *pMasterContext;
	VAR_PLAY_CONTEXT	 *pPlayContext;
	XUCHAR				  msbBuffer[500];
	META_FILE_OFF		  baseOffset;
	MASTER_CONTEXT_INFO	  masterConInfo;
	META_MBLOCK_NUM		  newMblockNum;

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Initialize the Master Context Descriptor.
	 */
	memset(pMasterContext, 0, sizeof(*pMasterContext));
	pMasterContext->masterConHandle		= masterConHandle;
	pMasterContext->descVersion			= DESCRIPTORS_VER;
	pMasterContext->groupLevels			= groupLevels;
	pMasterContext->maxGroups			= maxGroups;
	pMasterContext->maxVars				= maxVars;
	pMasterContext->nameBlockLen		= nameBlockLen;
	pMasterContext->assignListHead.next	= META_NULL_HANDLE;
	pMasterContext->assignListHead.prev	= META_NULL_HANDLE;
	pMasterContext->firstAssign			= META_BASE_HANDLE;
	pMasterContext->firstPostCutAssign	= META_BASE_HANDLE;
	pMasterContext->valRecWinWid		= valueWinWid;
	MetaUtlSetInvalidUI64(&(pMasterContext->lastRefreshPkt));
	pMasterContext->bPacketsAlreadyAdded = XFALSE;

	if ((status = opMasterContextArrays(pMasterContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Initializing the play context of the master context
	 */
	if ((status = initPlayContext(masterConInfo.playConHandle,
							      pMasterContext,
								  0, /* val width */
								  0, /* assign width */
								  pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Allocate the Record Assignments Buffer and initialize related fields.
	 */
	if ((status = META_MEM_ALLOC(	(assignBufWid * sizeof(*pMasterContext->aRecAssignBuffer)),
									masterConHandle,
							   		(void **)(&pMasterContext->aRecAssignBuffer))) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	pMasterContext->recAssignBufLen		= assignBufWid;
	pMasterContext->firstRecAssign		= META_BASE_HANDLE;

	/*
	  Put the various MSB lengths and headers in the Context Descriptor.
	 */
	pMasterContext->contextMsbLen	= RecContextMsbLen;
	pMasterContext->lookupMsbLen	= RecLookupMsbLen;
	pMasterContext->variableMsbLen	= VariableMsbLen;
	pMasterContext->assignMsbLen	= AssignMsbLen;
	memcpy(&pMasterContext->lookupMsbHead,	 &RecLookupMsbHead,		sizeof(pMasterContext->lookupMsbHead));
	memcpy(&pMasterContext->variableMsbHead, &VariableMsbHead,	sizeof(pMasterContext->variableMsbHead));
	memcpy(&pMasterContext->assignMsbHead,	 &AssignMsbHead,		sizeof(pMasterContext->assignMsbHead));

	/*
	  Write the Context Descriptor MSB Header to the Descriptors File Buffer.
	 */
	pMasterContext->contextMsbHeadLen	= (unsigned int) RecContextMsbHead[0] + 1;
	if ((status = MetaWriteRecordBuffer(masterConHandle,
										META_DESC_FILE,
										&RecContextMsbHead,
										pMasterContext->contextMsbHeadLen,
										descFileOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Convert the Context Descriptor to MSB format, and write it to the Buffer.
	 */
    XI64SetLong(&pMasterContext->contextMsbOff, 0, pMasterContext->contextMsbHeadLen);
	XI64Add(&pMasterContext->contextMsbOff, &pMasterContext->contextMsbOff, &descFileOffset);
	pMasterContext->contextArraysOff = flushFileOffset;
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarOpenRecord: Descriptor MSB error!");
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	if ((status = MetaWriteRecordBuffer(masterConHandle,
										META_DESC_FILE,
										msbBuffer,
										pMasterContext->contextMsbLen,
										pMasterContext->contextMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Copy the Version string (up to a reasonable length) to the Name Block,
	  making sure that it's properly terminated.  The Group and Variable names
	  will start after that.
	 */
	strncpy(pMasterContext->pNameBlock, versionId, 80);
	*(pMasterContext->pNameBlock+80)	= '\0';
	pMasterContext->nameBlockNext		= (META_NAME_BLOCK_OFF)(strlen(pMasterContext->pNameBlock)) + 1;

	XI64SetLong(&baseOffset, 0, 0);


	if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	{
		/* create new assignment MBLOCK */
		if ((status = MetaMitCreateAssignMblock(masterConHandle,
											baseOffset,
											META_BASE_HANDLE,
											baseOffset,
											baseOffset,
											&newMblockNum)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	/*
	  Set the Assignments and Values Record Buffer numbers, and open the buffers
	  with 0 bases.
	 */
	pMasterContext->assignsRecBuffer	= META_ASSIGNMENTS_FILE;
	if ((status = MetaCreateRecordBuffer(masterConHandle,
										 pMasterContext->assignsRecBuffer,
										 (pMasterContext->assignMsbLen * assignWinWid),
										 baseOffset,
										 XFALSE)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	pMasterContext->valuesRecBuffer		= META_VALUES_FILE;
	if ((status = MetaCreateRecordBuffer(masterConHandle,
										 pMasterContext->valuesRecBuffer,
										 valueWinWid,
										 baseOffset,
										 XFALSE)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Open a Play Buffer, of minimal size, to allow Assignments to be read.
	  On error, stay in this function until we close the Play Buffer below.
	 */
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
								     pPlayContext->assignsPlayBuffer,
									 pPlayContext->assignPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	 Open a Play Buffer, of minimal size, to allow Values to be read.
	 On error, stay in this function until we close the Play Buffer below.
	*/
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
									 pPlayContext->valuesPlayBuffer,
									 pPlayContext->valPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}


/*===========================================================================*/
META_STATUS MetaVarOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 META_PACKET_NUM		initialPacketNum,
								 META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaVarOpenAppend");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	META_FILE_OFF			assignsBaseOffset;
	XI64					assignFileAppend;
	XI64					numAssigns64;
	MASTER_CONTEXT_INFO	    masterConInfo;
	XBOOL					bFirstRecAssignChanged;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	/*
	  Get the Master Context, returning failure on error.
	 */
	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  If the Context isn't already Playing, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContext(masterConInfo.playConHandle,
								  pMasterContext,
								  descFileOffset,
								  descFileEnd,
								  pDescEndOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}
	else
	{
		XI64SetLong(pDescEndOffset, 0, pMasterContext->contextMsbLen);
		XI64Add(pDescEndOffset, pDescEndOffset, &pMasterContext->contextMsbOff);
	}


	/*
	  Initializing the minimal play context
	 */
	if ((status = initPlayContext(masterConInfo.playConHandle,
							      pMasterContext,
								  0, /* val width */
								  0, /* assign width */
								  pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Open the Assignments and Values Record Buffers for appending, and set
	  their buffer numbers for the Context.
	 */
	pMasterContext->assignsRecBuffer	= pPlayContext->assignsPlayBuffer;
	if ((status = MetaOpenRecordBuffer(masterConHandle,
									   pMasterContext->assignsRecBuffer,
									   (pMasterContext->assignMsbLen * assignWinWid),
									   XFALSE,
									   &assignsBaseOffset,
									   NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	pMasterContext->valuesRecBuffer	= pPlayContext->valuesPlayBuffer;
	if ((status = MetaOpenRecordBuffer(masterConHandle,
									   pMasterContext->valuesRecBuffer,
									   valueWinWid,
									   XFALSE,
									   NULL,
									   NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Open a Play Buffer, of minimal size, to allow Assignments to be read.
	  On error, stay in this function until we close the Play Buffer below.
	 */
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
								     pPlayContext->assignsPlayBuffer,
									 pPlayContext->assignPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	 Open a Play Buffer, of minimal size, to allow Values to be read.
	 On error, stay in this function until we close the Play Buffer below.
	*/
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
									 pPlayContext->valuesPlayBuffer,
									 pPlayContext->valPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}


	/*
	  The First Assignment must be specified, unless the Assignments File
	  base is 0; in that case, we assume that no Assignments have been Cut.
	 */
	if (pMasterContext->firstAssign == 0)
	{
		if (XI64Equal0(&assignsBaseOffset))
		{
			pMasterContext->firstAssign = META_BASE_HANDLE;
		}
		else
		{
			META_PRINT_FATAL_2( "MetaVarOpenAppend: firstAssign %lu, Assignments base %s!",
					  pMasterContext->firstAssign,
						  MetaUtlXi64ToHex(assignsBaseOffset, hex64Buffer));
			status = META_FAIL_INVALID_ASSIGNMENT;
		}
	}

	/*
	  We shouldn't try to append to a recording with a different Decriptors
	  Version.
	 */
	if ((status == META_SUCCESS) &&
		(pMasterContext->descVersion != DESCRIPTORS_VER))
	{
		META_PRINT_FATAL_2( "MetaVarOpenAppend: Context 0x%lx has Descriptors Version %lu!",
					  masterConHandle,
					  pMasterContext->descVersion);
		status = META_FAIL_INVALID_DESCRIPTOR;
	}

	/*
	  Allocate the Record Assignments Buffer and initialize related fields.
	  Initially, we will hold in it the latest (so far) Assignment and any that
	  follow it.
	 */
	if (status == META_SUCCESS)
	{
		status = META_MEM_ALLOC((assignBufWid * sizeof(*pMasterContext->aRecAssignBuffer)), masterConHandle, (void **)(&pMasterContext->aRecAssignBuffer));
	}
	pMasterContext->recAssignBufLen = assignBufWid;

	/*
	  Remove any Assignments after the append point.
	 */
	if (status == META_SUCCESS)
	{
		status = trimAssignments(pMasterContext, pPlayContext, initialPacketNum, &bFirstRecAssignChanged);
	}

	/*
		CQ83552 - this code was moved from trimAssignments since in case of late
		assignment it fail to store the assignment since we update the 120 buffer
		in fusion platforms the 120 buffer is set at prepare stage instead as part
		of the append at free stage or truncate at open Append in legacy
	*/
	if (META_SUCCESS == status)
	{
		if (pMasterContext->assignListHead.prev == META_NULL_HANDLE)
		{
			pMasterContext->firstRecAssign = META_BASE_HANDLE;
		}
		else
		{
			/*
				TBD:
				When needing to support late pecm of  quick append, the following
				line will cause problems as it will leave only one assignment in the 120
				buffer and thus the late assignment will not be able to be assigned since
				its prev will probably not be in buffer
			*/
			pMasterContext->firstRecAssign = pMasterContext->assignListHead.prev;
		}

	META_PRINT_DEBUG_2(
				   "MetaVarOpenAppend mCon[0x%lx]: pMasterContext->firstRecAssign=%lu!",
			  	   masterConHandle,
			  	   pMasterContext->firstRecAssign);

	pMasterContext->recAssignsFlushed		= pMasterContext->numAssigns;
	pMasterContext->valRecWinWid			= valueWinWid;
	XI64Set(&(pMasterContext->appPacketOff),&initialPacketNum);
	XI64Set(&(pMasterContext->pktBeforePadding),&initialPacketNum);

	MetaUtlSetInvalidUI64(&(pMasterContext->lastRefreshPkt));
	pMasterContext->bPacketsAlreadyAdded 	= XFALSE;

	/*
	  Truncate the Assignments and Values Record Buffers at the correct point.
	 */
	XI64SetLong(&assignFileAppend, 0, pMasterContext->assignMsbLen);
	XI64SetLong(&numAssigns64, 0, pMasterContext->numAssigns);
	XI64Mul(&assignFileAppend, &assignFileAppend, &numAssigns64);
	status = MetaTruncateRecordBuffer(
									masterConHandle,
									pMasterContext->assignsRecBuffer,
									assignFileAppend);
	}
	if (META_SUCCESS == status)
	{

		status = MetaTruncateRecordBuffer(masterConHandle,
										   pMasterContext->valuesRecBuffer,
										   pMasterContext->valueBlockNext);

	}
	if (META_SUCCESS == status)
	{
		if (   (XFALSE == MetaUtlTestInvalidUI64(&initialPacketNum))
			&& (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		   )
		{
			status = truncateVarMitMblockByPacket(pMasterContext->masterConHandle,
												pPlayContext->playConHandle,
												initialPacketNum);
		}

		if (META_SUCCESS != status)
		{
			META_PRINT_FATAL_2(
						"MetaVarOpenAppend: Context 0x%lx truncateVarMitMblockByPacket return status=%u!",
						masterConHandle,
						status);
		}
	}

	if (META_SUCCESS == status)
	{

		/*
		force updateLinkedListAfterTrim to read the first assignment from the disk
		*/
		bFirstRecAssignChanged = XTRUE;

		/*
		Now that the Assignments file is open, rewrite any Variables' last
		Assignments that have changed.
		*/
		status = updateLinkedListAfterTrim(pMasterContext, pPlayContext, bFirstRecAssignChanged);
	}
	return(releaseContext(masterConHandle, status, XTRUE));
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
static META_STATUS setMblockPropertiesForAppend	(VAR_MASTER_CONTEXT   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("setMblockPropertiesForAppend");


    META_STATUS 					status;
	MASTER_CONTEXT_INFO				masterConInfo;
	META_MIT_ASSIGN_MBLOCK			lastMblockProperties;


	status = META_SUCCESS;

	/* If the file format is multiple, need to update the current
	   Mblock's attribute for append  */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	{
	    /* Get the last Mblock number, in order to update its entry */
	    if ((status = MetaMitGetLastAssignMblockByMaster(
								pMasterContext->masterConHandle,
							    META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
							    META_MIT_ATTRIBUTE_WAS_GCED, /* negative */
							    &lastMblockProperties)) != META_SUCCESS)
	    {
			META_PRINT_FATAL_0(
				"setMblockPropertiesForAppend: Failed to get last mblock by master.");
			return(status);
	    }

	    /* Assume that it is illegal to append a GCED mblock, since truncate
	       should have happened before the append.
	       If the last mblock in the record was GCED, this record cannot be appended
               truncate should have happened before
			TBD Netanel: since we open append in order to do truncate we need to get the last not GCEd and update it
		*/
	    if ((lastMblockProperties.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0)
	    {
			META_PRINT_WARN_1(
				"setMblockPropertiesForAppend: Given mblock %u was GCED! Cannot update!",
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
		lastMblockProperties.numAssigns 			= META_INVALID_NUM_ENTRIES;
		lastMblockProperties.lastValFileOffsetDelta	= META_INVALID_DELTA_VAL;
		MetaUtlSetInvalidUI64(&(lastMblockProperties.lastAssignFileOff));
		MetaUtlSetInvalidUI64(&(lastMblockProperties.lastValFileOff));


	    /* Set the last Mblock properties - entry details */
	    if ((status = MetaMitSetAssignMblockProperties(
							pMasterContext->masterConHandle,
							&lastMblockProperties)) != META_SUCCESS)
	    {
			META_PRINT_FATAL_0(
				"setMblockPropertiesForAppend: Failed to set last mblock properties.");
			return(status);
	    }

	} /* fileFormat == META_FILE_FORMAT_MULTIPLE */

	return(status);
}


/*===========================================================================*/
META_STATUS MetaVarTruncateByPacket	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		lastPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaVarTruncateByPacket");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	MASTER_CONTEXT_INFO	    masterConInfo;
	XBOOL					bSemaphoreAcquired;
	int						i;
	META_ASSIGNMENT			lastAssign;
	ASSIGNMENT_DLINK	   *pAssignListHead;
	META_FILE_OFF			assignTruncateOffset;
	XI64					lastAssign64;
	XI64					assignMsbLength64;
	XBOOL					bFirstRecAssignChanged;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer);
#endif

    META_PRINT_DEBUG_2( "MetaVarTruncateByPacket (con=0x%lx) : lastPacket %s",
							masterConHandle,
							MetaUtlXi64ToHex(lastPacket, hex64Buffer));


	/*
	  Get the Master Context
	 */
	status = getMasterContextAndSem(masterConHandle, &pMasterContext);

	if (status != META_SUCCESS)
	{
		bSemaphoreAcquired = XFALSE;
	}
	else
	{
		bSemaphoreAcquired = XTRUE;

		if (!XI64Equal0(&lastPacket))
		{
		status = MetaVarFlushRecord(masterConHandle);
		}
		if (META_SUCCESS != status)
		{
			META_PRINT_ERROR_2(
				"MetaVarTruncateByPacket (con=0x%lx) : MetaVarFlushRecord failed!, StatusCode=0x%x",
				masterConHandle,
				status);
		}
		else
		{
			/*
			  Get the Master Context Info
			*/
			status = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
		}

		/* the playback should be truncated, before the real content (recording) is truncated */
		truncatePlaybacks (pMasterContext, lastPacket);
	}

	/*
	  Get the Play Context
	 */
	if (status == META_SUCCESS)
	{
		status = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext);
	}

	/*
	  Remove any Assignments after the append point.
	 */
	if (status == META_SUCCESS)
	{
		status = trimAssignments(pMasterContext, pPlayContext, lastPacket, &bFirstRecAssignChanged);
	}

	if (META_SUCCESS == status)
	{
		/*
		  pMasterContext->numAssigns must be correct before calling
		  updateLinkedListAfterTrim which loads the last assignments into the
		  120 buffer
		*/
		if (XI64Equal0(&lastPacket))
		{
			assignTruncateOffset = Zero64;
			pMasterContext->firstAssign = META_BASE_HANDLE;
			pMasterContext->numAssigns 	= 0;
			XI64SetLong(&(pMasterContext->valueBlockNext), 0, 0U);
		}
		/*
		we need to truncate the assignments file to support long truncate
		so we need to find the last assignment handle in file it is OK on FUSION only
		since we don't do any cut/divide so we don't have "SPAGHETTI" in the link list.
		we truncate the values file only if the truncate is at packet 0 since there
		is no guarantee that the last assign value is the last value in file
		(e.g. after replace assignment the values might not be in the same
		order as the assignments)
		*/
		else
		{

			lastAssign = META_NULL_HANDLE;
			for (i=0 ; i < pMasterContext->numVars; ++i)
			{
				pAssignListHead = &(pMasterContext->aVarMstrDesc[i].assignListHead);
				if(pAssignListHead->prev > lastAssign)
				{
					lastAssign = pAssignListHead->prev;
				}
			}
			XI64SetLong(&assignMsbLength64, 0, (XULONG)pMasterContext->assignMsbLen);
			XI64SetLong(&lastAssign64, 0, lastAssign);
			XI64Mul(&assignTruncateOffset, &lastAssign64, &assignMsbLength64);
			pMasterContext->numAssigns = lastAssign;
		}
	}
	/*
	  Only if lastPacket > 0, the link list is not empty and thus it should
	  be updated and loaded to the 120 buffer
	*/
	if (	(status == META_SUCCESS)
		&&	(!XI64Equal0(&lastPacket))
	   )
	{
		status = updateLinkedListAfterTrim(pMasterContext, pPlayContext, bFirstRecAssignChanged);
	}


	if (META_SUCCESS != status)
	{
		META_PRINT_WARN_2(
			"MetaVarTruncateByPacket (con=0x%lx) : updateLinkedListAfterTrim failed!,"
			" StatusCode=0x%x",
			masterConHandle,
			status);

	}
	else
	{
		status = MetaManFlushRecordSemAleradyAcquired(masterConHandle, META_ASSIGNMENTS_FILE);
		if (META_SUCCESS != status)
		{
			META_PRINT_ERROR_2(
				"MetaVarTruncateByPacket (con=0x%lx) :"
				" MetaManFlushRecordSemAleradyAcquired failed!, StatusCode=0x%x",
				masterConHandle,
				status);
		}
	}

	if (META_SUCCESS == status)
	{
		status = truncateVarMitMblockByPacket(pMasterContext->masterConHandle,
			pPlayContext->playConHandle,
			lastPacket);
	}


	if (META_SUCCESS == status)
	{
		META_PRINT_DEBUG_2(
			"MetaVarTruncateByPacket masterConHandle=0x%lx, about to truncate "
			"assignBuffer at offset=%s",
			masterConHandle,
			MetaUtlXi64ToHex(assignTruncateOffset, hex64Buffer));

		if ((status = MetaTruncateRecordBuffer(masterConHandle,
											   pMasterContext->assignsRecBuffer,
											   assignTruncateOffset)) != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
				"MetaVarTruncateByPacket MetaTruncateRecordBuffer for "
				"pMasterContext->assignsRecBuffer failed masterConHandle=0x%lx offset=%s.",
				masterConHandle,
				MetaUtlXi64ToHex(assignTruncateOffset, hex64Buffer));
		}
	}

	/*
	  Do not truncate if lastPacket > 0 because of the replace scenario.
	  In the replace scenario where the late assignment has value which is
	  bigger than the refreshed assignment the new value is written to the end
	  of the values file.
	  As a result we cannot truncate the values file.
	*/
	if(		(META_SUCCESS == status)
	  &&	(XI64Equal0(&lastPacket))
	  )
	{
		if ((status = MetaTruncateRecordBuffer(masterConHandle,
			pMasterContext->valuesRecBuffer,
			Zero64)) != META_SUCCESS)
		{
			META_PRINT_ERROR_1(
				"MetaVarTruncateByPacket MetaTruncateRecordBuffer for "
				"pMasterContext->valuesRecBuffer failed masterConHandle=0x%lx.",
				masterConHandle);
		}
	}

	if	(	(status == META_SUCCESS)
		&&	(XI64GR(&(pMasterContext->appPacketOff),&lastPacket)))
	{
		META_PRINT_DEBUG_3 (
			"updating appPacketOff [%s] and pktBeforePadding [%s] to be %s",
			MetaUtlXi64ToHex(pMasterContext->appPacketOff, hex64Buffer),
			MetaUtlXi64ToHex(pMasterContext->pktBeforePadding, hex64Buffer1),
			MetaUtlXi64ToHex(lastPacket, hex64Buffer2));
		XI64Set(&(pMasterContext->appPacketOff),&lastPacket);
		XI64Set(&(pMasterContext->pktBeforePadding),&lastPacket);
#ifdef META_BUILD_MHA
		/*	The append should start from one packet after the end of what was ALREADY
			recorded on disk - thus need to add one to appPacketOff */
		XI64Add(&(pMasterContext->appPacketOff),&(pMasterContext->appPacketOff), &One64);
		XI64Add(&(pMasterContext->pktBeforePadding),&(pMasterContext->pktBeforePadding), &One64);

		META_PRINT_DEBUG_1(
			"Adding one to appPacketOff, so start of append will be after what "
			"was already recorded on disk: appPacketOff and pktBeforePadding are = %s",
			MetaUtlXi64ToHex(pMasterContext->appPacketOff, hex64Buffer));
#endif
	}

	if (bSemaphoreAcquired == XTRUE)
	{
		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return(status);
}


/*===========================================================================*/
META_STATUS MetaVarRefreshMblock	(META_CONTEXT		masterConHandle,
									 META_ASSIGNMENT	assignWinWid,
									 XULONG				valueWinWid)
{
	META_DEBUG_DEFINE_FUNC("MetaVarRefreshMblock");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	META_PACKET_NUM				refreshPkt;
	META_MIT_ASSIGN_MBLOCK		lastMblock;
	META_MIT_ASSIGN_MBLOCK		newLastMblock;
	META_FILE_OFF				firstAssignFileOff;
	META_FILE_OFF				firstValFileOff;
	XLONG						tmpHigh;
	VAR_MASTER_DESC		       *pVarMstrDesc;
	int							i;
	ASSIGNMENT_DESC			   *pAssignDesc;
	META_ASSIGNMENT				varLastAssign;
	XBOOL					    bIsFirstRefreshed;
	XUCHAR					   *pBuffer;
	XULONG						*pMaxAssignSize;
	XBOOL						bIsMemAllocated;
	META_FILE_OFF				newCurrentBaseOffset;
    XBOOL						bRefresh;
	XULONG						lastValFileOffsetDelta;
	XI64						lastValFileOffsetDelta64;
	META_ASSIGNMENT				numAssignInMblock;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	META_PRINT_WARN_1("Milestone : MetaVarRefreshMblock for con=0x%lx has been called",
					  masterConHandle);

	bIsFirstRefreshed	= XTRUE;
	bIsMemAllocated		= XFALSE;
	pMasterContext		= NULL;
    bRefresh			= XTRUE;

	metaStatus = MetaParGetParameter( META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE,(void*)&pMaxAssignSize);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle,
									META_NULL_HANDLE,
									&pPlayContext);
	}

	/*
	  The refresh packet will be the packet of the last assignment plus one.
	  This will minimize the chance of late assignment and ensure that the
	  refresh packet is greater than all current assignments' packets.
	*/
	if (metaStatus == META_SUCCESS)
	{
		pAssignDesc = getRecAssignPtr(pMasterContext, pMasterContext->assignListHead.prev);
		if (pAssignDesc == NULL)
		{
			META_PRINT_ERROR_2(
				"MetaVarRefreshMblock (con=0x%lx): last assignment %lu not in Buffer.",
				pMasterContext->masterConHandle,
				pMasterContext->assignListHead.prev);

			metaStatus = META_FAIL_INTERNAL;
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64Add(&refreshPkt, &(pAssignDesc->assignPacket), &One64);
		metaStatus = MetaMitGetLastAssignMblockByMaster(
										pMasterContext->masterConHandle,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&lastMblock);
	}

	if (metaStatus == META_SUCCESS)
	{
		if (lastMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		{
			metaStatus = META_FAIL_INTERNAL;
		}
		else
		{
			if( (lastMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0)
			{
				META_PRINT_ERROR_1(
					"MetaVarRefreshMblock: Mblock %u, is GCed can't refresh ",
					lastMblock.mblockNum);

				metaStatus = META_FAIL_INTERNAL;
			}
		}
	}

	/*	we want to be sure that the mblock is at least twice the size of  buffer WinWid
		if the mblock is small (usually in clear record) no need to refresh.
		The mblock need to be twice the buffer in order to avoid trying to read
		3 file simultaneously.
		the reason for twice to since the buffer is bigger than the WinWid due to
		alignment consideration. */
	if (META_SUCCESS == metaStatus)
	{
		numAssignInMblock = pMasterContext->numAssigns - lastMblock.firstAssign;
		if(numAssignInMblock < (assignWinWid*2U))
		{
			bRefresh = XFALSE;

			META_PRINT_DEBUG_2(
				"MetaVarRefreshMblock: Mblock too small NOT REFRESHING META VAR: "
				"assignWinWid=%lu, numAssign in mblock=%lu",
				assignWinWid,
				numAssignInMblock);
		}

		/* lastValFileOff is inclusive so subtracting 1 */
		XI64Sub(&lastValFileOffsetDelta64,
				&(pMasterContext->valueBlockNext),
				&One64);
		XI64Sub(&lastValFileOffsetDelta64,
				&lastValFileOffsetDelta64,
				&(lastMblock.firstValFileOff));
		XI64GetLong(&lastValFileOffsetDelta64, &tmpHigh, &lastValFileOffsetDelta);

		if (tmpHigh != 0)
		{
			META_PRINT_ERROR_0(
				"MetaVarRefreshMblock: offset delta is more than LONG");

			metaStatus = META_FAIL_OUT_OF_FILE_RANGE;
		}
		else if (lastValFileOffsetDelta < (valueWinWid*2U))
		{
			bRefresh = XFALSE;

			META_PRINT_DEBUG_2(
				"lastValFileOffsetDelta < valueWinWid*2 [%lu<%lu], Mblock too small NOT REFRESHING META VAR",
				lastValFileOffsetDelta,
				valueWinWid*2U);
		}

	}


	/* Updating the last values of the last mblock */
	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
	{
		lastMblock.numAssigns = (XUSHORT)(pMasterContext->numAssigns -
													lastMblock.firstAssign + 1U);

		metaStatus = MetaVarConvertAssignToFileOffset(
										pMasterContext->masterConHandle,
										XFALSE,
										pMasterContext->numAssigns,
										NULL,
										&(lastMblock.lastAssignFileOff));

		if (metaStatus == META_SUCCESS)
		{
			/* lastValFileOff is inclusive so subtracting 1 */
			XI64Sub(&(lastMblock.lastValFileOff),
					&(pMasterContext->valueBlockNext),
					&One64);

			lastMblock.lastValFileOffsetDelta = lastValFileOffsetDelta;

			metaStatus = MetaMitSetAssignMblockProperties(
											pMasterContext->masterConHandle,
											&lastMblock);
		}
	}
	/* Creating new mblock */
	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
	{
		XI64Add(&firstAssignFileOff, &(lastMblock.lastAssignFileOff), &One64);
		XI64Add(&firstValFileOff, &(lastMblock.lastValFileOff), &One64);

		metaStatus = MetaMitCreateAssignMblock(masterConHandle,
											   refreshPkt,
											   pMasterContext->numAssigns+1,
											   firstAssignFileOff,
											   firstValFileOff,
											   &(newLastMblock.mblockNum));
	}

	/* allocating memory for the value of the refresh assignment */
	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
	{
		metaStatus = META_MEM_ALLOC(*pMaxAssignSize, META_NULL_HANDLE, (void **)(&pBuffer) /* shared memory */);

		if (metaStatus == META_SUCCESS)
		{
			bIsMemAllocated = XTRUE;
		}
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
    {
	      metaStatus = MetaVarFlushRecord(masterConHandle);
    }
	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_FATAL_1(
			"MetaVarRefreshMblock : MetaVarFlushRecord(con=0x%lx) for assignments failed!",
			masterConHandle);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
	{
		metaStatus = MetaCutBuffer(masterConHandle, pMasterContext->assignsRecBuffer, &newCurrentBaseOffset);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaVarRefreshMblock : MetaCutBuffer(con=0x%lx) for assignments failed!",
				masterConHandle);
		}
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(XTRUE == bRefresh))
	{
		metaStatus = MetaCutBuffer(masterConHandle, pMasterContext->valuesRecBuffer, &newCurrentBaseOffset);
		if(metaStatus != META_SUCCESS)
		{
			META_PRINT_FATAL_1(
				"MetaVarRefreshMblock : MetaCutBuffer(con=0x%lx) variables failed!",
				masterConHandle);
		}
	}

	/*
	  Copy the last assignment of each variable. First calculate the maximal
	  value length in order to know how much memory should be allocated.
	*/
		if (	(metaStatus == META_SUCCESS)
		    &&	(XTRUE == bRefresh))
        {
		/*
		  Setting the last refresh packet that will be used in createAssignment
		 */
		pMasterContext->lastRefreshPkt = refreshPkt;

		for (i = 0; i < pMasterContext->numVars; ++i)
		{
			pVarMstrDesc = &(pMasterContext->aVarMstrDesc[i]);

			varLastAssign = pVarMstrDesc->assignListHead.prev;
			if (varLastAssign != META_NULL_HANDLE)
			{
				/*
				  If the preceding Assignment isn't among the Record Assignment
				  Descriptors, it's in the Variable Descriptor.
				 */
				pAssignDesc = getRecAssignPtr(pMasterContext, varLastAssign);
				if (pAssignDesc == NULL)
				{
					META_PRINT_DEBUG_3(
						"MetaVarRefreshMblock (con=0x%lx): Assign's prev %lu for Var [%d] "
						"not in Buffer.",
						pMasterContext->masterConHandle,
						varLastAssign,
						i+META_BASE_HANDLE);

					pAssignDesc = &pVarMstrDesc->latestAssignDesc;
				}

				/*
				  Reading the value
				*/
				if (*pMaxAssignSize >= pAssignDesc->valueLength)
				{
					metaStatus =  getAssignValue(pPlayContext,
											 &masterConInfo,
											 pAssignDesc->valueOff,
											 pAssignDesc->valueLength,
											 pBuffer);
				}
				else
				{
					META_PRINT_ERROR_5(
						"(m.con=0x%lx): copy last assign size [%d] is bigger than expected maxAssignSize [%lu]"
						" assignment[%lu], variable [%d]",
						pMasterContext->masterConHandle,
						pAssignDesc->valueLength,
						*pMaxAssignSize,
						varLastAssign,
						i);

					metaStatus = META_FAILURE;
				}

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = createAssignment(
										pMasterContext,
										pAssignDesc->variableHandle,
										refreshPkt,
										pAssignDesc->origAssignPacket,
										pBuffer,
										pAssignDesc->valueLength,
										META_STORE_POLICY_DEFAULT,
										XTRUE,
										bIsFirstRefreshed);
				}

				if (metaStatus == META_SUCCESS)
				{
					META_PRINT_DEBUG_4(
						"MetaVarRefresh (m.con=0x%lx): copy last assign=%lu"
						" OrigPacket=%s, to new last assign=%lu",
						pMasterContext->masterConHandle,
						varLastAssign,
						MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer),
						pMasterContext->numAssigns);

					bIsFirstRefreshed = XFALSE;
				}
			}
		} /* for */
	}

	if (bIsMemAllocated == XTRUE)
	{
		tempStatus = META_MEM_FREE(META_NULL_HANDLE /* shared memory */, (void **)(&pBuffer));
		if (tempStatus != META_SUCCESS)
		{
			metaStatus = tempStatus;
		}
	}

	if (pMasterContext != NULL)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}

#ifdef META_MBLOCK_TEST
	if (	(META_SUCCESS == metaStatus)
		&&	(XTRUE == bRefresh)
		&&	(NULL != FnRefreshNotify)
		)
	{
		FnRefreshNotify(masterConHandle, refreshPkt);
	}
#endif

	if(metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_1(	"MetaVarRefreshMblock for con=0x%lx has failed",
							masterConHandle);
	}
	return(metaStatus);
}


/*===========================================================================*/
META_STATUS MetaVarOpenPlay	(META_CONTEXT			playConHandle,
							 META_FILE_OFF			descFileOffset,
							 META_FILE_OFF			descFileEnd,
							 META_ASSIGNMENT		assignWinWid,
							 META_BUFFER_OFF		valueWinWid,
							 META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaVarOpenPlay");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_FILE_OFF			assignsBaseOffset;
	META_FILE_OFF			valuesBaseOffset;
	META_BUFFER_OFF			playWinWid;
	XI64					playWinWid64;
	XLONG					tmpHigh;
	PLAY_CONTEXT_INFO	    playConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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
	  If the Context isn't already initialized for Recording/Converting/Playing,
	  read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContext(playConHandle,
								  pMasterContext,
								  descFileOffset,
								  descFileEnd,
								  pDescEndOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}

		/*
		  Make it clear that no Assignments are in the Record Assignment Buffer.
		 */
		pMasterContext->firstRecAssign = META_MAX_ASSIGN;
	}
	else
	{
		XI64SetLong(pDescEndOffset, 0, pMasterContext->contextMsbLen);
		XI64Add(pDescEndOffset, pDescEndOffset, &pMasterContext->contextMsbOff);
	}

	/*
	  Initializing the play context
	 */
	if ((status = initPlayContext(playConHandle,
							      pMasterContext,
								  valueWinWid,
								  assignWinWid * AssignMsbLen,
								  pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	XI64SetLong(&pPlayContext->currentPacket, 0, 0);
	pPlayContext->bSetPositionCalled	= XFALSE;
	pPlayContext->currentPos.next		= pMasterContext->assignListHead.next;
	pPlayContext->currentPos.prev		= META_NULL_HANDLE;
	pPlayContext->firstChanged			= META_NULL_HANDLE;

	/*
	  Open the buffer for the Assignments file, windowing as much of the file as
	  will fit in the buffer.  Assume that an Assignment in MSB format will be
	  no larger than one that this version writes.
	 */
	if ((status = MetaOpenPlayBuffer(playConHandle,
									 pPlayContext->assignsPlayBuffer,
									 pPlayContext->assignPlayWinWid,
									 &assignsBaseOffset,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}
	/*
	  The First Assignment must be specified, unless the Assignments File
	  base is 0; in that case, we assume that no Assignments have been Cut.
	 */
	if (pMasterContext->firstAssign == 0)
	{
		if (XI64Equal0(&assignsBaseOffset))
		{
			pMasterContext->firstAssign = META_BASE_HANDLE;
		}
		else
		{
			META_PRINT_FATAL_2( "MetaVarOpenPlay: firstAssign %lu, Assignments base %s!",
						  pMasterContext->firstAssign,
						  MetaUtlXi64ToHex(assignsBaseOffset, hex64Buffer));
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_ASSIGNMENT, XTRUE));
		}
	}
	XI64SetLong(&playWinWid64, 0, (pMasterContext->numAssigns * pMasterContext->assignMsbLen));
	XI64Sub(&playWinWid64, &playWinWid64, &assignsBaseOffset);
	XI64GetLong(&playWinWid64, &tmpHigh, &playWinWid);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_2( "MetaVarOpenPlay: %lu Assignments, base %s!",
					  pMasterContext->numAssigns,
					  MetaUtlXi64ToHex(assignsBaseOffset, hex64Buffer));
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_OUT_OF_FILE_RANGE, XTRUE));
	}
	if (pPlayContext->assignPlayWinWid < playWinWid)
	{
		XI64SetLong(&playWinWid64, 0, pPlayContext->assignPlayWinWid);
	}
	XI64Add(&playWinWid64, &playWinWid64, &assignsBaseOffset);
	if ((status = MetaWindowPlayBuffer(playConHandle,
									   pPlayContext->assignsPlayBuffer,
									   assignsBaseOffset,
									   playWinWid64)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}
	pPlayContext->currentAssignStart	= assignsBaseOffset;
	pPlayContext->currentAssignEnd		= playWinWid64;

	/*
	  Open the buffer for the Values file, windowing as much of the file as will
	  fit in the buffer.
	 */
	if ((status = MetaOpenPlayBuffer(playConHandle,
									 pPlayContext->valuesPlayBuffer,
									 valueWinWid,
									 &valuesBaseOffset,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}
	XI64Sub(&playWinWid64, &pMasterContext->valueBlockNext, &valuesBaseOffset);
	XI64GetLong(&playWinWid64, &tmpHigh, &playWinWid);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_2( "MetaVarOpenPlay: Values base %s, next %s!",
					  MetaUtlXi64ToHex(valuesBaseOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_OUT_OF_FILE_RANGE, XTRUE));
	}
	if (valueWinWid < playWinWid)
	{
		XI64SetLong(&playWinWid64, 0, valueWinWid);
	}
	XI64Add(&playWinWid64, &playWinWid64, &valuesBaseOffset);
	if ((status = MetaWindowPlayBuffer(playConHandle,
									   pPlayContext->valuesPlayBuffer,
									   valuesBaseOffset,
									   playWinWid64)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}
	pPlayContext->currentValueStart	= valuesBaseOffset;
	pPlayContext->currentValueEnd	= playWinWid64;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

#ifdef META_BUILD_LEGACY
/*===========================================================================*/
META_STATUS MetaVarDivideRecord	(META_CONTEXT			srcMstrConHandle,
								 META_CONTEXT			dstMstrConHandle,
								 META_PACKET_NUM		sourcePacket,
								 META_FILE_OFF			descFileOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaVarDivideRecord");

	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pSrcMstrContext;
	VAR_MASTER_CONTEXT		   *pDstMstrContext;
	VAR_PLAY_CONTEXT		   *pSrcPlayContext;
	VAR_PLAY_CONTEXT		   *pDstPlayContext;
	XUCHAR						msbBuffer[500];
	XULONG						recAssignBufSize;
	MASTER_CONTEXT_INFO			srcMstrConInfo;
	MASTER_CONTEXT_INFO			dstMstrConInfo;
#ifndef META_NON_DEBUG
		META_HEX64					hex64Buffer;
		META_HEX64					hex64Buffer2;
		UNUSED_ARGUMENT(hex64Buffer);
		UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Source Context, returning failure on error.
	 */
	if ((metaStatus = getMasterContextAndSem(srcMstrConHandle, &pSrcMstrContext)) != META_SUCCESS)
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
		META_PRINT_FATAL_2( "MetaVarDivideRecord: Context 0x%lx has Descriptors Version %u!",
					  srcMstrConHandle,
					  pSrcMstrContext->descVersion);
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_DESCRIPTOR, XTRUE));
	}

	/*
	  Check that the Divide Point isn't before latest Cut Point.
	 */
	if (!XI64GE(&sourcePacket, &pSrcMstrContext->cutPointPacketNum))
	{
		META_PRINT_FATAL_2( "MetaVarDivideRecord: Source start %s before Cut Point %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
	}

	/*
	  Get the Destination Context, returning failure on error.  Initialize it
	  from the Source Context, noting that it is *not* playing.
	 */
	if ((metaStatus = getMasterContextAndSem(dstMstrConHandle, &pDstMstrContext)) != META_SUCCESS)
	{
		return(releaseContext(srcMstrConHandle, metaStatus, XTRUE));
	}

	/*
	  Get the destination Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(dstMstrConHandle, XFALSE, &dstMstrConInfo)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE)));
	}

	/*
	  Get the destination Play Context, returning failure on error.
	 */
	if ((metaStatus = getPlayContext(dstMstrConInfo.playConHandle, META_NULL_HANDLE, &pDstPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE)));
	}

	memcpy(pDstMstrContext, pSrcMstrContext, sizeof(*pDstMstrContext));
	pDstMstrContext->masterConHandle = dstMstrConHandle;

	/*
	  Allocate and copy the Context Arrays.
	 */
	if ((metaStatus = opMasterContextArrays(pDstMstrContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	memcpy(pDstMstrContext->aGroupMstrLookup,	pSrcMstrContext->aGroupMstrLookup,	(pDstMstrContext->maxGroups	* sizeof(*pDstMstrContext->aGroupMstrLookup)));
	memcpy(pDstMstrContext->aVarMstrLookup,		pSrcMstrContext->aVarMstrLookup,	(pDstMstrContext->maxVars	* sizeof(*pDstMstrContext->aVarMstrLookup)));
	memcpy(pDstMstrContext->aVarMstrDesc,		pSrcMstrContext->aVarMstrDesc,		(pDstMstrContext->maxVars	* sizeof(*pDstMstrContext->aVarMstrDesc)));
	memcpy(pDstMstrContext->pNameBlock,			pSrcMstrContext->pNameBlock,		(unsigned int)(pDstMstrContext->nameBlockLen));

	/*
	  Allocate the Record Assignments Buffer.
	 */
	recAssignBufSize = pDstMstrContext->recAssignBufLen * sizeof(*pDstMstrContext->aRecAssignBuffer);
	if ((metaStatus = META_MEM_ALLOC(recAssignBufSize, srcMstrConHandle, (void **)(&pDstMstrContext->aRecAssignBuffer))) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Initializing the play context of the destination master context
	 */
	if ((metaStatus = initPlayContext(dstMstrConInfo.playConHandle,
									  pDstMstrContext,
									  0, /* val width */
								      0, /* assign width */
								      pDstPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Write the Destination Context Descriptor MSB Header to the Descriptors File
	  Buffer, followed by the Descriptor itself in MSB format.
	 */
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle,
											META_DESC_FILE,
											&RecContextMsbHead,
											pDstMstrContext->contextMsbHeadLen,
											descFileOffset)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaUtlStructToMsb(pDstMstrContext,
										 contextFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "MetaVarDivideRecord: Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle,
											META_DESC_FILE,
											msbBuffer,
											pDstMstrContext->contextMsbLen,
											pDstMstrContext->contextMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Allocate for the source a minimal Play Buffer for Assignments
	 */
	if ((metaStatus = MetaOpenPlayBuffer(pSrcPlayContext->playConHandle,
										 pSrcPlayContext->assignsPlayBuffer,
										 pSrcPlayContext->assignPlayWinWid,
										 NULL,
										 NULL)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
	}

	/*
	  Now divide the Assignments and Variables Buffers.  Don't return until the
	  Play Buffers have been deallocated (if necessary).
	 */
	pSrcMstrContext->cutPointPacketNum = sourcePacket;
	metaStatus = prepDestPreDivide(pSrcPlayContext, pSrcMstrContext, pDstMstrContext);
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = divideBuffers(pSrcMstrContext, pDstMstrContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = updAssignsPostDivide(pSrcPlayContext, pSrcMstrContext, pDstPlayContext, pDstMstrContext);
	}

	/*
	  Deallocate the source's minimal Play Buffer,
	 */
	if ((tempStatus = MetaClosePlayBuffer(pSrcPlayContext->playConHandle,
										  pSrcPlayContext->assignsPlayBuffer)) != META_SUCCESS)
		{
			metaStatus = tempStatus;
		}

	return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus, XTRUE), XTRUE));
}
#endif

/*===========================================================================*/
#if (!defined META_BUILD_HN_CLIENT)&&(defined HR20)
META_STATUS MetaVarOpenConversion	(META_CONTEXT			masterConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 META_ASSIGNMENT		assignBufWid,
									 META_ASSIGNMENT		assignWinWid,
									 META_BUFFER_OFF		valueWinWid,
									 META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("MetaVarOpenConversion");

	META_STATUS					status;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	META_FILE_OFF				baseOffset;
	XI64						assignMsbLen64;
	MASTER_CONTEXT_INFO	    masterConInfo;

	/*
	  Get the Master Context, returning failure on error.
	 */
	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  If the Context isn't already Playing, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContext(masterConInfo.playConHandle,
								  pMasterContext,
								  descFileOffset,
								  descFileEnd,
								  pDescEndOffset)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	/*
	  Initializing the minimal play context
	 */
	if ((status = initPlayContext(masterConInfo.playConHandle,
							      pMasterContext,
								  pMasterContext->valRecWinWid, /* val width */
								  0,							/* assign width */
								  pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Open a minimal Assignments and a full Values Play Buffer, for reading data
	  to be Converted.
	 */
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
									 pPlayContext->assignsPlayBuffer,
									 pPlayContext->assignPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle,
									 pPlayContext->valuesPlayBuffer,
									 pPlayContext->valPlayWinWid,
									 NULL,
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}


	/*
	  We shouldn't try to convert a recording with a different Decriptors
	  Version.
	 */
	if (pMasterContext->descVersion != DESCRIPTORS_VER)
	{
		META_PRINT_FATAL_2( "MetaVarOpenConversion: Context 0x%lx has Descriptors Version %u!",
					  masterConHandle,
					  pMasterContext->descVersion);
		return(releaseContext(masterConHandle, META_FAIL_INVALID_DESCRIPTOR, XTRUE));
	}

	/*
	  Set the Assignments and Values buffer numbers, according to whether
	  they've been converted an odd or even number of times *before* this one.
	 */
	if (pMasterContext->conversionCount & 1)
	{
		pMasterContext->assignsRecBuffer	= META_ASSIGNMENTS_FILE;
		pMasterContext->valuesRecBuffer		= META_VALUES_FILE;
	}
	else
	{
		pMasterContext->assignsRecBuffer	= META_ASSIGNMENTS2_FILE;
		pMasterContext->valuesRecBuffer		= META_VALUES2_FILE;
	}

	/*
	  Create the Record Buffer for the Converted Assignments, with the base set
	  so that they will retain their numbers.
	 */
	XI64SetLong(&baseOffset, 0, (pMasterContext->firstAssign - META_BASE_HANDLE));
	XI64SetLong(&assignMsbLen64, 0, pMasterContext->assignMsbLen);
	XI64Mul(&baseOffset, &baseOffset, &assignMsbLen64);
	if ((status = MetaCreateRecordBuffer(masterConHandle,
										 pMasterContext->assignsRecBuffer,
										 (pMasterContext->assignMsbLen * assignWinWid),
										 baseOffset,
										 XFALSE)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	/*
	  Create the Values Record Buffer for the Converted data, with a base of 0.
	 */
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(masterConHandle,
										 pMasterContext->valuesRecBuffer,
										 valueWinWid,
										 baseOffset,
										 XFALSE)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  No Assignments are in the Record Assignment Buffer.
	 */
	pMasterContext->firstRecAssign = META_MAX_ASSIGN;

	pMasterContext->convertAssign = META_MAX_ASSIGN;
	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
#ifdef META_BUILD_LEGACY
META_STATUS MetaVarCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber,
									 int					cutFiles)
{
	META_DEBUG_DEFINE_FUNC("MetaVarCutRecordStart");

	META_STATUS					status;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Master Context, returning failure on error.
	 */
	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Return error if the Cut Point is before the previous one.
	 */
	if (!XI64GE(&packetNumber, &pMasterContext->cutPointPacketNum))
	{
		META_PRINT_FATAL_2( "MetaVarCutRecordStart: Cut Point %s, previous %s!",
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM, XTRUE));
	}

	/*
	  Set the new Cut Point.  If we don't have to Cut files, we're done.
	 */
	pMasterContext->cutPointPacketNum	= packetNumber;
	if (!cutFiles)
	{
		return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
	}

	/*
	  Update the Assignments, removing/copying any before the previous Cut
	  Point.
	 */
	if ((status = updAssignsBeforeCut(pPlayContext, pMasterContext, packetNumber)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Flush and Cut the Values buffer, returning failure on error.
	 */
	if ((status = MetaFlushRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}
	if ((status = MetaCutBuffer(masterConHandle, pMasterContext->valuesRecBuffer, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  Flush and Cut the Assignments buffer, returning failure on error.
	 */
	switch (status = flushRecAssignments(pMasterContext))
	{
	case META_SUCCESS:
	case META_FAIL_NOTHING_WRITTEN:
		break;
	default:
			return(releaseContext(masterConHandle, status, XTRUE));
	}
	if ((status = MetaCutBuffer(masterConHandle, pMasterContext->assignsRecBuffer, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	pMasterContext->firstAssign			= pMasterContext->firstPostCutAssign;
	pMasterContext->firstPostCutAssign	= pMasterContext->numAssigns + META_BASE_HANDLE;
	pMasterContext->oldstPostCutAssign	= META_NULL_HANDLE;

	/*
	  Now flush the Context Descriptor and associated arrays.
	 */
	if ((status = writeDescriptorsFile(pMasterContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
META_STATUS MetaVarFlushRecord	(META_CONTEXT			masterConHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.  Don't use function getMasterContextAndSem, because we assume that the
	  semaphore already has been acquired!
	 */
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}
	pMasterContext = &VariablesMasterContext[contextOff];

	/*
	  Flush the Values and Assignment Descriptors buffers, then the Context
	  Descriptor and associated arrays.
	 */
	if ((status = MetaFlushRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer, NULL)) != META_SUCCESS)
	{
		return(status);
	}
	switch (status = flushRecAssignments(pMasterContext))
	{
	case META_SUCCESS:
	case META_FAIL_NOTHING_WRITTEN:
		break;
	default:
		return(status);
	}
	if ((status = writeDescriptorsFile(pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}


/*===========================================================================*/
META_STATUS MetaVarCloseRecord	(META_CONTEXT			masterConHandle)
{
	META_STATUS					status;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Flush the Record data and close the Values and Assignments Buffers.
	  Continue if it fails at any stage.
	 */
	status = MetaVarFlushRecord(masterConHandle);
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, pMasterContext->assignsRecBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Close the Assignments Play Buffer. Then, if we've had an error, we finally
	  can return its status.
	 */
	if ((tempStatus = MetaClosePlayBuffer(pPlayContext->playConHandle,
										  pPlayContext->assignsPlayBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Close the Values Play Buffer. Then, if we've had an error, we finally
	  can return its status.
	 */
	if ((tempStatus = MetaClosePlayBuffer(pPlayContext->playConHandle,
										  pPlayContext->valuesPlayBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}



	/*
	  Release the memory used for the Record Assignment Buffer.
	 */
	if ((tempStatus = META_MEM_FREE(masterConHandle, (void **)(&pMasterContext->aRecAssignBuffer)))	!= META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Indicate that we're no longer Recording, and that no Assignments are in
	  the Record Assignment Buffer.
	 */
	pMasterContext->recAssignBufLen	= 0;
	pMasterContext->firstRecAssign	= META_MAX_ASSIGN;

	/*
	  Release the memory used for the Variables Play Descriptor Arrays.
	  Clear the Play Context handle so that no more operations will be performed
	  in it.
	 */
	if ((tempStatus = opPlayContextArrays(pPlayContext, pMasterContext, OP_DEALLOC)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	pPlayContext->playConHandle = META_NULL_HANDLE;

	/*
	  If there is no active playback (playbackCounter is 1 because of the MPB)
	  release the memory used for the Variables Master Descriptor Arrays and
	  clear the Master Context handle so that no more operations will be
	  performed in it.
	 */
	if(   (masterConInfo.contextModes & META_RECORD_MODE)
	   && masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = opMasterContextArrays(pMasterContext, OP_DEALLOC)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, status, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaVarClosePlay	(META_CONTEXT			playConHandle)
{
	META_STATUS					status;
	META_STATUS					tempStatus;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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
	  Close the Play Buffers.
	 */
		if ((tempStatus = MetaClosePlayBuffer(playConHandle, pPlayContext->assignsPlayBuffer)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		if ((tempStatus = MetaClosePlayBuffer(playConHandle, pPlayContext->valuesPlayBuffer)) != META_SUCCESS)
		{
			status = tempStatus;
		}
	/*
	  Release the memory used for the Source Variables Play Descriptor Arrays.
	  Clear the Play Context handle so that no more operations will be performed
	  in it.
	 */
	if ((tempStatus = opPlayContextArrays(pPlayContext, pMasterContext, OP_DEALLOC)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	pPlayContext->playConHandle = META_NULL_HANDLE;

	/*
	  If there is no other active playback and no record/convert release the
	  memory used for the Variables Master Descriptor Arrays and clear the
	  Master Context handle so that no more operations will be performed in it.
	 */
	if(   !(masterConInfo.contextModes & META_RECORD_MODE)
	   && masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = opMasterContextArrays(pMasterContext, OP_DEALLOC)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}

/*===========================================================================*/
#if (!defined META_BUILD_HN_CLIENT) && (defined HR20)
META_STATUS MetaVarCloseConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus)
{
	META_DEBUG_DEFINE_FUNC("MetaVarCloseConversion");

	META_STATUS					status;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO		    masterConInfo;

	META_PRINT_DEBUG_2( "MetaVarCloseConversion (con=0x%lx): Completion status %u.",
				  masterConHandle,
				  conversionStatus);

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  If the Conversion was successful, update the Context Descriptor to
	  reflect this.
	 */
	if (conversionStatus == META_SUCCESS)
	{
		pMasterContext->conversionCount++;
		pMasterContext->valueBlockNext = pMasterContext->nextConvertValue;
	}

	/*
	  Flush the Record data and close the Values and Assignments Buffers.
	  Continue if it fails at any stage.
	 */
	status = MetaVarFlushRecord(masterConHandle);
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaCloseRecordBuffer(masterConHandle, pMasterContext->assignsRecBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Close the Play Buffers and release the memory used for the Variables Play
	  Descriptor Arrays.
	 */
	if ((tempStatus = MetaClosePlayBuffer(masterConInfo.playConHandle, pPlayContext->valuesPlayBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaClosePlayBuffer(masterConInfo.playConHandle, pPlayContext->assignsPlayBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}

	/*
	  Release the memory used for the Source Variables Play Descriptor Arrays.
	  Clear the Play Context handle so that no more operations will be performed
	  in it.
	 */
	if ((tempStatus = opPlayContextArrays(pPlayContext, pMasterContext, OP_DEALLOC)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	pPlayContext->playConHandle = META_NULL_HANDLE;

	pMasterContext->convertAssign = META_NULL_HANDLE;

	/*
	  If there is no active playback and no record/convert release the
	  memory used for the Variables Master Descriptor Arrays and clear the
	  Master Context handle so that no more operations will be performed in it.
	 */
	if(   (masterConInfo.contextModes & META_RECORD_MODE)
	   && masterConInfo.playbackCounter == 1)
	{
		if ((tempStatus = opMasterContextArrays(pMasterContext, OP_DEALLOC)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		pMasterContext->masterConHandle = META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, status, XTRUE));
}
#endif

/*===========================================================================*/
META_STATUS MetaDefineGroup	(META_CONTEXT			masterConHandle,
							 META_NAME_LENGTH		nameLength,
							 const char			   *groupName,
							 META_GROUP				parentGroup,
							 META_GROUP			   *pDefinedGroup)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	META_GROUP_LEVEL		groupLevel;
	MASTER_CONTEXT_INFO		masterConInfo;

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Look up the Group, defining it if necessary (and numGroups < maxGroups).
	  Return the appropriate status on failure.
	 */
	status = getGroupOrVarHandle(pMasterContext,
								 groupName,
								 nameLength,
								 parentGroup,
								 pMasterContext->aGroupMstrLookup,
								 pPlayContext->aGroupPlayLookup,
								 pMasterContext->numGroups,
								 pMasterContext->maxGroups,
								 pDefinedGroup);
	switch (status)
	{
		case META_SUCCESS:
			break;
		case META_FAILURE:
			return(releaseContext(masterConHandle, META_FAIL_TOOMANY_GROUPS, XTRUE));
		default:
			return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  If we had to define a new Group, make sure that there won't be too many
	  levels of parents.  If it's OK, update the number of groups.
	 */
	if (*pDefinedGroup > pMasterContext->numGroups)
	{
		groupLevel = 1;
		while (parentGroup != META_NULL_HANDLE)
		{
			if (groupLevel++ >= pMasterContext->groupLevels)
			{
				return(releaseContext(masterConHandle, META_FAIL_TOOMANY_GROUP_LEVELS, XTRUE));
			}
			if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, parentGroup, pMasterContext->numGroups)) == NULL)
			{
				return(releaseContext(masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
			}
			parentGroup = pMstrLookup->parentGroup;
		}
		pMasterContext->numGroups++;
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaGetGroupHandle	(META_CONTEXT			playConHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *groupName,
								 META_GROUP				parentGroup,
								 META_GROUP			   *pGroupHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO	    playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	/*
	  Look up the Group, without allowing a new definition.
	  Return the appropriate status on failure.
	 */
	status = getGroupOrVarHandle(pMasterContext,
								 groupName,
								 nameLength,
								 parentGroup,
								 pMasterContext->aGroupMstrLookup,
								 pPlayContext->aGroupPlayLookup,
								 pMasterContext->numGroups,
								 pMasterContext->numGroups,
								 pGroupHandle);
	switch (status)
	{
		case META_SUCCESS:
			break;
		case META_FAILURE:
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
		default:
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaDefineVariable	(META_CONTEXT			masterConHandle,
								 META_NAME_LENGTH		nameLength,
								 const char			   *variableName,
								 META_GROUP				parentGroup,
								 META_VARIABLE		   *pDefinedVariable)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	MASTER_CONTEXT_INFO		masterConInfo;

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Look up the Group, defining it if necessary (and numVars < maxVars).
	  Return the appropriate status on failure.
	 */
	status = getGroupOrVarHandle(pMasterContext,
								 variableName,
								 nameLength,
								 parentGroup,
								 pMasterContext->aVarMstrLookup,
								 pPlayContext->aVarPlayLookup,
								 pMasterContext->numVars,
								 pMasterContext->maxVars,
								 pDefinedVariable);
	switch (status)
	{
		case META_SUCCESS:
			break;
		case META_FAILURE:
			return(releaseContext(masterConHandle, META_FAIL_TOOMANY_VARIABLES, XTRUE));
		default:
			return(releaseContext(masterConHandle, status, XTRUE));
	}

	/*
	  If we had to define a new Variable, update the number of them and init the
	  new one's Descriptor.
	 */
	if (*pDefinedVariable > pMasterContext->numVars)
	{
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, ++pMasterContext->numVars)) == NULL)
		{
			return(releaseContext(masterConHandle, META_FAIL_INTERNAL, XTRUE));
		}
		pVarMstrDesc->assignListHead.next	= META_NULL_HANDLE;
		pVarMstrDesc->assignListHead.prev	= META_NULL_HANDLE;
		pVarMstrDesc->firstPostCutAssign	= META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaGetVariableHandle	(META_CONTEXT			playConHandle,
									 META_NAME_LENGTH		nameLength,
									 const char			   *variableName,
									 META_GROUP				parentGroup,
									 META_VARIABLE		   *pVariableHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO	    playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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
	  Look up the Variable, without allowing a new definition.
	  Return the appropriate status on failure.
	 */
	status = getGroupOrVarHandle(pMasterContext,
								 variableName,
								 nameLength,
								 parentGroup,
								 pMasterContext->aVarMstrLookup,
								 pPlayContext->aVarPlayLookup,
								 pMasterContext->numVars,
								 pMasterContext->numVars,
								 pVariableHandle);
	switch (status)
	{
		case META_SUCCESS:
			break;
		case META_FAILURE:
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XFALSE));
		default:
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
#if 0
/*
	This function never called
*/
META_STATUS MetaGetGroupParent	(META_CONTEXT			playConHandle,
								 META_GROUP				groupHandle,
								 META_GROUP			   *pParentGroupHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
	}

	*pParentGroupHandle = pMstrLookup->parentGroup;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
#if 0
/*
	This function never called
*/
META_STATUS MetaGetVariableParent	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_GROUP			   *pParentGroupHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	*pParentGroupHandle = pMstrLookup->parentGroup;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif


/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaGetFirstVariableByParent(META_CONTEXT		    playConHandle,
								         META_VARIABLE			parentHandle,
								         META_VARIABLE		   *pVariableHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_VARIABLE		    variableHandleIndex;


	*pVariableHandle = META_NULL_HANDLE;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	for (variableHandleIndex = 1; variableHandleIndex <= pMasterContext->numVars; variableHandleIndex++)
	{
		if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandleIndex, pMasterContext->numVars)) == NULL)
		{
			continue;
		}

		if (pMstrLookup->parentGroup == parentHandle)
		{
			*pVariableHandle = variableHandleIndex;
			break;
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

#endif

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaGetNextVariableByParent(META_CONTEXT		    playConHandle,
								        META_VARIABLE			parentHandle,
								        META_VARIABLE			variableHandle,
								        META_VARIABLE		   *pNextVariableHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	PLAY_CONTEXT_INFO	    playConInfo;
	META_VARIABLE		    variableHandleIndex;


	*pNextVariableHandle = META_NULL_HANDLE;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	for (variableHandleIndex = (variableHandle + 1); variableHandleIndex <= pMasterContext->numVars; variableHandleIndex++)
	{
		if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandleIndex, pMasterContext->numVars)) == NULL)
		{
			continue;
		}

		if (pMstrLookup->parentGroup == parentHandle)
		{
			*pNextVariableHandle = variableHandleIndex;
			break;
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif



/*===========================================================================*/
#if 0
/*
	This function never called
*/
META_STATUS MetaGetGroupName	(META_CONTEXT			playConHandle,
								 META_GROUP				groupHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP	   *pMstrLookup;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
	}

	*pNameLength = pMstrLookup->nameLength;
	if (pMstrLookup->nameLength == 0)
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

	if (bufferLength < pMstrLookup->nameLength)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT, XTRUE));
	}

	memcpy(nameBuffer, (pMasterContext->pNameBlock+pMstrLookup->nameOff), pMstrLookup->nameLength);
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
META_STATUS MetaGetVariableName	(META_CONTEXT			playConHandle,
								 META_VARIABLE			variableHandle,
								 META_NAME_LENGTH		bufferLength,
								 char				   *nameBuffer,
								 META_NAME_LENGTH	   *pNameLength)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	*pNameLength = pMstrLookup->nameLength;
	if (pMstrLookup->nameLength == 0)
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

	if (bufferLength < pMstrLookup->nameLength)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT, XTRUE));
	}

	memcpy(nameBuffer, (pMasterContext->pNameBlock+pMstrLookup->nameOff), pMstrLookup->nameLength);
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaRegGroupAssignNotify	(META_CONTEXT			playConHandle,
										 META_GROUP				groupHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookup;
	PLAY_CONTEXT_INFO	    playConInfo;

	VAR_GROUP_MSTR_LOOKUP  *pLookupMstrVar;
	VAR_GROUP_MSTR_LOOKUP  *pLookupMstrParent;
	META_VARIABLE           varCounter;
	VAR_PLAY_DESC		   *pVarPlayDesc;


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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aGroupPlayLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
	}

	pPlayLookup->fnAssignInEffectNotify = fnAssignNotify;

	/*
	  Check if there is an assignment which has already gone into effect.
	  If yes, call the callback function.
	*/
	varCounter = 1;
	for (pVarPlayDesc = pPlayContext->aVarPlayDesc;
		 pVarPlayDesc < &pPlayContext->aVarPlayDesc[pMasterContext->numVars];
		 pVarPlayDesc++)
	{
		/*
			Get the master lookup of the variable as we could know what is its parent group name.
		 */
		if ((pLookupMstrVar = getMstrLookupEntry(pMasterContext->aVarMstrLookup, varCounter, pMasterContext->numVars)) == NULL)
		{
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
		}

		/* Check if the parent group of this variable is the correct group */
		if(pLookupMstrVar->parentGroup != META_NULL_HANDLE)
		{
		if ((pLookupMstrParent = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, pLookupMstrVar->parentGroup, pMasterContext->numGroups)) == NULL)
		{
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP, XTRUE));
		}
		}
		/*
		  If there is a current assignement, notify.
		*/
		if (pVarPlayDesc->currentAssign	!= META_NULL_HANDLE)
		{
			if ((status = MetaSchedAssignNotify(playConInfo.playConHandle,
											    varCounter,  /* varCounter in the offset in the variables array which is
															    actually the variable handle */
											    pVarPlayDesc->currentAssign,
											    pPlayLookup->fnAssignInEffectNotify)) != META_SUCCESS)
			{
				return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
			}
		}

		varCounter++;
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}


/*===========================================================================*/
META_STATUS MetaRegVariableAssignInEffectNotify	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookup;
	PLAY_CONTEXT_INFO	    playConInfo;

	VAR_PLAY_DESC		   *pVarPlayDesc;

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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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


	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aVarPlayLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	/*
		Check if there is an assignment which has already gone into effect.
		If yes, call the callback function.
	*/

	pPlayLookup->fnAssignInEffectNotify = fnAssignNotify;

	pVarPlayDesc = &pPlayContext->aVarPlayDesc[variableHandle-META_BASE_HANDLE];
	if (pVarPlayDesc->currentAssign	!= META_NULL_HANDLE)
	{
		if ((status = MetaSchedAssignNotify(playConInfo.playConHandle,
											variableHandle,
											pVarPlayDesc->currentAssign,
											pPlayLookup->fnAssignInEffectNotify)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaRegNewVariableStoredNotify	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_FN_ASSIGN_NOTIFY	fnNewAssignStoredNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaRegNewVariableStoredNotify");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	XBOOL				   bSemaphoreRequired;

	bSemaphoreRequired = XFALSE;

	/* Get the Play Context Info, returning failure on error */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status==META_SUCCESS, "MetaUtlGetPlayContextInfo failed for playConHandle=0x%lx", playConHandle);

	/* Get the Master Context and acquiring the semaphore, returning failure on error */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_1(status==META_SUCCESS, "getMasterContextAndSem failed for masterConHandle=0x%lx", playConInfo.masterConHandle);

	bSemaphoreRequired = XTRUE;

	/* Get the Play Context, returning failure on error	 */
	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status==META_SUCCESS, "getPlayContext failed for playConHandle=0x%lx", playConHandle);

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_3(pVarPlayDesc!=NULL, status, META_FAIL_INVALID_VARIABLE,
						"getVarPlayDesc returned NULL. playConHandle=0x%lx, pMasterContext=0x%lx, variableHandle=%u",
						playConHandle, playConInfo.masterConHandle, variableHandle);

	pVarPlayDesc->fnNewAssignStoredNotify = fnNewAssignStoredNotify;

META_EXIT_POINT:
	if (bSemaphoreRequired == XTRUE)
	{
		status = releaseContext(playConInfo.masterConHandle, status, XTRUE);
	}

	return status;
}

/*===========================================================================*/
META_STATUS MetaUnRegVariableAssignInEffectNotify	(META_CONTEXT			playConHandle,
													 META_VARIABLE			variableHandle)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookup;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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


	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aVarPlayLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	pPlayLookup->fnAssignInEffectNotify = NULL;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaUnRegNewVariableStoredNotify	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaUnRegNewVariableStoredNotify");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	XBOOL				   bSemaphoreRequired;

	bSemaphoreRequired = XFALSE;

	/* Get the Play Context Info, returning failure on error */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status==META_SUCCESS, "MetaUtlGetPlayContextInfo failed for playConHandle=0x%lx", playConHandle);

	/* Get the Master Context and acquiring the semaphore, returning failure on error */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_1(status==META_SUCCESS, "getMasterContextAndSem failed for masterConHandle=0x%lx", playConInfo.masterConHandle);

	bSemaphoreRequired = XTRUE;

	/* Get the Play Context, returning failure on error	 */
	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status==META_SUCCESS, "getPlayContext failed for playConHandle=0x%lx", playConHandle);

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_3(pVarPlayDesc!=NULL, status, META_FAIL_INVALID_VARIABLE,
						"getVarPlayDesc returned NULL. playConHandle=0x%lx, pMasterContext=0x%lx, variableHandle=%u",
						playConHandle, playConInfo.masterConHandle, variableHandle);

	pVarPlayDesc->fnNewAssignStoredNotify = NULL;

META_EXIT_POINT:
	if (bSemaphoreRequired == XTRUE)
	{
		status = releaseContext(playConInfo.masterConHandle, status, XTRUE);
	}

	return status;
}
/*===========================================================================*/

#if 0
/*
	This function never called
*/
META_STATUS MetaAssignValueByTime	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_TIME				assignTime,
									 META_STORE_POLICY		storePolicy)
{
	META_STATUS				status;
	META_PACKET_NUM			packetNumber;

	if ((status = MetaIndexGetOffsetByMaster(masterConHandle, assignTime, &packetNumber)) != META_SUCCESS)
	{
		return(status);
	}

	return(MetaAssignValueByPacket(masterConHandle, variableHandle, valueLength, pValue, packetNumber, storePolicy));
}
#endif

/*===========================================================================*/
META_STATUS MetaAssignValueByPacket	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_PACKET_NUM		assignPacket,
									 META_STORE_POLICY		storePolicy)
{
	META_STATUS				status;

	status = assignValueByPacket (
				masterConHandle,
								variableHandle,
								valueLength,
								pValue,
								assignPacket,
								storePolicy,
								XFALSE);

		return(status);
	}

/*===========================================================================*/
META_STATUS MetaAssignValueByAbsolutePacket	(
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_VALUE_LENGTH		valueLength,
									const void			    *pValue,
									META_PACKET_NUM			absoluteAssignPacket,
									META_STORE_POLICY		storePolicy)
	{
	META_STATUS				status;

	status = assignValueByPacket (
				masterConHandle,
								   variableHandle,
								   valueLength,
								pValue,
								absoluteAssignPacket,
								   storePolicy,
								XTRUE);

	return(status);
}


/*===========================================================================*/
#ifdef HR20
META_STATUS MetaConvertAssignGetNext	(META_CONTEXT			masterConHandle,
										 META_VALUE_LENGTH		convertedValueLen,
										 const void			   *pConvertedValue,
										 META_ASSIGNMENT	   *pNextAssignHandle,
										 META_PACKET_NUM	   *pNextAssignPacket,
										 META_VARIABLE		   *pNextAssignVariable,
										 META_GROUP			   *pNextAssignGroup)
{
	META_STATUS					status;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	VAR_GROUP_MSTR_LOOKUP	   *pMstrLookup;
	ASSIGNMENT_DESC				assignDesc;
	META_FILE_OFF				valueEnd;
	MASTER_CONTEXT_INFO			masterConInfo;

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  If this is the first call for the conversion, just return the first
	  Assignment.
	 */
	if (pMasterContext->convertAssign == META_MAX_ASSIGN)
	{
		pMasterContext->convertAssign = pMasterContext->firstAssign;
		XI64SetLong(&pMasterContext->nextConvertValue, 0, 0);
	}
	/*
	  Otherwise store the converted Assignment and its Value, and advance to the
	  next Assignment.
	 */
	else
	{
		if ((status = getAssignDesc(pPlayContext,
									pMasterContext,
									pMasterContext->convertAssign,
									&assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
		/*
		  If the Assignment has no backward link, but it's not the first in the
		  Context, it was replaced by another Assignment.  There is no value.
		 */
		if ((assignDesc.contextDLink.prev == META_NULL_HANDLE) &&
			(pMasterContext->assignListHead.next != pMasterContext->convertAssign))
		{
			assignDesc.valueLength = 0;
		}
		/*
		  If we've been given a replacement Value, write it out.
		 */
		else if (convertedValueLen > 0)
		{
			if ((status = MetaWriteRecordBuffer(masterConHandle,
												pMasterContext->valuesRecBuffer,
												pConvertedValue,
												convertedValueLen,
												pMasterContext->nextConvertValue)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status, XTRUE));
			}
			assignDesc.valueLength = (INT_VALUE_LENGTH) convertedValueLen;
		}
		/*
		  Otherwise, copy the original value, if any.
		 */
		else if (assignDesc.valueLength > 0)
		{
			XI64SetLong(&valueEnd, 0, assignDesc.valueLength);
			XI64Add(&valueEnd, &valueEnd, &assignDesc.valueOff);
			setWindowRange(pPlayContext,
						   pPlayContext->valuesPlayBuffer,
						   pPlayContext->valPlayWinWid,
							   assignDesc.valueOff,
							   valueEnd,
							   Zero64,
							   0);
			if ((status = MetaCopyRecordBuffer(masterConHandle,
											   masterConHandle,
											   pPlayContext->valuesPlayBuffer,
											   pMasterContext->valuesRecBuffer,
											   assignDesc.valueLength,
											   assignDesc.valueOff)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status, XTRUE));
			}
		}
		assignDesc.valueOff = pMasterContext->nextConvertValue;
		if ((status = writeAssignDesc(pMasterContext, pMasterContext->convertAssign, &assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
		XI64SetLong(&valueEnd, 0, assignDesc.valueLength);
		XI64Add(&pMasterContext->nextConvertValue, &pMasterContext->nextConvertValue, &valueEnd);
		pMasterContext->convertAssign++;
	}

	/*
	  Find the next Assignment and return it to the caller.
	 */
	if (pMasterContext->convertAssign <= pMasterContext->numAssigns)
	{
		*pNextAssignHandle = pMasterContext->convertAssign;
		if ((status = getAssignDesc(pPlayContext,
									pMasterContext,
									pMasterContext->convertAssign,
									&assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}
		/*
		  If the Assignment has no backward link, but it's not the first in the
		  Context, it was replaced by another Assignment.
		 */
		if ((assignDesc.contextDLink.prev == META_NULL_HANDLE) &&
			(pMasterContext->assignListHead.next != pMasterContext->convertAssign))
		{
			MetaUtlSetInvalidUI64(pNextAssignPacket);
			*pNextAssignVariable	= META_NULL_HANDLE;
			*pNextAssignGroup		= META_NULL_HANDLE;
		}
		else
		{
			*pNextAssignPacket = assignDesc.assignPacket;
			*pNextAssignVariable = assignDesc.variableHandle;
			if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup,
											  assignDesc.variableHandle,
											  pMasterContext->numVars)) == NULL)
			{
				return(releaseContext(masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
			}
			*pNextAssignGroup = pMstrLookup->parentGroup;
		}
	}

	/*
	  There are no more Assignments in the Context, so tell the caller.
	 */
	else
	{
		*pNextAssignHandle		= META_NULL_HANDLE;
		MetaUtlSetInvalidUI64(pNextAssignPacket);
		*pNextAssignVariable	= META_NULL_HANDLE;
		*pNextAssignGroup		= META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
META_STATUS MetaVariableCurrentAssign	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_ASSIGNMENT	   *pAssignHandle)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_DESC		   *pVarPlayDesc;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	*pAssignHandle = pVarPlayDesc->currentAssign;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaVariableFirstAssign	(META_CONTEXT			playConHandle,
									 META_VARIABLE			variableHandle,
									 META_ASSIGNMENT	   *pAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVariableFirstAssign");

	META_STATUS				status;

/* If this is an MFS platform, the first assignment is not necessary
   the first assignment of the physical file but it's the first assignment
   of the vfile
*/
#ifdef META_MFS_PLATFORM

	META_PACKET_NUM        startPkt;
	META_PACKET_NUM        endPkt;
	PLAY_CONTEXT_INFO	   playConInfo;
	MASTER_CONTEXT_INFO	   masterConInfo;
	XBOOL				   bIsRealPlayback;
	XBOOL				   bSemaphoreRequired;
	ASSIGNMENT_DESC		   assignDesc;
	VAR_PLAY_CONTEXT	  *pPlayContext;
	VAR_MASTER_CONTEXT	  *pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64			   hex64Buffer;
	META_HEX64			   hex64Buffer1;
	META_HEX64			   hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	*pAssignHandle = META_NULL_HANDLE;
	bSemaphoreRequired = XFALSE;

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
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	bIsRealPlayback = MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo);
	if (XTRUE == bIsRealPlayback)
	{
		META_PRINT_TRACE_0( "MetaVariableFirstAssign calling MetaMfsGetPlaybackBoundaries");
		if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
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

		if ((status = MetaVariableGetAssignByPacket	(playConHandle,
													 variableHandle,
													 startPkt,
													 pAssignHandle)) != META_SUCCESS)
		{
			return(status);
		}
	}
	/*
		if there is no assignment in effect in vfile start packet or it is
		not real playback take first assign
	*/
	if (META_NULL_HANDLE == *pAssignHandle)
	{
		status = getVariableFirstAssign	(playConHandle,
										 variableHandle,
										 pAssignHandle);
		/*
			verifying that the first is within the vfile
			boundaries in case of real playback
		*/
		if	(	(META_SUCCESS == status)
			&&	(META_NULL_HANDLE != *pAssignHandle)
			&&	(XTRUE == bIsRealPlayback)
			)
		{
			status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);

			if (META_SUCCESS == status)
			{
				bSemaphoreRequired = XTRUE;
				status = getPlayContext (playConHandle, META_NULL_HANDLE, &pPlayContext);
			}

			if (META_SUCCESS == status)
			{
				status = getAssignDesc	(	pPlayContext,
											pMasterContext,
											*pAssignHandle,
											&assignDesc);
			}

			if	(XTRUE == bSemaphoreRequired)
			{
				status = releaseContext(playConInfo.masterConHandle, status, XTRUE);
			}

			if (META_SUCCESS == status)
			{
				if	(XI64GR(&assignDesc.assignPacket, &endPkt))
				{
					META_PRINT_WARN_4(
						"MetaVariableFirstAssign: find assignment %lu, at packet "
						"%s for real playback. out of boundaries [%s:%s] "
						"but still returning it",
						*pAssignHandle,
						MetaUtlXi64ToHex(assignDesc.assignPacket, hex64Buffer),
						MetaUtlXi64ToHex(startPkt, hex64Buffer1),
						MetaUtlXi64ToHex(endPkt, hex64Buffer2));

					/*
						CQ441971:
					 	Return first variable even if it is out of boundaries.
					 	This will currently happen only for SCR_PID_INFO
					 	in c2s when recording started clear.  We want the
					 	variable to return even if it is out of boundaries
					 	of the current segment, since we will want to know
					 	if the recording has transitioned to scrambled at
					 	any point in the future.
					*/

					/* *pAssignHandle = META_NULL_HANDLE;*/
				}
			}
		}
	}
#else

	status = getVariableFirstAssign	(playConHandle,
									 variableHandle,
									 pAssignHandle);

#endif

	return(status);
}

/*===========================================================================*/
META_STATUS MetaVariableLastAssignByMaster	(META_CONTEXT			masterConHandle,
											 META_VARIABLE			variableHandle,
											 META_ASSIGNMENT	   *pAssignHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;

	/*
	  Get the Master Context and acquiring the semaphore, returning failure on error.
	 */
	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
	{
		return(releaseContext(masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	*pAssignHandle = pVarMstrDesc->assignListHead.prev;
	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaVariableNextAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVariableNextAssign");

	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	XBOOL					bShouldSkipGCed;
	META_ASSIGNMENT			nextAssignHandle;
	ASSIGNMENT_DESC			nextAssignDesc;
#ifdef META_MFS_PLATFORM
	META_PACKET_NUM			startPkt;
	META_PACKET_NUM			endPkt;
#endif
#ifndef META_NON_DEBUG
	META_HEX64						hex64Buffer;
	META_HEX64						hex64Buffer1;
	META_HEX64						hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	nextAssignHandle = META_NULL_HANDLE;
	/* YR - SHOULD WE CHECK THE VALIDITY OF THE assignHandle? !!!!!!!!!!!!!!!!!!!!!!!!!!! */

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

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
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle,
											  XTRUE,
											  &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	Playback is by definition vfile and thus we don't want to skip GCed
	mblocks. In the shrec level we want to skip GCed mblocks.
	*/
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo) == XTRUE)
	{
		bShouldSkipGCed = XFALSE;
	}
	else
	{
		bShouldSkipGCed = XTRUE;
	}


	META_PRINT_TRACE_5(
		         "MetaVariableNextAssign calling getNextRealVarAssign"
		         " playCon=0x%lx, assignHandle=%u, bShouldSkipGCed=%s, next=%u, prev=%u",
		         playConHandle,
		         assignHandle,
		         (bShouldSkipGCed == XTRUE) ? "XTRUE" : "XFALSE",
		         assignDesc.varDLink.next,
		         assignDesc.varDLink.prev);

	status = getNextRealVarAssign(playConHandle,
								  &assignDesc,
								  bShouldSkipGCed,
								  &nextAssignHandle,
								  &nextAssignDesc);

	if (META_SUCCESS != status)
	{
		return(status);
	}

	if (nextAssignHandle == assignHandle)
	{
		int a = 5;
		a = a / (a-5);
	}

#ifdef META_MFS_PLATFORM
	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{


		/* check if the next assignment is still in the vfile.  */
		if (nextAssignHandle != META_NULL_HANDLE)
		{
			META_PRINT_TRACE_0( "MetaVariableNextAssign calling MetaMfsGetPlaybackBoundaries");
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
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
		}

		/* check if startPkt <= nextAssignDesc.assignPacket <= endPkt */
	if(   (nextAssignHandle != META_NULL_HANDLE)
		   && (XI64GE(&nextAssignDesc.assignPacket, &startPkt))
		   && (!XI64GR(&nextAssignDesc.assignPacket, &endPkt))
		   )
		{
			*pNextAssignHandle = nextAssignHandle;
		}
		else
		{
			if (META_NULL_HANDLE != nextAssignHandle)
			{
				META_PRINT_DEBUG_5(
					"MetaVariableNextAssign: (pCon = 0x%lx) the next assignment "
					"%lu (packet %s) is out of boundaries (%s:%s)",
					playConHandle,
					nextAssignHandle,
					MetaUtlXi64ToHex(nextAssignDesc.assignPacket, hex64Buffer),
					MetaUtlXi64ToHex(startPkt, hex64Buffer1),
					MetaUtlXi64ToHex(endPkt, hex64Buffer2));
			}
			*pNextAssignHandle = META_NULL_HANDLE;
		}
	}
	else
	{
		*pNextAssignHandle = nextAssignHandle;
	}
#else
	*pNextAssignHandle = assignDesc.varDLink.next;
#endif

	return(META_SUCCESS);
}
/*===========================================================================*/
META_STATUS MetaVariablePreviousAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaVariablePreviousAssign");
#endif

	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;
#ifdef META_MFS_PLATFORM
	META_PACKET_NUM        startPkt;
	META_PACKET_NUM        endPkt;
	ASSIGNMENT_DESC		   prevAssignDesc;
	PLAY_CONTEXT_INFO	   playConInfo;
	MASTER_CONTEXT_INFO	   masterConInfo;
#endif

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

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
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if (MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo))
	{
		/* check if the next assignment is still in the vfile.  */
		if (assignDesc.varDLink.prev != META_NULL_HANDLE)
		{
			if ((status = getContextAssignDesc(playConHandle,
											   (assignDesc.varDLink.prev),
											   &prevAssignDesc)) != META_SUCCESS)
			{
				return(status);
			}

			META_PRINT_TRACE_0(
				"MetaVariablePreviousAssign calling MetaMfsGetPlaybackBoundaries");
			if ((status = MetaMfsGetPlaybackBoundaries (playConHandle,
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
		}

		/*
		  prevAssignDesc.assignPacket may be smaller than startPkt but
		  assignDesc.assignPacket must be greater than startPkt.
		*/
	if(    (assignDesc.varDLink.prev != META_NULL_HANDLE)
			&& (XI64GR(&(assignDesc.assignPacket), &startPkt))
			&& (!XI64GR(&(prevAssignDesc.assignPacket), &endPkt)))
		{
			*pPrevAssignHandle = assignDesc.varDLink.prev;
		}
		else
		{
			*pPrevAssignHandle = META_NULL_HANDLE;
		}
	}
	else
	{
		*pPrevAssignHandle = assignDesc.varDLink.prev;
	}
#else
	*pPrevAssignHandle = assignDesc.varDLink.prev;
#endif

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaVariablePreviousRealAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("MetaVariablePreviousRealAssign");
#endif

	META_STATUS 			status;
	ASSIGNMENT_DESC 		assignDesc;
#ifdef META_MFS_PLATFORM
	META_PACKET_NUM 	   startPkt;
	META_PACKET_NUM 	   endPkt;
	ASSIGNMENT_DESC 	   prevAssignDesc;
	PLAY_CONTEXT_INFO	   playConInfo;
	MASTER_CONTEXT_INFO    masterConInfo;
#endif

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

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
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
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
													&endPkt,
													NULL)) != META_SUCCESS)
		{
			return(status);
		}

		if (assignDesc.varDLink.prev != META_NULL_HANDLE)
		{
			/* ignoring "assignDesc = prevAssignDesc" for the first loop iteration */
			prevAssignDesc = assignDesc;
			do
			{
				assignDesc = prevAssignDesc;
				if ((status = getContextAssignDesc(playConHandle,
												   (assignDesc.varDLink.prev),
												   &prevAssignDesc)) != META_SUCCESS)
				{
					return(status);
				}

				/* prevAssignDesc.assignPacket may be smaller than startPkt but
				  assignDesc.assignPacket must be greater than startPkt */
				if(	   (assignDesc.varDLink.prev != META_NULL_HANDLE)
					&& (XI64GR(&(assignDesc.assignPacket), &startPkt))
					&& (!XI64GR(&(prevAssignDesc.assignPacket), &endPkt)))
				{
					*pPrevAssignHandle = assignDesc.varDLink.prev;
				}
				else
				{
					*pPrevAssignHandle = META_NULL_HANDLE;
					break;
				}
			}while (	(assignDesc.varDLink.prev != META_NULL_HANDLE)
					&&	(XI64Equal(&assignDesc.origAssignPacket, &prevAssignDesc.origAssignPacket)));
		}
	}
	else
	{
		*pPrevAssignHandle = assignDesc.varDLink.prev;
	}
#else
	*pPrevAssignHandle = assignDesc.varDLink.prev;
#endif

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaVariableGetAssignByPacket	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_PACKET_NUM		assignPacket,
											 META_ASSIGNMENT	   *pAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVariableGetAssignByPacket");

	META_STATUS				metaStatus;
	XBOOL					findAssign;
	XBOOL					bExit;
	XBOOL					fromFirstAssign;
	ASSIGNMENT_DESC			lowAssignDesc;
	ASSIGNMENT_DESC			highAssignDesc;
	META_ASSIGNMENT			currAssignHandle;
	META_ASSIGNMENT			lowAssignHandle;
	META_ASSIGNMENT			highAssignHandle;
	META_PACKET_NUM			lowAssignPkt;
	META_PACKET_NUM			highAssignPkt;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	char				aIndexName[50];
	XULONG			indexNameLen;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	MetaUtlSetInvalidUI64(&lowAssignPkt);
	MetaUtlSetInvalidUI64(&highAssignPkt);

	findAssign		= XFALSE;
	bExit			= XFALSE;
	fromFirstAssign = XFALSE;
	*pAssignHandle	= META_NULL_HANDLE;

		/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle,
												&playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((metaStatus = MetaUtlGetMasterContextInfo(
											playConInfo.masterConHandle,
											XTRUE,
											&masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	if((metaStatus = MetaVariableCurrentAssign (
										playConHandle,
										variableHandle,
										&currAssignHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
					   "MetaVariableGetAssignByPacket: failed to get the current"
					   " assignment of varHandle=%d! (status=%d)",
						variableHandle,
						metaStatus);

		return(metaStatus);
	}

	/*
	  In old format we try searching from the current assignment. If it doesn't
	  exist we start searching from the first assignment.
     */
	if (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
	{
		if (currAssignHandle == META_NULL_HANDLE)
		{
			/*
			  We cannot call MetaVariableFirstAssign since it will cause
			  an infinite loop since MetaVariableFirstAssign already calls
			  MetaVariableGetAssignByPacket.
			  Anyway, since there is no current assignment we should start from
			  the first assignment in the content.
			*/
			metaStatus = getVariableFirstAssign	(playConHandle,
												 variableHandle,
												 &lowAssignHandle);

			if(   (metaStatus != META_SUCCESS)
			   || (lowAssignHandle == META_NULL_HANDLE)
			  )
			{
				META_PRINT_WARN_2(
							   "MetaVariableGetAssignByPacket: "
							   " first assignment of varHandle=%d not exist! (status=%d)",
							   variableHandle,
							   metaStatus);
#ifndef META_NON_DEBUG
				if (MetaGetVariableName (	playConHandle,
											variableHandle,
											(META_NAME_LENGTH)(strlen(aIndexName)-1U),
											aIndexName,
											(META_NAME_LENGTH*)&indexNameLen) == META_SUCCESS)
				{
					aIndexName[indexNameLen] = '\0';
					META_PRINT_WARN_1(
								   "variable name is: %s", aIndexName);
				}
#endif
				return(metaStatus);
			}
			fromFirstAssign = XTRUE;
		}
		else
		{
			lowAssignHandle = currAssignHandle;
		}
	}
	/*
	  This is new format, start looking at the relevant mblock.
	  If the current assignment is in the relevant mblock, start searching
	  from the current assignment
	 */
	else
	{
		metaStatus = getVariableStartAssignNewFormat	(
									playConHandle,
									playConInfo.masterConHandle,
									variableHandle,
									currAssignHandle,
									assignPacket,
									&lowAssignHandle);

		if(   (metaStatus != META_SUCCESS)
		   || (lowAssignHandle == META_NULL_HANDLE)
		  )
		{
			META_PRINT_WARN_2(
						   "MetaVariableGetAssignByPacket: "
						   " start assignment of varHandle=%d not exist! (status=%d)",
						   variableHandle,
						   metaStatus);

			return(metaStatus);
		}
	}

	if((metaStatus = getContextAssignDesc(playConHandle,
										  lowAssignHandle,
										  &lowAssignDesc)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
					   "MetaVariableGetAssignByPacket: failed to get the current"
					   " assignment descriptor, assignHandle=%lu  ! (status=%d)",
						lowAssignHandle,
						metaStatus);

		return(metaStatus);
	}

	lowAssignPkt = lowAssignDesc.origAssignPacket;

	/* highAssignHandle = lowAssignDesc.varDLink.next; */
	if((metaStatus = MetaVariableNextAssign	(playConHandle,
											 lowAssignHandle,
											 &highAssignHandle)) != META_SUCCESS)
	{
		META_PRINT_FATAL_2(
					   "MetaVariableGetAssignByPacket: failed to get the next"
					   " assignment descriptor, assignHandle=%lu  ! (status=%d)",
					   lowAssignHandle,
					   metaStatus);

		META_ASSERT;
		return(metaStatus);
	}

	if (fromFirstAssign == XTRUE)
	{
		if(XI64GR(&lowAssignPkt, &assignPacket))
		{
			bExit = XTRUE;
			findAssign = XFALSE;

			META_PRINT_WARN_2(
				           "MetaVariableGetAssignByPacket: first assign packetNum"
						   " = %s, reqPacket=%s!",
							MetaUtlXi64ToHex(lowAssignPkt, hex64Buffer),
							MetaUtlXi64ToHex(assignPacket, hex64Buffer2));
		}
	}

	if(   (XI64GE(&assignPacket, &lowAssignPkt))
	   && (highAssignHandle == META_NULL_HANDLE))
	{
		bExit = XTRUE;
		findAssign = XTRUE;
	}

	if(highAssignHandle != META_NULL_HANDLE)
	{
		if((metaStatus = getContextAssignDesc(playConHandle,
											 highAssignHandle,
											 &highAssignDesc)) != META_SUCCESS)
		{
			META_PRINT_FATAL_2(
						   "MetaVariableGetAssignByPacket: failed to get the"
						   " assignment descriptor for assignHandle=%lu! (status=%d)",
							highAssignHandle,
							metaStatus);

			return(metaStatus);
		}

		highAssignPkt = highAssignDesc.origAssignPacket;
	}

	while(bExit == XFALSE)
	{
        /*
		  Add a check if we reach the beginning of the link list
		  (lowAssignHandle = META_NULL_HANDLE) or the end of the link list
		  (highAssignHandle = META_NULL_HANDLE)
		*/
		if(XI64GR(&lowAssignPkt, &assignPacket)) /*lowAssignPkt > assignPacket*/
		{
			highAssignHandle = lowAssignHandle;

            /* lowAssignHandle = lowAssignDesc.varDLink.prev; */
			if((metaStatus = MetaVariablePreviousAssign	(playConHandle,
														 highAssignHandle,
													     &lowAssignHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2(
							   "MetaVariableGetAssignByPacket: failed to get the prev"
							   " assignment descriptor, assignHandle=%lu  ! (status=%d)",
							   highAssignHandle,
							   metaStatus);

				return(metaStatus);
			}

			if(lowAssignHandle == META_NULL_HANDLE)
			{
				bExit = XTRUE;
				findAssign = XFALSE;

				META_PRINT_WARN_3(
					           "MetaVariableGetAssignByPacket: assignHandle=%lu"
							   " - lowPacketNum=%s, reqPacket=%s!",
								highAssignHandle,
								MetaUtlXi64ToHex(lowAssignPkt, hex64Buffer),
								MetaUtlXi64ToHex(assignPacket, hex64Buffer2));
			}
		}

		else if (XI64GE(&assignPacket, &highAssignPkt))/*highAssignPkt <= assignPacket*/
		{

			lowAssignHandle = highAssignHandle;

			/* highAssignHandle = lowAssignDesc.varDLink.next; */
			if((metaStatus = MetaVariableNextAssign	(playConHandle,
													 lowAssignHandle,
													 &highAssignHandle)) != META_SUCCESS)
			{
				META_PRINT_FATAL_2(
							   "MetaVariableGetAssignByPacket: failed to get the next"
							   " assignment descriptor, assignHandle=%lu  ! (status=%d)",
							   lowAssignHandle,
							   metaStatus);

				return(metaStatus);
			}
		}
		else /* lowAssignPkt <= assignPacket < highAssignPkt */
		{
			bExit = XTRUE;
			findAssign = XTRUE;
		}

		if (findAssign == XFALSE)
		{
			if(highAssignHandle != META_NULL_HANDLE)
			{

				if((metaStatus = getContextAssignDesc(playConHandle,
													 highAssignHandle,
													 &highAssignDesc)) != META_SUCCESS)
				{
					META_PRINT_FATAL_2(
								   "MetaVariableGetAssignByPacket: failed to get"
								   " the assignment descriptor for highAssignHandle=%lu! (status=%d)",
							highAssignHandle,
							metaStatus);

					return(metaStatus);
				}

				highAssignPkt = highAssignDesc.origAssignPacket;
			}
			else
			{
                MetaUtlSetInvalidUI64(&highAssignPkt);

				bExit = XTRUE;
			    findAssign = XTRUE;
			}


			if(lowAssignHandle != META_NULL_HANDLE)
			{
				if((metaStatus = getContextAssignDesc(playConHandle,
												 lowAssignHandle,
												 &lowAssignDesc)) != META_SUCCESS)
				{

					META_PRINT_FATAL_2(
								   "MetaVariableGetAssignByPacket: failed to get the"
								   " assignment descriptor for lowAssignHandle=%lu! (status=%d)",
									lowAssignHandle,
									metaStatus);

					return(metaStatus);
				}
				lowAssignPkt = lowAssignDesc.origAssignPacket;
			}
			else
			{
				MetaUtlSetInvalidUI64(&lowAssignPkt);

			}
		}
	}

	if (findAssign == XTRUE)
	{
		META_PRINT_DEBUG_2(
					   "MetaVariableGetAssignByPacket: assignment handle %lu"
					   " found for requested packet %s .",
					   lowAssignHandle,
					   MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		*pAssignHandle = lowAssignHandle;
	}
	else
	{
		META_PRINT_WARN_1(
					   "MetaVariableGetAssignByPacket: cannot find assignment for"
					   " requested packet %s .",
					   MetaUtlXi64ToHex(assignPacket, hex64Buffer));
	}

	 return(META_SUCCESS);
}
/*===========================================================================*/
META_STATUS MetaVariableGetAssignByPacketIgnoreBoundary	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_PACKET_NUM		assignPacket,
											 META_ASSIGNMENT		*pAssignHandle,
											 META_PACKET_NUM		*pAssignPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaVariableGetAssignByPacketIgnoreBoundary");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	XBOOL					findAssign;
	XBOOL					bExit;
	XBOOL					fromFirstAssign;
	META_PACKET_NUM			lowAssignPkt;
	META_PACKET_NUM			highAssignPkt;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_MIT_ASSIGN_MBLOCK	assignMblock;
	META_MBLOCK_NUM			mblockNumOfAssignPacket;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_CONTEXT		*pPlayContext;
	META_ASSIGNMENT 		prevAssignHandle;
	META_ASSIGNMENT 		currentAssignHandle;
	ASSIGNMENT_DESC 		prevAssignDesc;
	ASSIGNMENT_DESC 		currentAssignDesc;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	MetaUtlSetInvalidUI64(&lowAssignPkt);
	MetaUtlSetInvalidUI64(&highAssignPkt);

	findAssign		= XFALSE;
	bExit			= XFALSE;
	fromFirstAssign = XFALSE;

	if ((pAssignHandle == NULL) || (pAssignPacket == NULL))
	{
		META_PRINT_ERROR_2(	"[playConHandle=0x%lx, varHandle=%d] pAssignHandle == NULL || pAssignPacket == NULL",
							playConHandle,
							variableHandle);
		return(META_FAIL_INTERNAL);
	}

	*pAssignHandle	= META_NULL_HANDLE;

	/* Get the Play Context Info, returning failure on error */
	if ((metaStatus = MetaUtlGetPlayContextInfo(playConHandle,
												&playConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	/* Get the Master Context Info, returning failure on error */
	if ((metaStatus = MetaUtlGetMasterContextInfo(
											playConInfo.masterConHandle,
											XTRUE,
											&masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Get the Master Context and acquiring the semaphore */
	if (metaStatus == META_SUCCESS)
	{
		if ((metaStatus = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	}

	/*1. getting the right mblock*/
	if (masterConInfo.fileFormat == META_FILE_FORMAT_OLD)
	{
		META_PRINT_ERROR_2(
					   "[playConHandle=0x%lx, varHandle=%d] META_FILE_FORMAT_OLD is not supported",
						playConHandle,
						variableHandle);

		metaStatus = META_FAIL_INTERNAL;
	}
	/*
	  This is new format, start looking at the relevant mblock.
	  If the current assignment is in the relevant mblock, start searching
	  from the current assignment
	 */
	else
	{

        META_PRINT_ERROR_2(
                   "[PECMFAILURE] [playConHandle=0x%lx, varHandle=%d]  Going to get Mblock packet",
                    playConHandle,
                    variableHandle);
		metaStatus = MetaMitGetAssignMblockByPacket(playConHandle,
												assignPacket,
												&assignMblock);
		if (metaStatus == META_SUCCESS)
		{
			mblockNumOfAssignPacket = assignMblock.mblockNum;

			/* If this mblock is not exist this is an error */
			if (assignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
			{
				META_PRINT_ERROR_3("[playConHandle=0x%lx, varHandle=%d, packet %s] no valid mblock",
									playConHandle,
									variableHandle,
									MetaUtlXi64ToHex(assignPacket, hex64Buffer));
				metaStatus = META_FAIL_INTERNAL;
			}
			/* 	In case we are looking for assignment that original packet is in
				a GC'ed mblock return error */
			else if((assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0)
			{
				META_PRINT_ERROR_3("[playConHandle=0x%lx, varHandle=%d, packet %s] The relevant mblock is GCed",
									playConHandle,
									variableHandle,
									MetaUtlXi64ToHex(assignPacket, hex64Buffer));
				metaStatus = META_FAIL_INTERNAL;
			}
		}
	}

	/*2. getting the right assignment in the known mblock */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getFirstVarAssignInMblock(	pPlayContext,
												pMasterContext,
												variableHandle,
												&assignMblock,
												XTRUE,
												&currentAssignHandle,
												&currentAssignDesc);
		prevAssignDesc = currentAssignDesc;
		prevAssignHandle = currentAssignHandle;

		/*using XI64GE but not XI64GR, in order to consistent with the condition just after the while loop */
		while (		(metaStatus == META_SUCCESS)
				&&	(XI64GE(&assignPacket, &currentAssignDesc.assignPacket))
				&&	(currentAssignDesc.varDLink.next != META_NULL_HANDLE))
		{
			prevAssignDesc = currentAssignDesc;
			prevAssignHandle = currentAssignHandle;
			currentAssignHandle = prevAssignDesc.varDLink.next;

			if((metaStatus = getAssignDesc(pPlayContext,
											pMasterContext,
											  prevAssignDesc.varDLink.next,
											  &currentAssignDesc)) != META_SUCCESS)
			{
				META_PRINT_ERROR_4(
							   "[playConHandle=0x%lx, varHandle=%d] failed to get assignment descriptor [%lu]. status=%d",
								playConHandle,
								variableHandle,
								prevAssignDesc.varDLink.next,
								metaStatus);
				metaStatus = META_FAIL_INTERNAL;
			}
		}

		if ( 	(metaStatus == META_SUCCESS)
			&&	(!XI64GE(&assignPacket, &currentAssignDesc.assignPacket)))
		{
			*pAssignHandle = prevAssignHandle;
			*pAssignPacket = prevAssignDesc.assignPacket;
		}
		else if ( 	(metaStatus == META_SUCCESS)
				&&	(currentAssignDesc.varDLink.next == META_NULL_HANDLE))
		{
			*pAssignHandle = currentAssignHandle;
			*pAssignPacket = currentAssignDesc.assignPacket;
		}
		else
		{
			META_PRINT_ERROR_3(
						   "[playConHandle=0x%lx, varHandle=%d] error occurred [%lu]. status=%d",
							playConHandle,
							variableHandle,
							metaStatus);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	tmpStatus = releaseContext(playConInfo.masterConHandle, metaStatus, XTRUE);
	if ((metaStatus == META_SUCCESS) && (tmpStatus != META_SUCCESS))
	{
		metaStatus = tmpStatus;
	}
	return(metaStatus);
}
/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarGetCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		assignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetCachedAssignByPacket");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	ASSIGNMENT_DESC			assignmentDesc;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;
	XBOOL					bSemAcquired;
	XBOOL					bFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	bSemAcquired	= XFALSE;
	bFound			= XFALSE;

	/* Get the Play Context Info */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "metaStatus=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	/* Get the Master Context and acquiring the semaphore */
	metaStatus = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	bSemAcquired = XTRUE;

	metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	metaStatus = getVariableCachedAnchor(pPlayContext, pMasterContext, variableHandle, &assignmentDesc);
	if ((metaStatus!=META_SUCCESS) && (metaStatus!=META_FAIL_DATA_NOT_IN_BUFFER))
	{
		META_PRINT_ERROR_2("getVariableCachedAnchor failed for playConHandle=%u, variableHandle=%u",playConHandle , variableHandle);
	}
	META_GO(metaStatus==META_SUCCESS);

	/* find the requested assignment, exit*/
	if (XI64Equal(&assignmentDesc.origAssignPacket, &assignPacket))
	{
		bFound = XTRUE;
		META_GO_IMMEDIATE();
	}

	/* look backward for the requested assignment */
	while (XI64GR(&assignmentDesc.origAssignPacket, &assignPacket))
	{
		metaStatus = getPrevCachedAssign(pPlayContext, pMasterContext, &assignmentDesc, &assignmentDesc);
		if (metaStatus == META_FAIL_DATA_NOT_IN_BUFFER)
		{
			META_PRINT_DEBUG_3("can't find in the buffer the assignment (var=%u), at packet=%s, playConHandle=%u",
								variableHandle,
								MetaUtlXi64ToHex(assignPacket, hex64Buffer),
								playConHandle);
			META_GO_IMMEDIATE();
		}

		META_GO_ERROR_3(metaStatus==META_SUCCESS,
						"getPrevCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
						variableHandle,
						MetaUtlXi64ToHex(assignPacket, hex64Buffer),
						playConHandle);

		/* find the requested assignment, exit*/
		if (XI64Equal(&assignmentDesc.origAssignPacket, &assignPacket))
		{
			bFound = XTRUE;
			META_GO_IMMEDIATE();
		}
	}

	/* look forward for the requested assignment */
	while (XI64GR(&assignPacket, &assignmentDesc.origAssignPacket))
	{
		metaStatus = getNextCachedAssign(	pPlayContext,
											pMasterContext,
											variableHandle,
											assignmentDesc.varDLink.next,
											assignmentDesc.assignPacket,
											NULL,
											&assignmentDesc);

		if (metaStatus == META_FAIL_DATA_NOT_IN_BUFFER)
		{
			META_PRINT_DEBUG_3("can't find in the buffer the assignment (var=%u), at packet=%s, playConHandle=%u",
								variableHandle,
								MetaUtlXi64ToHex(assignPacket, hex64Buffer),
								playConHandle);
			META_GO_IMMEDIATE();
		}

		META_GO_ERROR_3(metaStatus==META_SUCCESS,
						"getNextCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
						variableHandle,
						MetaUtlXi64ToHex(assignPacket, hex64Buffer),
						playConHandle);

		/* find the requested assignment, exit*/
		if (XI64Equal(&assignmentDesc.origAssignPacket, &assignPacket))
		{
			bFound = XTRUE;
			META_GO_IMMEDIATE();
		}
	}

META_EXIT_POINT:

	if (	(metaStatus == META_SUCCESS)
		&&	(bFound == XTRUE))
	{
		metaStatus = getValueByAssignDesc(
										pPlayContext,
										&playConInfo,
										&assignmentDesc,
										*pValueLength,
										XFALSE, /* don't read from disk */
										pValueBuffer,
										pValueLength);
	}

	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((metaStatus == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			metaStatus = tmpStatus;
		}
	}

	return metaStatus;
}
#endif

/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarGetNextCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		currentAssignPacket,
												 META_PACKET_NUM 	   *pNextAssignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetNextCachedAssignByPacket");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	ASSIGNMENT_DESC			assignmentDesc;
	ASSIGNMENT_DESC			candidateForNextDesc;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;
	XBOOL					bSemAcquired;
	XBOOL					bFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	bSemAcquired	= XFALSE;
	bFound			= XFALSE;

	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "metaStatus=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	metaStatus = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	bSemAcquired = XTRUE;

	metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	metaStatus = getVariableCachedAnchor(pPlayContext, pMasterContext, variableHandle, &candidateForNextDesc);
	if ((metaStatus!=META_SUCCESS) && (metaStatus!=META_FAIL_DATA_NOT_IN_BUFFER))
	{
		META_PRINT_ERROR_2("getVariableCachedAnchor failed for playConHandle=%u, variableHandle=%u",playConHandle , variableHandle);
	}
	META_GO(metaStatus==META_SUCCESS);

	/* go backward, try to find the assignment of the current */
	while (XI64GR(&candidateForNextDesc.origAssignPacket,&currentAssignPacket))
	{
		metaStatus = getPrevCachedAssign(pPlayContext, pMasterContext, &candidateForNextDesc, &assignmentDesc);
		if ((metaStatus == META_FAIL_DATA_NOT_IN_BUFFER) || (metaStatus == META_WARN_BEFORE_BEGIN))
		{
			/* there is no more data, assuming that the data that we have at candidateForNextDesc is the requested data.
				i.e. assuming that there is no unaccessible data beetwen currentAssignPacket and candidateForNextDesc */
			metaStatus = META_SUCCESS;
			break;
		}
		if (metaStatus == META_SUCCESS)
		{
			candidateForNextDesc = assignmentDesc;
		}
		else
		{
			META_GO_ERROR_3(metaStatus==META_SUCCESS,
							"getPrevCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
							variableHandle,
							MetaUtlXi64ToHex(candidateForNextDesc.origAssignPacket, hex64Buffer),
							playConHandle);
		}
	}


	/* go forward, find first asssignment that is bigger than the requested packet */
	while (!XI64GR(&candidateForNextDesc.origAssignPacket,&currentAssignPacket))
	{
		metaStatus = getNextCachedAssign(	pPlayContext,
											pMasterContext,
											variableHandle,
											candidateForNextDesc.varDLink.next,
											candidateForNextDesc.assignPacket,
											NULL,
											&assignmentDesc);

		if ((metaStatus == META_FAIL_DATA_NOT_IN_BUFFER) || (metaStatus == META_WARN_AFTER_END))
		{
			META_PRINT_DEBUG_5("can't find in the buffer the assignment (var=%u), at packet=%s, playConHandle=0x%lu, status=%s [%d]",
								variableHandle,
								MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer),
								playConHandle,
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			META_GO_IMMEDIATE();
		}
		if (metaStatus == META_SUCCESS)
		{
			candidateForNextDesc = assignmentDesc;
		}
		else
		{
			META_GO_ERROR_3(metaStatus==META_SUCCESS,
							"getNextCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
							variableHandle,
							MetaUtlXi64ToHex(candidateForNextDesc.origAssignPacket, hex64Buffer),
							playConHandle);
		}
	}


	META_GO_SET_ERROR_4(XI64GR(&candidateForNextDesc.origAssignPacket, &currentAssignPacket),
						metaStatus, META_FAIL_DATA_NOT_IN_BUFFER,
						"failed to find the next (var=%u, playConHandle=%u). candidate packet=%s, requested packet=%s ",
						variableHandle,
						playConHandle,
						MetaUtlXi64ToHex(candidateForNextDesc.origAssignPacket, hex64Buffer),
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer1));

	/* find the requested assignment, get the data and exit */
	metaStatus = getValueByAssignDesc(
								pPlayContext,
								&playConInfo,
								&candidateForNextDesc,
								*pValueLength,
								XFALSE, /* don't read from disk */
								pValueBuffer,
								pValueLength);

	META_GO_ERROR_3(metaStatus==META_SUCCESS,
					"getValueByAssignDesc failed. (var=%u), at packet=%s, playConHandle=%u",
					variableHandle,
					MetaUtlXi64ToHex(candidateForNextDesc.origAssignPacket, hex64Buffer),
					playConHandle);

	*pNextAssignPacket = candidateForNextDesc.origAssignPacket;
META_EXIT_POINT:

	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((metaStatus == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			metaStatus = tmpStatus;
		}
	}

	return metaStatus;
}
#endif

/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarGetPrevCachedAssignByPacket	(META_CONTEXT			playConHandle,
												 META_VARIABLE			variableHandle,
												 META_PACKET_NUM		currentAssignPacket,
												 META_PACKET_NUM 	   *pPrevAssignPacket,
												 META_VALUE_LENGTH	   *pValueLength,
												 void				   *pValueBuffer)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetPrevCachedAssignByPacket");

	META_STATUS				metaStatus;
	META_STATUS				tmpStatus;
	ASSIGNMENT_DESC			assignmentDesc;
	ASSIGNMENT_DESC			candidateForPrevDesc;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	PLAY_CONTEXT_INFO		playConInfo;
	XBOOL					bSemAcquired;
	XBOOL					bFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
#endif

	bSemAcquired	= XFALSE;
	bFound			= XFALSE;

	/* Get the Play Context Info */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "metaStatus=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	/* Get the Master Context and acquiring the semaphore */
	metaStatus = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_2(metaStatus==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(metaStatus),metaStatus);

	bSemAcquired = XTRUE;

	metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(metaStatus == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	metaStatus = getVariableCachedAnchor(pPlayContext, pMasterContext, variableHandle, &candidateForPrevDesc);
	if ((metaStatus!=META_SUCCESS) && (metaStatus!=META_FAIL_DATA_NOT_IN_BUFFER))
	{
		META_PRINT_ERROR_2("getVariableCachedAnchor failed for playConHandle=%u, variableHandle=%u",playConHandle , variableHandle);
	}
	META_GO(metaStatus==META_SUCCESS);

	/* go forward, try to find the assignment of the current */
	while (!XI64GE(&candidateForPrevDesc.origAssignPacket,&currentAssignPacket))
	{
		metaStatus = getNextCachedAssign(	pPlayContext,
											pMasterContext,
											variableHandle,
											candidateForPrevDesc.varDLink.next,
											candidateForPrevDesc.assignPacket,
											NULL,
											&assignmentDesc);

		if ((metaStatus == META_FAIL_DATA_NOT_IN_BUFFER) || (metaStatus == META_WARN_AFTER_END))
		{
			/* there is no more data, assuming that the data that we have at candidateForPrevDesc is the requested data.
				i.e. assuming that there is no unaccessible data beetwen currentAssignPacket and candidateForPrevDesc */
			metaStatus = META_SUCCESS;
			break;
		}
		if (metaStatus == META_SUCCESS)
		{
			candidateForPrevDesc = assignmentDesc;
		}
		else
		{
			META_GO_ERROR_3(metaStatus==META_SUCCESS,
							"getNextCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
							variableHandle,
							MetaUtlXi64ToHex(candidateForPrevDesc.origAssignPacket, hex64Buffer),
							playConHandle);
		}
	}

	/* go backward, find the first asssignment that is smaller than the requested packet */
	while (XI64GE(&candidateForPrevDesc.origAssignPacket, &currentAssignPacket))
	{
		metaStatus = getPrevCachedAssign(pPlayContext, pMasterContext, &candidateForPrevDesc, &assignmentDesc);
		if ((metaStatus == META_FAIL_DATA_NOT_IN_BUFFER) || (metaStatus == META_WARN_BEFORE_BEGIN))
		{
			META_PRINT_DEBUG_5("can't find in the buffer the assignment (var=%u), at packet=%s, playConHandle=%u, status=%s [%d]",
								variableHandle,
								MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer),
								playConHandle,
								MetaUtlStatusToString(metaStatus),
								metaStatus);
			META_GO_IMMEDIATE();
		}
		if (metaStatus == META_SUCCESS)
		{
			candidateForPrevDesc = assignmentDesc;
		}
		else
		{
			META_GO_ERROR_3(metaStatus==META_SUCCESS,
							"getPrevCachedAssign failed. (var=%u), at packet=%s, playConHandle=%u",
							variableHandle,
							MetaUtlXi64ToHex(candidateForPrevDesc.origAssignPacket, hex64Buffer),
							playConHandle);
		}
	}

	META_GO(metaStatus == META_SUCCESS);

	META_GO_SET_ERROR_4(XI64GR(&currentAssignPacket, &candidateForPrevDesc.origAssignPacket),
						metaStatus, META_FAIL_DATA_NOT_IN_BUFFER,
						"failed to find the prev (var=%u, playConHandle=%u). candidate packet=%s, requested packet=%s ",
						variableHandle,
						playConHandle,
						MetaUtlXi64ToHex(candidateForPrevDesc.origAssignPacket, hex64Buffer),
						MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer1));

	/* find the requested assignment, get the data and exit */
	metaStatus = getValueByAssignDesc(
							pPlayContext,
							&playConInfo,
							&candidateForPrevDesc,
							*pValueLength,
							XFALSE, /* don't read from disk */
							pValueBuffer,
							pValueLength);

	META_GO_ERROR_3(metaStatus==META_SUCCESS,
					"getValueByAssignDesc failed. (var=%u), at packet=%s, playConHandle=%u",
					variableHandle,
					MetaUtlXi64ToHex(candidateForPrevDesc.origAssignPacket, hex64Buffer),
					playConHandle);

	*pPrevAssignPacket = candidateForPrevDesc.origAssignPacket;
META_EXIT_POINT:

	if (bSemAcquired == XTRUE)
	{
		tmpStatus = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);
		if ((metaStatus == META_SUCCESS) && (tmpStatus != META_SUCCESS))
		{
			metaStatus = tmpStatus;
		}
	}

	return metaStatus;
}
#endif

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaContextFirstAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT	   *pAssignHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	*pAssignHandle = pMasterContext->assignListHead.next;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaContextNextAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pNextAssignHandle = assignDesc.contextDLink.next;
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaContextPreviousAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pPrevAssignHandle = assignDesc.contextDLink.prev;
	return(META_SUCCESS);
}
#endif

/*===========================================================================*/
#ifdef META_AD_SMART
META_STATUS MetaVarGetBufferAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_VALUE_LENGTH		bufferLength,
									 XBOOL					bReadFromDiskAllowed,
									 void				   *pValueBuffer,
									 META_VALUE_LENGTH	   *pValueLength,
									 META_PACKET_NUM	   *pPositionByPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetBufferAssign");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	ASSIGNMENT_DESC			assignDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	XBOOL					acquiredSem;

	acquiredSem = XFALSE;

	/* Get the Play Context Info */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* Get the Master Context and acquiring the semaphore */
	status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	acquiredSem = XTRUE;

	status = getValueByAssignHandle(playConHandle,
							&playConInfo,
							pMasterContext,
							assignHandle,
							bufferLength,
							bReadFromDiskAllowed,
							&assignDesc,
							pValueBuffer,
							pValueLength);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	*pPositionByPacket = assignDesc.origAssignPacket;

META_EXIT_POINT:
	if (acquiredSem == XTRUE)
	{
		status = releaseContext(playConInfo.masterConHandle, status, XTRUE);
	}

	return (status);
}
#endif

/*===========================================================================*/
META_STATUS MetaGetAssignValue	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 void					*pValueBuffer,
								 META_VALUE_LENGTH		*pValueLength)
{
	META_DEBUG_DEFINE_FUNC("MetaGetAssignValue");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	status = getValueByAssignHandle(	playConHandle,
										&playConInfo,
										pMasterContext,
										assignHandle,
										bufferLength,
										XTRUE /* Read From Disk */,
										NULL,
										pValueBuffer,
										pValueLength);
	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_3("getValueByAssignHandle failed to get assignment value [assign handle = %lu] status=%s [%u]",
							assignHandle,
							MetaUtlStatusToString(status),
							status);
	}

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaGetAssignValueLength	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_VALUE_LENGTH	   *pValueLength)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	ASSIGNMENT_DESC			assignDesc;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	if ((status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
	}

	*pValueLength = assignDesc.valueLength;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaGetAssignTime	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_TIME			   *pAssignTime)
{
	META_STATUS				status;
	META_PACKET_NUM			packetNumber;

	if ((status = MetaGetAssignPacket(playConHandle, assignHandle, &packetNumber)) != META_SUCCESS)
	{
		return(status);
	}
	status = MetaIndexGetTime(playConHandle, packetNumber, pAssignTime);

	if ( (status != META_SUCCESS)
		&& (status != META_WARN_AFTER_END)
		&& (status != META_WARN_BEFORE_BEGIN))
	{
		return(status);
	}

	return(META_SUCCESS);
}

/*===========================================================================*/
META_STATUS MetaGetAssignPacket	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_PACKET_NUM	   *pAssignPacket)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pAssignPacket = assignDesc.origAssignPacket;
	return(META_SUCCESS);
}

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaGetAssignVariable	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_VARIABLE		   *pVariableHandle)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pVariableHandle = assignDesc.variableHandle;
	return(META_SUCCESS);
}
#endif


/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaGetAssignInfo		(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_FILE_OFF		   *pAssignOffset,
									 XUSHORT			   *pAssignLength)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pAssignOffset = assignDesc.valueOff;
	*pAssignLength = assignDesc.valueLength;

	return(META_SUCCESS);
}
#endif


/*===========================================================================*/
META_STATUS MetaVarGetPlayPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM	   *pPacketNumber)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	PLAY_CONTEXT_INFO	    playConInfo;

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/* Get the Play Context, returning failure on error. aquire master semaphore */
	if ((status = getPlayContext(playConHandle, playConInfo.masterConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(status);
	}

	*pPacketNumber = pPlayContext->currentPacket;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}

/*===========================================================================*/
#ifdef META_XDAT
META_STATUS MetaGetAssignByIndex	(META_CONTEXT		playConHandle,
									 XULONG				assignIndex,
									 META_ASSIGNMENT   *pAssignHandle)
{

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;

	*pAssignHandle = META_NULL_HANDLE;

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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}


	if (assignIndex > (pMasterContext->numAssigns - pMasterContext->firstAssign))
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
	}

	*pAssignHandle = pMasterContext->firstAssign + assignIndex;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE));
}
#endif


/*===========================================================================*/
META_STATUS MetaVarSetPlayPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		packetNumber)
{

	return(setCurrentPosition(playConHandle, packetNumber));
}

/*===========================================================================*/
META_STATUS MetaVarDeleteFiles(META_FILE_DIR    directoryHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarDeleteFiles");

	META_STATUS    status;
	META_STATUS    assignStatus;
	META_STATUS    valStatus;

	status = META_SUCCESS;

	assignStatus = MetaBufDeleteBufferByDir(directoryHandle,
											META_ASSIGNMENTS_FILE);

	if(assignStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
					  "Error in MetaVarDeleteFiles(dir=%s): "
					  "MetaBufDeleteBufferByDir(META_ASSIGNMENTS_FILE) "
					  "returned status=%d",
					  (char*)directoryHandle,
					  assignStatus);

		status = assignStatus;
	}

	valStatus = MetaBufDeleteBufferByDir(directoryHandle,
										 META_VALUES_FILE);

	if(valStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2(
					  "Error in MetaVarDeleteFiles(dir=%s): "
					  "MetaBufDeleteBufferByDir(META_VALUES_FILE) "
					  "returned status=%d",
					  (char*)directoryHandle,
					  valStatus);

		status = valStatus;
	}

	return(status);
}

/*===========================================================================*/
META_STATUS MetaVarUpdateCurrentPos	(META_CONTEXT			playConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarUpdateCurrentPos");

	META_STATUS				metaStatus;
	ASSIGNMENT_DESC			assignDesc;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;


	/*
	  Get the Play Context Info
	 */
	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	/*
	  Get the Master Context
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	}

	/*
	  Get the Play Context
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	}

    /* Stephane: add prints for testing */
    if (metaStatus == META_SUCCESS)
    {
        META_PRINT_DEBUG_3( "playCon=0x%lx, currentPos.next=%lu, currentPos.prev=%lu",
				  playConHandle,
                  pPlayContext->currentPos.next,
				  pPlayContext->currentPos.prev);
    }

	/*
		if next is null because it is out of the segment, update it to the
		real next
	*/
	if (metaStatus == META_SUCCESS)
	{
		if (pPlayContext->currentPos.next == META_NULL_HANDLE)
		{

            META_PRINT_DEBUG_2( "playCon=0x%lx, calls getAssignDesc with currentPos.prev=%lu",
				  playConHandle,
                  pPlayContext->currentPos.prev);

			metaStatus = getAssignDesc(pPlayContext,
										pMasterContext,
										pPlayContext->currentPos.prev,
										&assignDesc);

			if (metaStatus == META_SUCCESS)
			{
				pPlayContext->currentPos.next = assignDesc.contextDLink.next;
			}
		}
	}

	/*
		if prev is null because it is out of the segment, update it to the
		real prev
	*/
	if (metaStatus == META_SUCCESS)
	{
		if (pPlayContext->currentPos.prev == META_NULL_HANDLE)
		{
            META_PRINT_DEBUG_2( "playCon=0x%lx, calls getAssignDesc with currentPos.next=%lu",
				  playConHandle,
                  pPlayContext->currentPos.next);

			metaStatus = getAssignDesc(pPlayContext,
										pMasterContext,
										pPlayContext->currentPos.next,
										&assignDesc);

			if (metaStatus == META_SUCCESS)
			{
				pPlayContext->currentPos.prev = assignDesc.contextDLink.prev;
			}
		}
	}

	return(releaseContext(playConInfo.masterConHandle, metaStatus, XTRUE));
}

/*===========================================================================*/
META_STATUS MetaVarUpdateAppendPacketOffset	(META_CONTEXT		masterConHandle,
									 		 META_PACKET_NUM    LastPktBeforePadding,
									 		 META_PACKET_NUM    LastPktAfterPadding)

{
	META_DEBUG_DEFINE_FUNC("MetaVarUpdateAppendPacketOffset");

	META_STATUS 			status;
	VAR_MASTER_CONTEXT		*pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	status				= META_SUCCESS;

	status = getMasterContextAndSem(masterConHandle, &pMasterContext);
	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_2  (
						"MetaVarUpdateAppendPacketOffset failed to getMasterContextAndSem"
						" for Con 0x%lx, status = %d",
						masterConHandle,
						status);
	}

	if (status == META_SUCCESS)
	{

		if (pMasterContext->bPacketsAlreadyAdded == XTRUE)
		{
			META_PRINT_WARN_0  ("MetaVarUpdateAppendPacketOffset: "
				"bPacketsAlreadyAdded is XTRUE - NOT ADDING MORE PACKETS");
		}
		else
		{
			/*
				LastPktBeforePadding will be used later for storing assignments at
				packet 0, otherwise LastPktAfterPadding is used.
			*/
			XI64Set(&(pMasterContext->appPacketOff), &LastPktAfterPadding);
			XI64Set(&(pMasterContext->pktBeforePadding), &LastPktBeforePadding);
			META_PRINT_DEBUG_3  (
				"MetaVarUpdateAppendPacketOffset Con 0x%lx - updated appPacket offset to %s,"
				" and pktBeforePadding offset to %s",
				masterConHandle,
				MetaUtlXi64ToHex(pMasterContext->appPacketOff, hex64Buffer),
				MetaUtlXi64ToHex(pMasterContext->pktBeforePadding, hex64Buffer2));

			pMasterContext->bPacketsAlreadyAdded = XTRUE;
		}

		status = releaseContext(masterConHandle, status, XTRUE);
	}

	return(status);
}

/*===========================================================================*/
META_STATUS	MetaVarGetAppendPacketOffset(
							META_CONTEXT		masterConHandle,
							META_PACKET_NUM		*pLastPktBeforePadding,
							META_PACKET_NUM		*pLastPktAfterPadding)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetAppendPacketOffset");

	META_STATUS 			metaStatus;
	VAR_MASTER_CONTEXT		*pMasterContext;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_2  (
						"MetaVarGetAppendPacketOffset failed to getMasterContextAndSem"
						" for Con 0x%lx, metaStatus = %d",
						masterConHandle,
						metaStatus);
	}

	if (metaStatus == META_SUCCESS)
	{
		XI64Set(pLastPktBeforePadding, &(pMasterContext->pktBeforePadding));
		XI64Set(pLastPktAfterPadding, &(pMasterContext->appPacketOff));

		META_PRINT_DEBUG_3  (
				"MetaVarGetAppendPacketOffset Con 0x%lx - pLastPktBeforePadding = %s,"
				" and pLastPktAfterPadding = %s",
				masterConHandle,
				MetaUtlXi64ToHex(*pLastPktBeforePadding, hex64Buffer),
				MetaUtlXi64ToHex(*pLastPktAfterPadding, hex64Buffer2));

		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaVarGetAbsolutePktAndTime(
							META_PACKET_NUM		*pRequestedPktNumber,
							META_TIME			*pRequestedTime, /* using "time" might cause compiler warnings */
							META_PACKET_NUM 	*pLastPktBeforePadding,
							META_TIME		 	*pLastTimeBeforePadding,
							META_PACKET_NUM 	*pFirstPktAfterPadding,
							META_TIME 			*pFirstTimeAfterPadding,
							META_PACKET_NUM 	*pAbsolutePacketNumber,
							META_TIME 			*pAbsoluteTime)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGetAbsolutePktAndTime");

	META_STATUS				status;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_HEX64				hex64Buffer5;
	META_HEX64				hex64Buffer6;
	META_HEX64				hex64Buffer7;
	META_HEX64				hex64Buffer8;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	UNUSED_ARGUMENT(hex64Buffer5);
	UNUSED_ARGUMENT(hex64Buffer6);
	UNUSED_ARGUMENT(hex64Buffer7);
	UNUSED_ARGUMENT(hex64Buffer8);
#endif

	status = META_SUCCESS;

	if (	(pRequestedPktNumber == NULL)
		&&	(pRequestedTime == NULL)
		)
	{
		META_PRINT_WARN_0  (
			"pRequestedPktNumber and pRequestedTime are both NULL, "
			"cannot calculate absolute packet and time");
		status = META_FAILURE;
	}

	/*
 		If pAbsolutePacketNumber is not NULL, then all of pRequestedPktNumber,
 		pLastPktBeforePadding, and pFirstPktAfterPadding must be non-NULL.
 		If pAbsoluteTime is not NULL, then all of pRequestedTime,
 		pLastTimeBeforePadding, and pFirstTimeAfterPadding must be non-NULL.
 	*/
	if (status == META_SUCCESS)
	{
		if(pAbsolutePacketNumber != NULL)
		{
			if (pRequestedPktNumber == NULL)
			{
				META_PRINT_WARN_0  (
					"pRequestedPktNumber is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
			if (pLastPktBeforePadding == NULL)
			{
				META_PRINT_WARN_0  (
					"pLastPktBeforePadding is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
			if (pFirstPktAfterPadding == NULL)
			{
				META_PRINT_WARN_0  (
					"pFirstPktAfterPadding is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
		}
		if(pAbsoluteTime != NULL)
		{
			if (pRequestedTime == NULL)
			{
				META_PRINT_WARN_0  (
					"pRequestedTime is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
			if (pLastTimeBeforePadding == NULL)
			{
				META_PRINT_WARN_0  (
					"pLastTimeBeforePadding is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
			if (pFirstTimeAfterPadding == NULL)
			{
				META_PRINT_WARN_0  (
					"pFirstTimeAfterPadding is NULL, "
					"cannot calculate absolute packet");
				status = META_FAILURE;
			}
		}
	}

	/*
		Print input parameters.  We don't print them all at the end with
		the output parameters as the same pointer may be passed for
		both an input and output parameter, so we want to print the
		input one before the value is changed.
	*/
	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_6  (
			"*pRequestedPktNumber = %s, *pRequestedTime = %s, *pLastPktBeforePadding = %s, *pLastTimeBeforePadding = %s "
			"*pFirstPktAfterPadding = %s, *pFirstTimeAfterPadding = %s",
			(pRequestedPktNumber == NULL)?"NULL":MetaUtlXi64ToHex(*pRequestedPktNumber, hex64Buffer),
			(pRequestedTime == NULL)?"NULL":MetaUtlXi64ToHex(*pRequestedTime, hex64Buffer2),
			(pLastPktBeforePadding == NULL)?"NULL":MetaUtlXi64ToHex(*pLastPktBeforePadding, hex64Buffer3),
			(pLastTimeBeforePadding == NULL)?"NULL":MetaUtlXi64ToHex(*pLastTimeBeforePadding, hex64Buffer4),
			(pFirstPktAfterPadding == NULL)?"NULL":MetaUtlXi64ToHex(*pFirstPktAfterPadding, hex64Buffer5),
			(pFirstTimeAfterPadding == NULL)?"NULL":MetaUtlXi64ToHex(*pFirstTimeAfterPadding, hex64Buffer6));
	}
	if (status == META_SUCCESS)
	{
		if(pAbsolutePacketNumber != NULL)
		{
			if (!MetaUtlTestInvalidUI64(pRequestedPktNumber))
			{
				if(XI64Equal0(pRequestedPktNumber))
				{
					/*
					  The assignment packet number is 0
					  Therefore - use the packet number BEFORE the NULL padding.

					  vfile may start at the append point before the padding and thus
					  the assignment that should be stored at packet 0 of the append
					  must be stored at pktBeforePadding, such that they will be in
					  effect at vfile start.
					*/
					XI64Add(pAbsolutePacketNumber, pRequestedPktNumber, pLastPktBeforePadding);
				}
				else
				{
					/*
					  The assignment packet number is greater than 0
					  Therefore - use the packet number AFTER the NULL padding.
					*/
					XI64Add(pAbsolutePacketNumber, pRequestedPktNumber, pFirstPktAfterPadding);
				}
			}
			else
			{
				status = META_FAILURE;
				META_PRINT_WARN_0  (
					"pRequestedPktNumber is INVALID, cannot calculate absolute packet");
			}
		}
	}

	if (status == META_SUCCESS)
	{
		if(pAbsoluteTime != NULL)
		{
			if (!MetaUtlTestInvalidUI64(pRequestedTime))
			{
				if(XI64Equal0(pRequestedTime))
				{
					/*
					  The assignment time is 0
					  Therefore - use the time BEFORE the NULL padding.

					  vfile may start at the append point before the padding and thus
					  the assignment that should be stored at time 0 of the append
					  must be stored at timeBeforePadding, such that they will be in
					  effect at vfile start.
					*/
					XI64Add(pAbsoluteTime, pRequestedTime, pLastTimeBeforePadding);
				}
				else
				{
					/*
					  The assignment time is greater than 0
					  Therefore - use the time number AFTER the NULL padding.
					*/
					XI64Add(pAbsoluteTime, pRequestedTime, pFirstTimeAfterPadding);
				}
			}
			else
			{
				status = META_FAILURE;
				META_PRINT_WARN_0  (
					"pRequestedTime is INVALID, cannot calculate absolute time");
			}
		}
	}

	if (status == META_SUCCESS)
	{
		META_PRINT_DEBUG_2  (
			"*pAbsolutePacketNumber = %s, *pAbsoluteTime = %s",
			(pAbsolutePacketNumber == NULL)?"NULL":MetaUtlXi64ToHex(*pAbsolutePacketNumber, hex64Buffer7),
			(pAbsoluteTime == NULL)?"NULL":MetaUtlXi64ToHex(*pAbsoluteTime, hex64Buffer8));
	}

	return (status);
}


/*===========================================================================*/
META_STATUS MetaVarConvertAssignToFileOffset(META_CONTEXT     masterConHandle,
											 XBOOL			  bShouldAcquireSem,
											 META_ASSIGNMENT  assignHandle,
											 META_FILE_OFF   *pFileOffsetStart,
											 META_FILE_OFF   *pFileOffsetEnd)
{
	META_STATUS             status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	XI64                    entryMsbLen64;
	XI64                    assignEntry64;
	XI64                    endOffset;
	META_CONTEXT_OFF		contextOff;

	status = META_SUCCESS;
	XI64SetLong(&endOffset, 0, 0);

	if (bShouldAcquireSem == XTRUE)
	{
		status = getMasterContextAndSem(masterConHandle, &pMasterContext);
	}
	else
	{
		/* Get the Context ***without*** acquiring the semaphore */
		status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff);

		if (status == META_SUCCESS)
		{
			pMasterContext = &VariablesMasterContext[contextOff];
		}
	}

	if (status == META_SUCCESS)
	{
		/*
		  The end offset calculation is INCLUSSIVE:
		  start offset = the first byte of this index entry
		  end offset   = the first byte of the NEXT index entry

		  end = entry_index * entry_len - 1
		  start = end - entry_len
		*/
		XI64SetLong(&entryMsbLen64, 0, pMasterContext->assignMsbLen);
		XI64SetLong(&assignEntry64, 0, assignHandle);
		XI64Mul(&endOffset, &entryMsbLen64, &assignEntry64);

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

/*========================================================================*/
META_STATUS MetaVarTruncatePreGcHandling(META_CONTEXT		masterConHandle,
										 META_PACKET_NUM	truncatePoint,
										 XBOOL				*pBGcNeeded )
{
	META_DEBUG_DEFINE_FUNC("MetaVarTruncatePreGcHandling");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	VAR_MASTER_CONTEXT		*pMasterContext;
	META_MIT_ASSIGN_MBLOCK	assignMblock;
	XBOOL					bSemaphoreAcquired;
	unsigned int			mblockToDelete;
	META_FILE_OFF			startGcAssignOffset;
	META_FILE_OFF			startGcValOffset;


	bSemaphoreAcquired = XFALSE;
	mblockToDelete = 0;

	metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaVarTruncatePreGcHandling: getMasterContext status=%d, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);

	}
	else
	{
		bSemaphoreAcquired = XTRUE;
		metaStatus = MetaMitGetLastAssignMblockByMaster(masterConHandle,
			META_MIT_ATTRIBUTE_UNDEFINED,
			META_MIT_ATTRIBUTE_WAS_GCED,
			&assignMblock);

		if(META_SUCCESS == metaStatus)
		{
			/*
				if truncatePoint < refresh Packet the truncate is not in the
				last Mblock so GC needed, if the truncate point is 0 no need to GC
				since the mit is inclusive and the truncate throws the truncate packet
				the second condition is GE and inc case of 0 we are not doing GC
			*/
			if (	(!XI64Equal0(&truncatePoint))
				&&	(XI64GE(&(assignMblock.refreshPacketNum), &truncatePoint))
				)
			{
				/*
					PFR support - GC is needed only in case that the descriptor is updated to
					point to the new mblock
				 */
				if (pMasterContext->assignListHead.prev < assignMblock.firstAssign)
				{
					*pBGcNeeded = XFALSE;
					/* no need to do GC but we do want to delete the file*/
					mblockToDelete = assignMblock.mblockNum;
					startGcAssignOffset = assignMblock.firstAssignFileOff;
					startGcValOffset = assignMblock.firstValFileOff;

					/*
						we are about to delete the last mblock as part of PFR support.
						since the descriptor is point to the previous mbloc(can happen
						only after PFR).
						before that we need to update the play buffers to so this
						mblock will not be open.
						the packet number can be invalid since the "playPosition"
						is always before the mblock we are about to delete since
						it is at the end of the shrec
					*/
					metaStatus = MetaMitSetAssignMblockRangeAttributes(
											masterConHandle,
											mblockToDelete,
											mblockToDelete,
											META_MIT_ATTRIBUTE_WAS_GCED);
					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_3(
							"MetaVarTruncatePreGcHandling:"
							" MetaMitSetAssignMblockRangeAttributes"
							" status=%s, masterConHandle=0x%lx, mblockToDelete=%u",
							MetaUtlStatusToString(metaStatus),
							masterConHandle,
							mblockToDelete);
					}
					else
					{
						/*
							move playback buffers from the last mblock so we could
							delete it
						*/
						metaStatus = updatePlayContextBeforeGc(masterConHandle,
															   mblockToDelete,
															   mblockToDelete,
															   startGcAssignOffset,
															   Invalid64,
															   startGcValOffset,
															   Invalid64,
															   Invalid64,
															   Invalid64);
					}


				}
				else
				{
					*pBGcNeeded = XTRUE;
					mblockToDelete = assignMblock.mblockNum+1;
				}

			}
			else
			{
				*pBGcNeeded = XFALSE;
				mblockToDelete = assignMblock.mblockNum+1;
			}

			if (0 != mblockToDelete)
			{

				/*
				support PFR try to delete the last MBLOCK+1
				*/
				metaStatus = MetaBufDeleteGcFiles(masterConHandle,
												  META_ASSIGNMENTS_FILE,
												  mblockToDelete,
												  mblockToDelete);

				tempStatus = MetaBufDeleteGcFiles(masterConHandle,
												  META_VALUES_FILE,
												  mblockToDelete,
												  mblockToDelete);

				if (	(META_SUCCESS == metaStatus)
					&&	(mblockToDelete == assignMblock.mblockNum)
					)
				{
					/*
						remove the last mblock entry that we just delete from the
						MIT
					 */
					metaStatus = MetaMitAssignTruncateFromMblock(
						masterConHandle,
						(META_MBLOCK_NUM)(mblockToDelete));

					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_3(
							"MetaVarTruncatePreGcHandling:"
							" MetaMitAssignTruncateFromMblock status=%s,"
							" masterConHandle=0x%lx, mblockToDelete=%u",
							MetaUtlStatusToString(metaStatus),
							masterConHandle,
							mblockToDelete);
					}
					else
					{
						/*
							now set the end of the new last mblock to be invalid
							before opening current file again so the nextWriteStart
							will be calculate based on the file length
						*/
						metaStatus = setMblockPropertiesForAppend (pMasterContext);
					}
					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_2(
							"MetaVarTruncatePreGcHandling:"
							" setMblockPropertiesForAppend status=%s,"
							" masterConHandle=0x%lx",
							MetaUtlStatusToString(metaStatus),
							masterConHandle);
					}
					else
					{
						metaStatus = MetaBufUpdateMstrFilesAfterGcEndFile(
															masterConHandle,
															META_ASSIGNMENTS_FILE);
					}
					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_2(
							"MetaVarGc: MetaBufUpdateMstrFilesAfterGcEndFile"
							" Assignments status=%s, masterConHandle=0x%lx",
							MetaUtlStatusToString(metaStatus),
							masterConHandle);
					}
					else
					{
						metaStatus = MetaBufUpdateMstrFilesAfterGcEndFile(
															masterConHandle,
															META_VALUES_FILE);
						if (META_SUCCESS != metaStatus)
						{
							META_PRINT_ERROR_2(
								"MetaVarGc: MetaBufUpdateMstrFilesAfterGcEndFile"
								" Values status=%s, masterConHandle=0x%lx",
								MetaUtlStatusToString(metaStatus),
								masterConHandle);
						}
					}
				}

				if (META_SUCCESS == metaStatus)
				{
					metaStatus = tempStatus;
				}
			}
		}
	}

	if (XTRUE == bSemaphoreAcquired)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}


	return(metaStatus);

}

/*========================================================================*/
META_STATUS	MetaVarAllocateGcResources(META_CONTEXT	masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarAllocateGcResources");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_CONTEXT		*pPlayContext;
	XBOOL					bSemaphoreAcquired;
	MASTER_CONTEXT_INFO		masterConInfo;
	STB_RECORD_PARAMS const *pStbStdRecordParams;

	META_PRINT_DEBUG_1(
		"MetaVarAllocateGcResources: masterConHandle=0x%lx",
		masterConHandle);

	metaStatus = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_RECORD_PARAMS,(void**)&pStbStdRecordParams);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("MetaParGetParameter failed");
	}

	bSemaphoreAcquired = XFALSE;
	tempStatus = META_SUCCESS;


	if (META_SUCCESS == metaStatus)
	{
		metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarAllocateGcResources: getMasterContextAndSem status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);

		}
	}

	if (META_SUCCESS == metaStatus)
	{
		bSemaphoreAcquired = XTRUE;

		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
			XFALSE,
			&masterConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarAllocateGcResources: MetaUtlGetMasterContextInfo status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);
		}
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarAllocateGcResources: getPlayContext status=%d, playConHandle=0x%lx",
				metaStatus,
				masterConInfo.playConHandle);
		}
	}

	if (META_SUCCESS == metaStatus)
	{
		/* 	Gc resources are allocated as shared memory, since it can be related to each of the recording,
			since it can be triggered by the truncate that called during the free.
			The allocation size in size of numVars in order to avoid fregmantation */
		metaStatus = META_MEM_ALLOC(	(pStbStdRecordParams->maxVars * pMasterContext->assignMsbLen),
										META_NULL_HANDLE, /*shared memory*/
										(void **)(&pMasterContext->aGcAssignBuffer));

	    if (META_SUCCESS == metaStatus)
	    {
			pMasterContext->bGcBufferAllocated = XTRUE;
	    }
		else
		{
			META_PRINT_ERROR_2(
						   "MetaVarAllocateGcResources : META_MEM_ALLOC(masterCon=0x%lx) failed status=%d!",
							masterConHandle,
							metaStatus);

			pMasterContext->bGcBufferAllocated = XFALSE;
		}

	}

	if (XTRUE == bSemaphoreAcquired)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}

	return(metaStatus);
}


/*========================================================================*/
META_STATUS	MetaVarFreeGcResources(META_CONTEXT	masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarFreeGcResources");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	VAR_MASTER_CONTEXT		*pMasterContext;
	VAR_PLAY_CONTEXT		*pPlayContext;
	MASTER_CONTEXT_INFO		masterConInfo;
	XBOOL					bSemaphoreAcquired;

	META_PRINT_DEBUG_1(
		"meta_ind MetaVarFreeGcResources: masterConHandle=0x%lx",
		masterConHandle);

	bSemaphoreAcquired = XFALSE;
	tempStatus = META_SUCCESS;

	metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaVarFreeGcResources: getMasterContextAndSem status=%d, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);

	}
	else
	{
		bSemaphoreAcquired = XTRUE;

		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarFreeGcResources: MetaUtlGetMasterContextInfo status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);

		}
		else
		{
			if(XTRUE == pMasterContext->bGcBufferAllocated)
			{
				tempStatus = META_MEM_FREE(META_NULL_HANDLE, /*shared memory*/
					(void **)(&pMasterContext->aGcAssignBuffer));

				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_FATAL_2(
						"MetaVarFreeGcResources: META_MEM_FREE status=%d, masterConHandle=0x%lx",
						tempStatus,
						masterConHandle);

				}
			}
		}
	}
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle, META_NULL_HANDLE, &pPlayContext);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarFreeGcResources: getPlayContext status=%d, playConHandle=0x%lx",
				metaStatus,
				masterConInfo.playConHandle);

		}
	}

	if (	(META_SUCCESS != tempStatus)
		&&	(META_SUCCESS == metaStatus))
	{
		metaStatus = tempStatus;
	}

	if (XTRUE == bSemaphoreAcquired)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}


	return(metaStatus);
}

/*=========================================================================*/
META_STATUS MetaVarGc	(META_CONTEXT		masterConHandle,
						 META_PACKET_NUM	gcStartPacket,
						 META_PACKET_NUM	gcEndPacket)
{
	META_DEBUG_DEFINE_FUNC("MetaVarGc");

	META_STATUS					metaStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	MASTER_CONTEXT_INFO			masterConInfo;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	META_MIT_ASSIGN_MBLOCK		firstMblockToGc;
	META_MIT_ASSIGN_MBLOCK		firstMblockAfterGc;
	META_MBLOCK_NUM				startHoleMblockNum;
	META_MBLOCK_NUM				endHoleMblockNum;
	META_PACKET_NUM				lastRecordedPacket;
	XBOOL						bSemaphoreAcquired;
	XBOOL						bFileStartGced;
	XBOOL						bFileEndGced;
	XBOOL						bDidGc;
	XBOOL						bHandlingDone;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	startHoleMblockNum = META_INVALID_MBLOCK_NUM;
	endHoleMblockNum = META_INVALID_MBLOCK_NUM;

	META_PRINT_DEBUG_3(
		"MetaVarGc: masterConHandle=0x%lx, gcStartPacket=%s, gcEndPacket=%s",
		masterConHandle,
		MetaUtlXi64ToHex(gcStartPacket, hex64Buffer),
		MetaUtlXi64ToHex(gcEndPacket, hex64Buffer2));

	bSemaphoreAcquired = XFALSE;
	bFileStartGced = XFALSE;
	bFileEndGced = XFALSE;
	bDidGc		 = XFALSE;
	bHandlingDone = XFALSE;



	/*get the last entry from meta_ind to know if the GC is at the end of the shrec
	it acquires semaphore so call it before getMasterContextAndSem
	*/
	metaStatus = MetaIndexGetLastRecordedPacketAndTimeByMaster(masterConHandle,
		&lastRecordedPacket,
		NULL);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaVarGc: MetaIndexGetLastRecordedPacketAndTimeByMaster status=%d, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);

	}
	else
	{
		metaStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarGc: getMasterContextAndSem status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);

		}
	}

	if (metaStatus == META_SUCCESS)
	{
		bSemaphoreAcquired = XTRUE;
		metaStatus = MetaUtlGetMasterContextInfo(masterConHandle,
			XFALSE,
			&masterConInfo);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarGc: MetaUtlGetMasterContextInfo status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);

		}

	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle,
			META_NULL_HANDLE,
			&pPlayContext);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaVarGc: getPlayContext status=%d, masterConHandle=0x%lx, playConHandle=0x%lx",
				metaStatus,
				masterConHandle,
				masterConInfo.playConHandle);

		}
	}


	/*check if we are doing GC at beginning or end of shrec */
	if (XI64Equal0(&gcStartPacket))
	{
		bFileStartGced = XTRUE;
	}
	if (XI64GR(&gcEndPacket, &lastRecordedPacket))
	{
		bFileEndGced = XTRUE;
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = getFirstNotGcedGcMblock(masterConInfo.playConHandle,
			gcStartPacket,
			&firstMblockToGc);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarGc: getFirstNotGcedGcMblock status=%d, playConHandle=0x%lx",
				metaStatus,
				masterConInfo.playConHandle);

		}
		else if (META_INVALID_MBLOCK_NUM == firstMblockToGc.mblockNum)
		{
			bHandlingDone = XTRUE;

			META_PRINT_DEBUG_2(
				"MetaVarGc: getFirstNotGcedGcMblock status=%d,"
				" playConHandle=0x%lx, mblockNum=META_INVALID_MBLOCK_NUM",
				metaStatus,
				masterConInfo.playConHandle);

		}
		else
		{
			startHoleMblockNum = firstMblockToGc.mblockNum;
		}
	}


	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == bHandlingDone)
	   )
	{
		metaStatus = getFirstMblockAfterGcHole(masterConInfo.playConHandle,
			gcEndPacket,
			&firstMblockAfterGc);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaVarGc: getFirstMblockAfterGcHole status=%d, playConHandle=0x%lx, gcEndPacket=%s",
				metaStatus,
				masterConInfo.playConHandle,
				MetaUtlXi64ToHex(gcEndPacket, hex64Buffer));

		}

	}
	/*
	  If we are GCing the end of the file, then firstMblockAfterGc.mblockNum will
	  really be the last mblock of the file, but we still want to do GC in that case.
	*/
	if ( 	(XFALSE == bHandlingDone)
		 &&	(firstMblockToGc.mblockNum >= firstMblockAfterGc.mblockNum)
		 && (XFALSE == bFileEndGced)
	   )
	{
		META_PRINT_DEBUG_3(
			"MetaVarGc: masterConHandle=0x%lx, firstMblockToGc.mblockNum=%u, firstMblockAfterGc.mblockNum=%u "
			"- Not doing GC",
			masterConHandle,
			firstMblockToGc.mblockNum,
			firstMblockAfterGc.mblockNum);

		bHandlingDone = XTRUE;
		bDidGc = XFALSE;

	}

	/*in case the GC is at the beginning of the file we need to update the
	var & Global LL head point to the first mblock after the GC hole.
	invalidate the refresh assignment at the first mblock after the GC hole prev's
	if the hole is all the file then we will invalidate the LL head & tail later*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == bHandlingDone)
		&&	(XTRUE == bFileStartGced)
		&&	(XFALSE == bFileEndGced)
		)
	{
		metaStatus = handleGcStartFile(pMasterContext, pPlayContext, &firstMblockAfterGc);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaVarGc: handleGcStartFile status=%d, masterConHandle=0x%lx, firstMblockAfterGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockAfterGc.mblockNum);
		}
		else
		{
			META_PRINT_DEBUG_3(
				"MetaVarGc: handleGcStartFile status=%d, masterConHandle=0x%lx, firstMblockAfterGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockAfterGc.mblockNum);
		}
		endHoleMblockNum = firstMblockAfterGc.mblockNum - 1U;

		bDidGc = XTRUE;
	}

	/*
	in case the GC is at the end of file update the global & var LL to point to the
	last mblock before the hole using the refresh point of the first
	mblock that not GCed already in the GC hole
	*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == bHandlingDone)
		&&	(XFALSE == bFileStartGced)
		&&	(XTRUE == bFileEndGced)
		)
	{
		metaStatus = handleGcEndFile(pMasterContext, pPlayContext, &firstMblockToGc);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"MetaVarGc: handleGcEndFile status=%d, masterConHandle=0x%lx, firstMblockToGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum);
		}
		else
		{
			META_PRINT_DEBUG_3(
				"MetaVarGc: handleGcEndFile status=%d, masterConHandle=0x%lx, firstMblockToGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum);
		}
		endHoleMblockNum = firstMblockAfterGc.mblockNum;

		bDidGc = XTRUE;
	}

	/*
	in case the hole is in the middle of the file we need to update the first mblock
	after the hole to point to the mblock before the hole using the refresh point of
	the first not GCed mblock in the GC hole
	*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == bHandlingDone)
		&&	(XFALSE == bFileStartGced)
		&&	(XFALSE == bFileEndGced)
		)
	{
		metaStatus = handleGcMiddleFile(pMasterContext, pPlayContext, &firstMblockToGc, &firstMblockAfterGc);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_4(
				"MetaVarGc: handleGcMiddleFile status=%d, masterConHandle=0x%lx,"
				"firstMblockToGc.mblockNum=%u, firstMblockAfterGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum,
				firstMblockAfterGc.mblockNum);
		}
		else
		{
			META_PRINT_DEBUG_4(
				"MetaVarGc: handleGcMiddleFile status=%d, masterConHandle=0x%lx,"
				"firstMblockToGc.mblockNum=%u, firstMblockAfterGc.mblockNum=%u",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum,
				firstMblockAfterGc.mblockNum);
		}

		bDidGc = XTRUE;

		endHoleMblockNum = firstMblockAfterGc.mblockNum - 1U;
	}

	/*if the GC hole contain all the shrec currently not supported don't do GC
	*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XFALSE == bHandlingDone)
		&&	(XTRUE == bFileStartGced)
		&&	(XTRUE == bFileEndGced)
		)
	{
		META_PRINT_WARN_1(
			"THE GC HOLE CONTAIN ALL THE SHREC - NOT SUPPORTED NOT DOING GC, masterconHandle=0x%lx",
			masterConHandle);
	}
	/* for PFR support do flush before mark the files in MIT as GC'ed*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XTRUE == bDidGc)
		)
	{
		metaStatus = MetaManFlushRecordSemAleradyAcquired(masterConHandle,
														  META_NUM_CONTEXT_FILES);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarGc: MetaManFlushRecordSemAleradyAcquired status=%d,"
				" masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);
		}

	}

	/* call to meta MIT to set the hole mblocks as GC'ed*/
	if (	(META_SUCCESS == metaStatus)
		&&	(XTRUE == bDidGc)
		)

	{
		/*
		  We first mark the mblocks as GCed in MIT table, and then call
		  updateVarContextBeforeGc, as it will call updatePlayFiles, and
		  we don't want it to open a file that we intend to GC
		*/
		metaStatus = MetaMitSetAssignMblockRangeAttributes(masterConHandle,
												startHoleMblockNum,
												endHoleMblockNum,
												META_MIT_ATTRIBUTE_WAS_GCED);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_5(
				"MetaVarGc: MetaMitSetAssignMblockRangeAttributes status=%d, masterConHandle=0x%lx,"
				"firstMblockToGc.mblockNum=%u, firstMblockAfterGc.mblockNum=%u, bFileEndGced=%d",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum,
				firstMblockAfterGc.mblockNum,
				bFileEndGced);
		}
		else
		{
			META_PRINT_DEBUG_5(
				"MetaVarGc: MetaMitSetAssignMblockRangeAttributes status=%d, masterConHandle=0x%lx,"
				"firstMblockToGc.mblockNum=%u, firstMblockAfterGc.mblockNum=%u, bFileEndGced=%d",
				metaStatus,
				masterConHandle,
				firstMblockToGc.mblockNum,
				firstMblockAfterGc.mblockNum,
				bFileEndGced);

			/*
				for PFR support do flush after mark the files in MIT as GC'ed and
				before delete
			*/
			if(META_SUCCESS == metaStatus)
			{
				metaStatus = MetaManFlushRecordSemAleradyAcquired(masterConHandle,
																META_NUM_CONTEXT_FILES);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_2(
						"MetaVarGc: MetaManFlushRecordSemAleradyAcquired status=%d,"
						" masterConHandle=0x%lx",
						metaStatus,
						masterConHandle);
				}

			}
		}

		if (META_SUCCESS == metaStatus)
		{
			metaStatus = updateVarContextBeforeGc(pMasterContext,
												  &firstMblockToGc,
												  &firstMblockAfterGc,
												  lastRecordedPacket,
												  bFileEndGced);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_4(
					"MetaVarGc: updateVarContextBeforeGc status=%d, masterConHandle=0x%lx, "
					"startHoleMblockNum=%u, endHoleMblockNum=%u",
					metaStatus,
					masterConHandle,
					startHoleMblockNum,
					endHoleMblockNum);
			}
			else
			{
				META_PRINT_DEBUG_4(
					"MetaVarGc: updateVarContextBeforeGc status=%d, masterConHandle=0x%lx,"
					"startHoleMblockNum=%u, endHoleMblockNum=%u",
					metaStatus,
					masterConHandle,
					startHoleMblockNum,
					endHoleMblockNum);
			}
		}
		if(META_SUCCESS == metaStatus)
		{
			metaStatus = MetaBufDeleteGcFiles(masterConHandle,
				META_ASSIGNMENTS_FILE,
				startHoleMblockNum,
				endHoleMblockNum);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_4(
					"MetaVarGc: MetaBufDeleteGcFiles ASSIGNMENTS status=%d, masterConHandle=0x%lx, "
					"firstMblockToGc.mblocNum=%u, endHoleMblockNum=%u",
					metaStatus,
					masterConHandle,
					startHoleMblockNum,
					endHoleMblockNum);
			}
		}

		if(META_SUCCESS == metaStatus)
		{
			metaStatus = MetaBufDeleteGcFiles(masterConHandle,
											  META_VALUES_FILE,
											  firstMblockToGc.mblockNum,
											  endHoleMblockNum);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_4(
					"MetaVarGc: MetaBufDeleteGcFiles VALUES status=%d, masterConHandle=0x%lx, "
					"firstMblockToGc.mblocNum=%u, endHoleMblockNum=%u",
					metaStatus,
					masterConHandle,
					startHoleMblockNum,
					endHoleMblockNum);
			}
		}
	}

	if (	(META_SUCCESS == metaStatus)
		&&	(XTRUE == bDidGc)
		&&	(XTRUE == bFileEndGced)
		)
	{
		metaStatus = MetaBufUpdateMstrFilesAfterGcEndFile(masterConHandle,
													  META_ASSIGNMENTS_FILE);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"MetaVarGc: MetaBufUpdateMstrFilesAfterGcEndFile Assignments status=%d, masterConHandle=0x%lx",
				metaStatus,
				masterConHandle);
		}
		else
		{
			metaStatus = MetaBufUpdateMstrFilesAfterGcEndFile(masterConHandle,
														  META_VALUES_FILE);
			if (META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
					"MetaVarGc: MetaBufUpdateMstrFilesAfterGcEndFile Values status=%d, masterConHandle=0x%lx",
					metaStatus,
					masterConHandle);
			}
		}
	}


	if (XTRUE == bSemaphoreAcquired)
	{
		metaStatus = releaseContext(masterConHandle, metaStatus, XTRUE);
	}

	return(metaStatus);
}
/*===========================================================================*/
META_STATUS MetaVarSetMblockPropertiesForAppend	(META_CONTEXT   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarSetMblockPropertiesForAppend");

	META_STATUS 					status;
	META_STATUS 					contextStatus;
	VAR_MASTER_CONTEXT				*pMasterContext;

	status = META_SUCCESS;

	contextStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);

	if (contextStatus == META_SUCCESS)
	{
		status = setMblockPropertiesForAppend (pMasterContext);
	}
	else
	{
		META_PRINT_ERROR_1( "MetaVarSetMblockPropertiesForAppend: "
			"failed to getMasterContextAndSem, masterConHandle: 0x%lx",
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

META_STATUS MetaVarUpdateLastEntryToLastMblock	(META_CONTEXT   masterConHandle)
{
	META_DEBUG_DEFINE_FUNC("MetaVarUpdateLastEntryToLastMblock");

	META_STATUS 					status;
	META_STATUS 					contextStatus;
	VAR_MASTER_CONTEXT				*pMasterContext;

	status = META_SUCCESS;
	contextStatus = getMasterContextAndSem(masterConHandle, &pMasterContext);

	if (contextStatus == META_SUCCESS)
	{
		status = updateLastEntryToLastMblock (pMasterContext);
	}
	else
	{
		META_PRINT_ERROR_1( "MetaVarUpdateLastEntryToLastMblock: "
			"failed to getMasterContextAndSem, masterConHandle: 0x%lx",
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


/******************** LOCAL FUNCTIONS *****************************************/

#ifdef META_AD_SMART
/******************************************************************************
 *
 * notifyChangedBuffer -- notify of change in buffer window
 *
 * This function is called from meta_buf if meta_var registered a callback
 * and in turn calls the notification function for a change in buffer (at msm_indexer).
 * meta_buf calls this function for any change at assignment or value buffer.
 * this function notify msm_indexer only if new assignment (and its value) become buffered.
 * only data (according to packet number) that was add to the buffer (at the buffer begin
 * and/or at the buffer end) will case this function to notify about buffer changed.
 *
 * INPUTS
 *		contextHandle		Context handle of playback context
 *		contextBuffer		type of buffer (unused)
 *
 ******************************************************************************/
static void notifyChangedBuffer	(META_CONTEXT	   			playConHandle,
								 META_CONTEXT_FILE	  		contextBuffer)
{
	META_DEBUG_DEFINE_FUNC("notifyChangedBuffer");

	META_STATUS				status;
	VAR_PLAY_CONTEXT		*pPlayContext;
	VAR_MASTER_CONTEXT		*pMasterContext;
	META_VARIABLE			variableHandleIterator;
	ASSIGNMENT_DESC	   		tmpAssignDesc;
	ASSIGNMENT_DESC	   		firstAssignDesc;
	ASSIGNMENT_DESC	   		lastAssignDesc;
	VAR_PLAY_DESC			*pVarPlayDesc;
	PLAY_CONTEXT_INFO		playConInfo;
	META_CONTEXT_OFF		masterContextOff;
	ASSIGNMENT_DESC 		anchorAssignmentDesc;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	META_PRINT_TRACE_2("Got notification for context handle = 0x%lx, contextBuffer=%u", playConHandle, contextBuffer);

	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_1(status == META_SUCCESS,"getPlayContext failed for playConHandle = 0x%lx", playConHandle);

	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaUtlGetPlayContextInfo failed for playConHandle = 0x%lx", playConHandle);

	/* Get the Master Context WITHOUT acquiring the semaphore */
	status = MetaUtlGetMasterContextOffset(playConInfo.masterConHandle, &masterContextOff);
	META_GO_ERROR_1(status == META_SUCCESS,"MetaUtlGetMasterContextOffset failed for playConHandle = 0x%lx", playConHandle);
	pMasterContext = &VariablesMasterContext[masterContextOff];

	for (variableHandleIterator = META_BASE_HANDLE; variableHandleIterator <= pMasterContext->numVars; variableHandleIterator++)
	{
		pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandleIterator);
		META_GO_SET_ERROR_1(pVarPlayDesc != NULL, status, META_FAIL_INTERNAL,
							"getVarPlayDesc failed for variableHandle = %u", variableHandleIterator);

		if (pVarPlayDesc->fnBufChangedNotify != NULL)
		{
			/* try to update nextOfCurrentAssign (if it null), it will be uesd to find the anchor */
			if (	(pVarPlayDesc->nextOfCurrentAssign == META_NULL_HANDLE)
				&&	(pVarPlayDesc->currentAssign != META_NULL_HANDLE)) /*if there in no current, we can't look for its next */

			{
				status = getNextCachedAssign(pPlayContext,
									pMasterContext,
									variableHandleIterator,
									META_NULL_HANDLE,
									pVarPlayDesc->currentAssignPacket,
									&(pVarPlayDesc->nextOfCurrentAssign),
									NULL);
				if ((status!= META_SUCCESS) && (status!=META_FAIL_DATA_NOT_IN_BUFFER) && (status!=META_WARN_AFTER_END))
				{
					META_PRINT_ERROR_4(
						"getNextCachedAssign failed for pPlayContext=%#ux, var=%u, currentAssignHandle=%u , statusCode=0x%lx",
						pPlayContext->playConHandle,
						variableHandleIterator,
						pVarPlayDesc->currentAssign,
						status);
					META_GO_IMMEDIATE();
				}
				/* else - that is not an error, the status will be updated soon */
			}

			status = getVariableCachedAnchor(pPlayContext, pMasterContext, variableHandleIterator, &anchorAssignmentDesc);
			META_GO_ERROR_2((status==META_SUCCESS) || (status==META_FAIL_DATA_NOT_IN_BUFFER),
							"getVariableCachedAnchor failed for var %u, playConHandle %#ux",
							variableHandleIterator, playConHandle);

			firstAssignDesc = anchorAssignmentDesc;
			lastAssignDesc = anchorAssignmentDesc;

			/* go forward from the current last, and find the real last */
			while (status == META_SUCCESS)
			{
 				status = getNextCachedAssign(	pPlayContext,
												pMasterContext,
												variableHandleIterator,
												lastAssignDesc.varDLink.next,
												lastAssignDesc.assignPacket,
												NULL,
												&tmpAssignDesc);

				if (status == META_SUCCESS)
				{
					lastAssignDesc = tmpAssignDesc;
				}
				else if ((status==META_FAIL_DATA_NOT_IN_BUFFER) || (status==META_WARN_AFTER_END))
				{

					/* fixing the status and breaking the loop */
					status = META_SUCCESS;
					break;
				}
				else
				{
					META_PRINT_ERROR_1(	"getNextCachedAssign failed for var %u",variableHandleIterator);
					META_GO_IMMEDIATE();
				}
			}

			/* go backward from the current first and finding the real first*/
			while (status == META_SUCCESS)
			{
				status = getPrevCachedAssign(	pPlayContext,
												pMasterContext,
												&firstAssignDesc,
												&tmpAssignDesc);

				if (status == META_SUCCESS)
				{
					firstAssignDesc = tmpAssignDesc;
				}
				else if ((status==META_FAIL_DATA_NOT_IN_BUFFER) || (status==META_WARN_BEFORE_BEGIN))
				{
					/* fixing the status and breaking the loop */
					status = META_SUCCESS;
					break;
				}
				else
				{
					META_PRINT_ERROR_1( "getPrevCachedAssign failed for var %u",variableHandleIterator);
					META_GO_IMMEDIATE();
				}
			}

			/* if there is new assignment in the buffer, send notification.
				The callback is called under the context semaphore, but it is legitimate since it
				calls msm_indexer which sends a message to the task in order to handle the callback */
			if (	(status == META_SUCCESS)
				&&	(	(XI64GR(&pVarPlayDesc->firstNotifiedPkt, &firstAssignDesc.assignPacket))
					||	(!XI64GE(&pVarPlayDesc->lastNotifiedPkt, &lastAssignDesc.assignPacket))))
			{
				META_PRINT_TRACE_6("notifing for context handle = 0x%lx, varHnadle=%u. buffer packets %s:%s => %s:%s",
									playConHandle,
									variableHandleIterator,
									MetaUtlXi64ToHex(pVarPlayDesc->firstNotifiedPkt, hex64Buffer),
									MetaUtlXi64ToHex(pVarPlayDesc->lastNotifiedPkt, hex64Buffer1),
									MetaUtlXi64ToHex(firstAssignDesc.assignPacket, hex64Buffer2),
									MetaUtlXi64ToHex(lastAssignDesc.assignPacket, hex64Buffer3));
				(*pVarPlayDesc->fnBufChangedNotify)(playConHandle, variableHandleIterator);
			}

			if (status == META_SUCCESS)
			{
				pVarPlayDesc->firstNotifiedPkt	= firstAssignDesc.assignPacket;
				pVarPlayDesc->lastNotifiedPkt	= lastAssignDesc.assignPacket;
			}
			else if (status == META_FAIL_DATA_NOT_IN_BUFFER)
			{
				/* there is no any data in the buffer */
				pVarPlayDesc->firstNotifiedPkt	= Invalid64;
				pVarPlayDesc->lastNotifiedPkt	= Zero64;
			}
		}
	}

META_EXIT_POINT:
	return;
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getVariableCachedAnchor -- find an assignment that is in the buffer
 *
 *  get an assignment that its assignment descriptor AND its value are cached at meta_buf, at the play buffer.
 *  The function assumes that the current assignment or the next of "current assignment" or the first
 *  are cached (for more detail pls see the documentation inside the function).
 *
 *
 * INPUTS
 * 	 pPlayContext		 playback context
 * 	 pMasterContext  master context
 * 	 variableHandle  variable handle of the requested anchor
 * OUTPUTS
 * 	 returns			 META_SUCCESS if Assignment created,
 * 						 META_FAIL_DATA_NOT_IN_BUFFER if there is no anchor at the cache
 * 						 failure status otherwise
 * 	 pAnchorAssignmentDesc	  the anchor (assignment) descriptor
 *
 ******************************************************************************/
static META_STATUS getVariableCachedAnchor(	VAR_PLAY_CONTEXT		*pPlayContext,
											VAR_MASTER_CONTEXT		*pMasterContext,
											META_VARIABLE			variableHandle,
											ASSIGNMENT_DESC 		*pAnchorAssignmentDesc)
{
	META_DEBUG_DEFINE_FUNC("getVariableCachedAnchor");

	META_STATUS 			status;
	ASSIGNMENT_DESC 		assignDesc;
	VAR_PLAY_DESC			*pVarPlayDesc;
	VAR_MASTER_DESC 		*pVarMasterDesc;
	META_PACKET_NUM 		endPkt;

	META_PRINT_TRACE_1("called for context handle = 0x%lx", pPlayContext->playConHandle);

	META_GO_SET_ERROR_2(pAnchorAssignmentDesc!=NULL, status, META_FAIL_INTERNAL,
						"pAnchorAssignment is NULL, playConHandle=0%#lx, variableHandle=%u",
						pPlayContext->playConHandle, variableHandle);

	pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);
	META_GO_SET_ERROR_1(pVarPlayDesc != NULL, status, META_FAIL_INTERNAL,
						"getVarPlayDesc failed for variableHandle = %u", variableHandle);

	status = MetaMfsGetPlaybackBoundaries (pPlayContext->playConHandle, XTRUE, NULL, NULL, NULL, NULL, &endPkt, NULL);
	META_GO_ERROR_1(status==META_SUCCESS,
					"MetaMfsGetPlaybackBoundaries failed for play con 0x%lx", pPlayContext->playConHandle);

	/* reseting the status, in order to know if there any data at the buffer */
	status = META_FAIL_DATA_NOT_IN_BUFFER;

	/* check if the "current assign in effect", is in the buffer
		This is the classic case, the current assignment is in the buffer */
	if (pVarPlayDesc->currentAssign != META_NULL_HANDLE)
	{
		status = getCachedAssignDescIfValueCached(pPlayContext, pMasterContext, pVarPlayDesc->currentAssign, &assignDesc);
		META_GO_ERROR_2(status==META_SUCCESS || status==META_FAIL_DATA_NOT_IN_BUFFER,
						"getCachedAssignDesc failed for var %u, assign %u",
						variableHandle, pVarPlayDesc->currentAssign);

		if (status == META_SUCCESS)
		{
		    /* an anchor was found and the status is O.K. so exit the function (this is not an error)*/
		    *pAnchorAssignmentDesc = assignDesc;
		    META_PRINT_TRACE_2("anchor for context handle 0x%lx is assign %u", pPlayContext->playConHandle, pVarPlayDesc->currentAssign);
		    META_GO_IMMEDIATE();
		}
	}

	/* check if the next of "current assign in effect", is in buffer
		In case there is a big gap between the current and next assignment and the buffer is nearer to next assignment */
	 if (	(status == META_FAIL_DATA_NOT_IN_BUFFER) /*sanity check this must be the status*/
		&&	(pVarPlayDesc->nextOfCurrentAssign != META_NULL_HANDLE))
	{
		status = getCachedAssignDescIfValueCached(pPlayContext, pMasterContext, pVarPlayDesc->nextOfCurrentAssign, &assignDesc);
		META_GO_ERROR_2(status==META_SUCCESS || status==META_FAIL_DATA_NOT_IN_BUFFER,
						"getCachedAssignDesc failed for var %u, assign %u",
						variableHandle, pVarPlayDesc->nextOfCurrentAssign);
		if (status == META_SUCCESS)
		{
			/* verify that the assignment is in the vfile boundaries */
			if (XI64GR(&assignDesc.origAssignPacket, &endPkt))
			{
				status = META_FAIL_DATA_NOT_IN_BUFFER;
			}
			else
			{
				/* an anchor was found and the status is O.K. so exit the function (this is not an error)*/
				*pAnchorAssignmentDesc = assignDesc;
				META_PRINT_TRACE_2("anchor for context handle 0x%lx is assign %u", pPlayContext->playConHandle, pVarPlayDesc->nextOfCurrentAssign);
				META_GO_IMMEDIATE();
			}
		}
	}

	/* check the first assign is in buffer
		If the first assignment of this variable is after the current position, we need to start scanning from the first */
	if (status == META_FAIL_DATA_NOT_IN_BUFFER) /*sanity check this must be the status*/
	{
		pVarMasterDesc = getVarMasterDesc(pMasterContext, variableHandle);
		META_GO_SET_ERROR_1(pVarMasterDesc != NULL, status, META_FAIL_INTERNAL,
								"getVarMasterDesc failed for variableHandle = %u", variableHandle);
		if (pVarMasterDesc->assignListHead.next != META_NULL_HANDLE)
		{
			status = getCachedAssignDescIfValueCached(pPlayContext, pMasterContext, pVarMasterDesc->assignListHead.next, &assignDesc);
			META_GO_ERROR_2(status==META_SUCCESS || status==META_FAIL_DATA_NOT_IN_BUFFER,
							"getCachedAssignDesc failed for var %u, assign %u",
							variableHandle, pVarPlayDesc->currentAssign);
			if (status == META_SUCCESS)
			{
				/* verify that the assignment is in the vfile boundaries */
				if (XI64GR(&assignDesc.origAssignPacket, &endPkt))
				{
					status = META_FAIL_DATA_NOT_IN_BUFFER;
				}
				else
				{
					/* an anchor was found and the status is O.K. so exit the function (this is not an error)*/
					*pAnchorAssignmentDesc = assignDesc;
					META_PRINT_TRACE_2("anchor for context handle 0x%lx is assign %u", pPlayContext->playConHandle, pVarMasterDesc->assignListHead.next);
					META_GO_IMMEDIATE();
				}
			}
		}
	}

META_EXIT_POINT:
	if (status != META_SUCCESS)
	{
		META_PRINT_TRACE_1("can't find an anchor for context handle 0x%lx", pPlayContext->playConHandle);
	}
	return status;
}
#endif

/******************************************************************************
 *
 * requestMemForAllMasterConnections -- mark memory for all the master
 *				connections including record and master of min play/conversion
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successful,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS requestMemForAllMasterConnections (XULONG allocationSize)
{
	META_DEBUG_DEFINE_FUNC("requestMemForAllMasterConnections");
	META_STATUS		status;

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD, allocationSize);
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC, allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT, allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GENERAL, allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_PLAYBACK,allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_CLEAR_PLAYBACK,allocationSize);
	}

	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("requestMemForAllMasterConnections failed");
	}

	return status;
}

/******************************************************************************
 *
 * requestMemForAllPlayConnections -- mark memory for all the play
 *				connections including minimal play
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successful,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS requestMemForAllPlayConnections (XULONG allocationSize)
{
	META_DEBUG_DEFINE_FUNC("requestMemForAllPlayConnections");
	META_STATUS 	status;

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD, allocationSize);
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC, allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT, allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,allocationSize);
	}
	if (status == META_SUCCESS)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,allocationSize);
	}

	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("requestMemForAllPlayConnections failed");
	}

	return status;
}
/******************************************************************************
 *
 * memoryRequest -- mark the memory that needed to be allocate for this module
 *				this function called during the stb init
 *
 *
 * INPUTS
 *		maxGroups			maximum groups
 *		maxVars				maximum variables
 *		nameBlockLen		length of the names of all the groups and variables
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successful,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS memoryRequest (META_NAME_BLOCK_OFF	nameBlockLen)
{
	META_DEBUG_DEFINE_FUNC("memoryRequest");

	XULONG					minPlayBufferSize;
	XULONG					playbackVariableBufferSize;
	XULONG					clearPlaybackVariableBufferSize;
	XULONG					recordVariableBufferSize;
	XULONG					pdlVariableBufferSize;
	XULONG					playbackAssignmentBufferSize;
	XULONG					clearPlaybackAssignmentBufferSize;
	XULONG					recordAssignmentBufferSize;
	XULONG					pdlAssignmentBufferSize;
	XULONG					groupMstrLookupArrayLen;
	XULONG					varMstrLookupArrayLen;
	XULONG					varMstrDescArrayLen;
	XULONG					groupPlayLookupArrayLen;
	XULONG					varPlayLookupArrayLen;
	XULONG					varPlayDescArrayLen;
	XULONG					*pMaxAssignSize;
	STB_RECORD_PARAMS const *pStbStdRecordParams;
	STB_RECORD_PARAMS const *pStbStdPDLParams;
	STB_PLAY_PARAMS const	*pStbStdPlayParams;
	STB_PLAY_PARAMS const 	*pStbStdClearPlayParams;
	META_STATUS				status;
	int						numOfGc;
	int						i;

	/* get the parameters for calculate the memory needs */
	status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_RECORD_PARAMS,(void**)&pStbStdRecordParams);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PDL_PARAMS, (void**)&pStbStdPDLParams);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_PLAY_PARAMS, (void**)&pStbStdPlayParams);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaParGetParameter(	META_PARAMS_TYPE_STB_STD_CLEAR_PLAY_PARAMS, (void**)&pStbStdClearPlayParams);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaParGetParameter( META_PARAMS_TYPE_MAX_ASSIGNMENT_SIZE,(void*)&pMaxAssignSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* mark the needed memory per connection type*/

	/* values buffers at meta_buf */
	/* MASTER */
	MetaBufCalcRecBufSize(pStbStdRecordParams->valueWinWid, XFALSE, &recordVariableBufferSize);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordVariableBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordVariableBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcRecBufSize(pStbStdPDLParams->valueWinWid, XFALSE, &pdlVariableBufferSize);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,pdlVariableBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* values buffers at meta_buf */
	/* PLAY */
	MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcPlayBufSize(pStbStdPlayParams->valueWinWid, &playbackVariableBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playbackVariableBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcPlayBufSize(pStbStdClearPlayParams->valueWinWid, &clearPlaybackVariableBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,clearPlaybackVariableBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* assignment buffers at meta buf */
	/* MASTER */
	MetaBufCalcRecBufSize(pStbStdRecordParams->assignWinWid*AssignMsbLen, XFALSE, &recordAssignmentBufferSize);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD,recordAssignmentBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC,recordAssignmentBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcRecBufSize(pStbStdPDLParams->assignWinWid*AssignMsbLen, XFALSE, &pdlAssignmentBufferSize);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT,pdlAssignmentBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* assignment buffers at meta buf */
	/* PLAY */
	MetaBufCalcPlayBufSize(0, &minPlayBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_RECORD,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GC,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_IMPORT,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_GENERAL,minPlayBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcPlayBufSize(pStbStdPlayParams->assignWinWid*AssignMsbLen, &playbackAssignmentBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_PLAYBACK,playbackAssignmentBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	MetaBufCalcPlayBufSize(pStbStdClearPlayParams->assignWinWid*AssignMsbLen, &clearPlaybackAssignmentBufferSize, NULL);
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_PLAY_OF_CLEAR_PLAYBACK,clearPlaybackAssignmentBufferSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* var master allocations (opMasterContextArrays) */
	groupMstrLookupArrayLen = MaxGroups * sizeof(VAR_GROUP_MSTR_LOOKUP);
	varMstrLookupArrayLen	= MaxVars	* sizeof(VAR_GROUP_MSTR_LOOKUP);
	varMstrDescArrayLen 	= MaxVars	* sizeof(VAR_MASTER_DESC);

	/*groupMstrLookupArrayLen mark*/
	status = requestMemForAllMasterConnections(groupMstrLookupArrayLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/*varMstrLookupArrayLen mark*/
	status = requestMemForAllMasterConnections(varMstrLookupArrayLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/*varMstrDescArrayLen mark*/
	status = requestMemForAllMasterConnections(varMstrDescArrayLen);

	/*nameBlockLen mark (MASTER) */
	status = requestMemForAllMasterConnections(nameBlockLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* 120 buffer */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_RECORD, (XULONG)pStbStdRecordParams->assignBufWid * sizeof(ASSIGNMENT_DESC));
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_GC, (XULONG)pStbStdRecordParams->assignBufWid * sizeof(ASSIGNMENT_DESC));
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_MASTER_OF_IMPORT, (XULONG)pStbStdPDLParams->assignBufWid * sizeof(ASSIGNMENT_DESC));
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* var play allocations (opPlayContextArrays) */
	groupPlayLookupArrayLen = MaxGroups * sizeof(VAR_GROUP_PLAY_LOOKUP);
	varPlayLookupArrayLen	= MaxVars	* sizeof(VAR_GROUP_PLAY_LOOKUP);
	varPlayDescArrayLen 	= MaxVars	* sizeof(VAR_PLAY_DESC);

	/*groupPlayLookupArrayLen mark*/
	status = requestMemForAllPlayConnections(groupPlayLookupArrayLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/*varPlayLookupArrayLen mark*/
	status = requestMemForAllPlayConnections(varPlayLookupArrayLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/*varPlayDescArrayLen mark*/
	status = requestMemForAllPlayConnections(varPlayDescArrayLen);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* mark GC resources
	it done twice, since there can be two GC simultaneously, one triggered by MS (and performed on MS thread)
	and the second triggered by the VRM (and performed on VRM thread) */
	numOfGc = 2;
#ifdef META_SHARED_PLANNER
	/* shared planner can trigger a GC (in addition to the other GCs) */
	numOfGc++;
#endif
	for (i=0; i<numOfGc; i++)
	{
		status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, MaxVars * AssignMsbLen);
		META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);
	}

	/* refresh mBlock */
	status = MetaMemRequest(META_MEMORY_CONNECTION_TYPE_SHARED, *pMaxAssignSize);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

META_EXIT_POINT:
	if (status != META_SUCCESS)
	{
		META_PRINT_ERROR_0 ("MetaMemRequest failed");
	}
	return (status);
}

/******************************************************************************
 *
 * writeDescriptorsFile -- write recording's Descriptors file
 *
 * This function is called by MetaVarFlushRecord, to rewrite the Context
 * Descriptor and associated arrays to the Descriptors file in MSB format.
 * These will be read by readContext below, which assumes that they have been
 * written in that order.
 *
 * INPUTS
 *		pMasterContext			-> Master Context Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successfully written,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS writeDescriptorsFile	(VAR_MASTER_CONTEXT	   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("writeDescriptorsFile");

	META_STATUS				status;
	XUCHAR					msbBuffer[500];
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	META_FILE_OFF			writeOffset;
	META_FILE_OFF			bufferWriteLen;

	memset(msbBuffer, 0, sizeof(msbBuffer));
	/*
	  Convert the Context Descriptor to MSB format and rewrite it to the
	  Descriptors File Buffer,
	 */
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "writeDescriptorsFile: Context Descriptor MSB error!");
		return(status);
	}
	if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
										META_DESC_FILE,
										msbBuffer,
										pMasterContext->contextMsbLen,
										pMasterContext->contextMsbOff)) != META_SUCCESS)
	{
		return(status);
	}
	writeOffset = pMasterContext->contextArraysOff;

	/*
	  Convert each Group Lookup Descriptor to MSB format, and write it out.
	 */
    XI64SetLong(&bufferWriteLen, 0, pMasterContext->lookupMsbLen);
	for (pMstrLookup = &pMasterContext->aGroupMstrLookup[0];
		 pMstrLookup < &pMasterContext->aGroupMstrLookup[pMasterContext->numGroups];
		 pMstrLookup++)
	{
		if ((status = MetaUtlStructToMsb(pMstrLookup,
										 lookupFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "writeDescriptorsFile: Group Lookup MSB error!");
			return(status);
		}
		if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
											META_DESC_FILE,
											msbBuffer,
											pMasterContext->lookupMsbLen,
											writeOffset)) != META_SUCCESS)
		{
			return(status);
		}
		XI64Add(&writeOffset, &writeOffset, &bufferWriteLen);
	}

	/*
	  Convert each Variable Lookup Descriptor to MSB format, and write it out.
	 */
	for (pMstrLookup = &pMasterContext->aVarMstrLookup[0];
		 pMstrLookup < &pMasterContext->aVarMstrLookup[pMasterContext->numVars];
		 pMstrLookup++)
	{
		if ((status = MetaUtlStructToMsb(pMstrLookup,
										 lookupFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "writeDescriptorsFile: Variable Lookup MSB error!");
			return(status);
		}
		if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
											META_DESC_FILE,
											msbBuffer,
											pMasterContext->lookupMsbLen,
											writeOffset)) != META_SUCCESS)
		{
			return(status);
		}
		XI64Add(&writeOffset, &writeOffset, &bufferWriteLen);
	}

	/*
	  Convert each Variable Descriptor to MSB format, and write it out.
	 */
    XI64SetLong(&bufferWriteLen, 0, pMasterContext->variableMsbLen);
	for (pVarMstrDesc = &pMasterContext->aVarMstrDesc[0];
		 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
		 pVarMstrDesc++)
	{
		if ((status = MetaUtlStructToMsb(pVarMstrDesc,
										 variableFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "writeDescriptorsFile: Variable Descriptor MSB error!");
			return(status);
		}
		if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
											META_DESC_FILE,
											msbBuffer,
											pMasterContext->variableMsbLen,
											writeOffset)) != META_SUCCESS)
		{
			return(status);
		}
		XI64Add(&writeOffset, &writeOffset, &bufferWriteLen);
	}

	/*
	  Finally, write the Name Block.
	 */
	if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
										META_DESC_FILE,
										pMasterContext->pNameBlock,
										pMasterContext->nameBlockNext,
										writeOffset)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * readContext -- reads a program into a Master Context
 *
 * This function reads a previously recorded program's files into a currently
 * unused Master Context, in preparation for Appending to or Playing it.
 *
 * The function reads the Context Descriptor and associated arrays from the
 * Descriptors file.  It is assumed that they were written there in that order
 * by MetaVarOpenRecord and writeDescriptorsFile above.
 *
 *
 * INPUTS
 *		playConHandle		Play Context handle
 *		pMasterContext		Master Context Descriptor
 *		descFileOffset		where to read Descriptors from Descriptors File
 *		descFileEnd			end of Descriptors File
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Context has been read successfully,
 *						failure status if not
 *		pMasterContext			fields have been set up for Append or Play
 *		pDescEndOffset		-> offset following Context Descriptor,
 *							   or 0 if Variables flush data follows immediately
 *
 ******************************************************************************/
static META_STATUS readContext	(META_CONTEXT			playConHandle,
								 VAR_MASTER_CONTEXT	   *pMasterContext,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_FILE_OFF		   *pDescEndOffset)
{
	META_DEBUG_DEFINE_FUNC("readContext");

	META_STATUS				status;
	XUCHAR					msbBuffer[400];
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	META_FILE_OFF			readOffset;
	META_FILE_OFF			readEnd;
	META_BUFFER_OFF			readLength;
	unsigned int			descHeadLen;
	XLONG					tmpHigh;
	XLONG					expectedNameBlockLen;
	PLAY_CONTEXT_INFO		playConInfo;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  First window what we can from start of the Context Descriptor MSB.
	 */
    XI64SetLong(&readOffset, 0, 1);
	XI64Add(&readOffset, &readOffset, &descFileOffset);
	if ((status = MetaWindowPlayBuffer(playConHandle, META_DESC_FILE, descFileOffset, readOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Now read as much as we can from start of the Context Descriptor MSB.
	 */
	XI64Sub(&readEnd, &descFileEnd, &descFileOffset);
	XI64GetLong(&readEnd, &tmpHigh, &readLength);
	if (tmpHigh != 0)
	{
		META_PRINT_FATAL_3( "meta_var readContext(con=0x%lx): descFileOffset=%s, descFileEnd=%s!",
						playConHandle,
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
		META_PRINT_FATAL_1( "meta_var readContext: Read length %lu too small!",
					  readLength);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}
	if ((status = MetaReadPlayBuffer(playConHandle,
									 META_DESC_FILE,
									 msbBuffer,
									 readLength,
									 descFileOffset)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Initialize the Context Descriptor and get its MSB header.
	 */
	memset(pMasterContext, 0, sizeof(*pMasterContext));
	descHeadLen = msbBuffer[0];
	if (readLength <= descHeadLen)
	{
		META_PRINT_FATAL_2( "meta_var readContext: Read length %lu, Descriptor MSB Head length %u!",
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
		META_PRINT_FATAL_0( "meta_var readContext: Context Descriptor MSB error!");
		return(status);
	}

	/*	maxGroups and maxVar are effecting the memory allocation size. in older version the maxGroups
		and maxVar were too big and it was decreased (in order to save memory).
		In order to allocate memory at the wanted size (maxGroups and maxVar as defined at meta_stb),
		we update maxGroups and maxVar to have the same values as in meta_stb.
		maxVarNameLen is effected by maxGroups and maxVar, so the same issue exist also for maxVarNameLen */

	/* decreasing context maxVarNameLen if needed */
	expectedNameBlockLen = (MaxGroups + MaxVars) * (*PMaxVarNameLen);
	if (pMasterContext->nameBlockLen != expectedNameBlockLen)
	{
		/* sanity check, to verify that our way to calc nameBlockLen is right */
		if (((pMasterContext->maxGroups+pMasterContext->maxVars)*(*PMaxVarNameLen)) != pMasterContext->nameBlockLen)
		{
			META_PRINT_FATAL_5( "[p.con=0x%lx] (MaxGroups+MaxVars)*(MaxVarNameLen)) != nameBlockLen. [(%d+%d)*%d != %lu]",
				playConHandle,
				pMasterContext->maxGroups,
				pMasterContext->maxVars,
				*PMaxVarNameLen,
				pMasterContext->nameBlockLen);

			return (META_FAILURE);
		}

		/* verifing the max nameBlockLen can be decreased */
		if (pMasterContext->nameBlockNext > expectedNameBlockLen)
		{
			META_PRINT_FATAL_3( "[p.con=0x%lx] nameBlockNext > expectedNameBlockLen [%lu>%lu]",
				playConHandle,
				pMasterContext->nameBlockNext,
				expectedNameBlockLen);
			return(META_FAILURE);
		}
		else
		{
			META_PRINT_DEBUG_3( "[p.con=0x%lx] updating nameBlockLen to be expectedNameBlockLen [%lu -> %lu]",
					playConHandle,
					pMasterContext->nameBlockLen,
					expectedNameBlockLen);
			pMasterContext->nameBlockLen = expectedNameBlockLen;
		}
	}

	/* decreasing context maxGroups if needed */
	if (pMasterContext->maxGroups != MaxGroups)
	{
		/* verifing the max group can be decreased */
		if (pMasterContext->numGroups > MaxGroups)
		{
			META_PRINT_FATAL_3( "[p.con=0x%lx] numGroups > MaxGroups [%d>%d]",
				playConHandle,
				pMasterContext->numGroups,
				MaxGroups);
			return(META_FAIL_TOOMANY_GROUPS);
		}
		else
		{
			META_PRINT_DEBUG_3( "[p.con=0x%lx] updating maxGroups to be MaxGroups [%d -> %d]",
					playConHandle,
					pMasterContext->maxGroups,
					MaxGroups);
			pMasterContext->maxGroups = MaxGroups;
		}
	}

	/* decreasing context maxVars if needed */
	if (pMasterContext->maxVars != MaxVars)
	{
		/* verifing the max vars can be decreased */
		if (pMasterContext->numVars > MaxVars)
		{
			META_PRINT_FATAL_3( "[p.con=0x%lx] numVars > MaxVars [%d>%d]",
				playConHandle,
				pMasterContext->numVars,
				MaxVars);
			return(META_FAIL_TOOMANY_VARIABLES);
		}
		else
		{
			META_PRINT_DEBUG_3( "[p.con=0x%lx] updating maxVars to be MaxVars [%d -> %d]",
					playConHandle,
					pMasterContext->maxVars,
					MaxVars);
			pMasterContext->maxVars = MaxVars;
		}
	}

	if (pMasterContext->descVersion < MIN_DESC_VER)
	{
		META_PRINT_FATAL_2( "meta_var readContext: Context 0x%lx has Descriptors Version %lu!",
					  playConHandle,
					  pMasterContext->descVersion);
		return(META_FAIL_INVALID_DESCRIPTOR);
	}

	pMasterContext->masterConHandle = playConInfo.masterConHandle;

	/*
	  Then allocate the Master Context Descriptor arrays.
	 */
	if ((status = opMasterContextArrays(pMasterContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If the offset of the Context Descriptor MSB isn't present in the
	  Descriptor, set it and that of the Arrays.  This must be an old recording,
	  in which all of our data is contiguous, so indicate that there's no space
	  following our Descriptor.
	 */
	if (XI64Equal0(&pMasterContext->contextMsbOff))
	{
		XI64SetLong(&pMasterContext->contextMsbOff, 0, pMasterContext->contextMsbHeadLen);
		XI64Add(&pMasterContext->contextMsbOff, &pMasterContext->contextMsbOff, &descFileOffset);
		XI64SetLong(&pMasterContext->contextArraysOff, 0, pMasterContext->contextMsbLen);
		XI64Add(&pMasterContext->contextArraysOff, &pMasterContext->contextArraysOff, &pMasterContext->contextMsbOff);
		XI64SetLong(pDescEndOffset, 0, 0);
	}
	/*
	  Otherwise, return the file offset following the Context Descriptor.
	 */
	else
	{
		XI64SetLong(pDescEndOffset, 0, pMasterContext->contextMsbLen);
		XI64Add(pDescEndOffset, pDescEndOffset, &pMasterContext->contextMsbOff);
	}
	readOffset = pMasterContext->contextArraysOff;

	/*
	  Read each Group Lookup Descriptor and convert it from MSB format.
	 */
	for (pMstrLookup = &pMasterContext->aGroupMstrLookup[0];
		 pMstrLookup < &pMasterContext->aGroupMstrLookup[pMasterContext->numGroups];
		 pMstrLookup++)
	{
		XI64SetLong(&readEnd, 0, pMasterContext->lookupMsbLen);
		XI64Add(&readEnd, &readEnd, &readOffset);
		if ((status = MetaWindowPlayBuffer(playConHandle, META_DESC_FILE, readOffset, readEnd)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaReadPlayBuffer(playConHandle,
										 META_DESC_FILE,
										 msbBuffer,
										 pMasterContext->lookupMsbLen,
										 readOffset)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaUtlMsbToStruct(msbBuffer,
										 &pMasterContext->lookupMsbHead[1],
										 pMasterContext->lookupMsbHead[0],
										 pMstrLookup,
										 lookupFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "meta_var readContext: Group Lookup MSB error!");
			return(status);
		}
		readOffset = readEnd;
	}

	/*
	  Read each Variable Lookup Descriptor and convert it from MSB format.
	 */
	for (pMstrLookup = &pMasterContext->aVarMstrLookup[0];
		 pMstrLookup < &pMasterContext->aVarMstrLookup[pMasterContext->numVars];
		 pMstrLookup++)
	{
		XI64SetLong(&readEnd, 0, pMasterContext->lookupMsbLen);
		XI64Add(&readEnd, &readEnd, &readOffset);
		if ((status = MetaWindowPlayBuffer(playConHandle, META_DESC_FILE, readOffset, readEnd)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaReadPlayBuffer(playConHandle,
										 META_DESC_FILE,
										 msbBuffer,
										 pMasterContext->lookupMsbLen,
										 readOffset)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaUtlMsbToStruct(msbBuffer,
										 &pMasterContext->lookupMsbHead[1],
										 pMasterContext->lookupMsbHead[0],
										 pMstrLookup,
										 lookupFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "meta_var readContext: Variable Lookup MSB error!");
			return(status);
		}
		readOffset = readEnd;
	}

	/*
	  Read each Variable Descriptor and convert it from MSB format.
	 */
	for (pVarMstrDesc = &pMasterContext->aVarMstrDesc[0];
		 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
		 pVarMstrDesc++)
	{
		XI64SetLong(&readEnd, 0, pMasterContext->variableMsbLen);
		XI64Add(&readEnd, &readEnd, &readOffset);
		if ((status = MetaWindowPlayBuffer(playConHandle, META_DESC_FILE, readOffset, readEnd)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaReadPlayBuffer(playConHandle,
										 META_DESC_FILE,
										 msbBuffer,
										 pMasterContext->variableMsbLen,
										 readOffset)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaUtlMsbToStruct(msbBuffer,
										 &pMasterContext->variableMsbHead[1],
										 pMasterContext->variableMsbHead[0],
										 pVarMstrDesc,
										 variableFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "meta_var readContext: Variable Descriptor MSB error!");
			return(status);
		}
		readOffset = readEnd;
	}

	/*
	  Finally, read in the Name Block.
	 */
	XI64SetLong(&readEnd, 0, pMasterContext->nameBlockNext);
	XI64Add(&readEnd, &readEnd, &readOffset);
	if ((status = MetaWindowPlayBuffer(playConHandle, META_DESC_FILE, readOffset, readEnd)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaReadPlayBuffer(playConHandle,
									 META_DESC_FILE,
									 pMasterContext->pNameBlock,
									 pMasterContext->nameBlockNext,
									 readOffset)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * initPlayContext -- initializes a Play Context
 *
 *
 * INPUTS
 *		playConHandle		Play Context Handle
 *		pMasterContext		Master Context Descriptor
 *		valPlayWinWid		width of values play window
 *		assignPlayWinWid	width of Assigns Play Window
 *		pPlayContext		Play Context descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Context has been read successfully,
 *						failure status if not
 *		pPlayContext	fields have been set up for Record or Play
 *
 ******************************************************************************/
static META_STATUS initPlayContext	(META_CONTEXT			playConHandle,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_BUFFER_OFF		valPlayWinWid,
									 META_BUFFER_OFF		assignPlayWinWid,
									 VAR_PLAY_CONTEXT	   *pPlayContext)
{
	META_STATUS			status;
	VAR_PLAY_DESC	   *pVarPlayDesc;
	int					i;

	memset(pPlayContext, 0, sizeof(*pPlayContext));
	pPlayContext->playConHandle		= playConHandle;
	pPlayContext->valPlayWinWid		= valPlayWinWid;
	pPlayContext->assignPlayWinWid	= assignPlayWinWid;

	/*
	  Set the Assignments and Values buffer numbers, according to whether
	  they've been converted an odd or even number of times.
	 */
	if (pMasterContext->conversionCount & 1)
	{
		pPlayContext->assignsPlayBuffer	= META_ASSIGNMENTS2_FILE;
		pPlayContext->valuesPlayBuffer	= META_VALUES2_FILE;
	}
	else
	{
		pPlayContext->assignsPlayBuffer	= META_ASSIGNMENTS_FILE;
		pPlayContext->valuesPlayBuffer	= META_VALUES_FILE;
	}

	/*
	  Allocate the Play Context Descriptor arrays.
	 */
	if ((status = opPlayContextArrays(pPlayContext, pMasterContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(status);
	}

	for (i = 0; i < pMasterContext->maxVars; ++i)
	{
		pVarPlayDesc = &(pPlayContext->aVarPlayDesc[i]);

		MetaUtlSetInvalidUI64(&(pVarPlayDesc->lastOrigNotifiedPkt));
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * truncatePlaybacks -- Truncate all the playback of the relevant recording,
 * i.e. make sure that all the pointed variable are before the truncate point
 *
 * Assumption: the higher level make sure that content that is currently being played won't be truncated.
 * MDI need to make sure that the "next" isn't point on a data that was truncated.
 *
 * INPUTS
 *		pMasterContext		Master Context Descriptor
 *		lastPacketNum		The packet at which the truncate should start
 *
 * OUTPUTS
 *
 ******************************************************************************/
static void truncatePlaybacks	(VAR_MASTER_CONTEXT	   *pMasterContext,
								 META_PACKET_NUM		lastPacketNum)
{
	META_DEBUG_DEFINE_FUNC("truncatePlaybacks");

	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	VAR_PLAY_CONTEXT		*pPlayContext;
	ASSIGNMENT_DESC			assignDesc;
#ifdef META_AD_SMART
	VAR_PLAY_DESC			*pVarPlayDesc;
	META_VARIABLE			i;
#endif

	metaStatus = META_SUCCESS;
	contextOff = 0;

	/*	Assumption: the higher level make sure that content that is currently being played won't be truncated.
		MDI need to make sure that the "next" isn't point on a data that was truncated */

	metaStatus = MetaUtlGetNextRealPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
	while (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
		META_GO_ERROR_1(metaStatus == META_SUCCESS, "getPlayContext failed for p.con 0x%lx", playConHandle);
		if (pPlayContext->currentPos.next != META_NULL_HANDLE)
		{
			metaStatus = getAssignDesc(pPlayContext, pMasterContext, pPlayContext->currentPos.next, &assignDesc);
			META_GO_ERROR_2(metaStatus == META_SUCCESS, "getAssignDesc failed for p.con 0x%lx, assignment %d", playConHandle, pPlayContext->currentPos.next);

			if(XI64GE(&(assignDesc.assignPacket), &(lastPacketNum)))
			{
				META_PRINT_DEBUG_2( "reseting pPlayContext->currentPos.next %u, [p.con=0x%lx]",
									pPlayContext->currentPos.next, playConHandle);
				pPlayContext->currentPos.next = META_NULL_HANDLE;
			}
		}
#ifdef META_AD_SMART
		if (pPlayContext->aVarPlayDesc != NULL)
		{
			for (i = 0u; i < pMasterContext->numVars; ++i)
			{
				pVarPlayDesc = &(pPlayContext->aVarPlayDesc[i]);
				if (pVarPlayDesc->nextOfCurrentAssign != META_NULL_HANDLE)
				{
					metaStatus = getAssignDesc(pPlayContext, pMasterContext, pVarPlayDesc->nextOfCurrentAssign, &assignDesc);
					META_GO_ERROR_2(metaStatus == META_SUCCESS, "getAssignDesc failed for p.con 0x%lx, assignment %d", playConHandle, pVarPlayDesc->nextOfCurrentAssign);

					if(XI64GR(&(assignDesc.assignPacket), &(lastPacketNum)))
					{
						META_PRINT_DEBUG_2( "reseting pVarPlayDesc->nextOfCurrentAssign %u, [p.con=0x%lx]",
											pVarPlayDesc->nextOfCurrentAssign, playConHandle);
						pVarPlayDesc->nextOfCurrentAssign = META_NULL_HANDLE;
					}
				}
			}
		}
#endif

		contextOff++;
		metaStatus = MetaUtlGetNextRealPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
	}
META_EXIT_POINT:
	return;
}

/******************************************************************************
 *
 * trimAssignments -- remove Assignments from end of Context
 *
 * This function removes Assignments from a Context that has just been read in
 * by readContext, in preparation for Appending to that Context.  Assignments
 * following the specified append point are removed, by adjusting pointers in
 * the Variables Descriptors and Context Descriptors.
 *
 * INPUTS
 *		pMasterContext			Master Context Descriptor
 *		pPlayContext			Play Context Descriptor
 *		initialPacketNum		packets in Recording, before Append
 *
 * OUTPUTS
 *		returns				META_SUCCESS if the Context has been trimmed successfully,
 *							failure status if an error was encountered
 *		Variables Descriptors	updated to remove Assignments
 *		pMasterContext				the following fields have been updated
 *			assignListHead
 *			firstRecAssign			latest Assignment retained
 *		pbFirstRecAssignChanged		indicate if the firstRecAssing was changed
 *
 ******************************************************************************/
static META_STATUS trimAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_PACKET_NUM		initialPacketNum,
									 XBOOL					*pbFirstRecAssignChanged)
{
	META_DEBUG_DEFINE_FUNC("trimAssignments");

	META_STATUS				status;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pAssignDesc;
	META_ASSIGNMENT			latestRetained;
	META_ASSIGNMENT			lastAssign;
	META_PACKET_NUM			latestAssignPacket;
	META_ASSIGNMENT			origFirstRecAssign;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	*pbFirstRecAssignChanged	= XFALSE;
	latestRetained				= META_NULL_HANDLE;

	origFirstRecAssign = pMasterContext->firstRecAssign;
/*
    we need to set firstRecAssign to META_MAX_ASSIGN in order to
    force read from disk in getAssignDesc since in open append we still
    don't know what is firstRecAssign so it is 0 and we will read from the 120 buffer
    instead of reading the assignment from disk
*/
	pMasterContext->firstRecAssign	= META_MAX_ASSIGN;


	if (pMasterContext->numAssigns > 0)
	{
		/*
		  Read in the last Assignment of each Variable, up to the Append point.
		  Find the last Assignment made, and also the latest one.  Adjust all
		  pointers accordingly.  Also retrieve each Variable's first Post-Cut
		  Assignment.
		 */
		XI64SetLong(&latestAssignPacket, 0, 0);
		for (pVarMstrDesc = pMasterContext->aVarMstrDesc;
			 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
			 pVarMstrDesc++)
		{
			pVarMstrDesc->bDescUpdated = XTRUE;
			pAssignDesc	= &pVarMstrDesc->latestAssignDesc;
			lastAssign	= pVarMstrDesc->assignListHead.prev;
			while (lastAssign != META_NULL_HANDLE)
			{
				if ((status = getAssignDesc(pPlayContext, pMasterContext, lastAssign, pAssignDesc)) != META_SUCCESS)
				{
					return(status);
				}
				/*
				  If this Assignment is from after the Append point, discard it.
				  (And if it was the first Post-Cut, get rid of that, too.)
				  Get the Variable's preceding Assignment, if any, and make it
				  the last.
				 */
				if (XI64GE(&pAssignDesc->assignPacket, &initialPacketNum))
				{
					META_PRINT_TRACE_3(
								   "trimAssignments: Trimming Assignment=%u,"
								   " variableHandle=%u, assignPacket=%s, ",
								   lastAssign,
								   pAssignDesc->variableHandle,
								   MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer));
					if (pVarMstrDesc->firstPostCutAssign == lastAssign)
					{
						pVarMstrDesc->firstPostCutAssign = META_NULL_HANDLE;
					}
					lastAssign = pAssignDesc->varDLink.prev;
					pVarMstrDesc->assignListHead.prev = lastAssign;
					if (lastAssign == META_NULL_HANDLE)
					{
						pVarMstrDesc->assignListHead.next = lastAssign;
					}
				}
				/*
				  If this Assignment is from before the Append point, it will be
				  the Variable's last.
				 */
				else
				{
					/*
					  If this is the latest Assignment that we've kept so far,
					  make it the first that will go in the Record Assignments
					  Buffer.
					 */
					if ((XI64GR(&pAssignDesc->assignPacket, &latestAssignPacket)) ||
						((XI64Equal(&latestAssignPacket, &pAssignDesc->assignPacket)) &&
						 (lastAssign > latestRetained)))
					{
						latestAssignPacket	= pAssignDesc->assignPacket;
						latestRetained		= lastAssign;
						META_PRINT_TRACE_3(
							"trimAssignments: varHandle=%u latestRetained=%u,"
							" latestAssignPacket=%s",
							pAssignDesc->variableHandle,
							latestRetained,
							MetaUtlXi64ToHex(latestAssignPacket, hex64Buffer));
					}
					/*
					  Don't get any more Assignments for this Variable.
					 */
					lastAssign = META_NULL_HANDLE;
				}
			}
		}
		/*
		  Adjust the Context header for the remaining Assignments.
		 */
		pMasterContext->assignListHead.prev = latestRetained;
		if (latestRetained == META_NULL_HANDLE)
		{
			pMasterContext->assignListHead.next = META_NULL_HANDLE;
		}
	}

	/*
	 pMasterContext->firstRecAssign must be <= latestRetained.
	 Pls note that origFirstRecAssign equals pMasterContext->firstRecAssign.
	 If pMasterContext->firstRecAssign < latestRetained, we do not update
	 pMasterContext->firstRecAssign since we want to be able to store late
	 assignments that are received after DEVICEMAN_Free even if their packet
	 number is smaller than the last assignment (if we would have set
	 pMasterContext->firstRecAssign then only the last assignment would have
	 been in the 120 buffer).
	 If pMasterContext->firstRecAssign > latestRetained, we do update
	 pMasterContext->firstRecAssign in order to make sure that in
     updateLinkListAfterTrim the 120 buffer will be udpated as well (next of
	 last assignment is set to null)
    */
	if (latestRetained < origFirstRecAssign)
	{
		pMasterContext->firstRecAssign = latestRetained;
		*pbFirstRecAssignChanged = XTRUE;
	}
	else
	{
		pMasterContext->firstRecAssign = origFirstRecAssign;
	}

	META_PRINT_DEBUG_5(
				   "trimAssignments: %lu Assignments, latest is %lu."
				   " pMasterContext->assignListHead.prev=%lu"
				   " origFirstRecAssign=%lu firstRecAssign=%lu",
				   pMasterContext->numAssigns,
				   latestRetained,
				   pMasterContext->assignListHead.prev,
				   origFirstRecAssign,
				   pMasterContext->firstRecAssign);

	return(META_SUCCESS);
}

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * prepDestPreDivide -- Find Assignments from before Divide Point
 *
 * This function is called from MetaVarDivideRecord above, before it Divides the
 * Assignments and Values Files.  The function removes any Assignments from
 * before the preceding Cut that will no longer be needed, and replicates any
 * that will be needed.  Context, Variable, and Assignment Descriptors are
 * modifed accordingly.
 *
 * INPUTS
 *		pSrcPlayContext			-> Source Play Context Descriptor
 *		pSrcMstrContext			-> Source Master Context Descriptor
 *			cutPointPacketNum		where Source Context will be Divided
 *		pDstMstrContext			-> Destination Master Context Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pSrcMstrContext			the following are set for after the Divide
 *			firstAssign
 *			firstPostCutAssign
 *			oldstPostCutAssign
 *		pDstMstrContext			the following are set for after the Divide,
 *								excluding pre-Divide Assignments to be copied
 *			numAssigns
 *			firstPostCutAssign
 *			oldstPostCutAssign
 *			valueBlockNext
 *			aVarMstrDesc				each Variable Descriptor has following set:
 *				assignListHead.prev		last (pre-Divide) Assignment, if any
 *				latestAssignDesc		last Assignment's Descriptor
 *
 ******************************************************************************/
static META_STATUS prepDestPreDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext)
{
	META_DEBUG_DEFINE_FUNC("prepDestPreDivide");

	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pDstMstrVar;
	VAR_MASTER_DESC			   *pSrcMstrVar;
	ASSIGNMENT_DESC				assignDesc;

	/*
	  Initialize the last Assignment of each Variable in the Destination
	  Context, which will be its pre-Divide Assignment.
	 */
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		pDstMstrVar->assignListHead.prev = META_NULL_HANDLE;
	}

	/*
	  Now get the Assignments and Values Divide Points.
	 */
	if ((metaStatus = findAssignsDivide(pSrcPlayContext,
										pSrcMstrContext,
										pDstMstrContext,
										&pDstMstrContext->numAssigns,
										&assignDesc)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If findAssignsDivide returned a post-Divide Assignment, the Destination
	  Context will end just before that.
	 */
	if (pDstMstrContext->numAssigns != META_NULL_HANDLE)
	{
		pDstMstrContext->numAssigns	   -= META_BASE_HANDLE;
		pDstMstrContext->valueBlockNext	= assignDesc.valueOff;
	}
	/*
	  If findAssignsDivide didn't return a post-Divide Assignment, the
	  Destination Context will contain the entire Source Context.
	 */
	else
	{
		pDstMstrContext->numAssigns		= pSrcMstrContext->numAssigns;
		pDstMstrContext->valueBlockNext	= pSrcMstrContext->valueBlockNext;
	}

	pSrcMstrContext->firstAssign = pDstMstrContext->numAssigns + 1;

	/*
	  If the Assignments and Values buffers were Cut before the Divide Point,
	  or if they hadn't yet been Cut at all, they have been Cut in the
	  Source Context now.  All succeeding Source Assignments will be
	  after this Cut Point.
	 */
	if (pSrcMstrContext->firstPostCutAssign <= pSrcMstrContext->firstAssign)
	{
		pSrcMstrContext->firstPostCutAssign	= pSrcMstrContext->numAssigns + 1;
		pSrcMstrContext->oldstPostCutAssign	= META_NULL_HANDLE;
	}
	/*
	  If the Assignments and Values buffers were Cut after the Divide Point,
	  or if they hadn't yet been Cut at all, they have been Cut in the
	  Destination Context now.  All succeeding Destination Assignments will be
	  after this Cut Point.
	 */
	if (   (pDstMstrContext->firstPostCutAssign > pDstMstrContext->numAssigns)
		|| (pDstMstrContext->firstPostCutAssign <= META_BASE_HANDLE))
	{
		pDstMstrContext->firstPostCutAssign	= pDstMstrContext->numAssigns + 1;
		pDstMstrContext->oldstPostCutAssign	= META_NULL_HANDLE;
	}

	/*
	  Search the Assignment list for each Variable that doesn't yet have a
	  pre-Divide Assignment.
	 */
	pSrcMstrVar = pSrcMstrContext->aVarMstrDesc;
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		if (pDstMstrVar->assignListHead.prev == META_NULL_HANDLE)
		{
			pDstMstrVar->assignListHead.prev = pSrcMstrVar->assignListHead.prev;
			while (pDstMstrVar->assignListHead.prev != META_NULL_HANDLE)
			{
				if ((metaStatus = getAssignDesc(pSrcPlayContext,
												pSrcMstrContext,
												pDstMstrVar->assignListHead.prev,
												&pDstMstrVar->latestAssignDesc)) != META_SUCCESS)
				{
					return(metaStatus);
				}
				if (!XI64GE(&pDstMstrVar->latestAssignDesc.assignPacket, &pSrcMstrContext->cutPointPacketNum))
				{
					META_PRINT_DEBUG_2( "prepDestPreDivide: Variable %u last Pre-Divide Assign %u.",
								  pDstMstrVar->latestAssignDesc.variableHandle,
								  pDstMstrVar->assignListHead.prev);
					break;
				}
				pDstMstrVar->assignListHead.prev = pDstMstrVar->latestAssignDesc.varDLink.prev;
			}
		}
		if (pDstMstrVar->assignListHead.prev == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_0( "prepDestPreDivide: Variable has no Pre-Divide Assign.");
			pDstMstrVar->assignListHead.next = META_NULL_HANDLE;
		}
		pSrcMstrVar++;
	}

	META_PRINT_DEBUG_2( "prepDestPreDivide: Context 0x%lx has last pre-Divide %u.",
				  pDstMstrContext->masterConHandle,
				  pDstMstrContext->numAssigns);
	return(META_SUCCESS);
}
#endif

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * findAssignsDivide --
 *
 * This function is called from prepDestPreDivide above ...
 *
 * INPUTS
 *		pSrcPlayContext			-> Source Play Context Descriptor
 *		pSrcMstrContext			-> Source Master Context Descriptor (open for record)
 *			cutPointPacketNum		where Source Context will be Divided
 *		pDstMstrContext			-> Destination Context Descriptor (open for record)
 *			numAssigns
 *			valueBlockNext
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pPostDivAssign			-> first Assignment after Divide (unless NULL)
 *		pPostDivAssignDesc		-> pPostDivAssign's Assignment (unless NULL)
 *		pDstMstrContext			the following are set for after the Divide
 *			aVarMstrDesc				*some* Variable Descriptors have following:
 *				assignListHead.prev		last (pre-Divide) Assignment
 *				latestAssignDesc		last Assignment's Descriptor
 *
 ******************************************************************************/
static META_STATUS findAssignsDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext,
										 META_ASSIGNMENT		   *pPostDivAssign,
										 ASSIGNMENT_DESC		   *pPostDivAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("findAssignsDivide");

	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pVarMstrDesc;
	ASSIGNMENT_DESC				assignDescs[2];
	ASSIGNMENT_DESC			   *pLowAssignDesc;
	ASSIGNMENT_DESC			   *pHighAssignDesc;
	ASSIGNMENT_DESC			   *pNewAssignDesc;
	ASSIGNMENT_DESC				preHighAssignDesc;
	META_ASSIGNMENT				highAssign;
	META_ASSIGNMENT				lowAssign;
	META_ASSIGNMENT				preHighAssign;
	int							assignsToSearch;
	XI64						accum64;
	XI64						temp64;
	XLONG						tmpHigh;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	pLowAssignDesc	= &assignDescs[0];
	pHighAssignDesc	= &assignDescs[1];

	/*
	  Get the latest Assignment in the Source Context.  If it's from before the
	  Divide Point, then there is no Assignments Divide Point.
	 */
	highAssign = pSrcMstrContext->assignListHead.prev;
	if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, highAssign, pHighAssignDesc)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if (!XI64GE(&pHighAssignDesc->assignPacket, &pSrcMstrContext->cutPointPacketNum))
	{
		META_PRINT_DEBUG_4( "findAssignsDivide(con=0x%lx, pkt=%s): > latest Assignment %u's packet %s.",
					  pSrcMstrContext->masterConHandle,
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer),
					  highAssign,
					  MetaUtlXi64ToHex(pHighAssignDesc->assignPacket, hex64Buffer2));
		if (pPostDivAssign)
		{
			*pPostDivAssign = META_NULL_HANDLE;
		}
		return(META_SUCCESS);
	}

	/*
	  Get the first Assignment in the Source Context.
	 */
	lowAssign = pSrcMstrContext->firstAssign;
	if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, lowAssign, pLowAssignDesc)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  If we can't use the interpolation algorithm, just start from the end of
	  the Assignments.
	 */
	if (XI64GE(&pLowAssignDesc->assignPacket, &pHighAssignDesc->assignPacket))
	{
		META_PRINT_DEBUG_5( "findAssignsDivide(con=0x%lx): first Assignment %u's packet %s >= latest Assignment %u's packet %s!",
					  pSrcMstrContext->masterConHandle,
					  lowAssign,
					  MetaUtlXi64ToHex(pLowAssignDesc->assignPacket, hex64Buffer),
					  highAssign,
					  MetaUtlXi64ToHex(pHighAssignDesc->assignPacket, hex64Buffer2));
	}

	else
	{
		/*
		  Compute the estimated handle of the Assignment aDiv at dividePacket
		  pDiv, by interpolating between the first and latest (highest packet
		  number) Assignments.  We use the current first rather than the one
		  with the lowest packet number, because the latter may be from long
		  before the most recent Cut, which would give a poor estimate.
		  Given
				aFrs, pFrs	-- first Assignment number and packet
				aLat, pLat	-- latest Assignment number and packet
		  and the linear interpolation formula
				(aDiv - aFrs)     (aLat - aFrs)
				-------------  =  ----------------
				(pDiv - pFrs)     (pLat - pFrs)
		  which is equivalent to
						(aLat - aFrs) * (pDiv - pFrs)
				aDiv =	----------------------------- + aFrs
						(pLat - pFrs)
		 */

		XI64SetLong(&accum64, 0, (highAssign - lowAssign));
		XI64Sub(&temp64, &pSrcMstrContext->cutPointPacketNum, &pLowAssignDesc->assignPacket);
		XI64Mul(&accum64, &accum64, &temp64);
		XI64Sub(&temp64, &pHighAssignDesc->assignPacket, &pLowAssignDesc->assignPacket);
		XI64Div(&accum64, &accum64, &temp64);
		XI64GetLong(&accum64, &tmpHigh, &highAssign);
		if (tmpHigh != 0)
		{
			META_PRINT_FATAL_3( "findAssignsDivide(con=0x%lx, pkt=%s): Partial result %s!",
						  pSrcMstrContext->masterConHandle,
						  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer),
						  MetaUtlXi64ToHex(accum64, hex64Buffer2));
			return(META_FAIL_INTERNAL);
		}
		highAssign += lowAssign;
		META_PRINT_DEBUG_3( "findAssignsDivide(con=0x%lx, pkt=%s): target Assignment %u.",
					  pSrcMstrContext->masterConHandle,
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer),
					  highAssign);
		/*
		  Adjust highAssign to make sure that it's in range for the search.
		 */
		if (highAssign <= lowAssign)
		{
			highAssign = lowAssign + 1;
		}
		if (highAssign > pSrcMstrContext->numAssigns)
		{
			highAssign = pSrcMstrContext->numAssigns;
		}
	}

	/*
	  Read in highAssign's Assignment, if we don't already have it.
	 */
	if (highAssign != pSrcMstrContext->assignListHead.prev)
	{
		if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, highAssign, pHighAssignDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		/*
		  If the Assignment has no backward link, but it's not the first in the
		  Context, it was replaced by a later Assignment.  In this case, use the
		  next Assignment.
		 */
		while ((pHighAssignDesc->contextDLink.prev == META_NULL_HANDLE) &&
				(pSrcMstrContext->assignListHead.next != highAssign))
		{
			if (++highAssign > pSrcMstrContext->numAssigns)
			{
				META_PRINT_FATAL_2( "findAssignsDivide(con=0x%lx, pkt=%s): Invalid Assignment at end!",
							  pSrcMstrContext->masterConHandle,
							  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer));
				return(META_FAIL_INTERNAL);
			}
			if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, highAssign, pHighAssignDesc)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		/*
		  If highAssign is the first Assignment in the Context, make this
		  lowAssign and its successor highAssign.
		 */
		if (highAssign == pSrcMstrContext->assignListHead.next)
		{
			lowAssign		= highAssign;
			pNewAssignDesc	= pHighAssignDesc;
			pHighAssignDesc	= pLowAssignDesc;
			pLowAssignDesc	= pNewAssignDesc;
			highAssign		= pLowAssignDesc->contextDLink.next;
			if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, highAssign, pHighAssignDesc)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	/*
	  Read in highAssign's predecessor's Assignment, if we don't already have
	  it.
	 */
	if (lowAssign != pHighAssignDesc->contextDLink.prev)
	{
		lowAssign = pHighAssignDesc->contextDLink.prev;
		if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, lowAssign, pLowAssignDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Move down until pLowAssignDesc is for a lower packet number than
	  dividePacket, or has the lowest packet number in the Context.
	  Keep pHighAssignDesc pointing to the following Assignment in the list.
	 */
	while (XI64GE(&pLowAssignDesc->assignPacket, &pSrcMstrContext->cutPointPacketNum) &&
		   (pLowAssignDesc->contextDLink.prev != META_NULL_HANDLE))
	{
		highAssign		= lowAssign;
		lowAssign		= pLowAssignDesc->contextDLink.prev;
		pNewAssignDesc	= pHighAssignDesc;
		pHighAssignDesc	= pLowAssignDesc;
		pLowAssignDesc	= pNewAssignDesc;
		if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, lowAssign, pLowAssignDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Move up until pHighAssignDesc is for a higher packet number than
	  dividePacket or the same, or has the highest packet number in the Context.
	  As we go, save Assignments as last pre-Divides for their Variables.
	  Leave lowAssign and pLowAssignDesc alone, for the next search below.
	 */
	while (!XI64GE(&pHighAssignDesc->assignPacket, &pSrcMstrContext->cutPointPacketNum) &&
		   (pHighAssignDesc->contextDLink.next != META_NULL_HANDLE))
	{
		if ((pVarMstrDesc = getVarMasterDesc(pDstMstrContext, pHighAssignDesc->variableHandle)) == NULL)
		{
			return(META_FAIL_INVALID_VARIABLE);
		}
		pVarMstrDesc->assignListHead.prev	= highAssign;
		pVarMstrDesc->latestAssignDesc		= *pHighAssignDesc;
		highAssign						= pHighAssignDesc->contextDLink.next;
		if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, highAssign, pHighAssignDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
	}

	/*
	  Print out the pre-Divide Assignments that we have so far.
	 */
	for (pVarMstrDesc = pDstMstrContext->aVarMstrDesc;
		 pVarMstrDesc < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pVarMstrDesc++)
	{
		if (pVarMstrDesc->assignListHead.prev != META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_2( "findAssignsDivide up:   Variable %u last Pre-Divide Assign %u.",
						  pVarMstrDesc->latestAssignDesc.variableHandle,
						  pVarMstrDesc->assignListHead.prev);
		}
	}

	/*
	  If there are Assignments before highAssign that also should be after the
	  Divide Point, put them there.
	 */
	while (highAssign > pSrcMstrContext->firstAssign)
	{
		preHighAssign = highAssign - 1;
		if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, preHighAssign, &preHighAssignDesc)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		if (!XI64GE(&preHighAssignDesc.assignPacket, &pSrcMstrContext->cutPointPacketNum))
		{
			break;
		}
		highAssign			= preHighAssign;
		*pHighAssignDesc	= preHighAssignDesc;
	}

	if (pPostDivAssign)
	{
		*pPostDivAssign = highAssign;
	}
	if (pPostDivAssignDesc)
	{
		*pPostDivAssignDesc = *pHighAssignDesc;
	}

	/*
	  Move down until we reach the one with lowest packet number in the Context,
	  or until we've searched a pre-defined limit of Assignments.  As we go, save
	  Assignments as last pre-Divides for Variables that don't yet have them.
	  Leave pHighAssignDesc alone, as we won't need it any more.
	 */
	assignsToSearch = pSrcMstrContext->numVars * 3;
	while ((assignsToSearch-- > 0) &&
		   (lowAssign != META_NULL_HANDLE))
	{
		if ((pVarMstrDesc = getVarMasterDesc(pDstMstrContext, pLowAssignDesc->variableHandle)) == NULL)
		{
			return(META_FAIL_INVALID_VARIABLE);
		}
		if (pVarMstrDesc->assignListHead.prev == META_NULL_HANDLE)
		{
			pVarMstrDesc->assignListHead.prev	= lowAssign;
			pVarMstrDesc->latestAssignDesc		= *pLowAssignDesc;
			META_PRINT_DEBUG_2( "findAssignsDivide down: Variable %u last Pre-Divide Assign %u.",
						  pVarMstrDesc->latestAssignDesc.variableHandle,
						  lowAssign);
		}
		lowAssign = pLowAssignDesc->contextDLink.prev;
		if (lowAssign != META_NULL_HANDLE)
		{
			if ((metaStatus = getAssignDesc(pSrcPlayContext, pSrcMstrContext, lowAssign, pLowAssignDesc)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	return(META_SUCCESS);
}
#endif
#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * divideBuffers -- Divide the Assignments and Values Buffers
 *
 * This function is called from MetaVarDivideRecord above, before it Divides the
 * Assignments and Values Files.  The function removes any Assignments from
 * before the preceding Cut that will no longer be needed, and replicates any
 * that will be needed.  Context, Variable, and Assignment Descriptors are
 * modifed accordingly.
 *
 * INPUTS
 *		pSrcMstrContext			-> Source Master Context Descriptor
 *		pDstMstrContext			-> Destination Master Context Descriptor, with
 *								the following set for after the Divide
 *			numAssigns
 *			valueBlockNext
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS divideBuffers	(VAR_MASTER_CONTEXT		   *pSrcMstrContext,
									 VAR_MASTER_CONTEXT		   *pDstMstrContext)
{
	META_STATUS					metaStatus;
	META_FILE_OFF				fileDivide;
	XI64						assignMsbLen64;

	/*
	  Divide the Assignments Buffer following the last pre-Divide Assignment.
	 */
	XI64SetLong(&fileDivide, 0, pDstMstrContext->numAssigns);
	XI64SetLong(&assignMsbLen64, 0, pDstMstrContext->assignMsbLen);
	XI64Mul(&fileDivide, &fileDivide, &assignMsbLen64);
	if ((metaStatus = MetaDivideRecordBuffer(pSrcMstrContext->masterConHandle,
											 pDstMstrContext->masterConHandle,
											 pSrcMstrContext->assignsRecBuffer,
											 fileDivide,
											 NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Divide the Values Buffer following the last pre-Divide Assignment.
	 */
	if ((metaStatus = MetaDivideRecordBuffer(pSrcMstrContext->masterConHandle,
											 pDstMstrContext->masterConHandle,
											 pSrcMstrContext->valuesRecBuffer,
											 pDstMstrContext->valueBlockNext,
											 NULL)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}
#endif

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * updAssignsPostDivide -- Update Source Context following Divide
 *
 * This function is called from MetaVarDivideRecord above, after it Divides the
 *
 * INPUTS
 *		pSrcPlayContext			-> Source Play Context Descriptor
 *		pSrcMstrContext			-> Source Master Context Descriptor (open for record)
 *		pDstPlayContext			-> Destination Play Context Descriptor
 *		pDstMstrContext			-> Destination Master Context Descriptor (open for record),
 *								with the following set for after the Divide
 *			assignListHead.prev
 *			aVarMstrDesc				each Variable Descriptor has following set:
 *				assignListHead.prev		last (pre-Divide) Assignment, if any
 *				latestAssignDesc		last Assignment's Descriptor
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pDstMstrContext			the following are set:
 *			firstRecAssign
 *			recAssignsFlushed
 *			aRecAssignBuffer
 *
 ******************************************************************************/
static META_STATUS updAssignsPostDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_PLAY_CONTEXT		   *pDstPlayContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext)
{
	META_DEBUG_DEFINE_FUNC("updAssignsPostDivide");

	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pSrcMstrVar;
	VAR_MASTER_DESC			   *pDstMstrVar;
	ASSIGNMENT_DESC			   *pNewAssign;
	ASSIGNMENT_DESC			   *pNextAssign;
	ASSIGNMENT_DESC			   *pDestAssign;
	ASSIGNMENT_DESC				assignDesc;
	META_ASSIGNMENT				newestKeptAssign;
	META_ASSIGNMENT				oldestKeptAssign;
	META_ASSIGNMENT				assignHandle;
	META_ASSIGNMENT				nextAssign;
	META_ASSIGNMENT				lastCopyAssign;
	META_CONTEXT				copyFromMstrConHandle;
	VAR_MASTER_CONTEXT		   *pCopyFromMstrCon;
	VAR_PLAY_CONTEXT		   *pCopyFromPlayCon;
	META_PACKET_NUM				lastCopyAssignPacket;
	META_PACKET_NUM				valueOffset;
	XI64						valueLength64;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	VAR_PLAY_DESC			   *pVarPlayDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	/*
	  Temporary variables to prevent the chop&save bug of list-head = null
	 */
	META_ASSIGNMENT				firstAfterDividePoint;
	META_ASSIGNMENT				lastAssignmentOfDestination;

	firstAfterDividePoint		= META_NULL_HANDLE;
	lastAssignmentOfDestination = META_NULL_HANDLE;

	/*
	  Now run through the pre-Divide Assignments, saving
		1) the first	-- in assignHandle;
		2) the last		-- in pDstMstrContext->numAssigns;
		3) the latest	-- in pDstMstrContext->assignListHead.prev.
	 */
	assignHandle							= META_MAX_ASSIGN;
	pDstMstrContext->assignListHead.prev	= META_NULL_HANDLE;
	XI64SetLong(&lastCopyAssignPacket, 0, 0);
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		if (pDstMstrVar->assignListHead.prev != META_NULL_HANDLE)
		{
			if (assignHandle > pDstMstrVar->assignListHead.prev)
			{
				assignHandle = pDstMstrVar->assignListHead.prev;
			}
			if (   (pDstMstrContext->numAssigns < pDstMstrVar->assignListHead.prev)
				&& (pDstMstrVar->assignListHead.next != pDstMstrVar->assignListHead.prev))
			{
				pDstMstrContext->numAssigns = pDstMstrVar->assignListHead.prev;
			}
			/*
			  If this Variable's Assignment is
				1)  for a later packet than the latest so far; or
				2)	at the same packet as the latest, but Assigned after;
			  this Variable's is now the latest so far.
			 */
			if (   !XI64GE(&lastCopyAssignPacket, &pDstMstrVar->latestAssignDesc.assignPacket)
				|| (   (XI64Equal(&lastCopyAssignPacket, &pDstMstrVar->latestAssignDesc.assignPacket))
				    && (pDstMstrContext->assignListHead.prev < pDstMstrVar->assignListHead.prev)
				   )
			   )
			{
				pDstMstrContext->assignListHead.prev	= pDstMstrVar->assignListHead.prev;
				lastCopyAssignPacket					= pDstMstrVar->latestAssignDesc.assignPacket;
			}
		}
	}

	META_PRINT_DEBUG_3( "updAssignsPostDivide: pre-Divide Assigns %u:%u, latest %u.",
				  assignHandle,
				  pDstMstrContext->numAssigns,
				  pDstMstrContext->assignListHead.prev);

	/*
	  If there are any pre-Divide Assignments before the Divide Point, get the
	  Source Context ready to add replacements.
	 */
	if (assignHandle < pSrcMstrContext->firstAssign)
	{
		newestKeptAssign						= pSrcMstrContext->assignListHead.prev;
		oldestKeptAssign					= META_NULL_HANDLE;
		pSrcMstrContext->assignListHead.next	= META_NULL_HANDLE;
		pSrcMstrContext->assignListHead.prev	= META_NULL_HANDLE;
		/*
		  Update the Variable Descriptors and pre-Divide Assignments in the
		  Source Context.
		 */
		for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
			 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
			 pDstMstrVar++)
		{
			/*
			  If there is a last pre-Divide Assignment for this Variable, then
			  update the Source Variable Descriptors and Context.
			 */
			if (pDstMstrVar->assignListHead.prev != META_NULL_HANDLE)
			{
				pDestAssign = &pDstMstrVar->latestAssignDesc;
				if ((pSrcMstrVar = getVarMasterDesc(pSrcMstrContext, pDestAssign->variableHandle)) == NULL)
				{
					return(META_FAIL_INTERNAL);
				}

				/*
				  Copy the Source Assignment to a new one.
				 */
				if ((assignHandle = getNewRecAssign(pSrcMstrContext, pDestAssign->assignPacket, XFALSE)) == META_NULL_HANDLE)
				{
					return(META_FAIL_INTERNAL);
				}
				META_PRINT_DEBUG_3( "updAssignsPostDivide: Assignment %u replacing %u in Source Con 0x%lx.",
							  assignHandle,
							  pDstMstrVar->assignListHead.prev,
							  pSrcMstrContext->masterConHandle);
				if ((pNewAssign = getRecAssignPtr(pSrcMstrContext, assignHandle)) == NULL)
				{
					META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Context 0x%lx!",
								  assignHandle,
								  pSrcMstrContext->masterConHandle);
					return(META_FAIL_INTERNAL);
				}
				pNewAssign->assignPacket	= pDestAssign->assignPacket;
				pNewAssign->valueOff		= pSrcMstrContext->valueBlockNext;
				pNewAssign->valueLength		= pDestAssign->valueLength;
				if (pNewAssign->valueLength > 0)
				{
					if (pDstMstrVar->assignListHead.prev >= pSrcMstrContext->firstAssign)
					{
						copyFromMstrConHandle = pSrcMstrContext->masterConHandle;
					}
					else
					{
						copyFromMstrConHandle = pDstMstrContext->masterConHandle;
					}
					if ((metaStatus = MetaCopyRecordBuffer(copyFromMstrConHandle,
														   pSrcMstrContext->masterConHandle,
														   pSrcMstrContext->valuesRecBuffer,
														   pSrcMstrContext->valuesRecBuffer,
														   pNewAssign->valueLength,
														   pDestAssign->valueOff)) != META_SUCCESS)
					{
						return(metaStatus);
					}
					XI64SetLong(&valueLength64, 0, pNewAssign->valueLength);
					XI64Add(&pSrcMstrContext->valueBlockNext, &pSrcMstrContext->valueBlockNext, &valueLength64);
				}
				pNewAssign->variableHandle	= pDestAssign->variableHandle;
				pNewAssign->varDLink.next	= pDestAssign->varDLink.next;
				/*
				  Set this Assignment to be the Variable's first in the Source
				  Context.  And if there was only one Assignment, make it the last.
				  Also adjust firstPostCutAssign.
				 */
				pNewAssign->varDLink.prev		= META_NULL_HANDLE;
				pSrcMstrVar->assignListHead.next	= assignHandle;
				if (pSrcMstrVar->firstPostCutAssign < pSrcMstrContext->firstPostCutAssign)
				{
					pSrcMstrVar->firstPostCutAssign = META_NULL_HANDLE;
				}

				/*
				  If we're also playing this context, adjust the currentAssign.
				 */
				contextOff = 0;
				metaStatus = MetaUtlGetNextPlayContext(pSrcMstrContext->masterConHandle,
													   &contextOff,
													   &playConHandle);
				while(metaStatus == META_SUCCESS)
				{
					/*
					  Get the Play Context, returning failure on error.
					 */
					if ((metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
					{
						return(metaStatus);
					}
					else
					{
						if (pPlayContext->playConHandle != META_NULL_HANDLE)
						{
							/*
							  Get the Play Variable's descriptor, or return failure if invalid handle.
							 */
							if ((pVarPlayDesc = getVarPlayDesc(pPlayContext,
															   pSrcMstrContext,
															   pDestAssign->variableHandle)) == NULL)
							{
								return(META_FAIL_INTERNAL);
							}

							if (pVarPlayDesc->currentAssign == pDstMstrVar->assignListHead.prev)
							{
								pVarPlayDesc->currentAssign = assignHandle;
								META_PRINT_DEBUG_4( "updAssignsPostDivide: Src M.Con 0x%lx P. con 0x%lx Var %u new Current Assign %u.",
											  pSrcMstrContext->masterConHandle,
											  pPlayContext->playConHandle,
								  pNewAssign->variableHandle,
								  assignHandle);
				}
						}
					}
					contextOff++;
					metaStatus = MetaUtlGetNextPlayContext(pSrcMstrContext->masterConHandle,
														   &contextOff,
														   &playConHandle);
				}
				if (pNewAssign->varDLink.next == META_NULL_HANDLE)
				{
					if (pSrcMstrVar->firstPostCutAssign != META_NULL_HANDLE)
					{
						META_PRINT_FATAL_2( "updAssignsPostDivide: Variable has 1 Assign %u, but firstPostCut %u!",
									  assignHandle,
									  pSrcMstrVar->firstPostCutAssign);
						return(META_FAIL_INTERNAL);
					}
					pSrcMstrVar->assignListHead.prev	= assignHandle;
				}
				/*
				  Finally, write out the new Source Assignment.  And if the one we
				  copied from and/or the old First Assignment is/are in the Source
				  Context, invalidate it/them to prevent stale information from
				  messing up future Divides.
				 */
				if ((metaStatus = writeAssignDesc(pSrcMstrContext, assignHandle, pNewAssign)) != META_SUCCESS)
				{
					return(metaStatus);
				}
				if (pDstMstrVar->assignListHead.prev >= pSrcMstrContext->firstAssign)
				{
					if ((pNextAssign = getRecAssignPtr(pSrcMstrContext, pDstMstrVar->assignListHead.prev)) == NULL)
					{
						pNextAssign = &assignDesc;
						if ((metaStatus = getAssignDesc(pSrcPlayContext,
														pSrcMstrContext,
														pDstMstrVar->assignListHead.prev,
														pNextAssign)) != META_SUCCESS)
						{
							return(metaStatus);
						}
					}
					pNextAssign->contextDLink.prev = META_NULL_HANDLE;
					if ((metaStatus = writeAssignDesc(pSrcMstrContext, pDstMstrVar->assignListHead.prev, pNextAssign)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
				if ((pDstMstrVar->assignListHead.next >= pSrcMstrContext->firstAssign) &&
					(pDstMstrVar->assignListHead.next != pDstMstrVar->assignListHead.prev))
				{
					if ((pNextAssign = getRecAssignPtr(pSrcMstrContext, pDstMstrVar->assignListHead.next)) == NULL)
					{
						pNextAssign = &assignDesc;
						if ((metaStatus = getAssignDesc(pSrcPlayContext,
														pSrcMstrContext,
														pDstMstrVar->assignListHead.next,
														pNextAssign)) != META_SUCCESS)
						{
							return(metaStatus);
						}
					}
					pNextAssign->contextDLink.prev = META_NULL_HANDLE;
					if ((metaStatus = writeAssignDesc(pSrcMstrContext,
													  pDstMstrVar->assignListHead.next,
													  pNextAssign)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
				/*
				  If there is a following Assignment to this Variable in the Source
				  Context, adjust its backwards link.  Update it in the Record
				  Assignments Buffer or Variable Descriptor, if it's there.
				 */
				nextAssign = pNewAssign->varDLink.next;
				if (nextAssign != META_NULL_HANDLE)
				{
					if ((pNextAssign = getRecAssignPtr(pSrcMstrContext, nextAssign)) == NULL)
					{
						if (nextAssign == pSrcMstrVar->assignListHead.prev)
						{
							pNextAssign = &pSrcMstrVar->latestAssignDesc;
						}
						else
						{
							pNextAssign = &assignDesc;
							if ((metaStatus = getAssignDesc(pSrcPlayContext,
															pSrcMstrContext,
															nextAssign,
															pNextAssign)) != META_SUCCESS)
							{
								return(metaStatus);
							}
						}
					}
					pNextAssign->varDLink.prev = assignHandle;
					if ((metaStatus = writeAssignDesc(pSrcMstrContext, nextAssign, pNextAssign)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
				/*
				  If the Destination Assignment is the last in the Context, set the
				  pointer accordingly.
				 */
				if (pDstMstrVar->assignListHead.prev == pDstMstrContext->assignListHead.prev)
				{
					oldestKeptAssign = pDestAssign->contextDLink.next;
					META_PRINT_DEBUG_1( "updAssignsPostDivide: oldestKeptAssign = %u.",
								  oldestKeptAssign);
				}
			}
		}
		/*
		  If we copied any Assignments, link them in with the rest of the
		  Source Context.  Allow for the possibility that oldestKeptAssign (of the
		  rest) is in the Record Assignments Buffer or Variable Descriptor.
		 */
		if (oldestKeptAssign != META_NULL_HANDLE)
		{
			if ((pNextAssign = getRecAssignPtr(pSrcMstrContext, oldestKeptAssign)) == NULL)
			{
				pNextAssign = &assignDesc;
				if ((metaStatus = getAssignDesc(pSrcPlayContext,
												pSrcMstrContext,
												oldestKeptAssign,
												pNextAssign)) != META_SUCCESS)
				{
					return(metaStatus);
				}
				if ((pSrcMstrVar = getVarMasterDesc(pDstMstrContext, pNextAssign->variableHandle)) == NULL)
				{
					return(META_FAIL_INVALID_VARIABLE);
				}
				if (oldestKeptAssign == pSrcMstrVar->assignListHead.prev)
				{
					pNextAssign = &pSrcMstrVar->latestAssignDesc;
				}
			}
			if ((pNewAssign = getRecAssignPtr(pSrcMstrContext, pSrcMstrContext->assignListHead.prev)) == NULL)
			{
				META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing last pre-Divide Assignment %u in Context 0x%lx!",
							  pSrcMstrContext->assignListHead.prev,
							  pSrcMstrContext->masterConHandle);
				return(META_FAIL_INTERNAL);
			}
			pNextAssign->contextDLink.prev	= pSrcMstrContext->assignListHead.prev;
			pNewAssign->contextDLink.next	= oldestKeptAssign;
			if ((metaStatus = writeAssignDesc(pSrcMstrContext, oldestKeptAssign, pNextAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			if ((metaStatus = writeAssignDesc(pSrcMstrContext, pSrcMstrContext->assignListHead.prev, pNewAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			pSrcMstrContext->assignListHead.prev = newestKeptAssign;
		}
	}

	/*
	  Set up the Destination Record Assignments Buffer.
	  If the latest Assignment is before the Divide Point, the RAB must start
	  from that Assignment.  First load those before the Divide Point.
	 */
	if (pDstMstrContext->assignListHead.prev < pSrcMstrContext->firstAssign)
	{
		for (assignHandle = pDstMstrContext->assignListHead.prev;
			 assignHandle < pSrcMstrContext->firstAssign;
		 assignHandle++)
	{
			pDstMstrContext->firstRecAssign = assignHandle;
		if ((pDestAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
		{
			META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Context 0x%lx!",
						  assignHandle,
						  pDstMstrContext->masterConHandle);
			return(META_FAIL_INTERNAL);
		}
		pDstMstrContext->firstRecAssign = META_MAX_ASSIGN;
		if ((metaStatus = getAssignDesc(pDstPlayContext,
										pDstMstrContext,
										assignHandle,
										pDestAssign)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		}
		pDstMstrContext->firstRecAssign = pDstMstrContext->assignListHead.prev;
	}
		/*
	  If the latest Assignment is after the Divide Point, the RAB must start
	  from the Divide Point.
		 */
	else
		{
		pDstMstrContext->firstRecAssign = pSrcMstrContext->firstAssign;
	}
	pDstMstrContext->recAssignsFlushed = pSrcMstrContext->firstAssign - META_BASE_HANDLE;

	/*
	  If there are Assignments beyond the Divide Point, initialize their range.
	  Those corresponding to Assignments after the end of the Destination
	  Context will remain null; the null contextDLink.prev will ensure that they
	  are ignored.
	 */
	for (assignHandle = pSrcMstrContext->firstAssign;
		 assignHandle <= pDstMstrContext->numAssigns;
		 assignHandle++)
	{
		if ((pDestAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
		{
			META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Context 0x%lx!",
						  assignHandle,
						  pDstMstrContext->masterConHandle);
			return(META_FAIL_INTERNAL);
		}
		memset(pDestAssign, 0, sizeof(*pDestAssign));
			if ((metaStatus = writeAssignDesc(pDstMstrContext, assignHandle, pDestAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}

	/*
	  Now write into the Record Assignments Buffer those pre-Divide Assignments
	  that are beyond the Divide Point *and* are not first Assignments.  Also
	  update and write the latest Assignment.
	 */
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		/*
		  If this is the latest Assignment in the Destination Context, update
		  its link accordingly.
		 */
		if (pDstMstrVar->assignListHead.prev == pDstMstrContext->assignListHead.prev)
		{
			/*
			  Saving the first assignment after the end of the destination
			  linked list and the last assignment of the destination.
			*/
			firstAfterDividePoint		= pDstMstrVar->latestAssignDesc.contextDLink.next;
			lastAssignmentOfDestination	= pDstMstrContext->assignListHead.prev;

			pDstMstrVar->latestAssignDesc.contextDLink.next = META_NULL_HANDLE;
			/*
			  Copy the Assignment to the Record Assignments Buffer.
			 */
			if ((pDestAssign = getRecAssignPtr(pDstMstrContext, pDstMstrVar->assignListHead.prev)) == NULL)
			{
				META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Destination Context 0x%lx!",
							  pDstMstrVar->assignListHead.prev,
							  pDstMstrContext->masterConHandle);
				return(META_FAIL_INTERNAL);
			}
			*pDestAssign = pDstMstrVar->latestAssignDesc;
		}

		if ((pDstMstrVar->assignListHead.prev >= pSrcMstrContext->firstAssign) &&
			(pDstMstrVar->assignListHead.prev != pDstMstrVar->assignListHead.next))
		{
			pDestAssign = &pDstMstrVar->latestAssignDesc;
			valueOffset = pDestAssign->valueOff;
			pDestAssign->valueOff = pDstMstrContext->valueBlockNext;
			if (pDestAssign->valueLength > 0)
			{
				if ((metaStatus = MetaCopyRecordBuffer(pSrcMstrContext->masterConHandle,
													   pDstMstrContext->masterConHandle,
													   pSrcMstrContext->valuesRecBuffer,
													   pDstMstrContext->valuesRecBuffer,
													   pDestAssign->valueLength,
													   valueOffset)) != META_SUCCESS)
				{
					return(metaStatus);
				}
				XI64SetLong(&valueLength64, 0, pDestAssign->valueLength);
				XI64Add(&pDstMstrContext->valueBlockNext, &pDstMstrContext->valueBlockNext, &valueLength64);
			}
			/*
			  Copy the Assignment to the Record Assignments Buffer.
			 */
			if ((pDestAssign = getRecAssignPtr(pDstMstrContext, pDstMstrVar->assignListHead.prev)) == NULL)
			{
				META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Destination Context 0x%lx!",
							  pDstMstrVar->assignListHead.prev,
							  pDstMstrContext->masterConHandle);
				return(META_FAIL_INTERNAL);
			}
			*pDestAssign = pDstMstrVar->latestAssignDesc;
			/*
			  If there wasn't a first Post-Cut Assignment before, this is it.
			  And if the Context's preceding Assignment was before the cut, this
			  is the oldest after the cut.
			 */
			if (pDstMstrVar->firstPostCutAssign < pDstMstrContext->firstPostCutAssign)
			{
				pDstMstrVar->firstPostCutAssign = pDstMstrVar->assignListHead.prev;
			}
			if (pDestAssign->contextDLink.prev < pDstMstrContext->firstPostCutAssign)
			{
				pDstMstrContext->oldstPostCutAssign = pDstMstrVar->assignListHead.prev;
			}
		}
	}

	/*
	  There may be some Variables whose first Assignments were copied to a
	  position beyond the end of the Destination Context.  Find the last of
	  these.
	 */
	oldestKeptAssign	= pDstMstrContext->assignListHead.next;
	lastCopyAssign		= pDstMstrContext->numAssigns;
	XI64SetLong(&lastCopyAssignPacket, 0, 0);
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		if (pDstMstrVar->assignListHead.next >= pSrcMstrContext->firstAssign)
		{
			/*
			  This Variable's first Assignment has been copied to beyond the end
			  of the Destination Context.  If its Assignment Packet is the
			  greatest so far, or the same but with a higher Assignment number,
			  then it's the "last" and its "next" is the oldest not to copy.
			 */
			if (pDstMstrVar->assignListHead.next == pDstMstrVar->assignListHead.prev)
			{
				pDestAssign = &pDstMstrVar->latestAssignDesc;
			}
			else
			{
				if ((pDestAssign = getRecAssignPtr(pSrcMstrContext, pDstMstrVar->assignListHead.next)) == NULL)
				{
					pDestAssign = &assignDesc;
					if ((metaStatus = getAssignDesc(pSrcPlayContext,
													pSrcMstrContext,
													pDstMstrVar->assignListHead.next,
													pDestAssign)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
			}
			if (   !XI64GE(&lastCopyAssignPacket, &pDestAssign->assignPacket)
				|| (   XI64Equal(&lastCopyAssignPacket, &pDestAssign->assignPacket)
				    && (pDstMstrVar->assignListHead.next > lastCopyAssign)
					)
				)
			{
				lastCopyAssign			= pDstMstrVar->assignListHead.next;
				lastCopyAssignPacket	= pDestAssign->assignPacket;

				/*
				  Storing back the first assignment after the end of the destination
				  linked list if it was set to NULL.
				*/
				if (   lastAssignmentOfDestination == pDstMstrVar->assignListHead.next
					&& pDestAssign->contextDLink.next == META_NULL_HANDLE)
				{
					META_PRINT_DEBUG_1( "updAssignsPostDivide: next link is null. Using stored value %u instead",
								  firstAfterDividePoint);
					oldestKeptAssign		= firstAfterDividePoint;
				}
				else
				{
					oldestKeptAssign		= pDestAssign->contextDLink.next;
				}
			}
		}
	}
	META_PRINT_DEBUG_3( "updAssignsPostDivide: oldestKept %u following pkt %s in Dest Context 0x%lx.",
				  oldestKeptAssign,
				  MetaUtlXi64ToHex(lastCopyAssignPacket, hex64Buffer),
				  pDstMstrContext->masterConHandle);

	/*
	  Now copy all Assignments before oldestKeptAssign.
	 */
	lastCopyAssign							= pDstMstrContext->assignListHead.next;
	newestKeptAssign						= pDstMstrContext->assignListHead.prev;
	pDstMstrContext->assignListHead.next	= META_NULL_HANDLE;
	pDstMstrContext->assignListHead.prev	= META_NULL_HANDLE;
	while (lastCopyAssign != oldestKeptAssign)
	{
		/*
		  The Assignment to be copied may be in either Context.
		 */
		if (lastCopyAssign >= pSrcMstrContext->firstAssign)
		{
			copyFromMstrConHandle	= pSrcMstrContext->masterConHandle;
			pCopyFromMstrCon		= pSrcMstrContext;
			pCopyFromPlayCon		= pSrcPlayContext;
		}
		else
		{
			copyFromMstrConHandle	= pDstMstrContext->masterConHandle;
			pCopyFromMstrCon		= pDstMstrContext;
			pCopyFromPlayCon		= pDstPlayContext;
		}
		/*
		  Get the Assignment, allowing for the possibility that it's in the
		  Record Assignments Buffer.
		 */
		if ((pDestAssign = getRecAssignPtr(pCopyFromMstrCon, lastCopyAssign)) == NULL)
		{
			pDestAssign = &assignDesc;
			if ((metaStatus = getAssignDesc(pCopyFromPlayCon,
											pCopyFromMstrCon,
											lastCopyAssign,
											pDestAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		if ((pDstMstrVar = getVarMasterDesc(pDstMstrContext, pDestAssign->variableHandle)) == NULL)
		{
			return(META_FAIL_INVALID_VARIABLE);
		}
		if (lastCopyAssign == pDstMstrVar->assignListHead.prev)
		{
			pDestAssign = &pDstMstrVar->latestAssignDesc;
		}
		/*
		  Now copy the Assignment to a new one.
		 */
		if ((assignHandle = getNewRecAssign(pDstMstrContext, pDestAssign->assignPacket, XFALSE)) == META_NULL_HANDLE)
		{
			return(META_FAIL_INTERNAL);
		}
		META_PRINT_DEBUG_3( "updAssignsPostDivide: Assignment %u replacing %u in Destination Context 0x%lx.",
					  assignHandle,
					  lastCopyAssign,
					  pDstMstrContext->masterConHandle);
		if ((pNewAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
		{
			META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing Assignment %u in Destination Context 0x%lx!",
						  assignHandle,
						  pDstMstrContext->masterConHandle);
			return(META_FAIL_INTERNAL);
		}
		pNewAssign->assignPacket	= pDestAssign->assignPacket;
		pNewAssign->valueOff		= pDstMstrContext->valueBlockNext;
		pNewAssign->valueLength		= pDestAssign->valueLength;
		if (pNewAssign->valueLength > 0)
		{
			if ((metaStatus = MetaCopyRecordBuffer(copyFromMstrConHandle,
												   pDstMstrContext->masterConHandle,
												   pSrcMstrContext->valuesRecBuffer,
												   pSrcMstrContext->valuesRecBuffer,
												   pNewAssign->valueLength,
												   pDestAssign->valueOff)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			XI64SetLong(&valueLength64, 0, pNewAssign->valueLength);
			XI64Add(&pDstMstrContext->valueBlockNext, &pDstMstrContext->valueBlockNext, &valueLength64);
		}
		pNewAssign->variableHandle	= pDestAssign->variableHandle;
		pNewAssign->varDLink		= pDestAssign->varDLink;
		/*
		  Set this Assignment to be the Variable's first and/or last in the
		  Destination Context, according to what it replaces.
		 */
		if ((pDstMstrVar = getVarMasterDesc(pDstMstrContext, pNewAssign->variableHandle)) == NULL)
		{
			return(META_FAIL_INVALID_VARIABLE);
		}
		if (pDstMstrVar->assignListHead.next == lastCopyAssign)
		{
			pDstMstrVar->assignListHead.next = assignHandle;
		}
		if (pDstMstrVar->assignListHead.prev == lastCopyAssign)
		{
			pDstMstrVar->assignListHead.prev = assignHandle;
		}

		/*
		  Storing back the first assignment after the end of
		  the destination linked list if it was set to NULL.
		*/
		if (   lastAssignmentOfDestination == lastCopyAssign
			&& pDestAssign->contextDLink.next == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_1( "updAssignsPostDivide: next link is null. Using stored value %u instead",
						  firstAfterDividePoint);
			lastCopyAssign = firstAfterDividePoint;
		}
		else
		{
			lastCopyAssign = pDestAssign->contextDLink.next;
		}

		if (pDstMstrVar->assignListHead.prev == assignHandle)
		{
			pDstMstrVar->latestAssignDesc = *pNewAssign;
		}
		/*
		  If there is a following Assignment to this Variable in the
		  Destination Context, adjust its backwards link.  Update it in
		  the Record Assignments Buffer or pre-Divide Assignment, if it's there.
		 */
		nextAssign = pNewAssign->varDLink.next;
		if (nextAssign != META_NULL_HANDLE)
		{
			/*
			  If the following Assignment is in the Source Context, it must be
			  the last pre-Divide and have been copied.
			 */
			if (nextAssign >= pSrcMstrContext->firstAssign)
			{
				nextAssign = pDstMstrVar->assignListHead.prev;
			}
			if ((pNextAssign = getRecAssignPtr(pDstMstrContext, nextAssign)) == NULL)
			{
				if (nextAssign == pDstMstrVar->assignListHead.prev)
				{
					pNextAssign = &pDstMstrVar->latestAssignDesc;
				}
				else
				{
					pNextAssign = &assignDesc;
					if ((metaStatus = getAssignDesc(pDstPlayContext,
													pDstMstrContext,
													nextAssign,
													pNextAssign)) != META_SUCCESS)
					{
						return(metaStatus);
					}
				}
			}
			pNextAssign->varDLink.prev = assignHandle;
			if ((metaStatus = writeAssignDesc(pDstMstrContext, nextAssign, pNextAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	if (oldestKeptAssign < pSrcMstrContext->firstAssign)
	{
		/*
		  If we just copied any Assignments, link them in with the rest of the
		  Destination Context.  Allow for the possibility that oldestKeptAssign (of
		  the rest) is in the Record Assignments Buffer or pre-Divide Assignment.
		 */
		if ((pDstMstrContext->assignListHead.next != META_NULL_HANDLE) &&
			(oldestKeptAssign != META_NULL_HANDLE))
		{
			if ((pNextAssign = getRecAssignPtr(pDstMstrContext, oldestKeptAssign)) == NULL)
			{
				pNextAssign = &assignDesc;
				if ((metaStatus = getAssignDesc(pDstPlayContext,
												pDstMstrContext,
												oldestKeptAssign,
												pNextAssign)) != META_SUCCESS)
				{
					return(metaStatus);
				}
				if ((pDstMstrVar = getVarMasterDesc(pDstMstrContext, pNextAssign->variableHandle)) == NULL)
				{
					return(META_FAIL_INVALID_VARIABLE);
				}
				if (oldestKeptAssign == pDstMstrVar->assignListHead.prev)
				{
					pNextAssign = &pDstMstrVar->latestAssignDesc;
				}
			}
			if ((pNewAssign = getRecAssignPtr(pDstMstrContext, pDstMstrContext->assignListHead.prev)) == NULL)
			{
				META_PRINT_FATAL_2( "updAssignsPostDivide: Error accessing last pre-Divide Assignment %u in Context 0x%lx!",
							  pDstMstrContext->assignListHead.prev,
							  pDstMstrContext->masterConHandle);
				return(META_FAIL_INTERNAL);
			}
			pNextAssign->contextDLink.prev	= pDstMstrContext->assignListHead.prev;
			pNewAssign->contextDLink.next	= oldestKeptAssign;
			if ((metaStatus = writeAssignDesc(pDstMstrContext, oldestKeptAssign, pNextAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			if ((metaStatus = writeAssignDesc(pDstMstrContext, pDstMstrContext->assignListHead.prev, pNewAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
		/*
		  If we didn't copy any Assignments, just restore the old links.
		 */
		else
		{
			pDstMstrContext->assignListHead.next = oldestKeptAssign;
		}
		pDstMstrContext->assignListHead.prev = newestKeptAssign;
	}

	/*
	  Update the Variable Descriptors and pre-Divide Assignments in the
	  Destination Context.
	 */
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		/*
		  If there aren't any pre-Divide Assignments for this Variable, then set
		  the Destination Variable Descriptor accordingly.
		 */
		assignHandle = pDstMstrVar->assignListHead.prev;
		if (assignHandle == META_NULL_HANDLE)
		{
			pDstMstrVar->assignListHead.next	= META_NULL_HANDLE;
			pDstMstrVar->firstPostCutAssign		= META_NULL_HANDLE;
		}
		/*
		  If there is a last pre-Divide Assignment for this Variable, then
		  update the Destination Variable Descriptors and Context.
		 */
		else
		{
			/*
			  Set this Assignment to be the Variable's last in the Destination
			  Context.  Init the first post-Cut if it follows.
			 */
			if ((pDestAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
			{
				pDestAssign = &pDstMstrVar->latestAssignDesc;
			}
			pDestAssign->varDLink.next = META_NULL_HANDLE;
			if (pDstMstrVar->firstPostCutAssign > assignHandle)
			{
				pDstMstrVar->firstPostCutAssign = META_NULL_HANDLE;
			}
			/*
			  Finally, write out the new/updated Assignment.
			 */
			if ((metaStatus = writeAssignDesc(pDstMstrContext, assignHandle, pDestAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	return(META_SUCCESS);
}
#endif
/******************************************************************************
 *
 * getContextAssignDesc -- return an Assignment Descriptor
 *
 * This function fetches an Assignment Descriptor, returning it to the caller,
 * getting and releasing the Context in the process.
 *
 * This function only gets and releases the Context, the remainder of the work
 * being handled by getAssignDesc.
 *
 * INPUTS
 *		playConHandle		Play Context handle
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor returned,
 *						failure status if not
 *		pAssignDesc			Assignment Descriptor, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getContextAssignDesc	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 ASSIGNMENT_DESC	   *pAssignDesc)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc);

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));
}

/******************************************************************************
 *
 * setCurrentPosition -- set the Context's Current Position
 *
 * This function sets the Meta Data Current Position to the Packet Number
 * specified, or to the end of the Context.  The Context and all of its
 * Variables are updated accordingly.
 *
 * INPUTS
 *		playConHandle		Play Context to be advanced
 *		packetNumber		new Play Packet Number
 *
 * OUTPUTS
 *		returns			Success if the Current Position has been set,
 *						Failure if not
 *
 ******************************************************************************/
static META_STATUS setCurrentPosition	(META_CONTEXT			playConHandle,
										 META_PACKET_NUM		packetNumber)
{
	META_DEBUG_DEFINE_FUNC("setCurrentPosition");

	META_STATUS				status;
	META_STATUS				newStatus;
	META_STATUS				statusToReturn;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	PLAY_CONTEXT_INFO	    playConInfo;
	MASTER_CONTEXT_INFO	    masterConInfo;
	XBOOL					bReportError;
	XBOOL					bCurrentPosMoved;
	META_TIME				errorTime;
	META_MIT_ASSIGN_MBLOCK	assignMblock;
	ASSIGNMENT_DESC			assignDesc;
	META_PACKET_NUM			packetToMove;
	META_PACKET_NUM			maxPacketBetweenSetPacket;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	bReportError = XFALSE;
	bCurrentPosMoved = XFALSE;
	statusToReturn = META_SUCCESS;
	XI64SetLong(&maxPacketBetweenSetPacket, 0 ,MAX_PACKETS_BETWEEN_SET_PACKET);

	META_PRINT_DEBUG_2(
				  "setCurrentPosition : playCon=0x%lx, packetNumber=%s",
				  playConHandle,
				  MetaUtlXi64ToHex(packetNumber, hex64Buffer));

	/*
	  Get the Play Context Info, returning failure on error.
	 */
	status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext);
	}
	else if (playConInfo.playType != META_PLAYBACK_CLIENT)
	{

		META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
		bReportError = XTRUE;
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	}
	else if (playConInfo.playType != META_PLAYBACK_CLIENT)
	{
		META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
		bReportError = XTRUE;
	}

	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		status = MetaUtlGetMasterContextInfo(
									playConInfo.masterConHandle,
									XFALSE,
									&masterConInfo);

		/* YR - should we report error????? */
	}

	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		pPlayContext->firstChanged = META_NULL_HANDLE;

#ifdef META_MFS_PLATFORM
		/*
		  Call getBoundaries here and store it in descriptor
		 */
		META_PRINT_TRACE_0( "setCurrentPosition : calling MetaMfsGetPlaybackBoundaries");
		status = MetaMfsGetPlaybackBoundaries (pPlayContext->playConHandle,
											   XTRUE,
											   NULL,
											   NULL,
											   &(pPlayContext->startPkt),
											   NULL,
											   &(pPlayContext->endPkt),
											   NULL);
#else
		XI64SetLong(&pPlayContext->startPkt, 0 ,0);
		MetaUtlSetInvalidUI64(&pPlayContext->endPkt);
#endif
		/*
		  In new format, start looking in the correct mblock if the mblock of
		  packetNumber is different from the mblock of the
		  pPlayContext->currentPacket
		 */
		if (	(status == META_SUCCESS)
			&&  (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		   )
		{
			status = MetaMitGetAssignMblockByPacket(playConHandle,
													packetNumber,
													&assignMblock);

			if (status == META_SUCCESS)
			{
				/* If this mblock is GCed this is an error */
				if (   (assignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
					|| ((assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0)
				   )
				{
					META_PRINT_ERROR_0(
						"setCurrentPosition: no valid mblock");

					status = META_FAIL_INTERNAL;
				}
			}

			if (status == META_SUCCESS)
			{
				if(		(pPlayContext->currentPos.next == META_NULL_HANDLE)
					&&	(pPlayContext->currentPos.prev == META_NULL_HANDLE)
				  )
				{
					META_PRINT_FATAL_1( "setCurrentPosition: pPlayContext->currentPos.next in Null,"
						" and pPlayContext->currentPos.prev is Null. playConHandle is: 0x%lx",
						playConHandle);
					META_ASSERT;
				}

                /*	If the currentPos is in a different mblock than “packetNumber”, start searching from:
		                If "packetNumber" is AFTER the currentPos: start searching from “packetNumber” mblock.
		                If "packetNumber" is BEFORE the currentPos: goto the “packetNumber“ mblock ONLY if it
							is a "big" jump (>maxPacketBetweenSetPacket),
							if it regular rewind start searching from current position */
				XI64Sub(&packetToMove, &pPlayContext->currentPacket, &packetNumber);
				if	(	(	(pPlayContext->currentPos.next == META_NULL_HANDLE)
						 &&	(	(pPlayContext->currentPos.prev < assignMblock.firstAssign)
							||	(	(assignMblock.numAssigns != META_INVALID_NUM_ENTRIES)
								&&	(pPlayContext->currentPos.prev >
										(assignMblock.firstAssign + assignMblock.numAssigns - 1))
								&&	(!XI64GR(&maxPacketBetweenSetPacket, &packetToMove)) /* not regluar setPosiont, but a jump */
								)
							)
				    	)
					||	(	(pPlayContext->currentPos.next != META_NULL_HANDLE)
						&&	(	(pPlayContext->currentPos.next < assignMblock.firstAssign)
							||	(	(assignMblock.numAssigns != META_INVALID_NUM_ENTRIES)
								&&	(pPlayContext->currentPos.next >
						  				(assignMblock.firstAssign + assignMblock.numAssigns - 1))
								&&	(!XI64GR(&maxPacketBetweenSetPacket, &packetToMove)) /* not regluar setPosiont, but a jump */
						  		)
							)
		   		    	)
		   			)
				{
					META_PRINT_DEBUG_0( "setCurrentPosition : setting bCurrentPosMoved=XTRUE");
					pPlayContext->currentPos.next = assignMblock.firstAssign;

					bCurrentPosMoved = XTRUE;

					status = getAssignDesc(pPlayContext,
										   pMasterContext,
										   pPlayContext->currentPos.next,
										   &assignDesc);

					/* YR - should we report error????? */
					if (status == META_SUCCESS)
					{
						pPlayContext->currentPos.prev =
												assignDesc.contextDLink.prev;
					}
					else
					{
						META_PRINT_ERROR_2(
									  "setCurrentPosition : getAssignDesc failed"
									  " for assignHandle=%lu, StatusCode=0x%x",
									  pPlayContext->currentPos.next,
									  status);
					}
				}
			}
		}

		/*
		  If we jumped to a diffrent MBLOCK than the MBLOCK of the previous
		  position (pPlayContext->currentPacket), we need to call
		  moveCurrentForward because by definition the new position is greater
		  than the refreshPacket of the new MBLOCK.
		*/
		if (    (status == META_SUCCESS)
			&& (   (XI64GE(&packetNumber, &pPlayContext->currentPacket))
			    || (XTRUE == bCurrentPosMoved)
			   )
		   )
		{
			/*
			  Update the Current Packet Number and move the Current Position forward
			  accordingly.
			 */
			pPlayContext->currentPacket = packetNumber;
			status = moveCurrentForward(pPlayContext, pMasterContext);
			/* any error is fatal so report it */
			if (status != META_SUCCESS)
			{
				META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
				bReportError = XTRUE;
			}
		}
		else if (status == META_SUCCESS)
		{
			/*
			  Return error if the position is before the current Cut Point.
			  This error is not fatal so do not report it.
			 */
			if (!XI64GE(&packetNumber, &pMasterContext->cutPointPacketNum))
			{
				META_PRINT_WARN_2( "setCurrentPosition: Packet %s; Cut Point %s!",
							  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
							  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
				status = META_FAIL_INVALID_PACKET_NUM;

			}

			if (status == META_SUCCESS)
			{
				/*
				  Update the Current Packet Number and move the Current Position backward
				  accordingly.
				 */
				pPlayContext->currentPacket = packetNumber;
				status = moveCurrentBackward(pPlayContext, pMasterContext);
				/* any error is fatal so report it */
				if (status != META_SUCCESS)
				{
					META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
					bReportError = XTRUE;
				}
			}
		}
	}
	else if (playConInfo.playType != META_PLAYBACK_CLIENT)
	{
		META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
		bReportError = XTRUE;
	}

	if (pPlayContext->bSetPositionCalled == XFALSE)
	{
		pPlayContext->bSetPositionCalled = XTRUE;
	}

	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		/*
		  If there are any changed Current Assignments, make sure that their Values
		  are within the Playback Window.
		 */
		if (pPlayContext->firstChanged != META_NULL_HANDLE)
		{
			status = windowCurrentRange(pPlayContext, pMasterContext);
			/* any error is fatal so report it */
			if (status != META_SUCCESS)
			{
				META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
				bReportError = XTRUE;
			}
		}
	}

	/*
	  Call the notification functions for each Variable in the Changed list.
	 */
	if (	(status == META_SUCCESS)
		&&	(playConInfo.playType != META_PLAYBACK_CLIENT)
		)
	{
		while(		(pPlayContext->firstChanged != META_NULL_HANDLE)
				&&	(status == META_SUCCESS)
			 )
		{
			if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, pPlayContext->firstChanged)) == NULL)
			{
				status = META_FAIL_INTERNAL;
				META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
				bReportError = XTRUE;
			}
			if (status == META_SUCCESS)
			{
				status = notifyChangedAssign(pPlayContext,
											  pMasterContext,
											  pPlayContext->firstChanged,
											  pVarPlayDesc);
				if (status != META_SUCCESS)
				{
					META_PRINT_DEBUG_1( "setCurrentPosition notifyChangedAssign failed status =%d", status);
				}
			}
			if (status == META_SUCCESS)
			{
				/*
				  Move on to the next Variable in the Changed list.  We've finished if
				  the "next" is this same Variable.
				 */
				if (pPlayContext->firstChanged != pVarPlayDesc->nextChanged)
				{
					pPlayContext->firstChanged = pVarPlayDesc->nextChanged;
				}
				else
				{
					pPlayContext->firstChanged = META_NULL_HANDLE;
				}
				pVarPlayDesc->nextChanged = META_NULL_HANDLE;
			}
			else
			{
				META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
				bReportError = XTRUE;
			}
		}

		if (	(META_SUCCESS == status)
			&&	(XTRUE == bCurrentPosMoved)
		   )
		{
			updateAssignInEffect(pMasterContext,
								 pPlayContext);
		}

	}

	newStatus = releaseContext(playConInfo.masterConHandle, status, XTRUE);
	if (newStatus != META_SUCCESS)
	{
		META_PRINT_DEBUG_0( "setCurrentPosition setting bReportError=XTRUE");
		bReportError = XTRUE;
	}

	/*	get time from offset - but meta_ind calls semaphore so release it first
		above.
	*/
	if (bReportError == XTRUE)
	{
		/* return the "last" bad status if there was */
		if (newStatus != META_SUCCESS)
		{
			statusToReturn = newStatus;
		}
		else
		{
			statusToReturn = status;
		}


		if (MetaIndexGetTime(playConHandle, packetNumber, &errorTime) != META_SUCCESS)
		{
			/* we need time as it is a parameter to MetaReportPlayError, but it is really
			not currently used in darwin or xtv6, so if we don't get it properly, pass it as 0 */
			META_PRINT_DEBUG_0("Got bad status from MetaIndexGetTime, setting time to 0");
			XI64SetLong(&errorTime,0,0);
		}

		MetaReportPlayError(	playConHandle,
								META_ERROR_CONTEXT_FAILURE,
								statusToReturn,
								packetNumber,
								errorTime
								);
	}

	return(statusToReturn);
}

/******************************************************************************
 *
 * updateAssignInEffect -
 *
 * In case of a jump in position to  a new mblock, we may end in  a situation
 * in which there is no assignment in effect for some variable but the current
 * assignment and lastOrigNotifiedPkt are not invalid since we didn't go over
 * the link list but jump directly to a new mblock
 *
 * INPUTS
 *		pMasterContext	Master Context
 *		pPlayContext		Play Context
 *
 * OUTPUTS
 *		void
 *
 ******************************************************************************/
static void updateAssignInEffect(	VAR_MASTER_CONTEXT	   *pMasterContext,
									VAR_PLAY_CONTEXT	   *pPlayContext)
{
	META_DEBUG_DEFINE_FUNC("updateAssignInEffect");

	VAR_PLAY_DESC		       *pVarPlayDesc;
	int							i;


	for (i = 0; i < pMasterContext->numVars; ++i)
	{
		pVarPlayDesc = &(pPlayContext->aVarPlayDesc[i]);

	   /*
                If lastOrigNotifiedPkt < currentPacket, it means that we jumped
                and didn't go over the linked list and thus pVarPlayDesc's fields
                were not updated. In addition there are no assignments in effect
                for this variable in the currentPacket and thus we invalidate
                them now.
 	      */
		if(XI64GR(&(pVarPlayDesc->lastOrigNotifiedPkt), &(pPlayContext->currentPacket)))
		{
			META_PRINT_DEBUG_1(	"updateAssignInEffect: Invalidateing pVarPlayDesc"
								"for VarHandle=%u",
								i+1);
#ifdef META_AD_SMART
			pVarPlayDesc->nextOfCurrentAssign = META_NULL_HANDLE;
			MetaUtlSetInvalidUI64(&(pVarPlayDesc->currentAssignPacket));
#endif
			pVarPlayDesc->currentAssign = META_NULL_HANDLE;

			MetaUtlSetInvalidUI64(&(pVarPlayDesc->lastOrigNotifiedPkt));
		}
	}

	return;
}

/******************************************************************************
 *
 * moveCurrentForward -- move the Current Position forward
 *
 * This function moves the Current Position forward to a point determined by the
 * current packet number.  Each Variable whose Value changes is added to the
 * Changed list, and its Current Assignment updated.
 *
 * INPUTS
 *		pPlayContext			Play Context Descriptor
 *			currentPos			Current Position before moving forward
 *			currentPacket		packet number for setting Current Position
 *			firstChanged		initial pointer for changed Variables list
 *		pMasterContext			Master Context Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Current Position has been set,
 *						failure status if not
 *		pPlayContext
 *			currentPos			set to new Current Position
 *			firstChanged		changed Variables added to list
 *
 ******************************************************************************/
static META_STATUS moveCurrentForward	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("moveCurrentForward");

	META_STATUS				status;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	ASSIGNMENT_DESC			assignDesc;
	META_ASSIGNMENT			numOfAssigns;
	META_ASSIGNMENT			counter=0;
	XBOOL					bCurPosWasUpdated;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	bCurPosWasUpdated = XFALSE;

	numOfAssigns = pMasterContext->numAssigns - pMasterContext->firstAssign + 1;

	while (pPlayContext->currentPos.next != META_NULL_HANDLE)
	{
		/* fix for Directv CQ#139454 (ported from SkyLA CQ#107188)for recording with loops on assignments*/
		if (counter > numOfAssigns)
		{
			META_PRINT_DEBUG_0( "moveCurrentForward: infinite loop, returning");
			return(META_FAIL_INTERNAL);
		}
		counter++;

		/*
		  Get the next Assignment.  On error, or if it's after the new Current
		  Position, break out of the loop.
		 */
		if ((status = getAssignDesc(pPlayContext,
									pMasterContext,
									pPlayContext->currentPos.next,
									&assignDesc)) != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
				 "moveCurrentForward : getNextContextAssign for"
				 " assignHandle=%lu failed, statusCode=0x%x",
				 pPlayContext->currentPos.next,
				 status);

			return(status);
		}

		if (XI64GR(&assignDesc.assignPacket, &pPlayContext->currentPacket))
		{
			META_PRINT_TRACE_2(
						   "Breaking moveCurrentForward loop,"
						   " pPlayContext->currentPacket=%s, pPlayContext->currentPos.next=%u,",
						   MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer),
						   pPlayContext->currentPos.next);
			break;
		}
		/*
		  This Assignment is before the new Current Position, so make it the
		  Variable's Current Assignment.
		 */
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, assignDesc.variableHandle)) == NULL)
		{
			META_PRINT_ERROR_0(
						 "moveCurrentForward : getVarPlayDesc returns NULL, bExit routine.");
			return(META_FAIL_INTERNAL);
		}
		pVarPlayDesc->currentAssign = pPlayContext->currentPos.next;
#ifdef META_AD_SMART
		pVarPlayDesc->currentAssignPacket = assignDesc.assignPacket;
		/*	updating nextOfCurrentAssign, using a function since next maybe NULL (if it is the last assignment in the mblock),
			the function getNextCachedAssign, looks for the 1st in the next mblock in case, the current is the last of this mblock */
		status = getNextCachedAssign(pPlayContext,
							pMasterContext,
							assignDesc.variableHandle,
							assignDesc.varDLink.next,
							assignDesc.assignPacket,
							&(pVarPlayDesc->nextOfCurrentAssign),
							NULL);
		if ((status!= META_SUCCESS) && (status!=META_FAIL_DATA_NOT_IN_BUFFER) && (status!=META_WARN_AFTER_END))
		{
			META_PRINT_ERROR_4(
				"getNextCachedAssign failed for pPlayContext=%#ux, var=%u, next assignHandle=%u , statusCode=0x%lx",
				pPlayContext->playConHandle,
				assignDesc.variableHandle,
				assignDesc.varDLink.next,
				status);

			return(status);
		}
#endif
		/*
		  Add the Variable to the Changed list, if it isn't already on it.
		 */
		if (pVarPlayDesc->nextChanged == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_3( "moveCurrentForward (con=0x%lx): Variable=%u added to Changed List, currentPos.next=%lu.",
						  pPlayContext->playConHandle,
						  assignDesc.variableHandle,
						  pPlayContext->currentPos.next);
			/*
			  Make nextChanged point to the next on the list, or this Variable
			  if it's the first one.
			 */
			if (pPlayContext->firstChanged != META_NULL_HANDLE)
			{
				pVarPlayDesc->nextChanged = pPlayContext->firstChanged;
			}
			else
			{
				pVarPlayDesc->nextChanged = assignDesc.variableHandle;
			}
			pPlayContext->firstChanged = assignDesc.variableHandle;
		}
        else
        {
			META_PRINT_DEBUG_4(
                           "moveCurrentForward (con=0x%lx): pVarPlayDesc->nextChanged=%u"
                           " variableHandle=%u already added to Changed List, currentPos.next=%lu.",
						   pPlayContext->playConHandle,
                           pVarPlayDesc->nextChanged,
						   assignDesc.variableHandle,
						   pPlayContext->currentPos.next);
        }
		/*
		  Advance the Current Position and continue.
		 */
		pPlayContext->currentPos.prev = pPlayContext->currentPos.next;
		bCurPosWasUpdated = XTRUE;


		if ((status = getNextContextAssign (
						pPlayContext,
						pMasterContext,
						pPlayContext->currentPos.prev,
						&(pPlayContext->currentPos.next))) != META_SUCCESS)
		{
			META_PRINT_ERROR_2(
						 "moveCurrentForward : getNextContextAssign for"
						 " assignHandle=%lu failed, statusCode=0x%x",
						 pPlayContext->currentPos.prev,
						 status);
			return(status);
		}
	}

    META_PRINT_DEBUG_2(
                   "moveCurrentForward (con=0x%lx): bExiting loop."
                   "pPlayContext->currentPos.next=0x%lx",
                   pPlayContext->playConHandle,
                   pPlayContext->currentPos.next);

	/*
		If (counter == 1), that means we broke out of the while loop without
		even updating the current position.
		If MetaVarUpdateCurrentPos was called previous to this function, it is
		possible that pPlayContext->currentPos.next was updated to a value
		that is outside the boundaries.
		Check here that if it is outside the boundaries, put it back to NULL

		The second condition in the "if" is necessary since it is the
		condition above of the "while" loop which ensures that assignDesc has
		a value.
	*/
	if (	(bCurPosWasUpdated == XFALSE)
		&&	(pPlayContext->currentPos.next != META_NULL_HANDLE)
		&&	(pPlayContext->currentPos.prev != META_NULL_HANDLE)
	   )
	{
		if (	(XI64GR(&(pPlayContext->startPkt),&assignDesc.assignPacket))
		   ||	(XI64GE(&assignDesc.assignPacket, &(pPlayContext->endPkt)))
		   )
		{
			pPlayContext->currentPos.next = META_NULL_HANDLE;
		}
		META_PRINT_DEBUG_3(
			"moveCurrentForward: from if(bCurPosWasUpdated == XFALSE): "
			"currentPos.prev=%lu (pkt=%s), currentPos.next=%lu",
			pPlayContext->currentPos.prev,
			MetaUtlXi64ToHex(assignDesc.assignPacket, hex64Buffer),
			pPlayContext->currentPos.next);
	}


	return(META_SUCCESS);
}

/******************************************************************************
 *
 * moveCurrentBackward -- move the Current Position backward
 *
 * This function moves the Current Position backward to a point determined by the
 * current packet number.  Each Variable whose Value changes is added to the
 * Changed list, and its Current Assignment updated.
 *
 * INPUTS
 *		pPlayContext			Play Context Descriptor
 *			currentPos			Current Position before moving forward
 *			currentPacket		packet number for setting Current Position
 *			firstChanged		initial pointer for changed Variables list
 *		pMasterContext			Master Context Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Current Position has been set,
 *						failure status if not
 *		pPlayContext
 *			currentPos			set to new Current Position
 *			firstChanged		changed Variables added to list
 *
 ******************************************************************************/
static META_STATUS moveCurrentBackward	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("moveCurrentBackward");

	META_STATUS				status;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	ASSIGNMENT_DESC			assignDesc;
	META_ASSIGNMENT			numOfAssigns;
	META_ASSIGNMENT			counter=0;
	XBOOL					bCurPosWasUpdated;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	bCurPosWasUpdated = XFALSE;

	numOfAssigns = pMasterContext->numAssigns - pMasterContext->firstAssign + 1;

	while (pPlayContext->currentPos.prev != META_NULL_HANDLE)
	{
		/* fix for Directv CQ#139454 (ported from SkyLA CQ#107188)for recording with loops on assignments*/
		if (counter > numOfAssigns)
		{
			META_PRINT_DEBUG_0( "moveCurrentBackward: infinite loop, returning");
			return(META_FAIL_INTERNAL);
		}
		counter++;

		/*
		  Get the preceding Assignment.  On error, or if it's before the new
		  Current Position, break out of the loop.
		 */
		if ((status = getAssignDesc(pPlayContext,
									pMasterContext,
									pPlayContext->currentPos.prev,
									&assignDesc)) != META_SUCCESS)
		{
			return(status);
		}
		if (XI64GE(&pPlayContext->currentPacket, &assignDesc.assignPacket))
		{
			break;
		}
		/*
		  This Assignment is after the new Current Position, so set its
		  Variable's Current Assignment to the preceding one for that Variable.
		 */
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, assignDesc.variableHandle)) == NULL)
		{
			return(META_FAIL_INTERNAL);
		}

		pVarPlayDesc->currentAssign = assignDesc.varDLink.prev;
#ifdef META_AD_SMART
		/* reseting the packet number since we don't have its value, the packet number is relevant only if nextOfCurrentAssign is null */
		pVarPlayDesc->currentAssignPacket = Zero64;
		pVarPlayDesc->nextOfCurrentAssign = pPlayContext->currentPos.prev;
#endif

		if(pVarPlayDesc->currentAssign == META_NULL_HANDLE)
		{
			MetaUtlSetInvalidUI64(&(pVarPlayDesc->lastOrigNotifiedPkt));
		}
		bCurPosWasUpdated = XTRUE;

		/*
		  Add the Variable to the Changed list, if it isn't already on it.
		 */
		if (pVarPlayDesc->nextChanged == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_1( "moveCurrentBackward: Variable %u added to Changed List.",
						  assignDesc.variableHandle);
			/*
			  Make nextChanged point to the next on the list, or this Variable
			  if it's the first one.
			 */
			if (pPlayContext->firstChanged != META_NULL_HANDLE)
			{
				pVarPlayDesc->nextChanged = pPlayContext->firstChanged;
			}
			else
			{
				pVarPlayDesc->nextChanged = assignDesc.variableHandle;
			}
			pPlayContext->firstChanged	= assignDesc.variableHandle;
		}
		/*
		  Move the Current Position back and continue.
		 */
		pPlayContext->currentPos.next = pPlayContext->currentPos.prev;

		if ((status = getPrevContextAssign (
						pPlayContext,
						pMasterContext,
						pPlayContext->currentPos.next,
						&(pPlayContext->currentPos.prev))) != META_SUCCESS)
		{
			return(status);
		}
	}

	/*
		If (bCurPosWasUpdated == XFALSE), that means we broke out of the while
		loop without even updating the current position.
		If MetaVarUpdateCurrentPos was called previous to this function, it is
		possible that pPlayContext->currentPos.prev was updated to a value
		that is outside the boundaries.
		Check here that if it is outside the boundaries, put it back to NULL.

		The second condition in the "if" is necessary since it is the
		condition above of the "while" loop which ensures that assignDesc has
		a value.

		CQ206311
		add (pPlayContext->currentPos.next != META_NULL_HANDLE) to make sure
		that both currentPos.next & currentPos.prev are NULL
	*/
	if (	(bCurPosWasUpdated == XFALSE)
		&&	(pPlayContext->currentPos.prev != META_NULL_HANDLE)
		&&	(pPlayContext->currentPos.next != META_NULL_HANDLE)
	   )
	{
		if (	(XI64GR(&(pPlayContext->startPkt),&assignDesc.assignPacket))
		   ||	(XI64GE(&assignDesc.assignPacket, &(pPlayContext->endPkt)))
		   )
		{
			pPlayContext->currentPos.prev = META_NULL_HANDLE;
		}

        META_PRINT_DEBUG_3( "moveCurrentBackward: from if(bCurPosWasUpdated == XFALSE): currentPos.prev=%lu (pkt=%s), currentPos.next=%lu",
				pPlayContext->currentPos.prev,
				MetaUtlXi64ToHex(assignDesc.assignPacket, hex64Buffer),
				pPlayContext->currentPos.next);
		}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * windowCurrentRange -- window buffers for Current Position
 *
 * This function finds the range of the Current Assignments, and windows the
 * Playback Assignment and Values Buffers to cover them as well as possible.
 *
 * INPUTS
 *		pPlayContext			Play Context Descriptor
 *			currentAssignStart	set for previous Current Range
 *			currentAssignEnd
 *		pMasterContext			Master Context Descriptor
 *
 * OUTPUTS
 *		pPlayContext
 *			currentAssignStart	set for new Current Range
 *			currentAssignEnd
 *			currentValueStart
 *			currentValueEnd
 *
 ******************************************************************************/
static META_STATUS windowCurrentRange	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext)
{
	META_STATUS				status;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC			assignDesc;
	META_ASSIGNMENT			firstCurrentAssign;
	META_ASSIGNMENT			lastCurrentAssign;
	META_FILE_OFF			fileOffset;
	XI64					temp64;
	XI64					assignMsbLen64;

	/*
	  Go through all of the Variables, finding the ones with the first and last
	  Current Assignments.
	 */
	firstCurrentAssign	= META_MAX_ASSIGN;
	lastCurrentAssign	= pMasterContext->firstAssign;
	for (pVarMstrDesc = pMasterContext->aVarMstrDesc,
		 pVarPlayDesc = pPlayContext->aVarPlayDesc;
		 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
		 pVarMstrDesc++,pVarPlayDesc++)
	{
		if (pVarPlayDesc->currentAssign != META_NULL_HANDLE)
		{
			/*
			  If this Variable's Current Assignment is the latest that we've
			  seen, and not the Variable's first, make it the Context's "last".
			 */
			if ((pVarPlayDesc->currentAssign > lastCurrentAssign) &&
				(pVarPlayDesc->currentAssign != pVarMstrDesc->assignListHead.next))
			{
				lastCurrentAssign = pVarPlayDesc->currentAssign;
			}
			/*
			  If this Variable's Current Assignment is the earliest that we've
			  seen, make it the "first".
			 */
			if (pVarPlayDesc->currentAssign < firstCurrentAssign)
			{
				firstCurrentAssign = pVarPlayDesc->currentAssign;
			}
		}
	}

	/*
	  If there are *no* Current Assignments, then we're all done.
	 */
	if (firstCurrentAssign >= META_MAX_ASSIGN)
	{
		return(META_SUCCESS);
	}

	/*
	  If we didn't get a Last Current Assignment above, use the First.
	 */
	if (lastCurrentAssign < firstCurrentAssign)
	{
		lastCurrentAssign = firstCurrentAssign;
	}

	/*
	  If there is a new First Current Assignment, then save the start of its
	  Descriptor and Value.
	 */
	XI64SetLong(&fileOffset, 0, firstCurrentAssign - META_BASE_HANDLE);
	XI64SetLong(&assignMsbLen64, 0, pMasterContext->assignMsbLen);
	XI64Mul(&fileOffset, &fileOffset, &assignMsbLen64);

	if (!(XI64Equal(&fileOffset, &pPlayContext->currentAssignStart)))
	{
		if ((status = getAssignDesc(pPlayContext, pMasterContext, firstCurrentAssign, &assignDesc)) != META_SUCCESS)
		{
			return(status);
		}
		pPlayContext->currentAssignStart	= fileOffset;
		pPlayContext->currentValueStart		= assignDesc.valueOff;
	}

	/*
	  If there is a new Last Current Assignment, then save the end of its
	  Descriptor and Value.
	 */
	XI64SetLong(&fileOffset, 0, lastCurrentAssign - META_BASE_HANDLE + 1);
	XI64Mul(&fileOffset, &fileOffset, &assignMsbLen64);

	if (!(XI64Equal(&fileOffset, &pPlayContext->currentAssignEnd)))
	{
		if ((status = getAssignDesc(pPlayContext, pMasterContext, lastCurrentAssign, &assignDesc)) != META_SUCCESS)
		{
			return(status);
		}
		pPlayContext->currentAssignEnd	= fileOffset;
        XI64SetLong(&temp64, 0, assignDesc.valueLength);
		XI64Add(&pPlayContext->currentValueEnd, &assignDesc.valueOff, &temp64);
	}

	/*
	  Finally, try to Window the Current Range's Descriptors and Values.
	 */
	setWindowRange(pPlayContext,
				   pPlayContext->assignsPlayBuffer,
				   pPlayContext->assignPlayWinWid,
				   pPlayContext->currentAssignStart,
				   pPlayContext->currentAssignEnd,
				   Zero64,
				   0);
	setWindowRange(pPlayContext,
				   pPlayContext->valuesPlayBuffer,
				   pPlayContext->valPlayWinWid,
				   pPlayContext->currentValueStart,
				   pPlayContext->currentValueEnd,
				   Zero64,
				   0);
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * notifyChangedAssign -- notify of Assignments to Changed Variable
 *
 * This function calls the notification function(s) for a specified Variable.
 * Functions are called for the Variable and for each Group that it is in.
 *
 * INPUTS
 *		pPlayContext		Play Context Descriptor
 *		pMasterContext		Master Context Descriptor
 *		variableHandle		changed Variable's Handle
 *		pVarPlayDesc		changed Variable's Play Descriptor
 *
 * OUTPUTS
 *		returns			META_STATUS if all required functions have been called,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS notifyChangedAssign	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle,
										 VAR_PLAY_DESC	       *pVarPlayDesc)
{
	META_DEBUG_DEFINE_FUNC("notifyChangedAssign");

	META_STATUS				status;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookup;
	META_GROUP_LEVEL		groupLevel;
	META_GROUP				parentGroup;
	ASSIGNMENT_DESC			assignDesc;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup,
										  variableHandle,
										  pMasterContext->numVars)) == NULL)
	{
		return(META_FAIL_INTERNAL);
	}

	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aVarPlayLookup,
										  variableHandle,
										  pMasterContext->numVars)) == NULL)
	{
		return(META_FAIL_INTERNAL);
	}

    if(pVarPlayDesc->currentAssign != META_NULL_HANDLE)
    {
    	status = getAssignDesc(pPlayContext,
    						   pMasterContext,
    						   pVarPlayDesc->currentAssign,
    						   &assignDesc);

    	if (status != META_SUCCESS)
    	{
    		return(status);
    	}

		META_PRINT_DEBUG_4(
			"notifyChangedAssign: Variable %u, varDLink.next %lu, "
			"lastOrigNotifiedPkt=%s, origAssignPacket=%s",
			assignDesc.variableHandle,
			assignDesc.varDLink.next,
			MetaUtlXi64ToHex(pVarPlayDesc->lastOrigNotifiedPkt, hex64Buffer),
			MetaUtlXi64ToHex(assignDesc.origAssignPacket, hex64Buffer2));

    	/*
        	  If this Variable has a notification function, call it, unless we have
        	  already notified on this assignment.
        	*/
    	if (!XI64Equal(&(pVarPlayDesc->lastOrigNotifiedPkt),
    				   &(assignDesc.origAssignPacket)))
    	{
    		if (pPlayLookup->fnAssignInEffectNotify)
    		{
    			(*pPlayLookup->fnAssignInEffectNotify) (pPlayContext->playConHandle,
    											variableHandle,
    											pVarPlayDesc->currentAssign);
    		}

    		groupLevel = 0;
    		/*
        		  If there's a Parent Group, then call its notification function, if any.
        		  Repeat this process recursively, until we reach the top of the group
        		  hierarchy.  If there are too many levels, there's a bug in our data!
        		*/
    		while (pMstrLookup->parentGroup != META_NULL_HANDLE)
    		{
    			if (groupLevel++ >= pMasterContext->groupLevels)
    			{
    				return(META_FAIL_INTERNAL);
    			}
    			parentGroup = pMstrLookup->parentGroup;
    			if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup,
    												  parentGroup,
    												  pMasterContext->numGroups)) == NULL)
    			{
    				return(META_FAIL_INVALID_GROUP);
    			}
    			if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aGroupPlayLookup,
    												  parentGroup,
    												  pMasterContext->numGroups)) == NULL)
    			{
    				return(META_FAIL_INTERNAL);
    			}
    			if (pPlayLookup->fnAssignInEffectNotify)
    			{
    				(*pPlayLookup->fnAssignInEffectNotify) (pPlayContext->playConHandle,
    												variableHandle,
    												pVarPlayDesc->currentAssign);
    			}
    		}

		    pVarPlayDesc->lastOrigNotifiedPkt = assignDesc.origAssignPacket;
	    }
    }
	else
	{
		META_PRINT_WARN_1(
					 "notifyChangedAssign : disabling notifying"
					 " of variableHandle=0x%x, since its"
					 " pVarPlayDesc->currentAssign = META_NULL_HANDLE",
					 variableHandle);

		MetaUtlSetInvalidUI64(&pVarPlayDesc->lastOrigNotifiedPkt);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getVariableFirstAssign -- get a Variable's First Assignment
 *
 * This function returns the handle of the First Assignment of a Variable.  If
 * the Variable does not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableHandle		the Variable's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pAssignHandle		the First Assignment's handle,
 *							or META_NULL_HANDLE if there is no Assignment
 *
 ******************************************************************************/
static META_STATUS getVariableFirstAssign	(META_CONTEXT			playConHandle,
											 META_VARIABLE			variableHandle,
											 META_ASSIGNMENT	   *pAssignHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE, XTRUE));
	}

	*pAssignHandle = pVarMstrDesc->assignListHead.next;

	status = releaseContext(playConInfo.masterConHandle, META_SUCCESS, XTRUE);

	return(status);
}

/******************************************************************************
 *
 * getVariableStartAssignNewFormat -- get a Variable's assignment to start
 *									  searching for
 *
 * This function returns the handle of the assignment from which a search to
 * the specific assignment should start.
 * If the current assignment is in the same mblock as the mblock for the
 * required packet then the current assignment is returned, otherwise the
 * assignment in the mblock for that variable is returend.
 *
 * *** the function acquires and releases the context semaphore ***
 *
 * INPUTS
 *		playConHandle		Play Context handle
 *		masterConHandle		Master Context handle
 *		variableHandle		the Variable's handle
 *		currAssignHandle	the current assignment for this variable
 *		assignPacket		the requested packet
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pAssignHandle		the First Assignment's handle,
 *							or META_NULL_HANDLE if there is no Assignment
 *
 ******************************************************************************/
static META_STATUS getVariableStartAssignNewFormat	(
									META_CONTEXT			playConHandle,
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_ASSIGNMENT			currAssignHandle,
									META_PACKET_NUM			assignPacket,
									META_ASSIGNMENT		   *pAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("getVariableStartAssignNewFormat");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	META_MIT_ASSIGN_MBLOCK	assignMblock;
	META_ASSIGNMENT		   	assignHandleForBoundaries;
	ASSIGNMENT_DESC 		currAssignDesc;
	XI64					diff1;
	XI64					diff2;
	META_MBLOCK_NUM			mblockNumOfAssignPacket;

	META_PRINT_TRACE_1(
		          "con=0x%lx",
		          playConHandle);

	*pAssignHandle				= META_NULL_HANDLE;
	assignHandleForBoundaries	= META_NULL_HANDLE;
	/*
	  Get the Master Context and acquiring the semaphore
	 */
	status = getMasterContextAndSem(masterConHandle, &pMasterContext);


	if (status == META_SUCCESS)
	{
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
		{
			status = META_FAIL_INVALID_VARIABLE;
		}
	}

	if (status == META_SUCCESS)
	{
		status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	}

	if (status == META_SUCCESS)
	{
		status = MetaMitGetAssignMblockByPacket(playConHandle,
												assignPacket,
												&assignMblock);

		if (status == META_SUCCESS)
		{
			mblockNumOfAssignPacket = assignMblock.mblockNum;

			/* If this mblock is not exist this is an error */
			if (assignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
			{
				META_PRINT_ERROR_0(
					"no valid mblock");

				status = META_FAIL_INTERNAL;
			}
			/*
				In case we are looking for assignment that original packet is in
				a GC'ed mblock we need to use the refresh assignment in the next mblock
			*/
			else if((assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0)
			{
				status = MetaMitGetNextAssignMblock(playConHandle,
													mblockNumOfAssignPacket,
													META_MIT_ATTRIBUTE_UNDEFINED,
													META_MIT_ATTRIBUTE_WAS_GCED,
													&assignMblock);

				/* If this mblock is not exist this is an error */
				if (	(META_SUCCESS != status)
					||	((assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0))
				{
					META_PRINT_ERROR_1  (
						"no valid mblock, status=%d", status);

					status = META_FAIL_INTERNAL;
				}
				else if (	(META_SUCCESS == status)
						 && (assignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
						 )
				{
					/*
						If we got here, it means that all the following mblocks are
						GCed.  Thus, we want to look for the assignment in a previous mblock.
					*/
					status = MetaMitGetPrevAssignMblock(playConHandle,
														mblockNumOfAssignPacket,
														META_MIT_ATTRIBUTE_UNDEFINED,
														META_MIT_ATTRIBUTE_WAS_GCED,
														&assignMblock);
					if (	(META_SUCCESS != status)
					||	(assignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
					||	((assignMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) != 0))
					{
						META_PRINT_ERROR_1(
							"no valid mblock, status=%d", status);

						status = META_FAIL_INTERNAL;
					}
				}
			}
		}

		if (status == META_SUCCESS)
		{
			/*
			  If the current assignment is in the correct mblock, start
			  searching from the current assignment.
			 */
			if (   (currAssignHandle != META_NULL_HANDLE)
				&& (currAssignHandle >= assignMblock.firstAssign)
				&& (currAssignHandle <=
				      assignMblock.firstAssign + assignMblock.numAssigns - 1)
			   )
			{
				*pAssignHandle = currAssignHandle;
			}
			else
			{
				/*
					OPTIMIZATION: If the first assignment of the mblock
					is "far away" from the request, and the current handle
					is "closer" to the request, start from the current anyway
				*/
				if (currAssignHandle != META_NULL_HANDLE)
				{
					status = getAssignDesc(pPlayContext, pMasterContext, currAssignHandle, &currAssignDesc);
					if (status != META_SUCCESS)
					{
						META_PRINT_ERROR_4(
							"getAssignDesc failed status=%d, "
							"masterCon=0x%lx, playCon=0x%lx varHandle=%d",
							status,
							pMasterContext->masterConHandle,
							pPlayContext->playConHandle,
							variableHandle);
					}

					if (META_SUCCESS == status)
					{
						if (XI64GR(&assignPacket, &(assignMblock.refreshPacketNum)))
						{
							XI64Sub(&diff1, &assignPacket, &(assignMblock.refreshPacketNum));
						}
						else
						{
							XI64Sub(&diff1, &(assignMblock.refreshPacketNum), &assignPacket);
						}

						if (XI64GR(&assignPacket, &(currAssignDesc.assignPacket)))
						{
							XI64Sub(&diff2, &assignPacket, &(currAssignDesc.assignPacket));
						}
						else
						{
							XI64Sub(&diff2, &(currAssignDesc.assignPacket), &assignPacket);
						}
					}
				}
				if (META_SUCCESS == status)
				{
					if 	(	(currAssignHandle != META_NULL_HANDLE)
						 && (XI64GR(&diff1, &diff2))
						 )
					{
						*pAssignHandle = currAssignHandle;
						META_PRINT_DEBUG_1(
							"starting search from currAssignHandle even "
							"though it is in a different mblock as it is closer "
							"*pAssignHandle = %lu",
							*pAssignHandle);
					}
					else
					{
						/*
						  If the current assignment is in not in the correct mblock, get the
						  first assignment in the mblock that is in effect at the vfile boundary
						 */
						status = getFirstVarAssignInMblockInBoundaries(pPlayContext,
														   pMasterContext,
														   variableHandle,
														   &assignMblock,
														   &assignHandleForBoundaries,
														   NULL);
						if (META_SUCCESS != status)
						{
							META_PRINT_ERROR_4(
								"getFirstVarAssignInMblockInBoundaries failed status=%d, "
								"masterCon=0x%lx, playCon=0x%lx varHandle=%d",
								status,
								pMasterContext->masterConHandle,
								pPlayContext->playConHandle,
								variableHandle);
						}
						*pAssignHandle = assignHandleForBoundaries;
						META_PRINT_DEBUG_1(
							"starting search from first assignment in boundaries "
							"*pAssignHandle = %lu",
							*pAssignHandle);
					}
				}
			}
		}
	}

	status = releaseContext(masterConHandle, status, XTRUE);

	return(status);
}

/******************************************************************************
 *
 * getGroupOrVarHandle -- return a Group or Variable Master handle
 *
 * This function looks up a Group or Variable in the corresponding Lookup Table,
 * returning its handle, the index in the table where it was found.
 *
 * If the Group/Variable is not found, and the number in the table is less than
 * the maximum specified by the caller, then a new Lookup Entry will be added.
 * The caller can detect this, because the handle returned will be equal to the
 * number passed as a parameter.
 *
 * NOTE: It is assumed that Group and Variable handle's are compatible types, and
 * that META_GROUP_OR_VAR may be used for both of them.
 *
 * INPUTS
 *		pMasterContext		Master Context
 *		name				the Group/Variable's name
 *		nameLength			length of the name
 *		parentGroup			the Group/Variable's parent Group
 *		aMstrLookup			the Group/Variable Master Lookup Table
 *		aPlayLookup			the Group/Variable Play Lookup Table
 *		numGroupOrVar		number of Groups/Variables defined so far
 *		maxGroupOrVar		number of Groups/Variables that may be defined
 *
 * OUTPUTS
 *		returns			META_STATUS if a handle is returned,
 *						failure status if an error occurred
 *		pGroupOrVarId		the Group or Variable handle, if META_STATUS.
 *						If a new Lookup Entry has been allocated, its fields are
 *						initialized.
 *
 ******************************************************************************/
static META_STATUS getGroupOrVarHandle	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 const char			   *name,
										 META_NAME_LENGTH		nameLength,
										 META_GROUP				parentGroup,
										 VAR_GROUP_MSTR_LOOKUP *aMstrLookup,
										 VAR_GROUP_PLAY_LOOKUP *aPlayLookup,
										 META_GROUP_OR_VAR		numGroupOrVar,
										 META_GROUP_OR_VAR		maxGroupOrVar,
										 META_GROUP_OR_VAR	   *pGroupOrVarId)
{
	VAR_GROUP_MSTR_LOOKUP	   *pMstrLookupEntry;
	VAR_GROUP_PLAY_LOOKUP	   *pPlayLookupEntry;

	pMstrLookupEntry = aMstrLookup;
	pPlayLookupEntry = aPlayLookup;
	while ((pMstrLookupEntry < &aMstrLookup[numGroupOrVar]) &&
		   ((parentGroup != pMstrLookupEntry->parentGroup) ||
		    (nameLength != (META_NAME_LENGTH) pMstrLookupEntry->nameLength) ||
		    memcmp(name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), (unsigned int)nameLength)))
	{
		pMstrLookupEntry++;
		pPlayLookupEntry++;
	}

	if (pMstrLookupEntry >= &aMstrLookup[numGroupOrVar])
	{
		if (pMstrLookupEntry >= &aMstrLookup[maxGroupOrVar])
		{
			return(META_FAILURE);
		}
		if ((pMasterContext->nameBlockNext + nameLength) > pMasterContext->nameBlockLen)
		{
			return(META_FAIL_NAME_BLOCK_FULL);
		}
		if (parentGroup > pMasterContext->numGroups)
		{
			return(META_FAIL_INVALID_GROUP);
		}
		pMstrLookupEntry->parentGroup = parentGroup;
		if (nameLength > MAX_NAME_LENGTH)
		{
			return(META_FAIL_NAME_TOO_LONG);
		}
		pPlayLookupEntry->fnAssignInEffectNotify	= NULL;
		pMstrLookupEntry->nameOff			 		= pMasterContext->nameBlockNext;
		pMstrLookupEntry->nameLength		 		= (INT_NAME_LENGTH) nameLength;
		pMasterContext->nameBlockNext			   += pMstrLookupEntry->nameLength;
		memcpy((pMasterContext->pNameBlock + pMstrLookupEntry->nameOff), name, (unsigned int)nameLength);
	}

	*pGroupOrVarId = pMstrLookupEntry - aMstrLookup + META_BASE_HANDLE;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getMstrLookupEntry -- return a Master Lookup Table entry
 *
 * This function looks up a Group or Variable in the corresponding Lookup Table,
 * returning a pointer to its entry.
 *
 * NOTE: It is assumed that Group and Variable handle's are compatible types, and
 * that META_GROUP_OR_VAR may be used for both of them.
 *
 * INPUTS
 *		aMstrLookup			the Group/Variable Master Lookup Table
 *		groupOrVarHandle	the Handle of the Group or Variable
 *		numGroupsOrVars		number of Groups/Variables defined in the Context
 *
 * OUTPUTS
 *		returns			-> the Lookup Entry, or NULL if invalid groupOrVarHandle
 *
 ******************************************************************************/
static VAR_GROUP_MSTR_LOOKUP *getMstrLookupEntry	(VAR_GROUP_MSTR_LOOKUP *aMstrLookup,
													 META_GROUP_OR_VAR		groupOrVarHandle,
													 META_GROUP_OR_VAR		numGroupsOrVars)
{

	if ((groupOrVarHandle < META_BASE_HANDLE) ||
		(groupOrVarHandle >= (numGroupsOrVars + META_BASE_HANDLE)))
	{
		return(NULL);
	}

	return(aMstrLookup + groupOrVarHandle - META_BASE_HANDLE);
}

/******************************************************************************
 *
 * getPlayLookupEntry -- return a Play Lookup Table entry
 *
 * This function looks up a Group or Variable in the corresponding Lookup Table,
 * returning a pointer to its entry.
 *
 * NOTE: It is assumed that Group and Variable handle's are compatible types, and
 * that META_GROUP_OR_VAR may be used for both of them.
 *
 * INPUTS
 *		aPlayLookup			the Group/Variable Play Lookup Table
 *		groupOrVarHandle	the Handle of the Group or Variable
 *		numGroupsOrVars		number of Groups/Variables defined in the Context
 *
 * OUTPUTS
 *		returns			-> the Lookup Entry, or NULL if invalid groupOrVarHandle
 *
 ******************************************************************************/
static VAR_GROUP_PLAY_LOOKUP *getPlayLookupEntry	(VAR_GROUP_PLAY_LOOKUP *aPlayLookup,
													 META_GROUP_OR_VAR		groupOrVarHandle,
													 META_GROUP_OR_VAR		numGroupsOrVars)
{

	if ((groupOrVarHandle < META_BASE_HANDLE) ||
		(groupOrVarHandle >= (numGroupsOrVars + META_BASE_HANDLE)))
	{
		return(NULL);
	}

	return(aPlayLookup + groupOrVarHandle - META_BASE_HANDLE);
}

#ifdef META_BUILD_LEGACY
/******************************************************************************
 *
 * updAssignsBeforeCut -- Update Assignments before Cutting Context Files
 *
 * This function is called from MetaVarCutRecordStart above, before it Cuts the
 * Assignments and Values Files.  The function removes any Assignments from
 * before the preceding Cut that will no longer be needed, and replicates any
 * that will be needed.  Context, Variable, and Assignment Descriptors are
 * modifed accordingly.
 *
 * INPUTS
 *		pPlayContext			-> Play Context Descriptor
 *		pMasterContext			-> Master Context Descriptor
 *		newCutPacket			where new Cut will be made
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS updAssignsBeforeCut	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_PACKET_NUM		newCutPacket)
{
	META_DEBUG_DEFINE_FUNC("updAssignsBeforeCut");

	META_STATUS					status;
	VAR_MASTER_DESC			   *pVarMstrDesc;
	ASSIGNMENT_DESC			   *pAssignDesc;
	ASSIGNMENT_DESC			   *pNextAssign;
	ASSIGNMENT_DESC				firstPostCutDesc;
	ASSIGNMENT_DESC				assignDesc;
	META_ASSIGNMENT				assignHandle;
	META_ASSIGNMENT				oldAssign;
	META_ASSIGNMENT				contextLastAssign;
	XI64						valueLength64;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	VAR_PLAY_CONTEXT		   *pTmpPlayContext;
	VAR_PLAY_DESC			   *pVarPlayDesc;
	META_VARIABLE				variableHandle;

	contextLastAssign = pMasterContext->assignListHead.prev;
	pMasterContext->assignListHead.next = META_NULL_HANDLE;
	pMasterContext->assignListHead.prev = META_NULL_HANDLE;

	for (pVarMstrDesc = pMasterContext->aVarMstrDesc;
		 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
		 pVarMstrDesc++)
	{
		if (pVarMstrDesc->assignListHead.next != META_NULL_HANDLE)
		{
			/*
			  Get the Variable's first Assignment since the last Cut, if any.
			  It, or the immediately preceding one, will be the new first
			  Assignment for the Variable.
			 */
			assignHandle = pVarMstrDesc->firstPostCutAssign;
			if (assignHandle != META_NULL_HANDLE)
			{
				if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
				{
					if (assignHandle == pVarMstrDesc->assignListHead.prev)
					{
						pAssignDesc = &pVarMstrDesc->latestAssignDesc;
					}
					else
					{
						pAssignDesc = &firstPostCutDesc;
						if ((status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc)) != META_SUCCESS)
						{
							return(status);
						}
					}
				}
				if (XI64GE(&newCutPacket, &pAssignDesc->assignPacket))
				{
					META_PRINT_DEBUG_2( "updAssignsBeforeCut: Variable %u first Post-Cut %u before Cut Point.",
								  pAssignDesc->variableHandle,
								  assignHandle);
				}
				else
				{
					if (pAssignDesc->varDLink.prev != META_NULL_HANDLE)
					{
						assignHandle = pAssignDesc->varDLink.prev;
						META_PRINT_DEBUG_2( "updAssignsBeforeCut: Variable %u Assignment %u last before Cut Point.",
									  pAssignDesc->variableHandle,
									  assignHandle);
					}
					else
					{
						META_PRINT_DEBUG_2( "updAssignsBeforeCut: Variable %u first Assignment %u after Cut Point.",
									  pAssignDesc->variableHandle,
									  assignHandle);
					}
				}
			}
			/*
			  If the Variable has no Assignments since the last Cut, get the
			  last one.
			 */
			else
			{
				assignHandle = pVarMstrDesc->assignListHead.prev;
				META_PRINT_DEBUG_1( "updAssignsBeforeCut: Variable last Assignment %u before Cut Point.",
							  assignHandle);
			}
			/*
			  If our desired first Assignment isn't the first Post-Cut, copy it
			  to a new Assignment.
			 */
			if (assignHandle != pVarMstrDesc->firstPostCutAssign)
			{
				if ((status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc)) != META_SUCCESS)
				{
					return(status);
				}
				oldAssign = assignHandle;
				if ((assignHandle = getNewRecAssign(pMasterContext, assignDesc.assignPacket, XFALSE)) == META_NULL_HANDLE)
				{
					return(META_FAIL_INTERNAL);
				}
				META_PRINT_DEBUG_2( "updAssignsBeforeCut: Variable %u new first Assignment %u.",
							  assignDesc.variableHandle,
							  assignHandle);
				/*
				  If there's a Post-Cut Assignment, that will follow this one.
				  Set its pointer and write it out.
				 */
				if (pVarMstrDesc->firstPostCutAssign != META_NULL_HANDLE)
				{
					pAssignDesc->varDLink.prev = assignHandle;
					if ((status = writeAssignDesc(pMasterContext, pVarMstrDesc->firstPostCutAssign, pAssignDesc)) != META_SUCCESS)
					{
						return(status);
					}
				}
				/*
				  Get the new Assignment Descriptor, and set the fields in it.
				 */
				if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
				{
					META_PRINT_FATAL_2( "updAssignsBeforeCut: Error accessing Assignment %u in Context 0x%lx!",
								  assignHandle,
								  pMasterContext->masterConHandle);
					return(META_FAIL_INTERNAL);
				}
				pAssignDesc->assignPacket	= assignDesc.assignPacket;
				pAssignDesc->variableHandle	= assignDesc.variableHandle;
				pAssignDesc->varDLink.next	= assignDesc.varDLink.next;
				/*
				  If the Value has non-zero Length, add it at the end of the Window.
				 */
				pAssignDesc->valueOff		= pMasterContext->valueBlockNext;
				pAssignDesc->valueLength	= assignDesc.valueLength;
				if (pAssignDesc->valueLength > 0)
				{
					if ((status = MetaCopyRecordBuffer(pMasterContext->masterConHandle,
													   pMasterContext->masterConHandle,
													   pMasterContext->valuesRecBuffer,
													   pMasterContext->valuesRecBuffer,
													   assignDesc.valueLength,
													   assignDesc.valueOff)) != META_SUCCESS)
					{
						return(status);
					}
					XI64SetLong(&valueLength64, 0, pAssignDesc->valueLength);
					XI64Add(&pMasterContext->valueBlockNext, &pMasterContext->valueBlockNext, &valueLength64);
				}
				/*
				  If the Variable had no Assignments since the last Cut, this is
				  now its last one.
				 */
				if ((pVarMstrDesc->assignListHead.prev < pMasterContext->firstPostCutAssign) ||
					(pVarMstrDesc->assignListHead.prev == oldAssign))
				{
					pVarMstrDesc->assignListHead.prev = assignHandle;
				}
				/*
				  If the Assignment we just copied was the Current, the new one
				  is now.
				  Calculating the variable handle as done in getGroupOrVarHandle.
				 */
				variableHandle = pVarMstrDesc - pMasterContext->aVarMstrDesc + META_BASE_HANDLE;
				contextOff = 0;
				status = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
												   &contextOff,
												   &playConHandle);
				while(status == META_SUCCESS)
				{
					/*
					  Get the Play Context, returning failure on error.
					 */
					if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pTmpPlayContext)) != META_SUCCESS)
					{
						return(status);
					}
					else
					{
						if (pTmpPlayContext->playConHandle != META_NULL_HANDLE)
						{
							/*
							  Get the Play Variable's descriptor, or return failure if invalid handle.
							 */
							if ((pVarPlayDesc = getVarPlayDesc(pTmpPlayContext,
															   pMasterContext,
															   variableHandle)) == NULL)
							{
								return(META_FAIL_INTERNAL);
							}

							if (pVarPlayDesc->currentAssign == oldAssign)
							{
								pVarPlayDesc->currentAssign = assignHandle;
								META_PRINT_DEBUG_2(
									"updAssignsBeforeCut: Variable %u new"
									" Current Assignment %u.",
									assignDesc.variableHandle,
									assignHandle);
							}
						}
					}
					contextOff++;
					status = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
													   &contextOff,
													   &playConHandle);
				}

				/*
				  If the Assignment being replaced and/or the old First
				  Assignment is/are not being Cut, invalidate it/them to prevent
				  stale information from messing up future Divides.
				 */
				if (oldAssign >= pMasterContext->firstPostCutAssign)
				{
					if ((pNextAssign = getRecAssignPtr(pMasterContext, oldAssign)) == NULL)
					{
						pNextAssign = &assignDesc;
					}
					pNextAssign->contextDLink.prev = META_NULL_HANDLE;
					if ((status = writeAssignDesc(pMasterContext, oldAssign, pNextAssign)) != META_SUCCESS)
					{
						return(status);
					}
				}
				if ((pVarMstrDesc->assignListHead.next >= pMasterContext->firstPostCutAssign) &&
					(pVarMstrDesc->assignListHead.next != oldAssign))
				{
					if ((pNextAssign = getRecAssignPtr(pMasterContext, pVarMstrDesc->assignListHead.next)) == NULL)
					{
						pNextAssign = &assignDesc;
						if ((status = getAssignDesc(pPlayContext, pMasterContext, pVarMstrDesc->assignListHead.next, pNextAssign)) != META_SUCCESS)
						{
							return(status);
						}
					}
					pNextAssign->contextDLink.prev = META_NULL_HANDLE;
					if ((status = writeAssignDesc(pMasterContext, pVarMstrDesc->assignListHead.next, pNextAssign)) != META_SUCCESS)
					{
						return(status);
					}
				}
			}
			/*
			  If this wasn't the first Assignment before, make it so now.
			  Then write it out.
			 */
			if (pVarMstrDesc->assignListHead.next != assignHandle)
			{
				pVarMstrDesc->assignListHead.next	= assignHandle;
				pAssignDesc->varDLink.prev		= META_NULL_HANDLE;
			}
			if ((status = writeAssignDesc(pMasterContext, assignHandle, pAssignDesc)) != META_SUCCESS)
			{
				return(status);
			}
			pVarMstrDesc->firstPostCutAssign = META_NULL_HANDLE;
		}
	}

	assignHandle = pMasterContext->assignListHead.prev;
	if (assignHandle != META_NULL_HANDLE)
	{
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
		{
			META_PRINT_FATAL_2( "updAssignsBeforeCut: Error accessing Assignment %u in Context 0x%lx!",
						  assignHandle,
						  pMasterContext->masterConHandle);
			return(META_FAIL_INTERNAL);
		}
		pAssignDesc->contextDLink.next = pMasterContext->oldstPostCutAssign;
		if ((status = writeAssignDesc(pMasterContext, assignHandle, pAssignDesc)) != META_SUCCESS)
		{
			return(status);
		}
	}
	else
	{
		pMasterContext->assignListHead.next = pMasterContext->oldstPostCutAssign;
	}

	/*
	  Update the Context's first Kept Assignment.
	 */
	if (pMasterContext->oldstPostCutAssign != META_NULL_HANDLE)
	{
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, pMasterContext->oldstPostCutAssign)) == NULL)
		{
			if ((status = getAssignDesc(pPlayContext, pMasterContext, pMasterContext->oldstPostCutAssign, &assignDesc)) != META_SUCCESS)
			{
				return(status);
			}
			pAssignDesc = &assignDesc;
		}
		pAssignDesc->contextDLink.prev = assignHandle;
		if ((status = writeAssignDesc(pMasterContext, pMasterContext->oldstPostCutAssign, pAssignDesc)) != META_SUCCESS)
		{
			return(status);
		}
		pMasterContext->assignListHead.prev = contextLastAssign;
	}

	/*
	  Remove any Record Assignments, from before the previous cut, from their
	  buffer.
	 */
	if (pMasterContext->firstRecAssign < pMasterContext->firstPostCutAssign)
	{
		pMasterContext->firstRecAssign = pMasterContext->firstPostCutAssign;
	}
	if (pMasterContext->recAssignsFlushed < pMasterContext->firstPostCutAssign)
	{
		pMasterContext->recAssignsFlushed = pMasterContext->firstPostCutAssign;
	}

	return(META_SUCCESS);
}
#endif

/******************************************************************************
 * assignValueByPacket - assign a value to a Metadata Variable
 *
 * This function sets a Metadata Variable, which must already have been defined
 * by a call to MetaDefineVariable, to a new Value.  The Value itself is a
 * string of 0 or more bytes.
 *
 * INPUTS
 *		masterConHandle		Master Context containing the Variable
 *		variableHandle		the Variable's handle
 *		valueLength			the length of the Value
 *		pValue				the new Variable Value {SIZEPARAM(valueLength) SIZECONST(UNDIFINED)}
 *      assignPacket		the packet at which the Value is set, or negative or
 *							            'Invalid Value' to the Current Recording Position
 *		storePolicy			the policy according to which assignments should be created
 *		bAbsolutePkt		if XTRUE save at assignPacket itself
 *                          if XFALSE add initialPacket to assignPacket
 *
 * OUTPUTS
 *		return 				META_SUCCESS if the value was Assigned,
 *							failure status if not
 *
 ******************************************************************************/
static META_STATUS assignValueByPacket (
									META_CONTEXT			masterConHandle,
									META_VARIABLE			variableHandle,
									META_VALUE_LENGTH		valueLength,
									const void			   *pValue,
									META_PACKET_NUM			assignPacket,
									META_STORE_POLICY		storePolicy,
									XBOOL					bAbsolutePkt)
{
	META_DEBUG_DEFINE_FUNC("assignValueByPacket");

	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_PACKET_NUM			actualAssignPacket;
	META_PACKET_NUM			lastRspPkt;
	META_PACKET_NUM			lastPacket;
	META_TIME				lastTime;
	MASTER_CONTEXT_INFO	 	masterConInfo;


	/*
		At one point in the flow below we need lastRecordEnt, and since the call
		to get it takes a semaphore, we must call it from here before taking the
		semaphore here.
	*/
	if ((status = MetaIndexGetLastRecordedPacketAndTimeByMaster(masterConHandle,
							&lastPacket,
							&lastTime)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If a negative packet number was specified, treat it as Invalid.
	 */
	if (XI64Negative(&assignPacket))
	{
		MetaUtlSetInvalidUI64(&assignPacket);
	}

	if (MetaUtlTestInvalidUI64(&assignPacket))
	{
		/*
			Do not allow the storing of "current" assignments
			after recording has stopped.
			If there is an assignment at lastRecordEnt, and then there is
			append, there may be an attempt to store it at the same pkt
			and in fact it will store it at appendPkt+1 (storePolicy==ALLOW).
			If there are two assignments after recording has stopped,
			and one is stored at lastRecordEnt and one at lastRecordEnt+1,
			then saving at append will fail as it will try to store at appendPoint=
			lastRecordEnt.


			TBD: DO store the assignment at lastRecordEnt as it may be needed,
			but fix code to deal with cases mentioned above.
		*/

		if ((status = MetaUtlGetMasterContextInfo(masterConHandle,
												 XFALSE,
												 &masterConInfo)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status, XTRUE));
		}

		if (masterConInfo.contextState >= META_STATE_STOP)
		{
			META_PRINT_WARN_3( "(con=0x%lx varHandle=%d): contextState=%d >= "
							"META_STATE_STOP, changing META_STATE_STOP storePolicy "
							"to prevent anything from being stored after lastRecordEnt",
						  	pMasterContext->masterConHandle,
						  	variableHandle,
						  	masterConInfo.contextState);
			storePolicy = META_STORE_POLICY_DEFAULT;
		}

		status = MetaRspGetLastRaspEvent(masterConHandle,
										 NULL,
										 &lastRspPkt);

		if (status != META_SUCCESS)
		{
			META_PRINT_ERROR_2 (
				"MetaRspGetLastRaspEvent(m.con=0x%lx): returned"
				" status %s",
				masterConHandle,
				MetaUtlStatusToString(status));
			return(releaseContext(masterConHandle, status, XTRUE));
		}

		/*
		  If no RASP events were received yet, we only use the record initial
		  data
		 */
		if (MetaUtlTestInvalidUI64(&lastRspPkt) == XTRUE)
		{
			/*
				lastRspPkt is initialized to Invalid, set to a valid value
				upon the first rasp event (and gets updated with successive
				rasp events) and set back to invalid during FREE.
				We will only get to here after FREE of the rasp, as during
				Prepare the assignments are cached (in msm_indexer and
				meta_srv).  We want to store the assignment at lastRecordEnt,
				and since we changed the storePolicy above, we can be sure
				that if two or more assignments come after the STOP we will
				store only the first one and reject successive ones.
			*/

			XI64Set(&actualAssignPacket, &lastPacket);
		}
		else
		{
			/*
			  Assignment packet is invalid, and streaming has been started
			  Therfore - use the pakcet number AFTER the NULL padding.
			*/
			XI64Add(&actualAssignPacket, &lastRspPkt, &(pMasterContext->appPacketOff));
		}

	}
	else
	{
		actualAssignPacket = assignPacket;
	}

	/*
	  	Unless 'Invalid Value' was specified or it is absolute packet,
     	 	convert packet number to offset from start of original Recording
	 */
	if (   	(!(MetaUtlTestInvalidUI64(&assignPacket)))
		&&	(bAbsolutePkt == XFALSE)
	   )
	{
		if ((status = MetaVarGetAbsolutePktAndTime(
							&actualAssignPacket,
							NULL,
							&(pMasterContext->pktBeforePadding),
							NULL,
							&(pMasterContext->appPacketOff),
							NULL,
							&actualAssignPacket,
							NULL))!= META_SUCCESS)
		{
			META_PRINT_ERROR_0("Failed to get absolute packet ");
			return(releaseContext(masterConHandle, status, XTRUE));
		}
	}

	/*
	  Create the Assignment.
	 */
	if ((status = createAssignment(pMasterContext,
								   variableHandle,
								   actualAssignPacket,
								   actualAssignPacket,
								   pValue,
								   valueLength,
								   storePolicy,
								   XFALSE,
								   XFALSE)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status, XTRUE));
	}

	return(releaseContext(masterConHandle, META_SUCCESS, XTRUE));
}

/******************************************************************************
 *
 * createAssignment -- create an Assignment
 *
 * This function creates a new Assignment.
 *
 * INPUTS
 *		pMasterContext			-> Master Context Descriptor
 *		pPlayContext			-> Play Context Descriptor
 *		variableHandle			Variable to Assign Value to
 *		assignPacket			the packet at which the Assignment is made
 *		assignPacket			the original packet at which the Assignment was made
 *		pValue					the Value itself
 *		valueLength				the length of the Value
 *		storePolicy				the policy according to which assignments should be created
 *		bIsRefreshedAssign		this is ta refreshed assignment
 *		bIsFirstRefreshedAssign	this is the first refreshed assignment in the mblock
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		Assignment Descriptor	*all* fields set
 *		pVarMstrDesc				fields updated as required
 *
 ******************************************************************************/
static META_STATUS createAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength,
							 META_STORE_POLICY		storePolicy,
							 XBOOL					bIsRefreshedAssign,
							 XBOOL					bIsFirstRefreshedAssign)
{
	META_DEBUG_DEFINE_FUNC("createAssignment");

	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pVarMstrDesc;
	VAR_PLAY_DESC			   *pVarPlayDesc;
	ASSIGNMENT_DESC			   *pAssignDesc;
	META_ASSIGNMENT				assignHandle;
	META_ASSIGNMENT				varPrevAssign;
	META_FILE_OFF				valueLength64;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO	 		masterConInfo;
	XBOOL						bUpdateCurrPosNext;
	XBOOL						bUpdateNewAssignStored;
#ifdef META_MFS_PLATFORM
	META_PACKET_NUM				startPkt;
	META_PACKET_NUM				endPkt;
#endif
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer1;
	META_HEX64					hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif
	bUpdateNewAssignStored = XTRUE;

	/*
	  Make sure that the Value isn't longer than maximum.
	 */
	if (valueLength >= pMasterContext->valRecWinWid)
	{
		META_PRINT_FATAL_3( "createAssignment (con=0x%lx): Value length %lu >= Context max %lu!",
					  pMasterContext->masterConHandle,
					  valueLength,
					  pMasterContext->valRecWinWid);
		return(META_FAIL_DATA_TOO_LONG);
	}
	else
	{
		META_PRINT_DEBUG_7 (
					   "createAssignment (con=0x%lx): varHandle=%u, "
					   " assnHandle=%lu, assnPkt=%s, origAssnPkt=%s valLen=%lu "
					   "valueBlockNext = %s",
					   pMasterContext->masterConHandle,
					   variableHandle,
					   (pMasterContext->numAssigns + META_BASE_HANDLE),
					   MetaUtlXi64ToHex(assignPacket, hex64Buffer),
					   MetaUtlXi64ToHex(origAssignPacket, hex64Buffer1),
					   valueLength,
					   MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
	}


	/*
	  Get the Master Variable's descriptor, or return failure if invalid handle.
	 */
	if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
	{
		return(META_FAIL_INVALID_VARIABLE);
	}
	/*
		set bDescUpdated to false to indicate that there is new assignment for the
		variable. we will set it to TRUE during trimAssignments. it was added to support
		scenario of free-prepare where new assignments where store after trimAssignment
		and the descriptor wasn't updated correctly. we will use the flag during
		prepare notify to know if the varMasterDesc should be updated

	*/
	pVarMstrDesc->bDescUpdated = XFALSE;

	/*
	  Get the Variable's most recent Assignment, if any, and make sure that the
	  new one is after it.
	 */
	varPrevAssign = pVarMstrDesc->assignListHead.prev;
	if (varPrevAssign != META_NULL_HANDLE)
	{
		/*
		  If the preceding Assignment isn't among the Record Assignment
		  Descriptors, it's in the Variable Descriptor.
		 */
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, varPrevAssign)) == NULL)
		{
			META_PRINT_DEBUG_3( "createAssignment (con=0x%lx): Assign's prev %lu for Var %u not in Buffer.",
						  pMasterContext->masterConHandle,
						  varPrevAssign,
						  variableHandle);
			pAssignDesc = &pVarMstrDesc->latestAssignDesc;

			META_PRINT_TRACE_5( "createAssignment (con=0x%lx): variableHandle[%d], pAssignDesc->valueOff[%s],"
										"  contextDLink.prev[%d], contextDLink.next[%d]",
										pMasterContext->masterConHandle,
										pAssignDesc->variableHandle,
										MetaUtlXi64ToHex(pAssignDesc->valueOff, hex64Buffer),
										pAssignDesc->contextDLink.prev,
										pAssignDesc->contextDLink.next);
		}
		/* This is a real assignment */
		if (bIsRefreshedAssign == XFALSE)
		{
			/*
			  This is the regular case, new assignment is after the last refreshed
			  one (if there was a refresh).
			  The previous assignments are by definition in the same mblock.
			*/
			if (   (MetaUtlTestInvalidUI64(&(pMasterContext->lastRefreshPkt)))
				|| (XI64GR(&assignPacket, &(pMasterContext->lastRefreshPkt)))
			   )
			{
				if (XI64GE(&(pAssignDesc->assignPacket), &assignPacket))
				{
					if (storePolicy == META_STORE_POLICY_ALLOW_SAME_PACKET)
					{
						if (XI64Equal(&assignPacket, &origAssignPacket))
						{
							XI64Add(&assignPacket,&pAssignDesc->assignPacket,&One64);
							XI64Add(&origAssignPacket,&origAssignPacket,&One64);

							META_PRINT_DEBUG_5(
								"createAssignment (con=0x%lx): Var %u storePolicy %d "
								"packet %s origAssignPacket %s",
								pMasterContext->masterConHandle,
								variableHandle,
								storePolicy,
								MetaUtlXi64ToHex(assignPacket, hex64Buffer),
								MetaUtlXi64ToHex(origAssignPacket, hex64Buffer2));
						}
						else
						{
							META_PRINT_WARN_6(
								"createAssignment (con=0x%lx): Var %u storePolicy %d. "
								"packet %s is different form origAssignPacket %s, "
								"but the paket is less than last assignPacket %s",
								pMasterContext->masterConHandle,
								variableHandle,
								storePolicy,
								MetaUtlXi64ToHex(assignPacket, hex64Buffer),
								MetaUtlXi64ToHex(origAssignPacket, hex64Buffer1),
								MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer2));

							return(META_FAIL_INVALID_PACKET_NUM);
						}
					}
					else
					{
						META_PRINT_WARN_4(
							"createAssignment (con=0x%lx): Var %u packet %s; prev %s!",
							pMasterContext->masterConHandle,
							variableHandle,
							MetaUtlXi64ToHex(assignPacket, hex64Buffer),
							MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer2));

						return(META_FAIL_INVALID_PACKET_NUM);
					}
				}
			}
			/*
			  The new assignment has the same packet as the last refreshed
			  packet. The refreshed assignment of the same variable should be
			  replaced with the new real one.
			  If the Value has non-zero Length, write it into the buffer.
			*/
			else if (XI64Equal(&assignPacket, &(pMasterContext->lastRefreshPkt)))
			{
				metaStatus = replaceRefreshedAssignment(pMasterContext,
														variableHandle,
														varPrevAssign,
														pAssignDesc,
														assignPacket,
														origAssignPacket,
														pValue,
														valueLength);

				return(metaStatus);
			}
			/*
			  This is a late assignment, we should add it to the end of
			  previous mblock and update the link list numbering and pointers.
			  If the Value has non-zero Length, write it into the buffer.
			*/
			else
			{
				/*
				  The packet of the late assignment should be after the
				  last real assignment's packet (origAssignPacket).
				  META_STORE_POLICY_ALLOW_SAME_PACKET is only used if assignments
				  are stored in the current position and this cannot happen
				  for late assignment.
				 */
				if (XI64GE(&(pAssignDesc->origAssignPacket), &assignPacket))
				{
					META_PRINT_WARN_4(
							"createAssignment (con=0x%lx): late assignment Var"
							" %u packet %s; prev orig %s!",
							pMasterContext->masterConHandle,
							variableHandle,
							MetaUtlXi64ToHex(assignPacket, hex64Buffer),
							MetaUtlXi64ToHex(pAssignDesc->origAssignPacket, hex64Buffer2));

					return(META_FAIL_INVALID_PACKET_NUM);
				}
				metaStatus = handleLateAssignment(pMasterContext,
												  variableHandle,
												  assignPacket,
												  origAssignPacket,
												  pValue,
												  valueLength);

				return(metaStatus);
			}
		}
		/*
		  This is a refreshed assignment
		*/
		else
		{
			META_PRINT_DEBUG_3(
					"createAssignment (con=0x%lx): Var %u refreshed assignment packet %s",
					pMasterContext->masterConHandle,
					variableHandle,
					MetaUtlXi64ToHex(assignPacket, hex64Buffer));
		}
	}
	else if (	(!MetaUtlTestInvalidUI64(&(pMasterContext->lastRefreshPkt)))
			&&	(XI64GR(&(pMasterContext->lastRefreshPkt), &assignPacket))
			)
	{
		META_PRINT_WARN_3(
			"createAssignment (con=0x%lx): Var %u, FIRST assignment is late"
			" assignment packet %s, NOT SUPPORTED, late assignment that"
			" is the first assignment of the variable - discarding assignment",
			pMasterContext->masterConHandle,
			variableHandle,
			MetaUtlXi64ToHex(assignPacket, hex64Buffer));

		return(META_FAIL_INVALID_PACKET_NUM);
	}

	/*
	  Get the new Assignment's Handle.
	 */
	if ((assignHandle = getNewRecAssign(pMasterContext,
									    assignPacket,
										bIsFirstRefreshedAssign)) == META_NULL_HANDLE)
	{
		return(META_FAIL_INTERNAL);
	}

	/*
	  Now update the Variable's Descriptor and its most recent Assignment
	  (if any).
	 */
	pVarMstrDesc->assignListHead.prev = assignHandle;
	if (varPrevAssign == META_NULL_HANDLE)
	{
		pVarMstrDesc->assignListHead.next = assignHandle;
	}
	else
	{
		/*
		  In the var linked list, the assignment before the refreshed
		  assignment is in the previous mblock. The next pointer never points
		  to the next mblock, it remains NULL.
		  And thus we don't update the next pointer of the previous assignment
		  in case of refreshed assignment.
		 */
		if (bIsRefreshedAssign == XFALSE)
		{
			/*
			  Update the preceding Assignment and rewrite it.
			 */
			if ((pAssignDesc = getRecAssignPtr(pMasterContext, varPrevAssign)) == NULL)
			{
				META_PRINT_DEBUG_3( "createAssignment (con=0x%lx): Assign's prev %lu for Var %u not in Buffer.",
							  pMasterContext->masterConHandle,
							  varPrevAssign,
							  variableHandle);
				pAssignDesc = &pVarMstrDesc->latestAssignDesc;
			}
			pAssignDesc->varDLink.next = assignHandle;
			if ((metaStatus = writeAssignDesc(pMasterContext, varPrevAssign, pAssignDesc)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}

	/*
	  Get the new Assignment Descriptor, set its fields, and write it out.
	 */
	if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
	{
		META_PRINT_FATAL_2( "createAssignment (con=0x%lx): Error accessing Assignment %lu!",
					  pMasterContext->masterConHandle,
					  assignHandle);
		return(META_FAIL_INTERNAL);
	}
	pAssignDesc->assignPacket		= assignPacket;
	pAssignDesc->origAssignPacket   = origAssignPacket;
	pAssignDesc->variableHandle		= variableHandle;
	pAssignDesc->varDLink.prev		= varPrevAssign;
	pAssignDesc->varDLink.next		= META_NULL_HANDLE;
	pAssignDesc->valueOff			= pMasterContext->valueBlockNext;
	pAssignDesc->valueLength		= (INT_VALUE_LENGTH) valueLength;

	if ((metaStatus = writeAssignDesc(pMasterContext, assignHandle, pAssignDesc)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	XI64SetLong(&valueLength64, 0, valueLength);
	XI64Add(&pMasterContext->valueBlockNext, &pMasterContext->valueBlockNext, &valueLength64);

	/* If the Value has non-zero Length, write it into the end of the buffer */
	if (valueLength > 0)
	{
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
										   pMasterContext->valuesRecBuffer,
										   pValue,
										   valueLength,
										   Invalid64);

	    META_GO_ERROR_1(metaStatus == META_SUCCESS ,"[con=0x%lx] fail to write Value",
						pMasterContext->masterConHandle);
	}

	/*
	  If the Context's preceding Assignment was made before the cut, make this
	  one the first that must be kept after the next cut.
	 */
	if ((pAssignDesc->contextDLink.prev < pMasterContext->firstPostCutAssign) ||
		(pMasterContext->oldstPostCutAssign == META_NULL_HANDLE))
	{
		pMasterContext->oldstPostCutAssign = assignHandle;
		META_PRINT_DEBUG_2( "createAssignment (con=0x%lx): Assignment %lu is Context nextCutKeep.",
					  pMasterContext->masterConHandle,
					  assignHandle);
	}
	/*
	  If this is the Variable's first Assignment since the last cut, set it as
	  the first to be kept after the next cut.
	 */
	if (pVarMstrDesc->firstPostCutAssign == META_NULL_HANDLE)
	{
		pVarMstrDesc->firstPostCutAssign = assignHandle;
		META_PRINT_DEBUG_3( "createAssignment (con=0x%lx): Assignment %lu is Var %u firstPostCut.",
					  pMasterContext->masterConHandle,
					  assignHandle,
					  variableHandle);
	}

	/*
	  If we're playing this Context, then adjust the Current Position as needed.
	 */
	contextOff = 0;
	if ((metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
											 XFALSE,
											 &masterConInfo)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	metaStatus = MetaUtlGetNextRealPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
	while(metaStatus == META_SUCCESS)
	{
		/* Get the Play Context, returning failure on error. */
		metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
		META_GO_ERROR_2(metaStatus == META_SUCCESS ,"[con=0x%lx] fail to getPlayContext for playConHandle=0x%lx",
						pMasterContext->masterConHandle,
						playConHandle);

		/* Get the Play Variable's descriptor, or return failure if invalid handle. */
		pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle);

		META_GO_SET_ERROR_2(pVarPlayDesc != NULL, metaStatus, META_FAIL_INVALID_VARIABLE,
						"[con=0x%lx] fail at getVarPlayDesc for variableHandle=%d",
						pMasterContext->masterConHandle,
						variableHandle);

#ifdef META_MFS_PLATFORM
		metaStatus = MetaMfsGetPlaybackBoundaries ( pPlayContext->playConHandle,
													XTRUE,
													NULL,
													NULL,
													&startPkt,
													NULL,
													&endPkt,
													NULL);
		META_GO_ERROR_2(metaStatus==META_SUCCESS,
						"MetaMfsGetPlaybackBoundaries failed: status=%d, playConHandle=0x%lx",
						metaStatus, pPlayContext->playConHandle);

		/* handle new assignment stored listener*/
		if (	(!XI64GE(&assignPacket, &startPkt)) /* should never be true, just a sanity*/
			||	(XI64GR(&assignPacket, &endPkt)))
		{
			bUpdateNewAssignStored = XFALSE;
		}
#endif
		if (	(bUpdateNewAssignStored == XTRUE)
			&&	(pVarPlayDesc->fnNewAssignStoredNotify != NULL))
		{
			pVarPlayDesc->fnNewAssignStoredNotify(pPlayContext->playConHandle,
												variableHandle,
												assignHandle);
		}

		/* handle new assignment in effect listener*/
		/*	The following code will check each playback and might change the current position,
			according to new assignment (if needed).
			In case setCurrentPosition was not called yet, don't change the position
			(as it was not yet set...) */
		if (pPlayContext->bSetPositionCalled == XTRUE)
		{
			/*
			  If this Assignment's Packet Number is before that of the Current
			  Packet, then make it the Current Assignment, also calling its
			  notification function(s).
			 */
			if (XI64GE(&pPlayContext->currentPacket, &assignPacket))
			{
				META_PRINT_DEBUG_4( "createAssignment (Mcon=0x%lx, Pcon=0x%lx): Assignment %lu for Variable %u is new Current.",
									pMasterContext->masterConHandle,
								  	pPlayContext->playConHandle,
									assignHandle,
									variableHandle);
				pVarPlayDesc->currentAssign	= assignHandle;
				pPlayContext->currentPos.prev = assignHandle;
				pPlayContext->currentPos.next = pAssignDesc->contextDLink.next;
#ifdef META_AD_SMART
				pVarPlayDesc->currentAssignPacket = assignPacket;
				pVarPlayDesc->nextOfCurrentAssign = META_NULL_HANDLE;
#endif
				notifyChangedAssign(pPlayContext, pMasterContext, variableHandle, pVarPlayDesc);
			}
			/*
				This Assignment's Packet Number is after the Current Packet Number.

				There are two scenarios where the following condition will be true:
					1.	currentPos.next is NOT NULL. The new assignment packet is BEFORE
						currentPos.next packet - update currentPos.next to be the new assignment.
				Or
					2.	MSCQ592252:
						We are in playback of active recording, where:
							the new	assignment is the latest in the shrec and in a different (and bigger) mblock then vfile's last mblock.
						and
							the playback almost reaches the end of vfile and past the last assignment in this vfile
						meaning:
						both pPlayContext->currentPos.next and pAssignDesc->contextDLink.next are NULL and
						we don't want to update currentPos.next to be the new assignment (it will be
						after the vFile's last mblock boundaries and will cause us to scan the entire
						mblock from the beginning on the next call to setCurrentPosition.
			 */
			else if (pPlayContext->currentPos.next == pAssignDesc->contextDLink.next)
			{
				META_PRINT_DEBUG_2("con=0x%lx, pPlayContext->currentPos.next == pAssignDesc->contextDLink.next=%lu",
								  pPlayContext->playConHandle,
								  pPlayContext->currentPos.next);

				bUpdateCurrPosNext = XTRUE;

#ifdef META_MFS_PLATFORM
				/*	Update pPlayContext->currentPos.next only in case the new assignment
					is within playback boundaries (i.e. assignment's packet is <= end boundary	*/
				if (XI64GR(&assignPacket, &endPkt))
				{
					bUpdateCurrPosNext = XFALSE;
				}
#endif
				if (bUpdateCurrPosNext == XTRUE)
				{
					pPlayContext->currentPos.next = assignHandle;
					META_PRINT_DEBUG_2("con=0x%lx, Setting pPlayContext->currentPos.next=%lu",
										pPlayContext->playConHandle,
										pPlayContext->currentPos.next);
				}
			}
		}

		contextOff++;
		metaStatus = MetaUtlGetNextRealPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
	}

	if (metaStatus == META_FAIL_NO_AVAIL_CONTEXT)
	{
		/* it expected that there is no more real playbacks */
		metaStatus = META_SUCCESS;
	}

META_EXIT_POINT:
	return(metaStatus);
}

/******************************************************************************
 *
 * replaceRefreshedAssignment -- replace a refreshed assignment
 *
 *  The link list is not changed.
 *
 *  If the new value fits in the original place, re-write it there,
 *  otherwise, write it at the end of the file.
 *
 * INPUTS
 *		pMasterContext			-> Master Context Descriptor
 *		variableHandle			Variable to Assign Value to
 *		assignHandle			the assignment handle
 *		pAssignDesc				the assignment descriptor
 *		assignPacket			the packet at which the Assignment is made
 *		origAssignPacket		the original packet at which the Assignment was made
 *		pValue					the Value itself
 *		valueLength				the length of the Value
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		Assignment Descriptor	fields are set as required
 *		pMasterContext->valueBlockNext may be udpated.
 *
 ******************************************************************************/
static META_STATUS replaceRefreshedAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_ASSIGNMENT		assignHandle,
							 ASSIGNMENT_DESC	   *pAssignDesc,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength)
{
	META_DEBUG_DEFINE_FUNC("replaceRefreshedAssignment");

	META_STATUS					metaStatus;
	META_FILE_OFF				valueLength64;
	META_FILE_OFF				endOfvalue;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_4(
		"replaceRefreshedAssignment (con=0x%lx, var=%u): old value length=%u new"
		" value length =%lu",
		pMasterContext->masterConHandle,
		variableHandle,
		pAssignDesc->valueLength,
		valueLength);

	/* This assignment is not longer a refreshed assignment but a real one */
	pAssignDesc->origAssignPacket = origAssignPacket;

	XI64SetLong(&endOfvalue, 0, pAssignDesc->valueLength);
	XI64Add(&endOfvalue, &endOfvalue, &(pAssignDesc->valueOff));

	/*
	  Updating the values file.
	  The assignments file is also updated in case the value is bigger then
	  the original value and not written at the end of the values file.
	*/
	if (   (metaStatus == META_SUCCESS)
		&& (valueLength > 0)
	   )
	{
		/*
		  Writing to the same offset the new value if the value length
		  is <= the original length or if the lenght is bigger but this
		  assignment's value is written at the end of the file
		*/
		if (   (valueLength <= pAssignDesc->valueLength)
			|| (   (valueLength > pAssignDesc->valueLength)
			    && (XI64Equal(&endOfvalue, &(pMasterContext->valueBlockNext)))
			   )
		   )
		{
			metaStatus = MetaWriteRecordBuffer(
									pMasterContext->masterConHandle,
									pMasterContext->valuesRecBuffer,
									pValue,
									valueLength,
									pAssignDesc->valueOff);
		}
		/*
		  New value is longer than the original value, we write at the end
		  of the file
		 */
		else
		{
			pAssignDesc->valueLength = (INT_VALUE_LENGTH)valueLength;
			pAssignDesc->valueOff	 = pMasterContext->valueBlockNext;

			if (metaStatus == META_SUCCESS)
			{
				metaStatus = MetaWriteRecordBuffer(
											pMasterContext->masterConHandle,
											pMasterContext->valuesRecBuffer,
											pValue,
											valueLength,
											Invalid64);
			}

			if (metaStatus == META_SUCCESS)
			{
				XI64SetLong(&valueLength64, 0, valueLength);
				XI64Add(&pMasterContext->valueBlockNext,
						&pMasterContext->valueBlockNext,
						&valueLength64);
			}
		}
	}

	/*
	  Updating the assignments file in case the value is smaller then the
	  orignal value (even if it is 0) or if it is written at the end of the
	  file
	*/
	if (   (metaStatus == META_SUCCESS)
		&& (   (valueLength < pAssignDesc->valueLength)
		    || (   (valueLength > pAssignDesc->valueLength)
			    && (XI64Equal(&endOfvalue, &(pMasterContext->valueBlockNext)))
		       )
		   )
	   )
	{
		/*
		  Updating the end of the values file if this assignment's value is
		  written at the end of the file
		*/
		if (XI64Equal(&endOfvalue, &(pMasterContext->valueBlockNext)))
		{

			if (valueLength <= pAssignDesc->valueLength)
			{
            XI64SetLong(&valueLength64,
						            0,
						            pAssignDesc->valueLength - valueLength);
				XI64Sub(&(pMasterContext->valueBlockNext),
						&(pMasterContext->valueBlockNext),
						&valueLength64);
			}
			else
			{
            XI64SetLong(&valueLength64,
						            0,
						            valueLength - pAssignDesc->valueLength );

				XI64Add(&(pMasterContext->valueBlockNext),
						&(pMasterContext->valueBlockNext),
						&valueLength64);
			}

		}

		pAssignDesc->valueLength = (INT_VALUE_LENGTH)valueLength;

	}

		metaStatus = writeAssignDesc(pMasterContext,
									 assignHandle,
									 pAssignDesc);


	return(metaStatus);
}

/******************************************************************************
 *
 * handleLateAssignment -- handles late assignment
 *
 * The following is done:
 * 1) Move play buffers' end backwards.
 * 2) Update 120 buffer - only the assignments in the current mblock.
 *    Updating the heads of the var linked list and the global link list
 * 3) Store in the previous mblock -
 *    - update mblock data
 *    - store the new assignment
 *    - update the linked list pointers
 *
 * INPUTS
 *		pMasterContext			-> Master Context Descriptor
 *		variableHandle			Variable to Assign Value to
 *		assignPacket			the packet at which the Assignment is made
 *		assignPacket			the original packet at which the Assignment was made
 *		pValue					the Value itself
 *		valueLength				the length of the Value
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		Assignment Descriptor	fields are set as required
 *
 ******************************************************************************/
static META_STATUS handleLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_VARIABLE			variableHandle,
							 META_PACKET_NUM		assignPacket,
							 META_PACKET_NUM		origAssignPacket,
							 const void			   *pValue,
							 META_VALUE_LENGTH		valueLength)
{
	META_DEBUG_DEFINE_FUNC("handleLateAssignment");

	META_STATUS					metaStatus;
	META_FILE_OFF				valueLength64;
	META_FILE_OFF				lateAssignValOff;
	META_MIT_ASSIGN_MBLOCK		lastMblock;
	META_MIT_ASSIGN_MBLOCK		preLastMblock;
	META_ASSIGNMENT				lateAssign;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_3(
		"handleLateAssignment (con=0x%lx, var=%u): late assignment at packet=%s",
		pMasterContext->masterConHandle,
		variableHandle,
		MetaUtlXi64ToHex(assignPacket, hex64Buffer));

	XI64SetLong(&valueLength64, 0, valueLength);

		metaStatus = MetaMitGetLastAssignMblockByMaster(
											pMasterContext->masterConHandle,
											META_MIT_ATTRIBUTE_UNDEFINED,
											META_MIT_ATTRIBUTE_WAS_GCED,
											&lastMblock);

		if (metaStatus == META_SUCCESS)
		{
			if (lastMblock.mblockNum == META_INVALID_MBLOCK_NUM)
			{
				metaStatus = META_FAIL_INTERNAL;
			}
			else
			{
				/*
				  The first assignment number in the last mblock will be come the last
				  assignment in the pre-last mblock.
				 */
				lateAssign = lastMblock.firstAssign;

				metaStatus = MetaMitGetPrevAssignMblockByMaster(
										pMasterContext->masterConHandle,
										lastMblock.mblockNum,
										META_MIT_ATTRIBUTE_UNDEFINED,
										META_MIT_ATTRIBUTE_WAS_GCED,
										&preLastMblock);
		}
	}
	if (metaStatus == META_SUCCESS)
	{
		if (preLastMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		{
			metaStatus = META_FAIL_INTERNAL;
		}
		else
		{
			/*
		      Updating the playback data to represent the new late assignment
			  and setting the end of the play buffers to be before the new late
			  assignment
			*/
			metaStatus = updatePlayDataForLateAssignment(
											pMasterContext,
											preLastMblock.lastAssignFileOff,
											preLastMblock.lastValFileOff,
											valueLength64,
											lateAssign,
											assignPacket);
			}
		}

	if (META_SUCCESS == metaStatus)
	{
		/*
			save the offset of the late assignment value before modify the
			mblock data
		 */
		lateAssignValOff = lastMblock.firstValFileOff;

		metaStatus = updateMitAndBufferOff	(pMasterContext,
											 &lastMblock,
											 &preLastMblock,
											 lateAssign,
											 valueLength);
	}

		if (metaStatus == META_SUCCESS)
		{
			/*
			  Moving the assignments in the 120 buffer in order to make room for
			the last assignment
			*/
			metaStatus = updateMasterDataForLateAssignment(pMasterContext,
													   lateAssign,
													   valueLength64);
		}

		if (metaStatus == META_SUCCESS)
		{
			/*
			  Moving the assignments in the 120 buffer in order to make room for
			  the last assignment
		*/
		metaStatus = storeLateAssignment(pMasterContext,
										 variableHandle,
										 &lastMblock,
										 &preLastMblock,
										 lateAssign,
										 assignPacket,
										 origAssignPacket,
										 pValue,
										 valueLength,
										 lateAssignValOff);

		}

		/* Flush the changes to the disk */
		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaVarFlushRecord(pMasterContext->masterConHandle);
		}

	return(metaStatus);
}

/******************************************************************************
 *
 * updatePlayDataForLateAssignment -- updating the playback data to represent
 *									  the new late assignment
 *
 *  Updating the playback data to represent the new late assignment
 *	and setting the end of the play buffers to be before the new late
 *	assignment. This is done such that when the new late assignment is written
 *  it will be after the end of the play buffer so the playback buffer data
 *  will be synchronized with the recording data.
 *
 * INPUTS
 *		pMasterContext		 -> Master Context Descriptor
 *		playEndAssignOffset		assignments file end offset for playback
 *		playEndValueOffset		values file end offset for playback
 *		valueLength64			the new value length
 *		lateAssign				the late assignment number
 *		assignPacket			the packet at which the Assignment is made
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		pPlayContext	for each relevant playback the following fields may be
 *						updated
 *		currentPos
 *		currentAssignStart
 *		currentAssignEnd
 *		currentValueStart
 *		currentValueEnd
 *		pVarPlayDesc->currentAssign (for each variable)
 *
 *
 ******************************************************************************/
static META_STATUS updatePlayDataForLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_FILE_OFF			playEndAssignOffset,
							 META_FILE_OFF			playEndValueOffset,
							 META_FILE_OFF			valueLength64,
							 META_ASSIGNMENT		lateAssign,
							 META_PACKET_NUM		assignPacket)
{
	META_DEBUG_DEFINE_FUNC("updatePlayDataForLateAssignment");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_CONTEXT_OFF		contextOff;
	META_CONTEXT			playConHandle;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	int						i;
	XI64					assignMsbLen64;
	ASSIGNMENT_DESC		    posPrevAssignDesc;
	ASSIGNMENT_DESC		    posNextAssignDesc;
	PLAY_CONTEXT_INFO	    playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;



	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
											 XFALSE,
											 &masterConInfo);


	XI64SetLong(&assignMsbLen64, 0, pMasterContext->assignMsbLen);

	contextOff = 0;
	tempStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
										   &contextOff,
										   &playConHandle);
	while(   (metaStatus == META_SUCCESS)
		  && (tempStatus == META_SUCCESS)
		 )
	{
		metaStatus = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);

		if (metaStatus == META_SUCCESS)
		{
			if (pPlayContext->playConHandle != META_NULL_HANDLE)
			{
				/*
				  Setting the end of the play buffers to be before the new
				  late assignment.
				 */
				metaStatus = MetaSetEndPlayBuffer(playConHandle,
												  META_VALUES_FILE,
												  playEndValueOffset);

				if (metaStatus == META_SUCCESS)
				{
					metaStatus = MetaSetEndPlayBuffer(playConHandle,
													  META_ASSIGNMENTS_FILE,
													  playEndAssignOffset);

				}

				/*
				  Adjust the playback data, if the offset are beyond the late
				  assignment we adjust the offsets to take into cosideration
				  the late assignment.
				  Either all the offsets are in the last mblock or in the
				  pre-last mblock because of the refreshed assignments.
				 */
				if (metaStatus == META_SUCCESS)
				{
					if (XI64GR(&(pPlayContext->currentAssignStart),
							   &playEndAssignOffset))
					{
						XI64Add(&(pPlayContext->currentAssignStart),
								&(pPlayContext->currentAssignStart),
								&assignMsbLen64);
					}
					if (XI64GR(&(pPlayContext->currentAssignEnd),
						       &playEndAssignOffset))
					{
						XI64Add(&(pPlayContext->currentAssignEnd),
								&(pPlayContext->currentAssignEnd),
								&assignMsbLen64);
					}
					if (XI64GR(&(pPlayContext->currentValueStart),
						       &playEndValueOffset))
					{
						XI64Add(&(pPlayContext->currentValueStart),
								&(pPlayContext->currentValueStart),
								&valueLength64);
					}
					if (XI64GR(&(pPlayContext->currentValueEnd),
							   &playEndValueOffset))
					{
						XI64Add(&(pPlayContext->currentValueEnd),
								&(pPlayContext->currentValueEnd),
								&valueLength64);
					}
				}

				if(META_SUCCESS == metaStatus)
				{
					metaStatus = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle,
														   &playConInfo);
				}
					/*
					  Adjust the playback data, if the assignments are beyond
					  the late assignment we adjust the assignments to take
					  into cosideration the late assignment.

					  pPlayContext->currentPos.next.pkt >
					  pPlayContext->currentPacket >=
					  pPlayContext->currentPos.prev.pkt.

					  We will update pPlayContext->currentPos according to the
					  relation between lateAssign.pkt and currentPacket and
					  currentPos.
					 */
				if(		(META_SUCCESS == metaStatus)
				  &&	(MetaUtlIsRealPlayback(pPlayContext->playConHandle,
											   &playConInfo,
											   &masterConInfo) == XTRUE)
				  )
				{


					metaStatus = getAssignDesc(pPlayContext,
											   pMasterContext,
											   pPlayContext->currentPos.next,
											   &posNextAssignDesc);

					if(metaStatus != META_SUCCESS)
					{
						META_PRINT_FATAL_1(
							"updatePlayDataForLateAssignment: getAssignDesc"
							" returned status %s",
							MetaUtlStatusToString(metaStatus));

						META_ASSERT;
					}

					if (metaStatus == META_SUCCESS)
					{
						metaStatus = getAssignDesc(pPlayContext,
												   pMasterContext,
												   pPlayContext->currentPos.prev,
												   &posPrevAssignDesc);
					}
					if (metaStatus == META_SUCCESS)
					{
						if (   (XI64GE(&(pPlayContext->currentPacket), &assignPacket))
							&& (XI64GE(&assignPacket, &(posPrevAssignDesc.assignPacket)))
						   )
						{
							pPlayContext->currentPos.prev = lateAssign;

							META_PRINT_DEBUG_3(
									"updatePlayDataForLateAssignment (m.con=0x%lx,"
									" p.con=0x%lx): new currentPos.prev=%lu",
									pMasterContext->masterConHandle,
									pPlayContext->playConHandle,
									pPlayContext->currentPos.prev);
						}
						else if (   (XI64GR(&assignPacket, &(pPlayContext->currentPacket)))
								 && (XI64GR(&(posNextAssignDesc.assignPacket), &assignPacket))
								)
						{
							pPlayContext->currentPos.next = lateAssign;

							META_PRINT_DEBUG_3(
									"updatePlayDataForLateAssignment (m.con=0x%lx,"
									" p.con=0x%lx): new currentPos.next=%lu",
									pMasterContext->masterConHandle,
									pPlayContext->playConHandle,
									pPlayContext->currentPos.next);
						}
						for (i = 0; i < pMasterContext->numVars; ++i)
						{
							pVarPlayDesc = &(pPlayContext->aVarPlayDesc[i]);

							/*
							  Either all the current assignments are in the last
							  mblock or in the pre-last mblock because of the
							  refreshed assignments.
							 */
							if (pVarPlayDesc->currentAssign >= lateAssign)
							{
								++(pVarPlayDesc->currentAssign);
								/* there is no need to update the assignmetn pakcet since it doesn't cahnge.
									next of the current, should be null in such case */
								META_PRINT_DEBUG_3(
									"updatePlayDataForLateAssignment (m.con=0x%lx,"
									" p.con=0x%lx): new currentAssign=%lu",
									pMasterContext->masterConHandle,
									pPlayContext->playConHandle,
									pVarPlayDesc->currentAssign);
							}
						}
					}
				}
			} /* if (pPlayContext->playConHandle != META_NULL_HANDLE) */
		}

		contextOff++;
		tempStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle,
											   &contextOff,
											   &playConHandle);
	} /* while */

	return(metaStatus);
}

/******************************************************************************
*
* updateMitAndBufferOff -- storing the late assignment
*
* Store in the previous mblock -
*    - update mblock data
*    - store the new assignment
*    - update the linked list pointers
*
* INPUTS
*		pMasterContext		-> Master Context Descriptor
*		variableHandle		variable handle
*		pLastMblock			the last mblock
*		pLastMblock			the pre-last mblock
*		lateAssign			the assignment number of the last assignment
*		assignPacket		the packet at which the Assignment is made
*		origAssignPacket	the original packet at which the Assignment was made
*		pValue				the Value itself
*		valueLength			the new value length
*
* OUTPUTS
*		returns				META_SUCCESS if Assignment created,
*							failure status if not
*
******************************************************************************/
static META_STATUS updateMitAndBufferOff	(
									VAR_MASTER_CONTEXT		   *pMasterContext,
									META_MIT_ASSIGN_MBLOCK	   *pLastMblock,
									META_MIT_ASSIGN_MBLOCK	   *pPreLastMblock,
									META_ASSIGNMENT				lateAssign,
									META_VALUE_LENGTH			valueLength)
{
	META_DEBUG_DEFINE_FUNC("updateMitAndBufferOff");

	META_STATUS		metaStatus;
	META_FILE_OFF	valueLength64;

	XI64SetLong(&valueLength64, 0, valueLength);


	/* Updating the mblock data */
	++(pPreLastMblock->numAssigns);
	metaStatus = MetaVarConvertAssignToFileOffset(
										pMasterContext->masterConHandle,
										XFALSE,
										lateAssign,
										NULL,
										&(pPreLastMblock->lastAssignFileOff));

	if (metaStatus == META_SUCCESS)
	{
		pPreLastMblock->lastValFileOffsetDelta += valueLength;
		XI64Add(&(pPreLastMblock->lastValFileOff),
				&(pPreLastMblock->lastValFileOff),
				&valueLength64);

		++(pLastMblock->firstAssign);
		metaStatus = MetaVarConvertAssignToFileOffset(
			pMasterContext->masterConHandle,
			XFALSE,
			pLastMblock->firstAssign,
			&(pLastMblock->firstAssignFileOff),
			NULL);
	}
	if (metaStatus == META_SUCCESS)
	{
		XI64Add(&(pLastMblock->firstValFileOff),
			&(pLastMblock->firstValFileOff),
			&valueLength64);

		META_PRINT_DEBUG_3(
			"updateMitAndBufferOff (m.con=0x%lx) new pre-last mblock last"
			" assignment(=%lu) and last mblock first assignment=%lu",
			pMasterContext->masterConHandle,
			(pPreLastMblock->firstAssign + pPreLastMblock->numAssigns - 1),
			pLastMblock->firstAssign);

		metaStatus = MetaMitSetAssignMblockProperties(
			pMasterContext->masterConHandle,
			pPreLastMblock);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMitSetAssignMblockProperties(
				pMasterContext->masterConHandle,
				pLastMblock);
		}
	}
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaBufUpdateCurrentBase (pMasterContext->masterConHandle,
											   pMasterContext->assignsRecBuffer);
	}
	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaBufUpdateCurrentBase (pMasterContext->masterConHandle,
											   pMasterContext->valuesRecBuffer);
	}

	return(metaStatus);
}
/******************************************************************************
 *
 * updateMasterDataForLateAssignment -- updating the master data to represent
 *										the new late assignment
 *
 * The assignments starting from the late assignment are the assignments in
 * the last mblock. They are moved by one and their data is updated to make
 * room for the new assignment.
 * Once it is done, the late assignment will be stored in the place of the
 * given lastAssign.
 *
 * Updating the master descriptor and in particular the linked list information
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		lateAssign			the assignment number of the last assignment
 *		valueLength64		the new value length
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		pMasterContext	the following fields may be	updated
 *		assignListHead.prev
 *		numAssigns
 *		valueBlockNext
 *		aRecAssignBuffer - assignments are moved by one as needed
 *		firstRecAssign
 *		recAssignsFlushed
 *		pVarMstrDesc->assignListHead.prev (for each variable)
 *		pVarMstrDesc->assignListHead.next (optional, for each variable)
 *		pVarMstrDesc->latestAssignDesc
 *
 ******************************************************************************/
static META_STATUS updateMasterDataForLateAssignment	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_ASSIGNMENT		lateAssign,
							 META_FILE_OFF			valueLength64)
{
	META_DEBUG_DEFINE_FUNC("updateMasterDataForLateAssignment");

	META_STATUS				metaStatus;
	META_ASSIGNMENT			origAssignHandle;
	META_ASSIGNMENT			newAssignHandle;
	ASSIGNMENT_DESC		   *pOrigAssignDesc;
	ASSIGNMENT_DESC		   *pNewAssignDesc;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	int						i;

	metaStatus = META_SUCCESS;

	META_PRINT_DEBUG_2(
			"updateMasterDataForLateAssignment (m.con=0x%lx) late assign=%lu",
			pMasterContext->masterConHandle,
			lateAssign);

	/*
      If the Record Assignment Descriptors buffer is full, get rid
	  of the first Descriptor.
    */
	if (((pMasterContext->numAssigns+1) - pMasterContext->firstRecAssign)
											>= pMasterContext->recAssignBufLen)
	{
		pOrigAssignDesc = getRecAssignPtr(pMasterContext,
										  pMasterContext->firstRecAssign);

		if (pOrigAssignDesc == NULL)
		{
			META_PRINT_FATAL_2(
				"updateMasterDataForLateAssignment: Error accessing First"
				" Record Assignment %lu in Context 0x%lx!",
				 pMasterContext->firstRecAssign,
				 pMasterContext->masterConHandle);

			metaStatus = META_FAIL_INTERNAL;
		}
		/*
		  If this is the most recent Assignment for the Variable, and/or the
		  first since the most recent cut, copy it to its Variable Descriptor.
		 */
		if (metaStatus == META_SUCCESS)
		{
			pVarMstrDesc = getVarMasterDesc(pMasterContext,
											pOrigAssignDesc->variableHandle);

			if (pVarMstrDesc == NULL)
			{
				metaStatus = META_FAIL_INTERNAL;
			}
		}
		if (metaStatus == META_SUCCESS)
		{
			if (pOrigAssignDesc->varDLink.next == META_NULL_HANDLE)
			{
				META_PRINT_DEBUG_2(
					"getNewRecAssign: Copying Assignment %lu to Variable %u's Latest.",
					pMasterContext->firstRecAssign,
					pOrigAssignDesc->variableHandle);
				pVarMstrDesc->latestAssignDesc = *pOrigAssignDesc;
			}
			pMasterContext->firstRecAssign++;
		}
	}

	/*
	  Going over the assignments and moving them by one in the Record
	  Assignment Descriptors buffer (the 120 buffer).
	  Assuming that all the assignments including the late assignment
	  number is in the 120 buffer.
	 */
	if (metaStatus == META_SUCCESS)
	{
		for (origAssignHandle = pMasterContext->numAssigns;
			 (origAssignHandle >= lateAssign) && (metaStatus == META_SUCCESS);
			 --origAssignHandle)
		{
			pOrigAssignDesc = getRecAssignPtr(pMasterContext, origAssignHandle);
			if (pOrigAssignDesc == NULL)
			{
				META_PRINT_FATAL_2(
						"updateMasterDataForLateAssignment: Error accessing original"
					" assignment %lu in Context 0x%lx!",
					origAssignHandle,
					pMasterContext->masterConHandle);

				metaStatus = META_FAIL_INTERNAL;
			}

			if (metaStatus == META_SUCCESS)
			{
				newAssignHandle = origAssignHandle + 1;
				pNewAssignDesc = getRecAssignPtr(pMasterContext, newAssignHandle);
				if (pNewAssignDesc == NULL)
				{
					META_PRINT_FATAL_2(
							"updateMasterDataForLateAssignment: Error accessing new"
						" assignment %lu in Context 0x%lx!",
						newAssignHandle,
						pMasterContext->masterConHandle);

					metaStatus = META_FAIL_INTERNAL;
				}
			}

			if (metaStatus == META_SUCCESS)
			{
				*pNewAssignDesc = *pOrigAssignDesc;

				XI64Add(&pNewAssignDesc->valueOff,
						&pNewAssignDesc->valueOff,
						&valueLength64);
				/* Only if this is not the last assignment increment by one */
				if (pNewAssignDesc->contextDLink.next != META_NULL_HANDLE)
				{
					++(pNewAssignDesc->contextDLink.next);
				}
				/*
				  Only if the previous assignment is in the last mblock increment
				  by one
				 */
				if (pNewAssignDesc->contextDLink.prev >= lateAssign)
				{
					++(pNewAssignDesc->contextDLink.prev);
				}
				/* Only if this is not the last assignment increment by one */
				if (pNewAssignDesc->varDLink.next != META_NULL_HANDLE)
				{
					++(pNewAssignDesc->varDLink.next);
				}
				/*
				  Only if the previous assignment is in the last mblock increment
				  by one
				 */
				if (pNewAssignDesc->varDLink.prev >= lateAssign)
				{
					++(pNewAssignDesc->varDLink.prev);
				}

				metaStatus = writeAssignDesc(pMasterContext,
											 newAssignHandle,
											 pNewAssignDesc);
			}
		 } /* for */
	 }

	 /* Updating the heads of the var linked list and the global link list */
	if (metaStatus == META_SUCCESS)
	{
		/*
		  The last assignment in the linked list must be in the last mblock so
		  it is updated
		 */
		++(pMasterContext->assignListHead.prev);
		++(pMasterContext->numAssigns);
		XI64Add(&pMasterContext->valueBlockNext,
				&pMasterContext->valueBlockNext,
				&valueLength64);
		/* Marking that late assignment onwards wasn't yet flushed */
		if (pMasterContext->recAssignsFlushed > lateAssign - 1)
		{
			pMasterContext->recAssignsFlushed = lateAssign - 1;
		}

		for (i = 0; i < pMasterContext->numVars; ++i)
		{
			pVarMstrDesc = &(pMasterContext->aVarMstrDesc[i]);

			if (pVarMstrDesc->assignListHead.prev != META_NULL_HANDLE)
			{
				if (pVarMstrDesc->assignListHead.next >= lateAssign)
				{
					++(pVarMstrDesc->assignListHead.next);
				}
				++(pVarMstrDesc->assignListHead.prev);
				if (pVarMstrDesc->firstPostCutAssign >= lateAssign)
				{
					++(pVarMstrDesc->firstPostCutAssign);
				}
				META_PRINT_DEBUG_3(
							"updateMasterDataForLateAssignment (m.con=0x%lx)"
							"new variable(=%u) last assignment=%lu",
							pMasterContext->masterConHandle,
							i+META_BASE_HANDLE,
							pVarMstrDesc->assignListHead.prev);
				pNewAssignDesc = getRecAssignPtr(
										pMasterContext,
										pVarMstrDesc->assignListHead.prev);
				/*
				  Updating the last assignment descriptor anyway (in
				  getNewRecAssign it is done if removed the last assignment
				  of the variable is removed from 120 buffer)
				*/
				pVarMstrDesc->latestAssignDesc = *pNewAssignDesc;
			}
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * storeLateAssignment -- storing the late assignment
 *
 * Store in the previous mblock -
 *    - update mblock data
 *    - store the new assignment
 *    - update the linked list pointers
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		variableHandle		variable handle
 *		pLastMblock			the last mblock
 *		pPreLastMblock		the pre-last mblock
 *		lateAssign			the assignment number of the last assignment
 *		assignPacket		the packet at which the Assignment is made
 *		origAssignPacket	the original packet at which the Assignment was made
 *		pValue				the Value itself
 *		valueLength			the new value length
 *		valueOffset			the value offset
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *
 ******************************************************************************/
static META_STATUS storeLateAssignment	(
							 VAR_MASTER_CONTEXT		   *pMasterContext,
							 META_VARIABLE				variableHandle,
							 META_MIT_ASSIGN_MBLOCK	   *pLastMblock,
							 META_MIT_ASSIGN_MBLOCK	   *pPreLastMblock,
							 META_ASSIGNMENT			lateAssign,
							 META_PACKET_NUM			assignPacket,
							 META_PACKET_NUM			origAssignPacket,
							 const void				   *pValue,
							 META_VALUE_LENGTH			valueLength,
							 META_FILE_OFF				valueOffset)
{
	META_DEBUG_DEFINE_FUNC("storeLateAssignment");

	META_STATUS				metaStatus;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pLateAssignDesc;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_ASSIGNMENT			varPrevMblockLastHandle;
	ASSIGNMENT_DESC		   *pVarPrevMblockLastAssignDesc;
	ASSIGNMENT_DESC		    varPrevMblockLastAssignDesc;
	META_ASSIGNMENT			varLastMblockFirstHandle;
	ASSIGNMENT_DESC		   *pVarLastMblockFirstAssignDesc;
	META_ASSIGNMENT			globalPrevHandle;
	ASSIGNMENT_DESC		   *pGlobalPrevAssignDesc;
	META_ASSIGNMENT			globalNextHandle;
	ASSIGNMENT_DESC		   *pGlobalNextAssignDesc;
	XBOOL					bFound;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	bFound = XFALSE;
	varPrevMblockLastHandle			= META_NULL_HANDLE;
	varLastMblockFirstHandle		= META_NULL_HANDLE;
	globalPrevHandle				= META_NULL_HANDLE;
	globalNextHandle				= META_NULL_HANDLE;
	pVarPrevMblockLastAssignDesc	= NULL;
	pVarLastMblockFirstAssignDesc	= NULL;
	pGlobalPrevAssignDesc			= NULL;
	pGlobalNextAssignDesc			= NULL;
	pLateAssignDesc					= NULL;

	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
											 XFALSE,
											 &masterConInfo);

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(masterConInfo.playConHandle,
									META_NULL_HANDLE,
									&pPlayContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle);

		if (pVarMstrDesc == NULL)
		{
			metaStatus = META_FAIL_INTERNAL;

			META_PRINT_ERROR_2(
						   "(m.con=0x%lx) failure getting"
						   " varaible descriptor variable(=%u)",
						   pMasterContext->masterConHandle,
						   variableHandle);
		}
	}

	/*
	  Getting the first assignment of this variable in the last mblock.
      varLastMblockFirstHandle MUST be the LAST of the variable since
	  otherwise assignments for the same varaible are out of order and we
	  wouldn't have got here.
	  In addition, this assignment must be in the 120 buffer
	 */
	if (metaStatus == META_SUCCESS)
	{
		varLastMblockFirstHandle = pVarMstrDesc->assignListHead.prev;

		pVarLastMblockFirstAssignDesc = getRecAssignPtr(
													pMasterContext,
													varLastMblockFirstHandle);

		if (pVarLastMblockFirstAssignDesc == NULL)
		{
			META_PRINT_FATAL_2(
				"Error accessing Assignment %lu in Context 0x%lx!",
				varLastMblockFirstHandle,
				pMasterContext->masterConHandle);

			metaStatus = META_FAIL_INTERNAL;
		}
	}

	/*
	  Getting the last assignment of this variable in the previous mblock.
		The assignment may be in the 120 buffer but it may not be in the 120
		buffer. So we'll try to get the assignment from the 120 buffer, if it
		dosen't be there we'll read it from the disk.
	 */
	if (metaStatus == META_SUCCESS)
	{
		varPrevMblockLastHandle	= pVarLastMblockFirstAssignDesc->varDLink.prev;

		pVarPrevMblockLastAssignDesc = getRecAssignPtr(
										pMasterContext,
										varPrevMblockLastHandle);

		/*
			if the variable dosen't bExit in the 120 buffer we'll get it for
			the disk
		*/
		if (NULL == pVarPrevMblockLastAssignDesc)
		{
			metaStatus = getAssignDesc(pPlayContext,
								   pMasterContext,
								   varPrevMblockLastHandle,
								   &varPrevMblockLastAssignDesc);

			pVarPrevMblockLastAssignDesc = &varPrevMblockLastAssignDesc;
		}
	}

	/*
	  Getting the first assignment in the last mblock.
	  In addition, this assignment must be in the 120 buffer
	 */
	if (metaStatus == META_SUCCESS)
	{
		globalNextHandle = lateAssign + 1;

		pGlobalNextAssignDesc = getRecAssignPtr(pMasterContext,
												globalNextHandle);
		if (pGlobalNextAssignDesc == NULL)
		{
			META_PRINT_FATAL_2(
				"Error accessing global first"
				" assignment %lu in Context 0x%lx!",
				globalNextHandle,
				pMasterContext->masterConHandle);

			metaStatus = META_FAIL_INTERNAL;
		}
	}

	/*
	  Getting the last assignment in the previous mblock.
	  In addition, this assignment must be in the 120 buffer
	 */
	if (metaStatus == META_SUCCESS)
	{
		globalPrevHandle = pGlobalNextAssignDesc->contextDLink.prev;

		pGlobalPrevAssignDesc = getRecAssignPtr(pMasterContext,
												globalPrevHandle);
		if (pGlobalPrevAssignDesc == NULL)
		{
			META_PRINT_FATAL_2(
				"updateMasterDataForLateAssignment: Error accessing global last"
				" assignment %lu in Context 0x%lx!",
				globalPrevHandle,
				pMasterContext->masterConHandle);

			metaStatus = META_FAIL_INTERNAL;
		}
	}

	/*
	  Getting the late assignment
	  In addition, this assignment must be in the 120 buffer
	 */
	if (metaStatus == META_SUCCESS)
	{
		pLateAssignDesc = getRecAssignPtr(pMasterContext,
										  lateAssign);
		if (pLateAssignDesc == NULL)
		{
			META_PRINT_FATAL_2(
				"updateMasterDataForLateAssignment: Error accessing late"
				" assignment %lu in Context 0x%lx!",
				lateAssign,
				pMasterContext->masterConHandle);

			metaStatus = META_FAIL_INTERNAL;
		}
	}

	/* Updating the link list and creating the new assignment */
	if (metaStatus == META_SUCCESS)
	{
		pLateAssignDesc->assignPacket		= assignPacket;
		pLateAssignDesc->origAssignPacket	= origAssignPacket;
		pLateAssignDesc->variableHandle		= variableHandle;
		pLateAssignDesc->valueOff			= valueOffset;
		pLateAssignDesc->valueLength		= (INT_VALUE_LENGTH)valueLength;

		pLateAssignDesc->varDLink.next				=
									pVarPrevMblockLastAssignDesc->varDLink.next;
		pVarPrevMblockLastAssignDesc->varDLink.next	= lateAssign;
		pLateAssignDesc->varDLink.prev				= varPrevMblockLastHandle;
		pVarLastMblockFirstAssignDesc->varDLink.prev = lateAssign;

		/*
			the pVarLastMblockFirstAssignDesc->origAssignPacket will be
			updated as part of the replace late assignment
		*/

		/*
		  Find this Assignment's position among the Context's Record Assignment
		  Descriptors. Start looking from the end of the pre-last mblock
		 */
		do
		{
			if (XI64GE(&(pLateAssignDesc->assignPacket),
					   &(pGlobalPrevAssignDesc->assignPacket)))
			{
				bFound = XTRUE;
			}
			else
			{
				globalNextHandle		= globalPrevHandle;
				pGlobalNextAssignDesc	= pGlobalPrevAssignDesc;
				globalPrevHandle		= pGlobalNextAssignDesc->contextDLink.prev;
				pGlobalPrevAssignDesc	= getRecAssignPtr(pMasterContext, globalPrevHandle);
				if (pGlobalPrevAssignDesc == NULL)
				{
					META_PRINT_FATAL_2(
						"updateMasterDataForLateAssignment: Error accessing global last"
						" assignment %lu in Context 0x%lx!",
						globalPrevHandle,
						pMasterContext->masterConHandle);

					metaStatus = META_FAIL_INTERNAL;
				}
			}

		} while (   (bFound == XFALSE)
			     && (metaStatus == META_SUCCESS));
	}

	if (metaStatus == META_SUCCESS)
	{
		pLateAssignDesc->contextDLink.next			=
							pGlobalPrevAssignDesc->contextDLink.next;
		pGlobalPrevAssignDesc->contextDLink.next = lateAssign;
		pLateAssignDesc->contextDLink.prev = globalPrevHandle;
		pGlobalNextAssignDesc->contextDLink.prev = lateAssign;

		metaStatus = writeAssignDesc(pMasterContext,
								     varPrevMblockLastHandle,
								     pVarPrevMblockLastAssignDesc);

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = writeAssignDesc(pMasterContext,
									     varLastMblockFirstHandle,
									     pVarLastMblockFirstAssignDesc);
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = writeAssignDesc(pMasterContext,
									     lateAssign,
									     pLateAssignDesc);
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = writeAssignDesc(pMasterContext,
									     globalPrevHandle,
									     pGlobalPrevAssignDesc);
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = writeAssignDesc(pMasterContext,
									     globalNextHandle,
									     pGlobalNextAssignDesc);
		}
	}

	/*
	  If the Value has non-zero Length, write it into the buffer.
	 */
	if (metaStatus == META_SUCCESS)
	{
		if (valueLength > 0)
		{
			metaStatus = MetaWriteRecordBuffer(
										   pMasterContext->masterConHandle,
									       pMasterContext->valuesRecBuffer,
										   pValue,
										   valueLength,
										   pLateAssignDesc->valueOff);
		}
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = replaceRefreshedAssignment(pMasterContext,
						pVarLastMblockFirstAssignDesc->variableHandle,
						varLastMblockFirstHandle,
						pVarLastMblockFirstAssignDesc,
						assignPacket,
						origAssignPacket,
						pValue,
						valueLength);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_5(
				"(con=0x%lx): late assignment Var"
				" %u packet %s; failed to replaceRefreshedAssignment (%u[%s]).",
				pMasterContext->masterConHandle,
				pVarLastMblockFirstAssignDesc->variableHandle,
				MetaUtlXi64ToHex(assignPacket, hex64Buffer),
				metaStatus,
				MetaUtlStatusToString(metaStatus));
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getNewRecAssign -- return new Record Assignment
 *
 * This function returns the Handle for a new Assignment in a Context's Record
 * Assignment Buffer, initializing its Descriptor with the Context pointers.
 *
 * INPUTS
 *		pMasterContext			-> Master Context Descriptor
 *		assignPacket			the packet at which the Assignment is made
 *		bIsFirstRefreshedAssign	this is the first refreshed assignment in the mblock
 *
 * OUTPUTS
 *		returns				Assignment handle, or META_NULL_HANDLE on error
 *		new Assignment Desc		the following have been set
 *			contextDLink.prev
 *			contextDLink.next
 *		pMasterContext				the following have been updated, as required
 *			firstPostCutAssign
 *			numAssigns
 *		other Assignment Descs	the following have been updated, as required
 *			contextDLink.prev
 *			contextDLink.next
 *
 ******************************************************************************/
static META_ASSIGNMENT getNewRecAssign	(
							 VAR_MASTER_CONTEXT	   *pMasterContext,
							 META_PACKET_NUM		assignPacket,
							 XBOOL					bIsFirstRefreshedAssign)
{
	META_DEBUG_DEFINE_FUNC("getNewRecAssign");

	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pAssignDesc;
	ASSIGNMENT_DESC		   *pNextAssign;
	ASSIGNMENT_DESC		   *pPrevAssign;
	ASSIGNMENT_DLINK	   *pPrevDLink;
	ASSIGNMENT_DLINK	   *pNextDLink;
	META_ASSIGNMENT			newAssign;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	pNextAssign = NULL;
	pPrevAssign = NULL;

	/*
	  First set the Handle for the new Assignment.
	 */
	newAssign = pMasterContext->numAssigns + META_BASE_HANDLE;

	/*
	  If the Record Assignment Descriptors buffer is full, get rid of the first
	  Descriptor.
	 */
	if ((newAssign - pMasterContext->firstRecAssign) >= pMasterContext->recAssignBufLen)
	{
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, pMasterContext->firstRecAssign)) == NULL)
		{
			META_PRINT_FATAL_2( "getNewRecAssign: Error accessing First Record Assignment %lu in Context 0x%lx!",
						  pMasterContext->firstRecAssign,
						  pMasterContext->masterConHandle);
			return(META_NULL_HANDLE);
		}
		/*
		  If this is the most recent Assignment for the Variable, and/or the
		  first since the most recent cut, copy it to its Variable Descriptor.
		 */
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, pAssignDesc->variableHandle)) == NULL)
		{
			return(META_NULL_HANDLE);
		}
		if (pAssignDesc->varDLink.next == META_NULL_HANDLE)
		{
			META_PRINT_DEBUG_2( "getNewRecAssign: Copying Assignment %lu to Variable %u's Latest.",
						  pMasterContext->firstRecAssign,
						  pAssignDesc->variableHandle);
			pVarMstrDesc->latestAssignDesc = *pAssignDesc;
		}
		pMasterContext->firstRecAssign++;
	}

	/*
	  Find this Assignment's position among the Context's Record Assignment
	  Descriptors.
	 */
	pPrevDLink	= &pMasterContext->assignListHead;
	pNextDLink	= &pMasterContext->assignListHead;
	while (pNextDLink->prev != META_NULL_HANDLE)
	{
		if ((pPrevAssign = getRecAssignPtr(pMasterContext, pNextDLink->prev)) == NULL)
		{
			META_PRINT_WARN_3( "getNewRecAssign: New Assignment %lu, at packet %s, before Assignment %lu not in buffer!",
						  newAssign,
						  MetaUtlXi64ToHex(assignPacket, hex64Buffer),
						  pNextDLink->prev);
			return(META_NULL_HANDLE);
		}
		/*
		  If this Assignment is before the new one, make it the "previous" and
		  break out of the loop.
		 */
		if (XI64GE(&assignPacket, &pPrevAssign->assignPacket))
		{
			pPrevDLink = &pPrevAssign->contextDLink;
			break;
		}

		/* WORKAROUND which needs to be fixed in a more proper way.
			There's a problem that we have, when an assignment in the linked list
			points to ITSELF. In this case we have an infinite loop without any system call (tight loop)
			and the box is stuck (hard reset required on HR20).
			To avoid it is the following code, however once the reason for that behavior
			is found - this code should be removed.

			This is LIVE2 CQ104878
		*/
		/* if the current previous is the same as the previous for the "next" previous it means
			that we have an assignment pointing to itself */
		if (pPrevAssign->contextDLink.prev == pNextDLink->prev)
		{
			return META_NULL_HANDLE;
		}
		/* end of workaround */

		/*
		  If this Assignment is after the new one, make it the "next" (for now).
		 */
		pNextAssign = pPrevAssign;
		pNextDLink = &pNextAssign->contextDLink;
	}

	/*
	  Get the new Assignment's Descriptor, and set the various Context links.
	 */
	if ((pAssignDesc = getRecAssignPtr(pMasterContext, newAssign)) == NULL)
	{
		META_PRINT_FATAL_2( "getNewRecAssign: Error getting new Assignment %lu  in Context 0x%lx!",
					  newAssign,
					  pMasterContext->masterConHandle);
		return(META_NULL_HANDLE);
	}

	pAssignDesc->contextDLink.prev	= pNextDLink->prev;
	pAssignDesc->contextDLink.next	= pPrevDLink->next;
	/*
	  In the global linked list, the assignment before the first refreshed
	  assignment is in the previous mblock. The next pointer never points
	  to the next mblock, it remains NULL.
	  And thus we don't update the next pointer of the previous assignment
	  in case of the first refreshed assignment.
	 */
	if (bIsFirstRefreshedAssign == XFALSE)
	{
		pPrevDLink->next			= newAssign;
	}

	pNextDLink->prev				= newAssign;
	if (pAssignDesc->contextDLink.prev != META_NULL_HANDLE)
	{
		if (writeAssignDesc(pMasterContext, pAssignDesc->contextDLink.prev, pPrevAssign) != META_SUCCESS)
		{
			return(META_NULL_HANDLE);
		}
	}
	if (pAssignDesc->contextDLink.next != META_NULL_HANDLE)
	{
		if (writeAssignDesc(pMasterContext, pAssignDesc->contextDLink.next, pNextAssign) != META_SUCCESS)
		{
			return(META_NULL_HANDLE);
		}
	}

	pMasterContext->numAssigns++;
	return (newAssign);
}

/******************************************************************************
 *
 * flushRecAssignments -- flush the Record Assignments to the disk
 *
 * This function flushes the Record Assignment Descriptors to the disk, by
 * writing those that have changed since the last flush.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Assignments flushed,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS flushRecAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("flushRecAssignments");

	META_STATUS				status;

	/*
	  Flush the Assignments buffer.
	 */
	if ((status = MetaFlushRecordBuffer(pMasterContext->masterConHandle,
										pMasterContext->assignsRecBuffer,
										NULL)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If there have been no new Assignments since the last flush, just return.
	 */
	if (pMasterContext->recAssignsFlushed >= pMasterContext->numAssigns)
	{
		META_PRINT_DEBUG_0( "flushRecAssignments: No new Assignments.");
		return(META_FAIL_NOTHING_WRITTEN);
	}

	/*
	  Update the number of Assignments flushed, and return success.
	 */
	pMasterContext->recAssignsFlushed = pMasterContext->numAssigns;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * writeAssignDesc -- write an Assignment Descriptor
 *
 * This function writes up an Assignment Descriptor to its position within the
 * Assignment Descriptor file.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		assignHandle		Assignment handle
 *		pAssignDesc			-> Assignment Descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Assignment written,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS writeAssignDesc	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("writeAssignDesc");

	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	META_FILE_OFF			fileOffset;
	XI64					temp64;

	/*
	  Convert the Assignment Descriptor to MSB format.
	 */
	if ((status = MetaUtlStructToMsb(pAssignDesc,
									 assignFieldDescs,
									 msbBuffer,
									 pMasterContext->assignMsbLen)) != META_SUCCESS)
	{
		META_PRINT_FATAL_0( "writeAssignDesc: Assignment Descriptor MSB error!");
		return(status);
	}

	/* fileOffset = (assignHandle - META_BASE_HANDLE) * pMasterContext->assignMsbLen; */
	XI64SetLong(&fileOffset, 0, assignHandle - META_BASE_HANDLE);
	XI64SetLong(&temp64, 0, pMasterContext->assignMsbLen);
	XI64Mul(&fileOffset, &fileOffset, &temp64);

	if ((status = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
										pMasterContext->assignsRecBuffer,
										msbBuffer,
										pMasterContext->assignMsbLen,
										fileOffset)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getNextContextAssign -- return the next context Assignment
 *
 * This function returns the handle of the next Assignment in the global link
 * list, after the one specified
 * returning NULL assignment only if greater than end packet (MFS)
 *
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterContext		-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if an assignment is returned,
 *						failure status if not
 *		pNextAssignHandle	next assignment handle, if META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS getNextContextAssign	(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									META_ASSIGNMENT			assignHandle,
									META_ASSIGNMENT		   *pNextAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("getNextContextAssign");

	META_STATUS			status;
	ASSIGNMENT_DESC	    assignDesc;

#ifdef META_MFS_PLATFORM
	META_ASSIGNMENT	       nextAssignHandle;
	ASSIGNMENT_DESC		   nextAssignDesc;
#endif

	status = getAssignDesc(pPlayContext,
						   pMasterContext,
						   assignHandle,
						   &assignDesc);

#ifdef META_MFS_PLATFORM
	if (status == META_SUCCESS)
	{
		/* check if the next assignment is still in the vfile.  */
		if (assignDesc.contextDLink.next != META_NULL_HANDLE)
		{
			status = contextDlinkGetNextAssign(pPlayContext,
											   pMasterContext,
											   &assignDesc,
											   &nextAssignHandle,
											   &nextAssignDesc);
		}
	}

	/* check if nextAssignDesc.assignPacket <= endPkt */
	if (status == META_SUCCESS)
	{
		if(   (assignDesc.contextDLink.next != META_NULL_HANDLE)
		   && (!XI64GR(&nextAssignDesc.assignPacket, &(pPlayContext->endPkt)))
		   )
		{
			*pNextAssignHandle = assignDesc.contextDLink.next;
		}
		else
		{
            META_PRINT_DEBUG_1(
                         "getNextContextAssign :"
                         "Next to 0x%lx is META_NULL_HANDLE, returning NULL",
                         assignHandle);
			*pNextAssignHandle = META_NULL_HANDLE;
		}
	}
#else
	if (status == META_SUCCESS)
	{
		*pNextAssignHandle = assignDesc.contextDLink.next;
	}
#endif

	return(status);
}

/******************************************************************************
 *
 * getPrevContextAssign -- return the previous Assignment
 *
 * This function returns the handle of the previous Assignment in the global
 * link list, before the one specified.
 *
 * The logic of moveCurrentBackward is applied here as well.
 * Only assignments with packets that are greater than the start packet are
 * returned.
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterContext		-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if an assignment is returned,
 *						failure status if not
 *		pPrevAssignHandle	previous assignment handle, if META_SUCCESS
 *
 ******************************************************************************/

static META_STATUS getPrevContextAssign	(
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pPrevAssignHandle)
{
	META_STATUS			status;
	ASSIGNMENT_DESC	    assignDesc;

#ifdef META_MFS_PLATFORM
	ASSIGNMENT_DESC		   prevAssignDesc;
#endif

	status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc);

#ifdef META_MFS_PLATFORM
	if (status == META_SUCCESS)
	{
		/* check if the previous assignment is still in the vfile.  */
		if (assignDesc.contextDLink.prev != META_NULL_HANDLE)
		{
			status = getAssignDesc(pPlayContext,
								   pMasterContext,
								   (assignDesc.contextDLink.prev),
								   &prevAssignDesc);

		}
	}

	if (status == META_SUCCESS)
	{
		/*
		  The logic of moveCurrentBackward is applied here as well.
		  Only assignments with packets that are greater than the start packet
		  are returned.
		  prevAssignDesc.assignPacket may NOT be smaller than startPkt and
		  assignDesc.assignPacket must be greater than startPkt.
		*/
		if(    (assignDesc.contextDLink.prev != META_NULL_HANDLE)
			&& (XI64GE(&(prevAssignDesc.assignPacket), &(pPlayContext->startPkt)))
		  )
		{
			*pPrevAssignHandle = assignDesc.contextDLink.prev;
		}
		else
		{
			*pPrevAssignHandle = META_NULL_HANDLE;
		}
	}
#else
	if (status == META_SUCCESS)
	{
		*pPrevAssignHandle = assignDesc.contextDLink.prev;
	}
#endif

	return(status);
}

/******************************************************************************
 *
 * getNextRealVarAssign -- return the next real assignment (not refresh)
 *						  in the variable link list
 *
 *  The calculation takes into account whether we should skip GCed mblocks
 *
 * INPUTS
 *		playConHandle		Metadata Context for the playback
 *		pAssignDesc         the current assign Descriptor
 *		bShouldSkipGCed     whether the next assignment can jump over GCed mblocks
 *
 * OUTPUTS
 *		pNextAssignHandle	the next assignment or META_NULL_HANDLE if not exist
 *		pNextAssignDesc		optional parameter, return the next assign Descriptor if exist
 *		returns				status
 *
 ******************************************************************************/
static META_STATUS getNextRealVarAssign(META_CONTEXT		playConHandle,
										ASSIGNMENT_DESC	   *pAssignDesc,
										XBOOL				bShouldSkipGCed,
										META_ASSIGNMENT	   *pNextAssignHandle,
										ASSIGNMENT_DESC	   *pNextAssignDesc)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("getNextRealVarAssign");
#endif

	META_STATUS				metaStatus;
	META_ASSIGNMENT			nextAssignHandle;
	ASSIGNMENT_DESC			currentAssignDesc;
 	ASSIGNMENT_DESC			nextAssignDesc;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	PLAY_CONTEXT_INFO	    playConInfo;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	int						i;

	i=0;
#endif


	metaStatus = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);

	/*
	  Get the Master Context and acquiring the semaphore
	 */
	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getMasterContextAndSem(playConInfo.masterConHandle,
									  &pMasterContext);
	}

	if (metaStatus == META_SUCCESS)
	{
		metaStatus = getPlayContext(playConHandle,
								    META_NULL_HANDLE,
									&pPlayContext);
	}
	if (metaStatus == META_SUCCESS)
	{
		/*
		  Look for next real assignment, skip refreshed assignments
		*/
		currentAssignDesc = *pAssignDesc;
		do
		{
			metaStatus = varDlinkGetNextAssign(pPlayContext,
											   pMasterContext,
											   currentAssignDesc.variableHandle,
											   currentAssignDesc.varDLink.next,
											   currentAssignDesc.assignPacket,
											   bShouldSkipGCed,
											   XTRUE, /* allow reading from disk */
											   &nextAssignHandle,
											   &nextAssignDesc);
		    if(		(metaStatus == META_SUCCESS)
			    &&	(nextAssignHandle != META_NULL_HANDLE)
		      )
		    {
			    currentAssignDesc = nextAssignDesc;
		    }

		    META_PRINT_TRACE_5(
					     "getNextRealVarAssign : iteration=%d,"
					     " currentAssignPacket=%s nextAssignDesc.origAssignPacket=%s"
					     " nextAssignDesc.assignPacket=%s, nextAssignHandle=0x%lx",
					     i++,
					     MetaUtlXi64ToHex(pAssignDesc->assignPacket ,hex64Buffer1),
					     MetaUtlXi64ToHex(nextAssignDesc.origAssignPacket, hex64Buffer2),
					     MetaUtlXi64ToHex(nextAssignDesc.assignPacket, hex64Buffer3),
					     nextAssignHandle);

		} while (   (metaStatus == META_SUCCESS)
			     && (nextAssignHandle != META_NULL_HANDLE)
				 &&	(XI64Equal(&(pAssignDesc->assignPacket),
				               &(nextAssignDesc.origAssignPacket)))
				);
	}

	if (metaStatus == META_SUCCESS)
	{
		if(pNextAssignDesc != NULL)
		{
			*pNextAssignDesc = nextAssignDesc;
		}
		if (pNextAssignHandle != NULL)
		{
			*pNextAssignHandle = nextAssignHandle;
		}
	}

	return(releaseContext(playConInfo.masterConHandle, metaStatus, XTRUE));
}

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getNextCachedAssign -- return the next cached assignment (also refresh) in the variable link list
 *
 *
 *  This function assume that if we found an assignment which is bigger than the current one,
 *	and there are no more cached assignments, this is the relevant assignment,
 *	and there are no more assignments between the current and the found.
 *
 * INPUTS
 *		pPlayContext			play Context
 *		pMasterContext		master context
 *		variableHandle		the variable handle of the request assignment
 *		nextAssignHandle		the known next assignment handle (may be null, if the client don't know this informantion)
 *		currentAssignPacket	the packet to look from
 *
 * OUTPUTS
 *		pNextAssignHandle	the next assignment or META_NULL_HANDLE if not exist
 *		pNextAssignDesc		optional parameter, return the next assign Descriptor if exist
 *		returns				status META_FAIL_DATA_NOT_IN_BUFFER if not nothing was found
 *								META_WARN_AFTER_END, if the found assignment is after end
 *								META_SUCCESS if relevant data was found
 *							error status otherwise
 *
 ******************************************************************************/
static META_STATUS getNextCachedAssign(	VAR_PLAY_CONTEXT	   *pPlayContext,
										VAR_MASTER_CONTEXT	   *pMasterContext,
										META_VARIABLE			variableHandle,
										META_ASSIGNMENT			nextAssignHandle,
										META_PACKET_NUM 		currentAssignPacket,
										META_ASSIGNMENT 	   *pNextAssignHandle,
										ASSIGNMENT_DESC 	   *pNextAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getNextRealVarAssign");

	META_STATUS 			metaStatus;
	META_PACKET_NUM 		endPkt;
	ASSIGNMENT_DESC			nextAssignDesc;
	META_ASSIGNMENT			returnedNextAssignHandle;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
#endif

	returnedNextAssignHandle = META_NULL_HANDLE;

	metaStatus = varDlinkGetNextAssign(pPlayContext,
									   pMasterContext,
									   variableHandle,
									   nextAssignHandle,
									   currentAssignPacket,
									   XTRUE, /* skip GC */
									   XFALSE, /* don't read from disk*/
									   &returnedNextAssignHandle,
									   &nextAssignDesc);
	META_GO_ERROR_3((metaStatus==META_SUCCESS) || (metaStatus==META_FAIL_DATA_NOT_IN_BUFFER),
					"varDlinkGetNextAssign failed for play con 0x%lx, var=%u, packet=%s",
					pPlayContext->playConHandle,
					variableHandle,
					MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer1));

	if ((returnedNextAssignHandle==META_NULL_HANDLE) || (metaStatus==META_FAIL_DATA_NOT_IN_BUFFER))
	{
		/* there is no data, exit (not an error) */
		metaStatus = META_FAIL_DATA_NOT_IN_BUFFER;
		META_GO_IMMEDIATE();
	}
	metaStatus = MetaMfsGetPlaybackBoundaries (pPlayContext->playConHandle, XTRUE, NULL, NULL, NULL, NULL, &endPkt, NULL);
	META_GO_ERROR_3(metaStatus==META_SUCCESS,
					"MetaMfsGetPlaybackBoundaries failed for play con 0x%lx, var=%u, packet=%s",
					pPlayContext->playConHandle,
					variableHandle,
					MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer1));

	if (XI64GR(&nextAssignDesc.origAssignPacket, &endPkt))
	{
		metaStatus = META_WARN_AFTER_END;
	}

	if (pNextAssignDesc != NULL)
	{
		*pNextAssignDesc = nextAssignDesc;
	}

	if (pNextAssignHandle != NULL)
	{
		*pNextAssignHandle = returnedNextAssignHandle;
	}

META_EXIT_POINT:
	return metaStatus;
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getPrevCachedAssign -- return the prev cached assignment (also refresh) in the variable link list
 *
 *
 *  This function assume that if we found an assignment which is smalled than the current one,
 *	and there are no more cached assignments, this is the relevant assignment,
 *	and there are no more assignments between the current and the found.
 *
 * INPUTS
 *		pPlayContext			play Context
 *		pMasterContext		master context
 *		currentAssignDesc		the assignment to look from
 *
 * OUTPUTS
 *		pNextAssignHandle	the next assignment or META_NULL_HANDLE if not exist
 *		pPrevAssignDesc		return the previous assign Descriptor if exist
 *		returns				status META_FAIL_DATA_NOT_IN_BUFFER if not nothing was found
 *								META_WARN_BEFORE_BEGIN, if the found assignment is before beging of vfile
 *								META_SUCCESS if relevant data was found
 *							error status otherwise
 *
 ******************************************************************************/
static META_STATUS getPrevCachedAssign(	VAR_PLAY_CONTEXT	   *pPlayContext,
										VAR_MASTER_CONTEXT	   *pMasterContext,
										const ASSIGNMENT_DESC  *pCurrentAssignmentDes,
										ASSIGNMENT_DESC 	   *pPrevAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getPrevCachedAssign");

	META_STATUS 			metaStatus;
	META_PACKET_NUM 		startPkt;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
#endif

	metaStatus = MetaMfsGetPlaybackBoundaries (pPlayContext->playConHandle, XTRUE, NULL, NULL, &startPkt, NULL, NULL, NULL);
	META_GO_ERROR_3(metaStatus==META_SUCCESS,
					"MetaMfsGetPlaybackBoundaries failed for play con 0x%lx, var=%u, packet=%s",
					pPlayContext->playConHandle,
					pCurrentAssignmentDes->variableHandle,
					MetaUtlXi64ToHex(pCurrentAssignmentDes->origAssignPacket, hex64Buffer1));

	if (	(!XI64GR(&pCurrentAssignmentDes->origAssignPacket, &startPkt))
		||	(pCurrentAssignmentDes->varDLink.prev == META_NULL_HANDLE))
	{
		metaStatus = META_WARN_BEFORE_BEGIN;
		META_GO_IMMEDIATE();
	}

	metaStatus = getCachedAssignDescIfValueCached(
								pPlayContext,
								pMasterContext,
								pCurrentAssignmentDes->varDLink.prev,
								pPrevAssignDesc);

	META_GO_ERROR_3((metaStatus==META_SUCCESS) || (metaStatus==META_FAIL_DATA_NOT_IN_BUFFER),
					"getCachedAssignDescIfValueCached failed for play con 0x%lx, var=%u, packet=%s",
					pPlayContext->playConHandle,
					pCurrentAssignmentDes->variableHandle,
					MetaUtlXi64ToHex(pCurrentAssignmentDes->origAssignPacket, hex64Buffer1));

META_EXIT_POINT:
	return metaStatus;
}
#endif

/******************************************************************************
 *
 * getAssignInEffectByVarAtBoundaryByMblock -- returns the assignment that is in effect at the
 *						  	start vfile boundary - this returns the assignment of the same
 *							variable type as passed to it in mblockStartAssignHandle
 *
 *  It is assumed that the proper mblock is passed as a parameter
 *
 * INPUTS
 *		pPlayContext				play context
 *		pMasterContext      		master context
 *		mblockStartAssignHandle			handle of the first assignment of this var in the mblock
 *		pMblockStartAssignDesc		descriptor of the first assignment in the mblock
 *		boundaryStartPkt			pkt of the start of the boundary
 *
 * OUTPUTS
 *		pAssignHandle				the handle of the assignment that is in effect at the
 *								startPkt of the vfile boundary
 *
 *		returns					META_SUCCESS if OK, failure on error
 *
 ******************************************************************************/
static META_STATUS getAssignInEffectByVarAtBoundaryByMblock(
										VAR_PLAY_CONTEXT	*pPlayContext,
										VAR_MASTER_CONTEXT	*pMasterContext,
										META_ASSIGNMENT		mblockStartAssignHandle,
										ASSIGNMENT_DESC		*pMblockStartAssignDesc,
										META_PACKET_NUM		boundaryStartPkt,
										META_ASSIGNMENT	   *pAssignHandle)
{
	META_DEBUG_DEFINE_FUNC("getAssignInEffectByVarAtBoundaryByMblock");

	META_STATUS 	status;
	META_ASSIGNMENT	nextAssignHandle;
	META_ASSIGNMENT	currAssignHandle;
	ASSIGNMENT_DESC	nextAssignDesc;
	ASSIGNMENT_DESC	currAssignDesc;

	status				= META_SUCCESS;
	currAssignHandle 	= mblockStartAssignHandle;
	currAssignDesc 		= *pMblockStartAssignDesc;
	nextAssignHandle = currAssignDesc.varDLink.next;
	if (nextAssignHandle != META_NULL_HANDLE)
	{
		status = getAssignDesc(pPlayContext,
								   pMasterContext,
								   nextAssignHandle,
								   &nextAssignDesc);
		if (META_SUCCESS != status)
		{
			META_PRINT_ERROR_3("getAssignDesc failed: status = %d, "
								"con = 0x%lx, playCon = 0x%lx",
								status,
								pMasterContext->masterConHandle,
								pPlayContext->playConHandle);
		}
	}

	while (		(status == META_SUCCESS)
			&&	(nextAssignHandle != META_NULL_HANDLE)
			&&	(XI64GR(&boundaryStartPkt, &(nextAssignDesc.assignPacket)))
		  )
	{
		currAssignHandle	= nextAssignHandle;
		currAssignDesc		= nextAssignDesc;
		nextAssignHandle = currAssignDesc.varDLink.next;
		if (nextAssignHandle != META_NULL_HANDLE)
		{
			status = getAssignDesc(pPlayContext,
									   pMasterContext,
									   nextAssignHandle,
									   &nextAssignDesc);
			if (META_SUCCESS != status)
			{
				META_PRINT_ERROR_3("getAssignDesc failed: status = %d, "
									"con = 0x%lx, playCon = 0x%lx",
									status,
									pMasterContext->masterConHandle,
									pPlayContext->playConHandle);
			}
		}
	}

	/*
		When the while loop finishes, currAssignHandle is the handle of the
		assignment in effect at boundaryStartPkt
	*/
	*pAssignHandle = currAssignHandle;

	return(status);
}

/******************************************************************************
 *
 * varDlinkGetNextAssign -- return the next Assign in the Var link list.
 *							It returns refresh assignment too
 *
 *  *** It is assumed that the semaphore is already acquired ***
 *
 *  The calculation takes into account whether we should skip GCed mblocks
 *
 * INPUTS
 *		pPlayContext				Metadata Context for the playback
 *		pMasterContext			Metadata Master Context of the playback
 *		variableHandle			variable handle
 *		nextAssignHandle			may be null if currentAssignPacket has a value
 *		currentAssignPacket		relevant only if nextAssignHandle is null
 *		bShouldSkipGCed     		whether the next assignment can jump over GCed mblocks
 *		bReadingFromDiskAllowed	true if disk access is allowed
 *
 * OUTPUTS
 *		pNextAssignHandle	the next assignment or META_NULL_HANDLE if not exist
 *		pNextAssignDesc		if not NULL, return the next assign Descriptor if exist
 *		returns				META_SUCCESS if assignment has been returned,
 *						    error status otherwise.
 *
 ******************************************************************************/
static META_STATUS varDlinkGetNextAssign(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									META_VARIABLE			variableHandle,
									META_ASSIGNMENT 		nextAssignHandle,
									META_PACKET_NUM 		currentAssignPacket,
									XBOOL					bShouldSkipGCed,
									XBOOL					bReadingFromDiskAllowed,
									META_ASSIGNMENT	       *pNextAssignHandle,
									ASSIGNMENT_DESC	       *pNextAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("varDlinkGetNextAssign");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		currentMblock;
	META_MIT_ASSIGN_MBLOCK		nextMblock;
	META_MIT_ATTRIBUTES			negativeAttributes;
	MASTER_CONTEXT_INFO			masterConInfo;
#ifndef META_NON_DEBUG
	META_HEX64					hex64Buffer1;
	UNUSED_ARGUMENT(hex64Buffer1);
#endif


	metaStatus			= META_SUCCESS;
	negativeAttributes	= META_MIT_ATTRIBUTE_UNDEFINED;

	if(pNextAssignHandle != NULL)
	{
		*pNextAssignHandle = META_NULL_HANDLE;
	}

	META_PRINT_DEBUG_3(
				   "varDlinkGetNextAssign: varHandle=%u varDLink.next=%lu, current packet=%s",
				   variableHandle,
				   nextAssignHandle,
				   MetaUtlXi64ToHex(currentAssignPacket, hex64Buffer1));

	if (META_NULL_HANDLE == nextAssignHandle)
	{
		/*
		Get the Master Context Info, returning failure on error.
		*/
		if ((metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
			XFALSE,
			&masterConInfo)) != META_SUCCESS)
		{

			META_PRINT_FATAL_0(
				"varDlinkGetNextAssign: MetaUtlGetMasterContextInfo failed ");
			return(metaStatus);
		}
		if(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		{
			metaStatus = MetaMitGetAssignMblockByPacket(pPlayContext->playConHandle,
													currentAssignPacket,
													&currentMblock);

			if (META_SUCCESS == metaStatus)
			{
				if (currentMblock.mblockNum == META_INVALID_MBLOCK_NUM)
				{
					META_PRINT_FATAL_0(
						"varDlinkGetNextAssign: no current mblock");

					metaStatus = META_FAIL_INTERNAL;
				}
			}
			if (META_SUCCESS == metaStatus)
			{
				if (bShouldSkipGCed == XTRUE)
				{
					negativeAttributes = META_MIT_ATTRIBUTE_WAS_GCED;
				}
				metaStatus = MetaMitGetNextAssignMblock(
											pPlayContext->playConHandle,
										    currentMblock.mblockNum,
										    META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
										    negativeAttributes,
										    &nextMblock);
			}

			if (   (META_SUCCESS == metaStatus)
				&& (nextMblock.mblockNum != META_INVALID_MBLOCK_NUM)
				&& (   (bShouldSkipGCed == XTRUE)
				    || (   (bShouldSkipGCed == XFALSE)
					    && ((nextMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
					)
				   )
			)
			{
				metaStatus = getFirstVarAssignInMblock(
										pPlayContext,
										pMasterContext,
										variableHandle,
										&nextMblock,
										bReadingFromDiskAllowed,
										pNextAssignHandle,
										pNextAssignDesc);
			}
		}/*(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)*/
	}
	else
	{
		META_PRINT_TRACE_1(
					   "varDlinkGetNextAssign: nextAssignHandle=%u",
					   nextAssignHandle);
		if(pNextAssignHandle != NULL)
		{
			*pNextAssignHandle = nextAssignHandle;
		}
		if(pNextAssignDesc != NULL)
		{
			if (bReadingFromDiskAllowed == XFALSE)
			{
#ifdef META_AD_SMART
				metaStatus = getCachedAssignDescIfValueCached(
												pPlayContext,
												pMasterContext,
												nextAssignHandle,
												pNextAssignDesc);
#else
				META_PRINT_ERROR_0("META_AD_SMART is not defined, bReadingFromDiskAllowed must be false");
				metaStatus = META_FAILURE;
#endif
			}
			else
			{
				metaStatus = getAssignDesc(pPlayContext,
										   pMasterContext,
										   nextAssignHandle,
										   pNextAssignDesc);
			}
		}
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getFirstVarAssignInMblock -- return the first Assignment of the given variable
 *								in the mblock
 *
 *  *** It is assumed that the semaphore is already acquired ***
 *
 * INPUTS
 *		pPlayContext		Metadata Context for the playback
 *		pMasterContext		Metadata Master Context of the playback
 *		varHandle			The required assign handle
 *		pAssignMblock       the mblock to search at
 *
 * OUTPUTS
 *		pFirstAssignHandle	the first assignment or META_NULL_HANDLE if not exist
 *		pFirstAssignDesc	optional parameter, return the first assign Descriptor if exist
 *		returns				META_SUCCESS, error status otherwise
 *
 ******************************************************************************/
static META_STATUS getFirstVarAssignInMblock(
								VAR_PLAY_CONTEXT	      *pPlayContext,
								VAR_MASTER_CONTEXT	      *pMasterContext,
								META_VARIABLE			   varHandle,
								META_MIT_ASSIGN_MBLOCK	  *pAssignMblock,
								XBOOL					   bReadingFromDiskAllowed,
								META_ASSIGNMENT		      *pFirstAssignHandle,
								ASSIGNMENT_DESC		      *pFirstAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getFirstVarAssignInMblock");

	META_STATUS					metaStatus;
	META_ASSIGNMENT				firstAssignHandle;
	ASSIGNMENT_DESC				firstAssignDesc;
	XBOOL						bFound;
	VAR_MASTER_DESC		       *pVarMstrDesc;

	metaStatus	= META_SUCCESS;
	bFound		= XFALSE;

	if(pFirstAssignHandle)
	{
		*pFirstAssignHandle = META_NULL_HANDLE;
	}

	firstAssignHandle = META_NULL_HANDLE;


	pVarMstrDesc = getVarMasterDesc(pMasterContext, varHandle);
	if (pVarMstrDesc == NULL)
	{
		META_PRINT_FATAL_2(
					"getFirstVarAssignInMblock: con=0x%lx, Couldn't find variable for varHandle(%d)",
					pMasterContext->masterConHandle,
					varHandle);

		META_ASSERT;

		metaStatus = META_FAIL_INTERNAL;
	}
	else
	{
		META_PRINT_DEBUG_7(
			"getFirstVarAssignInMblock: con=0x%lx pVarMstrDesc->assignListHead.next=%lu pAssignMblock->firstAssign=%lu"
			" pAssignMblock->mblockNum=%u, varHandle=%u, pAssignMblock->numAssigns=%u, pMasterContext->numAssigns=%lu",
			pPlayContext->playConHandle,
			pVarMstrDesc->assignListHead.next,
			pAssignMblock->firstAssign,
			pAssignMblock->mblockNum,
			varHandle,
			pAssignMblock->numAssigns,
			pMasterContext->numAssigns);
	}

	if (	(metaStatus == META_SUCCESS)
		&&	(pVarMstrDesc->assignListHead.next != META_NULL_HANDLE)
	   )
	{
		/*
		  In case first assign in current mblock, is greater than the first assign of the variable
		  Then the assignment of the variable must be one of the refresh assignments,
		  so we can search from varHandle offset.
		*/
		if(pAssignMblock->firstAssign >= pVarMstrDesc->assignListHead.next)
		{
			/*
			 varHandle is smaller then first assign, so it might be in the refresh point
			  We will scan for the right variable from the expected place backward in
			  case there are defined variables without assignments
			*/
			firstAssignHandle = pAssignMblock->firstAssign + varHandle - META_BASE_HANDLE;

			if (   (pAssignMblock->numAssigns != META_INVALID_NUM_ENTRIES)
				&& (firstAssignHandle > (pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1))
			   )
			{
				firstAssignHandle = pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1;
			}
			else if (firstAssignHandle > pMasterContext->numAssigns)
			{
				/*make sure we are not trying to read an assignment that is not in the mblock*/
				if (pMasterContext->numAssigns > (pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1) )
				{
					firstAssignHandle = (pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1);
				}
				else
				{
					firstAssignHandle = pMasterContext->numAssigns;
				}
			}

			META_PRINT_DEBUG_4(
						  "getFirstVarAssignInMblock: con=0x%lx var=%u firstAssign=%lu"
						  " firstAssignInMblock=%lu",
						  pPlayContext->playConHandle,
						  varHandle,
						  firstAssignHandle,
						  pAssignMblock->firstAssign);

			while ( 	(META_SUCCESS == metaStatus)
					&&	(XFALSE == bFound))
			{
				if (bReadingFromDiskAllowed == XFALSE)
				{
#ifdef META_AD_SMART
					metaStatus = getCachedAssignDescIfValueCached(
														pPlayContext,
														pMasterContext,
														firstAssignHandle,
														&firstAssignDesc);
					if (metaStatus == META_FAIL_DATA_NOT_IN_BUFFER)
					{
						firstAssignHandle = META_NULL_HANDLE;
						break;
					}
#else
					META_PRINT_ERROR_0("META_AD_SMART is not defined, bReadingFromDiskAllowed must be false");
					metaStatus = META_FAILURE;
#endif
				}
				else
				{
					metaStatus = getAssignDesc(pPlayContext,
											   pMasterContext,
											   firstAssignHandle,
											   &firstAssignDesc);

					if(META_SUCCESS != metaStatus)
					{
						firstAssignHandle = META_NULL_HANDLE;

						META_PRINT_FATAL_2(
							"getFirstVarAssignInMblock: failed to get the current"
							" assignment descriptor, assignHandle=%lu  ! (metaStatus=%d)",
							firstAssignHandle,
							metaStatus);
					}
				}

				if (	(metaStatus == META_SUCCESS)
					&&	(firstAssignDesc.variableHandle == varHandle))
				{
					bFound = XTRUE;
					if (pFirstAssignDesc != NULL)
					{
						*pFirstAssignDesc = firstAssignDesc;
					}

				}
				/*
				  If it is the first one in the mblock and we didn't found it is
				  an error.
				  It doesn't matter if prev = META_NULL_HANDLE
				*/
				else if (firstAssignDesc.contextDLink.prev < pAssignMblock->firstAssign)
				{
					META_PRINT_ERROR_0(
						"getFirstVarAssignInMblock: first Var assignment wasn't found"
						" in the refresh section");

					firstAssignHandle	= META_NULL_HANDLE;
					metaStatus			= META_FAILURE;
					META_ASSERT;
				}
				else
				{
					--firstAssignHandle;
				}

				META_PRINT_DEBUG_1(
							 "getFirstVarAssignInMblock: "
							 "firstAssignDesc.variableHandle=%u",
							 firstAssignDesc.variableHandle);
			}

		}
		else
		{
			/*
			   In case the first assign of the variable is in the current
			   mblock or this is the last mblock, this is also the first assignment in the mblock
			*/
			if(	  (pAssignMblock->numAssigns == META_INVALID_NUM_ENTRIES)
			   || (	  (pAssignMblock->numAssigns != META_INVALID_NUM_ENTRIES)
				   && ((pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1) >=
											   pVarMstrDesc->assignListHead.next)
				  )
			  )
			{
				firstAssignHandle = pVarMstrDesc->assignListHead.next;
				if (pFirstAssignDesc != NULL)
				{

					if (bReadingFromDiskAllowed == XFALSE)
					{
#ifdef META_AD_SMART
						metaStatus = getCachedAssignDescIfValueCached(
												pPlayContext,
												pMasterContext,
												firstAssignHandle,
												pFirstAssignDesc);
#else
						META_PRINT_ERROR_0("META_AD_SMART is not defined, bReadingFromDiskAllowed must be false");
						metaStatus = META_FAILURE;
#endif
					}
					else
					{
						metaStatus = getAssignDesc(pPlayContext,
												   pMasterContext,
												   firstAssignHandle,
												   pFirstAssignDesc);
					}
				}
			}
		}
	}

	if (pFirstAssignHandle != NULL)
	{
		*pFirstAssignHandle = firstAssignHandle;
	}

	return(metaStatus);
}


/******************************************************************************
 *
 * getFirstVarAssignInMblockInBoundaries -- return the first Assignment of the given variable
 *								in the mblock within vfile boundaries
 *
 *  *** It is assumed that the semaphore is already acquired ***
 *
 * INPUTS
 *		pPlayContext		Metadata Context for the playback
 *		pMasterContext		Metadata Master Context of the playback
 *		varHandle			The required assign handle
 *		pAssignMblock       the mblock to search at
 *
 * OUTPUTS
 *		pFirstAssignHandle	the first assignment or META_NULL_HANDLE if not exist
 *		pFirstAssignDesc	optional parameter, return the first assign Descriptor if exist
 *		returns				META_SUCCESS, error status otherwise
 *
 ******************************************************************************/
static META_STATUS getFirstVarAssignInMblockInBoundaries(
								VAR_PLAY_CONTEXT	      *pPlayContext,
								VAR_MASTER_CONTEXT	      *pMasterContext,
								META_VARIABLE			   varHandle,
								META_MIT_ASSIGN_MBLOCK	  *pAssignMblock,
								META_ASSIGNMENT		      *pFirstAssignHandle,
								ASSIGNMENT_DESC		      *pFirstAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getFirstVarAssignInMblockInBoundaries");

	META_STATUS 			status;
	META_ASSIGNMENT 	   	assignHandle;
	ASSIGNMENT_DESC			assignDesc;
	XBOOL					bIsRealPlay;
	PLAY_CONTEXT_INFO	    playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	META_PACKET_NUM			startPkt;
	META_PACKET_NUM			endPkt;


	status = getFirstVarAssignInMblock(pPlayContext,
									   pMasterContext,
									   varHandle,
									   pAssignMblock,
									   XTRUE, /* allow reading from disk */
									   &assignHandle,
									   &assignDesc);
	if (META_SUCCESS != status)
	{
		META_PRINT_ERROR_4(
			"getFirstVarAssignInMblock failed status=%d, "
			"masterCon=0x%lx, playCon=0x%lx varHandle=%d",
			status,
			pMasterContext->masterConHandle,
			pPlayContext->playConHandle,
			varHandle);
	}
	else if (assignHandle != META_NULL_HANDLE)
	{
		if (META_SUCCESS == status)
		{
			status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo);
			if (META_SUCCESS != status)
			{
				META_PRINT_ERROR_2(
					"MetaUtlGetMasterContextInfo failed: status=%d, masterConHandle=0x%lx",
					status,
					pMasterContext->masterConHandle);
			}
		}
		if (META_SUCCESS == status)
		{
			status = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle, &playConInfo);
			if (META_SUCCESS != status)
			{
				META_PRINT_ERROR_2(
					"MetaUtlGetPlayContextInfo failed: status=%d, playConHandle=0x%lx",
					status,
					pPlayContext->playConHandle);
			}
		}
		if (META_SUCCESS == status)
		{
			bIsRealPlay =  MetaUtlIsRealPlayback(pPlayContext->playConHandle, &playConInfo, &masterConInfo);
			if (bIsRealPlay == XTRUE)
			{
#ifdef META_MFS_PLATFORM
				META_PRINT_TRACE_0( "calling MetaMfsGetPlaybackBoundaries");
				status = MetaMfsGetPlaybackBoundaries ( pPlayContext->playConHandle,
														XTRUE,
														NULL,
														NULL,
														&startPkt,
														NULL,
														&endPkt,
														NULL);
#else
				XI64SetLong(&startPkt, 0 ,0);
				MetaUtlSetInvalidUI64(&endPkt);
#endif
				if (status != META_SUCCESS)
				{
					META_PRINT_ERROR_2(
						"MetaMfsGetPlaybackBoundaries failed: status=%d, playConHandle=0x%lx",
						status,
						pPlayContext->playConHandle);
				}
				if (status == META_SUCCESS)
				{
					/*
						if the startPkt is greater than the pkt of the first assignment
						in the mblock so search for the first
						proper assignment that is valid for the vfile boundaries
					*/
					if (XI64GR(&startPkt, &(assignDesc.assignPacket)))
					{
						status = getAssignInEffectByVarAtBoundaryByMblock(
												pPlayContext,
												pMasterContext,
												assignHandle,
												&assignDesc,
												startPkt,
												&assignHandle);
					}
				}
			}
		}
	}

	if (META_SUCCESS == status)
	{
		if(pFirstAssignHandle)
		{
			*pFirstAssignHandle = assignHandle;
		}
		if (pFirstAssignDesc != NULL)
		{
			*pFirstAssignDesc = assignDesc;
		}
	}

	return(status);
}


/******************************************************************************
 *
 * contextDlinkGetNextAssign -- return the next Assign in the global link list
 *
 *  If this is new format, it returns refresh assignment too
 *  ** We don't skip over holes, so if pAssignDesc->varDLink.next is
 *     META_NULL_HANDLE and the next mblock is GCed, META_NULL_HANDLE is
 *	   returned ***
 *
 *  *** It is assumed that the semaphore is already acquired ***
 *
 * INPUTS
 *		pPlayContext		Metadata Context for the playback
 *		pMasterContext		Metadata Master Context of the playback
 *		pAssignDesc         the current assign Descriptor
 *
 * OUTPUTS
 *		pNextAssignHandle	the next assignment or META_NULL_HANDLE if not exist
 *		pNextAssignDesc		if not NULL, return the next assign Descriptor if exist
 *		returns				META_SUCCESS if assignment has been returned,
 *						    error status otherwise.
 *
 ******************************************************************************/
static META_STATUS contextDlinkGetNextAssign(
									VAR_PLAY_CONTEXT	   *pPlayContext,
									VAR_MASTER_CONTEXT	   *pMasterContext,
									ASSIGNMENT_DESC		   *pAssignDesc,
									META_ASSIGNMENT	       *pNextAssignHandle,
									ASSIGNMENT_DESC	       *pNextAssignDesc)
{
	META_STATUS					metaStatus;
	META_ASSIGNMENT				nextAssignHandle;
	META_MIT_ASSIGN_MBLOCK		currentMblock;
	META_MIT_ASSIGN_MBLOCK		nextMblock;
	MASTER_CONTEXT_INFO			masterConInfo;

	nextAssignHandle = META_NULL_HANDLE;
	metaStatus = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
										     XFALSE,
											 &masterConInfo);

	if (META_SUCCESS == metaStatus)
	{
		nextAssignHandle = pAssignDesc->contextDLink.next;

		if (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
		{
			if (META_NULL_HANDLE == nextAssignHandle)
			{
				metaStatus = MetaMitGetAssignMblockByPacket(pPlayContext->playConHandle,
															pAssignDesc->assignPacket,
															&currentMblock);

				if (META_SUCCESS == metaStatus)
				{
					metaStatus = MetaMitGetNextAssignMblock(
											pPlayContext->playConHandle,
											currentMblock.mblockNum,
											META_MIT_ATTRIBUTE_UNDEFINED, /* positive */
											META_MIT_ATTRIBUTE_UNDEFINED, /* negative */
											&nextMblock);
				}

				/* We stop the search if the newxt mblcok is GCed */
				if (   (META_SUCCESS == metaStatus)
					&& (nextMblock.mblockNum != META_INVALID_MBLOCK_NUM)
					&& ((nextMblock.attributes & META_MIT_ATTRIBUTE_WAS_GCED) == 0)
				   )
				{
					nextAssignHandle = nextMblock.firstAssign;
				}
			}
		} /* (masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE) */
	}

	if (pNextAssignHandle != NULL)
	{
		*pNextAssignHandle = nextAssignHandle;

		if (   (pNextAssignDesc != NULL)
			&& (nextAssignHandle != META_NULL_HANDLE)
		   )
		{
			metaStatus = getAssignDesc(pPlayContext,
									   pMasterContext,
									   nextAssignHandle,
									   pNextAssignDesc);
		}
	}

	return(metaStatus);
}

#ifdef META_AD_SMART
/******************************************************************************
 *
 * calcAssignmentOffsetsInFile -- calculates the file offsets, in XI64 format
 *
 * This function returns the start, length, and end offsets of the assignment
 *
 * INPUTS
 *		pMasterContext		-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS
 *		assignStartOffset	Offset of the start of the assignment
 *		assignEndOffset		Offset of the end of the assignment
 *
 ******************************************************************************/
static META_STATUS calcAssignmentOffsetsInFile	(VAR_MASTER_CONTEXT	   		*pMasterContext,
									 		META_ASSIGNMENT		assignHandle,
											META_FILE_OFF		*pAssignStartOffset,
											META_FILE_OFF		*pAssignEndOffset)
{
	XI64		assignMsbLen64;

	/*	assignStartOffset = (assignHandle - META_BASE_HANDLE) * pMasterContext->assignMsbLen; */
	XI64SetLong(pAssignStartOffset, 0, assignHandle - META_BASE_HANDLE);
	XI64SetLong(&assignMsbLen64, 0, pMasterContext->assignMsbLen);
	XI64Mul(pAssignStartOffset, pAssignStartOffset, &assignMsbLen64);
	XI64Add(pAssignEndOffset, pAssignStartOffset, &assignMsbLen64);

	return (META_SUCCESS);
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getCachedAssignDesc -- return an Assignment Descriptor if it's cached at PLAY buffer
 *
 * This function fetches an Assignment Descriptor, returning it to the caller,
 * if it can do so without reading from the disk, and fails otherwise.
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterContext		-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor returned,
 *						META_FAIL_DATA_NOT_IN_BUFFER if data not in buffer
 *						otherwise failure status
 *		pAssignDesc			Assignment Descriptor, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getCachedAssignDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_ASSIGNMENT		assignHandle,
										 ASSIGNMENT_DESC	   *pAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getCachedAssignDesc");

	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	META_FILE_OFF			assignStartOffset;
	META_FILE_OFF			assignEndOffset;

	status = META_SUCCESS;

	META_PRINT_DEBUG_1("Starting for assign handle = %u", assignHandle);

	/* Check for assignHandle beyond the end of this Context's Assignments */
	META_GO_SET_WARN_2(	(assignHandle - META_BASE_HANDLE) < pMasterContext->numAssigns,
						status, META_FAIL_INVALID_ASSIGNMENT,
						"meta_var checkAssignDescInBuffer: Assignment %u, total %u!",
						assignHandle, pMasterContext->numAssigns);

	/* Calculate the offsets of the assignment */
	status = calcAssignmentOffsetsInFile(pMasterContext,
								assignHandle,
								&assignStartOffset,
								&assignEndOffset);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* Check if the assignment is in the play buffer */
	status = MetaBufCheckIfDataIsBuffered(pPlayContext->playConHandle,
											pPlayContext->assignsPlayBuffer,
											assignStartOffset,
											assignEndOffset);
	if (status == META_FAIL_DATA_NOT_IN_BUFFER)
	{
		META_PRINT_TRACE_1("assign handle %u, is not buffered", assignHandle);
		META_GO_IMMEDIATE();
	}

	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* Read in the Assignment */
	status = MetaReadPlayBuffer(pPlayContext->playConHandle,
								pPlayContext->assignsPlayBuffer,
								msbBuffer,
								pMasterContext->assignMsbLen,
								assignStartOffset);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* Convert the Assignment from MSB format */
	status = MetaUtlMsbToStruct(msbBuffer,
								&pMasterContext->assignMsbHead[1],
								pMasterContext->assignMsbHead[0],
								pAssignDesc,
								assignFieldDescs);
	META_GO_ERROR_0(status == META_SUCCESS, "meta_var getCachedAssignDesc: Assignment MSB error!");

	/*
	  In legacy recordings, the field origAssignPacket didn't exist and
	  there were no refreshed assignment, all the assignment were real
	 */
	if (pMasterContext->descVersion < DARWIN_DESC_VER)
	{
		pAssignDesc->origAssignPacket = pAssignDesc->assignPacket;
	}
META_EXIT_POINT:
	return (status);
}
#endif

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getCachedAssignDescIfValueCached -- return an Assignment Descriptor if it's cached at PLAY buffer
 *									and the value is also cached at PLAY buffer
 *
 * There is need to verify that the data and the value are cached in order to avoid reading from the
 * disk if only one of them (descriptor or value) are cached.
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterContext	-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor returned,
 *						META_FAIL_DATA_NOT_IN_BUFFER if data not in buffer
 *						otherwise failure status
 *		pAssignDesc			Assignment Descriptor, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getCachedAssignDescIfValueCached(VAR_PLAY_CONTEXT		*pPlayContext,
													VAR_MASTER_CONTEXT	 	*pMasterContext,
													META_ASSIGNMENT			assignHandle,
													ASSIGNMENT_DESC			*pAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getCachedAssignDescIfValueCached");
	META_STATUS 			status;

	META_PRINT_TRACE_3(	"master con=0x%lx, play con=0x%lx, assign handle =%u",
						pMasterContext->masterConHandle, pPlayContext->playConHandle, assignHandle);

 	status = getCachedAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc);
	if (status == META_FAIL_DATA_NOT_IN_BUFFER)
	{
		META_PRINT_TRACE_3( "master con=0x%lx, play con=0x%lx, assign handle %u, is not buffered",
							pMasterContext->masterConHandle, pPlayContext->playConHandle, assignHandle);
		META_GO_IMMEDIATE();
	}
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = checkAssignValueInBuffer(pPlayContext, pAssignDesc->valueOff, pAssignDesc->valueLength);
META_EXIT_POINT:
	return (status);
}
#endif


/******************************************************************************
 *
 * getAssignDesc -- return an Assignment Descriptor
 *
 * This function fetches an Assignment Descriptor, returning it to the caller.
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterContext		-> Context Master Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor returned,
 *						failure status if not
 *		pAssignDesc			Assignment Descriptor, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getAssignDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("getAssignDesc");

	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	ASSIGNMENT_DESC		   *pRecAssignDesc;
	META_FILE_OFF			fileOffset;
	XI64					temp64;
	XI64					assignMsbLen64;
	MASTER_CONTEXT_INFO		masterConInfo;
	PLAY_CONTEXT_INFO		playConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
											  XFALSE,
											  &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	if ((status = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle,
											&playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Check for assignHandle beyond the end of this Context's Assignments.
	 */
	if ((assignHandle - META_BASE_HANDLE) >= pMasterContext->numAssigns)
	{
		META_PRINT_WARN_2( "meta_var getAssignDesc: Assignment %lu, total %lu!",
					  assignHandle,
					  pMasterContext->numAssigns);
		META_ASSERT;
		return(META_FAIL_INVALID_ASSIGNMENT);
	}

	/*
	  If the Assignment is among the Record Assignment Descriptors, just copy it
	  to the caller's buffer.
	 */
	if ((pRecAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) != NULL)
	{
		*pAssignDesc = *pRecAssignDesc;
	}

	/*
	  Otherwise, read it from the playback buffer.
	 */
	else
	{
	/*	fileOffset = (assignHandle - META_BASE_HANDLE) * pMasterContext->assignMsbLen; */
		XI64SetLong(&fileOffset, 0, assignHandle - META_BASE_HANDLE);
		XI64SetLong(&assignMsbLen64, 0, pMasterContext->assignMsbLen);
		XI64Mul(&fileOffset, &fileOffset, &assignMsbLen64);

		/*
		  If we're in the middle of a Set Position, or this is the Play Context
		  of the Master Context or data only playback, just Window this
		  Assignment.
		 */
		if (   (pPlayContext->firstChanged != META_NULL_HANDLE)
			|| (MetaUtlIsRealPlayback(pPlayContext->playConHandle,
									  &playConInfo,
									  &masterConInfo) == XFALSE)
		   )
		{
			XI64Add(&temp64, &fileOffset, &assignMsbLen64);
			setWindowRange(pPlayContext,
						   pPlayContext->assignsPlayBuffer,
						   pPlayContext->assignPlayWinWid,
						   fileOffset,
						   temp64, /* fileOffset + pMasterContext->assignMsbLen, */
						   Zero64,
						   0);
		}
		/*
		  Otherwise, try to Window this Assignment together with Current Range.
		 */
		else
		{
			setWindowRange(pPlayContext,
						   pPlayContext->assignsPlayBuffer,
						   pPlayContext->assignPlayWinWid,
						   pPlayContext->currentAssignStart,
						   pPlayContext->currentAssignEnd,
						   fileOffset,
						   pMasterContext->assignMsbLen);
		}
		/*
		  Now that we've Windowed it, read in the Assignment and convert it from
		  MSB format.
		 */
		if ((status = MetaReadPlayBuffer(pPlayContext->playConHandle,
										 pPlayContext->assignsPlayBuffer,
										 msbBuffer,
										 pMasterContext->assignMsbLen,
										 fileOffset)) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaUtlMsbToStruct(msbBuffer,
										 &pMasterContext->assignMsbHead[1],
										 pMasterContext->assignMsbHead[0],
										 pAssignDesc,
										 assignFieldDescs)) != META_SUCCESS)
		{
			META_PRINT_FATAL_0( "meta_var getAssignDesc: Assignment MSB error!");
			return(status);
		}
		/*
		  In legacy recordings, the field origAssignPacket didn't exist and
		  there were no refreshed assignment, all the assignment were real
		 */
		if (pMasterContext->descVersion < DARWIN_DESC_VER)
		{
			pAssignDesc->origAssignPacket = pAssignDesc->assignPacket;
		}
	}

	return(META_SUCCESS);
}

#ifdef META_AD_SMART
/******************************************************************************
 *
 * checkAssignValueInBuffer -- check if the assignment value is buffered
 *
 * This function checks if reading from disk is required for fetching the
 * assignment value with the given offset and length.
 * Calling getAssignValue for this value, if this function returns success
 * shouldn't cause disk read.
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		valueOff			the value offset
 *		valueLength			the value length
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor is buffered,
 *						failure status if not
 *
 ******************************************************************************/
static META_STATUS checkAssignValueInBuffer(VAR_PLAY_CONTEXT		*pPlayContext,
								  			META_FILE_OFF			valueOff,
								  			INT_VALUE_LENGTH		valueLength)
{
	META_STATUS				metaStatus;
	XI64					valueEnd;

	XI64SetLong(&valueEnd, 0, valueLength);
	XI64Add(&valueEnd, &valueEnd, &valueOff);

	metaStatus = MetaBufCheckIfDataIsBuffered(pPlayContext->playConHandle,
												pPlayContext->valuesPlayBuffer,
												valueOff,
												valueEnd);

	return (metaStatus);
}
#endif

/******************************************************************************
 *
 * getValueByAssignHandle -- return the assignment descriptor and value
 *
 *   This function returns the descriptor and Value assigned to a Meta Data Variable.
 *	 If the boolean flag bReadFromDiskAllowed is set to true, same as MetaGetAssignValue.
 *	 If bReadFromDiskAllowed is false, will read the value only if it is buffered,
 *	 and will fail if read from disk is required to read the value.
 *
 *  *** It is the responsibility of the caller to allocate buffer which is
 *		large enough ***
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		assignHandle		-> the Assignment's handle
 *		bufferLength		-> length of the buffer in which to return the Value
 *		bReadFromDiskAllowed		-> boolean flag to set if reading from disk is allowed
 *		assignDesc			the assignment's descriptor
 *		valueBuffer			buffer in which to return the Value {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *		pValueLength		the length of the Value, if META_SUCCESS or
 *							META_FAIL_BUFFER_TOO_SHORT
 *
 * OUTPUTS
 *		returns			META_SUCCESS if both Descriptor and value returned,
 *						failure status if not
 *		assignDesc		the descriptor, if META_SUCCESS
 *		valueBuffer		the value, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getValueByAssignHandle	(META_CONTEXT			playConHandle,
								 PLAY_CONTEXT_INFO	   *pPlayConInfo,
								 VAR_MASTER_CONTEXT	   *pMasterContext,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 XBOOL					bReadFromDiskAllowed,
								 ASSIGNMENT_DESC	   *pAssignDesc,
								 void				   *pValueBuffer,
								 META_VALUE_LENGTH	   *pValueLength)
{
	META_DEBUG_DEFINE_FUNC("getValueByAssignHandle");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	MASTER_CONTEXT_INFO	    masterConInfo;
	ASSIGNMENT_DESC	   		assignDesc;

	/* Get the Master Context Info */
	status = MetaUtlGetMasterContextInfo(pPlayConInfo->masterConHandle, XFALSE, &masterConInfo);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	/* If reading from disk is not allowed, get the assignment descriptor only if buffered */
	if (bReadFromDiskAllowed == XTRUE)
	{
		status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc);
	}
	else
	{
#ifdef META_AD_SMART
		status = getCachedAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc);
#else
		META_PRINT_ERROR_0("META_AD_SMART is not defined, bReadingFromDiskAllowed must be false");
		status = META_FAILURE;
#endif
	}

	META_GO_WARN_1(	(status == META_SUCCESS) || (status==META_FAIL_DATA_NOT_IN_BUFFER),
					"failed to get desc for assignment handle = %lu", assignHandle);

	status = getValueByAssignDesc(	pPlayContext,
									pPlayConInfo,
									&assignDesc,
									bufferLength,
									bReadFromDiskAllowed,
									pValueBuffer,
									pValueLength);

	META_GO_WARN_3(	(status == META_SUCCESS) || (status==META_FAIL_DATA_NOT_IN_BUFFER),
					"getValueByAssignDesc failed to get assignment value [assign handle = %lu] status=%s [%u]",
					assignHandle,
					MetaUtlStatusToString(status),
					status);

	if (pAssignDesc != NULL)
	{
		*pAssignDesc = assignDesc;
	}
META_EXIT_POINT:
	return (status);
}

/******************************************************************************
 *
 * getValueByAssignDesc -- return the assignment value
 *
 *   This function returns Value of a given assignment descriptor.
 *	 the data will be read from the disk only if the called allow disk access.
 *
 *  *** It is the responsibility of the caller to allocate buffer which is large enough ***
 *
 * INPUTS
 *		pPlayContext		-> Play Context Descriptor
 *		pPlayConInfo		-> play context info
 *		assignDesc			the assignment's descriptor
 *		bufferLength		-> length of the buffer in which to return the Value
 *		bReadFromDiskAllowed	-> boolean flag to set if reading from disk is allowed
 *		valueBuffer			buffer in which to return the Value {SIZEPARAM(bufferLength) SIZECONST(UNDIFINED)}
 *		pValueLength		the length of the Value, if META_SUCCESS or
 *							META_FAIL_BUFFER_TOO_SHORT
 *
 * OUTPUTS
 *		returns			META_SUCCESS if both Descriptor and value returned,
 *						failure status if not
 *		assignDesc		the descriptor, if META_SUCCESS
 *		valueBuffer		the value, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getValueByAssignDesc	(
								VAR_PLAY_CONTEXT	   *pPlayContext,
								PLAY_CONTEXT_INFO	   *pPlayConInfo,
								ASSIGNMENT_DESC 	   *pAssignDesc,
								META_VALUE_LENGTH		bufferLength,
								XBOOL					bReadFromDiskAllowed,
								void				   *pValueBuffer,
								META_VALUE_LENGTH	   *pValueLength)
{
	META_DEBUG_DEFINE_FUNC("getValueByAssignDesc");

	META_STATUS				status;
	MASTER_CONTEXT_INFO	    masterConInfo;

	status = MetaUtlGetMasterContextInfo(pPlayConInfo->masterConHandle, XFALSE, &masterConInfo);
	META_GO_ERROR_2(status==META_SUCCESS, "status=%s [%d]",MetaUtlStatusToString(status),status);

	if (pAssignDesc->valueLength > 0)
	{
		META_GO_SET(bufferLength >= pAssignDesc->valueLength, status ,META_FAIL_BUFFER_TOO_SHORT);
		*pValueLength = pAssignDesc->valueLength;

		/* If reading from disk is not allowed, get the assignment value if buffered */
		if (bReadFromDiskAllowed == XTRUE)
		{
			status = getAssignValue(pPlayContext,
									&masterConInfo,
									pAssignDesc->valueOff,
									pAssignDesc->valueLength,
									pValueBuffer);
		}
		else
		{
#ifdef META_AD_SMART
			status = getCachedAssignValue(	pPlayContext,
											pAssignDesc->valueOff,
											pAssignDesc->valueLength,
											pValueBuffer);
#else
			META_PRINT_ERROR_0("META_AD_SMART is not defined, bReadingFromDiskAllowed must be false");
			status = META_FAILURE;
#endif
		}

		META_GO_WARN_1(status == META_SUCCESS, "failed to get assignment value [playConHandle = %lu]", pPlayContext->playConHandle);
	}
META_EXIT_POINT:

	return (status);
}

#ifdef META_AD_SMART
/******************************************************************************
 *
 * getCachedAssignValue -- return the value if it's cached
 *
 * This function fetches the value, returning it to the caller,
 * if it can do so without reading from the disk, and fails otherwise.
 *
 *  *** It is the responsibility of the caller to allocate buffer which is
 *		large enough ***
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		valueOff			the value offset
 *		valueLength			the value length
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a value is returned,
 *						failure status if not
 *		pValue			the value, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getCachedAssignValue(VAR_PLAY_CONTEXT	   *pPlayContext,
										  META_FILE_OFF			valueOff,
										  INT_VALUE_LENGTH		valueLength,
										  void				   *pValue)
{
	META_STATUS				status;

	status = checkAssignValueInBuffer(pPlayContext,
											valueOff,
											valueLength);

	if (status == META_SUCCESS)
	{
		/* MetaReadPlayBuffer reads also from record buffer and disk */
		status = MetaReadPlayBuffer(pPlayContext->playConHandle,
										pPlayContext->valuesPlayBuffer,
										pValue,
										valueLength,
										valueOff);
	}

	return (status);
}
#endif

/******************************************************************************
 *
 * getAssignValue -- return the value
 *
 *  *** It is the responsibility of the caller to allocate buffer which is
 *		large enough ***
 *
 * INPUTS
 *		pPlayContext		-> Context Play Descriptor
 *		pMasterConInfo		-> the master context info
 *		valueOff			the value offset
 *		valueLength			the value length
 *
 * OUTPUTS
 *		returns			META_SUCCESS if a Descriptor returned,
 *						failure status if not
 *		pValue			the value, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS getAssignValue(VAR_PLAY_CONTEXT	   *pPlayContext,
								  MASTER_CONTEXT_INFO  *pMasterConInfo,
								  META_FILE_OFF			valueOff,
								  INT_VALUE_LENGTH		valueLength,
								  void				   *pValue)
{
	META_STATUS				metaStatus;
	XI64					temp64;
	PLAY_CONTEXT_INFO		playConInfo;

	metaStatus = MetaUtlGetPlayContextInfo(pPlayContext->playConHandle,
										   &playConInfo);

	if (metaStatus == META_SUCCESS)
	{
		/*
		  If this is the Play Context of the Master context or a data only
		  playback, just Window this Value.
		 */
		if (MetaUtlIsRealPlayback(pPlayContext->playConHandle,
								  &playConInfo,
								  pMasterConInfo) == XFALSE)
		{
			XI64SetLong(&temp64, 0, valueLength);
			XI64Add(&temp64, &temp64, &valueOff);
			setWindowRange(pPlayContext,
						   pPlayContext->valuesPlayBuffer,
						   pPlayContext->valPlayWinWid,
						   valueOff,
						   temp64,
						   Zero64,
						   0);
		}
		/*
		  Otherwise, try to Window this Assignment together with Current Range.
		 */
		else
		{
			setWindowRange(pPlayContext,
						   pPlayContext->valuesPlayBuffer,
						   pPlayContext->valPlayWinWid,
						   pPlayContext->currentValueStart,
						   pPlayContext->currentValueEnd,
						   valueOff,
						   valueLength);
		}

		metaStatus = MetaReadPlayBuffer(pPlayContext->playConHandle,
										pPlayContext->valuesPlayBuffer,
										pValue,
										valueLength,
										valueOff);
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * getRecAssignPtr -- return pointer to Record Assignment Descriptor
 *
 * This function looks up an Assignment in a Context's Record Assignment Buffer,
 * returning a pointer to the Assignment Descriptor, or NULL if the requested
 * Assignment is not in the Buffer.
 *
 * The function does *not* print an error message if the requested Assignment
 * Descriptor is not found, as the caller might not consider that an error.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		assignHandle		Assignment handle
 *
 * OUTPUTS
 *		returns			-> Assignment Descriptor, or NULL if not in buffer
 *
 ******************************************************************************/
static ASSIGNMENT_DESC *getRecAssignPtr	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_ASSIGNMENT		assignHandle)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("getRecAssignPtr");
#endif

	META_ASSIGNMENT		assignOffset;

	/*
	  Check whether this Assignment is in the Record Assignment Buffer.
	 */
	if (assignHandle < pMasterContext->firstRecAssign)
	{

		META_PRINT_TRACE_3(
			"getRecAssignPtr: "
			"masterConHandle=0x%lx, firstRecAssign=%u, assignHandle=%u",
			pMasterContext->masterConHandle,
			pMasterContext->firstRecAssign,
			assignHandle);

		return(NULL);
	}
	META_PRINT_TRACE_3(
		"getRecAssignPtr: "
		"masterConHandle=0x%lx, firstRecAssign=%u, assignHandle=%u",
		pMasterContext->masterConHandle,
		pMasterContext->firstRecAssign,
		assignHandle);

	assignOffset = assignHandle % pMasterContext->recAssignBufLen;
	return(pMasterContext->aRecAssignBuffer + assignOffset);
}

/******************************************************************************
 *
 * getVarMasterDesc -- return pointer to Variable Master Descriptor
 *
 * This function looks up an Variable in its Master Context Descriptor,
 * returning a pointer to the Variable Master Descriptor.
 *
 * INPUTS
 *		pMasterContext		-> Master Context Descriptor
 *		variableHandle		Variable handle
 *
 * OUTPUTS
 *		returns			-> Variable Descriptor, or NULL if invalid variableHandle
 *
 ******************************************************************************/
static VAR_MASTER_DESC *getVarMasterDesc	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle)
{
	META_DEBUG_DEFINE_FUNC("getVarMasterDesc");

	META_VARIABLE		variableOffset;

	variableOffset = variableHandle - META_BASE_HANDLE;
	if (variableOffset >= pMasterContext->numVars)
	{
		META_PRINT_FATAL_1( "meta_var getVarMasterDesc: Invalid Variable %u!",
					  variableHandle);
		META_ASSERT;
		return(NULL);
	}

	return(pMasterContext->aVarMstrDesc + variableOffset);
}

/******************************************************************************
 *
 * getVarPlayDesc -- return pointer to Variable Play Descriptor
 *
 * This function looks up an Variable in its Play Context Descriptor, returning a
 * pointer to the Variable Play Descriptor.
 *
 * INPUTS
 *		pPlayContext		-> Play Context Descriptor
 *		pMasterContext		-> Master Context Descriptor
 *		variableHandle		Variable handle
 *
 * OUTPUTS
 *		returns			-> Variable Descriptor, or NULL if invalid variableHandle
 *
 ******************************************************************************/
static VAR_PLAY_DESC *getVarPlayDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_VARIABLE			variableHandle)
{
	META_DEBUG_DEFINE_FUNC("getVarPlayDesc");

	META_VARIABLE		variableOffset;

	variableOffset = variableHandle - META_BASE_HANDLE;
	if (variableOffset >= pMasterContext->numVars)
	{
		META_PRINT_FATAL_1( "meta_var getVarMasterDesc: Invalid Variable %u!",
					  variableHandle);
		META_ASSERT;
		return(NULL);
	}

	return(pPlayContext->aVarPlayDesc + variableOffset);
}

/******************************************************************************
 *
 * setWindowRange -- set range of moving Window
 *
 * This function Windows a Playback Buffer to cover the range specified by the
 * parameters, as follows:
 *	- If the "optional" parameter is included, the function attempts to include
 *	  it within the range.  If this is not possible, the function just returns
 *	  success.
 *	- If the "optional" parameter is not included, the function attempts to
 *	  cover the specified range.  If this is not possible, the range is
 *	  truncated at the beginning.
 *
 * INPUTS
 *		pPlayContext			-> Play Context Descriptor
 *		contextBuffer			the Playback Buffer being Windowed
 *		bufferWidth				maximum width that may be Windowed
 *		rangeStart				start of the desired range
 *		rangeEnd				end of the desired range
 *		optionalStart			start of the "optional" parameter
 *		optionalLength			length of the "optional" parameter, or
 *								0 if there is no such parameter
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS setWindowRange	(VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_CONTEXT_FILE		contextBuffer,
									 META_BUFFER_OFF		bufferWidth,
									 META_FILE_OFF			rangeStart,
									 META_FILE_OFF			rangeEnd,
									 META_FILE_OFF			optionalStart,
									 META_BUFFER_OFF		optionalLength)
{
	META_DEBUG_DEFINE_FUNC("setWindowRange");

	XI64				temp64;
	XI64				bufferWidth64;
	XI64				optionalLength64;
	META_STATUS				metaStatus;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer1;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer1);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	metaStatus = META_SUCCESS;

	META_PRINT_TRACE_7(
				 "playCon=0x%lx, contextBuffer=%u"
				 " bufferWidth=%u, rangeStart=%s, rangeEnd=%s,"
				 " optionalStart=%s, optionalLength=%u",
				 pPlayContext->playConHandle,
				 contextBuffer,
				 bufferWidth,
				 MetaUtlXi64ToHex(rangeStart, hex64Buffer1),
				 MetaUtlXi64ToHex(rangeEnd, hex64Buffer2),
				 MetaUtlXi64ToHex(optionalStart, hex64Buffer3),
				 optionalLength);

    XI64SetLong(&bufferWidth64, 0, bufferWidth);
	if (optionalLength > 0)
	{
		if (XI64GR(&rangeStart, &optionalStart))
		{
			/*
			  The optional parameter is before the start of the range.  If we
			  can fit it and the range, do so.  Otherwise, just return success.
			 */
			XI64Sub(&temp64, &rangeEnd, &optionalStart);
			if (XI64GE(&bufferWidth64, &temp64))
			{
				rangeStart = optionalStart;
			}
			else
			{
				return(META_SUCCESS);
			}
		}
		else if (XI64GE(&optionalStart, &rangeEnd))
		{
			/*
			  The optional parameter is after the end of the range.  If we
			  can fit it and the range, do so.  Otherwise, just return success.
			 */
			/* if ((optionalStart + optionalLength - rangeStart) <= bufferWidth) */
			XI64SetLong(&optionalLength64, 0, optionalLength);
			XI64Add(&temp64, &optionalStart, &optionalLength64);
			XI64Sub(&temp64, &temp64, &rangeStart);
     		if (XI64GE(&bufferWidth64, &temp64))
			{
				XI64Add(&rangeEnd, &optionalStart, &optionalLength64);
			}
			else
			{
				return(META_SUCCESS);
			}
		}
		else
		{
			/*
			  The optional parameter is within the range, so just return success.
			 */
			return(META_SUCCESS);
		}
	}

	/*
	  There is no optional parameter, so Window as much of the requested range
	  as possible, truncating at the start if necessary.
	 */
	else
	{
		XI64Sub(&temp64, &rangeEnd, &rangeStart);
		if (XI64GR(&temp64, &bufferWidth64))
		{
			XI64Sub(&rangeStart, &rangeEnd, &bufferWidth64);
		}
	}

	META_PRINT_TRACE_4(
				 "Calling MetaWindowPlayBuffer with"
				 " pPlayContext->playConHandle=0x%lx, contextBuffer=%u, rangeStart=%s, rangeEnd=%s",
				 pPlayContext->playConHandle,
				 contextBuffer,
				 MetaUtlXi64ToHex(rangeStart, hex64Buffer1),
				 MetaUtlXi64ToHex(rangeEnd, hex64Buffer2));


	metaStatus = MetaWindowPlayBuffer(pPlayContext->playConHandle, contextBuffer, rangeStart, rangeEnd);
	if (metaStatus != META_SUCCESS)
	{
		META_PRINT_ERROR_8(
					"MetaWindowPlayBuffer failed, status = %d "
					 "playCon=0x%lx, contextBuffer=%u"
					 " bufferWidth=%lu, rangeStart=%s, rangeEnd=%s,"
					 " optionalStart=%s, optionalLength=%lu",
					 metaStatus,
					 pPlayContext->playConHandle,
					 contextBuffer,
					 bufferWidth,
					 MetaUtlXi64ToHex(rangeStart, hex64Buffer1),
					 MetaUtlXi64ToHex(rangeEnd, hex64Buffer2),
					 MetaUtlXi64ToHex(optionalStart, hex64Buffer3),
					 optionalLength);
	}

	return(metaStatus);

}

#ifdef META_PRINT_SEMAPHORE
static META_STATUS getMasterContextEx	(META_CONTEXT				masterConHandle,
										 VAR_MASTER_CONTEXT **ppMasterContext,
										 char *file,
										 int line)
{
	META_STATUS				status;
	META_CONTEXT_OFF		contextOff;

	contextOff = 0;
	/*
	Get the Master Context's Offset, returning failure if the Handle is not in the
	array.
	*/
	if ((status = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(status);
	}

	*ppMasterContext = &VariablesMasterContext[contextOff];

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
		*/
		if (bToPrint == XTRUE)
		{
			META_PRINT_WARN_3( "con=0x%lx, statusSoFar %u! called at line %d",
								masterConHandle,
								statusSoFar,
								line);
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
 * getMasterContextAndSem -- get pointer to a Master Context
 *
 * This function returns a pointer to a Master Context Descriptor, after checking that
 * the Master Context Handle is valid.  It also acquires the Master Context Semaphore, to
 * prevent multiple simultaneous access to the Context.
 *
 * INPUTS
 *		masterConHandle		Context number
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppMasterContext			-> Context Descriptor if successful
 *		semaphore			acquired if META_SUCCESS,
 *							otherwise not
 *
 ******************************************************************************/
static META_STATUS getMasterContextAndSem	(META_CONTEXT				masterConHandle,
									 VAR_MASTER_CONTEXT **ppMasterContext)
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
	*ppMasterContext = &VariablesMasterContext[contextOff];

	return(MetaUtlAcquireContextSem(masterConHandle));
}

#ifdef META_PRINT_RELEASE_CONTEXT_LINE
static META_STATUS releaseContextLine	(META_CONTEXT		masterConHandle,
										 META_STATUS		statusSoFar,
										 XBOOL				bToPrint,
										 int				line)
{
	META_DEBUG_DEFINE_FUNC("releaseContextLine");

	META_STATUS 			status;

	status = MetaUtlReleaseContextSem(masterConHandle);

	if (statusSoFar != META_SUCCESS)
	{
		/*
		Just making sure that error status will be printed.
		*/
		if (bToPrint == XTRUE)
		{
			META_PRINT_WARN_3( "con=0x%lx, statusSoFar %u! called at line %d",
								masterConHandle,
								statusSoFar,
								line);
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
		*/
		if (bToPrint == XTRUE)
		{
			META_PRINT_WARN_2( "meta_var releaseContext: con=0x%lx, statusSoFar %u!",
								masterConHandle,
								statusSoFar);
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
static META_STATUS getPlayContext	(META_CONTEXT				playConHandle,
									 META_CONTEXT				masterConHandle,
									 VAR_PLAY_CONTEXT   **ppPlayContext)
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
	*ppPlayContext = &VariablesPlayContext[contextOff];

	if(masterConHandle != META_NULL_HANDLE)
	{
		return(MetaUtlAcquireContextSem(masterConHandle));
	}

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * opMasterContextArrays -- perform operation on Master Context Arrays
 *
 * This function performs one of a number of operations on all of a Master Context
 * Descriptor Arrays.  These operations are combined in a single function,
 * because all use the same knowledge of the structure of the arrays.
 *
 * INPUTS
 *		pMasterContext			Master Context being operated upon
 *			maxVars				number of Variables for which we need descriptors
 *			maxGroups			number of Groups for which we need descriptors
 *			nameBlockLen		length of Names Block
 *							for OP_DEALLOC
 *			aGroupLookup		-> Group Lookup Array
 *			aVarLookup			-> Variable Lookup Array
 *			aVarMstrDesc		-> Variables Play Descriptor Array
 *			pNameBlock			-> Names Block
 *		op					OP_ALLOC OP_DEALLOC
 *
 * OUTPUTS
 *		returns			META_SUCCESS if operation succeeded, else failure status
 *		pMasterContext			for OP_ALLOC only
 *			aGroupLookup		-> Group Lookup Array
 *			aVarLookup			-> Variable Lookup Array
 *			aVarMstrDesc			-> Variables Master Descriptor Array
 *			pNameBlock			-> Names Block
 *		pMasterContext			for OP_DEALLOC only
 *			maxVars				cleared
 *			maxGroups			cleared
 *			nameBlockLen		cleared
 *
 ******************************************************************************/
static META_STATUS opMasterContextArrays	(VAR_MASTER_CONTEXT	   *pMasterContext,
											 OP_CONTEXT_ARRAY		op)
{
	META_DEBUG_DEFINE_FUNC("opMasterContextArrays");

	META_STATUS				status;
	unsigned int			groupMstrLookupArrayLen;
	unsigned int			varMstrLookupArrayLen;
	unsigned int			varMstrDescArrayLen;

	/*
	  Compute the size, in bytes, of each type of array.
	 */
	groupMstrLookupArrayLen	= pMasterContext->maxGroups	* sizeof(*pMasterContext->aGroupMstrLookup);
	varMstrLookupArrayLen	= pMasterContext->maxVars		* sizeof(*pMasterContext->aVarMstrLookup);
	varMstrDescArrayLen		= pMasterContext->maxVars		* sizeof(*pMasterContext->aVarMstrDesc);

	switch (op)
	{
	case OP_ALLOC:
		/*
		  Allocate memory for all of the arrays, initializing the contents to 0.
		  Return success if all allocations succeeded.
		 */
		if ((status = META_MEM_ALLOC(groupMstrLookupArrayLen, pMasterContext->masterConHandle, (void **)(&pMasterContext->aGroupMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aGroupMstrLookup, 0, groupMstrLookupArrayLen);
		if ((status = META_MEM_ALLOC(varMstrLookupArrayLen, pMasterContext->masterConHandle, (void **)(&pMasterContext->aVarMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aVarMstrLookup, 0, varMstrLookupArrayLen);
		if ((status = META_MEM_ALLOC(varMstrDescArrayLen, pMasterContext->masterConHandle, (void **)(&pMasterContext->aVarMstrDesc))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aVarMstrDesc, 0, varMstrDescArrayLen);
		if ((status = META_MEM_ALLOC(pMasterContext->nameBlockLen, pMasterContext->masterConHandle, (void **)(&pMasterContext->pNameBlock))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->pNameBlock, 0, (unsigned int)(pMasterContext->nameBlockLen));
		return(META_SUCCESS);

	case OP_DEALLOC:
		/*
		  Deallocate memory for all of the arrays, returning success.  Also
		  clear the number of entries in each array, to avoid possible confusion
		  in MetaVarContextStat.
		 */
		if ((status = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->aGroupMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->aVarMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->aVarMstrDesc))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = META_MEM_FREE(pMasterContext->masterConHandle, (void **)(&pMasterContext->pNameBlock))) != META_SUCCESS)
		{
			return(status);
		}
		pMasterContext->numGroups		= 0;
		pMasterContext->numVars			= 0;
		pMasterContext->nameBlockLen	= 0;
		return(META_SUCCESS);

	default:
		META_PRINT_FATAL_1( "Invalid Master Context Array Operation %u!",
					  op);
		return(META_FAIL_INTERNAL);
	}
}

/******************************************************************************
 *
 * opPlayContextArrays -- perform operation on Play Context Arrays
 *
 * This function performs one of a number of operations on all of a Play Context
 * Descriptor Arrays.  These operations are combined in a single function,
 * because all use the same knowledge of the structure of the arrays.
 *
 * INPUTS
 *		pPlayContext		Play Context being operated upon
 *		pMasterContext		Master Context associated with the play context
 *			aVarPlayDesc	-> Variables Play Descriptor Array
 *		op					OP_ALLOC OP_DEALLOC
 *
 * OUTPUTS
 *		returns			META_SUCCESS if operation succeeded, else failure status
 *		pPlayContext			for OP_ALLOC only
 *			aVarPlayDesc		-> Variables Play Descriptor Array
 *
 ******************************************************************************/
static META_STATUS opPlayContextArrays	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 OP_CONTEXT_ARRAY		op)
{
	META_DEBUG_DEFINE_FUNC("opPlayContextArrays");

	META_STATUS				status;
	unsigned int			groupPlayLookupArrayLen;
	unsigned int			varPlayLookupArrayLen;
	unsigned int			varPlayDescArrayLen;

	/*
	  Compute the size, in bytes, of each type of array.
	 */
	groupPlayLookupArrayLen	= pMasterContext->maxGroups	* sizeof(*pPlayContext->aGroupPlayLookup);
	varPlayLookupArrayLen	= pMasterContext->maxVars	* sizeof(*pPlayContext->aVarPlayLookup);
	varPlayDescArrayLen		= pMasterContext->maxVars	* sizeof(*pPlayContext->aVarPlayDesc);

	switch (op)
	{
	case OP_ALLOC:
		/*
		  Allocate memory for all of the arrays,
		  Return success if all allocations succeeded.
		 */
		if ((status = META_MEM_ALLOC(groupPlayLookupArrayLen, pPlayContext->playConHandle, (void **)(&pPlayContext->aGroupPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aGroupPlayLookup, 0, groupPlayLookupArrayLen);
		if ((status = META_MEM_ALLOC(varPlayLookupArrayLen, pPlayContext->playConHandle, (void **)(&pPlayContext->aVarPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aVarPlayLookup, 0, varPlayLookupArrayLen);
		if ((status = META_MEM_ALLOC(varPlayDescArrayLen, pPlayContext->playConHandle, (void **)(&pPlayContext->aVarPlayDesc))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aVarPlayDesc, 0, varPlayDescArrayLen);
		return(META_SUCCESS);

	case OP_DEALLOC:
		/*
		  Deallocate memory for all of the arrays, returning success.
		 */
		if ((status = META_MEM_FREE(pPlayContext->playConHandle, (void **)(&pPlayContext->aGroupPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = META_MEM_FREE(pPlayContext->playConHandle, (void **)(&pPlayContext->aVarPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = META_MEM_FREE(pPlayContext->playConHandle, (void **)(&pPlayContext->aVarPlayDesc))) != META_SUCCESS)
		{
			return(status);
		}
		return(META_SUCCESS);

	default:
		META_PRINT_FATAL_1( "Invalid Play Context Array Operation %u!",
					  op);
		return(META_FAIL_INTERNAL);
	}
}


/******************************************************************************
 *
 * updateLinkedListAfterTrim -- update the linked list after trim
 *
 * This function updates the variable linked list after trim
 *
 * INPUTS
 *		pMasterContext			Master Context being operated upon
 *		pPlayContext			Play Context being operated upon
 *		bFirstRecAssignChanged	indicate that the firstRecAssignment was changed
 *
 * OUTPUTS
 *		returns			META_SUCCESS if operation succeeded, else failure status
 *
 ******************************************************************************/
static META_STATUS updateLinkedListAfterTrim(VAR_MASTER_CONTEXT	   *pMasterContext,
											 VAR_PLAY_CONTEXT	   *pPlayContext,
											 XBOOL					bFirstRecAssignChanged)
{
	META_DEBUG_DEFINE_FUNC("updateLinkedListAfterTrim");

	VAR_MASTER_DESC		   *pVarMstrDesc;
	META_ASSIGNMENT			lastAssign;
	META_STATUS				status;
	ASSIGNMENT_DESC		   *pAssignDesc;
	XBOOL					bIsWriteNeeded;
	META_ASSIGNMENT			assignHandle;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	status = META_SUCCESS;
	bIsWriteNeeded = XFALSE;


	if (bFirstRecAssignChanged == XTRUE)
	{
		/*
			Read into the Record Assignments Buffer the latest Assignment and all
			that follow it.
		*/
		if (status == META_SUCCESS)
		{
			lastAssign = pMasterContext->firstRecAssign;
			for (assignHandle = lastAssign;
				assignHandle <= pMasterContext->numAssigns;
				assignHandle++)
			{
				META_PRINT_DEBUG_2(
					"updateLinkedListAfterTrim: assignHandle=%lu,"
					" pMasterContext->firstRecAssign=%lu",
					assignHandle,
					pMasterContext->firstRecAssign);

				if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
				{
					META_PRINT_FATAL_2(
						"updateLinkedListAfterTrim: Error accessing Assignment %lu in Context %lu!",
						assignHandle,
						pMasterContext->masterConHandle);
					status = META_FAILURE;
				}
				pMasterContext->firstRecAssign = META_MAX_ASSIGN;
				if (getAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc) != META_SUCCESS)
				{
					status = META_FAILURE;
				}
				pMasterContext->firstRecAssign = lastAssign;
			}
		}
	}

	/*
	  Now that the Assignments file is open, rewrite any Variables' last
	  Assignments that have changed.
	 */
	for (pVarMstrDesc = pMasterContext->aVarMstrDesc;
		 (		(pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars])
			&&	(status == META_SUCCESS)
		 );
		 pVarMstrDesc++)
	{
		lastAssign	= pVarMstrDesc->assignListHead.prev;
		if (lastAssign != META_NULL_HANDLE)
		{
			bIsWriteNeeded = XFALSE;

			/*
			  If this Assignment belongs in the Record Assignments Buffer, copy
			  it to there.
			 */
			if ((pAssignDesc = getRecAssignPtr(pMasterContext, lastAssign)) == NULL)
			{
				pAssignDesc = &pVarMstrDesc->latestAssignDesc;
				META_PRINT_TRACE_5(
								"updateLinkedListAfterTrim (con=0x%lx): latestAssignDesc is"
								" variableHandle[%d], pAssignDesc->valueOff[%s],"
								"  contextDLink.prev[%d], contextDLink.next[%d]",
								pMasterContext->masterConHandle,
								pAssignDesc->variableHandle,
								MetaUtlXi64ToHex(pAssignDesc->valueOff, hex64Buffer),
								pAssignDesc->contextDLink.prev,
								pAssignDesc->contextDLink.next);

			}

			/*
			If this is the latest Assignment in the Context, set its
			Context pointer.
			*/
			if ( (lastAssign == pMasterContext->assignListHead.prev) && (pAssignDesc->contextDLink.next
!= META_NULL_HANDLE))
			{
				pAssignDesc->contextDLink.next	= META_NULL_HANDLE;
				bIsWriteNeeded = XTRUE;
			}
			/*
			  If this wasn't the Variable's last Assignment before, make it so.
			  Then rewrite the Assignment, in case we've changed it.
			 */
			if (pAssignDesc->varDLink.next != META_NULL_HANDLE)
			{
				pAssignDesc->varDLink.next = META_NULL_HANDLE;
				bIsWriteNeeded = XTRUE;
			}

			if(bIsWriteNeeded == XTRUE)
			{
				META_PRINT_DEBUG_6(
								"updateLinkedListAfterTrim (con=0x%lx): calling writeAssignDesc with"
								" variableHandle[%d], lastAssign[%lu],  pAssignDesc->valueOff[%s],"
								"  contextDLink.prev[%lu], contextDLink.next[%lu]",
								pMasterContext->masterConHandle,
								pAssignDesc->variableHandle,
								lastAssign,
								MetaUtlXi64ToHex(pAssignDesc->valueOff, hex64Buffer),
								pAssignDesc->contextDLink.prev,
								pAssignDesc->contextDLink.next);


				status = writeAssignDesc(pMasterContext, lastAssign, pAssignDesc);
			}
		}
	}

	return(status);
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
	VAR_MASTER_CONTEXT		*pMasterContext;
	META_PACKET_NUM			recordInitialPacket;
	META_TIME				recordInitialTime;
	XBOOL					bContextAcquired;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	ASSIGNMENT_DESC		   *pAssignDesc;
	META_ASSIGNMENT			lastAssign;
	MASTER_CONTEXT_INFO		masterConInfo;
	int						i;
	META_ASSIGNMENT			origFirstRecAssign;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	bContextAcquired	= XFALSE;
	status				= META_SUCCESS;

	META_PRINT_DEBUG_2( "prepareRecordNotify Con 0x%lx activity=%d",
		masterConHandle,
		prepareActivity);

	if (prepareActivity == META_PREPARE_ACTIVITY_OPEN_INDEX_FILES)
	{

		/*
			IMPORTANT!!!!!!!

			This assumes (rightfully so) that prepareRecordNotify of meta_ind
			has already been called, and thus recordInitial has been updated with
			the number of null packets added by media streamer.
		*/
		status = MetaIndexGetRecordInitialPosByMaster(masterConHandle,&recordInitialPacket, &recordInitialTime);

		if (status == META_SUCCESS)
		{
			status = getMasterContextAndSem(masterConHandle, &pMasterContext);
			if (status != META_SUCCESS)
			{
				META_PRINT_ERROR_2("getMasterContextAndSem failed for Con 0x%lx, status = %d",
								   masterConHandle,
								   status);
			}
		}
		else
		{
			META_PRINT_ERROR_2("prepareRecordNotify failed call to "
							   "MetaIndexGetRecordInitialPosByMaster for Con 0x%lx, status = %d",
							   masterConHandle,
							   status);
		}

		if (status == META_SUCCESS)
		{
			bContextAcquired = XTRUE;
#ifdef META_BUILD_FUSION

			if (pMasterContext->bPacketsAlreadyAdded == XFALSE)
			{
				/*
					recordInitialPacket will contain the first packet of the
					append point as stored in meta_ind, NOT including the null
					padding.
					meta_var must have its appPacketOff be equivalent to this.
				*/
				XI64Set(&(pMasterContext->appPacketOff), &recordInitialPacket);
				XI64Set(&(pMasterContext->pktBeforePadding), &recordInitialPacket);
			}
#endif

			/*
				CQ83552 - this code was moved from trimAssignments since in case of late
				assignment it fail to store the assignment since we update the 120 buffer
				in fusion platforms the 120 buffer is set at prepare stage instead as part
				of the append at free stage or truncate at open Append in legacy
			*/
			if (pMasterContext->assignListHead.prev == META_NULL_HANDLE)
			{
				pMasterContext->firstRecAssign = META_BASE_HANDLE;
			}
			else
			{

				status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle,
													XFALSE,
													&masterConInfo);
				if(META_SUCCESS == status)
				{
					status = getPlayContext(masterConInfo.playConHandle,
											META_NULL_HANDLE,
											&pPlayContext);
			        if (status != META_SUCCESS)
			        {
				        META_PRINT_ERROR_2("getPlayContext failed for m.Con 0x%lx, p.con 0x%lx",
							               masterConHandle,
										   masterConInfo.playConHandle);
			        }
				}
				else
		        {
			        META_PRINT_ERROR_2("MetaUtlGetMasterContextInfo failed for Con 0x%lx, status = %d",
									   pMasterContext->masterConHandle,
									   status);
		        }

				if(META_SUCCESS == status)
				{
					/*force reading from disk*/
					origFirstRecAssign = pMasterContext->firstRecAssign;
					pMasterContext->firstRecAssign = META_MAX_ASSIGN;

					for ( i=0;
						(	(i < pMasterContext->numVars)
						&&	(META_SUCCESS == status));
						++i)
					{
						pVarMstrDesc = &(pMasterContext->aVarMstrDesc[i]);

						/*update the varMasterDesc if needed*/
						if (XFALSE == pVarMstrDesc->bDescUpdated)
						{
							pVarMstrDesc->bDescUpdated = XTRUE;

							if(pVarMstrDesc->assignListHead.prev != META_NULL_HANDLE)
							{
							    pAssignDesc	= &pVarMstrDesc->latestAssignDesc;
							    lastAssign	= pVarMstrDesc->assignListHead.prev;
							    status = getAssignDesc(pPlayContext,
												       pMasterContext,
												       lastAssign,
												       pAssignDesc);

							    if (META_SUCCESS == status)
							    {
								    META_PRINT_TRACE_3( "prepareRecordNotify: m.con=0x%lx, update VarDesc"
														" latestAssignDesc of var=%u, with assignment=%u",
														pMasterContext->masterConHandle,
														pAssignDesc->variableHandle,
														lastAssign);
							    }
								else
		                        {
			                        META_PRINT_ERROR_2( "getAssignDesc failed for m.Con 0x%lx, p.con 0x%p",
														pMasterContext->masterConHandle,
														pPlayContext);
		                        }
						    }
					    }
					}
					/*
						in case of prepare/free/prepare, the 120 buffer will remain as it was as
						long as the truncate of free didn't truncate beyond 120 buffer (which will
						most likely be the case...), so we don't want to change the 120 buffer
						in order to be able to support late assignments
					*/
					pMasterContext->firstRecAssign = origFirstRecAssign;
					if (pMasterContext->firstRecAssign > pMasterContext->assignListHead.prev)
					{
						pMasterContext->firstRecAssign = pMasterContext->assignListHead.prev;
					}
				}
			}

			META_PRINT_DEBUG_3("prepareRecordNotify Con 0x%lx updated appPacketOff to %s, "
							   "pMasterContext->firstRecAssign=%lu",
							   masterConHandle,
							   MetaUtlXi64ToHex(pMasterContext->appPacketOff, hex64Buffer),
							   pMasterContext->firstRecAssign);
			/*
				set the truncate point to invalid so we could store new entries
				in case of prepare-free-prepare
			*/
		}
		else
		{
			META_PRINT_ERROR_2(	"prepareRecordNotify failed call to "
								"getMasterContextAndSem for Con 0x%lx, status = %d",
								masterConHandle,
								status);
		}

		if (bContextAcquired == XTRUE)
		{
			tempStatus = releaseContext(masterConHandle, status, XTRUE);

			if (status == META_SUCCESS)
			{
				status = tempStatus;
			}
		}
	}

	return(status);
}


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
	VAR_MASTER_CONTEXT   *pMasterContext;

		/*
		Get the Context, returning failure on error.
		*/
		if ((status = getMasterContextAndSem(masterConHandle, &pMasterContext)) != META_SUCCESS)
		{
				META_PRINT_ERROR_2(	"getMasterContextAndSem failed for Con 0x%lx, status = %d",
									masterConHandle,
									status);
			return(status);
		}

		pMasterContext->bPacketsAlreadyAdded 	= XFALSE;

	return(releaseContext(masterConHandle, status, XTRUE));
}


/******************************************************************************
*
* getFirstNotGcedGcMblock -- return the first mblock in GC hole that not gced yet
*
*
* INPUTS
*		playConHandle		Metadata Context for the play
*		gcStartPacket		the first packet of the GC hole
*
* OUTPUTS
*		pFirstGcAssignMblock	the first mblock in the GC hole that not GCed already
*		returns					META_SUCCESS
*								error status upon error
*
******************************************************************************/
static META_STATUS getFirstNotGcedGcMblock(META_CONTEXT				playConHandle,
										   META_PACKET_NUM			gcStartPacket,
										   META_MIT_ASSIGN_MBLOCK	*pFirstGcAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("getFirstNotGcedGcMblock");

	META_STATUS	metaStatus;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	metaStatus = MetaMitGetAssignMblockByPacket(playConHandle,
		gcStartPacket,
		pFirstGcAssignMblock);

	if(META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(	"getFirstNotGcedGcMblock: MetaMitGetAssignMblockByPacket "
							"status=%d, playConHandle=0x%lx gcStartPacket=%s",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(gcStartPacket, hex64Buffer));
	}
	else
	{
		/*
		get next MBLOCK in case gcStartPacket > refreshPacketNum (if it equal this MBLOCK can be deleted)
		or it is already GCED- we want the first one that not GCED in order to update the the LL over MBLOCKS or LL head/tail

		*/
		if (	(XI64GR(&gcStartPacket, &(pFirstGcAssignMblock->refreshPacketNum)))
			||	(pFirstGcAssignMblock->attributes & META_MIT_ATTRIBUTE_WAS_GCED))
		{
			metaStatus = MetaMitGetNextAssignMblock(playConHandle,
				pFirstGcAssignMblock->mblockNum,
				META_MIT_ATTRIBUTE_UNDEFINED,
				META_MIT_ATTRIBUTE_WAS_GCED,
				pFirstGcAssignMblock);

			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(	"getFirstNotGcedGcMblock: MetaMitGetAssignMblockByPacket status=%d, playConHandle=0x%lx",
									metaStatus,
									playConHandle);
			}
		}

		if (META_SUCCESS == metaStatus)
		{
			META_PRINT_DEBUG_2(	"getFirstNotGcedGcMblock: playConHandle=0x%lx, pFirstGcAssignMblock.mblockNum=%u",
								playConHandle,
								pFirstGcAssignMblock->mblockNum);
		}


	}

	return (metaStatus);
}


/******************************************************************************
*
* getFirstMblockAfterGcHole -- return the first mblock that not gced after the
*							GC hole the mblock probably will contain gcEndPacket
*
*
* INPUTS
*		playConHandle		Metadata Context for the play
*		gcEndPacket			the first packet after the GC hole
*
* OUTPUTS
*		pFirstGcAssignMblock	the first mblock after the GC hole that not going to be GC'ed
*		returns					META_SUCCESS
*								error status upon error
*
******************************************************************************/
static META_STATUS getFirstMblockAfterGcHole(META_CONTEXT				playConHandle,
											 META_PACKET_NUM			gcEndPacket,
											 META_MIT_ASSIGN_MBLOCK		*pFirstAfterGcAssignMblock)
{
	META_DEBUG_DEFINE_FUNC("getFirstMblockAfterGcHole");

	META_STATUS	metaStatus;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif
	/*
	the gcEndPacket is exclusive and need to remain so the mblock that
	we get is always the right one
	*/
	metaStatus = MetaMitGetAssignMblockByPacket(playConHandle,
		gcEndPacket,
		pFirstAfterGcAssignMblock);

	if(META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(	"getFirstMblockAfterGcHole: MetaMitGetAssignMblockByPacket "
							"status=%d, playConInfo=0x%lx, gcEndPacket=%s",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(gcEndPacket, hex64Buffer));
	}
	else
	{
		META_PRINT_DEBUG_4(	"getFirstMblockAfterGcHole: MetaMitGetAssignMblockByPacket "
							"status=%d, playConInfo=0x%lx, gcEndPacket=%s, pFirstAfterGcAssignMblock=%u",
							metaStatus,
							playConHandle,
							MetaUtlXi64ToHex(gcEndPacket, hex64Buffer),
							pFirstAfterGcAssignMblock->mblockNum);

	}

	return (metaStatus);
}


/******************************************************************************
*
* handleGcStartFile -- updates the global & var LL head.next fields to point
*					   to the first mblock after the hole, invalidte the prev's
*					   of the refresh assignments in the first mblock after the hole
*
*	NOTE: this function assumes that the assignmnet numbers are sequential with no holes
*
*
* INPUTS
*		pMasterContext		Metadate master context
*		playConHandle		Metadata Context for the play
*		firstMblockAfterGc	the first mblock after the GC hole
*
* OUTPUTS
*		returns				META_SUCCESS
*							error status upon error
*
*		This function assumes that it is called with the Master context semaphore
*		already acquired.
******************************************************************************/
static META_STATUS handleGcStartFile(VAR_MASTER_CONTEXT		*pMasterContext,
									 VAR_PLAY_CONTEXT			*pPlayContext,
									 META_MIT_ASSIGN_MBLOCK		*pfirstMblockAfterGc)
{
	META_DEBUG_DEFINE_FUNC("handleGcStartFile");

	META_STATUS		metaStatus;
	ASSIGNMENT_DESC	assignDesc;
	XUSHORT			i;
	VAR_MASTER_DESC	*pVarMstrDesc;
	META_BUFFER_OFF	dataLength;



	META_PRINT_DEBUG_2(	"handleGcStartFile: masterConHandle=0x%lx, firstMblockAfterGcNum=%u",
						pMasterContext->masterConHandle,
						pfirstMblockAfterGc->mblockNum);
	i = 0;

	dataLength = pMasterContext->numVars;

	/* Making sure we don't read pass the end */
	if (	(pfirstMblockAfterGc->numAssigns != META_INVALID_NUM_ENTRIES)
		&&	(pfirstMblockAfterGc->numAssigns < pMasterContext->numVars)
		)
	{
		dataLength = pfirstMblockAfterGc->numAssigns;
	}
	else if(	(pfirstMblockAfterGc->numAssigns == META_INVALID_NUM_ENTRIES)
		&&	(pMasterContext->numAssigns < (pfirstMblockAfterGc->firstAssign + pMasterContext->numVars - 1))
		)
	{
		dataLength = pMasterContext->numAssigns - pfirstMblockAfterGc->firstAssign + 1;
	}
	dataLength *= pMasterContext->assignMsbLen;

	/* read the refresh assignments of the first mblock after the GC hole */
	metaStatus = MetaReadPlayBuffer(pPlayContext->playConHandle,
		META_ASSIGNMENTS_FILE,
		(pMasterContext->aGcAssignBuffer),
		dataLength,
		pfirstMblockAfterGc->firstAssignFileOff);
	if(META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(	"handleGcStartFile: MetaReadPlayBuffer status=%d, playConHandle=0x%lx, dataLength=%lu",
							metaStatus,
							pPlayContext->playConHandle,
							dataLength);
	}

	/*
	iterate over the refresh assignments invalidate their var.prev & update
	the head.next to point at it
	*/
	else
	{
		do
		{
			/* read the next assignment and update */
			metaStatus = MetaUtlMsbToStruct(((XUCHAR*) (pMasterContext->aGcAssignBuffer) + i*pMasterContext->assignMsbLen),
				&pMasterContext->assignMsbHead[1],
				pMasterContext->assignMsbHead[0],
				&assignDesc,
				assignFieldDescs);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(	"handleGcStartFile: MetaUtlMsbToStruct status=%d, masterConHandle=0x%lx",
									metaStatus,
									pMasterContext->masterConHandle);
			}
			/*update only if it is a refresh assignment*/
			else if(XI64Equal(&(assignDesc.assignPacket) ,&(pfirstMblockAfterGc->refreshPacketNum)))
			{
				pVarMstrDesc = getVarMasterDesc(pMasterContext, assignDesc.variableHandle);
				if (NULL == pVarMstrDesc)
				{
					metaStatus = META_FAIL_INVALID_VARIABLE;

					META_PRINT_ERROR_1(	"meta_var handleGcStartFile: failed getVarMasterDesc variableHandle=%u",
										assignDesc.variableHandle);
				}
				else
				{
					/* update the var assignListHead.next */
					pVarMstrDesc->assignListHead.next = (pfirstMblockAfterGc->firstAssign + i);

					/* invalidate the assignmentVar.prev */
					assignDesc.varDLink.prev = META_NULL_HANDLE;
				}
					/*
					if it is the first assignment in the mblock we need to set the
					global ll head.next to it & invalidate its contextDlink.prev
				 */
					if (	(META_SUCCESS == metaStatus)
						&&	(0 == i))
					{
						/*update the global assignListHead.next*/
						pMasterContext->assignListHead.next = pfirstMblockAfterGc->firstAssign;

						/*invalidate the assignment global LL prev*/
						assignDesc.contextDLink.prev = META_NULL_HANDLE;
					}
			}
			if(META_SUCCESS == metaStatus)
			{
				metaStatus = MetaUtlStructToMsb(&assignDesc,
					assignFieldDescs,
					(XUCHAR*)(pMasterContext->aGcAssignBuffer) + (i*pMasterContext->assignMsbLen),
					pMasterContext->assignMsbLen);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_2(	"handleGcStartFile: MetaUtlMsbToStruct status=%d, masterConHandle=0x%lx",
										metaStatus,
										pMasterContext->masterConHandle);
				}
			}
			++i;

		} while (		(META_SUCCESS == metaStatus)
							&&	(XI64Equal(&(pfirstMblockAfterGc->refreshPacketNum), &(assignDesc.assignPacket)))
							&&	(i < pMasterContext->numVars)
							&&	(	(	(pfirstMblockAfterGc->numAssigns != META_INVALID_NUM_ENTRIES)
								 	 &&	(i < pfirstMblockAfterGc->numAssigns)
									)
								 ||	(	(pfirstMblockAfterGc->numAssigns == META_INVALID_NUM_ENTRIES)
									 &&	((pfirstMblockAfterGc->firstAssign+i) <= pMasterContext->numAssigns)
									)
								)
						  );
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
			META_ASSIGNMENTS_FILE,
			(pMasterContext->aGcAssignBuffer),
			dataLength,
			pfirstMblockAfterGc->firstAssignFileOff);
		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(	"handleGcStartFile: MetaWriteRecordBuffer status=%d, masterConHandle=0x%lx, dataLength=%lu",
								metaStatus,
								pMasterContext->masterConHandle,
								dataLength);
		}

	}

	pMasterContext->firstAssign = pfirstMblockAfterGc->firstAssign;

	return(metaStatus);
}


/******************************************************************************
*
* handleGcEndFile -- updates the global & var LL head.prev fields to point
*					   to the new last not GCed mblock in the shrec
*
*	NOTE: this function assumes that the assignmnet numbers are sequential with no holes
*
*
* INPUTS
*		pMasterContext		Metadata master context
*		pPlayContext		Metadata Context for the play
*		firstMblockToGc		the first MBLOCK in the GC hole that not GC'ed yet
*
* OUTPUTS
*			returns					META_SUCCESS
*								error status upon error
*
*		This function assumes that it is called with the Master context semaphore
*		already acquired.
******************************************************************************/
static META_STATUS handleGcEndFile(VAR_MASTER_CONTEXT		*pMasterContext,
								   VAR_PLAY_CONTEXT			*pPlayContext,
								   META_MIT_ASSIGN_MBLOCK	*pfirstMblockToGc)
{
	META_DEBUG_DEFINE_FUNC("handleGcEndFile");

	META_STATUS				metaStatus;
	ASSIGNMENT_DESC			assignDesc;
	XUSHORT					i;
	VAR_MASTER_DESC			*pVarMstrDesc;
	META_BUFFER_OFF			dataLength;
	META_MIT_ASSIGN_MBLOCK 	lastNonGcedAssignMblock;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	META_PRINT_DEBUG_2(	"handleGcEndFile: masterConHandle=0x%lx, firstMblockToGcNum=%d",
						pMasterContext->masterConHandle,
						pfirstMblockToGc->mblockNum);
	i = 0;

	dataLength = pMasterContext->numVars;

	/* Making sure we don't read pass the end */
	if (	(pfirstMblockToGc->numAssigns != META_INVALID_NUM_ENTRIES)
		&&	(pfirstMblockToGc->numAssigns < pMasterContext->numVars)
		)
	{
		dataLength = pfirstMblockToGc->numAssigns;
	}
	else if(	(pfirstMblockToGc->numAssigns == META_INVALID_NUM_ENTRIES)
		&&	(pMasterContext->numAssigns < (pfirstMblockToGc->firstAssign + pMasterContext->numVars - 1))
		)
	{
		dataLength = pMasterContext->numAssigns - pfirstMblockToGc->firstAssign + 1;
	}

	dataLength *= pMasterContext->assignMsbLen;

	/* read the refresh assignments of the first mblock in the GC hole */
	metaStatus = MetaReadPlayBuffer(pPlayContext->playConHandle,
		META_ASSIGNMENTS_FILE,
		(pMasterContext->aGcAssignBuffer),
		dataLength,
		pfirstMblockToGc->firstAssignFileOff);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_DEBUG_3(	"handleGcEndFile: MetaReadPlayBuffer metaStatus=%d, playConHandle=0x%lx, dataLength=%lu",
							metaStatus,
							pPlayContext->playConHandle,
							dataLength);
	}

	/*
	iterate over the refresh assignments update the head.prev of the var & global LL
	to point to their prev
	*/
	else
	{
		do
		{
			/* read the next assignment and update */
			metaStatus = MetaUtlMsbToStruct(((XUCHAR*) (pMasterContext->aGcAssignBuffer) + i*pMasterContext->assignMsbLen),
				&pMasterContext->assignMsbHead[1],
				pMasterContext->assignMsbHead[0],
				&assignDesc,
				assignFieldDescs);
			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(	"handleGcEndFile: MetaUtlMsbToStruct status=%d, masterConHandle=0x%lx",
									metaStatus,
									pMasterContext->masterConHandle);
			}
			/*update only if it is a refresh assignment*/
			else if(XI64Equal(&(assignDesc.assignPacket) ,&(pfirstMblockToGc->refreshPacketNum)))
			{
				pVarMstrDesc = getVarMasterDesc(pMasterContext, assignDesc.variableHandle);
					if (NULL == pVarMstrDesc)
					{
						metaStatus = META_FAIL_INVALID_VARIABLE;

						META_PRINT_ERROR_1(	"meta_var handleGcEndFile: failed getVarMasterDesc variableHandle=%u",
											assignDesc.variableHandle);
						META_ASSERT;
					}
					else
					{
						/* update the var assignListHead.next */
						pVarMstrDesc->assignListHead.prev = assignDesc.varDLink.prev;
						META_PRINT_DEBUG_2(	"meta_var handleGcEndFile: pVarMstrDesc->assignListHead.prev=%lu, assignDesc.variableHandle=%u",
											pVarMstrDesc->assignListHead.prev,
											assignDesc.variableHandle);

					}
					/*
					if it is the first assignment in the mblock we need to set the
					global ll head.prev to point to the assignDesc.varDLink.prev
				 */
					if (	(META_SUCCESS == metaStatus)
						&&	(0 == i))
					{
						/*update the global assignListHead.next*/
						pMasterContext->assignListHead.prev = assignDesc.contextDLink.prev;
						META_PRINT_DEBUG_1(	"meta_var handleGcEndFile: pMasterContext->assignListHead.prev=%lu",
											pMasterContext->assignListHead.prev);
					}
			}
			++i;

		} while (		(META_SUCCESS == metaStatus)
							&&	(XI64Equal(&(pfirstMblockToGc->refreshPacketNum), &(assignDesc.assignPacket)))
							&&	(i < pMasterContext->numVars)
							&&	(	(	(pfirstMblockToGc->numAssigns != META_INVALID_NUM_ENTRIES)
									 &&	(i < pfirstMblockToGc->numAssigns)
									)
								||	(	(pfirstMblockToGc->numAssigns == META_INVALID_NUM_ENTRIES)
									 &&	((pfirstMblockToGc->firstAssign+i) <= pMasterContext->numAssigns)
									)
								)
						  );
	}

	if(META_SUCCESS == metaStatus)
	{
		/*
			Get the first mblock before pfirstMblockToGc that is not GCed, and
			pMasterContext->numAssigns should be the first assignment of that
			mblock + the number of assignments
		*/
		metaStatus = MetaMitGetPrevAssignMblock(
			pPlayContext->playConHandle,
			pfirstMblockToGc->mblockNum,
			META_MIT_ATTRIBUTE_UNDEFINED,
			META_MIT_ATTRIBUTE_WAS_GCED,
			&lastNonGcedAssignMblock);

		if (	(metaStatus != META_SUCCESS)
			 || (lastNonGcedAssignMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		   )
		{
			META_PRINT_ERROR_3("mCon=0x%lx call to MetaMitGetPrevAssignMblock "
								"returned status=%d lastNonGcedAssignMblock.mblockNum=%d ",
								pMasterContext->masterConHandle,
								metaStatus,
								lastNonGcedAssignMblock.mblockNum);
		}
		else
		{
			pMasterContext->numAssigns = lastNonGcedAssignMblock.firstAssign + lastNonGcedAssignMblock.numAssigns - 1;

			XI64Add(&(pMasterContext->valueBlockNext),
					&(lastNonGcedAssignMblock.lastValFileOff),
					&One64);

			META_PRINT_DEBUG_6(
				"handleGcEndFile:mCon=0x%lx numAssigns=%lu valueBlockNext=%s i=%d"
				" pfirstMblockToGc->numAssigns=%d pfirstMblockToGc->firstAssign=%lu",
				pMasterContext->masterConHandle,
				pMasterContext->numAssigns,
				MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer),
				i,
				pfirstMblockToGc->numAssigns,
				pfirstMblockToGc->firstAssign);

		/*
			in case there is a variable that is first assignment was gced set
			varMastrDesc head to be NULL
			*/
			for(i=1 ; i <= pMasterContext->numVars ; ++i)
			{
				pVarMstrDesc = getVarMasterDesc(pMasterContext, i);
				if (NULL == pVarMstrDesc)
				{
					metaStatus = META_FAIL_INVALID_VARIABLE;

					META_PRINT_ERROR_1(
						"meta_var handleGcEndFile: failed getVarMasterDesc variableHandle=%u",
						assignDesc.variableHandle);
					META_ASSERT;
				}
				else
				{
					if (pVarMstrDesc->assignListHead.next > pMasterContext->numAssigns)
					{
						pVarMstrDesc->assignListHead.next = META_NULL_HANDLE;
						pVarMstrDesc->assignListHead.prev = META_NULL_HANDLE;

						META_PRINT_DEBUG_1(
							"meta_var handleGcEndFile: set VariableHandle=%u listHead to NULL",
							assignDesc.variableHandle);
					}
				}
			}
		}
	}

	/*
		Need to update pMasterContext->lastRefreshPkt
		since GC at end can occur on active record if
		truncate causes gc.  Only update it if it is not invalid.
	*/
	if(META_SUCCESS == metaStatus)
	{
		if (!(MetaUtlTestInvalidUI64(&pMasterContext->lastRefreshPkt)))
		{
			pMasterContext->lastRefreshPkt = lastNonGcedAssignMblock.refreshPacketNum;
		}
	}

	return(metaStatus);
}


/******************************************************************************
*
* handleGcMiddleFile -- update the first MBLOCK after the hole to point MBLOCK
*					 previous the hole using the firstMblockToGc refresh assignments
*					 Will update variable LL head.next in case there are no longer
*					 previous Assignment of a given variable
*
*	NOTE: this function assumes that the assignmnet numbers are sequential with no holes
*
*
* INPUTS
*		pMasterContext		Metadata master context
*		pPlayContext		Metadata Context for the play
*		firstMblockToGc		the first MBLOCK in the GC hole that not GC'ed yet
*		firstMblockAfterGc	the first MBLOCK after the GC hole
*
* OUTPUTS
*			returns					META_SUCCESS
*								error status upon error
*
*		This function assumes that it is called with the Master context semaphore
*		already acquired.
******************************************************************************/
static META_STATUS handleGcMiddleFile(VAR_MASTER_CONTEXT		*pMasterContext,
									  VAR_PLAY_CONTEXT			*pPlayContext,
									  META_MIT_ASSIGN_MBLOCK	*pfirstMblockToGc,
									  META_MIT_ASSIGN_MBLOCK	*pfirstMblockAfterGc)
{
	META_DEBUG_DEFINE_FUNC("handleGcMiddleFile");

	META_STATUS			metaStatus;
	ASSIGNMENT_DESC		updateAssignDesc;
	ASSIGNMENT_DESC		gcAssignDesc;
	META_ASSIGNMENT		gcAssignHandle;
	XUSHORT				i;
	VAR_MASTER_DESC		*pVarMstrDesc;
	META_BUFFER_OFF		dataLength;
	XBOOL				bAssignUpdated;
	META_FILE_OFF		readEnd;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer;
#endif

	META_PRINT_DEBUG_2(
		"handleGcMiddleFile: masterConHandle=0x%lx, playConHandle=0x%lx",
		pMasterContext->masterConHandle,
		pPlayContext->playConHandle);

	i = 0;
	bAssignUpdated = XFALSE;

	dataLength = pMasterContext->numVars;

	/* Making sure we don't read pass the end for the first mblock to GC */
	if (	(pfirstMblockToGc->numAssigns != META_INVALID_NUM_ENTRIES)
		&&	(pfirstMblockToGc->numAssigns < pMasterContext->numVars)
		)
	{
		dataLength = pfirstMblockToGc->numAssigns;
	}
	else if(	(pfirstMblockToGc->numAssigns == META_INVALID_NUM_ENTRIES)
		&&	(pMasterContext->numAssigns < (pfirstMblockToGc->firstAssign + pMasterContext->numVars - 1))
		)
	{
		dataLength = pMasterContext->numAssigns - pfirstMblockToGc->firstAssign + 1;
	}
	dataLength *= pMasterContext->assignMsbLen;

	XI64SetLong(&readEnd, 0, dataLength);
	XI64Add(&readEnd, &readEnd, &pfirstMblockToGc->firstAssignFileOff);
	/* read the refresh assignments of the first mblock to GC'ed to the playback buffer */
	metaStatus = MetaWindowPlayBuffer(pPlayContext->playConHandle,
									  META_ASSIGNMENTS_FILE,
									  pfirstMblockToGc->firstAssignFileOff,
									  readEnd);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_DEBUG_2(
			"handleGcMiddleFile: MetaWindowPlayBuffer metaStatus=%d, playConHandle=0x%lx",
			metaStatus,
			pPlayContext->playConHandle);
	}

	if (META_SUCCESS == metaStatus)
	{

		dataLength = pMasterContext->numVars;

		/* Making sure we don't read pass the end for the first mblock after GC */
		if (	(pfirstMblockAfterGc->numAssigns != META_INVALID_NUM_ENTRIES)
			&&	(pfirstMblockAfterGc->numAssigns < pMasterContext->numVars)
			)
		{
			dataLength = pfirstMblockAfterGc->numAssigns;
		}
		else if(	(pfirstMblockAfterGc->numAssigns == META_INVALID_NUM_ENTRIES)
			&&	(pMasterContext->numAssigns < (pfirstMblockAfterGc->firstAssign + pMasterContext->numVars - 1))
			)
		{
			dataLength = pMasterContext->numAssigns - pfirstMblockAfterGc->firstAssign + 1;
		}
		dataLength *= pMasterContext->assignMsbLen;


		/* read the refresh assignments of the first mblock after the GC hole */
		metaStatus = MetaReadPlayBuffer(pPlayContext->playConHandle,
			META_ASSIGNMENTS_FILE,
			(void*)(pMasterContext->aGcAssignBuffer),
			dataLength,
			pfirstMblockAfterGc->firstAssignFileOff);
		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_DEBUG_3(
				"handleGcMiddleFile: MetaReadPlayBuffer ASSIGNMENTS metaStatus=%d, playConHandle=0x%lx, dataLength=%lu",
				metaStatus,
				pPlayContext->playConHandle,
				dataLength);
		}
	}
	/*
	iterate over the refresh assignments of the first mblock after the hole and
	update them to point to the mblock before the hole
	*/
	if (META_SUCCESS == metaStatus)
	{
		META_PRINT_TRACE_4(
					"handleGcMiddleFile: pMasterContext->numVars=%d, "
					"pfirstMblockToGc->numAssigns=%d, pfirstMblockToGc->firstAssign=%d "
					"pfirstMblockAfterGc->refreshPacketNum=%s",
					pMasterContext->numVars,
					pfirstMblockToGc->numAssigns,
					pfirstMblockToGc->firstAssign,
					MetaUtlXi64ToHex(pfirstMblockAfterGc->refreshPacketNum, hex64Buffer));
		i = 0;
		do
		{
			/* read the next assignment and update */
			metaStatus = MetaUtlMsbToStruct(((XUCHAR*) (pMasterContext->aGcAssignBuffer) + i*pMasterContext->assignMsbLen),
			    &pMasterContext->assignMsbHead[1],
				pMasterContext->assignMsbHead[0],
				&updateAssignDesc,
				assignFieldDescs);

			META_PRINT_TRACE_2(
					"handleGcMiddleFile: i=%d, updateAssignDesc.assignPacket=%s ",
					i,
					MetaUtlXi64ToHex(updateAssignDesc.assignPacket, hex64Buffer));


			if(META_SUCCESS != metaStatus)
			{
				META_PRINT_ERROR_2(
					"handleGcMiddleFile: MetaUtlMsbToStruct status=%d, masterConHandle=0x%lx",
					metaStatus,
					pMasterContext->masterConHandle);
			}
			/*update only if it is a refresh assignment*/
			else if(XI64Equal(&(updateAssignDesc.assignPacket) ,&(pfirstMblockAfterGc->refreshPacketNum)))
			{
				/*get the first assignment of the same var in the first nblock that going to be GCed
				if not exist expecting to receive success status and assignDesc=NULL
				in such case update the var head.next to point to the first mblock after the GC hole*/
				metaStatus = getFirstVarAssignInMblock(pPlayContext,
					pMasterContext,
					updateAssignDesc.variableHandle,
					pfirstMblockToGc,
					XTRUE, /* allow reading data from disk */
					&gcAssignHandle,
					&gcAssignDesc);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_3(
						"handleGcMiddleFile: getFirstVarAssignInMblock status=%d, masterConHandle=0x%lx, variableHandle=0x%x",
						metaStatus,
						pMasterContext->masterConHandle,
						updateAssignDesc.variableHandle);
				}
				else
				{
					if (	(META_NULL_HANDLE != gcAssignHandle)
						&&	(META_NULL_HANDLE != gcAssignDesc.varDLink.prev)
						)
					{
						updateAssignDesc.varDLink.prev = gcAssignDesc.varDLink.prev;
						bAssignUpdated = XTRUE;
					}
					else
					{
						/*
							there is no match variable in the first mblock to be GC'ed or
							it is the first assignment of the variable
							update the var LL head.next to point to the assignment in the
							mblock after the hole, and set the assignment.prev to NULL.
						*/
						bAssignUpdated = XTRUE;
						updateAssignDesc.varDLink.prev = META_NULL_HANDLE;
						pVarMstrDesc = getVarMasterDesc(pMasterContext, updateAssignDesc.variableHandle);
						if (NULL == pVarMstrDesc)
						{
							metaStatus = META_FAIL_INVALID_VARIABLE;

							META_PRINT_ERROR_1(
								"handleGcMiddleFile: failed getVarMasterDesc variableHandle=%u",
								updateAssignDesc.variableHandle);
						}
						else
						{
							META_PRINT_DEBUG_2(
								"handleGcMiddleFile: updating pVarMstrDesc->assignListHead.next from %lu to %lu",
								pVarMstrDesc->assignListHead.next,
								(pfirstMblockAfterGc->firstAssign + i));
							/* update the var assignListHead.next */
							pVarMstrDesc->assignListHead.next = (pfirstMblockAfterGc->firstAssign + i);
						}
					}
				}
				/*in case it is the first assignment in the mblock update it's global LL.prev
				to point to the previous mblock using the first assignment in the first mblock to be GC'ed*/
				if (	(META_SUCCESS == metaStatus)
					&&	(0 == i))
				{
					metaStatus = getAssignDesc(pPlayContext,
						pMasterContext,
						pfirstMblockToGc->firstAssign,
						&gcAssignDesc);
					if(META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_3(
							"handleGcMiddleFile: getAssignDesc status=%d, masterConHandle=0x%lx, firstAssign=%lu",
							metaStatus,
							pMasterContext->masterConHandle,
							pfirstMblockToGc->firstAssign);
					}


					if (META_SUCCESS == metaStatus)
					{
						updateAssignDesc.contextDLink.prev = gcAssignDesc.contextDLink.prev;
						bAssignUpdated = XTRUE;
					}

				}
			}
			/*if the assignment was updated write it to the buffer*/
			if	(	(META_SUCCESS == metaStatus)
				&&	(XTRUE == bAssignUpdated))
			{
				metaStatus = MetaUtlStructToMsb(&updateAssignDesc,
					assignFieldDescs,
					(XUCHAR*)(pMasterContext->aGcAssignBuffer) + (i*pMasterContext->assignMsbLen),
					pMasterContext->assignMsbLen);
				if(META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_2(
						"handleGcMiddleFile: MetaUtlStructToMsb status=%d, masterConHandle=0x%lx",
						metaStatus,
						pMasterContext->masterConHandle);
				}
				bAssignUpdated = XFALSE;

			}
			++i;

		} while (		(META_SUCCESS == metaStatus)
							&&	(XI64Equal(&(pfirstMblockAfterGc->refreshPacketNum), &(updateAssignDesc.assignPacket)))
							&&	(i < pMasterContext->numVars)
							&&	(	(	(pfirstMblockToGc->numAssigns != META_INVALID_NUM_ENTRIES)
									 &&	(i < pfirstMblockToGc->numAssigns)
									)
								||	(	(pfirstMblockToGc->numAssigns == META_INVALID_NUM_ENTRIES)
									 &&	((pfirstMblockToGc->firstAssign+i) <= pMasterContext->numAssigns)
									)
								)
						  );
	}

	if (META_SUCCESS == metaStatus)
	{
		metaStatus = MetaWriteRecordBuffer(pMasterContext->masterConHandle,
			META_ASSIGNMENTS_FILE,
			(pMasterContext->aGcAssignBuffer),
			dataLength,
			pfirstMblockAfterGc->firstAssignFileOff);

		if(META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"handleGcMiddleFile: MetaWriteRecordBuffer status=%d, masterConHandle=0x%lx, dataLength=%lu",
				metaStatus,
				pMasterContext->masterConHandle,
				dataLength);
			META_ASSERT;
		}
	}

	return(metaStatus);
}




/******************************************************************************
*
* updateVarContextBeforeGc -- update the master & playback context buffers.
*
*	updates the following: 120 buffer start
*						   play buffers - updated tonot include the GC hole
*
*						   record Buffer not updated since if the record active the
*						   record buffer contain the last mblock which is not GCed
* INPUTS
*		pMasterContext		Metadata master context
*		firstMblockToGc		the first mblock that is going to be GCed
*		firstMblockAfterGc			the last mblock that is going to be GCed
*		lastRecordedPacket	last recorded packet
*		bFileEndGced		is the GC is at the end of file
*
* OUTPUTS
*			returns					META_SUCCESS
*								error status upon error
*
*		This function assumes that it is called with the Master context semaphore
*		already acquired.
******************************************************************************/
static META_STATUS updateVarContextBeforeGc(VAR_MASTER_CONTEXT   *pMasterContext,
											META_MIT_ASSIGN_MBLOCK	   *pfirstMblockToGc,
											META_MIT_ASSIGN_MBLOCK	   *pfirstMblockAfterGc,
											META_PACKET_NUM				lastRecordedPacket,
											XBOOL						bFileEndGced)
{
	META_DEBUG_DEFINE_FUNC("updateVarContextBeforeGc");

	META_STATUS		metaStatus;
	META_FILE_OFF	startGcAssignOffset;
	META_FILE_OFF	endGcAssignOffset;
	META_FILE_OFF	startGcValOffset;
	META_FILE_OFF	endGcValOffset;
	META_PACKET_NUM	startGcPacket;
	META_PACKET_NUM	endGcPacket;
	META_MBLOCK_NUM	startGcMblockNum;
	META_MBLOCK_NUM	endGcMblockNum;

	startGcMblockNum = pfirstMblockToGc->mblockNum;
	/*
	  In case bFileEndGced is true it means that firstMblockAfterGc is gced
	  else it is the first not gced.
	*/
	if (XTRUE == bFileEndGced)
	{
		endGcMblockNum = pfirstMblockAfterGc->mblockNum;
	}
	else
	{
		endGcMblockNum = pfirstMblockAfterGc->mblockNum - 1U;
	}

	/*update 120 buffer only if it is not GC at End of file*/
	if (XFALSE == bFileEndGced)
	{
		if(pMasterContext->firstRecAssign < pfirstMblockAfterGc->firstAssign)
		{
			pMasterContext->firstRecAssign = pfirstMblockAfterGc->firstAssign;
		}
	}

	/*
		In case bFileEndGced is true it means that firstMblockAfterGc is gced so use
		it's last values else it is the first not gced so use its first values
		Calculate the data to update the Assignment play buffer
	*/
	if (XTRUE == bFileEndGced)
	{
		XI64Set(&endGcAssignOffset, &pfirstMblockAfterGc->lastAssignFileOff);

		XI64Set(&endGcValOffset, &pfirstMblockAfterGc->lastValFileOff);

		XI64Set(&endGcPacket, &lastRecordedPacket);

	}
	else
	{
		XI64Set(&endGcAssignOffset, &pfirstMblockAfterGc->firstAssignFileOff);
		XI64Sub(&endGcAssignOffset, &endGcAssignOffset, &One64);

		XI64Set(&endGcValOffset, &pfirstMblockAfterGc->firstValFileOff);
		XI64Sub(&endGcValOffset, &endGcValOffset, &One64);

		XI64Set(&endGcPacket, &pfirstMblockAfterGc->refreshPacketNum);
		XI64Sub(&endGcPacket, &endGcPacket, &One64);
	}
	XI64Set(&startGcPacket, &pfirstMblockToGc->refreshPacketNum);
	XI64Set(&startGcAssignOffset, &pfirstMblockToGc->firstAssignFileOff);
	XI64Set(&startGcValOffset, &pfirstMblockToGc->firstValFileOff);



	metaStatus = updatePlayContextBeforeGc(pMasterContext->masterConHandle,
										   startGcMblockNum,
										   endGcMblockNum,
										   startGcAssignOffset,
										   endGcAssignOffset,
										   startGcValOffset,
										   endGcValOffset,
										   startGcPacket,
										   endGcPacket);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_DEBUG_2(
			"updateVarContextBeforeGc: updatePlayContextBeforeGc metaStatus=%d, masterConHandle=0x%lx",
			metaStatus,
			pMasterContext->masterConHandle);
	}

	return(metaStatus);
}




/******************************************************************************
*
* updatePlayContextBeforeGc -- update all related playback context buffers.
*
*	updates the following:
*						   play buffers - updated tonot include the GC hole
*
* INPUTS
*		pMasterContext		Metadata master context
*		startGcMblock		the GC hole start Mblock
*		endGcMblock		the GC hole end Mblock
*		startGcAssignOffset	the GC hole start offset in assignment files
*		endGcAssignOffset	the GC hole end offset in assignment files
*		startGcValOffset	the GC hole start offset in values files
*		endGcValOffset		the GC hole end offset in values files
*		startGcPacket		the GC hole start packet
*		endGcPacket			the GC hole end packet
*
* OUTPUTS
*			returns					META_SUCCESS
*								error status upon error
*
*		This function assumes that it is called with the Master context semaphore
*		already acquired.
******************************************************************************/
static META_STATUS updatePlayContextBeforeGc(META_CONTEXT		masterConHandle,
 											 META_MBLOCK_NUM    startGcMblock,
 											 META_MBLOCK_NUM    endGcMblock,
											 META_FILE_OFF		startGcAssignOffset,
											 META_FILE_OFF		endGcAssignOffset,
											 META_FILE_OFF		startGcValOffset,
											 META_FILE_OFF		endGcValOffset,
											 META_PACKET_NUM	startGcPacket,
											 META_PACKET_NUM	endGcPacket)
{
	META_DEBUG_DEFINE_FUNC("updatePlayContextBeforeGc");

	META_STATUS				metaStatus;
	META_STATUS				tempStatus;
	META_CONTEXT			playConHandle;
	MASTER_CONTEXT_INFO		masterConInfo;
	PLAY_CONTEXT_INFO		playConInfo;
	META_CONTEXT_OFF		contextOff;
	XBOOL					bRealPlay;
	META_PACKET_NUM			currentPlayPosition;
	META_GC_PLAY_POSITION	gcPlayPosition;
	META_MIT_ASSIGN_MBLOCK	validMblock;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64				hex64Buffer2;
#endif
	UNUSED_ARGUMENT(hex64Buffer);
#endif

	contextOff = 0;
	gcPlayPosition = META_GC_PLAY_POSITION_UNDEF;
	validMblock.mblockNum = META_INVALID_MBLOCK_NUM;

	metaStatus = MetaUtlGetMasterContextInfo(masterConHandle, XFALSE, &masterConInfo);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_2(
			"MetaUtlGetMasterContextInfo failed: metaStatus=%d, masterConHandle=0x%lx",
			metaStatus,
			masterConHandle);
	}

	tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
		&contextOff,
		&playConHandle);
	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_DEBUG_3(
			"MetaUtlGetNextPlayContext failed: tempStatus=%d, masterConHandle=0x%lx, contextOff=%u",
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
				"MetaUtlGetPlayContextInfo failed: metaStatus=%d, playConHandle=0x%lx",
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
						"MetaSupGetPlaybackPosition failed: metaStatus=%d, playConHandle=0x%lx",
						metaStatus,
						playConHandle);
				}
			}
			else
			{
				MetaUtlSetInvalidUI64(&currentPlayPosition);
			}

			if (META_SUCCESS == metaStatus)
			{

				if (XTRUE == MetaUtlTestInvalidUI64(&currentPlayPosition))
				{
					/*
					  Since we didn't sign the GC mblock range as GCed in MIT,
					  We need to find out manualy the first non GCED mblock
					  that isn't in our new GC range.
					*/
					META_PRINT_TRACE_2(
						"Searching for first"
						" non GCED mblock that is not in GC range"
						" startGCPacket=%s, endGCPacket=%s",
						MetaUtlXi64ToHex(startGcPacket, hex64Buffer),
						MetaUtlXi64ToHex(endGcPacket, hex64Buffer2));

					metaStatus = MetaMitGetFirstAssignMblock(playConHandle,
						META_MIT_ATTRIBUTE_UNDEFINED,
						META_MIT_ATTRIBUTE_WAS_GCED,
						&validMblock);

					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_2(
							"MetaMitGetFirstAssignMblock failed: metaStatus=%d, playConHandle=0x%lx",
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
					if (	(XI64GE(&currentPlayPosition, &endGcPacket))
						&&  (XFALSE == MetaUtlTestInvalidUI64(&currentPlayPosition)))
					{
						gcPlayPosition = META_GC_PLAY_POSITION_AFTER_GC;
					}
					metaStatus = MetaMitGetAssignMblockByPacket(playConHandle,
						currentPlayPosition,
						&validMblock);
					if (META_SUCCESS != metaStatus)
					{
						META_PRINT_ERROR_3(
							"MetaMitGetAssignMblockByPacket failed: "
							"metaStatus=%d, playConHandle=0x%lx, currentPlayPosition=%s",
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
					META_ASSIGNMENTS_FILE,
					startGcMblock,
					endGcMblock,
					startGcAssignOffset,
					endGcAssignOffset,
					gcPlayPosition,
					validMblock.firstAssignFileOff);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_6(
						"MetaBufUpdatePlayBeforeGc ASSIGNMENTS failed: "
						"metaStatus=%d, playConHandle=0x%lx, startGcAssignOffset=%s, endGcAssignOffset=%s, "
						"gcPlayPosition=%d, validMblock.firstAssignFileOff=%s",
						metaStatus,
						playConHandle,
						MetaUtlXi64ToHex(startGcAssignOffset, hex64Buffer),
						MetaUtlXi64ToHex(endGcAssignOffset, hex64Buffer),
						gcPlayPosition,
						MetaUtlXi64ToHex(validMblock.firstAssignFileOff, hex64Buffer));
				}
			}

			if (META_SUCCESS == metaStatus)
			{
				metaStatus = MetaBufUpdatePlayBeforeGc(playConHandle,
					masterConHandle,
					META_VALUES_FILE,
					startGcMblock,
					endGcMblock,
					startGcValOffset,
					endGcValOffset,
					gcPlayPosition,
					validMblock.firstValFileOff);
				if (META_SUCCESS != metaStatus)
				{
					META_PRINT_ERROR_6(
						"MetaBufUpdatePlayBeforeGc VALUES failed: "
						"metaStatus=%d, playConHandle=0x%lx, startGcAssignOffset=%s, endGcAssignOffset=%s, "
						"gcPlayPosition=%d, validMblock.firstAssignFileOff=%s",
						metaStatus,
						playConHandle,
						MetaUtlXi64ToHex(startGcAssignOffset, hex64Buffer),
						MetaUtlXi64ToHex(endGcAssignOffset, hex64Buffer),
						gcPlayPosition,
						MetaUtlXi64ToHex(validMblock.firstAssignFileOff, hex64Buffer));
				}
			}
		}
		contextOff++;
		tempStatus = MetaUtlGetNextPlayContext(masterConHandle,
			&contextOff,
			&playConHandle);
		if (META_SUCCESS != tempStatus)
		{
			META_PRINT_DEBUG_3(
				"MetaUtlGetNextPlayContext failed: tempStatus=%d, masterConHandle=0x%lx, contextOff=%u",
				tempStatus,
				masterConHandle,
				contextOff);
		}
	} /* while */

	return(metaStatus);

}

/******************************************************************************
*
* truncateVarMitMblockByPacket -- call to MIT to truncate the Variable table if necessary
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
static META_STATUS truncateVarMitMblockByPacket(META_CONTEXT		masterConHandle,
												META_CONTEXT		playConHandle,
												META_PACKET_NUM	lastPacketNum)
{
	META_DEBUG_DEFINE_FUNC("truncateVarMitMblockByPacket");

	META_STATUS				metaStatus;
	META_MIT_ASSIGN_MBLOCK	truncateMblock;
	META_MIT_ASSIGN_MBLOCK	lastMblock;

#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	UNUSED_ARGUMENT(hex64Buffer);
#endif


	metaStatus = MetaMitGetAssignMblockByPacket(playConHandle, lastPacketNum, &truncateMblock);

	if (META_SUCCESS != metaStatus)
	{
		META_PRINT_ERROR_3(
			"truncateVarMitMblockByPacket MetaMitGetAssignMblockByPacket return"
			"metaStatus=%u, playConHandle=0x%lx, lastPacketNum=%s",
			metaStatus,
			playConHandle,
			MetaUtlXi64ToHex(lastPacketNum, hex64Buffer));

	}
	else
	{
		metaStatus = MetaMitGetLastAssignMblockByMaster(masterConHandle,
														META_MIT_ATTRIBUTE_UNDEFINED,
														META_MIT_ATTRIBUTE_UNDEFINED,
														&lastMblock);

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_2(
				"truncateVarMitMblockByPacket MetaMitGetLastAssignMblockByMaster return"
				"metaStatus=%u, masterConHandle=0x%lx",
				metaStatus,
				playConHandle);

		}

	}
	if (	(META_SUCCESS == metaStatus)
		&&	(truncateMblock.mblockNum < lastMblock.mblockNum))
	{
		metaStatus = MetaMitAssignTruncateFromMblock(masterConHandle, (META_MBLOCK_NUM)(truncateMblock.mblockNum + 1U));

		if (META_SUCCESS != metaStatus)
		{
			META_PRINT_ERROR_3(
				"truncateVarMitMblockByPacket MetaMitAssignTruncateFromMblock return"
				"metaStatus=%u, masterConHandle=0x%lx, mblockNum=%u",
				metaStatus,
				playConHandle,
				truncateMblock.mblockNum + 1);

		}
	}

	return(metaStatus);
}

/******************************************************************************
*
* updateLastEntryToLastMblock -- call to MIT to update the properties of the last mblock
* NOTE : This function assums that context semaphore has been taken before.
*
*
* INPUTS
*		pMasterContext		the record master context
*
* OUTPUTS
*		returns			META_SUCCESS if successful,
*		    			failure status if an error occurred
*
*
******************************************************************************/

static META_STATUS updateLastEntryToLastMblock(VAR_MASTER_CONTEXT		   *pMasterContext)
{
	META_DEBUG_DEFINE_FUNC("updateLastEntryToLastMblock");

	META_STATUS					metaStatus;
	META_MIT_ASSIGN_MBLOCK		lastMblock;
	XI64						temp64;
	XLONG						tmpHigh;


	metaStatus = MetaMitGetLastAssignMblockByMaster(
									pMasterContext->masterConHandle,
									META_MIT_ATTRIBUTE_UNDEFINED,
									META_MIT_ATTRIBUTE_WAS_GCED,
									&lastMblock);

	if (metaStatus == META_SUCCESS)
	{
		if (lastMblock.mblockNum == META_INVALID_MBLOCK_NUM)
		{
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	/*
	  If we haven't gotten any assignments for this mblock, we don't want the subtraction
	  below to lead to a negative number.
	*/
	if (metaStatus == META_SUCCESS)
	{
		/* If this is the first mblock with no assignments, so numAssigns is 0*/
		if (	(pMasterContext->numAssigns == META_INVALID_NUM_ENTRIES)
			|| 	(pMasterContext->numAssigns == 0)
			|| 	(pMasterContext->numAssigns < (lastMblock.firstAssign - 1))
		   )
		{
			lastMblock.numAssigns = 0;
		}
		else
		{
			lastMblock.numAssigns = (XUSHORT)(pMasterContext->numAssigns -
													lastMblock.firstAssign + 1U);
		}

		metaStatus = MetaVarConvertAssignToFileOffset(
										pMasterContext->masterConHandle,
										XFALSE,
										pMasterContext->numAssigns,
										NULL,
										&(lastMblock.lastAssignFileOff));

		if (metaStatus == META_SUCCESS)
		{
			/* lastValFileOff is inclusive so subtracting 1 */
			lastMblock.lastValFileOff = pMasterContext->valueBlockNext;
			/*
			  If there have been no values written, so the delta should be 0 and don't
			  subtract 1 to get inclusive.
			*/
			if (!(XI64Equal(&(lastMblock.lastValFileOff),&(lastMblock.firstValFileOff))))
			{
				XI64Sub(&(lastMblock.lastValFileOff),
						&(lastMblock.lastValFileOff),
						&One64);
			}
			XI64Sub(&temp64,
					&(lastMblock.lastValFileOff),
					&(lastMblock.firstValFileOff));
			XI64GetLong(&temp64, &tmpHigh, &(lastMblock.lastValFileOffsetDelta));
			if (tmpHigh != 0)
			{
				META_PRINT_ERROR_0(
					"updateLastEntryToLastMblock: offset delta is more than LONG");

				metaStatus = META_FAIL_OUT_OF_FILE_RANGE;
			}
		}

		if (metaStatus == META_SUCCESS)
		{
			metaStatus = MetaMitSetAssignMblockProperties(
											pMasterContext->masterConHandle,
											&lastMblock);
		}
	}

	return metaStatus;
}


/******************** TEST FUNCTIONS ******************************************/

#ifndef META_NON_DEBUG
/******************************************************************************
 *
 * printAssign -- print an assignment
 *
 * INPUTS
 *		assignHandle		the assignment handle
 *		pAssignDesc			the assignment descriptor
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void printAssign	(META_ASSIGNMENT			assignHandle,
					 ASSIGNMENT_DESC		   *pAssignDesc)
{
	META_DEBUG_DEFINE_FUNC("printAssign");

	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);

	/*
	  The format string below includes extra spaces within the fields,
	  so that its width matches that of the output string.
	 */
/*	META_PRINT_DEBUG_8(     "%  06u  %        s  %        s  %02u  %06u:%  06u  %  06u:%  06u",*/ /*<-- this is the old format, remove if printing is ok*/
	META_PRINT_DEBUG_8(     "  %06lu          %s          %s  %02u  %06lu:  %06lu    %06lu:  %06lu",
				  assignHandle,
				  MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer),
				  MetaUtlXi64ToHex(pAssignDesc->valueOff, hex64Buffer2),
				  pAssignDesc->variableHandle,
				  pAssignDesc->varDLink.next,
				  pAssignDesc->varDLink.prev,
				  pAssignDesc->contextDLink.next,
				  pAssignDesc->contextDLink.prev);
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaVarRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("MetaVarRecordContextStat");

	META_STATUS				status;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	META_PRINT_DEBUG_2( "MetaVarRecordContextStat M.Con 0x%lx, Minimal Play Con 0x%lx.",
				  masterConHandle,
				  masterConInfo.playConHandle);


	return(MetaVarPlayContextStat(masterConInfo.playConHandle, 0));
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS MetaVarPlayContextStat	(META_CONTEXT		playConHandle,
									 	 int				fullStat)
{
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_STATUS				status;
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
	if ((status = getMasterContextAndSem(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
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

	/* Call the appropriate stat according to whether it is the old or new file type */
	if(masterConInfo.fileFormat == META_FILE_FORMAT_MULTIPLE)
	{
		status = playContextStatNewFiles(playConHandle, pMasterContext, fullStat);
	}
	else
	{
		status = playContextStatOldFiles(playConHandle, pMasterContext, fullStat);
	}

	return(releaseContext(playConInfo.masterConHandle, status, XTRUE));

}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
META_STATUS playContextStatOldFiles	(META_CONTEXT		playConHandle,
												VAR_MASTER_CONTEXT	   *pMasterContext,
									 	 		int				fullStat)
{
	META_DEBUG_DEFINE_FUNC("playContextStatOldFiles");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookupEntry;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookupEntry;
	ASSIGNMENT_DESC		   *pAssignDesc;
	ASSIGNMENT_DESC			assignDesc;
	META_GROUP				groupHandle;
	META_VARIABLE			variableHandle;
	META_ASSIGNMENT			assignHandle;
	META_ASSIGNMENT			maxPrintAssigns;
	char					name[100];
	int						nameLen;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_FILE_OFF			windowStart;
	META_FILE_OFF			windowEnd;
	MASTER_CONTEXT_INFO	    masterConInfo;
	META_ASSIGNMENT			numAssigns;

	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	META_PRINT_DEBUG_1( "%s", helloString);

	numAssigns = 0;

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}


	numAssigns = pMasterContext->numAssigns;

	META_PRINT_DEBUG_2( "MetaVarPlayContextStat P.Con 0x%lx, M.Con 0x%lx.",
				  playConHandle,
				  pMasterContext->masterConHandle);

	/*
	  First print information about the Context itself.
	 */
	META_PRINT_DEBUG_7( "Version %lu; %u/%u Variables, %u/%u Groups, Name Block %lu/%lu.",
				  pMasterContext->descVersion,
				  pMasterContext->numVars,
				  pMasterContext->maxVars,
				  pMasterContext->numGroups,
				  pMasterContext->maxGroups,
				  pMasterContext->nameBlockNext,
				  pMasterContext->nameBlockLen);
	META_PRINT_DEBUG_5( "Assignments %lu:%lu, links %lu:%lu; Values :%s.",
				  pMasterContext->firstAssign,
				  numAssigns,
				  pMasterContext->assignListHead.next,
				  pMasterContext->assignListHead.prev,
				  MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
	META_PRINT_DEBUG_5( "%u Conversions; (Assigns/Values) for Record (%u,%u), Play(%u,%u).",
				  pMasterContext->conversionCount,
				  pMasterContext->assignsRecBuffer,
				  pMasterContext->valuesRecBuffer,
				  pPlayContext->assignsPlayBuffer,
				  pPlayContext->valuesPlayBuffer);
	/*
	  If the Name Block is not empty, and neither the first Group nor the first
	  Variables has its name at the beginning, the Version string must have been
	  written there at record time.
	 */
	if ((pMasterContext->nameBlockNext > 0) &&
		((pMasterContext->numGroups == 0) || (pMasterContext->aGroupMstrLookup[0].nameOff > 0)) &&
		((pMasterContext->numVars == 0) || (pMasterContext->aVarMstrLookup[0].nameOff > 0)))
	{
		META_PRINT_DEBUG_1( "Rec: %s.",
					  pMasterContext->pNameBlock);
	}

	/*
	  Now print information about the Groups in the Context.
	 */
	META_PRINT_DEBUG_0(     "Group                              Parent   Notify");
	META_PRINT_DEBUG_0(     "-----                              ------   ------");
	for (groupHandle = 1; groupHandle <= pMasterContext->numGroups; groupHandle++)
	{
		if ((pMstrLookupEntry = getMstrLookupEntry(pMasterContext->aGroupMstrLookup,
												   groupHandle,
												   pMasterContext->numGroups)) == NULL)
		{
			continue;
		}
		if ((pPlayLookupEntry = getPlayLookupEntry(pPlayContext->aGroupPlayLookup,
												   groupHandle,
												   pMasterContext->numGroups)) == NULL)
		{
			continue;
		}
		if (pMstrLookupEntry->nameLength >= sizeof(name))
		{
			nameLen = sizeof(name) - 1;
		}
		else
		{
			nameLen = pMstrLookupEntry->nameLength;
		}
		memcpy (name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), nameLen);
		name[nameLen] = 0;
		/*
		  The format string below includes extra spaces within the fields,
		  so that its width matches that of the output string.
		 */
/*		META_PRINT_DEBUG_4( "%02u %                       -30s    %02u       %s",*/ /*<- this is the old format, remove if printings are ok*/
		META_PRINT_DEBUG_4( "%02u                        %-30s    %02u       %s",
					  groupHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  ((pPlayLookupEntry->fnAssignInEffectNotify) ? "x" : "-"));
	}
	/*
	  Now print information about the Variables in the Context.
	 */
	META_PRINT_DEBUG_0(     "Variable         Parent     Assign Links      Current Notify");
	META_PRINT_DEBUG_0(     "--------         ------     ------------      ------- ------");
	for (variableHandle = 1; variableHandle <= pMasterContext->numVars; variableHandle++)
	{
		if ((pMstrLookupEntry = getMstrLookupEntry(pMasterContext->aVarMstrLookup,
												   variableHandle,
												   pMasterContext->numVars)) == NULL)
		{
			continue;
		}
		if ((pPlayLookupEntry = getPlayLookupEntry(pPlayContext->aVarPlayLookup,
												   variableHandle,
												   pMasterContext->numVars)) == NULL)
		{
			continue;
		}
		if (pMstrLookupEntry->nameLength >= sizeof(name))
		{
			nameLen = sizeof(name) - 1;
		}
		else
		{
			nameLen = pMstrLookupEntry->nameLength;
		}
		memcpy (name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), nameLen);
		name[nameLen] = 0;
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
		{
			continue;
		}
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle)) == NULL)
		{
			continue;
		}
		/*
		  The format string below includes extra spaces within the fields,
		  so that its width matches that of the output string.
		 */
/*		META_PRINT_DEBUG_8( "%02u %        -15s  %02u  %06u:%  06u:%  06u  %  06u     %s",*/ /*<- This is the old format, remove if printings are ok*/
		META_PRINT_DEBUG_8( "%02u         %-15s  %02u  %06lu:  %06lu:  %06lu    %06lu	  %s",
					  variableHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  pVarMstrDesc->assignListHead.next,
					  pVarMstrDesc->firstPostCutAssign,
					  pVarMstrDesc->assignListHead.prev,
					  pVarPlayDesc->currentAssign,
					  ((pPlayLookupEntry->fnAssignInEffectNotify) ? "x" : "-"));
	}

	if (fullStat)
	{
		/*
		  Now print information about the Assignments in the Context.
		 */
		META_PRINT_DEBUG_0( "Assign    Packet    Val Offset  Var   Var Links      Con Links");
		META_PRINT_DEBUG_0( "------    ------    ----------  ---   ---------      ---------");
		if (pPlayContext->playConHandle != masterConInfo.playConHandle)
		{
			maxPrintAssigns = (META_ASSIGNMENT) (pPlayContext->assignPlayWinWid / pMasterContext->assignMsbLen);
			if (maxPrintAssigns > (numAssigns - pMasterContext->firstAssign + META_BASE_HANDLE))
			{
				maxPrintAssigns = numAssigns - pMasterContext->firstAssign + META_BASE_HANDLE;
			}
			if (maxPrintAssigns > 100)
			{
				maxPrintAssigns = 50;
			}

			XI64SetLong(&windowStart, 0, ((pMasterContext->firstAssign - META_BASE_HANDLE) * pMasterContext->assignMsbLen));
            XI64SetLong(&windowEnd, 0, (maxPrintAssigns * pMasterContext->assignMsbLen));
			XI64Add(&windowEnd, &windowEnd, &windowStart);
			setWindowRange(pPlayContext,
						   pPlayContext->assignsPlayBuffer,
						   pPlayContext->assignPlayWinWid,
						   windowStart,
						   windowEnd,
						   windowStart,
						   0);
			for (assignHandle = pMasterContext->firstAssign; assignHandle < (pMasterContext->firstAssign+maxPrintAssigns); assignHandle++)
			{
				if (getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc) == META_SUCCESS)
				{
					printAssign(assignHandle, &assignDesc);
				}
			}
			if (assignHandle < (numAssigns + META_BASE_HANDLE))
			{
				if (assignHandle < (numAssigns - maxPrintAssigns + META_BASE_HANDLE))
				{
					assignHandle =  numAssigns - maxPrintAssigns + META_BASE_HANDLE;
				}
				XI64SetLong(&windowStart, 0, ((assignHandle - META_BASE_HANDLE) * pMasterContext->assignMsbLen));
				XI64SetLong(&windowEnd, 0, (numAssigns * pMasterContext->assignMsbLen));
				setWindowRange(pPlayContext,
							   pPlayContext->assignsPlayBuffer,
							   pPlayContext->assignPlayWinWid,
							   windowStart,
							   windowEnd,
							   windowStart,
							   0);
				while (assignHandle < (numAssigns + META_BASE_HANDLE))
				{
					if (getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc) == META_SUCCESS)
					{
						printAssign(assignHandle, &assignDesc);
					}
					assignHandle++;
				}
				windowCurrentRange(pPlayContext, pMasterContext);
			}
		}
		else
		{
			for (assignHandle = pMasterContext->firstRecAssign; assignHandle <= numAssigns; assignHandle++)
			{
				if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) != NULL)
				{
					printAssign(assignHandle, pAssignDesc);
				}
			}
		}
	}

	META_PRINT_DEBUG_4( "%lu Record Assigns, First %lu, %lu Flushed.  FirstChanged %u.",
				  pMasterContext->recAssignBufLen,
				  pMasterContext->firstRecAssign,
				  pMasterContext->recAssignsFlushed,
				  pPlayContext->firstChanged);
	META_PRINT_DEBUG_3( "Context MSB 0x%04x bytes at offset %s; Arrays at %s.",
				  pMasterContext->contextMsbLen,
				  MetaUtlXi64ToHex(pMasterContext->contextMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->contextArraysOff, hex64Buffer2));
	META_PRINT_DEBUG_3( "Variables last Cut pkt %s; First Post-Cut %lu, oldest %lu.",
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer),
				  pMasterContext->firstPostCutAssign,
				  pMasterContext->oldstPostCutAssign);
	META_PRINT_DEBUG_3( "Current Pkt %s, Pos %lu:%lu",
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer),
				  pPlayContext->currentPos.next,
				  pPlayContext->currentPos.prev);
	META_PRINT_DEBUG_4( "Current Assigns %s:%s, Values %s:%s.",
				  MetaUtlXi64ToHex(pPlayContext->currentAssignStart, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentAssignEnd, hex64Buffer2),
				  MetaUtlXi64ToHex(pPlayContext->currentValueStart, hex64Buffer3),
				  MetaUtlXi64ToHex(pPlayContext->currentValueEnd, hex64Buffer4));

	return(META_SUCCESS);
}
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
static META_STATUS playContextStatNewFiles(	META_CONTEXT		playConHandle,
											VAR_MASTER_CONTEXT	*pMasterContext,
									 	 	int					fullStat)
{
	META_DEBUG_DEFINE_FUNC("playContextStatNewFiles");

	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookupEntry;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookupEntry;
	META_GROUP				groupHandle;
	META_VARIABLE			variableHandle;
	char					name[100];
	int						nameLen;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	META_HEX64				hex64Buffer3;
	META_HEX64				hex64Buffer4;
	META_ASSIGNMENT			numAssigns;
	PLAY_CONTEXT_INFO		playConInfo;
	MASTER_CONTEXT_INFO		masterConInfo;
	XBOOL					bIsRealPlayback;

	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
	UNUSED_ARGUMENT(hex64Buffer4);
	META_PRINT_DEBUG_1( "%s", helloString);

	numAssigns = 0;

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(status);
	}

	numAssigns = pMasterContext->numAssigns;

	META_PRINT_DEBUG_2( "MetaVarPlayContextStat P.Con 0x%lx, M.Con 0x%lx.",
				  playConHandle,
				  pMasterContext->masterConHandle);

	/*
	  First print information about the Context itself.
	 */
	META_PRINT_DEBUG_7( "Version %lu; %u/%u Variables, %u/%u Groups, Name Block %lu/%lu.",
				  pMasterContext->descVersion,
				  pMasterContext->numVars,
				  pMasterContext->maxVars,
				  pMasterContext->numGroups,
				  pMasterContext->maxGroups,
				  pMasterContext->nameBlockNext,
				  pMasterContext->nameBlockLen);
	META_PRINT_DEBUG_5( "Assignments %lu:%lu, links %lu:%lu; Values :%s.",
				  pMasterContext->firstAssign,
				  numAssigns,
				  pMasterContext->assignListHead.next,
				  pMasterContext->assignListHead.prev,
				  MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
	META_PRINT_DEBUG_5( "%u Conversions; (Assigns/Values) for Record (%u,%u), Play(%u,%u).",
				  pMasterContext->conversionCount,
				  pMasterContext->assignsRecBuffer,
				  pMasterContext->valuesRecBuffer,
				  pPlayContext->assignsPlayBuffer,
				  pPlayContext->valuesPlayBuffer);
	/*
	  If the Name Block is not empty, and neither the first Group nor the first
	  Variables has its name at the beginning, the Version string must have been
	  written there at record time.
	 */
	if ((pMasterContext->nameBlockNext > 0) &&
		((pMasterContext->numGroups == 0) || (pMasterContext->aGroupMstrLookup[0].nameOff > 0)) &&
		((pMasterContext->numVars == 0) || (pMasterContext->aVarMstrLookup[0].nameOff > 0)))
	{
		META_PRINT_WARN_1( "Rec: %s.",
					  pMasterContext->pNameBlock);
	}

	/*
	  Now print information about the Groups in the Context.
	 */
	META_PRINT_DEBUG_0(     "Group                              Parent   Notify");
	META_PRINT_DEBUG_0(     "-----                              ------   ------");
	for (groupHandle = 1; groupHandle <= pMasterContext->numGroups; groupHandle++)
	{
		if ((pMstrLookupEntry = getMstrLookupEntry(pMasterContext->aGroupMstrLookup,
												   groupHandle,
												   pMasterContext->numGroups)) == NULL)
		{
			continue;
		}
		if ((pPlayLookupEntry = getPlayLookupEntry(pPlayContext->aGroupPlayLookup,
												   groupHandle,
												   pMasterContext->numGroups)) == NULL)
		{
			continue;
		}
		if (pMstrLookupEntry->nameLength >= sizeof(name))
		{
			nameLen = sizeof(name) - 1;
		}
		else
		{
			nameLen = pMstrLookupEntry->nameLength;
		}
		memcpy (name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), nameLen);
		name[nameLen] = 0;
		/*
		  The format string below includes extra spaces within the fields,
		  so that its width matches that of the output string.
		 */
		/*META_PRINT_DEBUG_4( "%02u %                       -30s    %02u       %s",*/	/*<- old format, remove if printings are ok*/
		META_PRINT_DEBUG_4( "%02u                        %-30s    %02u       %s",
					  groupHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  ((pPlayLookupEntry->fnAssignInEffectNotify) ? "x" : "-"));
	}
	/*
	  Now print information about the Variables in the Context.
	 */
	META_PRINT_DEBUG_0(     "Variable           Parent  Assign Links  Current Notify");
	META_PRINT_DEBUG_0(     "--------           ------  ------------  ------- ------");
	for (variableHandle = 1; variableHandle <= pMasterContext->numVars; variableHandle++)
	{
		if ((pMstrLookupEntry = getMstrLookupEntry(pMasterContext->aVarMstrLookup,
												   variableHandle,
												   pMasterContext->numVars)) == NULL)
		{
			continue;
		}
		if ((pPlayLookupEntry = getPlayLookupEntry(pPlayContext->aVarPlayLookup,
												   variableHandle,
												   pMasterContext->numVars)) == NULL)
		{
			continue;
		}
		if (pMstrLookupEntry->nameLength >= sizeof(name))
		{
			nameLen = sizeof(name) - 1;
		}
		else
		{
			nameLen = pMstrLookupEntry->nameLength;
		}
		memcpy (name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), nameLen);
		name[nameLen] = 0;
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
		{
			continue;
		}
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle)) == NULL)
		{
			continue;
		}
		/*
		  The format string below includes extra spaces within the fields,
		  so that its width matches that of the output string.
		 */
		/*META_PRINT_DEBUG_8( "%02u %        -15s  %02u  %06u:%  06u:%  06u  %  06u     %s", */ /*<- old printing format, remove if printings are ok*/
		META_PRINT_DEBUG_8( "%02u         %-15s  %02u  %06lu:  %06lu:  %06lu    %06lu     %s",
					  variableHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  pVarMstrDesc->assignListHead.next,
					  pVarMstrDesc->firstPostCutAssign,
					  pVarMstrDesc->assignListHead.prev,
					  pVarPlayDesc->currentAssign,
					  ((pPlayLookupEntry->fnAssignInEffectNotify) ? "x" : "-"));
	}

	if (fullStat)
	{
		/*
		  Get the Play Context Info, returning failure on error.
		 */
		status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo);
		if (status != META_SUCCESS)
		{
			return(status);
		}

		/*
		  Get the Master Context Info, returning failure on error.
		 */
		status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo);
		if (status != META_SUCCESS)
		{
			return(status);
		}

		bIsRealPlayback = MetaUtlIsRealPlayback(playConHandle, &playConInfo, &masterConInfo);
		if (XTRUE == bIsRealPlayback)
		{
			/*
		  Now print information about the Assignments in the Context.
			*/
			META_PRINT_DEBUG_0  ("Assign    Packet    Val Offset  Var   Var Links      Con Links");
			META_PRINT_DEBUG_0  ("------    ------    ----------  ---   ---------      ---------");

			if (status == META_SUCCESS)
			{
				/*	Print the first and last 50 (= NUM_ASSIGNS_TO_PRINT)
					assignments	in vfile */
				status = printVfileAssignments(
										pMasterContext,
										pPlayContext);
				if (status != META_SUCCESS)
				{
					META_PRINT_ERROR_3  (
							"playContextStatNewFiles (con=0x%lx) : printVfileAssignments failed "
							 "P.Con = 0x%lx, status = %d",
							 pMasterContext->masterConHandle,
							pPlayContext->playConHandle,
							status);
				}
			}
		}
	}

	META_PRINT_DEBUG_4( "%lu Record Assigns, First %lu, %lu Flushed.  FirstChanged %u.",
				  pMasterContext->recAssignBufLen,
				  pMasterContext->firstRecAssign,
				  pMasterContext->recAssignsFlushed,
				  pPlayContext->firstChanged);
	META_PRINT_DEBUG_3( "Context MSB 0x%04x bytes at offset %s; Arrays at %s.",
				  pMasterContext->contextMsbLen,
				  MetaUtlXi64ToHex(pMasterContext->contextMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->contextArraysOff, hex64Buffer2));
	META_PRINT_DEBUG_3( "Variables last Cut pkt %s; First Post-Cut %lu, oldest %lu.",
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer),
				  pMasterContext->firstPostCutAssign,
				  pMasterContext->oldstPostCutAssign);
	META_PRINT_DEBUG_3( "Current Pkt %s, Pos %lu:%lu",
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer),
				  pPlayContext->currentPos.next,
				  pPlayContext->currentPos.prev);
	META_PRINT_DEBUG_4( "Current Assigns %s:%s, Values %s:%s.",
				  MetaUtlXi64ToHex(pPlayContext->currentAssignStart, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentAssignEnd, hex64Buffer2),
				  MetaUtlXi64ToHex(pPlayContext->currentValueStart, hex64Buffer3),
				  MetaUtlXi64ToHex(pPlayContext->currentValueEnd, hex64Buffer4));

	return(META_SUCCESS);
}

/******************************************************************************
*
* printAssignsAtRefreshPacket -- print all the refreshed assignments
*
* INPUTS
*		pPlayContext		Play Context
*		pMasterContext		master context
*		windowStart			window start
*		windowEnd			window end
*		firstAssignToPrint	first assign to print
*		lastAssignToPrint	last assign to print
*		pAssignMblock		the relevant Mblock
*
* OUTPUTS
*		lastPrintedAssign	the assignment handle of the last printed assignment
*
*		returns			META_SUCCESS if all the assignments were printed
*						Failure if not
*
******************************************************************************/
#endif

#ifndef META_NON_DEBUG
static META_STATUS printAssignsAtRefreshPacket(
								VAR_MASTER_CONTEXT		*pMasterContext,
								VAR_PLAY_CONTEXT		*pPlayContext,
								META_MIT_ASSIGN_MBLOCK	*pAssignMblock,
								META_ASSIGNMENT			*lastPrintedAssign)
{
	META_STATUS				status;
	META_FILE_OFF			windowStart;
	META_FILE_OFF			windowEnd;
	META_ASSIGNMENT			assignHandle;
	ASSIGNMENT_DESC			assignDesc;
	META_ASSIGNMENT			lastAssignInMblock;
	META_ASSIGNMENT			lastRefreshAssign;

	status = META_SUCCESS;
	*lastPrintedAssign = 0U;

	if (pAssignMblock->numAssigns == META_INVALID_NUM_ENTRIES)
	{
		lastAssignInMblock = pMasterContext->numAssigns;
	}
	else
	{
		lastAssignInMblock = pAssignMblock->firstAssign + pAssignMblock->numAssigns - 1;
	}

	XI64SetLong(&windowStart, 0, ((pAssignMblock->firstAssign - META_BASE_HANDLE) * pMasterContext->assignMsbLen));

	lastRefreshAssign = pAssignMblock->firstAssign + pMasterContext->numVars - 1;
	if (lastRefreshAssign > lastAssignInMblock)
	{
		lastRefreshAssign = lastAssignInMblock;
	}
	XI64SetLong(&windowEnd, 0, (lastRefreshAssign * pMasterContext->assignMsbLen));

	setWindowRange(pPlayContext,
				   pPlayContext->assignsPlayBuffer,
				   pPlayContext->assignPlayWinWid,
				   windowStart,
				   windowEnd,
				   windowStart,
				   0);

	assignHandle = pAssignMblock->firstAssign;
	status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc);
	while(		(status == META_SUCCESS)
			&&	(XI64Equal(&assignDesc.assignPacket, &(pAssignMblock->refreshPacketNum)))
			&&	(assignHandle <= lastRefreshAssign)
		 )
	{
		printAssign(assignHandle, &assignDesc);
		*lastPrintedAssign = assignHandle;
		assignHandle++;
		if (assignHandle <= lastRefreshAssign)
		{
			status = getAssignDesc(
							pPlayContext,
							pMasterContext,
							assignHandle,
							&assignDesc);
		}
	}

	return (status);
}
#endif

#ifndef META_NON_DEBUG
/******************************************************************************
*
* getRelativeAssignHandleByPacket -- interpolate the assignment handle in mblock
*									according to the mblock boudaries
*
* INPUTS
*		xBeg		the low known pakect number
*		xEnd		the high known pakect number
*		yBeg		the low known assign handle
*		yEnd		the high known assign handle
*		xDes		the packet number that we look for it assignment handle
*
* OUTPUTS
*		pyDes		the assignment handle that matches the xDes packet number
*
*		returns			META_SUCCESS if success
*						Failure if not
*
******************************************************************************/
static META_STATUS getRelativeAssignHandleByPacket (
							META_PACKET_NUM			xBeg,
							META_PACKET_NUM			xEnd,
							META_ASSIGNMENT			yBeg,
							META_ASSIGNMENT			yEnd,
							META_PACKET_NUM			xDes,
							META_ASSIGNMENT			*pyDes)
{
	META_DEBUG_DEFINE_FUNC("getRelativeAssignHandleByPacket");

	META_STATUS		metaStatus;
	XI64			yBeg64;
	XI64			yEnd64;
	XI64			yDes64;
	XI64			temp64;
	XLONG			tmpHigh;
	XBOOL			bHandleFinished;
#ifndef META_NON_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	META_HEX64			hex64Buffer3;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
	UNUSED_ARGUMENT(hex64Buffer3);
#endif

	META_PRINT_TRACE_5  ("getRelativeAssignHandleByPacket xBeg=%s, xEnd=%s, yBeg=%u, yEnd=%u, xDes=%s",
			MetaUtlXi64ToHex(xBeg, hex64Buffer),
			MetaUtlXi64ToHex(xEnd, hex64Buffer2),
			yBeg,
			yEnd,
			MetaUtlXi64ToHex(xDes, hex64Buffer3));

	metaStatus = META_SUCCESS;
	bHandleFinished = XFALSE;

	if (XI64GE(&xDes, &xEnd))
	{
		*pyDes = yEnd;
		bHandleFinished = XTRUE;
	}
	else if (XI64GE(&xBeg, &xDes))
	{
		*pyDes = yBeg;
		bHandleFinished = XTRUE;
	}


	if (bHandleFinished == XFALSE)
	{
		XI64SetLong(&yBeg64, 0, yBeg);
		XI64SetLong(&yEnd64, 0, yEnd);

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
		XI64Sub(&yDes64, &xDes, &xBeg);
		XI64Sub(&temp64, &yEnd64, &yBeg64);
		XI64Mul(&yDes64, &yDes64, &temp64);
		XI64Sub(&temp64, &xEnd, &xBeg);

		if (XI64Equal0(&temp64))
		{
			META_PRINT_FATAL_2  ("getRelativeAssignHandleByPacket: "
				"Division by zero- xBeg=%s, xEnd=%s",
				MetaUtlXi64ToHex(xBeg, hex64Buffer),
				MetaUtlXi64ToHex(xEnd, hex64Buffer2));
			META_PRINT_FATAL_3  ("getRelativeAssignHandleByPacket: "
				"xDes=%s, yBeg64=%s, yEnd64=%s",
				MetaUtlXi64ToHex(xDes, hex64Buffer),
				MetaUtlXi64ToHex(yBeg64, hex64Buffer2),
				MetaUtlXi64ToHex(yEnd64, hex64Buffer3));
			metaStatus = META_FAIL_INTERNAL;
		}
		XI64Div(&yDes64, &yDes64, &temp64);
		XI64Add(&yDes64, &yDes64, &yBeg64);
		XI64GetLong(&yDes64, &tmpHigh, pyDes);
		if (tmpHigh != 0)
		{
			META_PRINT_FATAL_1  ("getRelativeAssignHandleByPacket: "
				"tmpHigh =%ld",
				tmpHigh);
			metaStatus = META_FAIL_INTERNAL;
		}
	}

	META_PRINT_TRACE_1  ("getRelativeAssignHandleByPacket *pyDes=%u", *pyDes);

	return(metaStatus);
}
#endif

#ifndef META_NON_DEBUG
/******************************************************************************
*
* setWindowAndPrintAssigns -- sets the window range and print all the assignments
*								in the range
*
* INPUTS
*		pPlayContext		Play Context
*		pMasterContext		master context
*		windowStart			window start
*		windowEnd			window end
*		firstAssignToPrint	first assign to print
*		lastAssignToPrint	last assign to print
*
* OUTPUTS
*		returns			Success if the Current Position has been set,
*						Failure if not
*
******************************************************************************/
static void	setWindowAndPrintAssigns(
						VAR_PLAY_CONTEXT		*pPlayContext,
						VAR_MASTER_CONTEXT		*pMasterContext,
						META_FILE_OFF			windowStart,
						META_FILE_OFF			windowEnd,
						META_ASSIGNMENT			firstAssignToPrint,
						META_ASSIGNMENT			lastAssignToPrint)
{
#ifdef META_FULL_MODULE_DEBUG
	META_DEBUG_DEFINE_FUNC("setWindowAndPrintAssigns");
#endif

	META_ASSIGNMENT			assignHandle;
	ASSIGNMENT_DESC			assignDesc;

	META_PRINT_TRACE_2  (
					"setWindowAndPrintAssigns: firstAssignToPrint=%u lastAssignToPrint=%u",
					firstAssignToPrint,
					lastAssignToPrint);

	setWindowRange(pPlayContext,
				   pPlayContext->assignsPlayBuffer,
				   pPlayContext->assignPlayWinWid,
				   windowStart,
				   windowEnd,
				   windowStart,
				   0);

	for (assignHandle = firstAssignToPrint;
		 assignHandle <= lastAssignToPrint;
		 assignHandle++)
	{
		if (getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc) == META_SUCCESS)
		{
			printAssign(assignHandle, &assignDesc);
		}
	}
}
#endif

#ifndef META_NON_DEBUG
/******************************************************************************
*
* printVfileAssignments -- prints NUM_ASSIGNS_TO_PRINT assignments from the beginning and
*							from the end of the v-file
*
* at the beginning the refresh assignments will be printed.
*
* NOTE: in case of holy v-file the print will be according to the segment but not
*		according to the v-file
*
*
* INPUTS
*		pMasterContext		master context descriptor
*		pPlayContext		Play context descriptor
*
* OUTPUTS
*		returns			METR_SUCCESS if success
*						Failure if not
*
******************************************************************************/
static META_STATUS printVfileAssignments(
								VAR_MASTER_CONTEXT		*pMasterContext,
								VAR_PLAY_CONTEXT		*pPlayContext)
{
	META_DEBUG_DEFINE_FUNC("printVfileAssignments");

	META_STATUS				status;
	META_FILE_OFF			windowStart;
	META_FILE_OFF			windowEnd;
	META_ASSIGNMENT			firstAssignToPrint;
	META_ASSIGNMENT			lastAssignToPrint;
	ASSIGNMENT_DESC			assignDesc;
	META_ASSIGNMENT			lastAssignInMblock;
	META_ASSIGNMENT			firstAssignInVfile;
	META_ASSIGNMENT			lastAssignInVfile;
	XBOOL					bHandleFinished;
	META_PACKET_NUM			startPkt;
	META_PACKET_NUM			endPkt;
	META_MIT_ASSIGN_MBLOCK	startMblock;
	META_MIT_ASSIGN_MBLOCK	endMblock;
	META_ASSIGNMENT			lastPrintedAssign;
	META_ASSIGNMENT			numOfPrintedAssign;
#ifdef META_FULL_MODULE_DEBUG
	META_HEX64			hex64Buffer;
	META_HEX64			hex64Buffer2;
	UNUSED_ARGUMENT(hex64Buffer);
	UNUSED_ARGUMENT(hex64Buffer2);
#endif

	firstAssignToPrint	= 0;
	lastPrintedAssign=0;
	numOfPrintedAssign=0;
	bHandleFinished = XFALSE;

#ifdef META_MFS_PLATFORM
	/*
		in holy v-file MetaMfsGetPlaybackBoundaries returns the boundaries
		of the segment, so we'll print the segment but not the v-file
	*/
	status = MetaMfsGetPlaybackBoundaries (
									pPlayContext->playConHandle,
									XTRUE,
									NULL,
									NULL,
									&startPkt,
									NULL,
									&endPkt,
									NULL);
#else
		XI64SetLong(&startPkt, 0 ,0);
		MetaUtlSetInvalidUI64(&endPkt);
#endif

	if (status == META_SUCCESS)
	{
		META_PRINT_TRACE_2  ("startPkt=%s, endPkt=%s ",
			MetaUtlXi64ToHex(startPkt, hex64Buffer),
			MetaUtlXi64ToHex(endPkt, hex64Buffer2));

		status = MetaMitGetAssignMblockByPacket(
			pPlayContext->playConHandle,
			startPkt,
			&startMblock);
	}

	/* Print the assignments at refresh packet, from the 1st mblock */
	if (status == META_SUCCESS)
	{
		status = printAssignsAtRefreshPacket(
			pMasterContext,
			pPlayContext,
			&startMblock,
			&lastPrintedAssign);

		if (status != META_SUCCESS)
		{
			META_PRINT_FATAL_3  (
				"printVfileAssignments (con=0x%lx) : printAssignsAtRefreshPacket failed "
				"P.Con = 0x%lx, status = %d",
				pMasterContext->masterConHandle,
				pPlayContext->playConHandle,
				status);
		}
	}

	if (status == META_SUCCESS)
	{
		numOfPrintedAssign = lastPrintedAssign - startMblock.firstAssign +1U;

		META_PRINT_TRACE_3  ( "startMblock.firstAssign=%u, lastPrintedAssign=%u, numOfPrintedAssign=%u ",
			startMblock.firstAssign,
			lastPrintedAssign,
			numOfPrintedAssign);

		/* finding out the fisrtVfileAssign */
		if (startMblock.numAssigns == META_INVALID_NUM_ENTRIES)
		{
			lastAssignInMblock = pMasterContext->numAssigns;
		}
		else
		{
			lastAssignInMblock = startMblock.firstAssign + startMblock.numAssigns - 1U;
		}

		status = getAssignDesc(
					pPlayContext,
					pMasterContext,
					lastAssignInMblock,
					&assignDesc);
	}

	if (status == META_SUCCESS)
	{
		/*	Get the assignment's handle of beginning of v-file	*/
		status = getRelativeAssignHandleByPacket (
							startMblock.refreshPacketNum,
							assignDesc.assignPacket,
							startMblock.firstAssign,
							lastAssignInMblock,
							startPkt,
							&firstAssignInVfile);
	}

	/* finding out the lastAssignInVfile */
	if (status == META_SUCCESS)
	{
		if (MetaUtlTestInvalidUI64(&endPkt))
		{
			/* in play of active recored the last assignment is numAssigns */
			lastAssignInVfile = pMasterContext->numAssigns;
		}
		else
		{
			status = MetaMitGetAssignMblockByPacket(
				pPlayContext->playConHandle,
				endPkt,
				&endMblock);

			if (status == META_SUCCESS)
			{
				if (endMblock.numAssigns == META_INVALID_NUM_ENTRIES)
				{
					lastAssignInMblock = pMasterContext->numAssigns;
				}
				else
				{
					lastAssignInMblock = endMblock.firstAssign + endMblock.numAssigns - 1U;
				}

				if (status == META_SUCCESS)
				{
					status = getAssignDesc(
						pPlayContext,
						pMasterContext,
						lastAssignInMblock,
						&assignDesc);
				}

				if (status == META_SUCCESS)
				{
					/*	Get the assignment's handle of end of vfile	*/
					status = getRelativeAssignHandleByPacket (
						endMblock.refreshPacketNum,
						assignDesc.assignPacket,
						endMblock.firstAssign,
						lastAssignInMblock,
						endPkt,
						&lastAssignInVfile);
				}
			}
		}
	}

	/* printing the group of the begin of the v-file */
	if (status == META_SUCCESS)
	{
		if (firstAssignInVfile <= lastPrintedAssign)
		{
			firstAssignToPrint = lastPrintedAssign + 1U;
		}
		else
		{
			firstAssignToPrint = firstAssignInVfile;
		}

		if (firstAssignToPrint > lastAssignInVfile)
		{
			bHandleFinished = XTRUE;
		}
	}

	if	(	(status == META_SUCCESS)
		&&	(bHandleFinished == XFALSE)
		)
	{
		/*
			(firstAssignToPrint+NUM_ASSIGNS_TO_PRINT)>(numOfPrintedAssign+1)
			since we'v printed numOfPrintedAssign before firstAssignToPrint
			so firstAssignToPrint must be bigger than numOfPrintedAssign+1
		*/
		lastAssignToPrint = (firstAssignToPrint + NUM_ASSIGNS_TO_PRINT) - (numOfPrintedAssign + 1U);
		if (lastAssignToPrint > lastAssignInVfile)
		{
			lastAssignToPrint = lastAssignInVfile;
		}

		XI64SetLong(&windowStart, 0, ((firstAssignToPrint - META_BASE_HANDLE) * pMasterContext->assignMsbLen));
		XI64SetLong(&windowEnd, 0, (lastAssignToPrint * pMasterContext->assignMsbLen));

		setWindowAndPrintAssigns(
			pPlayContext,
			pMasterContext,
			windowStart,
			windowEnd,
			firstAssignToPrint,
			lastAssignToPrint);

		lastPrintedAssign = lastAssignToPrint;
	}

	/* printing the group of the end of the v-file */
	if	(	(status == META_SUCCESS)
		&&	(bHandleFinished == XFALSE)
		&&	(lastPrintedAssign < lastAssignInVfile))
	{
		/*
			not verifying that (lastAssignInVfile +1U) > NUM_ASSIGNS_TO_PRINT)
			since if lastAssignInVfile<NUM_ASSIGNS_TO_PRINT then
			lastPrintedAssign<lastAssignInVfile won't be true.
		*/
		firstAssignToPrint = (lastAssignInVfile - NUM_ASSIGNS_TO_PRINT) + 1U;

		if (firstAssignToPrint <= lastPrintedAssign)
		{
			firstAssignToPrint = lastPrintedAssign + 1U;
		}

		lastAssignToPrint = lastAssignInVfile;

		XI64SetLong(&windowStart, 0, ((firstAssignToPrint - META_BASE_HANDLE) * pMasterContext->assignMsbLen));
		XI64SetLong(&windowEnd, 0, (lastAssignToPrint * pMasterContext->assignMsbLen));

		setWindowAndPrintAssigns(
			pPlayContext,
			pMasterContext,
			windowStart,
			windowEnd,
			firstAssignToPrint,
			lastAssignToPrint);
	}

	return (status);
}
#endif

#ifdef META_MBLOCK_TEST
void MetaTestRegVarRefreshNotify(META_TEST_FN_VAR_REFRESH_NOTIFY	fnRefreshNotify)
{
	META_DEBUG_DEFINE_FUNC("MetaTestRegVarRefreshNotify");

	FnRefreshNotify = fnRefreshNotify;

	META_PRINT_DEBUG_0( "MetaTestRegVarRefreshNotify: registering..");

}
#endif

