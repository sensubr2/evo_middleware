/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: bdomoglue.h $    $Revision: 6 $
  VSS last change:    $Author: Dkharito $    $Date: 2/04/04 6:48p $    $Modtime: 2/04/04 6:47p $

\*****************************************************************************/


#ifndef BDOM_O_GLUE_H
#define BDOM_O_GLUE_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"
#include "bdomapi.h"
#include "tmpdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC DOMContext* BDOMOGLUE_open(char sourceLocator[],
                          bdom_memory_handle memHandle,
                          char *name,
                          int updatable,
                          int fulldoc,
                          void *user_info);
/*!<
  \Description: wrapper for bdom_internal_open. involved in maintaining list of open documents, for cleanup.
  \Parameters:  like bdom_open
  \Returns:     like bdom_open
\*===========================================================================*/

/*===========================================================================*/
int BDOMOGLUE_close(DOMContext *bdom);
/*!<
  \Description: wrapper for bdom_internal_close. involved in maintaining list of open documents, for cleanup.
                The glue is built such that it is not mandatory to close the bdom application (and does not harm either).
  \Parameters:  like bdom_open
  \Returns:     like bdom_open
\*===========================================================================*/

/*===========================================================================*/
int BDOMOGLUE_freeContext(DOMContext *bdom);
/*!<
  \Description: wrapper for bdom_internal_freeContext.
  \Parameters:  like bdom_open
  \Returns:     like bdom_open
\*===========================================================================*/


/*===========================================================================*/
bdom_memory_handle bdomglu_getMemoryHandle(char *grpName);
/*!<
  \Description: Gets memory_handle for O-Code.
  \Parameters:  grpName - identifies the memory_handle to return (may be shared by applications)
  \Returns:     handle to memory handler
\*===========================================================================*/

/*===========================================================================*/
void BDOMOGLUE_init(void);
/*!<
  \Description: Initialize internal structures (memory handlers and list of documents) for native side of bdom.
                Should be called exactly once, at boot time
  \Parameters:  none
  \Returns:     none
\*===========================================================================*/

/*===========================================================================*/
void BDOMOGLUE_cleanup(void);
/*!<
  \Description: Called when the O-Code application exits. Closes all documents that were opened by O-Code
  \Parameters:  none
  \Returns:     none
\*===========================================================================*/


#endif /* BDOM_O_GLUE_H */

