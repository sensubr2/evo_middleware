/*===========================================================================*/
/** @mainpage meta_ifd.h -- Meta Manager IFrame detection include file
 *
 * This file contains definitions for access to the Meta Manager's IFrame
 * detection facility, from within the Meta Manager.
 *
 * Copyright (C) 2003 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 11-02-04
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
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaDetectInit	(void);

/*===========================================================================*/
/** @brief Print detection information about a context
 *
 *   This function shows the current status of a context.
 *  
 *	 @param[in]	contextHandle		Context number
 *  
 *	 @param[in] fullStat			whether to print a full/partiol stat
 *									= currently, not in use = 
 *
 *   @return META_SUCCESS			if successfuly found contextHandle
 *									failure status if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS MetaDetectContextStat	(META_CONTEXT		contextHandle,
									 int				fullStat);


/** @} 
    * End of group belonging
    */
