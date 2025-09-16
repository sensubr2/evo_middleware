/******************************************************************************
 *
 * meta_cor.c -- XTV Services (Metadata) interface to NDS Core
 *
 * This file contains TV Core specific functions required by XTV Services
 * (Metadata).  The functions are defined in platform-independent file
 * meta_tvc.h, and a source file implementing these functions is provided for
 * each TV Core.  This file contains the implementation for
 *		NDS Core
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 5-12-04 9:34 $
 *					 $Revision: 2 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_cor.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stddef.h>
/* for XDEBUG API */
#include "xdebug_ng.h"
#ifdef HR20
#include <syslog.h>
#endif
#ifdef HMC_PROJ
#include "xt_t448.h"
#else
#include "xt_t048.h"
#endif
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_tvc.h"

XDEBUG_DEFINE_FILE("meta_cor",MDI)

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;
#endif

/******************** GLOBAL FUNCTIONS ****************************************/

/*===========================================================================*/
META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid)
{
	META_STATUS					metaStatus;
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon; 

	XDEBUG_DEFINE_FUNC(MetaTvCoreGetXconPid)

	XDEBUG_EXTBEFORE_2(0u, "xcon=%u, pidType=%u ", 
						connectionHandle,
						pidType);
	
	metaStatus = META_SUCCESS;
	*pPid = META_INVALID_PID;

	switch (pidType)
	{
		case META_VIDEO_PID:
			component_ref.stream_type = MW_XSTREAM_VIDEO_T;
			break;

		case META_AUDIO_PID:
			component_ref.stream_type = MW_XSTREAM_AUDIO_T;
			break;

		case META_PCR_PID:
			component_ref.stream_type = MW_XSTREAM_PCR_T;
			break;

		default:
			metaStatus = META_FAILURE;

			META_PRINT_2  (META_MESSAGE_FATAL, "MetaTvCoreGetXconPid(xcon=%u): invalid Pid type %u!",
						  connectionHandle,
						  pidType);

			XDEBUG_EXTAFTER_3(0u, "xcon=%u "
							"invalid Pid type %u! returns %s",
							connectionHandle,
							pidType,
							MetaUtlStatusToString(metaStatus));

			return(metaStatus);
	}
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;

		META_PRINT_3  (META_MESSAGE_FATAL, "MetaTvCoreGetXconPid(xcon=%u,pidType=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  pidType,
					  xStatus);

		XDEBUG_EXTAFTER_4(0u, "xcon=%u, pidType=%u "
						"returns %s: XMW_CONN_GetFromTag returned %u!",
						connectionHandle,
						pidType,
						MetaUtlStatusToString(metaStatus),
						xStatus);
		return(metaStatus);
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,
												 &component_ref,
												 &is_running,
												&componentInfo)) != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;

		META_PRINT_3  (META_MESSAGE_FATAL, "MetaTvCoreGetXconPid(xcon=%u,pidType=%u): XMW_CONN_GetStreamComponentInfo returned %u!",
					  connectionHandle,
					  pidType,
					  xStatus);

		XDEBUG_EXTAFTER_4(0u, "xcon=%u, pidType=%u "
						"returns %s since XMW_CONN_GetStreamComponentInfo "
						"returned %u!",
						connectionHandle,
						pidType,
						MetaUtlStatusToString(metaStatus),
						xStatus);
		return(metaStatus);
	}

	if (is_running == XTRUE)
	{
		*pPid = (META_PID)(componentInfo.pid);
	}

#ifndef XDEBUG_LEVEL_EAPI_ENABLED
	META_PRINT_4  (moduleDebug, 
				  "MetaTvCoreGetXconPid(xcon=%u pidType=%u):PID = %u is_running %s.",
				  connectionHandle,
				  pidType,
				  *pPid,
				  ((is_running == XTRUE)?("XTRUE"):("XFALSE")));
#endif
	XDEBUG_EXTAFTER_5(0u, "xcon=%u, pidType=%u "
					"PID=%u is_running=%s. Returns %s",
					connectionHandle,
					pidType,
					*pPid,
					((is_running == XTRUE)?("XTRUE"):("XFALSE")),
					MetaUtlStatusToString(metaStatus));

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaTvCoreGetAnsiTime	(XULONG				   *pAnsiTime)
{
	META_STATUS					metaStatus;	
	XSTATUS						xStatus;
	XTIME						xTime;

	XDEBUG_DEFINE_FUNC(MetaTvCoreGetAnsiTime)

	XDEBUG_EXTBEFORE_0(0u, "called");	
	
	metaStatus = META_SUCCESS;
	*pAnsiTime = 0;

	if ((xStatus = XMW_TIME_GetCurrent(&xTime)) != XSTATUS_OK)
	{	
		metaStatus = META_FAIL_INVALID_TIME;
	}

	if (metaStatus == META_SUCCESS)
	{
		*pAnsiTime = xTime.time;

		XDEBUG_EXTAFTER_2(0u, "returns %s: "
						  "*pAnsiTime = %u",
						  MetaUtlStatusToString(metaStatus),
						  *pAnsiTime);
	}
	else
	{
		META_PRINT_1  (META_MESSAGE_FATAL, "MetaTvCoreGetAnsiTime: XMW_TIME_GetCurrent returned status %u!",
					  xStatus);

		XDEBUG_EXTAFTER_2(0u, "returns %s: "
						  "XMW_TIME_GetCurrent returned status %u!",
						  MetaUtlStatusToString(metaStatus),
						  xStatus);
	}

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaTvCoreGetTransportStreamType (XCONNECTION			            connectionHandle,
											  META_ACTION_TYPE					actionType,
											  META_TRANSPORT_STREAM_TYPE		*pTSType)
{
	META_STATUS					metaStatus;
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	XDEBUG_DEFINE_FUNC(MetaTvCoreGetTransportStreamType)

	XDEBUG_EXTBEFORE_1(0u, "called, xcon=%u",
					connectionHandle);	

	metaStatus = META_SUCCESS;
	*pTSType = META_TRANSPORT_STREAM_UNDEF;
	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;

		META_PRINT_2  (META_MESSAGE_FATAL, "MetaTvCoreGetTransportStreamType(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);

		XDEBUG_EXTAFTER_3(0u, "xcon=%u " 
						"returns %s: XMW_CONN_GetFromTag returned %u!",
						connectionHandle,
						MetaUtlStatusToString(metaStatus),
						xStatus);
		return(metaStatus);
	}

	/* Get stream component info first for the video stream, since if there's a video stream - its' the master stream
	and the only master stream. If there's no video stream AT ALL, then check for audio stream, since we're probably
	on a radio channel */
	if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
												 mwXcon,
												 &component_ref,
												 &is_running,
												 &componentInfo)) != XSTATUS_OK)
	   || (is_running != XTRUE)	)
	{
		META_PRINT_3  (moduleDebug, 
					  "MetaTvCoreGetTransportStreamType:(xcon=%u):"
					  "XMW_CONN_GetStreamComponentInfo returned %u is_running %s on video",
					  connectionHandle,
					  xStatus,
					  ((is_running == XTRUE)?("XTRUE"):("XFALSE")));

		component_ref.stream_type = MW_XSTREAM_AUDIO_T;
		if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
											mwXcon,
											&component_ref,
											&is_running,
											&componentInfo)) != XSTATUS_OK)
		   || (is_running != XTRUE)	)
		{
#ifdef META_BDL		
			META_PRINT_3(moduleDebug, 
				"MetaTvCoreGetTransportStreamType:(xcon=%u):"
				"XMW_CONN_GetStreamComponentInfo returned %u is_running %s on audio",
				connectionHandle,
				xStatus,
				((is_running == XTRUE)?("XTRUE"):("XFALSE")));

			component_ref.stream_type = MW_XSTREAM_CNP_T;

			/*
				if it is a regular record (not BDL), the macro 
				(META_ARE_FILES_USED_IN_REC) will return true, so we won't call 
				XMW_CONN_GetStreamComponentInfo. and error will be returned.
			*/
			if (	(META_ARE_FILES_USED_IN_REC(actionType))
				||	((xStatus = XMW_CONN_GetStreamComponentInfo (
													mwXcon,
													&component_ref,
													&is_running,
													&componentInfo)) != X_OK)
				||	(is_running != XTRUE)
				)
			{
#endif		  
				metaStatus = META_FAILURE;

				META_PRINT_1  (META_MESSAGE_FATAL, 
							  "MetaTvCoreGetTransportStreamType: "
							  "XMW_CONN_GetStreamComponentInfo returned %u for "
							  "all types, return META_FAILURE!",
							  xStatus);

				XDEBUG_EXTAFTER_3(0u, "xcon=%u "
								"XMW_CONN_GetStreamComponentInfo returned %u for "
								"all types, return %s!",
								connectionHandle,
								xStatus,
								MetaUtlStatusToString(metaStatus));

				return(metaStatus);
			}
#ifdef META_BDL				
			else
			{
				META_PRINT_0(moduleDebug, 
					"MetaTvCoreGetTransportStreamType: "
					"XMW_CONN_GetStreamComponentInfo returned OK for "
					"MW_XSTREAM_CNP_T!");
			}
		}
#endif				
		else
		{
			META_PRINT_0  (moduleDebug, 
						  "MetaTvCoreGetTransportStreamType: "
						  "XMW_CONN_GetStreamComponentInfo returned OK for "
						  "MW_XSTREAM_AUDIO_T!");
		}
	}

	switch(componentInfo.stream_info.transport_type)
	{
		
		case XSTREAM_TRANSPORT_TYPE_UNDEF:
		{
			*pTSType = META_TRANSPORT_STREAM_UNDEF;
		
			break;
		}
		
		case XSTREAM_TRANSPORT_TYPE_MPEG2:
		{
			*pTSType = META_TRANSPORT_STREAM_MPEG2;
		
			break;
		}
		
		case XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY:
		{
			*pTSType = META_TRANSPORT_STREAM_DSS;
		
			break;
		}

		default:
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_FATAL, "MetaTvCoreGetTransportStreamType : unexpected transport stream type :%u",
				          componentInfo.stream_info.transport_type);

			XDEBUG_EXTAFTER_3(0u, "xcon=%u "
							  "unexpected transport stream type :%u. Returns %s",
							  connectionHandle,
							  componentInfo.stream_info.transport_type,
							  MetaUtlStatusToString(metaStatus));
			return(metaStatus);
		}

	}

	XDEBUG_EXTAFTER_3(0u, "xcon=%u "
					  "returns %s, *pTSType=%d",
					  connectionHandle,
					  MetaUtlStatusToString(metaStatus),
					  *pTSType);

	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaTvCoreGetEncodingStreamType	(XCONNECTION			connectionHandle,
											 META_ENCODING_STREAM_TYPE		*pEncType)
{
	META_STATUS					metaStatus;	
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	XDEBUG_DEFINE_FUNC(MetaTvCoreGetEncodingStreamType)
	
	XDEBUG_EXTBEFORE_1(0u, "called, xcon=%u",
					connectionHandle);	

	*pEncType = META_ENCODING_STREAM_UNDEF;

	metaStatus = META_SUCCESS;
	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;

		META_PRINT_2  (META_MESSAGE_FATAL, "MetaTvCoreGetEncodingStreamType(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);

		XDEBUG_EXTAFTER_3(0u, "xcon=%u "
					"returns %s: XMW_CONN_GetFromTag returned %u!",
					connectionHandle,
					MetaUtlStatusToString(metaStatus),
					xStatus);

		return(metaStatus);
	}


	/* Get stream component info first for the video stream, since if there's a video stream - its' the master stream
	and the only master stream. If there's no video stream AT ALL, then check for audio stream, since we're probably
	on a radio channel */
	if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
												 mwXcon,
												 &component_ref,
												 &is_running,
												 &componentInfo)) != XSTATUS_OK)
	   || (is_running != XTRUE)	)
	{
		META_PRINT_3  (moduleDebug, 
					  "MetaTvCoreGetEncodingStreamType:(xcon=%u):"
					  "XMW_CONN_GetStreamComponentInfo returned %u is_running %s on video",
					  connectionHandle,
					  xStatus,
					  ((is_running == XTRUE)?("XTRUE"):("XFALSE")));

		component_ref.stream_type = MW_XSTREAM_AUDIO_T;
		if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
											mwXcon,
											&component_ref,
											&is_running,
											&componentInfo)) != XSTATUS_OK)
		   || (is_running != XTRUE)	)
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_FATAL, 
						  "MetaTvCoreGetEncodingStreamType: "
						  "XMW_CONN_GetStreamComponentInfo returned %u for both"
						  " video and audio types, return META_FAILURE!",
						  xStatus);

			XDEBUG_EXTAFTER_3(0u, "xcon=%u "
					"XMW_CONN_GetStreamComponentInfo returned %u for both"
					" video and audio types, return %s!",
					connectionHandle,
					xStatus,
					MetaUtlStatusToString(metaStatus));

			return(metaStatus);
		}
		else
		{
			META_PRINT_0  (moduleDebug, 
						  "MetaTvCoreGetEncodingStreamType: "
						  "XMW_CONN_GetStreamComponentInfo returned OK for "
						  "MW_XSTREAM_AUDIO_T!");
		}
	}

	switch(componentInfo.encoding_type)
	{
		
		case XSTREAM_ENCODING_TYPE_UNDEF:
		{
			*pEncType = META_ENCODING_STREAM_UNDEF;
			break;
		}
		
		case XSTREAM_ENCODING_TYPE_VIDEO_H262:
		{
			*pEncType = META_ENCODING_STREAM_MPEG2;
		
			break;
		}
		
		case XSTREAM_ENCODING_TYPE_VIDEO_H264:
		{
			*pEncType = META_ENCODING_STREAM_AVC;
		
			break;
		}
		case XSTREAM_ENCODING_TYPE_VIDEO_H265:
		{
			*pEncType = META_ENCODING_STREAM_HEVC;

			break;
		}
		/* audio encoding types */
		case XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3:  /* MPEG1 ISO-11172-3 audio */
		case XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3:  /* MPEG2 ISO-13818-3 audio */
		case XSTREAM_ENCODING_TYPE_AUDIO_AAC: /* MPEG2 ISO-13818-7 Advanced Audio Coding audio */
		case XSTREAM_ENCODING_TYPE_AUDIO_AC3: /* ATSC Standard Digital Audio Compression Rev. A aka AC3 */
		case XSTREAM_ENCODING_TYPE_AUDIO_EAC3:
		{
			*pEncType = META_ENCODING_STREAM_AUDIO;
			break;
		}

		default:
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_FATAL, "MetaTvCoreGetEncodingStreamType : unexpected encoding stream type :%u",
				          componentInfo.encoding_type);

			XDEBUG_EXTAFTER_3(0u, "xcon=%u "
						"unexpected encoding stream type :%u. Return %s",
						connectionHandle,
				        componentInfo.encoding_type,
						MetaUtlStatusToString(metaStatus));

			return(metaStatus);
		}

	}

	XDEBUG_EXTAFTER_3(0u, "xcon=%u "
					"*pEncType=%u. Return %s",
					connectionHandle,
					*pEncType ,
					MetaUtlStatusToString(metaStatus));
	
	return(metaStatus);
}

/*===========================================================================*/
META_STATUS MetaTvCoreGetStreamProperties   (XCONNECTION			connectionHandle,
											 META_STREAM_PROPERTIES		*pProperties)
{
	META_STATUS					metaStatus;	
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	XDEBUG_DEFINE_FUNC(MetaTvCoreGetStreamProperties)
	
	XDEBUG_EXTBEFORE_1(0u, "called, xcon=%u",
					connectionHandle);	
	
	metaStatus = META_SUCCESS;
	*pProperties = META_STREAM_PROPERTIES_NONE;

	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;

		META_PRINT_2  (META_MESSAGE_FATAL, "MetaTvCoreGetStreamProperties(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);

		XDEBUG_EXTAFTER_3(0u, "xcon=%u "
						"return %s: XMW_CONN_GetFromTag returned %u!",
						connectionHandle,
					  	MetaUtlStatusToString(metaStatus),
						xStatus);
		return(metaStatus);
	}

	/* Get stream component info first for the video stream, since if there's a video stream - its' the master stream
	and the only master stream. If there's no video stream AT ALL, then check for audio stream, since we're probably
	on a radio channel */
	if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
												 mwXcon,
												 &component_ref,
												 &is_running,
												 &componentInfo)) != XSTATUS_OK)
	   || (is_running != XTRUE)	)
	{
		META_PRINT_3  (moduleDebug, 
					  "MetaTvCoreGetStreamProperties:(xcon=%u):"
					  "XMW_CONN_GetStreamComponentInfo returned %u is_running %s on video",
					  connectionHandle,
					  xStatus,
					  ((is_running == XTRUE)?("XTRUE"):("XFALSE")));

		component_ref.stream_type = MW_XSTREAM_AUDIO_T;
		if(   ((xStatus=XMW_CONN_GetStreamComponentInfo (
											mwXcon,
											&component_ref,
											&is_running,
											&componentInfo)) != XSTATUS_OK)
		   || (is_running != XTRUE)	)
		{
			metaStatus = META_FAILURE;

			META_PRINT_1  (META_MESSAGE_FATAL, 
						  "MetaTvCoreGetStreamProperties: "
						  "XMW_CONN_GetStreamComponentInfo returned %u for both"
						  " video and audio types, return META_FAILURE!",
						  xStatus);

			XDEBUG_EXTAFTER_3(0u, "xcon=%u "
							"XMW_CONN_GetStreamComponentInfo returned %u for both"
							" video and audio types, return %s!",
							connectionHandle,
							xStatus,
							MetaUtlStatusToString(metaStatus));

			return(metaStatus);
		}
		else
		{
			META_PRINT_0  (moduleDebug, 
						  "MetaTvCoreGetStreamProperties: "
						  "XMW_CONN_GetStreamComponentInfo returned OK for "
						  "MW_XSTREAM_AUDIO_T!");
		}
	}

	if(componentInfo.stream_info.system_type == XSTREAM_SYSTEM_TYPE_ATSC)
	{
		*pProperties = META_STREAM_PROPERTIES_ALWAYS_CLEAR;
	}

	else
	{
		*pProperties = META_STREAM_PROPERTIES_NONE;
	}

	XDEBUG_EXTAFTER_3(0u, "xcon=%u "
				"*pProperties=%u. Return %s",
				connectionHandle,
				*pProperties,
		  		MetaUtlStatusToString(metaStatus));
	
	return(metaStatus);
}

#ifdef HR20
/*===========================================================================*/
META_STATUS MetaTvCoreGetSysLogLevel		(META_MESSAGE_LEVEL		messageLevel,
											 int				   *pSysLogLevel)
{

	switch (messageLevel)
	{
	case META_MESSAGE_ALL:
		*pSysLogLevel = LOG_DEBUG;
		break;
	case META_MESSAGE_DEBUG:
		*pSysLogLevel = LOG_INFO;
		break;
	case META_MESSAGE_FATAL:
	case META_MESSAGE_REQUIRED:
	case META_MESSAGE_NONE:
		*pSysLogLevel = LOG_ERR;
		break;
	default:
		pSysLogLevel = LOG_DEBUG;
		break;
	}

	return(META_SUCCESS);
}
#endif

#ifdef XTVSER_FEATURE_MDI_C2S
/*===========================================================================*/
META_STATUS MetaTvCoreTranslateEsPids( XCONNECTION		 connectionHandle,
									   PID_ENTRY		*pPidEntry,
									   int 				 numberOfPids,	
									   META_PID_ENTRY	*pMainMetaPidEntry)
{
	META_STATUS		metaStatus;
	int				i;
	int				mainPidIndex; /*videoPid, 
								  or in case of audio only channel - audioPid*/

	metaStatus = META_FAILURE;

	/* 
		loop - go over pPidEntry,  
		find the video pid, 
		and for each field of it, 
		translate it and create pMainMetaPidEntry
	*/ 
	for (i = 0, mainPidIndex = -1; i < numberOfPids; i++)
	{
		if (pPidEntry[i].pidType == MW_XSTREAM_VIDEO_T) 
		{
			mainPidIndex = i;
			break;	/* we have found a video pid */
		}
		
		/* 
		  for audio-only channels,
		  we save the index of some audio pid (it does not matter which)
		*/
		if (pPidEntry[i].pidType == MW_XSTREAM_AUDIO_T)
		{
			mainPidIndex=i;
		}
	}

	if (mainPidIndex != -1) /* we have found a video pid or an audio pid */
	{
		metaStatus = META_SUCCESS;

		/* The actual translation */

		/* ES PID */
		pMainMetaPidEntry->esPid = (META_PID)(pPidEntry[mainPidIndex].esPid);

		/* PID Type (Video or Audio) */
		switch (pPidEntry[mainPidIndex].pidType)
		{
			case MW_XSTREAM_VIDEO_T:
			{
				pMainMetaPidEntry->pidType = META_VIDEO_PID;
				break;
			}
			case MW_XSTREAM_AUDIO_T:
			{
				pMainMetaPidEntry->pidType = META_AUDIO_PID;
				break;
			}
			default:
			{
				META_PRINT_2(META_MESSAGE_FATAL, 
							 "MetaTvCoreTranslateEsPids(xcon=%u): "
							 "invalid Pid type %u!",
							 connectionHandle,
							 pPidEntry[mainPidIndex].pidType);

				metaStatus = META_FAILURE;
			}
		}

		/* Encoding Type */
		switch (pPidEntry[mainPidIndex].encType)
		{
			case XSTREAM_ENCODING_TYPE_UNDEF:
			{
				pMainMetaPidEntry->encType = META_ENCODING_STREAM_UNDEF;
				break;
			}
			case XSTREAM_ENCODING_TYPE_VIDEO_H262:
			{
				pMainMetaPidEntry->encType = META_ENCODING_STREAM_MPEG2;
				break;
			}
			case XSTREAM_ENCODING_TYPE_VIDEO_H264:
			{
				pMainMetaPidEntry->encType = META_ENCODING_STREAM_AVC;
				break;
			}
			case XSTREAM_ENCODING_TYPE_VIDEO_H265:
			{
				pMainMetaPidEntry->encType = META_ENCODING_STREAM_HEVC;
				break;
			}
			/* audio encoding types */
			case XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3:  /* MPEG1 ISO-11172-3 audio */
			case XSTREAM_ENCODING_TYPE_AUDIO_ISO_13818_3:  /* MPEG2 ISO-13818-3 audio */
			case XSTREAM_ENCODING_TYPE_AUDIO_AAC: /* MPEG2 ISO-13818-7 Advanced Audio Coding audio */
			case XSTREAM_ENCODING_TYPE_AUDIO_AC3: /* ATSC Standard Digital Audio Compression Rev. A aka AC3 */
			case XSTREAM_ENCODING_TYPE_AUDIO_EAC3:
			{
				pMainMetaPidEntry->encType = META_ENCODING_STREAM_AUDIO;
				break;
			}
			default:
			{
				META_PRINT_2(META_MESSAGE_FATAL, 
							 "MetaTvCoreTranslateEsPids(xcon=%u): "
							 "invalid encoding type %u!",
							 connectionHandle,
							 pPidEntry[mainPidIndex].encType);

				metaStatus = META_FAILURE;
			}
		}

		/* Transport Type */
		switch (pPidEntry[mainPidIndex].tsType)
		{
			case XSTREAM_TRANSPORT_TYPE_UNDEF:
			{
				pMainMetaPidEntry->tsType = META_TRANSPORT_STREAM_UNDEF;
				break;
			}
			case XSTREAM_TRANSPORT_TYPE_MPEG2:
			{
				pMainMetaPidEntry->tsType = META_TRANSPORT_STREAM_MPEG2;
				break;
			}
			case XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY:
			{
				pMainMetaPidEntry->tsType = META_TRANSPORT_STREAM_DSS;
				break;
			}
			default:
			{
				META_PRINT_2(META_MESSAGE_FATAL, 
							 "MetaTvCoreTranslateEsPids(xcon=%u): "
							 "invalid transport type %u!",
							 connectionHandle,
							 pPidEntry[mainPidIndex].tsType);

				metaStatus = META_FAILURE;
			}
		}

		/* System Type / ES Properties */
		if (pPidEntry[mainPidIndex].systemType == XSTREAM_SYSTEM_TYPE_ATSC)
		{
			pMainMetaPidEntry->esProperties = META_STREAM_PROPERTIES_ALWAYS_CLEAR;
		}
		else
		{
			pMainMetaPidEntry->esProperties = META_STREAM_PROPERTIES_NONE;
		}
	}
	else
	{
		META_PRINT_1(META_MESSAGE_FATAL, 
					 "MetaTvCoreTranslateEsPids(xcon=%u): "
					 "failed to find a video pid or an audio pid",
					 connectionHandle);
	}
	return (metaStatus);	
}
#endif

/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/

/*===========================================================================*/
META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat)
{

	META_PRINT_1  (moduleDebug, "%s", helloString);

	return(META_SUCCESS);
}
