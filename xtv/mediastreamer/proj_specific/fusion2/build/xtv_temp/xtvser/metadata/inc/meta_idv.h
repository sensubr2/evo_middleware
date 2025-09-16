/*******************************************************************************
 *
 * meta_idv.h -- Meta Manager IFrame detection include file
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection for A3 (AVC encoding) facility, from within the Meta Manager.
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

META_STATUS MetaIFrameAVCInit	(void);

META_STATUS MetaIFrameAVCStat	(META_CONTEXT		contextHandle,
									 int				fullStat);
