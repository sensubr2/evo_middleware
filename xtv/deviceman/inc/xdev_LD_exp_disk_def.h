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

#ifndef _XDEV_LD_EXPANSION_DISK_DEF_H_
#define _XDEV_LD_EXPANSION_DISK_DEF_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */
#include "xdev_conn_info.h"
#include "x37_xdevman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct _XDEV_DISCOVERY_EXPANSION_DISK_INFO
{
	XCHAR pPDeviceName[XDEV_DEVICE_NAME_LENGTH];
	int nSectorSize;      /*!< Sector size in bytes */
	int nNumberSectorsHi;    /*!< Number of sectors (higher 32 bits) */
	int nNumberSectorsLo;    /*!< Number of sectors (lower 32 bits) */

} XDEV_DISCOVERY_EXPANSION_DISK_INFO;

typedef struct _XDEVMAN_LOGICAL_DEVICE_EXPANSION_DISK
{
	XCHAR pPDeviceName[XDEV_DEVICE_NAME_LENGTH];
	XCHAR deviceName[XDEV_DEVICE_NAME_LENGTH];
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT 
	XCHAR diskUniqueID[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];    
#endif /*XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT*/   
	int nSectorSize;
	int nSectorsNumberHi;
	int nSectorsNumberLo;
}XDEVMAN_LOGICAL_DEVICE_EXPANSION_DISK;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


#endif /*_XDEV_LD_EXPANSION_DISK_DEF_H_*/
