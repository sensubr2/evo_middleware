/*===========================================================================*/

/*****************************************************************************\
  Copyright (C) 2011  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
  \Purpose: SAM API

 ===========================================================================

 \*****************************************************************************/

#ifndef _SAM_INIT_H_
#define _SAM_INIT_H_


/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvser_common.h"
#include "xdevman_xtv.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/**   @brief used to initialize the mode based params
      @param[in] 
      @param[in] 
      @return SAM_STATUS. Status of the api call.
*	  @comments
**/

PUBFUNC XSTATUS SAM_EnterMode( XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION action );

/*=========================================================================*/
/**	@brief The Sam SAM_AddDevice function. This is called by deviceman whenever the new FS is mounted.
*	@param[in]  device_handle   : device handle
*	@param[in]  mount_path 		:mount path of teh File system
*	@param[in]  file_system_type 	: File System Type
*	@param[in]  capability	: Whether the device is of PVR,DATA etc type.
*	@return XSTATUS. Status of the api call.
*	@comments .
*/
PUBFUNC XSTATUS SAM_AddDevice ( XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle, XCHAR* mount_path, XDEVMAN_FILE_SYSTEM_TYPE file_system_type, XULONG capability);

/*=========================================================================*/
/**	@brief The Sam SAM_RemoveDevice function. This is called by deviceman whenever the FS is unmounted.
*	@param[in]  device_handle   : device handle
*	@return SAM_STATUS. Status of the api call.
*	@comments 
*/

PUBFUNC XSTATUS SAM_RemoveDevice ( XDEVMAN_LOGICAL_DEVICE_HANDLE device_handle);


#endif

