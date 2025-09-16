/*******************************************************************************
 *
 * meta_ver.h -- XTV Services (Metadata) to Verifier interface
 *
 * This file contains all definitions for the interface between XTV Services
 * (Metadata) and the Verifier software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaVerifierInit	(int		maxAdvancePrepare);

META_STATUS MetaVerifierPlayStat	(META_CONTEXT		contextHandle,
								 int				fullStat);

META_STATUS MetaVerifierRecordStat	(META_CONTEXT		masterConHandle,
								 int				fullStat);
