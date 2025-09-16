/*******************************************************************************
 *
 * meta_tvc.h -- XTV Services (Metadata) TV Core interface include file
 *
 * This file contains platform-independent definitions required for access to
 * TV Core specific functions required by XTV Services (Metadata).
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 5-12-04 9:34 $
 *					 $Revision: 2 $
 *
 ******************************************************************************/


#include "meta_mw.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid);

META_STATUS MetaTvCoreGetAnsiTime	(XULONG				   *pAnsiTime);

META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat);


META_STATUS MetaTvCoreGetTransportStreamType (XCONNECTION			connectionHandle,
    							              META_TRANSPORT_STREAM_TYPE		*pTSType);


META_STATUS MetaTvCoreGetEncodingStreamType	(XCONNECTION			connectionHandle,
    							             META_ENCODING_STREAM_TYPE		*pEncType);


META_STATUS MetaTvCoreGetStreamProperties   (XCONNECTION			connectionHandle,
    						                 META_STREAM_PROPERTIES		*pProperties);
 

META_STATUS MetaTvCoreGetSysLogLevel		(META_MESSAGE_LEVEL		messageLevel,
											 int				   *pSysLogLevel);
