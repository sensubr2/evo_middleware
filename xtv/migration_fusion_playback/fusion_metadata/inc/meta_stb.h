/*===========================================================================*/
/** @mainpage  meta_stb.h -- XTV Services (Metadata) STB-specific include file
 *
 *  This file contains all definitions required for access to the XTV Services
 *  (Metadata) STB-specific services.
 *
 *  Copyright (C) 2000 NDS.  All rights reserved.
 *
 * @author Eric Goldstein
 *
 * @date 31-07-03
 *
 * @image html nds_color.jpg
 */
/*===========================================================================*/


#ifndef _INC_META_STB
#define _INC_META_STB

#include "meta_def.h"

/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
  In the metadata manager each master context has its play context and each
  play context has its master context and thus their maximal number is the same (META_MAX_CONTEXTS).
 */

/* not defining any more META_MAX_PDL_CONTEXTS - since we use META_MAX_CONTEXTS instead (to be less ifdef dependent)
	not defining any more VER_MAX_RECORD_CONTEXTS, VER_MAX_PLAY_CONTEXTS & MEM_POOL_LW since they
	calculated dynamically during the init according to config files */
#if 0
#if defined (META_BUILD_FUSION) && defined (META_BUILD_ES_PES_INDEXING) && defined (META_COGECO)
	/* cojeco */
	/* at WP1861.2 (WPCQ1085178) the maximum MAX_CONCURRENT_CONNECTIONS is 30 , adding 1 gc, 2 conversions*/
	/* no CA so no late PECM so each recording is only 1 */
	#define META_MAX_CONTEXTS				33U
#elif defined (META_BUILD_FUSION) && defined (META_BUILD_ES_PES_INDEXING)
	/* UPC, GET & CANCAL-D*/
	/* at WP1861.2 (WPCQ1085178) the maximum MAX_CONCURRENT_CONNECTIONS is 20 , adding 1 gc, 2 conversions*/
	/* no CA so no late PECM so each recording is only 1 */
	#define META_MAX_CONTEXTS				23U
#elif defined (META_BUILD_MHA)
	/* MHA */
	/* Assuming 4sr, 1 playbacks, 1 pdl (conversion of legacy recordings) and 1 extra */
	#define META_MAX_CONTEXTS				7U
#elif defined (META_BUILD_FUSION) && defined (META_SHARED_PLANNER)
	/* darwin */
	/* assuming 2sr*2 for recordings (we double it to handle late pecm), 1 playbacks, 1 gc, 2 conversions, 1 pdl/BDL,
		5 substitutions, 2 for shared planner (1 gc + 1 min play) and 1 extra */
	#define META_MAX_CONTEXTS				17U
#elif defined (META_BUILD_FUSION)
	/* gpvr */
	/* assuming 2sr*2 for recordings (we double it to handle late pecm), 1 playbacks, 1 gc, 2 conversions, 1 pdl/BDL, 5 substitutions and 1 extra */
	#define META_MAX_CONTEXTS				15U
#else /* the default */
	/* assuming 2sr*2 for recordings (we double it to handle late pecm), 1 playbacks, 1 gc, 2 conversion, 1 pdl/BDL */
	#define META_MAX_CONTEXTS				9U
#endif
#endif

/*
  This prototype has been moved to meta_def.h, so that only that one file need
  be included in order to start the Metadata.  This file (meta_stb.h) is needed
  only by the Metadata sources.
  In legacy system MetaInit is called by third-party components and that's why
  it must be in meta_def that is an external API.
META_STATUS MetaInit	(META_MESSAGE_LEVEL		messageLevel);
 */

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief	 Metadata Finish initialization that needs Rasp data.
 *
 *	This finishes the initialization of the Metadata that needs Rasp data.  Could not be done previously
 *		since couldn't call Rasp at earlier stage
 *
 *
 *	@return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
//META_STATUS MetaEnableRasp (void);

/*===========================================================================*/
/** @brief  XTV Services (Metadata) shutdown
 *
 *  This function releases the XTV Services (Metadata) resources.
 *
 *
 * CURRENTLY THIS IS A STUB
 *
 *	@return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaShutdown (void);


#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief  Print information about a recording
 *
 * This function shows the current status of a context.  This involves showing
 * the current status of all of the components initialized in MetaInit.
 *
 *	@param[in] masterConHandle	Master Context number
 *
 *	@param[in] fullStat	indicates detail of status information requested
 *
 *	@return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
void MetaRecordStat	(META_CONTEXT			masterConHandle,
							 int					fullStat);
#endif

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief  Print information about a playback
 *
 * This function shows the current status of a context.  This involves showing
 * the current status of all of the components initialized in MetaInit.
 *
 *	@param[in] playConHandle	Context number
 *
 *	@param[in] fullStat	indicates detail of status information requested
 *
 *	@return META_SUCCESS if successful, failure status otherwise
 */
/*===========================================================================*/
META_STATUS MetaPlayStat	(META_CONTEXT			playConHandle,
							 int					fullStat);
#endif

/** @}
    * End of group belonging
    */

#endif  /* _INC_META_STB */
