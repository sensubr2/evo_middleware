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

/*!
 feature Xtvfs_tests
 testtopic General
*/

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

#define ATA_NOP 0


/*===========================================================================*/
/*!
  @brief Check suport for ATA commands (SMART, SMART+read, Change Power State) 
  @return Always 1
  @ingroup General_Tests
*/
int ATAPassThroughTest(void)
{
	char buff[512];
	XSTATUS stat1, stat2, stat3;
	int msd_dev_id = 0;
	
	/* send a command tha requires full ATA support */
	printf("==============================================================================\n");
	printf("========= Execute identify command with full ATA implementation ===============\n");
	stat1 = ATA_Identify_Device(msd_dev_id, buff);
	/* send a command that requres only partial ATA support */
	printf("==============================================================================\n");
	printf("========= Execute SMART (check stat) non-data command  ===============\n");
	stat2 = ATA_EXEC_SMART(msd_dev_id, buff, 0, SMART_STATUS, 0, 0);
	printf("==============================================================================\n");
	if (stat2 == 0) {
		printf("========= Execute SMART (read log) read command  ===============\n");
		stat3 = ATA_EXEC_SMART(msd_dev_id, buff, F_ATA_FLAGS_DATA_IN_CMD, SMART_READ_DATA, 1, 0);
	}
	if (stat1 != XSTATUS_OK) {
		printf("========= Full ATA implementation not supportted =============================\n");
	}
	else {
		printf("========= Full ATA implementation supportted :-)   ===========================\n");
	}
	if (stat2 != XSTATUS_OK) {
		printf("========= SMART not supportted ==========================\n");
	}
	else {
		printf("========= SMART supportted :-)   ========================\n");
		if (stat3 != XSTATUS_OK) {
			printf("========= SMART+read not supportted =========================================\n");
		}
		else {
			printf("========= SMART+read supportted =============================================\n");
		}
	}
	CU_ASSERT(XTVFS_SUCCEED == stat1) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat2) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat3) ; 

	/* check power mode commands */
	stat1 = XHddLnxChangePowerState(0,E_XTV_POWER_STATE_OFF);
	CU_ASSERT(XTVFS_SUCCEED == stat1) ; 
	if (!stat1) {
		sleep(10);
		stat2 = XHddLnxChangePowerState(0,E_XTV_POWER_STATE_ON);
		CU_ASSERT(XTVFS_SUCCEED == stat2) ; 
	}
	else {
		printf("========= power off failed =============================================\n");
	}
	sleep(10);	/* wait for disk */
	return 1 ; 
}


