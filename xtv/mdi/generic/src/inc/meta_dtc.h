/*============================================================================*/
/** @mainpage  meta_dtc.h -- Meta Manager IFrame detection include file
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
 */
/*============================================================================*/

/******************** TYPE DEFINITIONS ****************************************/



/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/** @defgroup funcs Functions
 *
 * @{
 */

/*============================================================================*/
/** @brief Module initialization
 *
 *  This function is called by meta_stb to initialize the Time code support for 
 *  DSS streams.	
 *	  
 *	@return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaDtcInit	(void);

/*============================================================================*/
/** @brief Show status for a Metadata Context
 *
 *  This function is called, for test purposes, to show the status of a Metadata
 *	Context's XConnection.
 *	  
 *  @param[in]  masterConHandle			Metadata Context for which to print status
 *
 *	@param[in]	fullStat				indicates how much status info to print
 *
 *	@return META_SUCCESS if successful, failure status otherwise
 *
 */
/*===========================================================================*/
META_STATUS MetaDtcContextStatus	(META_CONTEXT		masterConHandle,
									 int				fullStat);

/** @} 
    * End of group belonging
    */
