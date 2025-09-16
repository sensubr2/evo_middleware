/******************************************************************************
 *
 * meta_dtc.c -- Metadata Indexer support for DirecTV Time Code (NPT Monitor)
 *
 *
 * This module parses on an auxiliary packet to extract the time code value.
 *
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 $Date: $
 *					 $Revision:$
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_dtc.c"
static const char *helloString		= FILE_NAME;
#endif


#include <stddef.h>
#include <string.h>
#include <stdio.h>		/* for codeStructToString */
#include "rasp_hil.h"
#include "xtt367.h"
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_stb.h"
#include "meta_var.h"
#include "meta_mw.h"
#include "meta_sup.h"
#include "meta_rsp.h"
#include "meta_npt.h"


/*
 * The DirecTV Time Code format, which is derived from the standard documented
 * in ISO/IEC 13818-2:2000(E) Table 6-11, is as follows:
 *
 *	field					range	# bits
 *	-----					-----	------
 *	reserved						7
 *	drop_frame_flag					1
 *	time_code_hours			0-23	5
 *	time_code_minutes		0-59	6
 *	marker_bit				1		1
 *	time_code_seconds		0-59	6
 *	time_code_pictures		0-59	6
 *
 * It can be treated as a 4-byte integer in MSB format, as follows:
 *
 *   3           2 2 2       1 1         1 1 1
 *   1           5 4 3       9 8         3 2 1         6 5         0
 *	+---------------------------------------------------------------+
 *	+             |D|         |           |M|           |           +
 *	+   reserved  |F|  hours  |  minutes  |R|  seconds  | pictures  +
 *	+             |F|         |           |K|           |           +
 *	+---------------------------------------------------------------+
 */

/*
  Define the platform-specific parameters that are provided to the NPT Monitor
  at initialization time.
 */
#define TIME_CODE_LENGTH	4		/* Time Code stored in 4 bytes		*/
#define CONTENT_ID_LENGTH	0		/* Content ID not yet defined		*/

/* Define the payload length */
#define PAYLOAD_LENGTH      130


/******************** TYPE DEFINITIONS ****************************************/

/*
  Define bit fields in the Time Code Packet.
 */
enum
{
	PLHDR_PREFIX_PF_MSK		= 0x8000,
	PLHDR_PREFIX_BB_MSK		= 0x4000,
	PLHDR_PREFIX_CF_MSK		= 0x2000,
	PLHDR_PREFIX_CS_MSK		= 0x1000,
	PLHDR_PREFIX_SCID_MSK	= 0x0FFF,
	PLHDR_MFCFFAFID_MF_MSK	= 0x80,
	PLHDR_MFCFFAFID_CFF_MSK	= 0x40,
	PLHDR_MFCFFAFID_AFID_TC	= 0x04
};


typedef struct _DTC_MASTER_CONTEXT
{
	META_CONTEXT				masterConHandle;
	RASP_HIGH_CONTEXT           raspHighConHandle;
	XCONNECTION					recordConnection;
	META_PID					timeCodePid;
	NPT_FRAME_RATE              frameRate;
} DTC_MASTER_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT		masterConHandle,
								XCONNECTION			connectionHandle,
								META_FILE_DIR		directoryHandle);

static void stopRecordNotify	(META_CONTEXT		 masterConHandle);

static int fnRaspEventNotify	(META_CONTEXT				masterConHandle,
								 const META_RASP_EVENT	   *pMetaRaspEvent);

static META_STATUS parseTimeCodePkt	(DTC_MASTER_CONTEXT		   *pMasterContext,
									 const XUCHAR			   *pPacketPayload,
									 unsigned int				payloadLength,
									 const XUCHAR			  **ppTimeCode,
									 NPT_CONTENT_ID_PTR		   *ppContentId);

static META_STATUS timeCodeToStruct	(const NPT_TIMECODE_PTR		pTimeCode,
									 TIMECODE_STRUCT		   *pTimeCodeStruct);

static META_STATUS getContextByMeta	(META_CONTEXT				masterConHandle,
									 DTC_MASTER_CONTEXT		  **ppMasterContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

static DTC_MASTER_CONTEXT					DtcMasterContext[META_MAX_CONTEXTS];

#if (META_NPT_CODE_STRING_LEN < 12)   /* TimeCodeStringFormat: 12-char string */
#error TimeCodeStringFormat string too long for META_NPT_CODE_STRING!
#endif


/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaDtcInit	(void)
{
	META_STATUS					metaStatus;
	DTC_MASTER_CONTEXT			   *pMasterContext;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pMasterContext = &DtcMasterContext[0];
		 pMasterContext < &DtcMasterContext[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		pMasterContext->masterConHandle	= META_NULL_HANDLE;
	}


	/*
	  Now register for notification of Start and Stop of Recording and Playback.
	 */
	if ((metaStatus = MetaRegAppRecordNotify(startRecordNotify, stopRecordNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((metaStatus = MetaRaspRegEventNotify(fnRaspEventNotify)) != META_SUCCESS)
	{
		return(metaStatus);
	}


	return(META_SUCCESS);
}


/******************** LOCAL FUNCTIONS *****************************************/

/******************************************************************************
 *
 * startNotify -- start processing for a recording
 *
 * This function is called at the start of Recording.  If there wasn't a Descriptor
 * for this Context, one is initialized.  If there was one, the new mode is added.
 *
 * INPUTS
 *		masterConHandle			Metadata Context
 *		connectionHandle		Xconnection for the Record/Play
 *		directoryHandle			platform-specific handle for opening files
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void startRecordNotify	(META_CONTEXT		masterConHandle,
								XCONNECTION		    connectionHandle,
								META_FILE_DIR		directoryHandle)
{
	XSTATUS						xStatus;
	META_STATUS					metaStatus;
	DTC_MASTER_CONTEXT		   *pMasterContext;
	XBOOL                       needStartStopSem = XFALSE;
	MASTER_CONTEXT_INFO			masterConInfo;

	META_TRANSPORT_STREAM_TYPE		tsType;

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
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

	META_PRINT_2  (moduleDebug, "meta_dtc startRecordNotify (con=%#x, xCon=%u) ...",
				  masterConHandle,
				  connectionHandle);

	/* Check out if the stream type is appropriate */

	if( (metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType)) != META_SUCCESS ||
		(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		META_PRINT_0  (META_MESSAGE_FATAL, "meta_dtc startNotify: Transport Stream unknown!");

		return;
	}

	if( tsType != META_TRANSPORT_STREAM_DSS )
	{
		META_PRINT_0  (moduleDebug, "meta_dtc startNotify: Irrelevant stream .");

		return;
	}

	/*
	  If this is an appropriate stream, allocate and initialize a Context Descriptor.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_dtc startNotify can't allocate context %#x!",
					  masterConHandle);
		return;
	}

	/*
	  Get the Video PID, and request events with payload on receipt of Time Code
	  packets on that PID.
	 */
	if (	((metaStatus = MetaMwGetPid(
								masterConHandle,
								META_VIDEO_PID,
								&pMasterContext->timeCodePid)) != META_SUCCESS)
		||  (pMasterContext->timeCodePid == META_INVALID_PID)
		)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc startRecordNotify: MetaMwGetXconPid(con=%#x,Video) returned status %u!",
					  masterConHandle,
					  metaStatus);
		return;
	}

	META_PRINT_2  (moduleDebug, "meta_dtc startNotify: call to get a rasp handle. xCon = %u, mdiCon = %u .",
				  connectionHandle,
				  masterConHandle);

	if ((metaStatus = MetaRaspGetRaspHighConHandle(connectionHandle, masterConHandle, needStartStopSem, &pMasterContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc startRecordNotify: MetaRaspGetRaspHighConHandle(con=%#x) returned status %u!",
					  masterConHandle,
					  metaStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_dtc startNotify: call to add a pid filter. rasp con = %u .",
				  connectionHandle,
				  masterConHandle,
				  pMasterContext->raspHighConHandle);

	if ((xStatus = RaspAddPidFilter(pMasterContext->raspHighConHandle, pMasterContext->timeCodePid, (COMMON_F_RASP_EV_TIME_CODE | EVENT_MASK_PAYLOAD), RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "meta_dtc startRecordNotify: RaspAddPidFilter(xCon=%u,pid=%u) returned %u!",
					  connectionHandle,
					  pMasterContext->timeCodePid,
					  xStatus);
		return;
	}
	
	pMasterContext->masterConHandle		= masterConHandle;
	pMasterContext->recordConnection	= connectionHandle;

	return;
}

/******************************************************************************
 *
 * stopRecordNotify -- stop processing for a recording
 *
 * This function is called at the end of Recording.  It stops the corresponding
 * processing for this Context.  If no other processing for the Context is active,
 * the Descriptor is deallocated.
 *
 * INPUTS
 *		masterConHandle			Metadata Context
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/
static void stopRecordNotify	(META_CONTEXT		 masterConHandle)
{
	META_STATUS					metaStatus;
	XSTATUS						xStatus;
	DTC_MASTER_CONTEXT		   *pMasterContext;
	MASTER_CONTEXT_INFO			masterConInfo;

	/*	get master context info - 
		to extract the action type for this context */
	metaStatus = MetaUtlGetMasterContextInfo(
										masterConHandle, 
										XTRUE,
										&masterConInfo);

	if(metaStatus == META_SUCCESS)
	{
		/* if progressive download - no un-configuration is needed here */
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

	META_PRINT_1  (moduleDebug, "meta_dtc stopNotify (con=%#x) ...",
				  masterConHandle);

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_dtc stopNotify can't find Descriptor for context %#x!",
					  masterConHandle);
		return;
	}

	if(pMasterContext->masterConHandle != masterConHandle)
	{
		META_PRINT_1  (moduleDebug, "meta_dtc stopNotify failed on context %#x", masterConHandle);
		return;
	}

	if ((xStatus = RaspRemovePidFilter(pMasterContext->raspHighConHandle,
									   pMasterContext->timeCodePid,
									   (COMMON_F_RASP_EV_TIME_CODE | EVENT_MASK_PAYLOAD),
									   RASP_EVENT_TYPE)) != XSTATUS_OK)
	{
		META_PRINT_3  (META_MESSAGE_FATAL, "meta_dtc stopRecordNotify: RaspRemovePidFilter(xCon=%u,pid=%u) returned %u!",
					  pMasterContext->recordConnection,
					  pMasterContext->timeCodePid,
					  xStatus);
		return;
	}

	META_PRINT_3  (moduleDebug, "meta_dtc stopNotify: call to release the rasp handle. xCon = %u, mdiCon = %u, raspCon = %u .",
				  pMasterContext->recordConnection,
				  pMasterContext->masterConHandle,
				  pMasterContext->raspHighConHandle);

	if ((metaStatus = MetaRaspRelRaspHighConHandle(pMasterContext->raspHighConHandle)) != META_SUCCESS)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc stopRecordNotify: MetaRaspRelRaspHighConHandle(con=%#x) returned status %u!",
					  masterConHandle,
					  metaStatus);
		return;
	}
	
	pMasterContext->masterConHandle = META_NULL_HANDLE;
	META_PRINT_1  (moduleDebug, "meta_dtc stopNotify deallocating Descriptor for context %#x.",
				  masterConHandle);

	return;
}

/******************************************************************************
 *
 * fnRaspEventNotify -- Event Notification callback
 *
 * This function is called at Record time, to notify this module that a new
 * Event has been received by the RASP High Level Component.  If it's a Time code
 * event , the function calls to MetaNptProcessTimeCode to assign a new value to
 * the Time code variable if there's need.
 *
 * INPUTS
 *		masterConHandle			Context number
 *		pMetaRaspEvent			-> RASP Event descriptor
 *
 * OUTPUTS
 *		returns				False, indicating no Index generation
 *
 ******************************************************************************/
static int fnRaspEventNotify	(META_CONTEXT				masterConHandle,
								 const META_RASP_EVENT	   *pMetaRaspEvent)
{

	//META_STATUS					metaStatus;

	DTC_MASTER_CONTEXT			   *pMasterContext;
	XUCHAR					   *pTimeCode;
	NPT_CONTENT_ID_PTR			pContentId;
	TIMECODE_STRUCT				timeCodeStruct;

	/* Check if it's the desired event type */

	if(pMetaRaspEvent->event_type != RASP_EVENT_TYPE)
	{
		return(0);
	}

	/*
	  Get the Descriptor for the Context.
	 */
	if ((getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "meta_dtc fnRaspEventNotify can't find Descriptor for context %#x!",
					  masterConHandle);
		return(0);
	}

	/*
	  Ignore the event if it isn't on the Time Code PID, or if there's no Time
	  Code in the packet.
	 */
	if ((pMetaRaspEvent->pid != pMasterContext->timeCodePid) ||
		!(pMetaRaspEvent->eventDescriptor & COMMON_F_RASP_EV_TIME_CODE))
	{
		return(0);
	}

	/*
	  Check the packet and get a pointer to the Time Code and Content ID.
	  Convert the Time Code to a structure and send it to meta_tco via
	  MetaNptProcessTimeCode.
	 */
	if ((parseTimeCodePkt(pMasterContext,
									   pMetaRaspEvent->pPacketPayload,
									   pMetaRaspEvent->payloadLength,
									   (const XUCHAR**)&pTimeCode,
									   &pContentId)) != META_SUCCESS)
	{
		return(0);
	}
	if(pTimeCode == NULL)
	{
		return(0);
	}
	if ((timeCodeToStruct(pTimeCode,
						  &timeCodeStruct)) != META_SUCCESS)
	{
		return(0);
	}

	if ((MetaNptProcessTimeCode(masterConHandle,
								&timeCodeStruct,
									 pContentId,
								pMetaRaspEvent,
								pMasterContext->frameRate)) != META_SUCCESS)
	{
		return(0);
	}

	return(0);
}

/******************************************************************************
 *
 * parseTimeCodePkt -- parse Time Code packet
 *
 * This function parses a Time Code packet, checking its fields and returning a
 * pointer to the Time Code itself.
 *
 * INPUTS
 *		pMasterContext				-> Context Descriptor
 *		pPacketPayload			-> Time Code packet payload
 *		payloadLength			payload length in bytes
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		ppTimeCode				-> Time Code field, if META_SUCCESS
 *		ppContentId				-> Content ID field, if META_SUCCESS
 *
 ******************************************************************************/
static META_STATUS parseTimeCodePkt	(DTC_MASTER_CONTEXT			   *pMasterContext,
									 const XUCHAR			   *pPacketPayload,
									 unsigned int				payloadLength,
									 const XUCHAR			  **ppTimeCode,
									 NPT_CONTENT_ID_PTR		   *ppContentId)
{
	META_STATUS					metaStatus;
	XUSHORT						prefixInteger;
	XUCHAR						mfCffAfid;
	unsigned int				afs;

	/*
	  Initialize the return values and check that the packet payload is long
	  enough to contain the prefix and CC-HD byte.
	 */
	*ppTimeCode = NULL;
	*ppContentId = NULL;

	/*Check out if the payload length we received from the rasp isn't smaller than
	  the packet prefix
	*/
	if (payloadLength < (sizeof(prefixInteger) + 1))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): payload length %u too short!",
					  pMasterContext->masterConHandle,
					  payloadLength);
		return(META_FAIL_BUFFER_TOO_SHORT);
	}
	/*
	  We received a fixed payload length of 188 bytes , but we know that in fact the payload length
	  in a DSS stream is 130 bytes. So change it to 130 bytes.
	*/
	payloadLength = PAYLOAD_LENGTH;

	/*
	  Check the validity of the prefix and CC-HD byte.
	 */
	if ((metaStatus = MetaUtlMsbToInt(pPacketPayload,
									  sizeof(prefixInteger),
									  &prefixInteger,
									  sizeof(prefixInteger))) != META_SUCCESS)
	{
		return(metaStatus);
	}
	if ((prefixInteger & (PLHDR_PREFIX_BB_MSK | PLHDR_PREFIX_CF_MSK | PLHDR_PREFIX_SCID_MSK)) !=
		(PLHDR_PREFIX_CF_MSK | pMasterContext->timeCodePid))
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): Prefix = 0x%04x!",
					  pMasterContext->masterConHandle,
					  prefixInteger);
		return(META_FAILURE);
	}

	pPacketPayload	+= sizeof(prefixInteger);
	if (*(pPacketPayload++) != 0)
	{
		META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): CC/HD byte = 0x%02x!",
					  pMasterContext->masterConHandle,
					  *(--pPacketPayload));
		return(META_FAILURE);
	}
	payloadLength	-= sizeof(prefixInteger) + 1;

	/*
	  Check each Auxiliary Data Group until we find the one with the Time Code.
	 */
	while (payloadLength > 2)
	{
		/*
		  Get the Auxiliary Data Prefix, and check its validity.
		 */
		mfCffAfid		= *(pPacketPayload++);
		afs				= *(pPacketPayload++);
		payloadLength  -= 2;
		if (!(mfCffAfid & PLHDR_MFCFFAFID_CFF_MSK))
		{
			break;
		}
		if (afs > payloadLength)
		{
			META_PRINT_3  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): AFS %u, remaining payload %u!",
						  pMasterContext->masterConHandle,
						  afs,
						  payloadLength);
			return(META_FAIL_BUFFER_TOO_SHORT);
		}

		/*
		  If this Auxiliary Data Group isn't for a Time Code, advance to the
		  next one.
		 */
		if (mfCffAfid != (PLHDR_MFCFFAFID_MF_MSK | PLHDR_MFCFFAFID_CFF_MSK | PLHDR_MFCFFAFID_AFID_TC))
		{
			META_PRINT_3  (moduleDebug, "meta_dtc parseTimeCodePkt(c=%u): ADP byte 1 = 0x%02x, AFS = %u.",
						  pMasterContext->masterConHandle,
						  mfCffAfid,
						  afs);
			pPacketPayload	+= afs;
			payloadLength	-= afs;
		}

		/*
		  It's a time code packet!  Check its validity.
		 */
		else
		{
			if (afs < (TIME_CODE_LENGTH + 1))
			{
				META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): AFS %u too short for Time Code!",
							  pMasterContext->masterConHandle,
							  afs);
				return(META_FAIL_BUFFER_TOO_SHORT);
			}
			if (*(pPacketPayload++) != 1)
			{
				META_PRINT_2  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): syntaxVersion %u!",
							  pMasterContext->masterConHandle,
							  *(--pPacketPayload));
				return(META_FAILURE);
			}
			/*
			  If DFF isn't set and the time code isn't zero, set the frame rate to 30.
			  If DFF is set, set the frame rate to 29.97.
			 */
			if (!(pPacketPayload[0] & 1))
			{
				if ((pPacketPayload[1] != '\0') ||
					(pPacketPayload[2] != '\0') ||
					(pPacketPayload[3] != '\0'))
				{
					pMasterContext->frameRate = NPT_FRAME_RATE_30;
				}
				else
				{
					META_PRINT_1  (moduleDebug, "meta_dtc parseTimeCodePkt(c=%u): this is a dummy time code!",
								  pMasterContext->masterConHandle);

					return(META_SUCCESS);
				}
			}
			else
			{
				pMasterContext->frameRate = NPT_FRAME_RATE_29_97;
			}
			/*
			  Finally, make sure that MRK is set in the Time Code.
			 */
			if (!(pPacketPayload[2] & 0x10))
			{
				META_PRINT_1  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): marker_bit not set!",
							  pMasterContext->masterConHandle);
				return(META_FAIL_INVALID_TIME);
			}
			/*
			  Everything checks out!  Return the Time Code!
			 */
			*ppTimeCode = pPacketPayload;
			return(META_SUCCESS);
		}
	}

	META_PRINT_1  (META_MESSAGE_FATAL, "meta_dtc parseTimeCodePkt(c=%u): Time Code ADG not found!",
				  pMasterContext->masterConHandle);
	return(META_FAILURE);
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
 * getContextByMeta -- get Metadata's Context
 *
 * This function returns a pointer to a Context Descriptor, using a Metadata
 * Context Handle to find it in the Descriptor Array.  If it isn't found, an
 * error status is returned -- but no message is printed, as this might not be
 * an error condition!
 *
 * INPUTS
 *		masterConHandle			the Metadata Context Handle
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful,
 *							failure status if an error occurred
 *		ppMasterContext				-> Context Descriptor if successful
 *
 ******************************************************************************/
static META_STATUS getContextByMeta	(META_CONTEXT				masterConHandle,
									 DTC_MASTER_CONTEXT			  **ppMasterContext)
{
	META_STATUS				metaStatus;
	META_CONTEXT_OFF		contextOff;

	/*
	  Get the Context's Offset, returning failure if the Handle is not in the
	  array.
	 */
	if ((metaStatus = MetaUtlGetMasterContextOffset(masterConHandle, &contextOff)) != META_SUCCESS)
	{
		return(metaStatus);
	}

	*ppMasterContext = &DtcMasterContext[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaDtcContextStatus	(META_CONTEXT		masterConHandle,
								 int				fullStat)
{
	DTC_MASTER_CONTEXT			   *pMasterContext;
	MASTER_CONTEXT_INFO		     	masterConInfo;
	META_STATUS	                    status;

	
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


	for (pMasterContext = &DtcMasterContext[0];
		 pMasterContext < &DtcMasterContext[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		if (pMasterContext->masterConHandle == masterConHandle)
		{
			META_PRINT_1  (moduleDebug, "MetaDtcPrintStatus: context %#x.",
						  pMasterContext->masterConHandle);
			META_PRINT_2  (moduleDebug, "Record Xconnection %u; Time Code PID %u.",
						  pMasterContext->recordConnection,
						  pMasterContext->timeCodePid);
			return(META_SUCCESS);
		}
	}
	return(META_FAILURE);
}
