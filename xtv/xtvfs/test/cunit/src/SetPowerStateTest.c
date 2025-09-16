/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
	/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif
	
	/* project include files */
#include "xtvtypes.h"
#include "xtvhd.h"
#include "xtvfsapi.h"
#include "msd_high.h"
#include "xtvfs_ATA_Wrapper_low.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static MSD_DEVICE_ID	s_deviceId = -1;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void SetPowerState(XTV_POWER_STATE state);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Tests that all the power states work; see MSCQ1071293.
 		Check the ATA pass through implementation for both sda and hda STBs.
 		For PC/Mor only.
 @return  Always 1
 @ingroup Power_Failure_Tests
*/
int SetPowerStateTest(void)
{
	char			device_name[20];
	XSTATUS			xstatus;

	MSD_HIGH_GetInternalDeviceName(device_name, 20); 
	xstatus = MSD_HIGH_GetIdFromString(device_name, &s_deviceId);
	CU_ASSERT_FATAL(xstatus == XSTATUS_OK);


	/* evey power state is followed ON power stata cause on STB we usually
	    change power state from ON state
	*/
	SetPowerState(E_XTV_POWER_STATE_ON);
	SetPowerState(E_XTV_POWER_STATE_OFF);
	
	SetPowerState(E_XTV_POWER_STATE_ON);
	SetPowerState(E_XTV_POWER_STATE_IDLE);
	
	SetPowerState(E_XTV_POWER_STATE_ON);
	SetPowerState(E_XTV_POWER_STATE_STAND_BY);
	
	SetPowerState(E_XTV_POWER_STATE_ON);
	SetPowerState(E_XTV_POWER_STATE_SLEEP);	
	
	SetPowerState(E_XTV_POWER_STATE_ON);
	return 1 ; 
}

static void SetPowerState(XTV_POWER_STATE state){
	XSTATUS stat;

	/* we don't use XTVFS_SetPowerState("A:",state) call because:
	     1. in Win (hda) - XTVFS_SetPowerState leads to stub of XHddLowSetPowerState 
	     2. in Mor (sda) - we use PPARTNO_TO_DISKNO(ppartno) so deviceId = ppartno. 
	         it works for internal disk that is not remounted but on testing we do many remount
	         so the equation is incorrect.
	     remark: we want to check the ATA pass through implementation for sda and hda STBs
	                (the API is less important..)
	*/
	stat = XHddLnxChangePowerState( s_deviceId, state);
	CU_ASSERT(XTVFS_SUCCEED == stat);
}

