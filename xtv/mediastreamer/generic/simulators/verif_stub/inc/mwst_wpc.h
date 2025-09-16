/*******************************************************************************
 *
 * mwst_wpc.h -- Middleware stub include file
 *
 * This file contains all definitions required for access to the Middleware
 * stub for Windows PC, other than those defined in meta_mw.h.
 *
 * Copyright (C) 2002 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 21-10-02 11:16 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaMwSetXconPid	(XCONNECTION			connectionHandle,
								 META_PID_TYPE			pidType,
								 META_PID				pid);
