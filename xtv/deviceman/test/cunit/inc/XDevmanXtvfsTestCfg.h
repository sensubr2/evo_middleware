/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _XDEVMAN_XTVFS_CFG_TEST_H_
#define _XDEVMAN_XTVFS_CFG_TEST_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvfsapi_tr_iface.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Sets configuration for file system related to device connection
  *
  *  The information is applicable only to the next device 
  *  connection/disconnection sequence
  *
  *  @param[in] pInfo defines requested configuration
  */
PUBFUNC void XDEVMAN_XTVFS_COMMON_SetConfig(XTVFS_COMMON_INFO* pInfo);

/*===========================================================================*/
/**  @brief Sets configuration for a virtual in-memory file
  *
  *  @param[in] pFileName file name for the virtual file (without path and drive letter)
  *  @param[in] pData the virtual file data
  *  @param[in] nSize size of the pData
  */
PUBFUNC void XDEVMAN_XTVFS_FILE_SetConfig(char* pFileName, char* pData, int nSize);

/*===========================================================================*/
/**  @brief Deletes configuration for file system related to device connection
  */
PUBFUNC void XDEVMAN_XTVFS_COMMON_FreeConfig(void);

/*===========================================================================*/
/**  @brief Deletes configuration for a virtual in-memory file
  *
  *  @param[in] pFileName file name for the virtual file (without path and drive letter)
  */
PUBFUNC void XDEVMAN_XTVFS_FILE_FreeConfig(char* pFileName);

#endif /*_XDEVMAN_XTVFS_CFG_TEST_H_*/

