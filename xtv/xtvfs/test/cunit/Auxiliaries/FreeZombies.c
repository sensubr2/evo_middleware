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
  File: FreeZombies.c
    Module: XTVFS Testing
  Description: Used to free zombies left by zombie test
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/*#include <stdio.h>
#include <stdlib.h>
#include <string.h>*/

#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvdisk.h"
#include "test_auxiliaries.h"

/*===========================================================================*/
/**
 @brief   Free all zombie files.  For Mor/PC only.
 @return  Always 1
 @ingroup General_Tests
*/
void FreeZombies(void)                     
{
    PC_FILE *pfile;
    int fd;

    for(fd = 0;  fd < pc_nuserfiles(); fd++) {
        pfile = &mem_file_pool[fd];
        pfile->is_zombie = 0;
    }
}

