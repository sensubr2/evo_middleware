/******************************************************************************
 *
 * meta_atc.c -- Metadata Indexer support for DirecTV Time Code (NPT Monitor)
 *
 *
 * This module parses on an auxiliary packet to extract the time code value. 
 *
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */

#define FILE_NAME			"Meta_atc.c "

static const char *helloString		= FILE_NAME;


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
 * The DirecTV Time Code format in A3 stream is the following according to the Bitstream 
 * specification for Advanced Technology IRDs (RS90245-610)
 *
 *	field					range	# bits
 *	-----					-----	------
 *	data_field_tag					8
 *	data_field_length				8
 *  drop_frame_flag                 1
 *	time_code_hours			0-23	5
 *	time_code_minutes		0-59	6
 *	time_code_seconds		0-59	6
 *	time_code_pictures		0-59	6
 *
 * We will treat it as a 4-byte integer (from the data field length)
*  in MSB format, as follows:
 *
 *   3           2 2 2       1 1         1 1
 *   1           4 3 2       8 7         2 1         6 5          0
 *	+-------------------------------------------------------------+
 *	+             |D|         |           |           |           +
 *	+ data_field  |F|  hours  |  minutes  |  seconds  | pictures  +
 *	+    length   |F|         |           |           |           +
 *	+-------------------------------------------------------------+
 */

/*
  Define the platform-specific parameters that are provided to the NPT Monitor
  at initialization time.
 */
#define TIME_CODE_LENGTH	4		/* Time Code stored in 4 bytes		*/
#define CONTENT_ID_LENGTH	0		/* Content ID not yet defined		*/

/* Define the payload length */
#define PAYLOAD_LENGTH      188 


/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	META_CONTEXT				masterConHandle;
	XCONNECTION					recordConnection;
	META_PID					timeCodePid;
	TCO_FRAME_RATE              frameRate;
	int                         numPrivateDataEvent;
	int                         numDetectedTimeCode;
} ATC_MASTER_CONTEXT;

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static void startRecordNotify	(META_CONTEXT				masterConHandle,
								 XCONNECTION				connectionHandle,
								 META_FILE_DIR				directoryHandle);

static void stopRecordNotify	(META_CONTEXT				masterConHandle);

static int fnRaspEventNotify	(META_CONTEXT				masterConHandle,
								 const META_RASP_EVENT	   *pMetaRaspEvent);

static META_STATUS parseTimeCodePkt	(ATC_MASTER_CONTEXT		   *pMasterContext,
									 const XUCHAR			   *pPacketPayload,
									 unsigned int				payloadLength,
									 const XUCHAR			  **ppTimeCode,
									 NPT_CONTENT_ID_PTR		   *ppContentId);

static META_STATUS setFrameRate (ATC_MASTER_CONTEXT		   *pMasterContext,
								 int                       frameRateCode);

static META_STATUS timeCodeToStruct	(const NPT_TIMECODE_PTR		pTimeCode,
									 TIMECODE_STRUCT		   *pTimeCodeStruct);

static char *codeStructToString	(const TIMECODE_STRUCT	   *pTimeCodeStruct,
								 META_NPT_CODE_STRING		timeCodeString);

static META_STATUS getContextByMeta	(META_CONTEXT				masterConHandle,
									 ATC_MASTER_CONTEXT		  **ppMasterContext);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;


static ATC_MASTER_CONTEXT	    AtcMasterContext[META_MAX_CONTEXTS];

/*
  Define a format string for codeStructToString to store the Time Code as a
  string.  An error results if the string generated will be too long for the
  META_NPT_CODE_STRING type.
 */
static const char				   *TimeCodeStringFormat = "%02u:%02u:%02u:%02u";

#if (META_NPT_CODE_STRING_LEN < 12)   /* TimeCodeStringFormat: 12-char string */
#error TimeCodeStringFormat string too long for META_NPT_CODE_STRING!
#endif


/******************** GLOBAL FUNCTIONS ****************************************/

/******************************************************************************
 *
 * MetaAtcInit -- module initialization
 *
 * This function is called by meta_stb to initialize the Time code support for 
 * DSS streams.
 *
 * INPUTS
 *		none.
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		
 ******************************************************************************/

META_STATUS MetaAtcInit	(void)
{
	META_STATUS					metaStatus;
	ATC_MASTER_CONTEXT			   *pMasterContext;

	MetaUtlPrintf(moduleDebug, helloString);

	/*
	  Initialize the Context Descriptors.
	 */
	for (pMasterContext = &AtcMasterContext[0];
		 pMasterContext < &AtcMasterContext[META_MAX_CONTEXTS];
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
	XSTATUS						xStatus;
	META_STATUS					metaStatus;
	ATC_MASTER_CONTEXT			*pMasterContext;
	
	META_TRANSPORT_STREAM_TYPE		tsType;
	META_STREAM_PROPERTIES          properties;
	
	MetaUtlPrintf(moduleDebug, "meta_atc startRecordNotify (con=%u, xCon=%u) ...",
				  masterConHandle,
				  connectionHandle);
	

	/* Check out if the stream type is appropriate */
	
	if( (metaStatus=MetaMwGetTransportStreamType (masterConHandle, &tsType)) != META_SUCCESS || 
		(tsType == META_TRANSPORT_STREAM_UNDEF))
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc startNotify: Transport Stream unknown!");
		
		return;
	}
	if( (metaStatus=MetaMwGetStreamProperties (masterConHandle, &properties)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc startNotify : MetaMwGetStreamProperties returned status = %u.",
			metaStatus);
		return;
	} 
	/*
		A3 stream may be MPEG-2/DVB transport and MPEG-2 encoding and ATSC also. 
		So to be sure this is not an ATSC stream, check the properties.
		If it's META_STREAM_PROPERTIES_NONE, this is not ATSC stream (look at meta_cor). 
	*/
	if( tsType != META_TRANSPORT_STREAM_MPEG2 || properties != META_STREAM_PROPERTIES_NONE)
	{
		MetaUtlPrintf(moduleDebug, "meta_atc startNotify: Irrelevant stream .");		

		return;
	}

	/*
	  If this is an appropriate stream, allocate and initialize a Context Descriptor.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc startNotify can't allocate Context %u!",
					  masterConHandle);
		return;
	}
	pMasterContext->masterConHandle		= masterConHandle;
	pMasterContext->recordConnection	= connectionHandle;
	pMasterContext->frameRate = TCO_FRAME_RATE_UNDEF;	

	pMasterContext->numPrivateDataEvent = 0;
	pMasterContext->numDetectedTimeCode = 0;

	/*
	  Get the Video PID, and request events with payload on receipt of Time Code
	  packets on that PID.
	 */
	if ((metaStatus = MetaMwGetPid(masterConHandle, META_VIDEO_PID, &pMasterContext->timeCodePid)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc startRecordNotify: MetaMwGetPid(con=%x,Video) returned status %u!",
					  masterConHandle,
					  metaStatus);
		return;
	}

	if ((xStatus = RaspAddPidFilter(connectionHandle, pMasterContext->timeCodePid, (COMMON_TRANSPORT_PRIVATE_DATA_FLAG | EVENT_MASK_PAYLOAD), RASP_EVENT_TYPE)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc startRecordNotify: RaspAddPidFilter(xCon=%u,pid=%u) returned %u!",
					  connectionHandle,
					  pMasterContext->timeCodePid,
					  xStatus);
		return;
	}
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
 *		contextMode				indicates whether Record or Play is stopping
 *
 * OUTPUTS
 *		none
 *
 ******************************************************************************/

static void stopRecordNotify	(META_CONTEXT				masterConHandle)
{
	META_STATUS					metaStatus;
	ATC_MASTER_CONTEXT			   *pMasterContext;

	MetaUtlPrintf(moduleDebug, "meta_atc stopNotify (con=%u) ...",
				  masterConHandle);

	/*
	  Get the Descriptor for the Context.
	 */
	if ((metaStatus = getContextByMeta(masterConHandle, &pMasterContext)) != META_SUCCESS)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc stopNotify can't find Descriptor for Context %u!",
					  masterConHandle);
		return;
	}

	if(pMasterContext->masterConHandle != masterConHandle)

	{
		MetaUtlPrintf(moduleDebug, "meta_atc stopNotify failed on context %x", masterConHandle);
		return;
	}

	pMasterContext->masterConHandle = META_NULL_HANDLE;
	MetaUtlPrintf(moduleDebug, "meta_atc stopNotify deallocating Descriptor for Context %u.",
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
	
	ATC_MASTER_CONTEXT		   *pMasterContext;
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
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc fnRaspEventNotify can't find Descriptor for Context %u!",
					  masterConHandle);
		return(0);
	}

	/*
	  Ignore the event if it isn't on the Time Code PID, or if there's no Time
	  Code in the packet.
	 */
	if ((pMetaRaspEvent->pid != pMasterContext->timeCodePid) ||
		!(pMetaRaspEvent->eventDescriptor & COMMON_TRANSPORT_PRIVATE_DATA_FLAG))
	{
		return(0);
	}
	pMasterContext->numPrivateDataEvent ++;

	/*
	  Check the packet and get a pointer to the Time Code and Content ID.
	  Convert the Time Code to a structure and send it to meta_tco via 
	  MetaNptProcessTimeCode.
	 */
	
	if ((parseTimeCodePkt(pMasterContext,
						  pMetaRaspEvent->pPacketPayload, 
						  pMetaRaspEvent->payloadLength,
						  &pTimeCode,
						  &pContentId)) != META_SUCCESS)
	{
		return(0);
	}
	if(pTimeCode != NULL)
	{
		pMasterContext->numDetectedTimeCode ++;
	}
	/* if there isn't time code or the frame rate hasn't been set, return. */
	if(pTimeCode == NULL || pMasterContext->frameRate == TCO_FRAME_RATE_UNDEF)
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
 * pointer to the Time Code itself if there.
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

static META_STATUS parseTimeCodePkt	(ATC_MASTER_CONTEXT			   *pMasterContext,
									 const XUCHAR			   *pPacketPayload,
									 unsigned int				payloadLength,
									 const XUCHAR			  **ppTimeCode,
									 NPT_CONTENT_ID_PTR		   *ppContentId)
{
	META_STATUS					metaStatus;
		

	/* Define the length of the packet header :
	 -------------------------------------------------------------------
	|sync Byte |  TEI  |  PUSI |  TP  |   PID 	| TSC   | AFC 	 |  CC	|
	| 8 bits   | 1 bit | 1 bit | 1 bit| 13 bits | 2 bits| 2 bits |4 bits|
	 -------------------------------------------------------------------
	*/
	int pktHeaderLen = 4;
	
	/*  the length of the adaptation field */
	int adaptationFieldLen;

	/* 	the length of the transport private data */
	int trPrivateDataLen;
	int remainLen;

	/*  the length of the AU_Descriptor and the frame rate which appears in the AU if present. */
	int AU_fieldLen;
	int AU_FrameRate;

	/* the string value of the adaptation field control */
	int adaptFieldCtrl;
	
	/* Flags on the presence of optional sections in the adaptatinon field */
	int				privateDataFlag;
	int				pcrFlag;
	int				opcrFlag;
	int				spliceFlag;
	
	int             tcLen;
	XBOOL           timeCodePresent;

	int exitLoopFlag;

	/* Initialize the out parameters */
	*ppTimeCode = NULL;
	*ppContentId = NULL;

	/* We know that the payload length have to be 188 bytes, so check that's right.	*/
	if (payloadLength < PAYLOAD_LENGTH)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc parseTimeCodePkt(c=%u): payload length %u < %u bytes!",
					  pMasterContext->masterConHandle,
					  payloadLength,
					  PAYLOAD_LENGTH);
		return(META_FAIL_BUFFER_TOO_SHORT);
	}	
	
	/*
		Check the adaptation field control: 2 bits which say if there an adaptation field or not.
		Since the time code data, if present, is in the private data section of the adaptation field,
		if there isn't adaptation field, there isn't time code at all.
	*/
	adaptFieldCtrl = (pPacketPayload[3] & 0x30);

	if( (adaptFieldCtrl != 0x20) && (adaptFieldCtrl != 0x30) )
	{
        MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc parseTimeCodePkt(c=%u): no adaptation field and so no time code (adaptation field control = 0_%x) !",
					  pMasterContext->masterConHandle,
					  adaptFieldCtrl);
		return(META_FAILURE);
	}

	pPacketPayload += pktHeaderLen;
	payloadLength -= pktHeaderLen;

	adaptationFieldLen = pPacketPayload[0];
	/* check that the adapatation field length is > 0 */
	if (adaptationFieldLen <= 0)
	{
        MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc parseTimeCodePkt(c=%u): no time code, adaptation field length = %u) !",
					  pMasterContext->masterConHandle,
					  adaptationFieldLen);
		return(META_FAILURE);
	} 
	pPacketPayload++;
	payloadLength --;

    /*
		Check if there is private data, since the time code section is present in the private data section.
		If there is, check the other optional sections to jump to the private data.
	*/
	
	privateDataFlag = pPacketPayload[0] & 0x02;
	if (!privateDataFlag)
	{
        MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc parseTimeCodePkt(c=%u): no time code since there isn't private data (flag = %u) !",
					  pMasterContext->masterConHandle,
					  privateDataFlag);
		return(META_FAILURE);        
	}
	pcrFlag = pPacketPayload[0] & 0x10;
	opcrFlag = pPacketPayload[0] & 0x08;
	spliceFlag = pPacketPayload[0] & 0x04;
	
	pPacketPayload++;
	payloadLength --;

	/* if there is PCR, jump it (PCR length = 6 bytes) */
	if(pcrFlag)
	{
		pPacketPayload += 6; 
		payloadLength -= 6;
	}
	/* if there is OPCR, jump it (OPCR length = 6 bytes) */
	if(opcrFlag)
	{
		pPacketPayload += 6;
		payloadLength -= 6;
	}
	/* if there is splice, jump it (splice length = 1 bytes) */
	if(spliceFlag)
	{
		pPacketPayload ++;
		payloadLength --;

	}
	/*
		check if the private data section length can contain time code data 
		The minimal length of the time code section is 5 bytes.
	*/
	
	trPrivateDataLen = pPacketPayload[0];
	if (trPrivateDataLen > payloadLength)
	{
		MetaUtlPrintf(moduleDebug, "meta_atc parseTimeCodePkt(c=%u): private data length (%u) > remaining payload length (%u) !",
					  pMasterContext->masterConHandle,
					  trPrivateDataLen,
					  payloadLength);
		return(META_FAILURE);
	}
	if (trPrivateDataLen < TIME_CODE_LENGTH + 1)
	{
		MetaUtlPrintf(moduleDebug, "meta_atc parseTimeCodePkt(c=%u): private data length = %u => no time code) !",
					  pMasterContext->masterConHandle,
					  trPrivateDataLen);
		return(META_SUCCESS);        
	} 
	pPacketPayload ++;

	/*
		When present, the time code data field(s) will immediately follow the last
		AU_information data field in the transport private data section. If the transport private data
		section does not carry any AU_information data fields, the transport private data section will
		begin with the time code data field(s), if present.	
		(DTV A3 Bitstream spec RS90245-610 v1.10)
     
		So check if there are AU-descriptor(s) and time code data field(s) after that.
		The data field tag of the AU is 0x02 and of the time code is 0xA0.  
	 */
	exitLoopFlag = 0;
	remainLen = trPrivateDataLen;
	timeCodePresent = XFALSE;

	while( (remainLen > (TIME_CODE_LENGTH + 1)) && (!exitLoopFlag) )
	{
        /* Check if this is the data field tag of AU ot time code.
		   If not, there isn't time code and exit.
		*/
		if( (pPacketPayload[0] != 0x02) && (pPacketPayload[0] != 0xA0) )
		{
			MetaUtlPrintf(moduleDebug, "meta_atc parseTimeCodePkt(c=%u): data field tag = %x => no time code) !",
					  pMasterContext->masterConHandle,
					  pPacketPayload[0]);
		
			exitLoopFlag = 1;
		}
		/* If this is an AU, get the frame rate, if there is, and jump the entire descriptor */
		else if(pPacketPayload[0] == 0x02)
		{
            pPacketPayload++;
			remainLen -= 1;
			/*
				Check the length of the AU, the values 0 and 1 signal short versions.
				If it's 0 it's a dummy descriptor.
				If it's 1 there is only the byte after the length field.
			*/
			AU_fieldLen = pPacketPayload[0];
			pPacketPayload ++;
			remainLen -=1;

			if(AU_fieldLen == 0 || AU_fieldLen == 1) 
			{
				pPacketPayload += AU_fieldLen;
				remainLen -= AU_fieldLen;	
			}
			else
			{
				/*
					Check if there is frame rate, if yes save the value.
					So check the stream info flag, the frame rate if present is in this section.
					Check the PTS flag, if there is PTS section. it's before the stream info section,
					so jump 4 bytes (PTS section length).
				*/
				if(pPacketPayload[1] & 0x02)/*if there is stream info section => frame rate */
				{
					if(pPacketPayload[1] & 0x08)/* if there is PTS section */
					{
						AU_FrameRate = pPacketPayload[6] & 0x0F;
					}
					else
					{
						AU_FrameRate = pPacketPayload[2] & 0x0F;
					}
					setFrameRate(pMasterContext,AU_FrameRate);
				}
				
				pPacketPayload += AU_fieldLen;
				remainLen -= AU_fieldLen;
			}
        }
		else if(pPacketPayload[0] == 0xA0)
		{
			pPacketPayload++;
			remainLen -= 1;
			/*
				Check if the length of the time code is valid.
				If not jump it.
			*/
			tcLen = pPacketPayload[0];
			if(tcLen > (TIME_CODE_LENGTH + 1)) 	
			{
				timeCodePresent = XTRUE;
				exitLoopFlag = 1;
			}
			else
			{
               MetaUtlPrintf(moduleDebug, "meta_atc parseTimeCodePkt(c=%u): this is a time code according to the tag, but too short (length = %u)) !",
					  pMasterContext->masterConHandle,
					  tcLen);

			   pPacketPayload += tcLen;
			   remainLen += tcLen;	
			}
		}
	}
	/* If there time code, return it. */
	if(timeCodePresent == XTRUE)
	{
		*ppTimeCode = pPacketPayload;
	}
	
	return(META_SUCCESS);	
}

/******************************************************************************
 *
 * setFrameRate -- set the frame rate in the descriptor according to the frame 
 *                 rate code form the AU_descriptor.
 *
 *
 * INPUTS
 *		pMasterContext				-> the context descriptor
 *      frameRateCode               the frame rate code from the AU_decriptor     
 *
 * OUTPUTS
 *		returns				META_SUCCESS 
 *
 ******************************************************************************/
static META_STATUS setFrameRate (ATC_MASTER_CONTEXT		   *pMasterContext,
								 int frameRateCode)
{
	META_STATUS   status ;
	status = META_SUCCESS;
	
	switch(frameRateCode)
	{
		case 0:
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc setFrameRate(c=%u): frame rate code value (=%u) is invalid !! !",
					  pMasterContext->masterConHandle,
					  frameRateCode);
			status = META_FAILURE;        
			break;
		}
		case 1:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_23_976;
			break;
		}
		case 2:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_24;
			break;
		}
		case 3:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_25;
			break;
		}
		case 4:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_29_97;
			break;
		}
		case 5:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_30;
			break;
		}
		case 6:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_50;
			break;
		}
		case 7:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_59_94;
			break;
		}
		case 8:
		{
			pMasterContext->frameRate = TCO_FRAME_RATE_60;
			break;
		}
		default:
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "meta_atc setFrameRate(c=%u): frame rate code value (=%u) is into the reserved values range !! !",
					  pMasterContext->masterConHandle,
					  frameRateCode);
			status = META_FAILURE;  			
			
			break;
		}
	}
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
	META_NPT_CODE_STRING		codeStringBuffer;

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
	pTimeCodeStruct->hours		= (timeCodeInteger >> 18) & 0x1F;
	pTimeCodeStruct->minutes	= (timeCodeInteger >> 12) & 0x3F;
	pTimeCodeStruct->seconds	= (timeCodeInteger >> 6) & 0x3F;
	pTimeCodeStruct->pictures	= timeCodeInteger & 0x3F;

	return(META_SUCCESS);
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
									 ATC_MASTER_CONTEXT			  **ppMasterContext)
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

	*ppMasterContext = &AtcMasterContext[contextOff];
	return(META_SUCCESS);
}

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaAtcPrintStatus -- show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of a Metadata
 * Context's XConnection.
 *
 * INPUTS
 *		masterConHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaAtcContextStatus	(META_CONTEXT		masterConHandle,
								 int				fullStat)
{
	ATC_MASTER_CONTEXT			   *pMasterContext;

	for (pMasterContext = &AtcMasterContext[0];
		 pMasterContext < &AtcMasterContext[META_MAX_CONTEXTS];
		 pMasterContext++)
	{
		if (pMasterContext->masterConHandle == masterConHandle)
		{
			MetaUtlPrintf(moduleDebug, "MetaAtcPrintStatus: Context %u.",
						  pMasterContext->masterConHandle);
			MetaUtlPrintf(moduleDebug, "Record Xconnection %u; Time Code PID %u.",
						  pMasterContext->recordConnection,
						  pMasterContext->timeCodePid);
			MetaUtlPrintf(moduleDebug, "Private Data Rasp Event / Detected Time Code: %u / %u",
						  pMasterContext->numPrivateDataEvent,
						  pMasterContext->numDetectedTimeCode);
			
	
			return(META_SUCCESS);
		}
	}
}
