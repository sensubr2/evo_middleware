/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_CATALOG_SIMULATION_H
#define XPVT_TEST_CATALOG_SIMULATION_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Sets the global pvr catalog handle
    @param[in]	cat_handle
    @return		none
*/
PUBFUNC void PVR_TESTS_CAT_SetHandle( XCATHANDLE cat_handle _in_);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Gets the global pvr catalog handle
    @param[out]	cat_handle
    @return		none
*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle _out_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the global pvr catalog handle and ignores other duties supposed to handle
    @param[out]	cat_handle
    @return		none
*/
PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										const XUCHAR *cat_name _in_);
/*===========================================================================*/

#endif
