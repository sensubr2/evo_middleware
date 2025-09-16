/*******************************************************************************
 *
 * meta_idt.h -- Meta Manager IFrame detection include file
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection for A3 (ATSC encoding) facility, from within the Meta Manager.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 $Date:$
 *					 $Revision:$
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaIFrameATSCInit	(void);

META_STATUS MetaIFrameATSCStat	(META_CONTEXT		contextHandle,
									 int				fullStat);
