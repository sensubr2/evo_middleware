/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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

#ifndef RFS_WAPPER_H
#define RFS_WAPPER_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief delete the old directory
    @param[in] file_name Directory name
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise  
*/
PUBFUNC XSTATUS XARCMAN_DeleteOldDirectoryFromXsb(_in_ XUCHAR *file_name);
/*===========================================================================*/

#endif /* RFS_WAPPER_H */

