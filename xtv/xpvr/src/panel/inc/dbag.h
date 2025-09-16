/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: dbagl API

  ===========================================================================
  VSS file:    $Workfile: dbag.h $    $Revision:  $
  VSS last change:    $Author: dlebel $    $Date:  $    $Modtime:  $

\*****************************************************************************/


#ifndef _DBAG_H_
#define _DBAG_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* project include files */
#include "pvp_common.h"

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_Create(XUCHAR *pBag, XULONG max_size, XULONG version);
/*!<
  \Description: Initialize data bag
  \Parameters:
   \- pBag : pointer to data bag
   \- max_size : maximum size of data bag
   \- version : version of data bag
 \Returns: VRM_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_SetUintItem(XUCHAR * pBag, int tag, XULONG value);
/*!<
  \Description: sets XULONG in the data bag
  \Parameters:
	\- pBag : pointer to data bag
    \- tag  : tag (id) of field in the data bag
    \- value : XULONG value to be saved in the data bag
  \Returns: VRM_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_GetUintItem(XUCHAR * pBag, int tag,_out_ XULONG *pValue);
/*!<
  \Description: gets XULONG field from a data bag
  \Parameters:
	\- pBag : pointer to data bag
    \- tag  : tag (id) of field in the data bag
    \- pValue : pointer to returned XULONG value from the data bag
  \Returns: VRM_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DBAG_GetLen(XUCHAR * pBag, _out_ XULONG *pLen);
/*!<
  \Description: gets data bag actual length
  \Parameters:
	\- pBag : pointer to data bag
    \- pLen : pointer to returned data bag length
  \Returns: VRM_STATUS_OK on successful completion, other if error occured
\*===========================================================================*/

#endif /* _DBAG_H_ */
