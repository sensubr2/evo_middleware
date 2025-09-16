/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_pdl_tests ms_pdl_tests
 * @{
 */
/**
 * 
 * @file   ms_pdl_tests.c
 * @author Gal Moshitch
 * @date   Wed Jul 21 11:23:37 2010
 * 
 * @brief  CUnit pdl tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    
#include "ms.h"
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h"

/* project include files */						    
#include <unistd.h> /* sleep() */
#include <stdio.h> /* printf() */
#include <sys/time.h> /* gettimeofday() */

/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/


/*****************************************************************************\
\Prototypes
\*****************************************************************************/

void ms_pdl_test_download_only(void);

/*****************************************************************************\
\Tests
\*****************************************************************************/

void ms_pdl_test_download_only(void)
{
    ms_pdl_download(0xFFFFFFFE /* magic xcon for PDL - currently required by API */, 
		    "http://10.63.35.1/pdl_server/MP2C_2/STR.STR" /* url */,
		    0 /* offset - from beginning of file */, 
		    24003652 /* length */ ,
		    200000 /* time to download - 20 seconds */,
		    XTRUE, /* stream file */
		    "\\PDL\\STR.STR" /* file name */);				  

    ms_pdl_download(0xFFFFFFFE /* magic xcon for PDL - currently required by API */, 
		    "http://10.63.35.1/pdl_server/MP2C_2/DB.PMT" /* url */,
		    0 /* offset - from beginning of file */, 
		    -1 /* Not specified */ ,
		    2000 /* time to download - 20 seconds */,
		    XFALSE, /* data file */
		    "\\PDL\\DB.PMT" /* file name */);				  
}

