/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG OBJECT functions

  ===========================================================================
  VSS file:    $Workfile: CTLG.h $    $Revision: 96 $
  VSS last change:    $Author: Snovogro $    $Date: 1/09/04 20:05 $    $Modtime: 1/09/04 19:50 $

\*****************************************************************************/

#ifndef CATALOG_OBJ_H
#define CATALOG_OBJ_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvser_common.h" 
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*!< @brief Callback function to be called when processing the CATALOG_OBJECT */
typedef void (*CTLG_OBJ_CB) (_in_ XPROGRAM_ID prog_id,
							 _in_ XUSHORT tag,
							 _in_ XUSHORT length,
							 _in_ XUCHAR * payload);

/*!< @brief Clients which use the CATALOG_OBJECT data*/
typedef enum _CTLG_OBJ_CLIENT{
	E_CTLG_OBJ_CLIENT_DAM  = 0,		/*DAM*/
	E_CTLG_OBJ_CLIENT_LAST			/*dummy value*/
}CTLG_OBJ_CLIENT;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Processes catalog object and dispatches it's descriptors to all registered clients
	@param[in] prog_id				program id
	@param[in] catalog_obj_buf		pointer to catalog_object buffer
	@param[in] length				length of catalog_object buffer
	@return #XSTATUS_OK				Upon successful completion.
	@return #XCATALOG_ERR_INVALID_PARAMS If length != sizeof(catalog_obj_buf)
	@return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CTLG_OBJ_ProcessObject(_in_ XPROGRAM_ID prog_id,
									   _in_ XUCHAR * catalog_obj_buf,
									   _in_ XUSHORT length);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Register callback function which will be called when processing the CATALOG_OBJECT
	@param[in] ctlg_obj_cb					callback function
	@param[in] ctlg_obj_client				catalog object client
    @return #XSTATUS_OK					 Upon successful completion.
	@return #XCATALOG_ERR_INVALID_PARAMS Upon attemp to register a client's callback function
										 which does not exist (see #CTLG_OBJ_CLIENT) or NULL pointer
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CTLG_OBJ_RegisterCB(CTLG_OBJ_CB ctlg_obj_cb, CTLG_OBJ_CLIENT ctlg_obj_client);
/*===========================================================================*/
#endif /* CATALOG_OBJ_H */
