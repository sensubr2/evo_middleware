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
#define META_ALARM_HANDLE XULONG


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


/*===========================================================================*/
/** @brief  Flush alarm handler
 *
 * This function cancels the FLUSH_ALL alarm
 * called in shutdown
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaAlmCancelFlushTimer(void);

/*===========================================================================*/
/** @brief  release resources at shut down
 *
 *
 *   @return META_SUCCESS if successful, failure if an error occurred
 *
 */
/*===========================================================================*/
META_STATUS	MetaAlmShutdown(void);


/*===========================================================================*/
/** @brief  set a timer for Mblock Refresh 
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaAlmStartMblockRefreshTimer(META_CONTEXT	      masterConHandle,
					   XULONG             mblockTimeMilli,
					   XBOOL			  bRepeating);

/*===========================================================================*/
/** @brief  cancel a timer for Mblock Refresh 
 *
 *   @return       META_SUCCESS if successful,failure if an error occurred
 */
/*===========================================================================*/
META_STATUS MetaAlmCancelMblockRefreshTimer(META_CONTEXT        masterConHandle);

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
META_STATUS MetaAlmInit	(void);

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
META_STATUS MetaAlmSecondInit	(void);


/** @} 
    * End of group belonging
    */
