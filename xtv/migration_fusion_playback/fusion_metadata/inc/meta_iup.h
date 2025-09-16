/*===========================================================================*/
/** @mainpage meta_iup.h -- Meta Manager Mpeg2 IFrame (DRM) detection include 
 *							file
 *
 *
 * Copyright (C) 2004 NDS.  All rights reserved.
 *
 * @author Ronni Libson
 *
 * @date 06/17/10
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
/** @brief  Module initialization
 *
 *   This function initializes the module.  This involves any required
 *   initialization of static data within the module.
 *  
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameUPCInit	(void);

/*===========================================================================*/
/** @brief Module initialization
 *
 *   This function initializes the module.  This is called after memory allocation has finished.
 *   Requesting the memory and initializing it.
 *
 *
 *   @return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameUPCSecondInit	(void);

#ifndef META_NON_DEBUG
/*===========================================================================*/
/** @brief  Print information about a context
 *
 *   This function shows the current status of a context.
 *  
 *	 @param[in]	contextHandle		Context number
 *  
 *	 @param[in] fullStat            to show a partial or a complete desciption	
 *
 *   @return META_SUCCESS 
 *
 */
/*===========================================================================*/
META_STATUS MetaIFrameUPCStat	(META_CONTEXT		contextHandle,
									 int				fullStat);
#endif

/** @} 
    * End of group belonging
    */
