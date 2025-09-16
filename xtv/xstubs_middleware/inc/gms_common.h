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

#ifndef GMS_COMMON_H
#define GMS_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"
#include "xtvser_common.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Get the version string.
    @return pointer GMS_VersionString 
*/
PUBFUNC const char* GMS_GetVersionString();
/*===========================================================================*/

/*===========================================================================*/
/** @brief Send a message to the GMS task.
    @param[in] msg the message
    @return none
*/
PUBFUNC void GMS_SendMessage(_in_ XMSG *msg);
/*===========================================================================*/

#endif /* GMS_COMMON_H */

