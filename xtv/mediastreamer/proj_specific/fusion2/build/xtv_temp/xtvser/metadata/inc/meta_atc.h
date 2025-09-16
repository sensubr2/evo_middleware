/*******************************************************************************
 *
 * meta_atc.h 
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

META_STATUS MetaAtcInit	(void);

META_STATUS MetaAtcContextStatus	(META_CONTEXT		contextHandle,
									 int				fullStat);
