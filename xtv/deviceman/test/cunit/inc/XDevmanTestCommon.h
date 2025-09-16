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

#ifndef _XDEVMAN_TEST_COMMON_H_
#define _XDEVMAN_TEST_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "CUnit.h"
#include "Automated.h"
#include "xtvtypes.h"  /* general type information */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */
#include "x37_common.h"   /* component ids to be used in error codes generation */
#include "xtvser_common.h"

/* project include files */
#include "xdevman_xtv.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XDEVMAN_TEST_TRY(func) CU_ASSERT_FATAL((func)==X_OK)

#define XDEVMAN_CHECK(expression) CU_ASSERT_FATAL((expression)==XTRUE)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Common initialization function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int XDEVMAN_SuiteInit(void);

/*===========================================================================*/
/**  @brief Common clean up function for CUnit Suite
  *
  *  @return 0 if succeeds, other value otherwise 
  */
PUBFUNC int XDEVMAN_SuiteCleanup(void);

/*===========================================================================*/
/**  @brief Test function, which initializes XDEVMAN component
  */
PUBFUNC void XDevmanInitTest(void);

/*===========================================================================*/
/**  @brief Test function, which terminates XDEVMAN component
  */
PUBFUNC void XDevmanTermTest(void);

/*===========================================================================*/
/**  @brief Test function, adds a native user for XDEVMAN component
  */
PUBFUNC void XDevmanAddNativeUserTest(void);

/*===========================================================================*/
/**  @brief Test function, adds a non-native user for XDEVMAN component
  */
PUBFUNC void XDevmanAddUserTest(void);

/*===========================================================================*/
/**  @brief Test function, removes native and non-native users from XDEVMAN component
  */
PUBFUNC void XDevmanRemoveUserTest(void);

/*===========================================================================*/
/**  @brief Adds the common tests to CUnits suites
  *
  *  @param[in] bCheckErrors if set to XTRUE, then the error conditions can be 
				checked. The value should be set to XTRUE only in release mode 
				or  in non-assert mode, because error conditions can cause 
				assertions in the code
  */
PUBFUNC void XDEVMAN_AddCommonTests(XBOOL bCheckErrors);

/*===========================================================================*/
/**  @brief Sets notofication function to be called for XDEVMAN Native user 
  *
  *  @param[in] pNotify the notification function to be called
  */
PUBFUNC void XDEVMAN_PACK_SetNotifyFunc(XDEVMAN_NATIVE_USER_CALLBACK pNotify);

/*===========================================================================*/
/**  @brief returns the Native device user handle
  *
  *  @return returns the Native device user handle 
  */
PUBFUNC XDEVMAN_USER_HANDLE XDEVMAN_GetDeviceUser(void);

#endif /*_XDEVMAN_TEST_COMMON_H_*/

