/*****************************************************************************\
  Copyright (C) 2010  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: msm_acq interface with mfs

\*****************************************************************************/

#ifndef MSM_ACQ_MFS_H
#define MSM_ACQ_MFS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* project include files */
#include "mfs_low.h"

/* function for MFS.
	this function is called during boot for each CE that was in running state
*/
SYSTEM_STATUS MSM_ACQ_ShrecRebootRecovery(const char* dir_path, MSM_MFS_ACQ_STATUS *pShrec_status);

#endif /*MSM_ACQ_MFS_H*/
