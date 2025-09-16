/*******************************************************************************
 *
 * meta_stb.h -- XTV Services (Metadata) STB-specific include file
 *
 * This file contains all definitions required for access to the XTV Services
 * (Metadata) STB-specific services.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 31-07-03 15:46 $
 *					 $Revision: 19 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
  Memory pool and the maximal number of contexts that may be active at once
  definitions.
  VER_MAX_RECORD_CONTEXTS and VER_MAX_PLAY_CONTEXTS are only used by meta_ver.c.
  In meta_ver.c the master and play contexts are independent.
  In the metadata manager each master context has its play context and each 
  play context has its master context and thus their maximal number is the same.
 */
#ifdef META_DUAL_DECODE
	#define META_MAX_CONTEXTS				16
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			2
	#define MEM_POOL_LW				(370000 / sizeof(XULONG))
#elif META_BUILD_HN_CLIENT
	#define META_MAX_CONTEXTS				1
	#define VER_MAX_RECORD_CONTEXTS			0
	#define VER_MAX_PLAY_CONTEXTS			1
	#define MEM_POOL_LW				(172000 / sizeof(XULONG))
#elif META_BUILD_HN /* server */
	#define META_MAX_CONTEXTS				16
	#define VER_MAX_RECORD_CONTEXTS			8
	#define VER_MAX_PLAY_CONTEXTS			4
	#define MEM_POOL_LW				(614000 / sizeof(XULONG))
#elif MEDIA_STREAMER /* 10 index frames per second */
	#define META_MAX_CONTEXTS				8
	#define VER_MAX_RECORD_CONTEXTS			4
	#define VER_MAX_PLAY_CONTEXTS			1
	#define MEM_POOL_LW				(270000 / sizeof(XULONG))
#else /* the default, i.e. 2SR */
	#define META_MAX_CONTEXTS				8
	#define VER_MAX_RECORD_CONTEXTS			4
	#define VER_MAX_PLAY_CONTEXTS			1
	#define MEM_POOL_LW				(170000 / sizeof(XULONG))
#endif  

/*
  This prototype has been moved to meta_def.h, so that only that one file need
  be included in order to start the Metadata.  This file (meta_stb.h) is needed
  only by the Metadata sources, and only for debugging purposes.
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel);
 */

META_STATUS MetaRecordStat	(META_CONTEXT			masterConHandle,
						 int					fullStat);

META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat);


