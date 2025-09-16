/*===========================================================================*/
/** @mainpage  meta_test.h -- for test proposes only
*
* This file contains definitions for access to the XTV Meta Data Variables API,
* from within the Meta Manager.
*
* Copyright (C) 2009 NDS.  All rights reserved.
*
* @author Netanel Lipschuetz
*
* @date 08-02-2009
*
* @image html nds_color.jpg
*
*/
/*===========================================================================*/

#include "meta_def.h"

/******************** TYPE DEFINITIONS ****************************************/

/** @defgroup Typedef Definitions
*
*/


/*===========================================================================*/
/** @brief todo {ASYNC}
*	  
*     
*
*	  @param[in] contextHandle				A handle for a metadata context
*    @param[in] refreshPacketNum						
*     
*/
/*===========================================================================*/
#ifdef META_MBLOCK_TEST
typedef void (*META_TEST_FN_VAR_REFRESH_NOTIFY)	(META_CONTEXT		masterConHandle,
											     META_PACKET_NUM	refreshPacketNum);
#endif

/*===========================================================================*/
/** @brief Register Var Refresh Notification
*
*   This function registers a Notification Function to be called when there is a
*   refresh in meta_var.
*
*   @param[in]	  fnRefreshNotify		the function to be called
*
*   @return 	  META_SUCCESS 
*/
/*===========================================================================*/
#ifdef META_MBLOCK_TEST
void MetaTestRegVarRefreshNotify	(META_TEST_FN_VAR_REFRESH_NOTIFY	fnRefreshNotify);
#endif

