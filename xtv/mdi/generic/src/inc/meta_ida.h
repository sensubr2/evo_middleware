/*===========================================================================*/
/** @mainpage  meta_ida.h 
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection for A3 (AVC encoding) facility, from within the Meta Manager.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 * 
 * @author Stephane Khelifi
 *
 * @date 11/16/04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/


/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief Module initialization
 *
 * This function initializes the module.  This involves any required
 * initialization of static data within the module.
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameA3Init	(void);

/*===========================================================================*/
/** @brief Print information about a context
 *
 * This function shows the current status of a context.
 *  
 *	 @param[in] contextHandle			Context number
 *	 @param[in] fullStat	                         to show a partial or a complete desciption			
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameA3Stat	(META_CONTEXT		contextHandle,
				int				fullStat);


/** @} 
    * End of group belonging
    */
