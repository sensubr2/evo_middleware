/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: init.c
  Author: E Dinur
  Module: XTVFS Testing
  Description: Used for initialization of the environment for running the tests.
    They relate to sector size (legacy=512, new=4k), if we are running a disk-based model (=legacy) 
    or partition-based model, if we are running with a disk of size greater 
    than 2 Terabytes, and if we want to prefill that disk with 2 Terabytes 
    of data.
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
#include "xtvfs_xdebug.h"
#include "test_auxiliaries.h"
#include "XtvfsMessageMultiContainer.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("init.c",XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*!
\testscenario init_tests
Description: Used for initialization of the environment for running the tests.
Note: Always 1
*/
int init_tests(void)
{
	XTVFSSTATUS status ;
	XDEBUG_DEFINE_FUNC(init_tests); 
	
	status = TSTAUX_init_tests(E_INIT_TYPE_FULL);
	SetMessageQueueOverflowIsError(0);
	return 1 ; 
}

int init_tests_4k(void)
{
	XTVFSSTATUS status ;
	
	status = TSTAUX_init_tests_override_config(E_INIT_TYPE_FULL4K);
	return 1 ; 
}

int init_tests_part(void)
{
	XTVFSSTATUS status ;
	
	status = TSTAUX_init_tests_override_config(E_INIT_TYPE_PARTITION);
	return 1 ; 
}

int init_tests_part4k(void)
{
	XTVFSSTATUS status ;
	
	status = TSTAUX_init_tests_override_config(E_INIT_TYPE_PARTITION4K);
	return 1 ; 
}

int init_tests_part3TB(void)
{
	XTVFSSTATUS status ;

	status = TSTAUX_init_tests_override_config(E_INIT_TYPE_PARTITION3TB);
	return 1 ; 
}

int init_tests_part3TB_fill(void)
{
	XTVFSSTATUS status ;

	status = TSTAUX_init_tests_override_config(E_INIT_TYPE_PARTITION3TB_FILL);
	return 1 ; 
}
