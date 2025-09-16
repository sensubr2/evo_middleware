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
 *					 $Date: 27-07-04 9:28 $
 *					 $Revision: 93 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_var.c $"

static const char *helloString		= FILE_NAME;


#include <stddef.h>
#include <string.h>
#include <limits.h>
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_buf.h"
#include "meta_var.h"


#define DESCRIPTORS_VER			5	/* current Descriptors Structures Version */
#define OLD_HDR_DESC_VER		4	/* Version with Index header in Index File */
#define MIN_DESC_VER			4	/* oldest Version supported */

/******************** TYPE DEFINITIONS ****************************************/

/*
  The following define the operations that can be performed, by opMasterContextArrays
  and opPlayContextArrays, on the arrays of a Context.
 */
typedef enum
{
	OP_ALLOC,
	OP_DEALLOC
} OP_CONTEXT_ARRAY;

/*
  The following INT_xxx types are defined for internal storage of values passed
  in to functions as larger types.  The functions receiving the values must
  check that their values are within the specified limits.
 */
typedef	XUSHORT				INT_NAME_LENGTH;	/* Group/Variable name len	*/
#define MAX_NAME_LENGTH		USHRT_MAX
typedef	XUSHORT				INT_VALUE_LENGTH;	/* Assignment Value length	*/
#define MAX_VALUE_LENGTH	USHRT_MAX

typedef struct
{
	META_ASSIGNMENT			next;			/* -> next Assignment in list */
	META_ASSIGNMENT			prev;			/* -> previous Assignment in list */
} ASSIGNMENT_DLINK;

typedef struct
{
	META_NAME_BLOCK_OFF		nameOff;		/* -> name (in name block) */
	INT_NAME_LENGTH			nameLength;		/* length of name */
	META_GROUP				parentGroup;	/* parent group */
} VAR_GROUP_MSTR_LOOKUP;

typedef struct
{
	META_FN_ASSIGN_NOTIFY	fnAssignNotify;	/* Assignment notification func */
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

typedef struct
{
	META_PACKET_NUM			assignPacket;	/* packet number when assigned */
	META_FILE_OFF			valueOff;		/* offset of Value in Block */
	INT_VALUE_LENGTH		valueLength;	/* length of Value */
	META_VARIABLE			variableHandle;	/* -> Variable's Descriptor */
	ASSIGNMENT_DLINK		contextDLink;	/* Context assignments list head */
	ASSIGNMENT_DLINK		varDLink;		/* Variable assignments list head */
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
	FIELD_ASSIGN_VAR_PREV
};
typedef XUCHAR				ASSIGN_MSB_HEAD[32];

typedef struct
{
	ASSIGNMENT_DESC			latestAssignDesc;	/* record time: most recent */
	ASSIGNMENT_DLINK		assignListHead;		/* Var's Assigns list header */
	META_ASSIGNMENT			firstPostCutAssign;	/* record: first after next cut */
} VAR_MASTER_DESC;

typedef struct
{
	META_ASSIGNMENT			currentAssign;		/* play time: current */
	META_VARIABLE			nextChanged;		/* next in Changed Vars list */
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

typedef struct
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
	META_ASSIGNMENT			convertAssign;		/* Assignment being Converted */
	META_FILE_OFF			nextConvertValue;	/* -> next Convert Assign's Value */
} VAR_MASTER_CONTEXT;


typedef struct
{
	META_CONTEXT			playConHandle;      /* The play context handle */
	VAR_PLAY_DESC		   *aVarPlayDesc;		/* Variables Play Descriptors array */
	VAR_GROUP_PLAY_LOOKUP  *aGroupPlayLookup;	/* Groups Play lookup array */
	VAR_GROUP_PLAY_LOOKUP  *aVarPlayLookup;		/* Variables Play lookup array */
	META_CONTEXT_FILE		assignsPlayBuffer;	/* Assignments Play buffer */
	META_CONTEXT_FILE		valuesPlayBuffer;	/* Values Play buffer */
	META_BUFFER_OFF			valPlayWinWid;		/* width of Values Play Window */
	META_BUFFER_OFF			assignPlayWinWid;	/* width of Assigns Play Window */
	META_PACKET_NUM			currentPacket;		/* Current Packet Number */
	ASSIGNMENT_DLINK		currentPos;			/* Current Position */
	META_FILE_OFF			currentAssignStart;	/* Current Assigns' Descriptors */
	META_FILE_OFF			currentAssignEnd;	/* Current Assigns' Descriptors */
	META_FILE_OFF			currentValueStart;	/* Current Assigns' Values */
	META_FILE_OFF			currentValueEnd;	/* Current Assigns' Values */
	META_VARIABLE			firstChanged;		/* -> first in Changed Vars list */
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
};
typedef XUCHAR				CONTEXT_MSB_HEAD[100];

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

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

static META_STATUS trimAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_PACKET_NUM		initialPacketNum);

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

static META_STATUS updAssignsBeforeCut	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_PACKET_NUM		newCutPacket);

static META_STATUS createAssignment	(VAR_MASTER_CONTEXT		   *pMasterContext,
									 META_VARIABLE				variableHandle,
									 META_PACKET_NUM			assignPacket,
									 META_VALUE_LENGTH			valueLength);

static META_ASSIGNMENT getNewRecAssign	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_PACKET_NUM		assignPacket);

static META_STATUS flushRecAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext);

static META_STATUS writeAssignDesc	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc);

static META_STATUS getAssignDesc	(VAR_PLAY_CONTEXT	   *pPlayContext,
									 VAR_MASTER_CONTEXT	   *pMasterContext,
									 META_ASSIGNMENT		assignHandle,
									 ASSIGNMENT_DESC	   *pAssignDesc);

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

static META_STATUS getMasterContext	(META_CONTEXT		  masterConHandle,
									 VAR_MASTER_CONTEXT **ppMasterContext);

static META_STATUS getPlayContext	(META_CONTEXT		  playConHandle,
									 META_CONTEXT		  masterConHandle,
									 VAR_PLAY_CONTEXT   **ppPlayContext);

static META_STATUS releaseContext	(META_CONTEXT		masterConHandle,
									 META_STATUS			statusSoFar);

static META_STATUS opMasterContextArrays	(VAR_MASTER_CONTEXT	   *pMasterContext,
											 OP_CONTEXT_ARRAY		op);

static META_STATUS opPlayContextArrays	(VAR_PLAY_CONTEXT	   *pPlayContext,
										 VAR_MASTER_CONTEXT	   *pMasterContext,
									 OP_CONTEXT_ARRAY		op);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;

static VAR_MASTER_CONTEXT		VariablesMasterContext[META_MAX_CONTEXTS];
static VAR_PLAY_CONTEXT			VariablesPlayContext[META_MAX_CONTEXTS];

/*
  Define the VAR_MASTER_CONTEXT fields that we store in a Descriptors File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		contextFieldDescs[] =
{
	{FIELD_CONTEXT_VERSION,			sizeof(VariablesMasterContext[0].descVersion),			offsetof(VAR_MASTER_CONTEXT, descVersion)},
	{FIELD_CONTEXT_DESC_HEAD_LEN,	sizeof(VariablesMasterContext[0].contextMsbHeadLen),	offsetof(VAR_MASTER_CONTEXT, contextMsbHeadLen)},
	{FIELD_CONTEXT_DESC_LEN,		sizeof(VariablesMasterContext[0].contextMsbLen),		offsetof(VAR_MASTER_CONTEXT, contextMsbLen)},
	{FIELD_CONTEXT_CONVERT_CT,		sizeof(VariablesMasterContext[0].conversionCount),		offsetof(VAR_MASTER_CONTEXT, conversionCount)},
	{FIELD_CONTEXT_GROUP_LEVELS,	sizeof(VariablesMasterContext[0].groupLevels),			offsetof(VAR_MASTER_CONTEXT, groupLevels)},
	{FIELD_CONTEXT_MAX_GROUPS,		sizeof(VariablesMasterContext[0].maxGroups),			offsetof(VAR_MASTER_CONTEXT, maxGroups)},
	{FIELD_CONTEXT_NUM_GROUPS,		sizeof(VariablesMasterContext[0].numGroups),			offsetof(VAR_MASTER_CONTEXT, numGroups)},
	{FIELD_CONTEXT_LOOKUP_HEAD,		sizeof(VariablesMasterContext[0].lookupMsbHead),		offsetof(VAR_MASTER_CONTEXT, lookupMsbHead)},
	{FIELD_CONTEXT_LOOKUP_LEN,		sizeof(VariablesMasterContext[0].lookupMsbLen),			offsetof(VAR_MASTER_CONTEXT, lookupMsbLen)},
	{FIELD_CONTEXT_MAX_VARS,		sizeof(VariablesMasterContext[0].maxVars),				offsetof(VAR_MASTER_CONTEXT, maxVars)},
	{FIELD_CONTEXT_NUM_VARS,		sizeof(VariablesMasterContext[0].numVars),				offsetof(VAR_MASTER_CONTEXT, numVars)},
	{FIELD_CONTEXT_NUM_ASSIGNS,		sizeof(VariablesMasterContext[0].numAssigns),			offsetof(VAR_MASTER_CONTEXT, numAssigns)},
	{FIELD_CONTEXT_VAR_HEAD,		sizeof(VariablesMasterContext[0].variableMsbHead),		offsetof(VAR_MASTER_CONTEXT, variableMsbHead)},
	{FIELD_CONTEXT_VAR_LEN,			sizeof(VariablesMasterContext[0].variableMsbLen),		offsetof(VAR_MASTER_CONTEXT, variableMsbLen)},
	{FIELD_CONTEXT_NAME_LEN,		sizeof(VariablesMasterContext[0].nameBlockLen),			offsetof(VAR_MASTER_CONTEXT, nameBlockLen)},
	{FIELD_CONTEXT_NAME_NEXT,		sizeof(VariablesMasterContext[0].nameBlockNext),		offsetof(VAR_MASTER_CONTEXT, nameBlockNext)},
	{FIELD_CONTEXT_ASSIGN_NEXT,		sizeof(VariablesMasterContext[0].assignListHead.next),	(offsetof(VAR_MASTER_CONTEXT, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_CONTEXT_ASSIGN_PREV,		sizeof(VariablesMasterContext[0].assignListHead.prev),	(offsetof(VAR_MASTER_CONTEXT, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{FIELD_CONTEXT_ASSIGN_HEAD,		sizeof(VariablesMasterContext[0].assignMsbHead),		offsetof(VAR_MASTER_CONTEXT, assignMsbHead)},
	{FIELD_CONTEXT_ASSIGN_LEN,		sizeof(VariablesMasterContext[0].assignMsbLen),			offsetof(VAR_MASTER_CONTEXT, assignMsbLen)},
	{FIELD_CONTEXT_CUT_PACKET,		sizeof(VariablesMasterContext[0].cutPointPacketNum),	offsetof(VAR_MASTER_CONTEXT, cutPointPacketNum)},
	{FIELD_CONTEXT_FIRST_ASSIGN,	sizeof(VariablesMasterContext[0].firstAssign),			offsetof(VAR_MASTER_CONTEXT, firstAssign)},
	{FIELD_CONTEXT_FIRST_POST,		sizeof(VariablesMasterContext[0].firstPostCutAssign),	offsetof(VAR_MASTER_CONTEXT, firstPostCutAssign)},
	{FIELD_CONTEXT_OLDST_POST,		sizeof(VariablesMasterContext[0].oldstPostCutAssign),	offsetof(VAR_MASTER_CONTEXT, oldstPostCutAssign)},
	{FIELD_CONTEXT_VAL_REC_WID,		sizeof(VariablesMasterContext[0].valRecWinWid),			offsetof(VAR_MASTER_CONTEXT, valRecWinWid)},
	{FIELD_CONTEXT_VAL_NEXT,		sizeof(VariablesMasterContext[0].valueBlockNext),		offsetof(VAR_MASTER_CONTEXT, valueBlockNext)},
	{FIELD_CONTEXT_CON_MSB_OFF,		sizeof(VariablesMasterContext[0].contextMsbOff),		offsetof(VAR_MASTER_CONTEXT, contextMsbOff)},
	{FIELD_CONTEXT_CON_FLUSH_OFF,	sizeof(VariablesMasterContext[0].contextArraysOff),		offsetof(VAR_MASTER_CONTEXT, contextArraysOff)},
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
	{FIELD_LOOKUP_NAME_OFF,	sizeof(VariablesMasterContext[0].aGroupMstrLookup->nameOff),	 offsetof(VAR_GROUP_MSTR_LOOKUP, nameOff)},
	{FIELD_LOOKUP_NAME_LEN,	sizeof(VariablesMasterContext[0].aGroupMstrLookup->nameLength),	 offsetof(VAR_GROUP_MSTR_LOOKUP, nameLength)},
	{FIELD_LOOKUP_PARENT,	sizeof(VariablesMasterContext[0].aGroupMstrLookup->parentGroup), offsetof(VAR_GROUP_MSTR_LOOKUP, parentGroup)},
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
	{FIELD_ASSIGN_PACKET,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->assignPacket),		offsetof(ASSIGNMENT_DESC, assignPacket)},
	{FIELD_ASSIGN_VAL_OFF,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->valueOff),			offsetof(ASSIGNMENT_DESC, valueOff)},
	{FIELD_ASSIGN_VAL_LEN,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->valueLength),		offsetof(ASSIGNMENT_DESC, valueLength)},
	{FIELD_ASSIGN_VARIABLE,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->variableHandle),		offsetof(ASSIGNMENT_DESC, variableHandle)},
	{FIELD_ASSIGN_CON_NEXT,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->contextDLink.next),	(offsetof(ASSIGNMENT_DESC, contextDLink)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_ASSIGN_CON_PREV,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->contextDLink.prev),	(offsetof(ASSIGNMENT_DESC, contextDLink)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{FIELD_ASSIGN_VAR_NEXT,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->varDLink.next),		(offsetof(ASSIGNMENT_DESC, varDLink)		+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_ASSIGN_VAR_PREV,	sizeof(VariablesMasterContext[0].aRecAssignBuffer->varDLink.prev),		(offsetof(ASSIGNMENT_DESC, varDLink)		+ offsetof(ASSIGNMENT_DLINK, prev))},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecAssignMsbLen;
static ASSIGN_MSB_HEAD				RecAssignMsbHead;

/*
  Define the VAR_MASTER_DESC fields that we store in a Descriptors File,
  and define variables to store the corresponding MSB's length and header.
 */
static const STRUCT_FIELD_DESC		variableFieldDescs[] =
{
	{FIELD_VAR_FIRST_POST,	sizeof(VariablesMasterContext[0].aVarMstrDesc->firstPostCutAssign),	 offsetof(VAR_MASTER_DESC, firstPostCutAssign)},
	{FIELD_VAR_NEXT,		sizeof(VariablesMasterContext[0].aVarMstrDesc->assignListHead.next), (offsetof(VAR_MASTER_DESC, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, next))},
	{FIELD_VAR_PREV,		sizeof(VariablesMasterContext[0].aVarMstrDesc->assignListHead.prev), (offsetof(VAR_MASTER_DESC, assignListHead)	+ offsetof(ASSIGNMENT_DLINK, prev))},
	{META_NULL_HANDLE,0,0}
};
static unsigned int					RecVariableMsbLen;
static VAR_MSB_HEAD					RecVariableMsbHead;

/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaVarInit -- module initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within the module.
 *
 * INPUTS
 *		maxGroups			maximum number of Groups
 *		maxVars				maximum number of Variables
 *		nameBlockLen		maximum bytes in Names Block
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful, failure status otherwise
 *		pDescLength			-> length of Descriptors that will be written to
 *							Descriptors file by MetaVarOpenRecord
 *		pFlushMaxLength		-> max length of data that will be flushed to
 *							Descriptors file during recording
 *
 ******************************************************************************/

META_STATUS MetaVarInit	(META_GROUP				maxGroups,
						 META_VARIABLE			maxVars,
						 META_NAME_BLOCK_OFF	nameBlockLen,
						 unsigned int		   *pDescLength,
						 unsigned int		   *pFlushMaxLength)
{
	META_STATUS				status;
	unsigned int			headLen;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Save the various MSB lengths and headers, for use in recording.
	 */
	if ((status = MetaUtlStructToMsbHead(contextFieldDescs,
										 &RecContextMsbHead[1],
										 (sizeof(RecContextMsbHead) - 1),
										 &headLen,
										 &RecContextMsbLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarInit: Context Head MSB error!");
		return(status);
	}
	RecContextMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(lookupFieldDescs,
										 &RecLookupMsbHead[1],
										 (sizeof(RecLookupMsbHead) - 1),
										 &headLen,
										 &RecLookupMsbLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarInit: Lookup Head MSB error!");
		return(status);
	}
	RecLookupMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(assignFieldDescs,
										 &RecAssignMsbHead[1],
										 (sizeof(RecAssignMsbHead) - 1),
										 &headLen,
										 &RecAssignMsbLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarInit: Assignments Head MSB error!");
		return(status);
	}
	RecAssignMsbHead[0] = (XUCHAR) headLen;
	if ((status = MetaUtlStructToMsbHead(variableFieldDescs,
										 &RecVariableMsbHead[1],
										 (sizeof(RecVariableMsbHead) - 1),
										 &headLen,
										 &RecVariableMsbLen)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarInit: Variables Head MSB error!");
		return(status);
	}
	RecVariableMsbHead[0] = (XUCHAR) headLen;

	/*
	  Return the lengths of the data that we'll write to the Descriptors File.
	  writeDescriptorsFile flushes
		- each Group's Lookup Descriptor;
		- each Variable's Lookup and Variable Descriptors; and
		- the Name Block.
	 */
	*pDescLength		= (unsigned int) RecContextMsbHead[0] + RecContextMsbLen + 1;
	*pFlushMaxLength	= ((unsigned int) maxGroups * RecLookupMsbLen) +
						  ((unsigned int) maxVars * (RecLookupMsbLen + RecVariableMsbLen) +
						  (unsigned int) nameBlockLen);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaVarOpenRecord -- open a Context for Recording Variables
 *
 * This function initializes a Variables Descriptor for Recording a Context's
 * Metadata Variables.
 *
 * The function writes the Context Descriptor MSB Header to the start of the
 * Descriptors file.  This will be read by readContext below, which assumes that
 * it is there.
 *
 * The Play Context of the Master Context is initialized but the minimal play
 * buffer is NOT allocated
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *		descFileOffset		where to write Descriptors into Descriptors File
 *		flushFileOffset		where to write varying flush data into File
 *		groupLevels			maximum levels in Groups hierarchy
 *		maxGroups			maximum number of Groups
 *		maxVars				maximum number of Variables
 *		nameBlockLen		bytes in Names Block
 *		assignBufWid		Assignments in Record Assignments Buffer
 *		assignWinWid		Assignments in buffer for writing to file
 *		valueWinWid			bytes in buffer for writing to Values file
 *		versionId			version string to store in Metadata files
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully initialized,
 *						failure status if not
 *
 ******************************************************************************/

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
	META_STATUS				status;
	VAR_MASTER_CONTEXT   *pMasterContext;
	VAR_PLAY_CONTEXT	 *pPlayContext;
	XUCHAR				  msbBuffer[500];
	META_FILE_OFF		  baseOffset;
	MASTER_CONTEXT_INFO	  masterConInfo;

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

	if ((status = opMasterContextArrays(pMasterContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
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
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Allocate the Record Assignments Buffer and initialize related fields.
	 */
	if ((status = MetaMemAlloc((assignBufWid * sizeof(*pMasterContext->aRecAssignBuffer)), 
							   (void **)(&pMasterContext->aRecAssignBuffer))) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	pMasterContext->recAssignBufLen		= assignBufWid;
	pMasterContext->firstRecAssign		= META_BASE_HANDLE;

	/*
	  Put the various MSB lengths and headers in the Context Descriptor.
	 */
	pMasterContext->contextMsbLen	= RecContextMsbLen;
	pMasterContext->lookupMsbLen	= RecLookupMsbLen;
	pMasterContext->variableMsbLen	= RecVariableMsbLen;
	pMasterContext->assignMsbLen	= RecAssignMsbLen;
	memcpy(&pMasterContext->lookupMsbHead,	 &RecLookupMsbHead,		sizeof(pMasterContext->lookupMsbHead));
	memcpy(&pMasterContext->variableMsbHead, &RecVariableMsbHead,	sizeof(pMasterContext->variableMsbHead));
	memcpy(&pMasterContext->assignMsbHead,	 &RecAssignMsbHead,		sizeof(pMasterContext->assignMsbHead));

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
		return(releaseContext(masterConHandle, status));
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenRecord: Descriptor MSB error!");
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaWriteRecordBuffer(masterConHandle, 
										META_DESC_FILE, 
										msbBuffer, 
										pMasterContext->contextMsbLen, 
										pMasterContext->contextMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Copy the Version string (up to a reasonable length) to the Name Block,
	  making sure that it's properly terminated.  The Group and Variable names
	  will start after that.
	 */
	strncpy(pMasterContext->pNameBlock, versionId, 80);
	*(pMasterContext->pNameBlock+80)	= '\0';
	pMasterContext->nameBlockNext		= strlen(pMasterContext->pNameBlock) + 1;

	/*
	  Set the Assignments and Values Record Buffer numbers, and open the buffers
	  with 0 bases.
	 */
	XI64SetLong(&baseOffset, 0, 0);
	pMasterContext->assignsRecBuffer	= META_ASSIGNMENTS_FILE;
	if ((status = MetaCreateRecordBuffer(masterConHandle, 
										 pMasterContext->assignsRecBuffer, 
										 (pMasterContext->assignMsbLen * assignWinWid), 
										 baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	pMasterContext->valuesRecBuffer		= META_VALUES_FILE;
	if ((status = MetaCreateRecordBuffer(masterConHandle, 
										 pMasterContext->valuesRecBuffer, 
										 valueWinWid, 
										 baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarOpenAppend -- open a Context for Appending to a Recording's Variables
 *
 * This function initializes a Variables Descriptor for Appending to a Context's
 * Metadata Variables, and loads it from the program's files.
 *
 * The Play Context of the Master Context is initialized and the minimal play
 * buffer is allocated and deallocated
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *		descFileOffset		where to read Descriptors from Descriptors File
 *		descFileEnd			end of Descriptors File
 *		assignBufWid		Assignments in Record Assignments Buffer
 *		assignWinWid		Assignments in buffer for writing to file
 *		valueWinWid			bytes in buffer for writing to Values file
 *		initialPacketNum	packets in Recording, before Append
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully read in,
 *						failure status if not
 *		pDescEndOffset		-> offset following Context Descriptor,
 *							   or 0 if Variables flush data follows immediately
 *
 ******************************************************************************/

META_STATUS MetaVarOpenAppend	(META_CONTEXT			masterConHandle,
								 META_FILE_OFF			descFileOffset,
								 META_FILE_OFF			descFileEnd,
								 META_ASSIGNMENT		assignBufWid,
								 META_ASSIGNMENT		assignWinWid,
								 META_BUFFER_OFF		valueWinWid,
								 META_PACKET_NUM		initialPacketNum,
								 META_FILE_OFF		   *pDescEndOffset)
{
	META_STATUS				status;
	META_STATUS				tempStatus;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pAssignDesc;
	META_FILE_OFF			assignsBaseOffset;
	META_ASSIGNMENT			lastAssign;
	META_ASSIGNMENT			assignHandle;
	XI64					assignFileAppend;
	XI64					numAssigns64;
	META_HEX64				hex64Buffer;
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
			return(releaseContext(masterConHandle, status));
		}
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
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Open the Assignments and Values Record Buffers for appending, and set
	  their buffer numbers for the Context.
	 */
	pMasterContext->assignsRecBuffer	= pPlayContext->assignsPlayBuffer;
	if ((status = MetaOpenRecordBuffer(masterConHandle, 
									   pMasterContext->assignsRecBuffer, 
									   (pMasterContext->assignMsbLen * assignWinWid), 
									   &assignsBaseOffset, 
									   NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	pMasterContext->valuesRecBuffer	= pPlayContext->valuesPlayBuffer;
	if ((status = MetaOpenRecordBuffer(masterConHandle, 
									   pMasterContext->valuesRecBuffer, 
									   valueWinWid, 
									   NULL, 
									   NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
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
		return(releaseContext(masterConHandle, status));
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
				MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenAppend: firstAssign %u, Assignments base %s!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenAppend: Context %u has Descriptors Version %u!",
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
		status = MetaMemAlloc((assignBufWid * sizeof(*pMasterContext->aRecAssignBuffer)), (void **)(&pMasterContext->aRecAssignBuffer));
	}
	pMasterContext->recAssignBufLen = assignBufWid;

	/*
	  Remove any Assignments after the append point.
	 */
	if (status == META_SUCCESS)
	{
		status = trimAssignments(pMasterContext, pPlayContext, initialPacketNum);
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

	if (status != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	pMasterContext->recAssignsFlushed		= pMasterContext->numAssigns;
	pMasterContext->valRecWinWid			= valueWinWid;
	pMasterContext->appPacketOff			= initialPacketNum;

	/*
	  Truncate the Assignments and Values Record Buffers at the correct point.
	 */
	XI64SetLong(&assignFileAppend, 0, pMasterContext->assignMsbLen);
	XI64SetLong(&numAssigns64, 0, pMasterContext->numAssigns);
	XI64Mul(&assignFileAppend, &assignFileAppend, &numAssigns64);
	if ((status = MetaTruncateRecordBuffer(masterConHandle, 
										   pMasterContext->assignsRecBuffer, 
										   assignFileAppend)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaTruncateRecordBuffer(masterConHandle, 
										   pMasterContext->valuesRecBuffer, 
										   pMasterContext->valueBlockNext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Now read into the Record Assignments Buffer the latest Assignment and all
	  that follow it.
	 */
	lastAssign = pMasterContext->firstRecAssign;
	for (assignHandle = lastAssign;
		 assignHandle <= pMasterContext->numAssigns;
		 assignHandle++)
	{
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenAppend: Error accessing Assignment %u in Context %u!",
						  assignHandle,
						  masterConHandle);
			return(releaseContext(masterConHandle, META_FAIL_INTERNAL));
		}
		pMasterContext->firstRecAssign = META_MAX_ASSIGN;
		if ((status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		pMasterContext->firstRecAssign = lastAssign;
	}

	/*
	  Now that the Assignments file is open, rewrite any Variables' last
	  Assignments that have changed.
	 */
	for (pVarMstrDesc = pMasterContext->aVarMstrDesc;
		 pVarMstrDesc < &pMasterContext->aVarMstrDesc[pMasterContext->numVars];
		 pVarMstrDesc++)
	{
		lastAssign	= pVarMstrDesc->assignListHead.prev;
		if (lastAssign != META_NULL_HANDLE)
		{
			/*
			  If this Assignment belongs in the Record Assignments Buffer, copy
			  it to there.
			 */
			if ((pAssignDesc = getRecAssignPtr(pMasterContext, lastAssign)) != NULL)
			{
				*pAssignDesc = pVarMstrDesc->latestAssignDesc;
				/*
				  If this is the latest Assignment in the Context, set its
				  Context pointer.
				 */
				if (lastAssign == pMasterContext->firstRecAssign)
				{
					pAssignDesc->contextDLink.next	= META_NULL_HANDLE;
				}
			}
			/*
			  If this Assignment doesn't belong in the Record Assignments
			  Buffer, use the copy in the Variable Descriptor.
			 */
			else
			{
				pAssignDesc = &pVarMstrDesc->latestAssignDesc;
			}
			/*
			  If this wasn't the Variable's last Assignment before, make it so.
			  Then rewrite the Assignment, in case we've changed it.
			 */
			if (pAssignDesc->varDLink.next != META_NULL_HANDLE)
			{
				pAssignDesc->varDLink.next = META_NULL_HANDLE;
			}
			if ((status = writeAssignDesc(pMasterContext, lastAssign, pAssignDesc)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status));
			}
		}
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarOpenPlay -- open a Context for Playing Variables
 *
 * This function initializes a Variables Descriptor for Playing a Context's
 * Metadata Variables, and loads it from the program's files.
 *
 * INPUTS
 *		playConHandle		Play Context handle
 *		descFileOffset		where to read Descriptors from Descriptors File
 *		descFileEnd			end of Descriptors File
 *		assignWinWid		Assignments in buffer for reading from file
 *		valueWinWid			bytes in buffer for reading from Values file
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully read in,
 *						failure status if not
 *		pDescEndOffset		-> offset following Context Descriptor,
 *							   or 0 if Variables flush data follows immediately
 *
 ******************************************************************************/

META_STATUS MetaVarOpenPlay	(META_CONTEXT			playConHandle,
							 META_FILE_OFF			descFileOffset,
							 META_FILE_OFF			descFileEnd,
							 META_ASSIGNMENT		assignWinWid,
							 META_BUFFER_OFF		valueWinWid,
							 META_FILE_OFF		   *pDescEndOffset)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_FILE_OFF			assignsBaseOffset;
	META_FILE_OFF			valuesBaseOffset;
	META_BUFFER_OFF			playWinWid;
	XI64					playWinWid64;
	XLONG					tmpHigh;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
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
	  If the Context isn't already Recording, read in the Descriptor.
	 */
	if (pMasterContext->masterConHandle == META_NULL_HANDLE)
	{
		if ((status = readContext(playConHandle, 
								  pMasterContext, 
								  descFileOffset, 
								  descFileEnd, 
								  pDescEndOffset)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
		/*
		  Make it clear that no Assignments are in the Record Assignment Buffer.
		 */
		pMasterContext->firstRecAssign = META_MAX_ASSIGN;
	}

	/*
	  Initializing the play context
	 */
	if ((status = initPlayContext(playConHandle,
							      pMasterContext,
								  valueWinWid,
								  assignWinWid * RecAssignMsbLen,
								  pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  If no Values Play Window was specified, we won't be accessing Assignments
	  information.  To save time, don't bother opening the buffers.
	 */
	if (valueWinWid == 0)
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	if (valueWinWid < pMasterContext->valRecWinWid)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "P.Context %u Play Window width only %u, must be at least %u.",
					  playConHandle,
					  valueWinWid,
					  pMasterContext->valRecWinWid);
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT));
	}

	XI64SetLong(&pPlayContext->currentPacket, 0, 0);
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
		return(releaseContext(playConInfo.masterConHandle, status));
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenPlay: firstAssign %u, Assignments base %s!",
						  pMasterContext->firstAssign,
						  MetaUtlXi64ToHex(assignsBaseOffset, hex64Buffer));
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_ASSIGNMENT));
		}
	}
	XI64SetLong(&playWinWid64, 0, (pMasterContext->numAssigns * pMasterContext->assignMsbLen));
	XI64Sub(&playWinWid64, &playWinWid64, &assignsBaseOffset);
	XI64GetLong(&playWinWid64, &tmpHigh, &playWinWid);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenPlay: %u Assignments, base %s!",
					  pMasterContext->numAssigns,
					  MetaUtlXi64ToHex(assignsBaseOffset, hex64Buffer));
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_OUT_OF_FILE_RANGE));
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
		return(releaseContext(playConInfo.masterConHandle, status));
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
		return(releaseContext(playConInfo.masterConHandle, status));
	}
	XI64Sub(&playWinWid64, &pMasterContext->valueBlockNext, &valuesBaseOffset);
	XI64GetLong(&playWinWid64, &tmpHigh, &playWinWid);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenPlay: Values base %s, next %s!",
					  MetaUtlXi64ToHex(valuesBaseOffset, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_OUT_OF_FILE_RANGE));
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
		return(releaseContext(playConInfo.masterConHandle, status));
	}
	pPlayContext->currentValueStart	= valuesBaseOffset;
	pPlayContext->currentValueEnd	= playWinWid64;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarDivideRecord -- Divides a Recording's Index File in two
 *
 * This function is called when a Metadata Context open for recording is divided
 * in two, splitting off its beginning into a new Context.  The function splits
 * the Index File as required, setting up a new Content Index.
 *
 * The source's minimal play buffer is allocated and deallocated
 *
 * INPUTS
 *		srcMstrConHandle		currently recording Context
 *		dstMstrConHandle		new recording Context
 *		sourcePacket			position, within srcMstrConHandle, of the Divide
 *		descFileOffset			where to write data to the Descriptors File
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaVarDivideRecord	(META_CONTEXT			srcMstrConHandle,
								 META_CONTEXT			dstMstrConHandle,
								 META_PACKET_NUM		sourcePacket,
								 META_FILE_OFF			descFileOffset)
{
	META_STATUS					metaStatus;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pSrcMstrContext;
	VAR_MASTER_CONTEXT		   *pDstMstrContext;
	VAR_PLAY_CONTEXT		   *pSrcPlayContext;
	VAR_PLAY_CONTEXT		   *pDstPlayContext;
	XUCHAR						msbBuffer[500];
	XULONG						recAssignBufSize;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	MASTER_CONTEXT_INFO			srcMstrConInfo;
	MASTER_CONTEXT_INFO			dstMstrConInfo;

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
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarDivideRecord: Context %u has Descriptors Version %u!",
					  srcMstrConHandle,
					  pSrcMstrContext->descVersion);
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_DESCRIPTOR));
	}

	/*
	  Check that the Divide Point isn't before latest Cut Point.
	 */
	if (!XI64GE(&sourcePacket, &pSrcMstrContext->cutPointPacketNum))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarDivideRecord: Source start %s before Cut Point %s!",
					  MetaUtlXi64ToHex(sourcePacket, hex64Buffer),
					  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(srcMstrConHandle, META_FAIL_INVALID_PACKET_NUM));
	}

	/*
	  Get the Destination Context, returning failure on error.  Initialize it
	  from the Source Context, noting that it is *not* playing.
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
	  Allocate and copy the Context Arrays.
	 */
	if ((metaStatus = opMasterContextArrays(pDstMstrContext, OP_ALLOC)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	memcpy(pDstMstrContext->aGroupMstrLookup,	pSrcMstrContext->aGroupMstrLookup,	(pDstMstrContext->maxGroups	* sizeof(*pDstMstrContext->aGroupMstrLookup)));
	memcpy(pDstMstrContext->aVarMstrLookup,		pSrcMstrContext->aVarMstrLookup,	(pDstMstrContext->maxVars	* sizeof(*pDstMstrContext->aVarMstrLookup)));
	memcpy(pDstMstrContext->aVarMstrDesc,		pSrcMstrContext->aVarMstrDesc,		(pDstMstrContext->maxVars	* sizeof(*pDstMstrContext->aVarMstrDesc)));
	memcpy(pDstMstrContext->pNameBlock,			pSrcMstrContext->pNameBlock,		pDstMstrContext->nameBlockLen);

	/*
	  Allocate the Record Assignments Buffer.
	 */
	recAssignBufSize = pDstMstrContext->recAssignBufLen * sizeof(*pDstMstrContext->aRecAssignBuffer);
	if ((metaStatus = MetaMemAlloc(recAssignBufSize, (void **)(&pDstMstrContext->aRecAssignBuffer))) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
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
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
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
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if ((metaStatus = MetaUtlStructToMsb(pDstMstrContext,
										 contextFieldDescs,
										 msbBuffer,
										 sizeof(msbBuffer))) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarDivideRecord: Descriptor MSB error!");
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
	}
	if ((metaStatus = MetaWriteRecordBuffer(dstMstrConHandle, 
											META_DESC_FILE, 
											msbBuffer, 
											pDstMstrContext->contextMsbLen, 
											pDstMstrContext->contextMsbOff)) != META_SUCCESS)
	{
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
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
		return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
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

	return(releaseContext(dstMstrConHandle, releaseContext(srcMstrConHandle,metaStatus)));
}


/******************************************************************************
 *
 * MetaVarOpenConversion -- open a Context for Converting a Recording's Variables
 *
 * This function initializes a Variables Descriptor for Converting a Context's
 * Metadata Variables, and loads it from the program's files.
 *
 * The minimal play buffer is allocated
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *		descFileOffset		where to read Descriptors from Descriptors File
 *		descFileEnd			end of Descriptors File
 *		assignBufWid		Assignments in Record Assignments Buffer
 *		assignWinWid		Assignments in buffer for writing to file
 *		valueWinWid			bytes in buffer for writing to Values file
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully read in,
 *						failure status if not
 *		pDescEndOffset		-> offset following Context Descriptor,
 *							   or 0 if Variables flush data follows immediately
 *
 ******************************************************************************/

META_STATUS MetaVarOpenConversion	(META_CONTEXT			masterConHandle,
									 META_FILE_OFF			descFileOffset,
									 META_FILE_OFF			descFileEnd,
									 META_ASSIGNMENT		assignBufWid,
									 META_ASSIGNMENT		assignWinWid,
									 META_BUFFER_OFF		valueWinWid,
									 META_FILE_OFF		   *pDescEndOffset)
{
	META_STATUS					status;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	META_FILE_OFF				baseOffset;
	XI64						assignMsbLen64;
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
			return(releaseContext(masterConHandle, status));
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
		return(releaseContext(masterConHandle, status));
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
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaOpenPlayBuffer(pPlayContext->playConHandle, 
									 pPlayContext->valuesPlayBuffer, 
									 pPlayContext->valPlayWinWid, 
									 NULL, 
									 NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}


	/*
	  We shouldn't try to convert a recording with a different Decriptors
	  Version.
	 */
	if (pMasterContext->descVersion != DESCRIPTORS_VER)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarOpenConversion: Context %u has Descriptors Version %u!",
					  masterConHandle,
					  pMasterContext->descVersion);
		return(releaseContext(masterConHandle, META_FAIL_INVALID_DESCRIPTOR));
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
										 baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	/*
	  Create the Values Record Buffer for the Converted data, with a base of 0.
	 */
	XI64SetLong(&baseOffset, 0, 0);
	if ((status = MetaCreateRecordBuffer(masterConHandle, 
										 pMasterContext->valuesRecBuffer, 
										 valueWinWid, 
										 baseOffset)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  No Assignments are in the Record Assignment Buffer.
	 */
	pMasterContext->firstRecAssign = META_MAX_ASSIGN;

	pMasterContext->convertAssign = META_MAX_ASSIGN;
	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarCutRecordStart -- perform Review Buffer cut
 *
 * This function may be called, during a Record session, to cut the recording
 * as part of Review Buffer maintenance.
 *
 * INPUTS
 *		masterConHandle			Master Context handle
 *		packetNumber			point at which to cut
 *		cutFiles				True if we should Cut the Variables files,
 *								False to just update the Cut Point
 *
 * OUTPUTS
 *		returns				META_SUCCESS if a value is returned,
 *							failure status if not
 *
 ******************************************************************************/

META_STATUS MetaVarCutRecordStart	(META_CONTEXT			masterConHandle,
									 META_PACKET_NUM		packetNumber,
									 int					cutFiles)
{
	META_STATUS					status;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	MASTER_CONTEXT_INFO			masterConInfo;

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
	  Return error if the Cut Point is before the previous one.
	 */
	if (!XI64GE(&packetNumber, &pMasterContext->cutPointPacketNum))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaVarCutRecordStart: Cut Point %s, previous %s!",
					  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
					  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
		return(releaseContext(masterConHandle, META_FAIL_INVALID_PACKET_NUM));
	}

	/*
	  Set the new Cut Point.  If we don't have to Cut files, we're done.
	 */
	pMasterContext->cutPointPacketNum	= packetNumber;
	if (!cutFiles)
	{
		return(releaseContext(masterConHandle, META_SUCCESS));
	}

	/*
	  Update the Assignments, removing/copying any before the previous Cut
	  Point.
	 */
	if ((status = updAssignsBeforeCut(pPlayContext, pMasterContext, packetNumber)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  Flush and Cut the Values buffer, returning failure on error.
	 */
	if ((status = MetaFlushRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaCutBuffer(masterConHandle, pMasterContext->valuesRecBuffer, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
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
			return(releaseContext(masterConHandle, status));
	}
	if ((status = MetaCutBuffer(masterConHandle, pMasterContext->assignsRecBuffer, NULL)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	pMasterContext->firstAssign			= pMasterContext->firstPostCutAssign;
	pMasterContext->firstPostCutAssign	= pMasterContext->numAssigns + META_BASE_HANDLE;
	pMasterContext->oldstPostCutAssign	= META_NULL_HANDLE;

	/*
	  Now flush the Context Descriptor and associated arrays.
	 */
	if ((status = writeDescriptorsFile(pMasterContext)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarFlushRecord -- flush recording's Variables data
 *
 * This function is called periodically, during a Record session, to flush the
 * accumulated data to disk.  This is done by calling a series of functions,
 * each of which flushes certain data.
 *
 * INPUTS
 *		masterConHandle		Master Context handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if data successfully written,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaVarFlushRecord	(META_CONTEXT			masterConHandle)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.  Don't use function getMasterContext, because we assume that the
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
	if ((status = MetaFlushRecordBuffer(masterConHandle, pMasterContext->valuesRecBuffer)) != META_SUCCESS)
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


/******************************************************************************
 *
 * MetaVarCloseRecord -- close a Context for Recording Variables
 *
 * This function stops Recording a Context's Metadata Variables, closing the
 * Values Record Buffer and deallocating memory.
 *
 * Resetting the Play Context of the Master Context and deallocating its memory
 *
 * INPUTS
 *		masterConHandle		Master Context containing the Variables
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaVarCloseRecord	(META_CONTEXT			masterConHandle)
{
	META_STATUS					status;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO			masterConInfo;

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
	  Release the memory used for the Record Assignment Buffer.
	 */
	if ((tempStatus = MetaMemFree((void **)(&pMasterContext->aRecAssignBuffer)))	!= META_SUCCESS)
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

	return(releaseContext(masterConHandle, status));
}


/******************************************************************************
 *
 * MetaVarClosePlay -- close a Context for Playing Variables
 *
 * This function stops Playing a Context's Metadata Variables, closing the
 * Values Play Buffer and deallocating memory.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Variables
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully closed,
 *						failure status if not
 *
 ******************************************************************************/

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
	  Close the Play Buffers, if they were opened.
	 */
	if (pPlayContext->valPlayWinWid > 0)
	{
		if ((tempStatus = MetaClosePlayBuffer(playConHandle, pPlayContext->assignsPlayBuffer)) != META_SUCCESS)
		{
			status = tempStatus;
		}
		if ((tempStatus = MetaClosePlayBuffer(playConHandle, pPlayContext->valuesPlayBuffer)) != META_SUCCESS)
		{
			status = tempStatus;
		}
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

	return(releaseContext(playConInfo.masterConHandle, status));
}


/******************************************************************************
 *
 * MetaVarCloseConversion -- close a Context for Converting Variables
 *
 * This function stops Converting a Context's Metadata Variables, closing the
 * Values Record Buffer and deallocating memory.
 *
 * The minimal play buffer is deallocated
 *
 * INPUTS
 *		masterConHandle			Context containing the Variables
 *		conversionStatus		completion status of the Conversion
 *
 * OUTPUTS
 *		returns			META_SUCCESS if Context successfully closed,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaVarCloseConversion	(META_CONTEXT			masterConHandle,
									 META_STATUS			conversionStatus)
{
	META_STATUS					status;
	META_STATUS					tempStatus;
	VAR_MASTER_CONTEXT		   *pMasterContext;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	MASTER_CONTEXT_INFO		    masterConInfo;

	MetaUtlPrintf(moduleDebug, "MetaVarCloseConversion (con=%x): Completion status %u.",
				  masterConHandle,
				  conversionStatus);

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
	if ((tempStatus = MetaClosePlayBuffer(masterConHandle, pPlayContext->valuesPlayBuffer)) != META_SUCCESS)
	{
		status = tempStatus;
	}
	if ((tempStatus = MetaClosePlayBuffer(masterConHandle, pPlayContext->assignsPlayBuffer)) != META_SUCCESS)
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

	return(releaseContext(masterConHandle, status));
}


/******************************************************************************
 *
 * MetaDefineGroup -- defines a Meta Data Variable Group
 *
 * This function defines a Group in a Context, and returns its handle.  If the
 * Group already exists, its handle also is returned.  If the Group cannot be
 * defined, a Failure status is returned.
 *
 * INPUTS
 *		masterConHandle		Master Context
 *		groupName			the Group's name
 *		nameLength			length of the Group's name
 *		parentGroup			the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Group is defined,
 *						failure status if not
 *		pDefinedGroup		the defined Group's handle, if Success
 *
 ******************************************************************************/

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
			return(releaseContext(masterConHandle, META_FAIL_TOOMANY_GROUPS));
		default:
			return(releaseContext(masterConHandle, status));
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
				return(releaseContext(masterConHandle, META_FAIL_TOOMANY_GROUP_LEVELS));
			}
			if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, parentGroup, pMasterContext->numGroups)) == NULL)
			{
				return(releaseContext(masterConHandle, META_FAIL_INVALID_GROUP));
			}
			parentGroup = pMstrLookup->parentGroup;
		}
		pMasterContext->numGroups++;
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetGroupHandle -- get the handle of a Meta Data Variable Group
 *
 * This function returns the handle of a Group in a Context.  If the Group does
 * not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		groupName			the Group's name
 *		nameLength			length of the Group's name
 *		parentGroup			the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Group exists,
 *						failure status if not
 *		pGroupHandle		the Group's handle, if Success
 *
 ******************************************************************************/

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
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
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
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP));
		default:
			return(releaseContext(playConInfo.masterConHandle, status));
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaDefineVariable -- defines a Meta Data Variable
 *
 * This function defines a Variable in a Context, and returns its handle.  If
 * the Variable already exists, its handle also is returned.  If the Variable
 * cannot be defined, a Failure status is returned.
 *
 * INPUTS
 *		masterConHandle		Master Context
 *		variableName		the Variable's name
 *		nameLength			length of the Variable's name
 *		parentGroup			the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable is defined,
 *						failure status if not
 *		pDefinedVariable	the defined Variable's handle, if Success
 *
 ******************************************************************************/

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
			return(releaseContext(masterConHandle, META_FAIL_TOOMANY_VARIABLES));
		default:
			return(releaseContext(masterConHandle, status));
	}

	/*
	  If we had to define a new Variable, update the number of them and init the
	  new one's Descriptor.
	 */
	if (*pDefinedVariable > pMasterContext->numVars)
	{
		if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, ++pMasterContext->numVars)) == NULL)
		{
			return(releaseContext(masterConHandle, META_FAIL_INTERNAL));
		}
		pVarMstrDesc->assignListHead.next	= META_NULL_HANDLE;
		pVarMstrDesc->assignListHead.prev	= META_NULL_HANDLE;
		pVarMstrDesc->firstPostCutAssign	= META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetVariableHandle -- get the handle of a Meta Data Variable
 *
 * This function returns the handle of a Variable in a Context.  If the Variable does
 * not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableName		the Variable's name
 *		nameLength			length of the Variable's name
 *		parentGroup			the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pVariableHandle		the Variable's handle, if Success
 *
 ******************************************************************************/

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
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
		default:
			return(releaseContext(playConInfo.masterConHandle, status));
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetGroupParent -- get the handle of a Group's Parent
 *
 * This function returns the handle of the Parent Group of a Group.  If the
 * Group does not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		groupHandle			the Group's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Group exists,
 *						failure status if not
 *		pParentGroupHandle	the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 ******************************************************************************/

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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP));
	}

	*pParentGroupHandle = pMstrLookup->parentGroup;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetVariableParent -- get the handle of a Variable's Parent
 *
 * This function returns the handle of the Parent Group of a Variable.  If the
 * Group does not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableHandle		the Variable's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pParentGroupHandle	the Parent Group's handle,
 *							or META_NULL_HANDLE if there is no Parent Group
 *
 ******************************************************************************/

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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
	}

	*pParentGroupHandle = pMstrLookup->parentGroup;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetGroupName -- get the name of a Group
 *
 * This function returns the name of a Group.  If the Group does not exist,
 * or if the buffer is too short to hold the name, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		groupHandle			the Group's handle
 *		bufferLength		length of the buffer in which to return the name
 *		nameBuffer			-> buffer in which to return the name
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the name returned,
 *						failure status if not
 *		pNameLength			length of the name, if META_SUCCESS or
 *							META_FAIL_BUFFER_TOO_SHORT
 *
 ******************************************************************************/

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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aGroupMstrLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP));
	}

	*pNameLength = pMstrLookup->nameLength;
	if (pMstrLookup->nameLength == 0)
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	if (bufferLength < pMstrLookup->nameLength)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT));
	}

	memcpy(nameBuffer, (pMasterContext->pNameBlock+pMstrLookup->nameOff), pMstrLookup->nameLength);
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetVariableName -- get the name of a Variable
 *
 * This function returns the name of a Variable.  If the Variable does not exist,
 * or if the buffer is too short to hold the name, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableHandle		the Variable's handle
 *		bufferLength		length of the buffer in which to return the name
 *		nameBuffer			-> buffer in which to return the name
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the name returned,
 *						failure status if not
 *		pNameLength			length of the name, if META_SUCCESS or
 *							META_FAIL_BUFFER_TOO_SHORT
 *
 ******************************************************************************/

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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
	}

	*pNameLength = pMstrLookup->nameLength;
	if (pMstrLookup->nameLength == 0)
	{
		return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
	}

	if (bufferLength < pMstrLookup->nameLength)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT));
	}

	memcpy(nameBuffer, (pMasterContext->pNameBlock+pMstrLookup->nameOff), pMstrLookup->nameLength);
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaRegGroupAssignNotify -- register Group Assignment Notification
 *
 * This function registers a Notification Function to be called when there is a
 * change to any Variable in a specified Group.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		groupHandle			the Group's handle
 *		fnAssignNotify		the function to be called
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Group exists,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaRegGroupAssignNotify	(META_CONTEXT			playConHandle,
										 META_GROUP				groupHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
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

	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aGroupPlayLookup, groupHandle, pMasterContext->numGroups)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_GROUP));
	}

	pPlayLookup->fnAssignNotify = fnAssignNotify;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaRegVariableAssignNotify -- register Variable Assignment Notification
 *
 * This function registers a Notification Function to be called when there is a
 * change to a specified Variable.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableHandle		the Variable's handle
 *		fnAssignNotify		the function to be called
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaRegVariableAssignNotify	(META_CONTEXT			playConHandle,
										 META_VARIABLE			variableHandle,
										 META_FN_ASSIGN_NOTIFY	fnAssignNotify)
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

	if ((pPlayLookup = getPlayLookupEntry(pPlayContext->aVarPlayLookup, variableHandle, pMasterContext->numVars)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
	}

	pPlayLookup->fnAssignNotify = fnAssignNotify;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaAssignValueByTime -- assign a Value to a Meta Data Variable
 *
 * This function sets a Meta Data Variable, which must already have been defined
 * by a call to MetaDefineVariable, to a new Value.  The Assignment takes effect
 * at a specified time; this time is converted to a packet number, which is
 * stored with the Assginment.
 *
 * INPUTS
 *		masterConHandle		Master Context containing the Variable
 *		variableHandle		the Variable's handle
 *		assignTime			the time at which the Value is set
 *		pValue				the new Variable Value
 *		valueLength			the length of the Value
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Value was Assigned,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaAssignValueByTime	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_TIME				assignTime)
{
	META_STATUS				status;
	META_PACKET_NUM			packetNumber;

	if ((status = MetaIndexGetOffsetByMaster(masterConHandle, assignTime, &packetNumber)) != META_SUCCESS)
	{
		return(status);
	}

	return(MetaAssignValueByPacket(masterConHandle, variableHandle, valueLength, pValue, packetNumber));
}


/******************************************************************************
 *
 * MetaAssignValueByPacket -- assign a Value to a Meta Data Variable
 *
 * This function sets a Meta Data Variable, which must already have been defined
 * by a call to MetaDefineVariable, to a new Value.  The Value itself is a
 * string of 0 or more bytes.
 *
 * INPUTS
 *		masterConHandle		Master Context containing the Variable
 *		variableHandle		the Variable's handle
 *		assignPacket		the packet at which the Value is set, or negative or
 *							'Invalid Value' to the Current Recording Position
 *		pValue				the new Variable Value
 *		valueLength			the length of the Value
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Value was Assigned,
 *						failure status if not
 *
 ******************************************************************************/

META_STATUS MetaAssignValueByPacket	(META_CONTEXT			masterConHandle,
									 META_VARIABLE			variableHandle,
									 META_VALUE_LENGTH		valueLength,
									 const void			   *pValue,
									 META_PACKET_NUM		assignPacket)
{
	META_STATUS				status;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	META_PACKET_NUM			actualAssignPacket;
	XI64					invalid64;

	/*
	  If a negative packet number was specified, treat it as Invalid.
	 */
	if (XI64Negative(&assignPacket))
	{
		MetaUtlSetInvalidUI64(&assignPacket);
	}

	MetaUtlSetInvalidUI64(&invalid64);
	if (MetaUtlTestInvalidUI64(&assignPacket))
	{
		/*
		  Get the Packet Number of the last recorded index.  We must call
		  MetaIndexGetOffset *before* getMasterContext, since the former may acquire
		  the Context Semaphore.
		 */
		if ((status = MetaIndexGetOffsetByMaster(masterConHandle, invalid64, &actualAssignPacket)) != META_SUCCESS)
		{
			return(status);
		}
	}
	else
	{
		actualAssignPacket = assignPacket;
	}

	if ((status = getMasterContext(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Unless 'Invalid Value' was specified, convert packet number to offset from
	  start of original Recording.
	 */
	if (!MetaUtlTestInvalidUI64(&assignPacket))
	{
		XI64Add(&actualAssignPacket, &actualAssignPacket, &pMasterContext->appPacketOff);
	}

	/*
	  Create the Assignment.
	 */
	if ((status = createAssignment(pMasterContext, 
								   variableHandle, 
								   actualAssignPacket, 
								   valueLength)) != META_SUCCESS)
	{
		return(releaseContext(masterConHandle, status));
	}

	/*
	  If the Value has non-zero Length, write it into the buffer.
	 */
	if (valueLength > 0)
	{
		if ((status = MetaWriteRecordBuffer(masterConHandle, 
											pMasterContext->valuesRecBuffer, 
											pValue, 
											valueLength, 
											invalid64)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaConvertAssignGetNext -- Convert an Assignment and get the Next one
 *
 * This function ...
 *
 * INPUTS
 *		masterConHandle		Master Context
 *		convertedValueLen	the length of the converted value
 *		pConvertedValue		the converted value
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pNextAssignHandle	the Current Assignment's handle,
 *							or META_NULL_HANDLE if there is no Current Assignment
 *		pNextAssignPacket	the Current Assignment's packet,
 *							or InvalidUI64 if there is no Current Assignment
 *		pNextAssignVariable the Current Assignment's variable,
 *							or META_NULL_HANDLE if there is no Current Assignment
 *		pNextAssignGroup    the Current Assignment's group,
 *							or META_NULL_HANDLE if there is no Current Assignment
 *
 ******************************************************************************/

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
	XI64						zero64;
	MASTER_CONTEXT_INFO			masterConInfo;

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

	if (pMasterContext->convertAssign == META_MAX_ASSIGN)
	{
		pMasterContext->convertAssign = pMasterContext->firstAssign;
		XI64SetLong(&pMasterContext->nextConvertValue, 0, 0);
	}

	else
	{
		if ((status = getAssignDesc(pPlayContext, 
									pMasterContext, 
									pMasterContext->convertAssign, 
									&assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		if (convertedValueLen > 0)
		{
			if ((status = MetaWriteRecordBuffer(masterConHandle, 
												pMasterContext->valuesRecBuffer, 
												pConvertedValue, 
												convertedValueLen, 
												pMasterContext->nextConvertValue)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status));
			}
			assignDesc.valueLength = (INT_VALUE_LENGTH) convertedValueLen;
		}
		else
		{
				XI64SetLong(&valueEnd, 0, assignDesc.valueLength);
				XI64Add(&valueEnd, &valueEnd, &assignDesc.valueOff);
				XI64SetLong(&zero64, 0, 0);
			setWindowRange(pPlayContext,
						   pPlayContext->valuesPlayBuffer,
						   pPlayContext->valPlayWinWid,
							   assignDesc.valueOff,
							   valueEnd,
							   zero64,
							   0);
			if ((status = MetaCopyRecordBuffer(masterConHandle, 
											   masterConHandle, 
											   pPlayContext->valuesPlayBuffer, 
											   pMasterContext->valuesRecBuffer, 
											   assignDesc.valueLength, 
											   assignDesc.valueOff)) != META_SUCCESS)
			{
				return(releaseContext(masterConHandle, status));
			}
		}
		assignDesc.valueOff = pMasterContext->nextConvertValue;
		if ((status = writeAssignDesc(pMasterContext, pMasterContext->convertAssign, &assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		XI64SetLong(&valueEnd, 0, assignDesc.valueLength);
		XI64Add(&pMasterContext->nextConvertValue, &pMasterContext->nextConvertValue, &valueEnd);
		pMasterContext->convertAssign++;
	}

	if (pMasterContext->convertAssign <= pMasterContext->numAssigns)
	{
		*pNextAssignHandle = pMasterContext->convertAssign;
		if ((status = getAssignDesc(pPlayContext, 
									pMasterContext, 
									pMasterContext->convertAssign, 
									&assignDesc)) != META_SUCCESS)
		{
			return(releaseContext(masterConHandle, status));
		}
		*pNextAssignPacket = assignDesc.assignPacket;
		*pNextAssignVariable = assignDesc.variableHandle;
		if ((pMstrLookup = getMstrLookupEntry(pMasterContext->aVarMstrLookup, 
											  assignDesc.variableHandle, 
											  pMasterContext->numVars)) == NULL)
		{
			return(releaseContext(masterConHandle, META_FAIL_INVALID_VARIABLE));
		}
		*pNextAssignGroup = pMstrLookup->parentGroup;
	}
	else
	{
		*pNextAssignHandle		= META_NULL_HANDLE;
		MetaUtlSetInvalidUI64(pNextAssignPacket);
		*pNextAssignVariable	= META_NULL_HANDLE;
		*pNextAssignGroup		= META_NULL_HANDLE;
	}

	return(releaseContext(masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVariableCurrentAssign -- get a Variable's Current Assignment
 *
 * This function returns the handle of the Current Assignment of a Variable.  If
 * the Variable does not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		variableHandle		the Variable's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable exists,
 *						failure status if not
 *		pAssignHandle		the Current Assignment's handle,
 *							or META_NULL_HANDLE if there is no Current Assignment
 *
 ******************************************************************************/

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

	if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
	}

	*pAssignHandle = pVarPlayDesc->currentAssign;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVariableFirstAssign -- get a Variable's First Assignment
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

META_STATUS MetaVariableFirstAssign	(META_CONTEXT			playConHandle,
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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
	{
		return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_VARIABLE));
	}

	*pAssignHandle = pVarMstrDesc->assignListHead.next;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVariableNextAssign -- get the next Assignment for a Variable
 *
 * This function returns the handle of the next Assignment, following the one
 * specified, of the same Variable.  If the Assignment does not exist, a Failure
 * status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Assignment exists,
 *						failure status if not
 *		pAssignHandle		the next Assignment's handle,
 *							or META_NULL_HANDLE if there is no next Assignment
 *
 ******************************************************************************/

META_STATUS MetaVariableNextAssign	(META_CONTEXT			playConHandle,
									 META_ASSIGNMENT		assignHandle,
									 META_ASSIGNMENT	   *pNextAssignHandle)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pNextAssignHandle = assignDesc.varDLink.next;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaVariablePreviousAssign -- get the previous Assignment for a Variable
 *
 * This function returns the handle of the previous Assignment, before the one
 * specified, of the same Variable.  If the Assignment does not exist, a Failure
 * status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Assignment exists,
 *						failure status if not
 *		pAssignHandle		the previous Assignment's handle,
 *							or META_NULL_HANDLE if there is no previous Assignment
 *
 ******************************************************************************/

META_STATUS MetaVariablePreviousAssign	(META_CONTEXT			playConHandle,
										 META_ASSIGNMENT		assignHandle,
										 META_ASSIGNMENT	   *pPrevAssignHandle)
{
	META_STATUS				status;
	ASSIGNMENT_DESC			assignDesc;

	if ((status = getContextAssignDesc(playConHandle, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(status);
	}

	*pPrevAssignHandle = assignDesc.varDLink.prev;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaContextFirstAssign -- get a Context's First Assignment
 *
 * This function returns the handle of the First Assignment of a Context.  If
 * the Context does not exist, a Failure status is returned.
 *
 * INPUTS
 *		playConHandle	Play Context
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Context exists,
 *						failure status if not
 *		pAssignHandle		the First Assignment's handle,
 *							or META_NULL_HANDLE if there is no Assignment
 *
 ******************************************************************************/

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
	if ((status = getMasterContext(playConInfo.masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		return(status);
	}

	*pAssignHandle = pMasterContext->assignListHead.next;
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaContextNextAssign -- get the next Assignment
 *
 * This function returns the handle of the next Assignment, following the one
 * specified, in the Context.  If the Assignment does not exist, a Failure
 * status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Assignment exists,
 *						failure status if not
 *		pAssignHandle		the next Assignment's handle,
 *							or META_NULL_HANDLE if there is no next Assignment
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaContextPreviousAssign -- get the previous Assignment
 *
 * This function returns the handle of the previous Assignment, before the one
 * specified, in the Context.  If the Assignment does not exist, a Failure
 * status is returned.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Assignment exists,
 *						failure status if not
 *		pAssignHandle		the previous Assignment's handle,
 *							or META_NULL_HANDLE if there is no previous Assignment
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaGetAssignValue -- get the Value of an Assignment
 *
 * This function returns the Value assigned to a Meta Data Variable.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *		bufferLength		length of the buffer in which to return the Value
 *		nameBuffer			-> buffer in which to return the Value
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Value was returned,
 *						failure status if not
 *		pValueLength		the length of the Value, if META_SUCCESS or
 *							META_FAIL_BUFFER_TOO_SHORT
 *
 ******************************************************************************/

META_STATUS MetaGetAssignValue	(META_CONTEXT			playConHandle,
								 META_ASSIGNMENT		assignHandle,
								 META_VALUE_LENGTH		bufferLength,
								 void				   *valueBuffer,
								 META_VALUE_LENGTH	   *pValueLength)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	ASSIGNMENT_DESC			assignDesc;
	XI64					temp64;
	XI64					zero64;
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
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	if ((status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, &assignDesc)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	*pValueLength = assignDesc.valueLength;
	if (assignDesc.valueLength > 0)
	{
		if (bufferLength < assignDesc.valueLength)
		{
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_BUFFER_TOO_SHORT));
		}
		
		/*
		  If this is the Play Context of the Master context, just Window this Value.
		 */
		if (masterConInfo.playConHandle == playConHandle)
		{
			XI64SetLong(&temp64, 0, assignDesc.valueLength);
			XI64Add(&temp64, &temp64, &assignDesc.valueOff);
			XI64SetLong(&zero64, 0, 0);
			setWindowRange(pPlayContext,
						   pPlayContext->valuesPlayBuffer,
						   pPlayContext->valPlayWinWid,
						   assignDesc.valueOff,
						   temp64,
						   zero64, 0);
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
						   assignDesc.valueOff,
						   assignDesc.valueLength);
		}
		
		if ((status = MetaReadPlayBuffer(pPlayContext->playConHandle, 
										 pPlayContext->valuesPlayBuffer, 
										 valueBuffer, 
										 assignDesc.valueLength, 
										 assignDesc.valueOff)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
	}

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaGetAssignTime -- get the Time of an Assignment
 *
 * This function returns the Time of an Assignment to a Meta Data Variable.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Time was returned,
 *						failure status if not
 *		pAssignTime			the Time of the Assignment, if META_SUCCESS
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaGetAssignPacket -- get the Packet Number of an Assignment
 *
 * This function returns the Packet Number of an Assignment to a Meta Data
 * Variable.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Packet Number was returned,
 *						failure status if not
 *		pAssignPacket		the Packet Number of the Assignment, if META_SUCCESS
 *
 ******************************************************************************/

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

	*pAssignPacket = assignDesc.assignPacket;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaGetAssignVariable -- get the Variable of an Assignment
 *
 * This function returns the Variable of an Assignment.
 *
 * INPUTS
 *		playConHandle		Play Context containing the Assignment
 *		assignHandle		the Assignment's handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if the Variable was returned,
 *						failure status if not
 *		pVariableHandle		the Variable of the Assignment, if META_SUCCESS
 *
 ******************************************************************************/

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


/******************************************************************************
 *
 * MetaVarGetPlayPacket -- get the Context's Play Packet Number
 *
 * This function returns the packet number at the Metadata Current Position in
 * the specified Context.
 *
 * INPUTS
 *		playConHandle		Play Context
 *
 * OUTPUTS
 *		returns			Success if a Packet Number is returned, Failure if not
 *		pPacketNumber		the Play Packet Number, if Success
 *
 ******************************************************************************/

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

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, playConInfo.masterConHandle, &pPlayContext)) != META_SUCCESS)
	{
		return(status);
	}

	*pPacketNumber = pPlayContext->currentPacket;

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarSetPlayPacket -- set the Context's Play Packet Number
 *
 * This function sets the Meta Data Current Position to the Packet Number
 * specified.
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

META_STATUS MetaVarSetPlayPacket	(META_CONTEXT			playConHandle,
									 META_PACKET_NUM		packetNumber)
{

	return(setCurrentPosition(playConHandle, packetNumber));
}

/******************** LOCAL FUNCTIONS *****************************************/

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
	META_STATUS				status;
	XUCHAR					msbBuffer[500];
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	META_FILE_OFF			writeOffset;
	META_FILE_OFF			bufferWriteLen;

	/*
	  Convert the Context Descriptor to MSB format and rewrite it to the
	  Descriptors File Buffer,
	 */
	if ((status = MetaUtlStructToMsb(pMasterContext,
									 contextFieldDescs,
									 msbBuffer,
									 sizeof(msbBuffer))) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "writeDescriptorsFile: Context Descriptor MSB error!");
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "writeDescriptorsFile: Group Lookup MSB error!");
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "writeDescriptorsFile: Variable Lookup MSB error!");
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "writeDescriptorsFile: Variable Descriptor MSB error!");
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
	META_STATUS				status;
	XUCHAR					msbBuffer[400];
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	META_FILE_OFF			readOffset;
	META_FILE_OFF			readEnd;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext(con=%x): descFileOffset=%s, descFileEnd=%s!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Read length %u too small!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Read length %u, Descriptor MSB Head length %u!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Context Descriptor MSB error!");
		return(status);
	}
	if (pMasterContext->descVersion < MIN_DESC_VER)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Context %u has Descriptors Version %u!",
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Group Lookup MSB error!");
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Variable Lookup MSB error!");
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var readContext: Variable Descriptor MSB error!");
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
	META_STATUS		status;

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

	return(META_SUCCESS);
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
 *
 ******************************************************************************/

static META_STATUS trimAssignments	(VAR_MASTER_CONTEXT	   *pMasterContext,
									 VAR_PLAY_CONTEXT	   *pPlayContext,
									 META_PACKET_NUM		initialPacketNum)
{
	META_STATUS				status;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pAssignDesc;
	META_ASSIGNMENT			latestRetained;
	META_ASSIGNMENT			lastAssign;
	META_PACKET_NUM			latestAssignPacket;

	latestRetained				= META_BASE_HANDLE;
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

	MetaUtlPrintf(moduleDebug, "trimAssignments: %u Assignments, latest is %u.",
				  pMasterContext->numAssigns,
				  latestRetained);

	pMasterContext->firstRecAssign = latestRetained;

	return(META_SUCCESS);
}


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
 *		pDstMstrContext			the following are set for after the Divide
 *			numAssigns
 *			firstPostCutAssign
 *			oldstPostCutAssign
 *			valueBlockNext
 *			assignListHead.prev
 *			aVarMstrDesc				each Variable Descriptor has following set:
 *				assignListHead.prev		last (pre-Divide) Assignment, if any
 *				latestAssignDesc		last Assignment's Descriptor
 *
 ******************************************************************************/

static META_STATUS prepDestPreDivide	(VAR_PLAY_CONTEXT		   *pSrcPlayContext,
										 VAR_MASTER_CONTEXT		   *pSrcMstrContext,
										 VAR_MASTER_CONTEXT		   *pDstMstrContext)
{
	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pDstMstrVar;
	VAR_MASTER_DESC			   *pSrcMstrVar;
	ASSIGNMENT_DESC				assignDesc;
	META_PACKET_NUM				latestAssignPacket;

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
	if (pSrcMstrContext->firstPostCutAssign <= pSrcMstrContext->firstAssign)
	{
		pSrcMstrContext->firstPostCutAssign	= pSrcMstrContext->numAssigns + 1;
		pSrcMstrContext->oldstPostCutAssign	= META_NULL_HANDLE;
	}
	if (pDstMstrContext->firstPostCutAssign > pDstMstrContext->numAssigns)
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
					MetaUtlPrintf(moduleDebug, "prepDestPreDivide: Variable %u last Pre-Divide Assign %u.",
								  pDstMstrVar->latestAssignDesc.variableHandle,
								  pDstMstrVar->assignListHead.prev);
					break;
				}
				pDstMstrVar->assignListHead.prev = pDstMstrVar->latestAssignDesc.varDLink.prev;
			}
		}
		if (pDstMstrVar->assignListHead.prev == META_NULL_HANDLE)
		{
			MetaUtlPrintf(moduleDebug, "prepDestPreDivide: Variable has no Pre-Divide Assign.");
			pDstMstrVar->assignListHead.next = META_NULL_HANDLE;
		}
		pSrcMstrVar++;
	}

	/*
	  Now find the latest pre-Divide Assignment that precedes the Assignments
	  Divide Point.
	 */
	pDstMstrContext->assignListHead.prev	= META_NULL_HANDLE;
	XI64SetLong(&latestAssignPacket, 0, 0);
	for (pDstMstrVar = pDstMstrContext->aVarMstrDesc;
		 pDstMstrVar < &pDstMstrContext->aVarMstrDesc[pDstMstrContext->numVars];
		 pDstMstrVar++)
	{
		/*
		  If this Variable's Assignment is
			1)  before the Divide Point; and
			2)	for a later packet than the latest so far, or at the same packet
				and Assigned after;
		  this Variable's is now the latest so far.
		 */
		if ((pDstMstrVar->assignListHead.prev != META_NULL_HANDLE) &&
			(pDstMstrVar->assignListHead.prev <= pDstMstrContext->numAssigns) &&
			(!XI64GE(&latestAssignPacket, &pDstMstrVar->latestAssignDesc.assignPacket) ||
			 (XI64Equal(&latestAssignPacket, &pDstMstrVar->latestAssignDesc.assignPacket) &&
			  (pDstMstrContext->assignListHead.prev < pDstMstrVar->assignListHead.prev))))
		{
			pDstMstrContext->assignListHead.prev	= pDstMstrVar->assignListHead.prev;
			latestAssignPacket						= pDstMstrVar->latestAssignDesc.assignPacket;
		}
	}

	MetaUtlPrintf(moduleDebug, "prepDestPreDivide: Context %u has last pre-Divide %u, latest %u.",
				  pDstMstrContext->masterConHandle,
				  pDstMstrContext->numAssigns,
				  pDstMstrContext->assignListHead.prev);
	return(META_SUCCESS);
}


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
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;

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
		MetaUtlPrintf(moduleDebug, "findAssignsDivide(con=%x, pkt=%s): > latest Assignment %u's packet %s.",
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
		MetaUtlPrintf(moduleDebug, "findAssignsDivide(con=%x): first Assignment %u's packet %s >= latest Assignment %u's packet %s!",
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "findAssignsDivide(con=%x, pkt=%s): Partial result %s!",
						  pSrcMstrContext->masterConHandle,
						  MetaUtlXi64ToHex(pSrcMstrContext->cutPointPacketNum, hex64Buffer),
						  MetaUtlXi64ToHex(accum64, hex64Buffer2));
			return(META_FAIL_INTERNAL);
		}
		highAssign += lowAssign;
		MetaUtlPrintf(moduleDebug, "findAssignsDivide(con=%x, pkt=%s): target Assignment %u.",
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
				MetaUtlPrintf(META_MESSAGE_ERROR, "findAssignsDivide(con=%x, pkt=%s): Invalid Assignment at end!",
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
			MetaUtlPrintf(moduleDebug, "findAssignsDivide up:   Variable %u last Pre-Divide Assign %u.",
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
			MetaUtlPrintf(moduleDebug, "findAssignsDivide down: Variable %u last Pre-Divide Assign %u.",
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
	XI64						valueLength64;
	META_HEX64					hex64Buffer;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	VAR_PLAY_CONTEXT		   *pPlayContext;
	VAR_PLAY_DESC			   *pVarPlayDesc;	

	/*
	  If there are any pre-Divide Assignments before the Divide Point, get the
	  Source Context ready to add replacements.
	 */
	if (pDstMstrContext->assignListHead.prev != META_NULL_HANDLE)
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
				if ((assignHandle = getNewRecAssign(pSrcMstrContext, pDestAssign->assignPacket)) == META_NULL_HANDLE)
				{
					return(META_FAIL_INTERNAL);
				}
				MetaUtlPrintf(moduleDebug, "updAssignsPostDivide: Assignment %u replacing %u in Source Con %u.",
							  assignHandle,
							  pDstMstrVar->assignListHead.prev,
							  pSrcMstrContext->masterConHandle);
				if ((pNewAssign = getRecAssignPtr(pSrcMstrContext, assignHandle)) == NULL)
				{
					MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing Assignment %u in Context %u!",
								  assignHandle,
								  pSrcMstrContext->masterConHandle);
					return(META_FAIL_INTERNAL);
				}
				pNewAssign->assignPacket	= pDestAssign->assignPacket;
				pNewAssign->valueOff		= pSrcMstrContext->valueBlockNext;
				pNewAssign->valueLength		= pDestAssign->valueLength;
				if (pNewAssign->valueLength > 0)
				{
					if (pDstMstrVar->assignListHead.prev > pDstMstrContext->numAssigns)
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
								MetaUtlPrintf(moduleDebug, "updAssignsPostDivide: Src M.Con %u P. con %u Var %u new Current Assign %u.",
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
						MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Variable has 1 Assign %u, but firstPostCut %u!",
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
				MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing last pre-Divide Assignment %u in Context %u!",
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
	 */
	if (pDstMstrContext->assignListHead.prev == META_NULL_HANDLE)
	{
		pDstMstrContext->firstRecAssign = pDstMstrContext->numAssigns + META_BASE_HANDLE;
	}
	else
	{
		pDstMstrContext->firstRecAssign = pDstMstrContext->assignListHead.prev;
	}
	for (assignHandle = pDstMstrContext->firstRecAssign;
		 assignHandle <= pDstMstrContext->numAssigns;
		 assignHandle++)
	{
		if ((pDestAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing Assignment %u in Context %u!",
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
		pDstMstrContext->firstRecAssign = pDstMstrContext->assignListHead.prev;
		/*
		  If this is the last Assignment in the Destination Context, update its
		  link accordingly.
		 */
		if (assignHandle == pDstMstrContext->assignListHead.prev)
		{
			pDestAssign->contextDLink.next = META_NULL_HANDLE;
			if ((metaStatus = writeAssignDesc(pDstMstrContext, assignHandle, pDestAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
		}
	}
	pDstMstrContext->recAssignsFlushed = pDstMstrContext->numAssigns - 1;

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
			if (!XI64GE(&lastCopyAssignPacket, &pDestAssign->assignPacket) ||
				(XI64Equal(&lastCopyAssignPacket, &pDestAssign->assignPacket) &&
				(pDstMstrVar->assignListHead.next > lastCopyAssign)))
			{
				lastCopyAssign			= pDstMstrVar->assignListHead.next;
				lastCopyAssignPacket	= pDestAssign->assignPacket;
				oldestKeptAssign		= pDestAssign->contextDLink.next;
			}
		}
		if ((pDstMstrVar->assignListHead.prev >= pSrcMstrContext->firstAssign) &&
			(pDstMstrVar->assignListHead.prev != pDstMstrVar->assignListHead.next))
		{
			/*
			  This Variable's last pre-Divide Assignment is beyond the end of
			  the Destination Context, and it's not the Variable's first
			  Assignment.  Copy it to a new Assignment now.
			 */
			pDestAssign = &pDstMstrVar->latestAssignDesc;
			if ((assignHandle = getNewRecAssign(pDstMstrContext, pDestAssign->assignPacket)) == META_NULL_HANDLE)
			{
				return(META_FAIL_INTERNAL);
			}
			MetaUtlPrintf(moduleDebug, "updAssignsPostDivide: Assignment %u replacing %u in Destination Context %u.",
						  assignHandle,
						  pDstMstrVar->assignListHead.prev,
						  pDstMstrContext->masterConHandle);
			if ((pNewAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
			{
				MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing Assignment %u in Destination Context %u!",
							  assignHandle,
							  pDstMstrContext->masterConHandle);
				return(META_FAIL_INTERNAL);
			}
			pNewAssign->assignPacket	= pDestAssign->assignPacket;
			pNewAssign->valueOff		= pDstMstrContext->valueBlockNext;
			pNewAssign->valueLength		= pDestAssign->valueLength;
			if (pNewAssign->valueLength > 0)
			{
				if ((metaStatus = MetaCopyRecordBuffer(pSrcMstrContext->masterConHandle, 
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
			pNewAssign->varDLink.prev	= pDestAssign->varDLink.prev;
			/*
			  Set this Assignment to be the Variable's last in the Destination
			  Context.
			 */
			pNewAssign->varDLink.next		= META_NULL_HANDLE;
			pDstMstrVar->assignListHead.prev	= assignHandle;
			pDstMstrVar->latestAssignDesc		= *pNewAssign;
			/*
			  Write out the new Destination Assignment.
			 */
			if ((metaStatus = writeAssignDesc(pDstMstrContext, assignHandle, pNewAssign)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			/*
			  If there is a preceding Assignment to this Variable in the
			  Destination Context, adjust its forewards link.  Update it in the
			  Record Assignments Buffer, if it's there.
			 */
			nextAssign = pNewAssign->varDLink.prev;
			if ((nextAssign != META_NULL_HANDLE) &&
				(nextAssign < pSrcMstrContext->firstAssign))
			{
				if ((pNextAssign = getRecAssignPtr(pDstMstrContext, nextAssign)) == NULL)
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
				pNextAssign->varDLink.next = assignHandle;
				if ((metaStatus = writeAssignDesc(pDstMstrContext, nextAssign, pNextAssign)) != META_SUCCESS)
				{
					return(metaStatus);
				}
			}
		}
	}
	MetaUtlPrintf(moduleDebug, "updAssignsPostDivide: oldestKept %u following pkt %s in Dest Context %u.",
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
		if ((assignHandle = getNewRecAssign(pDstMstrContext, pDestAssign->assignPacket)) == META_NULL_HANDLE)
		{
			return(META_FAIL_INTERNAL);
		}
		MetaUtlPrintf(moduleDebug, "updAssignsPostDivide: Assignment %u replacing %u in Destination Context %u.",
					  assignHandle,
					  lastCopyAssign,
					  pDstMstrContext->masterConHandle);
		if ((pNewAssign = getRecAssignPtr(pDstMstrContext, assignHandle)) == NULL)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing Assignment %u in Destination Context %u!",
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
		  Write out the new Destination Assignment, and point to the next.
		 */
		if ((metaStatus = writeAssignDesc(pDstMstrContext, assignHandle, pNewAssign)) != META_SUCCESS)
		{
			return(metaStatus);
		}
		lastCopyAssign = pDestAssign->contextDLink.next;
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
				MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsPostDivide: Error accessing last pre-Divide Assignment %u in Context %u!",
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

	status = getAssignDesc(pPlayContext, pMasterContext, assignHandle, pAssignDesc);

	return(releaseContext(playConInfo.masterConHandle, status));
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
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
	PLAY_CONTEXT_INFO	    playConInfo;


	/*
	  Get the Play Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetPlayContextInfo(playConHandle, &playConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/* 
	  no need to update variables for client (or invalid) playbacks 
	*/
	if (playConInfo.playType == META_PLAYBACK_CLIENT)
	{
		return(META_SUCCESS);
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

	pPlayContext->firstChanged = META_NULL_HANDLE;
	if (XI64GE(&packetNumber, &pPlayContext->currentPacket))
	{
		/*
		  Update the Current Packet Number and move the Current Position forward
		  accordingly.
		 */
		pPlayContext->currentPacket = packetNumber;
		moveCurrentForward(pPlayContext, pMasterContext);
	}
	else
	{
		/*
		  Return error if the position is before the current Cut Point.
		 */
		if (!XI64GE(&packetNumber, &pMasterContext->cutPointPacketNum))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "setCurrentPosition: Packet %s; Cut Point %s!",
						  MetaUtlXi64ToHex(packetNumber, hex64Buffer),
						  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer2));
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INVALID_PACKET_NUM));
		}
		/*
		  Update the Current Packet Number and move the Current Position backward
		  accordingly.
		 */
		pPlayContext->currentPacket = packetNumber;
		moveCurrentBackward(pPlayContext, pMasterContext);
	}

	/*
	  If there are any changed Current Assignments, make sure that their Values
	  are within the Playback Window.
	 */
	if (pPlayContext->firstChanged != META_NULL_HANDLE)
	{
		windowCurrentRange(pPlayContext, pMasterContext);
	}

	/*
	  Call the notification functions for each Variable in the Changed list.
	 */
	while (pPlayContext->firstChanged != META_NULL_HANDLE)
	{
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, pPlayContext->firstChanged)) == NULL)
		{
			return(releaseContext(playConInfo.masterConHandle, META_FAIL_INTERNAL));
		}
		if ((status = notifyChangedAssign(pPlayContext, 
										  pMasterContext, 
										  pPlayContext->firstChanged, 
										  pVarPlayDesc)) != META_SUCCESS)
		{
			return(releaseContext(playConInfo.masterConHandle, status));
		}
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

	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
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
	META_STATUS				status;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	ASSIGNMENT_DESC			assignDesc;

	while (pPlayContext->currentPos.next != META_NULL_HANDLE)
	{
		/*
		  Get the next Assignment.  On error, or if it's after the new Current
		  Position, break out of the loop.
		 */
		if ((status = getAssignDesc(pPlayContext, 
									pMasterContext, 
									pPlayContext->currentPos.next, 
									&assignDesc)) != META_SUCCESS)
		{
			return(status);
		}
		if (XI64GR(&assignDesc.assignPacket, &pPlayContext->currentPacket))
		{
			break;
		}
		/*
		  This Assignment is before the new Current Position, so make it the
		  Variable's Current Assignment.
		 */
		if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, assignDesc.variableHandle)) == NULL)
		{
			return(META_FAIL_INTERNAL);
		}
		pVarPlayDesc->currentAssign = pPlayContext->currentPos.next;
		/*
		  Add the Variable to the Changed list, if it isn't already on it.
		 */
		if (pVarPlayDesc->nextChanged == META_NULL_HANDLE)
		{
			MetaUtlPrintf(moduleDebug, "moveCurrentForward (con=%x): Variable %u added to Changed List.",
						  pPlayContext->playConHandle,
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
			pPlayContext->firstChanged = assignDesc.variableHandle;
		}
		/*
		  Advance the Current Position and continue.
		 */
		pPlayContext->currentPos.prev = pPlayContext->currentPos.next;
		pPlayContext->currentPos.next = assignDesc.contextDLink.next;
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
	META_STATUS				status;
	VAR_PLAY_DESC		   *pVarPlayDesc;
	ASSIGNMENT_DESC			assignDesc;

	while (pPlayContext->currentPos.prev != META_NULL_HANDLE)
	{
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
		/*
		  Add the Variable to the Changed list, if it isn't already on it.
		 */
		if (pVarPlayDesc->nextChanged == META_NULL_HANDLE)
		{
			MetaUtlPrintf(moduleDebug, "moveCurrentBackward: Variable %u added to Changed List.",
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
		pPlayContext->currentPos.prev = assignDesc.contextDLink.prev;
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
	XI64					zero64;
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
	XI64SetLong(&zero64, 0, 0);
	setWindowRange(pPlayContext,
				   pPlayContext->assignsPlayBuffer,
				   pPlayContext->assignPlayWinWid,
				   pPlayContext->currentAssignStart,
				   pPlayContext->currentAssignEnd,
				   zero64,
				   0);
	setWindowRange(pPlayContext,
				   pPlayContext->valuesPlayBuffer,
				   pPlayContext->valPlayWinWid,
				   pPlayContext->currentValueStart,
				   pPlayContext->currentValueEnd,
				   zero64,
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
	VAR_GROUP_MSTR_LOOKUP  *pMstrLookup;
	VAR_GROUP_PLAY_LOOKUP  *pPlayLookup;
	META_GROUP_LEVEL		groupLevel;
	META_GROUP				parentGroup;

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

	/*
	  If this Variable has a notification function, call it.
	 */
	if (pPlayLookup->fnAssignNotify)
	{
		(*pPlayLookup->fnAssignNotify) (pPlayContext->playConHandle, 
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
		if (pPlayLookup->fnAssignNotify)
		{
			(*pPlayLookup->fnAssignNotify) (pPlayContext->playConHandle, 
											variableHandle, 
											pVarPlayDesc->currentAssign);
		}
	}

	return(META_SUCCESS);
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
		    memcmp(name, (pMasterContext->pNameBlock+pMstrLookupEntry->nameOff), nameLength)))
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
		pPlayLookupEntry->fnAssignNotify	 = NULL;
		pMstrLookupEntry->nameOff			 = pMasterContext->nameBlockNext;
		pMstrLookupEntry->nameLength		 = (INT_NAME_LENGTH) nameLength;
		pMasterContext->nameBlockNext		+= pMstrLookupEntry->nameLength;
		memcpy((pMasterContext->pNameBlock + pMstrLookupEntry->nameOff), name, nameLength);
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
					MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable %u first Post-Cut %u before Cut Point.",
								  pAssignDesc->variableHandle,
								  assignHandle);
				}
				else
				{
					if (pAssignDesc->varDLink.prev != META_NULL_HANDLE)
					{
						assignHandle = pAssignDesc->varDLink.prev;
						MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable %u Assignment %u last before Cut Point.",
									  pAssignDesc->variableHandle,
									  assignHandle);
					}
					else
					{
						MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable %u first Assignment %u after Cut Point.",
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
				MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable last Assignment %u before Cut Point.",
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
				if ((assignHandle = getNewRecAssign(pMasterContext, assignDesc.assignPacket)) == META_NULL_HANDLE)
				{
					return(META_FAIL_INTERNAL);
				}
				MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable %u new first Assignment %u.",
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
					MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsBeforeCut: Error accessing Assignment %u in Context %u!",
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
					MetaUtlPrintf(moduleDebug, "updAssignsBeforeCut: Variable %u new Current Assignment %u.",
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "updAssignsBeforeCut: Error accessing Assignment %u in Context %u!",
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
 *		valueLength				the length of the Value
 *
 * OUTPUTS
 *		returns				META_SUCCESS if Assignment created,
 *							failure status if not
 *		Assignment Descriptor	*all* fields set
 *		pVarMstrDesc				fields updated as required
 *
 ******************************************************************************/

static META_STATUS createAssignment	(VAR_MASTER_CONTEXT		   *pMasterContext,
									 META_VARIABLE				variableHandle,
									 META_PACKET_NUM			assignPacket,
									 META_VALUE_LENGTH			valueLength)
{
	META_STATUS					metaStatus;
	VAR_MASTER_DESC			   *pVarMstrDesc;
	VAR_PLAY_DESC			   *pVarPlayDesc;
	ASSIGNMENT_DESC			   *pAssignDesc;
	META_ASSIGNMENT				assignHandle;
	META_ASSIGNMENT				varPrevAssign;
	META_FILE_OFF				valueLength64;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_CONTEXT_OFF			contextOff;
	META_CONTEXT				playConHandle;
	VAR_PLAY_CONTEXT		   *pPlayContext;

	/*
	  Make sure that the Value isn't longer than maximum.
	 */
	if (valueLength >= pMasterContext->valRecWinWid)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "createAssignment (con=%x): Value length %u >= Context max %u!",
					  pMasterContext->masterConHandle,
					  valueLength,
					  pMasterContext->valRecWinWid);
		return(META_FAIL_DATA_TOO_LONG);
	}

	/*
	  Get the Master Variable's descriptor, or return failure if invalid handle.
	 */
	if ((pVarMstrDesc = getVarMasterDesc(pMasterContext, variableHandle)) == NULL)
	{
		return(META_FAIL_INVALID_VARIABLE);
	}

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
			MetaUtlPrintf(moduleDebug, "createAssignment (con=%x): Assign's prev %u for Var %u not in Buffer.",
						  pMasterContext->masterConHandle,
						  varPrevAssign,
						  variableHandle);
			pAssignDesc = &pVarMstrDesc->latestAssignDesc;
		}
		if (XI64GE(&pAssignDesc->assignPacket, &assignPacket))
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "createAssignment (con=%x): Var %u packet %s; prev %s!",
						  pMasterContext->masterConHandle,
						  variableHandle,
						  MetaUtlXi64ToHex(assignPacket, hex64Buffer),
						  MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer2));
			return(META_FAIL_INVALID_PACKET_NUM);
		}
	}

	/*
	  Get the new Assignment's Handle.
	 */
	if ((assignHandle = getNewRecAssign(pMasterContext, assignPacket)) == META_NULL_HANDLE)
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
		  Update the preceding Assignment and rewrite it.
		 */
		if ((pAssignDesc = getRecAssignPtr(pMasterContext, varPrevAssign)) == NULL)
		{
			MetaUtlPrintf(moduleDebug, "createAssignment (con=%x): Assign's prev %u for Var %u not in Buffer.",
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

	/*
	  Get the new Assignment Descriptor, set its fields, and write it out.
	 */
	if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) == NULL)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "createAssignment (con=%x): Error accessing Assignment %u!",
					  pMasterContext->masterConHandle,
					  assignHandle);
		return(META_FAIL_INTERNAL);
	}
	pAssignDesc->assignPacket		= assignPacket;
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

	/*
	  If the Context's preceding Assignment was made before the cut, make this
	  one the first that must be kept after the next cut.
	 */
	if ((pAssignDesc->contextDLink.prev < pMasterContext->firstPostCutAssign) ||
		(pMasterContext->oldstPostCutAssign == META_NULL_HANDLE))
	{
		pMasterContext->oldstPostCutAssign = assignHandle;
		MetaUtlPrintf(moduleDebug, "createAssignment (con=%x): Assignment %u is Context nextCutKeep.",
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
		MetaUtlPrintf(moduleDebug, "createAssignment (con=%x): Assignment %u is Var %u firstPostCut.",
					  pMasterContext->masterConHandle,
					  assignHandle,
					  variableHandle);
	}

	/*
	  If we're playing this Context, then adjust the Current Position as needed.
	 */
	contextOff = 0;
	metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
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
				if ((pVarPlayDesc = getVarPlayDesc(pPlayContext, pMasterContext, variableHandle)) == NULL)
				{
					return(META_FAIL_INVALID_VARIABLE);
				}
		/*
		  If this Assignment's Packet Number is before that of the Current
		  Packet, then make it the Current Assignment, also calling its
		  notification function(s).
		 */
				if (XI64GE(&pPlayContext->currentPacket, &assignPacket))
		{
					MetaUtlPrintf(moduleDebug, "createAssignment (con=%x): Assignment %u for Variable %u is new Current.",
								  pMasterContext->masterConHandle,
						  assignHandle,
						  variableHandle);
					pVarPlayDesc->currentAssign	= assignHandle;
					notifyChangedAssign(pPlayContext, pMasterContext, variableHandle, pVarPlayDesc);
		}
		/*
		  If this Assignment's Packet Number is after the Current Packet Number,
		  and the Current Position is immediately after it, then put the Current
		  Position *before* it.
		 */
				else if (pPlayContext->currentPos.next == pAssignDesc->contextDLink.next)
		{
					pPlayContext->currentPos.next = assignHandle;
		}
			}
		}
		contextOff++;
		metaStatus = MetaUtlGetNextPlayContext(pMasterContext->masterConHandle, &contextOff, &playConHandle);
	}

	return(META_SUCCESS);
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

static META_ASSIGNMENT getNewRecAssign	(VAR_MASTER_CONTEXT	   *pMasterContext,
										 META_PACKET_NUM		assignPacket)
{
	META_STATUS				status;
	VAR_MASTER_DESC		   *pVarMstrDesc;
	ASSIGNMENT_DESC		   *pAssignDesc;
	ASSIGNMENT_DESC		   *pNextAssign;
	ASSIGNMENT_DESC		   *pPrevAssign;
	ASSIGNMENT_DLINK	   *pPrevDLink;
	ASSIGNMENT_DLINK	   *pNextDLink;
	META_ASSIGNMENT			newAssign;
	META_HEX64				hex64Buffer;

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
			MetaUtlPrintf(META_MESSAGE_ERROR, "getNewRecAssign: Error accessing First Record Assignment %u in Context %u!",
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
			MetaUtlPrintf(moduleDebug, "getNewRecAssign: Copying Assignment %u to Variable %u's Latest.",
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "getNewRecAssign: New Assignment %u, at packet %s, before Assignment %u not in buffer!",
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "getNewRecAssign: Error getting new Assignment %u  in Context %u!",
					  newAssign,
					  pMasterContext->masterConHandle);
		return(META_NULL_HANDLE);
	}

	pAssignDesc->contextDLink.prev	= pNextDLink->prev;
	pAssignDesc->contextDLink.next	= pPrevDLink->next;
	pPrevDLink->next				= newAssign;
	pNextDLink->prev				= newAssign;
	if (pAssignDesc->contextDLink.prev != META_NULL_HANDLE)
	{
		if ((status = writeAssignDesc(pMasterContext, pAssignDesc->contextDLink.prev, pPrevAssign)) != META_SUCCESS)
		{
			return(META_NULL_HANDLE);
		}
	}
	if (pAssignDesc->contextDLink.next != META_NULL_HANDLE)
	{
		if ((status = writeAssignDesc(pMasterContext, pAssignDesc->contextDLink.next, pNextAssign)) != META_SUCCESS)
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
	META_STATUS				status;

	/*
	  Flush the Assignments buffer.
	 */
	if ((status = MetaFlushRecordBuffer(pMasterContext->masterConHandle, 
										pMasterContext->assignsRecBuffer)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  If there have been no new Assignments since the last flush, just return.
	 */
	if (pMasterContext->recAssignsFlushed >= pMasterContext->numAssigns)
	{
		MetaUtlPrintf(moduleDebug, "flushRecAssignments: No new Assignments.");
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "writeAssignDesc: Assignment Descriptor MSB error!");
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
	META_STATUS				status;
	XUCHAR					msbBuffer[100];
	ASSIGNMENT_DESC		   *pRecAssignDesc;
	META_FILE_OFF			fileOffset;
	XI64					temp64;
	XI64					zero64;
	XI64					assignMsbLen64;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(pMasterContext->masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	/*
	  Check for assignHandle beyond the end of this Context's Assignments.
	 */
	if ((assignHandle - META_BASE_HANDLE) >= pMasterContext->numAssigns)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var getAssignDesc: Assignment %u, total %u!",
					  assignHandle,
					  pMasterContext->numAssigns);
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
		  of the Master Context, just Window this Assignment.
		 */
		if (   (pPlayContext->firstChanged != META_NULL_HANDLE)
			|| (masterConInfo.playConHandle == pPlayContext->playConHandle))
		{
			XI64Add(&temp64, &fileOffset, &assignMsbLen64);
			XI64SetLong(&zero64, 0, 0);
			setWindowRange(pPlayContext,
						   pPlayContext->assignsPlayBuffer,
						   pPlayContext->assignPlayWinWid,
						   fileOffset,
						   temp64, /* fileOffset + pMasterContext->assignMsbLen, */
						   zero64,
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
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var getAssignDesc: Assignment MSB error!");
			return(status);
		}
	}

	return(META_SUCCESS);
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
	META_ASSIGNMENT		assignOffset;

	/*
	  Check whether this Assignment is in the Record Assignment Buffer.
	 */
	if (assignHandle < pMasterContext->firstRecAssign)
	{
		return(NULL);
	}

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
	META_VARIABLE		variableOffset;

	variableOffset = variableHandle - META_BASE_HANDLE;
	if (variableOffset >= pMasterContext->numVars)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var getVarMasterDesc: Invalid Variable %u!",
					  variableHandle);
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
	META_VARIABLE		variableOffset;

	variableOffset = variableHandle - META_BASE_HANDLE;
	if (variableOffset >= pMasterContext->numVars)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var getVarMasterDesc: Invalid Variable %u!",
					  variableHandle);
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
	XI64				temp64;
	XI64				bufferWidth64;
	XI64				optionalLength64;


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

	return(MetaWindowPlayBuffer(pPlayContext->playConHandle, contextBuffer, rangeStart, rangeEnd));
}


/******************************************************************************
 *
 * getMasterContext -- get pointer to a Master Context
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

static META_STATUS getMasterContext	(META_CONTEXT				masterConHandle,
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
		 */
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_var releaseContext: statusSoFar %u!",
					  statusSoFar);
		return(statusSoFar);
	}
	else
	{
		return(status);
	}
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
	META_STATUS				status;
	XULONG					groupMstrLookupArrayLen;
	XULONG					varMstrLookupArrayLen;
	XULONG					varMstrDescArrayLen;

	/*
	  Compute the size, in bytes, of each type of array.
	 */
	groupMstrLookupArrayLen	= pMasterContext->maxGroups	* sizeof(*pMasterContext->aGroupMstrLookup);
	varMstrLookupArrayLen	= pMasterContext->maxVars	* sizeof(*pMasterContext->aVarMstrLookup);
	varMstrDescArrayLen		= pMasterContext->maxVars	* sizeof(*pMasterContext->aVarMstrDesc);

	switch (op)
	{
	case OP_ALLOC:
		/*
		  Allocate memory for all of the arrays, initializing the contents to 0.
		  Return success if all allocations succeeded.
		 */
		if ((status = MetaMemAlloc(groupMstrLookupArrayLen,	(void **)(&pMasterContext->aGroupMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aGroupMstrLookup, 0, groupMstrLookupArrayLen);
		if ((status = MetaMemAlloc(varMstrLookupArrayLen,	(void **)(&pMasterContext->aVarMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aVarMstrLookup, 0, varMstrLookupArrayLen);
		if ((status = MetaMemAlloc(varMstrDescArrayLen,	(void **)(&pMasterContext->aVarMstrDesc))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->aVarMstrDesc, 0, varMstrDescArrayLen);
		if ((status = MetaMemAlloc(pMasterContext->nameBlockLen, (void **)(&pMasterContext->pNameBlock))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pMasterContext->pNameBlock, 0, pMasterContext->nameBlockLen);
		return(META_SUCCESS);

	case OP_DEALLOC:
		/*
		  Deallocate memory for all of the arrays, returning success.  Also
		  clear the number of entries in each array, to avoid possible confusion
		  in MetaVarContextStat.
		 */
		if ((status = MetaMemFree((void **)(&pMasterContext->aGroupMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaMemFree((void **)(&pMasterContext->aVarMstrLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaMemFree((void **)(&pMasterContext->aVarMstrDesc))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaMemFree((void **)(&pMasterContext->pNameBlock))) != META_SUCCESS)
		{
			return(status);
		}
		pMasterContext->numGroups		= 0;
		pMasterContext->numVars			= 0;
		pMasterContext->nameBlockLen	= 0;
		return(META_SUCCESS);

	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "Invalid Master Context Array Operation %u!",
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
	META_STATUS				status;
	XULONG					groupPlayLookupArrayLen;
	XULONG					varPlayLookupArrayLen;
	XULONG					varPlayDescArrayLen;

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
		if ((status = MetaMemAlloc(groupPlayLookupArrayLen,	(void **)(&pPlayContext->aGroupPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aGroupPlayLookup, 0, groupPlayLookupArrayLen);
		if ((status = MetaMemAlloc(varPlayLookupArrayLen,	(void **)(&pPlayContext->aVarPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aVarPlayLookup, 0, varPlayLookupArrayLen);
		if ((status = MetaMemAlloc(varPlayDescArrayLen,	(void **)(&pPlayContext->aVarPlayDesc))) != META_SUCCESS)
		{
			return(status);
		}
		memset(pPlayContext->aVarPlayDesc, 0, varPlayDescArrayLen);
		return(META_SUCCESS);

	case OP_DEALLOC:
		/*
		  Deallocate memory for all of the arrays, returning success.
		 */
		if ((status = MetaMemFree((void **)(&pPlayContext->aGroupPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaMemFree((void **)(&pPlayContext->aVarPlayLookup))) != META_SUCCESS)
		{
			return(status);
		}
		if ((status = MetaMemFree((void **)(&pPlayContext->aVarPlayDesc))) != META_SUCCESS)
		{
			return(status);
		}
		return(META_SUCCESS);

	default:
		MetaUtlPrintf(META_MESSAGE_ERROR, "Invalid Play Context Array Operation %u!",
					  op);
		return(META_FAIL_INTERNAL);
	}
}

/******************** TEST FUNCTIONS ******************************************/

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

void printAssign	(META_ASSIGNMENT			assignHandle,
					 ASSIGNMENT_DESC		   *pAssignDesc)
{
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;

	/*
	  The format string below includes extra spaces within the fields,
	  so that its width matches that of the output string.
	 */
	MetaUtlPrintf(moduleDebug,     "%  06u  %        s  %        s  %02u  %06u:%  06u  %  06u:%  06u",
				  assignHandle,
				  MetaUtlXi64ToHex(pAssignDesc->assignPacket, hex64Buffer),
				  MetaUtlXi64ToHex(pAssignDesc->valueOff, hex64Buffer2),
				  pAssignDesc->variableHandle,
				  pAssignDesc->varDLink.next,
				  pAssignDesc->varDLink.prev,
				  pAssignDesc->contextDLink.next,
				  pAssignDesc->contextDLink.prev);
}

/******************************************************************************
 *
 * MetaVarRecordContextStat -- print information about a Record Context
 *
 * This function shows the current status of a Context, and also of the Meta
 * Manager in general.
 *
 * INPUTS
 *		playConHandle		Play Context
 *		fullStat			True to print a full report, False for a summary
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

META_STATUS MetaVarRecordContextStat	(META_CONTEXT		masterConHandle,
										 int				fullStat)
{
	META_STATUS				status;
	MASTER_CONTEXT_INFO		masterConInfo;

	/*
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(masterConHandle, XTRUE, &masterConInfo)) != META_SUCCESS)
	{
		return(status);
	}

	MetaUtlPrintf(moduleDebug, "MetaVarRecordContextStat M.Con %u, Minimal Play Con %u.",
				  masterConHandle,
				  masterConInfo.playConHandle);

				
	return(MetaVarPlayContextStat(masterConInfo.playConHandle, META_SUCCESS));
}


/******************************************************************************
 *
 * MetaVarPlayContextStat -- print information about a Play Context
 *
 * This function shows the current status of a Play Context
 *
 * INPUTS
 *		playConHandle		Play Context
 *		fullStat			True to print a full report, False for a summary
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

META_STATUS MetaVarPlayContextStat	(META_CONTEXT		playConHandle,
									 int				fullStat)
{
	META_STATUS				status;
	VAR_PLAY_CONTEXT	   *pPlayContext;
	VAR_MASTER_CONTEXT	   *pMasterContext;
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
	PLAY_CONTEXT_INFO	    playConInfo;
	MASTER_CONTEXT_INFO	    masterConInfo;

	MetaUtlPrintf(moduleDebug, helloString);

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
	  Get the Master Context Info, returning failure on error.
	 */
	if ((status = MetaUtlGetMasterContextInfo(playConInfo.masterConHandle, XFALSE, &masterConInfo)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	/*
	  Get the Play Context, returning failure on error.
	 */
	if ((status = getPlayContext(playConHandle, META_NULL_HANDLE, &pPlayContext)) != META_SUCCESS)
	{
		return(releaseContext(playConInfo.masterConHandle, status));
	}

	MetaUtlPrintf(moduleDebug, "MetaVarPlayContextStat P.Con %x, M.Con %x.",
				  playConHandle,
				  playConInfo.masterConHandle);

	/*
	  First print information about the Context itself.
	 */
	MetaUtlPrintf(moduleDebug, "Version %u; %u/%u Variables, %u/%u Groups, Name Block %u/%u.",
				  pMasterContext->descVersion,
				  pMasterContext->numVars,
				  pMasterContext->maxVars,
				  pMasterContext->numGroups,
				  pMasterContext->maxGroups,
				  pMasterContext->nameBlockNext,
				  pMasterContext->nameBlockLen);
	MetaUtlPrintf(moduleDebug, "Assignments %u:%u, links %u:%u; Values :%s.",
				  pMasterContext->firstAssign,
				  pMasterContext->numAssigns,
				  pMasterContext->assignListHead.next,
				  pMasterContext->assignListHead.prev,
				  MetaUtlXi64ToHex(pMasterContext->valueBlockNext, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "%u Conversions; (Assigns/Values) for Record (%u,%u), Play(%u,%u).",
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
		MetaUtlPrintf(moduleDebug, "Rec: %s.",
					  pMasterContext->pNameBlock);
	}

	/*
	  Now print information about the Groups in the Context.
	 */
	MetaUtlPrintf(moduleDebug,     "Group                              Parent   Notify");
	MetaUtlPrintf(moduleDebug,     "-----                              ------   ------");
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
		MetaUtlPrintf(moduleDebug, "%02u %                       -30s    %02u       %s",
					  groupHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  ((pPlayLookupEntry->fnAssignNotify) ? "x" : "-"));
	}
	/*
	  Now print information about the Variables in the Context.
	 */
	MetaUtlPrintf(moduleDebug,     "Variable         Parent     Assign Links      Current NextCh  Notify");
	MetaUtlPrintf(moduleDebug,     "--------         ------     ------------      ------- ------  ------");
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
		MetaUtlPrintf(moduleDebug, "%02u %        -15s  %02u  %06u:%  06u:%  06u  %  06u  % 06u     %s",
					  variableHandle,
					  name,
					  pMstrLookupEntry->parentGroup,
					  pVarMstrDesc->assignListHead.next,
					  pVarMstrDesc->firstPostCutAssign,
					  pVarMstrDesc->assignListHead.prev,
					  pVarPlayDesc->currentAssign,	
					  pVarPlayDesc->nextChanged,
					  ((pPlayLookupEntry->fnAssignNotify) ? "x" : "-"));
	}

	if (fullStat)
	{
		/*
		  Now print information about the Assignments in the Context.
		 */
		MetaUtlPrintf(moduleDebug, "Assign    Packet    Val Offset  Var   Var Links      Con Links");
		MetaUtlPrintf(moduleDebug, "------    ------    ----------  ---   ---------      ---------");
		if (pPlayContext->playConHandle != masterConInfo.playConHandle)
		{
			maxPrintAssigns = (META_ASSIGNMENT) (pPlayContext->assignPlayWinWid / pMasterContext->assignMsbLen);
			if (maxPrintAssigns > (pMasterContext->numAssigns - pMasterContext->firstAssign + META_BASE_HANDLE))
			{
				maxPrintAssigns = pMasterContext->numAssigns - pMasterContext->firstAssign + META_BASE_HANDLE;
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
			if (assignHandle < (pMasterContext->numAssigns + META_BASE_HANDLE))
			{
				if (assignHandle < (pMasterContext->numAssigns - maxPrintAssigns + META_BASE_HANDLE))
				{
					assignHandle =  pMasterContext->numAssigns - maxPrintAssigns + META_BASE_HANDLE;
				}
				XI64SetLong(&windowStart, 0, ((assignHandle - META_BASE_HANDLE) * pMasterContext->assignMsbLen));
				XI64SetLong(&windowEnd, 0, (pMasterContext->numAssigns * pMasterContext->assignMsbLen));
				setWindowRange(pPlayContext,
							   pPlayContext->assignsPlayBuffer,
							   pPlayContext->assignPlayWinWid,
							   windowStart,
							   windowEnd,
							   windowStart,
							   0);
				while (assignHandle < (pMasterContext->numAssigns + META_BASE_HANDLE))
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
			for (assignHandle = pMasterContext->firstRecAssign; assignHandle <= pMasterContext->numAssigns; assignHandle++)
			{
				if ((pAssignDesc = getRecAssignPtr(pMasterContext, assignHandle)) != NULL)
				{
					printAssign(assignHandle, pAssignDesc);
				}
			}
		}
	}

	MetaUtlPrintf(moduleDebug, "%u Record Assigns, First %u, %u Flushed.  FirstChanged %u.",
				  pMasterContext->recAssignBufLen,
				  pMasterContext->firstRecAssign,
				  pMasterContext->recAssignsFlushed,
				  pPlayContext->firstChanged);
	MetaUtlPrintf(moduleDebug, "Context MSB 0x%04x bytes at offset %s; Arrays at %s.",
				  pMasterContext->contextMsbLen,
				  MetaUtlXi64ToHex(pMasterContext->contextMsbOff, hex64Buffer),
				  MetaUtlXi64ToHex(pMasterContext->contextArraysOff, hex64Buffer2));
	MetaUtlPrintf(moduleDebug, "Variables last Cut pkt %s; First Post-Cut %u, oldest %u.",
				  MetaUtlXi64ToHex(pMasterContext->cutPointPacketNum, hex64Buffer),
				  pMasterContext->firstPostCutAssign,
				  pMasterContext->oldstPostCutAssign);
	MetaUtlPrintf(moduleDebug, "Current Pkt %s, Pos %u:%u",
				  MetaUtlXi64ToHex(pPlayContext->currentPacket, hex64Buffer),
				  pPlayContext->currentPos.next,
				  pPlayContext->currentPos.prev);
	MetaUtlPrintf(moduleDebug, "Current Assigns %s:%s, Values %s:%s.",
				  MetaUtlXi64ToHex(pPlayContext->currentAssignStart, hex64Buffer),
				  MetaUtlXi64ToHex(pPlayContext->currentAssignEnd, hex64Buffer2),
				  MetaUtlXi64ToHex(pPlayContext->currentValueStart, hex64Buffer3),
				  MetaUtlXi64ToHex(pPlayContext->currentValueEnd, hex64Buffer4));
				
	return(releaseContext(playConInfo.masterConHandle, META_SUCCESS));
}
