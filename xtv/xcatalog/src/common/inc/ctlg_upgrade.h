/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Catalog upgrade definitions.
			Management of upgrade between catlaog versions. 

  ===========================================================================
  VSS file:    $Workfile: ctlg_upgrade.h $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 20/6/07 6:25p $    $Modtime: 20/6/07 6:25p $

\*****************************************************************************/


#ifndef _CTLG_UPGRADE_H_
#define _CTLG_UPGRADE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "catalog_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/				
PUBFUNC XSTATUS CATALOG_UpdateVersion(_in_ XUCHAR currentVersion,
									  _in_ XUCHAR prevVersion,
									  _in_ XBOOL is_Bridge);
/*!<
  \Description: Do all updates required if upgrading from previous version.
  \Parameters:
	\- currentVersion :
	\- prevVersion :
	\- is_Bridge :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_setOrchidPropFlags(void);
/*!<			
\Description: Set Properties flags to Orchid project properties.
\Parameters:
\Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_updateBookingStatusProps(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle);
/*!<			
\Description: Set new booking statuses
\Parameters:
\Returns:
\*===========================================================================*/

PUBFUNC XSTATUS CATALOG_updateCompDeviceProps(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle);
/*!<			
\Description: Set new companion device statuses
\Parameters:
\Returns:
\*===========================================================================*/


#endif /*_CTLG_UPGRADE_H_ */
