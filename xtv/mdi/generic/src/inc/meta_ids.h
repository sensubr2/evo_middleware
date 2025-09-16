/*===========================================================================*/
/** @mainpage meta_ids.h -- Meta Manager IFrame detection include file
 * 
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection for DSS facility, from within the Meta Manager.
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 * @author Stephane Khelifi
 *
 * @date 11/16/04
 *
 * @image html nds_color.jpg
 *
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
 *  This function initializes the module.  This involves any required
 *  initialization of static data within the module.
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameDSSInit	(void);

/*===========================================================================*/
/** @brief Print information about a Context's play buffers
 *
 *	@param[in] contextHandle		Context for which the information is required	
 *
 *	@param[in] fullStat				indicates how much status info to print	
 *
 *  @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameDSSStat	(META_CONTEXT		contextHandle,
									 int				fullStat);


/** @} 
    * End of group belonging
    */
