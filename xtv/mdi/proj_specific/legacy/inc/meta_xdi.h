/******************************************************************************
 *
 * meta_xdi.h -- Meta XDAT source file
 *
 * This file contains utility functions used by XDAT component in order
 * to check the reliability of Meta Data files.
 *
 * Copyright (C) 2006 NDS.  All rights reserved.
 *
 *	last modified by Rivki Vizen
 *					 $Date: 31-07-07 18:17 $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/

#ifndef _H_META_XDI
#define _H_META_XDI


/******************** GLOBAL FUNCTION PROTOTYPES ******************************/


/*===========================================================================*/
/**	  @brief Intialize the data structures of this module
 *    @return META_SUCCESS if initalization succeed 
 *    @return META_FAILURE if intialization failed
 */
/*===========================================================================*/

META_STATUS MetaXdatInit(void);



#endif


