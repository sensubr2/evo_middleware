/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  P R O P R I E T A R Y        C O N F I D E N T I A L
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  ===========================================================================
  \Purpose: Disc hw error simulation H file for debug only
	errsim.h
\*****************************************************************************/

#ifndef _ERRSIM_H_
#define _ERRSIM_H_

#ifdef XTVFS_UNIT		/* only for debug */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "powerstate.h"
#include "xtvfsconf.h"
#include "xsector.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef struct {
	XSECTOR FatStart[NUM_FATS_IN_LOGIC_PART];		/* 1-st and 2-nd copy start sectors */
	XUSHORT FatSize;		/* one FAT copy size */
}FAT_INFO;

/* error types */
#define ERRSIM_BAD_SECTOR 1
#define ERRSIM_CORRUPT_ZERO 2
#define ERRSIM_CORRUPT_55 3

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

XSTATUS ErrSimXHddLowOpen(int diskno, XHddLow_DRIVE_INFO* pinfo);
XSTATUS ErrSimXHddLowRead(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
XSTATUS ErrSimXHddLowWrite(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
XSTATUS ErrSimInit(void);
XSTATUS ErrSimSetDiskTimeout(int diskno,XULONG timeInTicks);
XSTATUS ErrSimSetDriverTimeout(int diskno,XULONG timeInTicks);

/*---------------------------------------------------------------------------*/
XSTATUS ErrSimAddError(int diskno,XSECTOR lba,XUSHORT count, XULONG type);
/*!<
  \Description: Simulate error on read from sectors region
  \Parameters:
      \- diskno      : in: disk number
      \- lba         : in: Start region LBA
      \- count       : in:	Count of sectors in region.
      \-val : in :	type of error.
	  
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XSTATUS ErrSimDelError(int diskno,XSECTOR lba,XUSHORT count);
/*!<
  \Description: Stop error simulation on read from the sector range
  \Parameters:
      \- diskno   : in: disk number
      \- lba      : in:		Start region LBA
      \- count    : in:	Count of sectors in region.
\*---------------------------------------------------------------------------*/
/*===========================================================================*/
void ErrSimNoOFF(int diskno,int noOff);
/*!<
  \Description: Set if HDD should refuse to power off
  \Parameters:
      \- diskno   : in: disk number
      \- noOff    : in: 1:  refuse to power off; 0 - not refuse to power off
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
void ErrSimGetFatInfo(int ppartno,FAT_INFO *dfat, FAT_INFO *vfat);
/*!<
  \Description: Provide FAT placement information
  \Parameters:
      \- ppartno: in : Physical partition number
      \- dfat   : out: Data FAT info
      \- vfat   : out: Stream FAT info
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
void ErrSimSetCheckLowWrite(int diskno,int b_checkLowWrite);
/*!<
  \Description: set if ErrSimXHddLowWrite should do checks
  \Parameters:
      \- diskno          : in: disk number
      \- b_checkLowWrite : in: 1 - do checks, 0 - don't do checks
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
void ErrSimSetPowerStateDelay(int diskno,int delay);
/*!<
  \Description: Set power State switch slow or fast
  \Parameters:
      \- diskno   : in: disk number
      \- delay    : in:  1 - slow down power state switch, 0 - don't slow down.
\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS ErrSimSetPowerStateRetVal(int diskno,int useRetVal, XTV_POWER_STATE powerState);
/*!<
  \Description: Set whether the same power state should be
 				 returned in each call to XHddLowGetPowerState,
 				  and if yes, what this state should be.
  \Parameters:
      \- diskno    : in: disk number
      \- useRetVal : in:
 		  0 - return the real HD's power state in XHddLowGetPowerState;
 		  1 - return the same state in each call to XHddLowGetPowerState;
      \- powerState : in: The power state to return
 						   in each call to XHddLowGetPowerState.
 						  This parameter is used only if useRetVal is '1'.
\*---------------------------------------------------------------------------*/


XSTATUS ErrSimXHddLowGetPowerState(int driveno, XTV_POWER_STATE *powerState);
XSTATUS ErrSimXHddLowSetPowerState(int driveno, XTV_POWER_STATE powerState);

void ErrSimClearAllErrors(void);

#endif /* DEBUG		/ only for debug */

#endif  /* _ERRSIM_H_ */
