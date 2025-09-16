/******************************************************************************
 *
 * meta_ifd.c -- Meta Manager I-Frame detection source file
 *
 * This file contains the source code that implements the Meta Manager's I-Frame
 * detection facility.
 *
 * There are three different detections that are performed which affect each other.
 *
 * 1. Pes Per GOP / Pes Per Frame detection				- Occures every 1 seconds
 * 2. Gop Length detection								- Occures every 3.5 seconds
 * 3. I-Frame detection									- Occures every 1 seconds
 *
 * If Pes Per GOP was detected then Gop Length & I-Frame detection are not performed.
 * I-Frame detection uses the estimate of the Gop Length detection, but doesn't have 
 * to have it.
 *
 * Copyright (C) 2003 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 12/27/04 17:25 $
 *					 $Revision: 8 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_ifd.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
#include <string.h>
#include "rasp_hil.h"
#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_mw.h"
#include "meta_ind.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_ifd.h"


/*
  Defines the an invalid frame position
 */
#define META_INVALID_FRAME_POSITION	0xffffffff

/*
  Defines an invalid gop length 
 */
#define INVALID_GOP_LENGTH				0xffff

/*
  Defines the number of frames needed to detect the gop length
 */
#define GOP_LENGTH_DETECTION_FRAME_COUNT	24

/*
  Defines the number of gops needed to detect the gop length
 */
#define GOP_LENGTH_DETECTION_GOP_COUNT	7

/*
  Defines the number of gops length candidatesto store for gop detection
 */
#define GOP_LENGTH_MAX_CANDIDATES	GOP_LENGTH_DETECTION_GOP_COUNT

/*
  Defines the maximum number of frames in a gop
 */
#define MAX_GOP_LENGTH	32

/*
  Defines the minimum number of frames in a gop
 */
#define MIN_GOP_LENGTH	4

/*
  Define the frames per sec (pal / ntsc)
 */
#define FRAMES_PER_SEC	25

/*
  Defines the interval in miliseconds to test for stream type
 */
#define STREAM_TYPE_DETECTION_INTERVAL	2000

/*
  Defines the high limit for pusi's per interval for pes per gop 
  should be lower than the PPF detection period for initial state
  NOTE: This constant should rely on two factors:
		FRAMES_PER_SEC
		STREAM_TYPE_DETECTION_INTERVAL
 */
#define STREAM_TYPE_DETECTION_PPG_HIGH_LIMIT 12

/*
  Defines the low limit for pusi's per interval for pes per frame
  NOTE: This constant should rely on two factors:
		FRAMES_PER_SEC
		STREAM_TYPE_DETECTION_INTERVAL
 */
#define STREAM_TYPE_DETECTION_PPF_LOW_LIMIT 30

/*
  Defines the high limit for pusi's per interval for pes per frame
  NOTE: This constant should rely on two factors:
		FRAMES_PER_SEC
		STREAM_TYPE_DETECTION_INTERVAL
 */
#define STREAM_TYPE_DETECTION_PPF_HIGH_LIMIT 65

/*
  I-Frame detection 'Epslion' for constant gop rate 
 */
#define I_FRAME_DETECTION_EPSILON	0.025

/*
  Defines the default number of frames that define an I-Frame detection unit
 */
#define I_FRAME_DETECTION_DEFAULT_PERIOD	24

/*
  Defines the maximum time period (in ms) of no I-Frame being writted that is allowed 
  before a transition to Unknown state
 */
#define MAXIMUM_TIME_PERIOD_BEFORE_TRANSITION	200

/*
  Simple max/min/abs macros
 */
#define MAX(a,b)	((a)>(b) ? (a) : (b))
#define MIN(a,b)	((a)>(b) ? (b) : (a))
#define BETWEEN(a,b,c) ((a) <= (b)) && ((b) <= (c))


/******************** TYPE DEFINITIONS ****************************************/

/*
  GOP detection types
 */

 /*
  Define the different states for the Gop length detection
 */
typedef enum _GOP_LENGTH_TYPE
{
	GOP_LENGTH_INITIAL,
	GOP_LENGTH_FIXED,
	GOP_LENGTH_VARIABLE
} GOP_LENGTH_TYPE;


/*
  Frame type
 */
typedef struct _FRAME_TYPE
{
	META_PACKET_NUM		start;			/* Starting packet of the frame*/
	unsigned long		size;			/* Size of frame in packets */
	unsigned short		position;		/* The frame count since the beginning of the test */
	META_TIME			time;			/* The time of the frame */
} FRAME_TYPE;

/*
  Gop detection candidate
 */
typedef struct _GOP_LENGTH_CANDIDATE
{
	unsigned short		gopLength;			/* candidate gop length */
	unsigned short		hits;				/* number of hits for this candidate */
} GOP_LENGTH_CANDIDATE;

/*
  Gop detection variables
 */
typedef struct _GOP_LENGTH_DETECTION
{
	GOP_LENGTH_TYPE			gopLengthType;		/* The current state of the gop length */
	unsigned short			gopLength;			/* Current gop length. 0 - Unknown */

	unsigned short			lastGopLengthCandidate;	
												/* last detected gop length. 0 - Unknown */
	FRAME_TYPE				maxFrames[2];		/* Max frames (so far) since the beginning of 
												   the test */
	unsigned long			previousGopIFramePosition;
												/* The last I-Frame in the previous GOP */
	unsigned long			gopCounter;			/* Number of gops since the beginning of the 
												   recording */
	META_PACKET_NUM			previousPusiPacketNum;
												/* The packet number of the previous PUSI */
	unsigned long			frameCounter;		/* Number of frames since the beginning of the 
	                                               recording */
	GOP_LENGTH_CANDIDATE	candidates[GOP_LENGTH_MAX_CANDIDATES];
												/* The gop length candidates */
} GOP_LENGTH_DETECTION;


/*
  Stream identification types
 */

 /*
  Define the different states for the pes per gop/frame detection
 */
typedef enum _STREAM_TYPE
{
	STREAM_TYPE_INITIAL,
	STREAM_TYPE_PES_PER_FRAME,
	STREAM_TYPE_PES_PER_GOP,
	STREAM_TYPE_UNKNOWN
} STREAM_TYPE;
char *STREAM_TYPE_STR[] =
{
	"STYP_INITIAL",
	"STYP_PES_PER_FRAME",
	"STYP_PES_PER_GOP",
	"STYP_UNKNOWN"
};

/*
  Stream type detection variables
 */
typedef struct _STREAM_TYPE_DETECTION
{
	STREAM_TYPE				streamType;			/* Detected stream type */
	unsigned long			pusiCounter;		/* Number of frames since the beginning of the recording */
	META_TIME				nextTimeToCheck;	/* Next time to check for stream type */

	META_PACKET_NUM			lastPusiPacketNum;
												/* The packet number of the last PUSI received */
	META_TIME				lastPusiTime;		/* The time of the last PUSI received */
} STREAM_TYPE_DETECTION;

/*
  I-Frame identification types
 */

/*
  I-Frame detection variables
 */
typedef struct _IFRAME_DETECTION
{
	META_PACKET_NUM			previousPusiPacketNum;
												/* The packet number of the previous PUSI */
	META_TIME				previousPusiTime;	/* The time of the previous PUSI */
	unsigned long			frameCounter;		/* Number of frames since the beginning of the 
												   recording */
	unsigned short			nextFrameIndex;		/* Index in to frames[] of the next frame */
	unsigned long			previousGopIFramePosition;
												/* The last I-Frame in the previous GOP */
	unsigned short			detectionPeriod;    /* The basic detection unit in frames */
	unsigned long			gopCounter;			/* A gop counter for 'constant gop length' 
												   detection */
	unsigned long			gopMisses;			/* A gop misses counter for 'constant 
												   gop length' detection */
	FRAME_TYPE				frames[MAX_GOP_LENGTH*2];
												/* The frame array */
} IFRAME_DETECTION;


/*
  Entire detection context
 */
typedef struct _DETECTION_CONTEXT
{
	META_CONTEXT			contextHandle;		/* Metadata context */
	XCONNECTION				connectionHandle;	/* Xconnection */
	RASP_HIGH_CONTEXT       raspHighConHandle;  /* Rasp High Context Handle */
	META_PID				videoPid;			/* PID to filter for PUSI */
	STREAM_TYPE_DETECTION	st;					/* Stream type detection variables */
	GOP_LENGTH_DETECTION	gl;					/* Gop length detection variables */
	IFRAME_DETECTION		id;					/* I-Frame identification variables */
	META_TIME				lastRecordedFrameTime;
												/* The time of the last pusi that was 
												   recorded to the index file */
	XBOOL						isFirstRecorded;/* first i frame was specially debugged */
} DETECTION_CONTEXT;

typedef int (*COMPARE_FUNCTION) (void *pFirst, 
								 void *pSecond);

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startNotify	(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			src_url);

static void stopNotify	(META_CONTEXT			contextHandle);

static META_STATUS resetGopLengthVariables(DETECTION_CONTEXT *pContext);

static int raspNotify	(META_CONTEXT				contextHandle,
						 const META_RASP_EVENT	   *pMetaRaspEvent);


static META_STATUS addGopLengthCandidate (DETECTION_CONTEXT *pContext, 
										  unsigned short gopLengthCandidate);

static META_STATUS processGopLength	(DETECTION_CONTEXT  *pContext, 
									 unsigned short		newGopLength);

static META_STATUS detectGopLength	(DETECTION_CONTEXT		*pContext,
									 META_PACKET_NUM		 pusiPacket);

static void notifyGopLengthChange	(DETECTION_CONTEXT	*pContext, 
									 unsigned short		 newGopLength,
									 unsigned short		 oldGopLength);

static void notifyStreamTypeChange  (DETECTION_CONTEXT *pContext, 
									 STREAM_TYPE newType,
									 STREAM_TYPE oldType);

static META_STATUS detectStreamType  (DETECTION_CONTEXT   *pContext, 
									  META_PACKET_NUM	   pusiPacket,
									  META_TIME			   pusiTime);

static META_STATUS resetIFrameVariables(DETECTION_CONTEXT *pContext);

static int recordPesPerFrameBuffer(DETECTION_CONTEXT		*pContext);

static META_STATUS recordIFrame		(DETECTION_CONTEXT		*pContext, 
									 META_PACKET_NUM		 framePacketNum, 
									 META_TIME				 frameTime, 
									 unsigned int			 frameCounter,
									 XULONG					 frameLength);

static XBOOL isGopLengthConstant	(DETECTION_CONTEXT *pContext);

static META_STATUS handleOneBiggest    (DETECTION_CONTEXT *pContext,
										unsigned short max);

static META_STATUS handleTwoBiggest  (DETECTION_CONTEXT	   *pContext, 
									  unsigned short		max1, 
									  unsigned short		max2);

static META_STATUS detectIFrames   (DETECTION_CONTEXT  *pContext,
									META_PACKET_NUM		pusiPacket,
									META_TIME		    pusiTime);

static META_STATUS handlePusi  (DETECTION_CONTEXT  *pContext,
								META_PACKET_NUM		pusiPacket,
								META_TIME			pusiTime);

static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext);

static XBOOL isAlmostEqual (unsigned int first, 
							unsigned int second, 
							unsigned int fraction);

static void *getMin			(void				*pFirst, 
							 void				*pSecond, 
							 COMPARE_FUNCTION	 compareFunction);

static void *getMax			(void				*pFirst, 
							 void				*pSecond, 
							 COMPARE_FUNCTION	 compareFunction);

static META_STATUS getTwoBiggestFrames  ( FRAME_TYPE		*frameArray,
										  unsigned short	 arraySize,
										  COMPARE_FUNCTION	 compareFunction, 
			 							  unsigned short	*pMax1,
										  unsigned short	*pMax2);

static META_STATUS getBiggestTwoOfThree	(void				*pFirst, 
										 void				*pSecond, 
										 void				*pThird, 
										 COMPARE_FUNCTION	 compareFunction, 
										 void				**ppMax1, 
										 void				**ppMax2);

static int compareFrameTypeBySize (void *pFirst, 
								   void *pSecond);

static int compareFrameTypeByStart (void *pFirst, 
									void *pSecond);


/******************** MODULE-LEVEL DATA ***************************************/

#ifndef META_NON_DEBUG
/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages of the I-frame detection process.
 */
static META_MESSAGE_LEVEL		iframeDebug = 0;

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages of the gop length detection process.
 */
static META_MESSAGE_LEVEL		gopDebug = 0;

#endif

/*
  Maximum length of an Entry MSB, for any version of the Metadata.
 */
static DETECTION_CONTEXT			DetectContext[META_MAX_CONTEXTS];

/*
  Stream Type detection test Interval in Ms (constant)
 */
static META_TIME streamTypeDetectionInterval64;

/*
  The maximum period of time (in ms) allowed for not writing an I-Frame before transition to 
  STREAM_TYPE_UNKNOWN
 */
static META_TIME maximumTimePeriodBeforeTransition64;

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaDetectInit	(void)
{
	META_STATUS					status;
	DETECTION_CONTEXT		   *pContext;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Set global constants
	 */
	XI64SetLong(&streamTypeDetectionInterval64, 0, STREAM_TYPE_DETECTION_INTERVAL);
	XI64SetLong(&maximumTimePeriodBeforeTransition64, 0, MAXIMUM_TIME_PERIOD_BEFORE_TRANSITION);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pContext = &DetectContext[0];
		 pContext < &DetectContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		pContext->contextHandle = META_NULL_HANDLE;
	}

	/* 
	  Register for notification of record start and stop, and for notification
	  of RASP events.
	 */
	if ((status = MetaRegAppRecordNotify(startNotify, stopNotify)) != META_SUCCESS)
	{
		return(status);
	}
	if ((status = MetaRaspRegEventNotify(raspNotify)) != META_SUCCESS)
	{
		return(status);
	}

	return(META_SUCCESS);
}

/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startNotify -- Starts an I-Frame detection recording session
 *
 * This function is called when the metadata starts a recording and needs
 * I-Frame detection indecies
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording
 *		connectionHandle	X-Connection for the Record
 *		src_url				source of data
 *
 * OUTPUTS
 *		none
 *		
 *		Detection context is initialized
 *
 ******************************************************************************/
static void startNotify	(META_CONTEXT			contextHandle,
						 XCONNECTION			connectionHandle,
						 META_FILE_DIR			src_url)
{
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					metaStatus;
	XSTATUS						raspStatus;
	XBOOL                       needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{
			return;
		}

		/* if broadcast download - no configuration is needed here */
		if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		{
			return;
		}
	}
	else
	{
		return;
	}

	if (getContextByMeta(META_NULL_HANDLE, &pContext) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd startNotify failed on context %#x", contextHandle);
		return;
	}

	/*
	  Set PUSI filter for video PID, if we can.
	 */
	if (((metaStatus = MetaMwGetPid(contextHandle, META_VIDEO_PID, &pContext->videoPid)) != META_SUCCESS) ||
		(pContext->videoPid == META_INVALID_PID))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ifd startNotify: Video PID unknown!");
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_ifd startRecordNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				  connectionHandle,
				  contextHandle);
	
	if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, contextHandle, needStartStopSem, &pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ifd startRecordNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					  contextHandle,
					  metaStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_ifd startRecordNotify: call to add pid filter. xCon = %u, mdi con = %u, rasp con = %u.",
				  connectionHandle,
				  contextHandle,
				  pContext->raspHighConHandle);

	if ((raspStatus = RaspAddPidFilter(connectionHandle, pContext->videoPid, COMMON_PAYLOAD_UNIT_START_INDICATOR, RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd startNotify: RaspAddPidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_ifd startNotify: Record context %#x, video PID %u",
				  contextHandle,
				  pContext->videoPid);

	resetGopLengthVariables(pContext);
	resetIFrameVariables(pContext);

	pContext->contextHandle		= contextHandle;
	pContext->connectionHandle	= connectionHandle;

	pContext->st.pusiCounter = 0;
	pContext->st.streamType = STREAM_TYPE_INITIAL;

	MetaUtlSetInvalidUI64(&pContext->st.nextTimeToCheck);
	MetaUtlSetInvalidUI64(&pContext->lastRecordedFrameTime);
	pContext->isFirstRecorded = XFALSE;
	
	return;
}

/******************************************************************************
 *
 * stopNotify -- Stops an I-Frame detection recording session
 *
 * This function is called when the metadata stops a recording 
 *
 * INPUTS
 *		contextHandle		Metadata Context for the recording
 *
 * OUTPUTS
 *		returns			none
 *
 *		Detection context is freed
 *
 ******************************************************************************/
static void stopNotify	(META_CONTEXT			contextHandle)
{
	DETECTION_CONTEXT		   *pContext;
	META_STATUS					status;
	XSTATUS						raspStatus;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*	get master context info - 
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(status == META_SUCCESS)
	{
		/* if progressive download - no un-configuration is needed here */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return;
		}

		/* if broadcast download - no configuration is needed here */
		if	(	(masterConInfo.actionType == META_ACTION_TYPE_PDL)
			||	(masterConInfo.actionType == META_ACTION_TYPE_TRANCODING))
		{
			return;
		}
	}
	else
	{
		return;
	}

	/*
	  Get the Context, returning failure on error.
	 */
	if ((status = getContextByMeta(contextHandle, &pContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd stopNotify failed on context %#x", contextHandle);
		return;
	}

	if ((raspStatus = RaspRemovePidFilter(pContext->raspHighConHandle, 
										  pContext->videoPid, 
										  COMMON_PAYLOAD_UNIT_START_INDICATOR, 
										  RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd stopNotify: RaspRemovePidFilter for returned status = %u!",
					  raspStatus);
		return;
	}

	if ((metaStatus = MetaRaspRelRaspHighConHandle(pContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_ifd stopRecordNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  masterConHandle,
					  metaStatus);
		return;
	}

	META_PRINT_1  (moduleDebug, "meta_ifd stopNotify Stopping record on context %#x", contextHandle);

	pContext->contextHandle = META_NULL_HANDLE;

	return;
}

/******************************************************************************
 *
 * resetGopLengthVariables -- resets the gop length detection variables
 *
 * This function resets the gop length detection variables, typically called
 * when recording starts or a stream type change
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 *		GopLengthDetection fields have been initialized:
 *		pContext->gl.
 *			lastGopLengthCandidate
 *			gopLength
 *			frameCounter
 *			gopCounter
 *			previousGopIFramePosition
 *			maxFrames
 *			candidates
 *			gopLengthType
 *
 ******************************************************************************/
static META_STATUS resetGopLengthVariables(DETECTION_CONTEXT *pContext)
{
	pContext->gl.gopLength = 0;
	pContext->gl.frameCounter = 0;
	pContext->gl.gopCounter = 0;
	pContext->gl.previousGopIFramePosition = META_INVALID_FRAME_POSITION;
	pContext->gl.lastGopLengthCandidate = INVALID_GOP_LENGTH;
	pContext->gl.gopLengthType = GOP_LENGTH_INITIAL;

	MetaUtlSetInvalidUI64(&pContext->gl.previousPusiPacketNum);

	memset(pContext->gl.maxFrames, 0, sizeof(pContext->gl.maxFrames));
	memset(pContext->gl.candidates, 0, sizeof(pContext->gl.candidates));
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * raspNotify -- Registered notification function called by meta_rsp.c 
 *
 * This function is called by meta_rsp.c module when a rasp notification arrives
 * and activates the detection processes using the following logic:
 *
 * Try to detect the stream type, if the stream type is normal continue
 * with I-Frame detection, if it is abnormal (Unknown) use the original
 * Metadata mechanism for recording index entries
 *
 * INPUTS
 *		contextHandle	The Metadata Context handle
 *		pMetaRaspEvent	The rasp event descriptor
 *
 * OUTPUTS
 *		return		True if Index Generation handled here,
 *					False if not
 *
 ******************************************************************************/
static int raspNotify	(META_CONTEXT				contextHandle,
						 const META_RASP_EVENT	   *pMetaRaspEvent)
{
    DETECTION_CONTEXT		   *pContext;
	int							pusiEvent;
	int							detectIFrames;

	/*
	 Get the detection context using the Metadata context
	 */
	if (getContextByMeta(contextHandle, &pContext ) != META_SUCCESS)
	{
		return(0);
	}

	/*
	  Check whether this is a PUSI event, and perform stream type detection if
	  it is.
	 */
	pusiEvent = (pMetaRaspEvent->pid == pContext->videoPid) &&
				(pMetaRaspEvent->eventDescriptor & COMMON_PAYLOAD_UNIT_START_INDICATOR);
	if (pusiEvent)
	{		
		detectStreamType(pContext, pMetaRaspEvent->packetNumber, pMetaRaspEvent->time);
	}

	/*
	  If the stream type is not unknown, we perform I-frame detection.  If we do
	  and this is a PUSI event, handle it.
	 */
	detectIFrames = (pContext->st.streamType != STREAM_TYPE_UNKNOWN);
	if (detectIFrames && pusiEvent)
	{
		handlePusi(pContext, pMetaRaspEvent->packetNumber, pMetaRaspEvent->time);
	}

	/*
	  Return status according to whether we're performing I-Frame detection.
	 */
	return(detectIFrames);
}

/******************************************************************************
 *
 * addGopLengthCandidate -- Adds a gop length candidate to the candidate list
 *
 * This function adds a gop length candidate to the candidate list, and records the
 * number of hits each candidate received
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		newGopLength	The gop length candidate to be added
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 *		pContext->gl.candidates is updated
 *
 ******************************************************************************/
static META_STATUS addGopLengthCandidate (DETECTION_CONTEXT *pContext, 
										  unsigned short gopLengthCandidate)
{
	unsigned short	i;
	XBOOL			foundFlag = XFALSE;
	META_STATUS		status = META_SUCCESS;

	if (gopLengthCandidate != 0)
	{
		for (i=0; i< GOP_LENGTH_MAX_CANDIDATES && !foundFlag; i++)
		{
			/* 
			  If we got to a gopLength = 0 - make a new entry for our length
			 */
			if (pContext->gl.candidates[i].gopLength == 0)
			{
				pContext->gl.candidates[i].gopLength = gopLengthCandidate;
				pContext->gl.candidates[i].hits = 0;
			}

			/* 
			  Increase the counter of our candidate
			 */
			if (pContext->gl.candidates[i].gopLength == gopLengthCandidate)
			{
				pContext->gl.candidates[i].hits++;
				foundFlag = XTRUE;
			}
		}

		if (!foundFlag)
		{
			status = META_FAIL_TOOMANY_CANDIDATES;
		}

	}
	else
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd addGopLengthCandidate: Internal error - gopLengthCandidate = 0", gopLengthCandidate);
		status = META_SUCCESS;
	}

	return(status);
}

/******************************************************************************
 *
 * processGopLength -- processes a new gop length 
 *
 * This function processes a new gop length and decides on a new detected gop length
 * if enough gop lengths have been accumulated
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		newGopLength	The rasp event descriptor
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 *		gl.gopCounter			is increased
 *		gl.gopLength	could be updated
 *		
 ******************************************************************************/
static META_STATUS processGopLength	   (DETECTION_CONTEXT  *pContext, 
										unsigned short		newGopLength)
{
	unsigned short maxGopLengthIndex = 0;
	unsigned short i;
	unsigned short oldGopLength;

	META_PRINT_1  (moduleDebug, "meta_ifd processGopLength: Called with gop length %d", newGopLength);
	META_PRINT_2  (gopDebug, "meta_ifd processGopLength: Gop Candidate %d (%d)", pContext->gl.candidates[0].gopLength,pContext->gl.candidates[0].hits);

	/* 
	  Only if the gop length is big enough - it will be considered
	  as a candidate
	 */
	if (newGopLength >= MIN_GOP_LENGTH)
	{
		addGopLengthCandidate(pContext, newGopLength);
		pContext->gl.gopCounter++;
	}
	
	/* 
	  Do we have enough gops to perform the detection?
	 */
	if (pContext->gl.gopCounter % GOP_LENGTH_DETECTION_GOP_COUNT == 0)
	{
		/* 
		  Run through all the candidates, stop if end of array reached or 
		  if no more candidates exist and find the gop length with the most hits
		 */
		for (i=1; i< GOP_LENGTH_MAX_CANDIDATES && pContext->gl.candidates[i].gopLength != 0; i++)
		{
			/* 
			  The reason for the '>=' is that if two candidates have a equal number of hits
			  - we want to take the later one
			*/

			META_PRINT_2  (gopDebug, "meta_ifd processGopLength: Gop Candidate %d (%d)", pContext->gl.candidates[i].gopLength,pContext->gl.candidates[i].hits);

			if (pContext->gl.candidates[i].hits >= pContext->gl.candidates[maxGopLengthIndex].hits)
			{
				maxGopLengthIndex = i;
			}
		}

		META_PRINT_1  (gopDebug, "meta_ifd processGopLength: Decided on gop length %d", pContext->gl.gopLength);

		/* 
		  Is the chosen candidate different from the current gop length?
		*/
		if (pContext->gl.candidates[maxGopLengthIndex].gopLength != pContext->gl.gopLength) 
		{
			/* 
			  Did we see this candidate twice in a row?
			  (or we don't have a last gop length candidiate..)
			*/
			if (pContext->gl.lastGopLengthCandidate == INVALID_GOP_LENGTH ||
				pContext->gl.lastGopLengthCandidate == pContext->gl.candidates[maxGopLengthIndex].gopLength)
			{
				/* 
				  We saw this value twice in a row -> make the change
				*/
				oldGopLength = pContext->gl.gopLength;
				pContext->gl.gopLength = pContext->gl.candidates[maxGopLengthIndex].gopLength;
				notifyGopLengthChange(pContext, pContext->gl.gopLength, oldGopLength);
			}
		}

		/*
		 remember the best candidate 
		*/
		pContext->gl.lastGopLengthCandidate = pContext->gl.candidates[maxGopLengthIndex].gopLength;

		/*
		 Reset the candidates
		*/
		memset(pContext->gl.candidates, 0, sizeof(pContext->gl.candidates));
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * detectGopLength -- general gop length detection function
 *
 * This function is in charge of the gop length detection procedure
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		pusiPacket		packet number of the PUSI received by the rasp
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS detectGopLength	(DETECTION_CONTEXT		*pContext,
									 META_PACKET_NUM		 pusiPacket)
{
	XI64	frameSize64;
	long		  dummy;
	unsigned long earlierMaxFramePosition;
	unsigned long laterMaxFramePosition;

	FRAME_TYPE temp;
	FRAME_TYPE newFrame;
	FRAME_TYPE *max1;
	FRAME_TYPE *max2;

	/* 
	  Make sure that we have a valid previous pusi 
	 */
	if (!MetaUtlTestInvalidUI64(&pContext->gl.previousPusiPacketNum))
	{
		/* 
		  Calculate the frame size (frameSize = thisPusiPacket - previousPusiPacket)
		 */
		XI64Sub(&frameSize64, &pusiPacket, &pContext->gl.previousPusiPacketNum);
		XI64GetLong(&frameSize64, &dummy, &(newFrame.size));

		newFrame.position = (unsigned short) pContext->gl.frameCounter;
		newFrame.start    = pContext->gl.previousPusiPacketNum;

		META_PRINT_2  (gopDebug, "meta_ifd detectGopLength: Got frame of size %d at position %d.",
			  newFrame.size,pContext->gl.frameCounter);

		/* 
		  This process will set maxFrames[0..1] to the two biggest frames ordered by
		  packet num
		*/
		getBiggestTwoOfThree(&pContext->gl.maxFrames[0], 
							 &pContext->gl.maxFrames[1], 
							 &newFrame, 
							 compareFrameTypeBySize, 
							 (void**)&max1, 
							 (void**)&max2);
		temp = *((FRAME_TYPE *) getMin(max1, max2, compareFrameTypeByStart));
		pContext->gl.maxFrames[1] = *((FRAME_TYPE *) getMax(max1, max2, compareFrameTypeByStart));	
		pContext->gl.maxFrames[0] = temp;	

		pContext->gl.frameCounter++;
		/* 
		  Have we reached enough frames in order to determine which ones are I-Frames?
		 */
		if ((pContext->gl.frameCounter) % GOP_LENGTH_DETECTION_FRAME_COUNT == 0)
		{
			META_PRINT_0  (gopDebug, "meta_ifd detectGopLength: Chose these Max frames:");
			META_PRINT_2  (gopDebug, "meta_ifd detectGopLength: Frame 0 - Frame Size %d. Frame Count %d.",
				pContext->gl.maxFrames[0].size,pContext->gl.maxFrames[0].position );
			META_PRINT_2  (gopDebug, "meta_ifd detectGopLength: Frame 1 - Frame Size %d. Frame Count %d.",
				pContext->gl.maxFrames[1].size,pContext->gl.maxFrames[1].position );
			/* 
			  Check whether the two max values are too far apart - and drop the lower one 
			  if so
			 */
			if(isAlmostEqual(pContext->gl.maxFrames[0].size, pContext->gl.maxFrames[1].size,4))
			{ 
				earlierMaxFramePosition = pContext->gl.maxFrames[0].position;
				laterMaxFramePosition   = pContext->gl.maxFrames[1].position;
				processGopLength(pContext, (unsigned short) (laterMaxFramePosition - earlierMaxFramePosition));
			}
			else
			{
				if (pContext->gl.maxFrames[0].size > pContext->gl.maxFrames[1].size)
				{
					earlierMaxFramePosition = pContext->gl.maxFrames[0].position;
					laterMaxFramePosition   = pContext->gl.maxFrames[0].position;
				}
				else
				{
					earlierMaxFramePosition = pContext->gl.maxFrames[1].position;
					laterMaxFramePosition   = pContext->gl.maxFrames[1].position;
				}

			}

			/*
			  If we have a previous GOP I-Frame we can add another gop length
			 */
			if (pContext->gl.previousGopIFramePosition != META_INVALID_FRAME_POSITION)
				processGopLength(pContext, (unsigned short) (earlierMaxFramePosition - pContext->gl.previousGopIFramePosition));

			pContext->gl.previousGopIFramePosition = laterMaxFramePosition;

			/* 
			  Zero out the max frames for the next detection 
			 */
			memset (pContext->gl.maxFrames, 0, sizeof(pContext->gl.maxFrames));
		}
		
	}
	pContext->gl.previousPusiPacketNum = pusiPacket;

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * notifyGopLengthChange -- gop length change notification function
 *
 * This function is notified when the detected gop length has changed and handles
 * the reorganization of the different detections
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		newGopLength	the new detected gop length
 *		oldGopLength	the previous (old) detected gop length
 *
 * OUTPUTS
 *		None
 * 
 ******************************************************************************/
static void notifyGopLengthChange	(DETECTION_CONTEXT	*pContext, 
									 unsigned short		 newGopLength,
									 unsigned short		 oldGopLength)
{
    unsigned short i;
	/*int oldDetectionPeriod = pContext->id.detectionPeriod;*/

	META_PRINT_2  (moduleDebug, "meta_ifd notifyGopLengthChange: Gop length change %d -> %d",oldGopLength, newGopLength);

	/* 
	  Check the that we have a valid gop length 
	*/
	if (newGopLength > 0 && newGopLength <= MAX_GOP_LENGTH)
	{
		/* This idea should be tested :-) */
		/* pContext->id.detectionPeriod = newGopLength * 2;*/
		pContext->id.detectionPeriod = I_FRAME_DETECTION_DEFAULT_PERIOD;
	}
	else
	{
		pContext->id.detectionPeriod = I_FRAME_DETECTION_DEFAULT_PERIOD;
	}

	/*
	  If the detection period decreased, and the number of frames stored is greater than the
	  the detection period - Save only the newest frames
	 */
	if (pContext->id.nextFrameIndex > pContext->id.detectionPeriod)
	{
		/* 
		  Copy the latest frames to the beginning of the frames array
		  and fix maximums found till now
		 */
		for (i=0; i < pContext->id.detectionPeriod; i++)
		{
			pContext->id.frames[i] = 
			 pContext->id.frames[i + pContext->id.nextFrameIndex - pContext->id.detectionPeriod];
		}

		pContext->id.nextFrameIndex = pContext->id.detectionPeriod;

		/* 
		 The process of removing previous frames invalidates the previousGopIFramePosition
		 */
		pContext->id.previousGopIFramePosition = META_INVALID_FRAME_POSITION;	
	}

}

/******************************************************************************
 *
 * notifyStreamTypeChange -- Notification function for stream type change
 *
 * This function is notified when the stream type has changed and handles
 * the reorganization of the different detections
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		newType			the new stream type
 *		oldType			the old stream type
 *
 * OUTPUTS
 *		None
 * 
 ******************************************************************************/
static void notifyStreamTypeChange  (DETECTION_CONTEXT *pContext, 
									 STREAM_TYPE newType,
									 STREAM_TYPE oldType)
{
	META_TIME temp;

	META_PRINT_3  (moduleDebug, "meta_ifd notifyStrTypeCh(con=%#x): %s -> %s",
				  pContext->contextHandle,
				  STREAM_TYPE_STR[oldType],
				  STREAM_TYPE_STR[newType]);


	/* 
	  If we changed from 
			1. INITIAL  to  PPG    
	  (or)	2. PPF      to  PPG

	  write as I-Frames all the last pusi's recorded in the PPF buffer              
	 */
	if ((oldType == STREAM_TYPE_INITIAL || oldType == STREAM_TYPE_PES_PER_FRAME) &&
		newType == STREAM_TYPE_PES_PER_GOP)
	{
		META_PRINT_1  (moduleDebug, "meta_ifd notifyStrTypeCh(con=%#x): Flush PesPerFrame to index file.",
					  pContext->contextHandle);

		recordPesPerFrameBuffer(pContext);
		resetIFrameVariables(pContext);
	}

	/* 
	 If we changed from 
			1. PPF		to  UNKNOWN

	 then ... if the difference between the last written index entry & the last pusi
	 are far away write the last pusi as an index entry
	 */
	if ((oldType == STREAM_TYPE_PES_PER_FRAME) && (newType = STREAM_TYPE_UNKNOWN))
	{
		/* 
		    Make sure we have at least one pusi in the buffer
		 */
		if (pContext->id.nextFrameIndex > 0)
		{
			/*
				If the difference between the last written index entry & the last pusi
				are far away write the last pusi as an index entry
			 */
			XI64Add(&temp, &pContext->lastRecordedFrameTime, &maximumTimePeriodBeforeTransition64);
			if (XI64GE(&pContext->id.frames[pContext->id.nextFrameIndex-1].time, &temp))
			{
				META_PRINT_0  (moduleDebug, "meta_ifd notifyStrTypeCh: will record an extra I-Frame before transition to unknown");

				recordIFrame(pContext, 
							 pContext->id.frames[pContext->id.nextFrameIndex-1].start,
							 pContext->id.frames[pContext->id.nextFrameIndex-1].time,
							 0,
							 pContext->id.frames[pContext->id.nextFrameIndex-1].size);
			}
		}
	}



	/* 
	   Did we change from PesPerGop or Unkown to pesPerFrame ? 
	 */
	if ((oldType == STREAM_TYPE_UNKNOWN || oldType == STREAM_TYPE_PES_PER_GOP) &&
	   (newType == STREAM_TYPE_PES_PER_FRAME))
    {
		resetGopLengthVariables(pContext);
		resetIFrameVariables(pContext);
	}
}

/******************************************************************************
 *
 * detectStreamType -- Stream type general detection function
 *
 * This function is responsible for the stream type detection (PesPerGop/PesPerFrame)
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		pusiTime		the time of the arrived PUSI
 *		pusiPacket		the packet number of the arrived PUSI
 *
 * OUTPUTS
 *		None
 * 
 ******************************************************************************/
static META_STATUS detectStreamType  (DETECTION_CONTEXT   *pContext, 
									  META_PACKET_NUM   pusiPacket,
									  META_TIME			pusiTime)
{
	STREAM_TYPE oldStreamType;

	/* 
	  Record the most 'updates' pusi values
	 */
	pContext->st.lastPusiTime = pusiTime;
	pContext->st.lastPusiPacketNum = pusiPacket;

	/* 
	  Make sure that we have a valid previous pusi time
	 */
	if (!MetaUtlTestInvalidUI64(&pContext->st.nextTimeToCheck))
	{
		/* 
		  Has the test interval passed
		 */
		if (XI64GE(&pusiTime, &pContext->st.nextTimeToCheck))
		{
			META_PRINT_1  (iframeDebug, "meta_ifd detectStreamType: number of Pusi's: %d",pContext->st.pusiCounter);

			oldStreamType = pContext->st.streamType;

			/* 
			  Test for pes per gop
			 */
			if (pContext->st.pusiCounter <= STREAM_TYPE_DETECTION_PPG_HIGH_LIMIT)
			{
				pContext->st.streamType = STREAM_TYPE_PES_PER_GOP;
			}
			/* 
			  Test for pes per frame
			 */
			else if (BETWEEN(STREAM_TYPE_DETECTION_PPF_LOW_LIMIT, pContext->st.pusiCounter, STREAM_TYPE_DETECTION_PPF_HIGH_LIMIT))
			{
				pContext->st.streamType = STREAM_TYPE_PES_PER_FRAME;
			}
			else
			{
				pContext->st.streamType = STREAM_TYPE_UNKNOWN;
			}

			/* 
			  Give a chance to react to change of the stream type
			 */
			if (pContext->st.streamType != oldStreamType)
			{
				notifyStreamTypeChange(pContext, pContext->st.streamType, oldStreamType);
			}

			/* 
			  Calculate the next time to check for ppg/ppf
			 */
			XI64Add(&pContext->st.nextTimeToCheck, &pusiTime, &streamTypeDetectionInterval64);

			pContext->st.pusiCounter = 0;
		}
		else
		{
			pContext->st.pusiCounter++;
		}
	}
	else
	{
		/* 
		  Calculate the next time to check for ppg/ppf
		 */
		XI64Add(&pContext->st.nextTimeToCheck, &pusiTime, &streamTypeDetectionInterval64);
	}
	
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * resetIFrameVariables -- resets the I-Frame detection variables
 *
 * This function resets the I-Frame detection variables, typically called
 * when recording starts or a stream type change
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 *		I-Frame detection fields have been initialized:
 *		pContext->id.
 *			detectionPeriod
 *			frameCounter
 *			gopCounter
 *			gopMisses
 *			nextFrameIndex
 *			previousGopIFramePosition
 *			previousPusiPacketNum
 *
 ******************************************************************************/
static META_STATUS resetIFrameVariables(DETECTION_CONTEXT *pContext)
{
	pContext->id.detectionPeriod = I_FRAME_DETECTION_DEFAULT_PERIOD;

	pContext->id.frameCounter = 0;
	pContext->id.gopCounter = 0;
	pContext->id.gopMisses = 0;
	pContext->id.nextFrameIndex = 0;
	pContext->id.previousGopIFramePosition = META_INVALID_FRAME_POSITION;

	MetaUtlSetInvalidUI64(&pContext->id.previousPusiPacketNum);
	return(META_SUCCESS);
	
}

/******************************************************************************
 *
 * recordPesPerFrameBuffer -- records all the pusi's in the PesPerFrame
 *
 * This function records all the pusi's in the Pes Per Frame buffer to the index file
 * This function is called when the stream type was changed to PES per GOP. Since
 * frames' lengths are not known in PES per GOP, 0 is used as the frame's length.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *
 * OUTPUTS
 *		returns			Number of frames recorded
 *
 ******************************************************************************/
static int recordPesPerFrameBuffer	(DETECTION_CONTEXT		*pContext)
{
    int i;
	for (i=0; i<pContext->id.nextFrameIndex; i++)
	{
		recordIFrame(pContext, pContext->id.frames[i].start, pContext->id.frames[i].time, 0, 0);
	}

	return(i);
}

/******************************************************************************
 *
 * recordIFrame -- record an I-Frame
 *
 * This function receives reports of I-Frames and decides whether to write them
 * to the index file, buffer them or discard them
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		framePacketNum	I-Frame packed number
 *		frameTime		I-Frame time
 *		frameCounter	Frame number from the beginning of the recording
 *		frameLength		I-Frame length in packets
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS recordIFrame		(DETECTION_CONTEXT		*pContext, 
									 META_PACKET_NUM		 framePacketNum, 
									 META_TIME				 frameTime, 
									 unsigned int			 frameCounter,
									 XULONG					 frameLength)
{
	META_STATUS status = META_SUCCESS;
	META_PACKET_NUM         zeroPacket;
    META_TIME               zeroTime;
#ifndef META_NON_DEBUG
	META_HEX64				hex64Buffer;
	META_HEX64				hex64Buffer2;
#endif
	static unsigned long prevFrameCounter = 0xfffffffe;
	

	META_PRINT_2  (iframeDebug, "meta_ifd recordIFrame: IFRAME frame counter %d. Packet %s.",frameCounter, MetaUtlXi64ToHex(framePacketNum,hex64Buffer));
	if (frameCounter != 0 && frameCounter - prevFrameCounter < 4)
	{
		META_PRINT_3  (iframeDebug, "meta_ifd recordIFrame: Warning: Recorded very close frames (%d - %d). Packet %s.",prevFrameCounter, frameCounter, MetaUtlXi64ToHex(framePacketNum,hex64Buffer));
	}

	/* 
	 Check that the iframe to be recorded is not equal or earlier than the last
	 recorded frame.  Record a frame length of 0, since we don't yet support
	 storage of length.
	 */
	if (MetaUtlTestInvalidUI64(&pContext->lastRecordedFrameTime) || 
		XI64GE(&frameTime, &pContext->lastRecordedFrameTime))
	{
		META_PRINT_3  (moduleDebug, "meta_ifd recordIFrame(con=%#x): time=%s, pkt=%s.",
					  pContext->contextHandle,
					  MetaUtlXi64ToHex(frameTime,hex64Buffer),
					  MetaUtlXi64ToHex(framePacketNum,hex64Buffer2));

		/* Check if this is the first Iframe being recorded
        if indeed this is the first entry, we need to check
        it's packet number. For time-based activities (jumping to a position)
        we need to have an index entry at packet number zero.
        If this entry's packet is greater then zero, we will
        manually add a META_ENTRY_TYPE_TIME entry at time zero
        and packet zero
      */
		if ( pContext->isFirstRecorded == XFALSE )
		{
			/* check if the request to index packet number is different then zero */
			if ( !(XI64Equal0(&framePacketNum)) )
			{
				 /* create zero time and packet, and index first time entry */
				XI64SetLong(&zeroTime, 0, 0);
				XI64SetLong(&zeroPacket, 0, 0);

				if (MetaIndexRecordEntry (pContext->contextHandle,
					                       zeroTime,
						                   zeroPacket,
							               META_ENTRY_TYPE_TIME,
								           0) != META_SUCCESS)
				{
					META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd recordFrame(con=%#x): failed to record the first event.",
						          pContext->contextHandle);
				}
			} /* first entry packet is different then zero */

			/* flag that first entry was recorded */
			pContext->isFirstRecorded = XTRUE;
		} /* handle first index entry */
	
		status = MetaIndexRecordEntry (pContext->contextHandle,
									   frameTime,
									   framePacketNum,
									   META_ENTRY_TYPE_IFRAME,
									   frameLength);	

		pContext->lastRecordedFrameTime = frameTime;

		prevFrameCounter = frameCounter;

	}

	return(status);
}

/******************************************************************************
 *
 * isGopLengthConstant -- checks whether the gop length is found to be constant
 *
 * Please note:
 *		This function calculates the number of times the gop length 
 *		found by the I-Frame detection was equal to the gop length found 
 *		by the gop length detection process.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *
 * OUTPUTS
 *		returns			XTRUE  -  The gop length is relativly constant
 *						XFALSE -  The gop length is variable, or the detected gop length 
 *								  has not been calculated yet
 *
 ******************************************************************************/
static XBOOL isGopLengthConstant	(DETECTION_CONTEXT *pContext)
{	
	if(pContext->gl.gopLength == 0 || pContext->id.gopCounter == 0)
	{
		return(XFALSE);
	}

	if ((double)pContext->id.gopMisses / (double)pContext->id.gopCounter <= I_FRAME_DETECTION_EPSILON)
	{
		return(XTRUE);
	}
	else
	{
		return(XFALSE);
	}
}

/******************************************************************************
 *
 * handleOneBiggest -- Handles one local maximum for I-Frame detection
 *
 *	This function applies the different corrections to the maximum found
 *	and reports any I-Frames it to the recordIFrame function.
 *	This function can report between 1 and 3 I-Frames.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		max				index in to the pContext->id.frames array of the local maximum frame
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS handleOneBiggest    (DETECTION_CONTEXT *pContext,
										unsigned short max)
{
	signed short   index;
	unsigned int   gopLength	= pContext->gl.gopLength;
	unsigned int   prev			= pContext->id.previousGopIFramePosition;	
			
	/*
	  Correction #9
	  PreConditions: 
		GopLength is known
	  Description:
		maybe we missed an Iframe - check if gopLength before found 
	    frame is still within this second.
	*/	
	if(gopLength > 0)
	{
		index = max - gopLength;
		if (index > 0)
		{
			META_PRINT_0  (iframeDebug, "meta_ifd handleOneBiggest: Correction #9 (add)");
			recordIFrame(pContext,
						 pContext->id.frames[index].start,
						 pContext->id.frames[index].time,
						 pContext->id.frames[index].position,
						 pContext->id.frames[index].size);

			pContext->id.gopCounter++;
		}
	}
	
	/*
	  Add the single IFrame in any case
	*/	
	recordIFrame(pContext,
				 pContext->id.frames[max].start,
				 pContext->id.frames[max].time,
				 pContext->id.frames[max].position,
				 pContext->id.frames[max].size);

	/*
	  Calculate gop length consistancy
	*/	
	if (gopLength > 0) 
	{
		if(prev != META_INVALID_FRAME_POSITION &&
		   pContext->id.frames[max].position - prev != gopLength)
		{
			pContext->id.gopMisses++;
		}
		pContext->id.gopCounter++;; 
	}

	prev = pContext->id.frames[max].position;
	
	
	/*
	  Correction #10
	  PreConditions: 
		GopLength is known
	  Description:
		maybe we missed the next I within this second - so add the (max + gopLength) I-Frame
	*/	
	if(gopLength > 0)
	{
		index = max + gopLength;
		if (index < pContext->id.nextFrameIndex)
		{ 		
			META_PRINT_0  (iframeDebug, "meta_ifd handleOneBiggest: Correction #10 (add)");
			recordIFrame(pContext,
						 pContext->id.frames[index].start,
						 pContext->id.frames[index].time,
						 pContext->id.frames[index].position,
						 pContext->id.frames[index].size);
			pContext->id.gopCounter++;
			prev = pContext->id.frames[index].position;
		}
	}

	pContext->id.previousGopIFramePosition = prev;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * handleTwoBiggest -- Handles two local maximum for I-Frame detection
 *
 *	This function applies the different corrections to the maximums found
 *	and reports any I-Frames it to the recordIFrame function.
 *	This function can report between 1 and 3 I-Frames.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		max1			index in to the pContext->id.frames array of the local maximum frame
 *		max2			index in to the pContext->id.frames array of the local maximum frame
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS handleTwoBiggest  (DETECTION_CONTEXT	   *pContext, 
									  unsigned short		max1, 
									  unsigned short		max2)
{
	unsigned short temp;
	signed   short index1;
	signed   short index2;
	unsigned short newIFrameIndex;
	unsigned int   gopLength	= pContext->gl.gopLength;
	unsigned int   prev			= pContext->id.previousGopIFramePosition;
	unsigned int   tempSize;
	XBOOL		   dropFirst	= XFALSE;
	XBOOL		   dropSecond	= XFALSE;

	/* 
	  order max1 and max2 by frame counter
	 */
	if (pContext->id.frames[max1].position > pContext->id.frames[max2].position)
	{
		temp = max1;
		max1 = max2;
		max2 = temp;
	}

	/*
	  Correction #1
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
	  Description:
		if the distance between prev and second found is exactly
		2*gopLength and prev + gopLength is in current gop -> drop the first found, 
		and add the one in between them instead. 
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION)
	{
		if (pContext->id.frames[max2].position - prev == gopLength*2 &&
			prev + gopLength >= pContext->id.frames[0].position )
		{
			/*
			 This test is for statistics only 
			 */
			if(max1 != max2 - gopLength){
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #1 (correct 1st)");
			}
			max1 = max2 - gopLength;
		}		
	}
	
	/*
	  Correction #2
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
	  Description:
		if exactly gopLength & 2 gopsLength away from prev are
		almost equal to MAX(max1,max2), then keep them instead. 
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION)
	{
		index1 = prev + gopLength - pContext->id.frames[0].position ;
		index2 = index1 + gopLength;
		tempSize = MAX(pContext->id.frames[max1].size,pContext->id.frames[max1].size);

		if(	index1 < pContext->id.nextFrameIndex && 
			index2 < pContext->id.nextFrameIndex &&
			isAlmostEqual(pContext->id.frames[index1].size,tempSize,4) &&
			isAlmostEqual(pContext->id.frames[index2].size,tempSize,4))
		{
			/*
			 This test is for statistics only 
			 */
			if((index1 != max1) || (index2 != max2) )
			{
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #2 (correct 1st & 2nd)");
			}
			max1 = index1;
			max2 = index2;
		}
	}		

	/*
	  Correction #3
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
	  Description:
		if distance between prev and second found is exactly gopLength -> 
		drop the first found.
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION)
	{
		if(pContext->id.frames[max2].position - prev == gopLength)
		{
			dropFirst = XTRUE;
			META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #3 (dropped 1st)");
		}
	}

	/*
	  Correction #4
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
		The first I-Frame was not dropped
	  Description:
		If there is more than gopLength between prev and max1.
		something was definitely missed between them. add the bigger
		of the two: max1-gopLength, or prev+gopLength.
		if they are both within this second. If they aren't - 
		just add the one that is in this second
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropFirst)
	{
		index1 = (unsigned) (max1 - gopLength);
		index2 = prev + gopLength - pContext->id.frames[0].position;

		/* 
		  If this is true - we're definitly adding a third I-Frame
		*/
		if (index1 >= 0 || (index2 > 0 && index2 < max1)){

			/* 
			  if both are in this second choose the bigger frame
			*/
			if(index1 >= 0 && (index2 > 0 && index2 < max1))
			{ 
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #4.1 (add)");
				if(pContext->id.frames[index1].size < pContext->id.frames[index1].size)
				{
					newIFrameIndex = index2;
				}
				else
				{
					newIFrameIndex = index1;
				}
			}
			/* 
			  only max1-gopLength is within this second
			*/
			else if(index1 >= 0)
			{ 
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #4.2 (add)");
				newIFrameIndex = index1;
			}
			/* 
			  only prev+gopLength is within this second.
			*/
			else if(index2 > 0 && index2 < max1)
			{ 
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #4.3 (add)");
				newIFrameIndex = index2;
			}
			
			recordIFrame(pContext,
						 pContext->id.frames[newIFrameIndex].start,
						 pContext->id.frames[newIFrameIndex].time,
						 pContext->id.frames[newIFrameIndex].position,
						 pContext->id.frames[newIFrameIndex].size);

			pContext->id.gopCounter++;
		}
	}
	
	/*
	   Calculate gop length misses for constant gop length detection
	 */
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropFirst)
	{
		pContext->id.gopCounter++;

		if(pContext->id.frames[max1].position - prev != gopLength)
		{
			pContext->id.gopMisses++;
		}
		prev = pContext->id.frames[max1].position;
	}


	if(!dropFirst)
	{
		recordIFrame(pContext,
					 pContext->id.frames[max1].start,
					 pContext->id.frames[max1].time,
					 pContext->id.frames[max1].position,
					 pContext->id.frames[max1].size);
	}
	
	/*
	  Correction #5 - #6
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
		The first I-Frame was not dropped
		The gop length is relativly constant
	  Description:
		If the gopLength was found to be reliably constant,
		then lean on it heavily: if gopLength away from max1
		is not within this sec - drop max2 (correction #6) . If it is within 
		the second and is not max2 - exchange max2 for it (correction #5)
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropFirst &&
	   isGopLengthConstant(pContext))
	{
		index1 = max1 + gopLength;
		/*
		  gopLength away from max1 is within this second
		 */
		if(index1 < pContext->id.nextFrameIndex)
		{ 
			/*
			 This test is for statistics only 
			 */
			if(max2 != index1)
			{
				META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #5 (correct second)");
			}
			max2 = index1;
		}
		/*	
		  max2 is less than gopLength away - drop it.
		 */
		else
		{ 
			META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #6 (drop second)");
			dropSecond = XTRUE;
		}
	}
				
	/*
	  Correction #7
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
		The first I-Frame was not dropped
		The second I-Frame was not dropped
	  Description:
		dist between max1 & max2 is more than gopLength
		so add the bigger of the following:
		second - gopLength, or first + gopLength
		only relevant after gopLength is known
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropFirst &&
	   !dropSecond)
	{
		if ((unsigned long) (max2 - max1) > gopLength)
		{
			index1 = max1 + gopLength;
			index2 = max2 - gopLength;
			if(pContext->id.frames[index1].size >= pContext->id.frames[index2].size)
			{
				newIFrameIndex = index1;
			}
			else
			{
				newIFrameIndex = index2;
			}

			META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #7 (add)");
			recordIFrame(pContext,
						 pContext->id.frames[newIFrameIndex].start,
						 pContext->id.frames[newIFrameIndex].time,
						 pContext->id.frames[newIFrameIndex].position,
						 pContext->id.frames[newIFrameIndex].size);

			pContext->id.gopCounter++;
		}
	}
								
	/*
	  Calculate gop length misses for constant gop length detection
	  and write max2 IFrame
	 */
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropSecond)
	{
		pContext->id.gopCounter++;

		if(pContext->id.frames[max2].position - prev != gopLength)
		{
			pContext->id.gopMisses++;
		}
		prev = pContext->id.frames[max2].position;

	}

	if (!dropSecond)
	{
		recordIFrame(pContext,
					 pContext->id.frames[max2].start,
					 pContext->id.frames[max2].time,
					 pContext->id.frames[max2].position,
					 pContext->id.frames[max2].size);
	}
	
	/*
	  Correction #8
	  PreConditions: 
		GopLength is known
		Last I-Frame in previous gop is known
		The second I-Frame was not dropped
	  Description:
		next gopLength down is within this second
		so add it
	*/
	if(gopLength > 0 &&
	   prev != META_INVALID_FRAME_POSITION &&
	   !dropSecond)
	{
		newIFrameIndex = max2 + gopLength;
		if(newIFrameIndex < pContext->id.nextFrameIndex)
		{	
			META_PRINT_0  (iframeDebug, "meta_ifd handleTwoBiggest: Correction #8 (add)");

			recordIFrame(pContext,
						 pContext->id.frames[newIFrameIndex].start,
						 pContext->id.frames[newIFrameIndex].time,
						 pContext->id.frames[newIFrameIndex].position,
						 pContext->id.frames[newIFrameIndex].size);

			pContext->id.gopCounter++;; 
			prev = pContext->id.frames[newIFrameIndex].position;
		}
	}

	pContext->id.previousGopIFramePosition = prev;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * detectIFrames -- general I-Frame detection function
 *
 * This function is in charge of the I-Frame detection procedure
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		pusiPacket		packet number of the PUSI received by the rasp
 *		pusiTime		the time of the PUSI received by the rasp
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS detectIFrames   (DETECTION_CONTEXT  *pContext,
									META_PACKET_NUM		pusiPacket,
									META_TIME		    pusiTime)
{
	XI64					frameSize64;
	long					dummy;
	unsigned short			max1;
	unsigned short			max2;
	unsigned short			selectedMax;
	FRAME_TYPE				newFrame;

	/* 
	  Make sure that we have a valid previous pusi 
	 */
	if (!MetaUtlTestInvalidUI64(&pContext->id.previousPusiPacketNum))
	{
		/* 
		  Calculate the frame size (frameSize = thisPusiPacket - previousPusiPacket)
		 */
		XI64Sub(&frameSize64, &pusiPacket, &pContext->id.previousPusiPacketNum);
		XI64GetLong(&frameSize64, &dummy, &(newFrame.size));

		newFrame.position = (unsigned short) pContext->id.frameCounter;
		newFrame.start    = pContext->id.previousPusiPacketNum;
		newFrame.time     = pContext->id.previousPusiTime;

		pContext->id.frames[pContext->id.nextFrameIndex] = newFrame;

		META_PRINT_2  (iframeDebug, "meta_ifd detectIFrames: Got frame of size %d at position %d.",
			  newFrame.size,pContext->id.frameCounter);	

		pContext->id.frameCounter++;
		pContext->id.nextFrameIndex++;

		/* 
		  Have we reached enough frames in order to determine which one's are I-Frames?
		 */
		if (pContext->id.nextFrameIndex % pContext->id.detectionPeriod == 0)
		{
			/* 
			  Get the two biggest frames
			*/
			if (getTwoBiggestFrames(pContext->id.frames, pContext->id.nextFrameIndex, compareFrameTypeBySize, &max1, &max2) == META_SUCCESS)
			{

				/* 
				  Check whether the two max values are too far apart - 
				  and drop the lower one if so
				 */
				if(isAlmostEqual(pContext->id.frames[max1].size, pContext->id.frames[max2].size,4))
				{ 
					handleTwoBiggest(pContext, max1, max2);
				}
				else
				{
					if (compareFrameTypeBySize(&pContext->id.frames[max1], &pContext->id.frames[max2]) > 0)
					{
						selectedMax = max1;
					}
					else
					{
						selectedMax = max2;
					}
					handleOneBiggest(pContext, selectedMax);
				}
			}

			/* 
			  Zero out the frame array for the next detection period
			 */
			pContext->id.nextFrameIndex = 0;
		}
		
	}
	pContext->id.previousPusiPacketNum = pusiPacket;
	pContext->id.previousPusiTime = pusiTime;
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * handlePusi -- Handles the PUSI event received from the rasp
 *
 * This function basicly acts as a mediator between the rasp notification function
 * and the different detection process functions.
 * handlePusi will activate the different detection proccesses.
 *
 * INPUTS
 *		pContext		-> the Detection Context 
 *		pusiPacket		packet number of the PUSI received by the rasp
 *		pusiTime		the time of the PUSI received by the rasp
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *
 ******************************************************************************/
static META_STATUS handlePusi  (DETECTION_CONTEXT  *pContext,
								META_PACKET_NUM		pusiPacket,
								META_TIME			pusiTime)
{

	/* 
	  If Pes per gop was detected - don't try to detect the length of the gop or I-Frames
	 */
	switch (pContext->st.streamType)
	{
		case STREAM_TYPE_PES_PER_FRAME:
		case STREAM_TYPE_INITIAL:		
		{
			detectGopLength(pContext, pusiPacket);
			detectIFrames(pContext, pusiPacket, pusiTime);
			break;
		}
		case STREAM_TYPE_PES_PER_GOP:
		{
			recordIFrame(pContext, pusiPacket, pusiTime, 0, 0);
			break;
		}
		case STREAM_TYPE_UNKNOWN:
		{
			/* Should not be reached */
			META_PRINT_0  (META_MESSAGE_FATAL, "meta_ifd handlePusi STREAM_TYPE_UNKNOWN unexpected");
		}

		default:
			META_PRINT_1  (META_MESSAGE_FATAL, "meta_ifd handlePusi: unknown stream type (%d)", pContext->st.streamType);
	}	

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getContextByMeta -- get Metadata's Detection Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned.
 *
 * INPUTS
 *		contextHandle		the Metadata Context Handle
 *
 * OUTPUTS
 *		returns			META_SUCCESS if successful,
 *						failure status if an error occurred
 *		ppContext			-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByMeta	(META_CONTEXT			contextHandle,
									 DETECTION_CONTEXT		  **ppContext)
{
	DETECTION_CONTEXT	   *pContext;

	/*
	  Look for a Detection Context with the specified Metadata Context Handle.
	  If found, return it.
	 */
	for (pContext = &DetectContext[0];
		 pContext < &DetectContext[META_MAX_CONTEXTS];
		 pContext++)
	{
		if (pContext->contextHandle == contextHandle)
		{
			*ppContext = pContext;
			return(META_SUCCESS);
		}
	}

	/*
	  Context not found, return error status.
	 */
	*ppContext = NULL;
	return(META_FAIL_INVALID_CONTEXT);
}

/******************************************************************************
 *
 * isAlmostEqual -- checks whether two values are 'almost' equal
 *
 * This function accepts a accuracy fraction and checks if the lower value
 * is at the most smaller by 1/fraction of the higher value
 *
 * INPUTS
 *		a					the first value
 *		b					the second value
 *		fraction			the fraction to be used (see function description above)
 *
 * OUTPUTS
 *		returns			XTRUE		-  if values are almost equal
 *						XFALSE		-  if not
 *
 ******************************************************************************/
static XBOOL isAlmostEqual (unsigned int first, 
							unsigned int second, 
							unsigned int fraction)
{
	unsigned int absDiff = MAX(first,second) - MIN(first,second);
	/*
	  Check for division by 0
	*/
	if (fraction == 0)
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_ifd isAlmostEqual division by 0");
		return(XFALSE);
	}

	if (absDiff  <= MAX(first,second)/fraction)
		return(XTRUE);
	else
		return(XFALSE);
}

/******************************************************************************
 *
 * getMin -- returns the minimum value using a compare function
 *
 * INPUTS
 *		pFirst					-> the first value
 *		pSecond					-> the second value
 *		compareFunction     a compare function 
 *
 * OUTPUTS
 *		returns			pFirst		->  if pFirst is the min value
 *						pSecond		->  if pSecond is the min value
 *
 ******************************************************************************/
static void *getMin			(void				*pFirst, 
							 void				*pSecond, 
							 COMPARE_FUNCTION	 compareFunction)
{
	return(compareFunction(pFirst,pSecond)<0 ? pFirst : pSecond);
}

/******************************************************************************
 *
 * getMax -- returns the maximum value using a compare function
 *
 * INPUTS
 *		pFirst				-> the first value
 *		pSecond				-> the second value
 *		compareFunction     a compare function 
 *
 * OUTPUTS
 *		returns			pFirst	-  if pFirst is the max value
 *						pSecond	-  if pSecond is the max value
 *
 ******************************************************************************/

static void *getMax			(void				*pFirst, 
							 void				*pSecond, 
							 COMPARE_FUNCTION	 compareFunction)
{
	return(compareFunction(pFirst,pSecond)>0 ? pFirst : pSecond);
}

/******************************************************************************
 *
 * getTwoBiggestFrames -- returns the two biggest frames in the frame array 
 *						  using a compare function
 *
 * NOTE 
 *      This function assumes that arraySize >= 2
 *
 * INPUTS
 *		frameArray			the frame array to be scanned
 *		arraySize			number of frames in the array 
 *		compareFunction		the compare function
 *
 *
 * OUTPUTS
 *		returns		META_SUCCESS if successful,
 *					failure status if an error occurred
 *					pMax1	-> one of the two maximums indecies in to the array
 *					pMax2	-> the other maximum indecies in to the array
 *		
 *
 ******************************************************************************/
static META_STATUS getTwoBiggestFrames  ( FRAME_TYPE		*frameArray,
										  unsigned short	 arraySize,
										  COMPARE_FUNCTION	 compareFunction, 
			 							  unsigned short	*pMax1,
										  unsigned short	*pMax2)
{
	unsigned short i;
	unsigned short tempMax;
	unsigned short low;

	/*
	 It is assumed that there at least 2 frames in the array 
	 */
	if (arraySize < 2)
	{
		META_PRINT_1  (moduleDebug, "meta_ifd getTwoBiggestFrames unexpected: arraySize=%d (<2)", arraySize);
		return(META_FAIL_INTERNAL);
	}
	*pMax1 = 0;
	*pMax2 = 1;

	for (i=2; i< arraySize; i++)
	{
		/* 
		 sets max1 and max2 to the two largest frames of max1, max2 & i
		*/
		if (compareFunction(&(frameArray[*pMax1]),&(frameArray[*pMax2])) < 0)
		{
			tempMax = *pMax2;
			low  = *pMax1;
		}
		else
		{
			tempMax = *pMax1;
			low  = *pMax2;
		}

		if (compareFunction(&(frameArray[i]), &(frameArray[low])) < 0)
		{
			*pMax2 = low;
		}
		else
		{
			*pMax2 = i;
		}

		*pMax1 = tempMax;
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * getBiggestTwoOfThree -- returns the two biggest values of three using a compare function
 *
 * INPUTS
 *		pFirst				-> the first value to be compared
 *		pSecond				-> the second value to be compared
 *		pThird				-> the third value to be compared
 *		compareFunction		compare function
 *
 * OUTPUTS
 *		returns			META_SUCCESS - Always
 *						ppMax1	 -> one of the two maximums indecies in to the array
 *						ppMax2	 -> the other maximum indecies in to the array
 *
 ******************************************************************************/
static META_STATUS getBiggestTwoOfThree	(void				*pFirst, 
										 void				*pSecond, 
										 void				*pThird, 
										 COMPARE_FUNCTION	 compareFunction, 
										 void				**ppMax1, 
										 void				**ppMax2)
{
	if (compareFunction(pFirst,pSecond) > 0)
	{
		*ppMax1 = pFirst;

		if (compareFunction(pSecond,pThird) > 0)
		{
			*ppMax2 = pSecond;
		}
		else 
		{
			*ppMax2 = pThird;
		}
	}
	else
	{
		*ppMax1 = pSecond;

		if (compareFunction(pFirst,pThird) > 0)
		{
			*ppMax2 = pFirst;
		}
		else 
		{
			*ppMax2 = pThird;
		}
	}
	return(META_SUCCESS);
}

/******************************************************************************
 *
 * compareFrameTypeBySize -- compares two frames by size
 *
 * INPUTS
 *		pFirst				-> the first frame
 *		pSecond				-> the second frame
 *
 * OUTPUTS
 *		returns			> 0  -  if pFirst > pSecond
 *						< 0  -  if pFirst < pSecond
 *						= 0  -  if pFirst = pSecond
 *						
 ******************************************************************************/
static int compareFrameTypeBySize (void *pFirst, 
								   void *pSecond)
{
	return(((FRAME_TYPE *)pFirst)->size - ((FRAME_TYPE *)pSecond)->size);
}

/******************************************************************************
 *
 * compareFrameTypeByStart -- compares two frames by starting packet number
 *
 * INPUTS
 *		pFirst				-> the first frame
 *		pSecond				-> the second frame
 *
 * OUTPUTS
 *		returns			> 0  -  if first > second
 *						< 0  -  if first < second
 *						= 0  -  if first = second
 *						
 ******************************************************************************/
static int compareFrameTypeByStart (void *pFirst, 
									void *pSecond)
{
	if (XI64Equal(&((FRAME_TYPE *)pFirst)->start , &((FRAME_TYPE *)pSecond)->start))
		return(0);
	if (XI64GE(&((FRAME_TYPE *)pFirst)->start , &((FRAME_TYPE *)pSecond)->start))
		return(1);
	return(-1);
}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaDetectContextStat	(META_CONTEXT		contextHandle,
									 int				fullStat)
{
	META_STATUS				status;
	DETECTION_CONTEXT 	   *pContext;
	MASTER_CONTEXT_INFO		masterConInfo;

	
	/*	get master context info - 
		to extract the action type for this context */
	status = MetaUtlGetMasterContextInfo(
										contextHandle, 
										XTRUE, 
										&masterConInfo);

	if(status == META_SUCCESS)
	{
		/* if progressive download - should not print status */
		if(masterConInfo.actionType == META_ACTION_TYPE_PDL)
		{
			return(META_SUCCESS);
		}

		/* if broadcast download - should not print status */
		if (!META_ARE_FILES_USED_IN_REC(masterConInfo.actionType))
		{
			return(META_SUCCESS);
		}
	}
	
	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Get the Context, returning failure on error.
	 */
	switch (status = getContextByMeta(contextHandle, &pContext))
	{
	case META_SUCCESS:
		break;
	case META_FAIL_INVALID_CONTEXT:
		META_PRINT_1  (moduleDebug, "MetaDetectContextStat: Not active for context %#x.",
					  contextHandle);
		return(META_SUCCESS);
	default:
		return(status);
	}

	META_PRINT_1  (moduleDebug, "MetaDetectContextStat: context %#x", contextHandle);
	META_PRINT_1  (moduleDebug, "   Stream type detection=%s",
				  STREAM_TYPE_STR[pContext->st.streamType]);


	META_PRINT_0  (gopDebug, "   Constant values:");

	META_PRINT_1  (gopDebug, "	 MIN_GOP_LENGTH                 %d", MIN_GOP_LENGTH);
	META_PRINT_1  (gopDebug, "	 MAX_GOP_LENGTH                 %d", MAX_GOP_LENGTH);
	META_PRINT_1  (gopDebug, "	 PPG_HIGH_LIMIT                 %d", STREAM_TYPE_DETECTION_PPG_HIGH_LIMIT);
	META_PRINT_1  (gopDebug, "	 PPF_LOW_LIMIT                  %d", STREAM_TYPE_DETECTION_PPF_LOW_LIMIT );
	META_PRINT_1  (gopDebug, "	 PPF_HIGH_LIMIT                 %d", STREAM_TYPE_DETECTION_PPF_HIGH_LIMIT );
	META_PRINT_1  (gopDebug, "	 MAX_TIME_PERIOD_BEFORE_TRANS   %d", MAXIMUM_TIME_PERIOD_BEFORE_TRANSITION);
	META_PRINT_1  (gopDebug, "	 STREAM_TYPE_DETECTION_INTERVAL %d", STREAM_TYPE_DETECTION_INTERVAL);
	META_PRINT_1  (gopDebug, "	 GOP_LENGTH_DETECTION_GOP_COUNT %d", GOP_LENGTH_DETECTION_GOP_COUNT);

	if (pContext->st.streamType == STREAM_TYPE_INITIAL || 
		pContext->st.streamType == STREAM_TYPE_PES_PER_FRAME)
	{
	    META_PRINT_0  (gopDebug, "   Gop length detection: ");
		META_PRINT_1  (gopDebug, "     detected gop length=%d",
				  pContext->gl.gopLength);
		META_PRINT_1  (gopDebug, "     gop counter        =%d",
				  pContext->gl.gopCounter);
		META_PRINT_1  (gopDebug, "     frame counter      =%d",
				  pContext->gl.frameCounter);

		META_PRINT_0  (iframeDebug, "   I-Frame detection: ");
		META_PRINT_1  (iframeDebug, "     detection period   =%d",
					  pContext->id.detectionPeriod);
		META_PRINT_1  (iframeDebug, "     frame counter      =%d",
					  pContext->id.frameCounter);
		META_PRINT_2  (iframeDebug, "     gop misses/counter =%d/%d",
					  pContext->id.gopMisses, pContext->id.gopCounter);
	}
	return(META_SUCCESS);
}
