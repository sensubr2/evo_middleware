/*===========================================================================*/
/** @mainpage  meta_alm.h -- Meta Manager Alarm public include file
 *
 * This file contains all definitions required for access to the central source
 * file for the XTV Meta Manager
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 * 
 * @author Eric Goldstein
 *
 * @date 15-06-04
 *
 * @image html nds_color.jpg
 *
 */
/*===========================================================================*/

/******************** TYPE DEFINITIONS ****************************************/


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/**
 * @defgroup funcs Functions
 *
 * @{
 */

/*===========================================================================*/
/** @brief  Flush alarm handler
 *
 * This function sends FLUSH_ALL message to the position task.
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaAlmStartFlushTimer(void);



/** @} 
    * End of group belonging
    */
