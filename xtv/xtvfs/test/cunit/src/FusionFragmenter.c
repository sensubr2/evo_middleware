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
#include "xtvfsapi.h"
#include "../../test_support/xtvfs_internal_test_support.h"


/*===========================================================================*/
/*!
  @brief Used for run the frgamenter with parameters that were saved before in 
  		an input file by fusion_fragmenter.sh.  For fusion only.
  @return Always 1
  @ingroup General_Tests
*/
int FusionFragmenter(void)
{
	XTVFSSTATUS			status;
	char 				fileName[] = "/tmp/frag_in_args"; /* file name is fixed and cannot be changed */
	FILE  				*pFile;
	char 				mountPoint[100];
	int  				fillPercent, fillInFragPart;
	ALLOCATION_ORDER 	order;
	int					tmp;
	
	/* reading the arguments set by the script fusion_fragmenter.sh */
	pFile = fopen(fileName, "r");
	CU_ASSERT(NULL != pFile);

	tmp = fscanf(pFile, "%s %d %d %d\n", mountPoint, &fillPercent, &fillInFragPart, &order);
	CU_ASSERT(4 == tmp);

	tmp = fclose(pFile);
	CU_ASSERT(0 == tmp);

	status = XITS_FillFragPartition(mountPoint, fillPercent, fillInFragPart, order);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	return 1 ; 
}


