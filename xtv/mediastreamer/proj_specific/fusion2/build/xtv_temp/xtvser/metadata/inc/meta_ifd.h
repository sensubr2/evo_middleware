/*******************************************************************************
 *
 * meta_ifd.h -- Meta Manager IFrame detection include file
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection facility, from within the Meta Manager.
 *
 * Copyright (C) 2003 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 11-02-04 15:42 $
 *					 $Revision: 2 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaDetectInit	(void);

META_STATUS MetaDetectContextStat	(META_CONTEXT		contextHandle,
									 int				fullStat);
