/*******************************************************************************
 *
 * meta_ids.h -- Meta Manager IFrame detection include file
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection for DSS facility, from within the Meta Manager.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 $Date: 11/16/04 4:00p $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaIFrameDSSInit	(void);

META_STATUS MetaIFrameDSSStat	(META_CONTEXT		contextHandle,
									 int				fullStat);
