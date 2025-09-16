/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Xinit APIs called by drivers.

  ===========================================================================
  VSS file:    $Workfile: xinit_low.h $    $Revision: 14 $
  VSS last change:    $Author: Dkharito $    $Date: 1/13/04 7:27p $    $Modtime: 1/13/04 7:20p $

\*****************************************************************************/

#ifndef _XINIT_LOW_H
#define _XINIT_LOW_H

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
void XTV_INIT_ForceInternalDevicesFormat(void);
/*!<
  \Description: Force Xinit to format the internal devices - called by drivers during box init
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/


#endif /*_XINIT_LOW_H */
