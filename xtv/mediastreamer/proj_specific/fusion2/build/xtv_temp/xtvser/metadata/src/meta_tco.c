/******************************************************************************
 *
 * meta_tco.c -- Metadata Indexer support for DirecTV Time Code.
 * 
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 $Date: $
 *					 $Revision: $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"$Workfile: Meta_tco.c $"

static const char *helloString		= FILE_NAME;

#include <stddef.h>
#include <string.h>
#include <stdio.h>		/* for codeStructToString */
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_stb.h"
#include "meta_rsp.h"
#include "meta_sup.h"
#include "meta_var.h"
#include "meta_npt.h"
#include "meta_stb.h"

#define TIME_CODE_LENGTH	4		/* Time Code stored in 4 bytes		*/
#define CONTENT_ID_LENGTH	0		/* Content ID not yet defined		*/

#define MAX_ASSIGN_START_OFFSET_MSEC	3000
#define MAX_DRIFT_MSEC					1000


/*
  Define the maximum number of Contents per recording.
 */
#define MAX_CONTENTS		1

/*
  Define various constants used in conversions.
 */
#define MSEC_PER_HOUR			(60 * 60 * 1000)
#define MSEC_PER_10MIN			(10 * 60 * 1000)

/*
  Define the META_NPT_TIMECODE_ASGN fields that may be present in an Time Code
  Descriptor that we read.
 */
enum
{
	FIELD_NPT_TIME_CODE = STRUCT_FIELD_VAR_BASE,
	FIELD_NPT_ACTIVE = STRUCT_FIELD_INT_BASE,
	FIELD_NPT_FRAME_RATE = STRUCT_FIELD_OPT_BASE
};

typedef struct
{
	META_NPT_CONT_NAME_BUF		varNameBuf;
	META_VARIABLE				contentVar;
	TIMECODE_STRUCT				timeCodeStruct;
	META_TIME					assignTime;
	META_TIME					timeCodeMsec;
	META_TIME					maxDrift;
	unsigned int				packetsReceived;
	unsigned int				assignments;
	XUCHAR						frame_rate;
} CONTENT_DESC;

typedef struct
{
	META_CONTEXT				masterConHandle;
	XCONNECTION					recordConnection;
	META_GROUP					contentGroup;
	int                         numDetectedTimeCode;
	int                         numAssignedTimeCode;
	CONTENT_DESC				aContentDesc[MAX_CONTENTS];
} TCO_MASTER_CONTEXT;


/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT				masterConHandle,
								 XCONNECTION				connectionHandle,
								 META_FILE_DIR				directoryHandle);

static void stopRecordNotify	(META_CONTEXT				masterConHandle);


static META_STATUS frameRateProperties  (XULONG  *framesPerSecond,
									     XULONG  *dropFrameAdjustement,
									     TCO_FRAME_RATE   frameRate);


static META_STATUS timeCodeToStruct	(const NPT_TIMECODE_PTR		pTimeCode,
									 TIMECODE_STRUCT		   *pTimeCodeStruct);

static META_STATUS structToTimeCode	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
									 TCO_FRAME_RATE             frameRate,
									 NPT_TIMECODE_PTR			pTimeCode);

static META_STATUS codeStructToMsec	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
									 TCO_FRAME_RATE             frameRate, 
									 META_TIME				   *pTimeMsec);

static META_STATUS msecToCodeStruct	(META_TIME					timeMsec,
									 TCO_FRAME_RATE             frameRate,
									 TIMECODE_STRUCT		   *pTimeCodeStruct);

static int compareTimeCodes	(NPT_TIMECODE_PTR			pTimeCode1,
							 NPT_TIMECODE_PTR			pTimeCode2);

static char *codeStructToString	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
								 META_NPT_CODE_STRING		timeCodeString);

static META_STATUS getContentDesc	(TCO_MASTER_CONTEXT		   *pMasterContext,
									 NPT_CONTENT_ID_PTR			pContentId,
									 CONTENT_DESC			  **ppContent);

static META_STATUS getContentVarName	(NPT_CONTENT_ID_PTR			pContentId,
										 META_NPT_CONT_NAME_BUF		varNameBuf);

static META_STATUS assignTimeCodeValue	(TCO_MASTER_CONTEXT			   *pMasterContext,
										 CONTENT_DESC			   *pContent,
										 const NPT_TIMECODE_PTR		pTimeCode,
										 TCO_FRAME_RATE             frameRate, 
										 META_PACKET_NUM			assignPacket);

static META_STATUS valueToAssignDesc	(const XUCHAR			   valueBuffer[],
										 META_NPT_TIMECODE_ASGN	   *pAssignDesc);

static META_STATUS getContextByMeta	(META_CONTEXT				contextHandle,
									 TCO_MASTER_CONTEXT		  **ppMasterContext);


/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;

static const char				   *contentGroupName = "nptContentGroup";

/*
  Define a format string for codeStructToString to store the Time Code as a
  string.  An error results if the string generated will be too long for the
  META_NPT_CODE_STRING type.
 */
static const char				   *TimeCodeStringFormat = "%02u:%02u:%02u:%02u";

#if (META_NPT_CODE_STRING_LEN < 12)   /* TimeCodeStringFormat: 12-char string */
#error TimeCodeStringFormat string too long for META_NPT_CODE_STRING!
#endif

/*
  These variables specify
	- how long after the start of the recording we can adjust the first
	  Assignment to be for the start; and
	- how much Time Code drift to allow before we make a new Assignment.
 */
static META_TIME					MaxTimeToAssignStart;
static META_TIME					MaxTimeCodeDrift;

static TCO_MASTER_CONTEXT					TcoMasterContext[META_MAX_CONTEXTS];

/*
  Define the META_NPT_TIMECODE_ASGN fields that we store in an NPT Descriptor, and a buffer
  for the corresponding MSB header to be recorded.
 */
static META_NPT_TIMECODE_ASGN		DummyAssignDesc;
static const STRUCT_FIELD_DESC		nptFieldDescs[] =
{
	{FIELD_NPT_TIME_CODE,	sizeof(DummyAssignDesc.timeCode),	offsetof(META_NPT_TIMECODE_ASGN, timeCode)},
	{FIELD_NPT_ACTIVE,		sizeof(DummyAssignDesc.active),		offsetof(META_NPT_TIMECODE_ASGN, active)},
	{FIELD_NPT_FRAME_RATE,	sizeof(DummyAssignDesc.frame_rate),	offsetof(META_NPT_TIMECODE_ASGN, frame_rate)},
	{META_NULL_HANDLE,0,0}
};
static XUCHAR			nptMsbHeadBuffer[10];
static unsigned int		nptMsbHeadLength;
static unsigned int		nptMsbValueLength;


/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaNptInit -- module initialization
 *
 * This function is called by the NPT Monitor, as part of XTV Services
 * (Metadata) startup, to initialize the platform-specific portions of Time Code
 * support.  This involves initialization of static data within this module, and
 * returning platform-specific parameters to the NPT Monitor.
 *
 * INPUTS
 *		pTimeCodeLength			-> buffer to contain Time Code length
 *		pContentIdLength		-> buffer to contain Content ID length
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeCodeLength			length of Time Code, in bytes
 *		pContentIdLength		length of Content ID, in bytes
 *
 ******************************************************************************/

META_STATUS MetaNptInit	(unsigned int			   *pTimeCodeLength,
						 unsigned int			   *pContentIdLength)
{
	META_STATUS					metaStatus;
	TCO_MASTER_CONTEXT		   *pMasterContext;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pMasterContext = &TcoMasterContext[0];
		 pMasterContext < &TcoMasterContext[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		pMasterContext->masterConHandle	= META_NULL_HANDLE;
	}

	/*
	  Define Time Code parameters.
	 */
	XI64SetLong(&MaxTimeToAssignStart, 0, MAX_ASSIGN_START_OFFSET_MSEC);
	XI64SetLong(&MaxTimeCodeDrift, 0, MAX_DRIFT_MSEC);

	/*
	  Create an NPT Descriptor MSB Header for recording.
	 */
	if ((metaStatus = MetaUtlStructToMsbHead(nptFieldDescs,
											 nptMsbHeadBuffer,
											 sizeof(nptMsbHeadBuffer),
											 &nptMsbHeadLength,
											 &nptMsbValueLength)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	nptMsbValueLength += nptMsbHeadLength + 1;

	/*
	  Now register for notification of Start and Stop of Recording and Playback.
	 */
	if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	
	/*
	  Return the platform-specific parameters to the caller.
	 */
	if (pTimeCodeLength)
	{
		*pTimeCodeLength = TIME_CODE_LENGTH;
	}
	if (pContentIdLength)
	{
		*pContentIdLength = CONTENT_ID_LENGTH;
	}
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaNptContentGroupName -- get Content Group name
 *
 * This function is called, by the NPT Monitor, to return the name of the Group
 * containing the Content Variables.
 *
 * INPUTS
 *		ppContGroupName			-> variable to be loaded with pointer to name
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		ppContGroupName			-> name to be passed to MetaGetGroupHandle
 *
 ******************************************************************************/

META_STATUS MetaNptContentGroupName	(const char				  **ppContGroupName)
{

	*ppContGroupName = contentGroupName;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaNptContentVarName -- get a Content's Variable name
 *
 * This function returns the name of a Metadata Variable corresponding to a
 * specified set of content.  It does this by calling a local function.
 *
 * INPUTS
 *		pContentId				NPT Content being recorded or played
 *		contentName				-> buffer for storing pContentId Variable's name
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		contentName				contains pContentId Variable's name
 *
 ******************************************************************************/

META_STATUS MetaNptContentVarName	(NPT_CONTENT_ID_PTR			pContentId,
									 META_NPT_CONT_NAME_BUF		contentName)
{

	return(getContentVarName(pContentId, contentName));
}

/******************************************************************************
 *
 * MetaNptValueToStruct -- convert Time Code Assignment Value to structure
 *
 * This function converts a Time Code Assignment Value to an
 * META_NPT_TIMECODE_ASGN structure.
 *
 * INPUTS
 *		pValue					-> Time Code Assignment Value
 *		pStruct					-> structure to be loaded
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pStruct					has been loaded with the Assignment data
 *
 ******************************************************************************/

META_STATUS MetaNptValueToStruct	(const XUCHAR			   *pValue,
									 META_NPT_TIMECODE_ASGN	   *pStruct)
{

	return(valueToAssignDesc(pValue, pStruct));
}


/******************************************************************************
 *
 * MetaNptCompareCodes -- compare two Time Codes
 *
 * This function compares two Time Codes, returning a result indicating their
 * chronological relationship.  A local function does the actual work.
 *
 * INPUTS
 *		pTimeCode1				-> first Time Code
 *		pTimeCode2				-> second Time Code
 *		pResult					-> variable to be loaded with comparison result
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pResult					< 0 if pTimeCode1 is before pTimeCode2
 *								= 0 if pTimeCode1 and pTimeCode2 are identical
 *								> 0 if pTimeCode1 is after pTimeCode2
 *
 ******************************************************************************/

META_STATUS MetaNptCompareCodes	(NPT_TIMECODE_PTR			pTimeCode1,
								 NPT_TIMECODE_PTR			pTimeCode2,
								 int					   *pResult)
{

	*pResult = compareTimeCodes(pTimeCode1, pTimeCode2);
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaNptCodeToMsec -- convert Time Code to milliseconds
 *
 * This function converts a Time Code to an offset in milliseconds, using a base
 * Time Code for which the offset is known.
 *
 * INPUTS
 *		pBaseStruct			    -> base assignment structure
 *		baseTimeMsec			base Time Code's offset in milliseconds
 *		pTimeCode				-> Time Code to be converted
 *		pTimeMsec				-> variable to contain converted pTimeCode
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pTimeMsec				pTimeCode converted to milliseconds
 *
 ******************************************************************************/

META_STATUS MetaNptCodeToMsec	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIMECODE_PTR			pTimeCode,
								 NPT_TIME_MSEC			   *pTimeMsec)
{
	META_STATUS					metaStatus;
	TIMECODE_STRUCT				timeCodeStruct;
	META_TIME					baseTimeCodeMsec;

	/*
	  First convert both Time Codes to milliseconds.
	 */
	if ((metaStatus = timeCodeToStruct(&pBaseStruct->timeCode[0],
									   &timeCodeStruct)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = codeStructToMsec(&timeCodeStruct,
									   pBaseStruct->frame_rate,	
									   &baseTimeCodeMsec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = timeCodeToStruct(pTimeCode,
									   &timeCodeStruct)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = codeStructToMsec(&timeCodeStruct,
									   pBaseStruct->frame_rate,	
									   pTimeMsec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Now find the millisecond difference between the Time Codes, and add that
	  to the base.
	 */
	XI64Sub(pTimeMsec, pTimeMsec, &baseTimeCodeMsec);
	XI64Add(pTimeMsec, pTimeMsec, &baseTimeMsec);

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaNptMsecToCode -- convert milliseconds to Time Code
 *
 * This function converts an offset in milliseconds to a Time Code, using a base
 * Time Code for which the offset is known.  If no base Time Code is supplied,
 * zero is assumed.
 *
 * INPUTS
 *		pBaseTimeCode			-> base assignment structure
 *		baseTimeMsec			base Time Code's offset in milliseconds
 *		timeMsec				-> offset in milliseconds to be converted
 *		pTimeCode				-> buffer to contain converted timeMsec
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pTimeCode				timeMsec converted to a Time Code
 *
 ******************************************************************************/

META_STATUS MetaNptMsecToCode	(META_NPT_TIMECODE_ASGN	   *pBaseStruct,
								 NPT_TIME_MSEC				baseTimeMsec,
								 NPT_TIME_MSEC				timeMsec,
								 NPT_TIMECODE_PTR			pTimeCode)
{
	META_STATUS					metaStatus;
	TIMECODE_STRUCT				timeCodeStruct;
	META_TIME					baseTimeCodeMsec;

	/*
	  First convert the Base Time Code to milliseconds.
	 */
	if ((metaStatus = timeCodeToStruct(&pBaseStruct->timeCode[0],
									   &timeCodeStruct)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = codeStructToMsec(&timeCodeStruct,
									   pBaseStruct->frame_rate,		
									   &baseTimeCodeMsec)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	
	
	/*
	  Now find the millisecond difference between the times, and add that to the
	  base.
	 */
	XI64Sub(&timeMsec, &timeMsec, &baseTimeMsec);
	XI64Add(&timeMsec, &timeMsec, &baseTimeCodeMsec);

	/*
	  Finally, convert the milliseconds to a Time Code.
	 */
	if ((metaStatus = msecToCodeStruct(timeMsec,
									   pBaseStruct->frame_rate,	
									   &timeCodeStruct)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = structToTimeCode(&timeCodeStruct,
									   pBaseStruct->frame_rate,	
									   pTimeCode)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	return(META_SUCCESS);
}




/******************************************************************************
 *
 * MetaNptTimeCodeString -- convert Time Code to string
 *
 * This function converts a Time Code to a printable ASCII string suitable for
 * inclusion in a debug message.
 *
 * INPUTS
 *		pTimeCode				-> Time Code to be converted
 *		timeCodeString			-> buffer in which to store the string
 *
 * OUTPUTS
 *		returns				-> timeCodeString
 *		timeCodeString			the string
 *
 ******************************************************************************/

char *MetaNptTimeCodeString	(NPT_TIMECODE_PTR			pTimeCode,
							 META_NPT_CODE_STRING		timeCodeString)
{
	META_STATUS					metaStatus;
	TIMECODE_STRUCT				timeCodeStruct;

	/*
	  First convert the Time Code to a structure.  On error, return a null
	  string.
	 */
	if ((metaStatus = timeCodeToStruct(pTimeCode,
									   &timeCodeStruct)) != META_SUCCESS)
	{
		*timeCodeString = '\0';
		return(timeCodeString);
	}

	/*
	  Now convert the structure to a string, and return it.
	 */
	return(codeStructToString(&timeCodeStruct, timeCodeString));
}

/******************************************************************************
 *
 * MetaNptProcessTimeCode -- assign a new value for Time code if there's need
 *
 * This function receives a Time code data and check out if there is need 
 * to make a new assignment.
 *
 * INPUTS
 *		
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		
 *
 ******************************************************************************/

META_STATUS MetaNptProcessTimeCode (META_CONTEXT				contextHandle,
					                const TIMECODE_STRUCT	   *pTimeCodeStruct,
									NPT_CONTENT_ID_PTR			pContentId,
									const META_RASP_EVENT	   *pMetaRaspEvent,
									TCO_FRAME_RATE              frameRate)
{

	META_STATUS                 metaStatus;
	
	TCO_MASTER_CONTEXT		   *pMasterContext;
	CONTENT_DESC			   *pContent;
	XUCHAR                      pTimeCode[TIME_CODE_LENGTH];
	META_TIME					timeCodeMsec;
	META_TIME					assignTime;
	META_TIME					timeCodeChange;
	META_TIME					assignTimeChange;
	META_PACKET_NUM				assignPacket;
	META_HEX64					hex64Buffer;
	META_HEX64					hex64Buffer2;
	META_NPT_CODE_STRING		codeStringBuffer;
	TIMECODE_STRUCT				timeCodeStruct;

	int							positiveDeviation;
	
	META_ENSURE_MASTER(contextHandle);


	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(contextHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco MetaNptProcessTimeCode can't find Descriptor for Context %u!",
					 contextHandle);
		return(META_FAILURE);
	}

	pMasterContext->numDetectedTimeCode ++;
	
	timeCodeStruct = *pTimeCodeStruct;
	
	/* Initialize 'pTimeCode' by the received time code struct. 
	   In the case that's not the first time code or it's the first
	   time code but too far from the start of the recording, 'pTimeCode'
	   won't change.
	*/

	if ((metaStatus = structToTimeCode(&timeCodeStruct,
									   frameRate,
									   pTimeCode)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/* Convert the received time code struct into msec */
	if ((metaStatus = codeStructToMsec(&timeCodeStruct,
									   frameRate,	
									   &timeCodeMsec)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Get the Descriptor for the Content.
	 */
	if ((metaStatus = getContentDesc(pMasterContext,
									 pContentId,
									 &pContent)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco MetaNptProcessTimeCode  can't find Descriptor for Content!",
			         contextHandle);
		return(0);
	}


	/*
	  If this is the first Time Code for this Content, check whether it's close
	  enough to the start of the recording.  If so, make an adjusted assignment
	  at the start.
	 */
	assignTime		= pMetaRaspEvent->time;
	assignPacket	= pMetaRaspEvent->packetNumber;
	if (pContent->packetsReceived++ == 0)
	{
		if (XI64GE(&MaxTimeToAssignStart, &assignTime))
		{
			MetaUtlPrintf(moduleDebug, "meta_tco MetaNptProcessTimeCode(c=%x,t=%s): code=%s -> start.",
						  contextHandle,
						  MetaUtlXi64ToHex(assignTime, hex64Buffer),
						  codeStructToString(&timeCodeStruct, codeStringBuffer));
			XI64Sub(&timeCodeMsec, &timeCodeMsec, &assignTime);
			if ((metaStatus = msecToCodeStruct(timeCodeMsec,
											   frameRate,
											   &timeCodeStruct)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			if ((metaStatus = structToTimeCode(&timeCodeStruct,
											   frameRate,
											   pTimeCode)) != META_SUCCESS)
			{
				return(metaStatus);
			}
			XI64SetLong(&assignTime, 0, 0);
			XI64SetLong(&assignPacket, 0, 0);
		}
	}
	
	/*
	  If this is not the first Time Code for this Content, check the deviation
	  from the base.  If the deviation is insignificant, keep the base.
	 */
	else
	{
		XI64Sub(&timeCodeChange, &timeCodeMsec, &pContent->timeCodeMsec);
		XI64Sub(&assignTimeChange, &assignTime, &pContent->assignTime);
		positiveDeviation = XI64GE(&timeCodeChange, &assignTimeChange);
		if (positiveDeviation)
		{
			XI64Sub(&timeCodeChange, &timeCodeChange, &assignTimeChange);
		}
		else
		{
			XI64Sub(&timeCodeChange, &assignTimeChange, &timeCodeChange);
		}
		if (XI64GE(&MaxTimeCodeDrift, &timeCodeChange))
		{
			if (!XI64GE(&pContent->maxDrift, &timeCodeChange))
			{
				pContent->maxDrift = timeCodeChange;
			}
			MetaUtlPrintf(moduleDebug, "meta_tco MetaNptProcessTimeCode(c=%x,t=%s): dev=%c%s < max drift.",
					  contextHandle,
					  MetaUtlXi64ToHex(assignTime, hex64Buffer),
					  ((positiveDeviation) ? '+' : '-'),
					  MetaUtlXi64ToHex(timeCodeChange, hex64Buffer2));
			return(0);
		}
		MetaUtlPrintf(moduleDebug, "meta_tco MetaNptProcessTimeCode(c=%x,t=%s): dev=%c%s.",
					  contextHandle,
					  MetaUtlXi64ToHex(assignTime, hex64Buffer),
					  ((positiveDeviation) ? '+' : '-'),
					  MetaUtlXi64ToHex(timeCodeChange, hex64Buffer2));
		
	}

	/*
	  There is a discontinuity in the content, so assign a new value!
	 */
	MetaUtlPrintf(moduleDebug, "meta_tco MetaNptProcessTimeCode(c=%x,t=%s): code=%s.",
				  contextHandle,
				  MetaUtlXi64ToHex(assignTime, hex64Buffer),
				  codeStructToString(&timeCodeStruct, codeStringBuffer));
	pContent->timeCodeStruct	= timeCodeStruct;
	pContent->assignTime		= assignTime;
	pContent->timeCodeMsec		= timeCodeMsec;

	if ((metaStatus = assignTimeCodeValue(pMasterContext,
										  pContent,
										  pTimeCode,
										  frameRate,
										  assignPacket)) != META_SUCCESS)
	{
		return(0);
	}

	pMasterContext->numAssignedTimeCode ++;

	return(0);

}


/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startRecordNotify -- start processing for a recording
 *
 * This function is called at the start of Recording.  If there wasn't a Descriptor 
 * for this Context, one is initialized.  If there was one, the new mode is added.
 *
 * INPUTS
 *		contextHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is starting
 *		connectionHandle		Xconnection for the Record/Play
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void startRecordNotify	(META_CONTEXT				masterConHandle,
								 XCONNECTION				connectionHandle,
								 META_FILE_DIR				directoryHandle)
{
	
	META_STATUS					metaStatus;
	TCO_MASTER_CONTEXT			   *pMasterContext;
	CONTENT_DESC			   *pContent;

	MetaUtlPrintf(moduleDebug, "meta_tco startRecordNotify (con=%x, xcon=%u) ...",
				  masterConHandle,
				  connectionHandle);

	/*
	  Allocate and initialize a Context Descriptor.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco startNotify can't allocate Context %u!",
					  masterConHandle);
		return;
	}
	pMasterContext->masterConHandle		= masterConHandle;
	pMasterContext->contentGroup		= META_NULL_HANDLE;
	pMasterContext->recordConnection	= connectionHandle;
	pMasterContext->numDetectedTimeCode = 0;
	pMasterContext->numAssignedTimeCode = 0;
	for (pContent = &pMasterContext->aContentDesc[0];
		 pContent < &pMasterContext->aContentDesc[MAX_CONTENTS];
		 pContent++)
	{
		pContent->contentVar = META_NULL_HANDLE;
	}

}


/******************************************************************************
 *
 * stopRecordNotify -- stop processing for a recording
 *
 * This function is called at the end of Recording  It stops the corresponding 
 * processing for this Context.  If no other processing for the Context is 
 * active, the Descriptor is deallocated.
 *
 * INPUTS
 *		contextHandle			Metadata Context
 *		contextMode				indicates whether Record or Play is stopping
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void stopRecordNotify	(META_CONTEXT				masterConHandle)
{
	META_STATUS					metaStatus;
	TCO_MASTER_CONTEXT			   *pMasterContext;

	MetaUtlPrintf(moduleDebug, "meta_tco stopNotify (con=%x) ...",
				  masterConHandle);

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco stopNotify can't find Descriptor for Context %u!",
					  masterConHandle);
		return;
	}

	pMasterContext->masterConHandle = META_NULL_HANDLE;
	MetaUtlPrintf(moduleDebug, "meta_tco stopNotify deallocating Descriptor for Context %u.",
				  masterConHandle);

	return;
}

/******************************************************************************
 *
 * frameRateProperties -- return information about the frame rate.
 *
 
 * INPUTS
 *		frameRate    		the frame rate
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		framesPerSecond			-> the frame rate rounded to the near integer.
 *      dropFrameAdjustement    -> number of drop frames 
 *
 ******************************************************************************/

static META_STATUS frameRateProperties  (XULONG  *framesPerSecond,
									     XULONG  *dropFrameAdjustement,
									     TCO_FRAME_RATE   frameRate)
{
	META_STATUS  metaStatus = META_SUCCESS;

	switch(frameRate)
	{
		case TCO_FRAME_RATE_23_976:
		{
			*framesPerSecond = 24;
			*dropFrameAdjustement = 2;

			break;
		}

		case TCO_FRAME_RATE_29_97:
		{
			*framesPerSecond = 30;
			*dropFrameAdjustement = 2;
			
			break;
		}
		
		case TCO_FRAME_RATE_59_94:
		{
			*framesPerSecond = 60;
			*dropFrameAdjustement = 4;
			
			break;
		}

		case TCO_FRAME_RATE_24:
		{
			*framesPerSecond = 24;
			*dropFrameAdjustement = 0;
			
			break;
		}

		case TCO_FRAME_RATE_25:
		{
			*framesPerSecond = 25;
			*dropFrameAdjustement = 0;
			
			break;
		}
		case TCO_FRAME_RATE_30:
		{
			*framesPerSecond = 30;
			*dropFrameAdjustement = 0;
			
			break;
		}
		case TCO_FRAME_RATE_50:
		{
			*framesPerSecond = 50;
			*dropFrameAdjustement = 0;
			
			break;
		}
		case TCO_FRAME_RATE_60:
		{
			*framesPerSecond = 60;
			*dropFrameAdjustement = 0;
			
			break;
		}
		default:
		{
			/* 20051222: Oren's proposed patch for frame rate problem (Peter Y.): */
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco frameRateProperties: Frame rate is now %d!",
						  TCO_FRAME_RATE_29_97);
			*framesPerSecond = 30;
			*dropFrameAdjustement = 2;
			break;
			/* end patch 20051222 */
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco frameRateProperties: Invalid frame rate: %d!",
						  frameRate);
			metaStatus = META_FAILURE;
		}
		
	}

	return(metaStatus);
}

/******************************************************************************
 *
 * timeCodeToStruct -- convert a Time Code into a structure
 *
 * This function converts a Time Code into a structure of its component fields,
 * making them easier to manipulate.
 *
 * INPUTS
 *		pTimeCode				-> Time Code to convert
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeCodeStruct			-> structure containing pTimeCode's fields
 *
 ******************************************************************************/

static META_STATUS timeCodeToStruct	(const NPT_TIMECODE_PTR		pTimeCode,
									 TIMECODE_STRUCT		   *pTimeCodeStruct)
{
	META_STATUS					metaStatus;
	XULONG						timeCodeInteger;
	

	/*
	  First convert the Time Code to an integer.
	 */
	if ((metaStatus = MetaUtlMsbToInt((XUCHAR *) pTimeCode,
									  TIME_CODE_LENGTH,
									  &timeCodeInteger,
									  sizeof(timeCodeInteger))) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Then extract the fields from the Time Code.
	 */
	pTimeCodeStruct->hours		= (timeCodeInteger >> 19) & 0x1F;
	pTimeCodeStruct->minutes	= (timeCodeInteger >> 13) & 0x3F;
	pTimeCodeStruct->seconds	= (timeCodeInteger >> 6) & 0x3F;
	pTimeCodeStruct->pictures	= timeCodeInteger & 0x3F;


	return(META_SUCCESS);
}


/******************************************************************************
 *
 * structToTimeCode -- convert a Time Code structure to a Time Code
 *
 * This function assembles a Time Code from a structure containing its component
 * fields.
 *
 * INPUTS
 *		pTimeCodeStruct			-> structure containing Time Code's fields
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeCode				-> assembled Time Code
 *
 ******************************************************************************/

static META_STATUS structToTimeCode	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
									 TCO_FRAME_RATE             frameRate,	
									 NPT_TIMECODE_PTR		   pTimeCode)
{
	META_STATUS					metaStatus;
	XULONG						timeCodeInteger;

	/*
	  First combine the fields into an integer.
	 */
	timeCodeInteger	= (pTimeCodeStruct->hours	<< 19)	|
					  (pTimeCodeStruct->minutes	<< 13)	|
					  (pTimeCodeStruct->seconds	<< 6)	|
					   pTimeCodeStruct->pictures;

	/*
	  Then convert the integer to a Time Code .
	 */
	if ((metaStatus = MetaUtlIntToMsb(&timeCodeInteger,
									  (XUCHAR *) pTimeCode,
									  TIME_CODE_LENGTH)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Finally, set DFF and MRK in the Time Code, and return to the caller.
	 */
	if (frameRate == TCO_FRAME_RATE_29_97)
	{	
		((XUCHAR *) pTimeCode)[0] |= 1;
	}
	else
	{
		((XUCHAR *) pTimeCode)[0] |= 0;
	}

	((XUCHAR *) pTimeCode)[2] |= 0x10;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * codeStructToMsec -- convert a Time Code structure to milliseconds
 *
 * This function converts a Time Code, as stored in a structure, to units of
 * milliseconds.
 *
 * INPUTS
 *		pTimeCodeStruct			-> structure containing Time Code
 *		frameRate               the frame rate 	
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeMsec				-> equivalent of pTimeCodeStruct
 *
 ******************************************************************************/

static META_STATUS codeStructToMsec	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
									 TCO_FRAME_RATE             frameRate,
									 META_TIME				   *pTimeMsec)
{
	META_STATUS                 metaStatus;

	XULONG						msecULong;
	XULONG						frames;

	XULONG                      framesPerSecond;
	XULONG                      framesPerMinute;
	XULONG                      dropFrameAdjustement;
	XULONG                      framesPerDropMinute;
	XULONG                      framesPer10Minutes;
	
	XI64						frames64;

	META_NPT_CODE_STRING		codeStringBuffer;
	
	if ((metaStatus = frameRateProperties(&framesPerSecond,&dropFrameAdjustement,frameRate)) != META_SUCCESS)
	{
		return(metaStatus);
	}
		
	framesPerMinute = 60 * framesPerSecond;
	framesPerDropMinute = framesPerMinute - dropFrameAdjustement;
	framesPer10Minutes = framesPerMinute + 9 * framesPerDropMinute;


	/*
	  Check that each field has a legal value.
	 */
	if ((pTimeCodeStruct->hours		> 23) ||
		(pTimeCodeStruct->minutes	> 59) ||
		(pTimeCodeStruct->seconds	> 59) ||
		(pTimeCodeStruct->pictures	> (framesPerSecond - 1)) ||
		(((pTimeCodeStruct->minutes % 10) != 0) &&
		 (pTimeCodeStruct->seconds == 0) &&
		 (pTimeCodeStruct->pictures < dropFrameAdjustement)))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco codeStructToMsec: Invalid time code %s!",
					  codeStructToString(pTimeCodeStruct, codeStringBuffer));
		return(META_FAIL_INVALID_TIME);
	}


	/*
	  First convert the number of hours and tens of minutes; these are integral
	  multiples of the frame rate.
	 */
	msecULong = (pTimeCodeStruct->hours * MSEC_PER_HOUR) +
				((pTimeCodeStruct->minutes / 10) * MSEC_PER_10MIN);

	/*
	  Now convert the remaining time to frames.  For each minute after the first
	  ("minute 0"), adjust the number of frames by the Drop Frame amount.
	 */
	frames	= ((pTimeCodeStruct->minutes % 10) * framesPerDropMinute) +
			  (pTimeCodeStruct->seconds * framesPerSecond) +
			  pTimeCodeStruct->pictures;
			  
	/*
	  Convert the number of frames to milliseconds, add it to the previous
	  total, and return it to the caller.
	 */
	XI64SetLong(&frames64, 0, frames);
	XI64SetLong(pTimeMsec, 0, MSEC_PER_10MIN);
	XI64Mul(pTimeMsec, &frames64, pTimeMsec);
	XI64SetLong(&frames64, 0, framesPer10Minutes);
	XI64Div(pTimeMsec, pTimeMsec, &frames64);
	XI64SetLong(&frames64, 0, msecULong);
	XI64Add(pTimeMsec, pTimeMsec, &frames64);

	return(META_SUCCESS);
}

/******************************************************************************
 *
 * msecToCodeStruct -- convert milliseconds to a Time Code structure
 *
 * This function converts a time, in units of milliseconds, to a Time Code
 * structure.
 *
 * INPUTS
 *		timeMsec				time to convert
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTimeCodeStruct			-> equivalent of timeMsec
 *
 ******************************************************************************/

static META_STATUS msecToCodeStruct	(META_TIME					timeMsec,
									 TCO_FRAME_RATE				frameRate,
									 TIMECODE_STRUCT		   *pTimeCodeStruct)
{
	META_STATUS                 metaStatus;  
	
	XULONG						msecULong;
	XI64						frames64;
	XULONG						frames;
	XULONG						minutes;
	XLONG						tmpHigh;
	META_HEX64					hex64Buffer;
	
	XULONG                     framesPerSecond;
	XULONG                     framesPerMinute;
	XULONG                     dropFrameAdjustement;
	XULONG                     framesPerDropMinute;
	XULONG                     framesPer10Minutes;
	
		
	if ((metaStatus = frameRateProperties(&framesPerSecond,&dropFrameAdjustement,frameRate)) != META_SUCCESS)
	{
		return(metaStatus);
	}
		
	framesPerMinute = 60 * framesPerSecond;
	framesPerDropMinute = framesPerMinute - dropFrameAdjustement;
	framesPer10Minutes = framesPerMinute + 9 * framesPerDropMinute;

		
	/*
	  First extract the low-order part of the time in milliseconds; the high-
	  order part should be 0.
	 */
	XI64GetLong(&timeMsec, &tmpHigh, &msecULong);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco msecToCodeStruct: Unexpected non-zero high value in 64 bit time: %s",
					  MetaUtlXi64ToHex(timeMsec, hex64Buffer));
		return(META_FAILURE);
	}

	/*
	  Then get the number of hours and tens of minutes; these are integral
	  multiples of the frame rate.
	 */
	pTimeCodeStruct->hours		= msecULong / MSEC_PER_HOUR;
	msecULong					= msecULong % MSEC_PER_HOUR;
	pTimeCodeStruct->minutes	= (msecULong / MSEC_PER_10MIN) * 10;
	msecULong					= msecULong % MSEC_PER_10MIN;

	/*
	  Now convert the remaining time to frames.
	 */
	XI64SetLong(&timeMsec, 0, msecULong);
	XI64SetLong(&frames64, 0, framesPer10Minutes);
	XI64Mul(&frames64, &frames64, &timeMsec);
	XI64SetLong(&timeMsec, 0, MSEC_PER_10MIN);
	XI64Div(&frames64, &frames64, &timeMsec);
	XI64GetLong(&frames64, &tmpHigh, &frames);
	if (tmpHigh != 0)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco msecToCodeStruct: Unexpected non-zero high value in 64 bit frames: %s",
					  MetaUtlXi64ToHex(frames64, hex64Buffer));
		return(META_FAILURE);
	}

	/*
	  Get the number of minutes after the first ("minute 0").  For each of them,
	  adjust the number of frames by the Drop Frame amount.
	 */
	if (frames >= framesPerMinute)
	{
		minutes	 = (frames - dropFrameAdjustement) / framesPerDropMinute;
		frames	-= (minutes * framesPerDropMinute);
		pTimeCodeStruct->minutes += minutes;
	}

	/*
	  Finally, get the number of seconds and pictures.
	 */
	pTimeCodeStruct->seconds	= frames / framesPerSecond;
	pTimeCodeStruct->pictures	= frames % framesPerSecond;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * compareTimeCodes -- compare two Time Codes
 *
 * This function compares two Time Codes, returning a result indicating their
 * chronological relationship.
 *
 * The function takes advantage of the structure of the Time Code described
 * above.  The fields appear most significant first, allowing us to do a
 * sequential byte comparison.  We exclude the initial reserved bits (together
 * with DFF), since we don't know their contents.  We compare local copies of
 * the Time Codes with MRK cleared, so that we ignore this bit.
 *
 * INPUTS
 *		pTimeCode1				-> first Time Code
 *		pTimeCode2				-> second Time Code
 *
 * OUTPUTS
 *		returns				< 0 if pTimeCode1 is before pTimeCode2
 *							= 0 if pTimeCode1 and pTimeCode2 are identical
 *							> 0 if pTimeCode1 is after pTimeCode2
 *
 ******************************************************************************/

static int compareTimeCodes	(NPT_TIMECODE_PTR			pTimeCode1,
							 NPT_TIMECODE_PTR			pTimeCode2)
{
	XUCHAR						timeCode1[TIME_CODE_LENGTH-1];
	XUCHAR						timeCode2[TIME_CODE_LENGTH-1];

	memcpy(timeCode1, ((XUCHAR *) pTimeCode1 + 1), sizeof(timeCode1));
	memcpy(timeCode2, ((XUCHAR *) pTimeCode2 + 1), sizeof(timeCode1));
	timeCode1[1] &= 0xEF;
	timeCode2[1] &= 0xEF;
	return(memcmp(timeCode1, timeCode2, sizeof(timeCode1)));
}


/******************************************************************************
 *
 * codeStructToString -- convert Time Code structure to string
 *
 * This function converts a Time Code, as stored in a structure, to a printable
 * ASCII string suitable for inclusion in a debug message.
 *
 * INPUTS
 *		pTimeCodeStruct			the Time Code structure
 *		timeCodeString			buffer in which to store the string
 *
 * OUTPUTS
 *		returns				-> timeCodeString
 *		timeCodeString			the string
 *
 ******************************************************************************/

static char *codeStructToString	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
								 META_NPT_CODE_STRING		timeCodeString)
{

	sprintf(timeCodeString, TimeCodeStringFormat,
			pTimeCodeStruct->hours,
			pTimeCodeStruct->minutes,
			pTimeCodeStruct->seconds,
			pTimeCodeStruct->pictures);

	return(timeCodeString);
}

/******************************************************************************
 *
 * getContentDesc -- get Content's Record Descriptor
 *
 * This function returns a pointer to a Record Descriptor, using a Content ID to
 * find it in the Descriptor Array.  If it isn't found, a new one is allocated
 * and initialized.
 *
 * INPUTS
 *		pMasterContext				-> Context Descriptor
 *		pContentId				NPT Content to be recorded
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		ppContent				-> Record Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContentDesc	(TCO_MASTER_CONTEXT		   *pMasterContext,
									 NPT_CONTENT_ID_PTR			pContentId,
									 CONTENT_DESC			  **ppContent)
{
	META_STATUS					metaStatus;
	CONTENT_DESC			   *pContent;
	META_NPT_CONT_NAME_BUF		varNameBuf;

	*ppContent = NULL;

	/*
	  Get the Content Variable's Name and look for its Record Descriptor.
	  If found, return it.
	 */
	if ((metaStatus = getContentVarName(pContentId,
										varNameBuf)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	for (pContent = &pMasterContext->aContentDesc[0];
		 pContent < &pMasterContext->aContentDesc[MAX_CONTENTS];
		 pContent++)
	{
		if ((pContent->contentVar != META_NULL_HANDLE) &&
			!strcmp(pContent->varNameBuf, varNameBuf))
		{
			*ppContent = pContent;
			return(META_SUCCESS);
		}
	}

	/*
	  There's no Record Descriptor for this Content, so find an available one.
	 */
	for (pContent = &pMasterContext->aContentDesc[0];
		 pContent->contentVar != META_NULL_HANDLE;
		 pContent++)
	{
		if (pContent >= &pMasterContext->aContentDesc[MAX_CONTENTS-1])
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco getContentDesc can't find available Record Descriptor for Variable %s!",
						  varNameBuf);
			return(META_FAILURE);
		}
	}

	/*
	  If the Content Group hasn't been defined yet, do so.
	 */
	if (pMasterContext->contentGroup == META_NULL_HANDLE)
	{
		if ((metaStatus = MetaDefineGroup(pMasterContext->masterConHandle,
										  strlen(contentGroupName),
										  contentGroupName,
										  META_NULL_HANDLE,
										  &pMasterContext->contentGroup)) != META_SUCCESS)
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco getContentDesc failed to define Content Group; status %u!",
						  metaStatus);
			return(metaStatus);
		}
		MetaUtlPrintf(moduleDebug, "meta_tco getContentDesc defined Group %u.",
					  pMasterContext->contentGroup);
	}

	/*
	  Define a Variable for the Content, and initialize the Record Descriptor
	  with an invalid Last Mapping Entry.
	 */
	if ((metaStatus = MetaDefineVariable(pMasterContext->masterConHandle,
										 strlen(varNameBuf),
										 varNameBuf,
										 pMasterContext->contentGroup,
										 &pContent->contentVar)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_tco getContentDesc failed to define Variable <%s>; status %u!",
					  varNameBuf,
					  metaStatus);
		return(metaStatus);
	}
	MetaUtlPrintf(moduleDebug, "meta_tco getContentDesc defined Variable %u for %s.",
				  pContent->contentVar,
				  varNameBuf);
	strcpy(pContent->varNameBuf, varNameBuf);
	XI64SetLong(&pContent->maxDrift, 0, 0);
	pContent->packetsReceived	= 0;
	pContent->assignments		= 0;

	/*
	  Return the new Record Descriptor.
	 */
	*ppContent = pContent;
	return(X_OK);
}


/******************************************************************************
 *
 * getContentVarName -- get a Content's Variable name
 *
 * This function returns the name of a Metadata Variable corresponding to a
 * content.
 *
 * INPUTS
 *		pContentId				NPT Content being recorded or played
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		varNameBuf				contains pContentId Variable's name
 *
 ******************************************************************************/

static META_STATUS getContentVarName	(NPT_CONTENT_ID_PTR			pContentId,
										 META_NPT_CONT_NAME_BUF		varNameBuf)
{

	/*
	  Content identification is not yet defined for DirecTV, so there can be
	  only one set of content per recording.  Therefore, only one Variable name
	  is required.
	 */
	strcpy(varNameBuf, "default0");

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * assignTimeCodeValue -- Assign Time Code Value to Content Variable
 *
 * This function converts a Time Code to a Value to be Assigned to a Content's
 * Variable, and stores it.
 *
 * INPUTS
 *		pMasterContext					-> Context Descriptor
 *		pContent					-> Content Descriptor
 *		pTimeCode					Time Code to be stored
 *		assignPacket				packet at which to Assign the Value
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *
 ******************************************************************************/

static META_STATUS assignTimeCodeValue	(TCO_MASTER_CONTEXT		   *pMasterContext,
										 CONTENT_DESC			   *pContent,
										 const NPT_TIMECODE_PTR		pTimeCode,
										 TCO_FRAME_RATE             frameRate, 
										 META_PACKET_NUM			assignPacket)
{
	META_STATUS					metaStatus;
	META_NPT_TIMECODE_ASGN		assignDesc;
	XUCHAR						msbBuffer[100];

	/*
	  First set up the Assignment Descriptor.
	 */
	assignDesc.timeCode[0] = TIME_CODE_LENGTH;
	memcpy(&assignDesc.timeCode[1], pTimeCode, TIME_CODE_LENGTH);
	assignDesc.active = 1;
	assignDesc.frame_rate = frameRate;

	/*
	  Copy the MSB Header into the buffer.
	 */
	msbBuffer[0] = (XUCHAR) nptMsbHeadLength;
	memcpy(&msbBuffer[1], nptMsbHeadBuffer, nptMsbHeadLength);

	/*
	  Follow that with the Assignment Descriptor, converted to MSB format.
	 */
	if ((metaStatus = MetaUtlStructToMsb(&assignDesc,
										 nptFieldDescs,
										 &msbBuffer[nptMsbHeadLength + 1],
										 (sizeof(msbBuffer) - nptMsbHeadLength - 1))) != META_SUCCESS)
	{
		return(metaStatus);
	}

	/*
	  Finally, assign the value!
	 */
	if ((metaStatus = MetaAssignValueByPacket(pMasterContext->masterConHandle,
											  pContent->contentVar,
											  nptMsbValueLength,
											  msbBuffer,
											  assignPacket)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	pContent->assignments++;

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * valueToAssignDesc -- convert Time Code Value to Assignment Descriptor
 *
 * This function converts a Time Code Assignment Value to an
 * META_NPT_TIMECODE_ASGN structure.
 *
 * INPUTS
 *		valueBuffer				-> Time Code Assignment Value
 *		pAssignDesc				-> Descriptor to be loaded
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		pAssignDesc				has been loaded with the Assignment data
 *
 ******************************************************************************/

static META_STATUS valueToAssignDesc	(const XUCHAR			   valueBuffer[],
										 META_NPT_TIMECODE_ASGN	   *pAssignDesc)
{
	META_STATUS					metaStatus;
	unsigned int				headLength;
	
	/*
	The frame rate is a new field so for backward compatibility it's initialized 
	to a default value.
	This default value was a fixed value before the field adding and so we suppose
	that if there isn't this value, the default value is the appropriate one.
	*/
	pAssignDesc->frame_rate = TCO_FRAME_RATE_29_97;

	headLength = valueBuffer[0];
	if ((metaStatus = MetaUtlMsbToStruct(&valueBuffer[headLength + 1],
										 &valueBuffer[1],
										 headLength,
										 pAssignDesc,
										 nptFieldDescs)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_npt valueToAssignDesc: NPT Descriptor MSB error!");
		return(metaStatus);
	}

	/*
	  Check the length of the timeCode.
	 */
	if (pAssignDesc->timeCode[0] != TIME_CODE_LENGTH)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_npt valueToAssignDesc: Invalid Time Code length %u!",
					  pAssignDesc->timeCode[0]);
		return(META_FAIL_INVALID_TIME);
	}

	/*
	  Remove the length, leaving the timeCode.
	 */
	memmove(&pAssignDesc->timeCode[0], &pAssignDesc->timeCode[1], TIME_CODE_LENGTH);
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * getContextByMeta -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned -- but no message is printed, as this might not be
 * an error condition!
 *
 * INPUTS
 *		contextHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppMasterContext				-> Context Descriptor if successful
 *
 ******************************************************************************/

static META_STATUS getContextByMeta	(META_CONTEXT				contextHandle,
									 TCO_MASTER_CONTEXT		  **ppMasterContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(contextHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppMasterContext = &TcoMasterContext[contextOff];
	return(META_SUCCESS);
}


/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaNptPrintStatus -- show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of a Metadata
 * Context's XConnection.
 *
 * INPUTS
 *		contextHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaNptPrintStatus	(META_CONTEXT		masterConHandle,
								 int				fullStat)
{
	TCO_MASTER_CONTEXT			   *pMasterContext;
	CONTENT_DESC				   *pContentDesc;
	META_HEX64						hex64Buffer;
	META_NPT_CODE_STRING			codeStringBuffer;

	MetaUtlPrintf(moduleDebug, helloString);

	for (pMasterContext = &TcoMasterContext[0];
		 pMasterContext < &TcoMasterContext[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		if (pMasterContext->masterConHandle == masterConHandle)
		{
			MetaUtlPrintf(moduleDebug, "MetaTcoPrintStatus: Context %u.",
						  pMasterContext->masterConHandle);
			MetaUtlPrintf(moduleDebug, "Record Xconnection %u.",
						  pMasterContext->recordConnection);
			
			MetaUtlPrintf(moduleDebug, "Number of Assigned/Detected Time codes : %u / %u  ",
						  pMasterContext->numAssignedTimeCode,
						  pMasterContext->numDetectedTimeCode);

			for (pContentDesc = &pMasterContext->aContentDesc[0];
				 pContentDesc < &pMasterContext->aContentDesc[MAX_CONTENTS];
				 pContentDesc++)
			{
				if (pContentDesc->contentVar != META_NULL_HANDLE)
				{
					MetaUtlPrintf(moduleDebug, "    Recording Content %s, Variable %u.",
								  pContentDesc->varNameBuf,
								  pContentDesc->contentVar);
					MetaUtlPrintf(moduleDebug, "        %u packets received, %u Assigns, max drift %s.",
								  pContentDesc->packetsReceived,
								  pContentDesc->assignments,
								  MetaUtlXi64ToHex(pContentDesc->maxDrift, hex64Buffer));
					if (pContentDesc->assignments > 0)
					{
						MetaUtlPrintf(moduleDebug, "        Last Assign Code %s at time %s.",
									  codeStructToString(&pContentDesc->timeCodeStruct, codeStringBuffer),
									  MetaUtlXi64ToHex(pContentDesc->assignTime, hex64Buffer));
					}
				}
			}
		}
	}

	return(META_SUCCESS);
}
