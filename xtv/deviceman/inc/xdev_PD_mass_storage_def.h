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

#ifndef _XDEV_PD_MASS_STORAGE_DEF_H_
#define _XDEV_PD_MASS_STORAGE_DEF_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdev_conn_info.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _XDEVMAN_MASS_STORAGE_MEDIA_TYPE
{
	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_UNDEF,

	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_HDD,
	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_FLASH,
	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_OPTICAL,

	E_XDEVMAN_MASS_STORAGE_MEDIA_TYPE_LAST
}XDEVMAN_MASS_STORAGE_MEDIA_TYPE;

typedef struct _XDEVMAN_PHYSICAL_DEVICE_MASS_STORAGE
{
	XCHAR pcDeviceName[XDEV_DEVICE_NAME_LENGTH];
	int nSectorSize;
	int nSectorsNumberHi;
	int nSectorsNumberLo;
	XBOOL bInternalDevice;
	XDEVMAN_MASS_STORAGE_MEDIA_TYPE eMediaType;
}XDEVMAN_PHYSICAL_DEVICE_MASS_STORAGE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /*_XDEV_PD_MASS_STORAGE_DEF_H_*/

