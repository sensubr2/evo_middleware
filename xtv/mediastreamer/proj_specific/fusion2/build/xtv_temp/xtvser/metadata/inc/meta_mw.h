/*******************************************************************************
 *
 * meta_mw.h -- Middleware services include file
 *
 * This file contains the platform-independent API to Middleware (PSC, Core)
 * services for XTV Services (Metadata).
 *
 * Copyright (C) 2001 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 2-12-04 17:36 $
 *					 $Revision: 6 $
 *
 ******************************************************************************/


#ifndef _INC_META_MW
#define _INC_META_MW

/******************** TYPE DEFINITIONS ****************************************/

typedef enum
{
	META_VIDEO_PID,
	META_PCR_PID
} META_PID_TYPE;

typedef enum
{
	META_TRANSPORT_STREAM_UNDEF = 0,
	META_TRANSPORT_STREAM_DSS,
	META_TRANSPORT_STREAM_MPEG2
}META_TRANSPORT_STREAM_TYPE;

typedef enum
{
	META_ENCODING_STREAM_UNDEF = 0,
	META_ENCODING_STREAM_MPEG2,
    META_ENCODING_STREAM_AVC
}META_ENCODING_STREAM_TYPE;



typedef enum
{
	META_STREAM_PROPERTIES_NONE = 0x00,
	META_STREAM_PROPERTIES_AU_DESCRIPTOR = 0x01,
	META_STREAM_PROPERTIES_PVR_DESCRIPTOR = 0x02,
	META_STREAM_PROPERTIES_ALWAYS_CLEAR = 0x04,
	META_STREAM_PROPERTIES_TIME_CODE = 0x08
}META_STREAM_PROPERTIES; 



/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaMwInit	(XULONG				   *memAllocPool,
						 XULONG					poolLongs);

META_STATUS MetaMwPostInit	(void);

META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				time);

META_STATUS MetaMwConvMlcConnection	(XCONNECTION			mlcConnection,
									 XCONNECTION		   *pConnectionHandle);

META_STATUS MetaMwGetPid	(XCONNECTION			connectionHandle,
							 META_PID_TYPE			pidType,
							 META_PID			   *pPid);

META_STATUS MetaMwGetAnsiTime	(XULONG				   *pAnsiTime);

META_STATUS MetaMwMemAlloc	(XULONG					bytesToAlloc,
							 void				  **ppBuffer);

META_STATUS MetaMwPrint	(char				   *printString);

META_STATUS MetaMwSysLog	(int		sysLogLevel,
							 char	   *printString);

META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat);


META_STATUS MetaMwGetTransportStreamType (META_CONTEXT			contextHandle,
    							          META_TRANSPORT_STREAM_TYPE		*pTSType);


META_STATUS MetaMwGetEncodingStreamType	(META_CONTEXT			contextHandle,
    							         META_ENCODING_STREAM_TYPE		*pEncType);


META_STATUS MetaMwGetStreamProperties   (META_CONTEXT			contextHandle, 
    						             META_STREAM_PROPERTIES		*pProperties);


#endif  /* _INC_META_MW */
