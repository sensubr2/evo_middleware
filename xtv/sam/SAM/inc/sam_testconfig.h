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

#ifndef _SAM_TEST_COMMON_H_
#define _SAM_TEST_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "Automated.h"
#include "CUnit.h"
#include "CUerror.h"
#include "ctlg_tr_iface.h"
#include "TestResource_test_support.h"

#include "x37_client.h"
#include "x37_common.h"   /* component ids to be used in error codes generation */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "xtvser_common.h"
#include "xtvtypes.h"  /* general type information */

#include "xinit_int.h"
#include "xtv_stubs.h"
#include "xsetup_tr_iface.h"
#include "xutil_disk_tr_iface.h"

/* project include files */
#include "sam.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define SAM_TEST_NULL (0)

#define SAM_TEST_TRY(func) CU_ASSERT_FATAL((func)==X_OK)

#define SAM_CHECK(expression) CU_ASSERT_FATAL((expression)==XTRUE)


#define OK 1

#if 0
typedef unsigned long size_t;
#endif /* 0 */
typedef void* PARTITION_TAG;
typedef unsigned long* MEMORY_TAG;
typedef unsigned long STATUS;
typedef unsigned char UBYTE;




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Common initialization function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int Pcdb_SuiteInit(void);

/*===========================================================================*/
/**  @brief Common clean up function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int Pcdb_SuiteCleanup(void);

/*===========================================================================*/
/**  @brief Test function, which initializes Pcdb component
  */
PUBFUNC void PcdbInitTest(void);
/*===========================================================================*/
/**  @brief Test function, which calls updatetimerfunction (ALARM_ABS *pAlarm);
  */


#endif /*_SAM_TEST_COMMON_H_*/

