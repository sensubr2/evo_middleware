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
 *					 $Date: 14-07-03 10:10 $
 *					 $Revision: 5 $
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

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaMwInit	(XULONG				   *memAllocPool,
						 XULONG					poolLongs);

META_STATUS MetaMwPostInit	(void);

META_STATUS MetaMwSetPositionByTime	(XCONNECTION			connectionHandle,
									 META_TIME				time);

META_STATUS MetaMwConvMlcConnection	(XCONNECTION			mlcConnection,
									 XCONNECTION		   *pConnectionHandle);

META_STATUS MetaMwGetXconPid	(XCONNECTION			connectionHandle,
								 META_PID_TYPE			pidType,
								 META_PID			   *pPid);

META_STATUS MetaMwMemAlloc	(XULONG					bytesToAlloc,
							 void				  **ppBuffer);

META_STATUS MetaMwPrint	(char				   *printString);

META_STATUS MetaMwPrintStatus	(META_CONTEXT		contextHandle,
								 int				fullStat);

#endif  /* _INC_META_MW */
