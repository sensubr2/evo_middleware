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

#define FILE_NAME			"$Workfile: Meta_cor.c $"


static const char *helloString		= FILE_NAME;


#include <stddef.h>
#ifndef STBS_PROBLEMS
#include <syslog.h>
#else

/* taken from /usr/include/sys/syslog.h  */
#define	LOG_EMERG	0	/* system is unusable */
#define	LOG_ALERT	1	/* action must be taken immediately */
#define	LOG_CRIT	2	/* critical conditions */
#define	LOG_ERR		3	/* error conditions */
#define	LOG_WARNING	4	/* warning conditions */
#define	LOG_NOTICE	5	/* normal but significant condition */
#define	LOG_INFO	6	/* informational */
#define	LOG_DEBUG	7	/* debug-level messages */

#endif
#ifdef HMC_PROJ
#include "xt_t448.h"
#else
#include "xt_t048.h"
#endif
#include "meta_def.h"
#include "meta_utl.h"
#include "meta_tvc.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/*
  This variable may be set to 0, at run time, to suppress printing of debug
  messages from this module.
 */
static META_MESSAGE_LEVEL		moduleDebug = META_MESSAGE_DEBUG;


/******************** GLOBAL FUNCTIONS ****************************************/


/******************************************************************************
 *
 * MetaTvCoreGetXconPid -- get a PID for an XConnection
 *
 * This function is called to get the value of a particular PID in an active
 * XConnection.
 *
 * INPUTS
 *		connectionHandle		XConnection for which to get the PID
 *		pidType					the type of PID to return
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pPid					-> returned PID, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid)
{
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon; 

	*pPid = META_INVALID_PID;

	switch (pidType)
	{
		case META_VIDEO_PID:
			component_ref.stream_type = MW_XSTREAM_VIDEO_T;
			break;

		case META_PCR_PID:
			component_ref.stream_type = MW_XSTREAM_PCR_T;
			break;

		default:
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u): invalid Pid type %u!",
						  connectionHandle,
						  pidType);
			return(META_FAILURE);
	}
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u,pidType=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  pidType,
					  xStatus);
		return(META_FAILURE);
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,
												 &component_ref,
												 &is_running,
												&componentInfo)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetXconPid(xcon=%u,pidType=%u): XMW_CONN_GetStreamComponentInfo returned %u!",
					  connectionHandle,
					  pidType,
					  xStatus);
		return(META_FAILURE);
	}

	*pPid = (XUSHORT)componentInfo.pid;

	MetaUtlPrintf(moduleDebug, "MetaTvCoreGetXconPid(xcon=%u pidType=%u): PID = %u.",
				  connectionHandle,
				  pidType,
				  *pPid );

	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaTvCoreGetAnsiTime -- get time in ANSI format
 *
 * This function is called to get the current time in ANSI format, i.e., seconds
 * since 1-Jan-1970 0:00.
 *
 * INPUTS
 *		none
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pAnsiTime				-> returned time, if META_SUCCESS
 *								-> 0, otherwise
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetAnsiTime	(XULONG				   *pAnsiTime)
{
	XSTATUS						xStatus;
	XTIME						xTime;

	*pAnsiTime = 0;
	if ((xStatus = XMW_TIME_GetCurrent(&xTime)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetAnsiTime: XMW_TIME_GetCurrent returned status %u!",
					  xStatus);
		return(META_FAIL_INVALID_TIME);
	}

	*pAnsiTime = xTime.time;
	return(META_SUCCESS);
}


/******************************************************************************
 *
 * MetaTvCoreGetTransportStreamType -- get the transport stream type
 *									   for an XConnection
 *
 * 
 * INPUTS
 *		connectionHandle		XConnection for which to get the transport 
 *								stream type
 *		
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pTSType				-> returned transport stream type, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetTransportStreamType (XCONNECTION			            connectionHandle,
											  META_TRANSPORT_STREAM_TYPE		*pTSType)
{
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	*pTSType = META_TRANSPORT_STREAM_UNDEF;

	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetTransportStreamType(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);
		return(META_FAILURE);
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,
												 &component_ref,
												 &is_running,
												 &componentInfo)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetTransportStreamType: XMW_CONN_GetStreamComponentInfo returned %u!",
					  xStatus);

		return(META_FAILURE);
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

/*              gm@nds - removed since XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY was removed from the fusion 2 tree */
/* 		case XSTREAM_TRANSPORT_TYPE_DIRECTV_LEGACY: */
/* 		{ */
/* 			*pTSType = META_TRANSPORT_STREAM_DSS; */
		
/* 			break; */
/* 		} */

		default:
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetTransportStreamType : unexpected transport stream type :%u",
				          componentInfo.stream_info.transport_type);

			return(META_FAILURE);
		}

	}
	
	return(META_SUCCESS);


}


/******************************************************************************
 *
 * MetaTvCoreGetEncodingStreamType -- get the encoding stream type for 
 *                                    an XConnection
 *
 * 
 * INPUTS
 *		connectionHandle		XConnection for which to get the encoding 
 *								streamtype
 *		
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pEncType			-> returned encoding stream type, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetEncodingStreamType	(XCONNECTION			connectionHandle,
											 META_ENCODING_STREAM_TYPE		*pEncType)
{
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	*pEncType = META_ENCODING_STREAM_UNDEF;

	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetEncodingStreamType(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);
		return(META_FAILURE);
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,
												 &component_ref,
												 &is_running,
												 &componentInfo)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetEncodingStreamType: XMW_CONN_GetStreamComponentInfo returned %u!",
					  xStatus);

		return(META_FAILURE);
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

		default:
		{
			MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetEncodingStreamType : unexpected encoding stream type :%u",
				          componentInfo.encoding_type);

			return(META_FAILURE);
		}

	}
	
	return(META_SUCCESS);

}



/******************************************************************************
 *
 * MetaTvCoreGetStreamProperties -- get the stream properties for an XConnection
 *
 * 
 * INPUTS
 *		connectionHandle		XConnection for which to get the stream properties
 *		
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *		pProperties			-> returned stream properties, if META_SUCCESS
 *
 ******************************************************************************/

META_STATUS MetaTvCoreGetStreamProperties   (XCONNECTION			connectionHandle,
											 META_STREAM_PROPERTIES		*pProperties)
{
	XSTATUS						xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon;

	*pProperties = META_STREAM_PROPERTIES_NONE;

	component_ref.stream_type = MW_XSTREAM_VIDEO_T;
	component_ref.stream_subtype = 0;

	if((xStatus=XMW_CONN_GetFromTag (connectionHandle, &mwXcon)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetStreamProperties(xcon=%u): XMW_CONN_GetFromTag returned %u!",
					  connectionHandle,
					  xStatus);
		return(META_FAILURE);
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,
									 &component_ref,
									 &is_running,
									 &componentInfo)) != X_OK)
	{
		MetaUtlPrintf(META_MESSAGE_ERROR, "MetaTvCoreGetStreamProperties: XMW_CONN_GetStreamComponentInfo returned %u!",
					  xStatus);

		return(META_FAILURE);
	}

	if(componentInfo.stream_info.system_type == XSTREAM_SYSTEM_TYPE_ATSC)
	{
		*pProperties = META_STREAM_PROPERTIES_ALWAYS_CLEAR;
	}

	else
	{
		*pProperties = META_STREAM_PROPERTIES_NONE;
	}

	
	return(META_SUCCESS);

}

/******************************************************************************
 *
 * MetaTvCoreGetSysLogLevel -- translate META_MESSAGE_LEVEL to syslog level
 *
 * INPUTS
 *		messageLevel			message level
 *
 * OUTPUTS
 *		pSysLogLevel			syslog level
 *		returns					META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/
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
	case META_MESSAGE_ERROR:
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

/******************** LOCAL FUNCTIONS *****************************************/

/******************** TEST FUNCTIONS ******************************************/

/******************************************************************************
 *
 * MetaTvCorePrintStatus -- show status for a Metadata Context
 *
 * This function is called, for test purposes, to show the status of the module.
 *
 * INPUTS
 *		contextHandle			Metadata Context for which to print status
 *		fullStat				indicates how much status info to print
 *
 * OUTPUTS
 *		returns				META_SUCCESS if successful, failure status otherwise
 *
 ******************************************************************************/

META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat)
{

	MetaUtlPrintf(moduleDebug, helloString);

	return(META_SUCCESS);
}

