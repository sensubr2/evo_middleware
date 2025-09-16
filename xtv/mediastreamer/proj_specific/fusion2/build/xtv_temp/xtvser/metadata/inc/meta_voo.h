/*******************************************************************************
 *
 * meta_voo.h -- XTV Services (Metadata) TV Core interface include file for
 * 				 the voom project
 *
 * This file contains voom project definitions required for access to
 * TV Core specific functions required by XTV Services (Metadata).
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Barak Ginat
 *					 $Date: 28.11.04 14:48 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


#include "meta_mw.h"

/******************** TYPE DEFINITIONS ****************************************/

typedef enum
{
    PID_TYPE_VIDEO,
    PID_TYPE_AUDIO
    /* TBD -- other types as required */
} PID_TYPE;

typedef struct
{
    PID_TYPE    type;
    XUSHORT    subtype;     /* TBD -- e.g., for multiple audio */
    XUSHORT    pid;
} PID_DESC;


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaTvCoreInit	(void);

META_STATUS MetaTvCorePostInit	(void);

META_STATUS MetaTvCoreGetXconPid	(XCONNECTION			connectionHandle,
									 META_PID_TYPE			pidType,
									 META_PID			   *pPid);

META_STATUS MetaTvCorePrintStatus	(META_CONTEXT			contextHandle,
									 int					fullStat);

META_STATUS MetaSetRecordingPids 	(XCONNECTION   			connectionHandle,
                                  	PID_DESC      			aPidDesc[],
                                  	unsigned int  			numPids);
