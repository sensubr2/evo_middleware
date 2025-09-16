/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 12 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fcntl.h>
#include <time.h>
#include <string.h>
#include <stdio.h>
/*#include <unistd.h>*/
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>

#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("XI64sTest.c", XFS)

#define TEST_64_TRUE 1
#define TEST_64_FALSE 0 
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int TestXI64s(void);
static int CheckDivideRaw(long dividend_high, unsigned long dividend_low, 
				   long divisor_high,unsigned long divisor_low,
				   long human_result_high, unsigned long human_result_low) ;

static int CheckDivideSmall(long dividend, long divisor, long human_result) ;
static int CheckDivideCannon(long dividend_l, long end_mul, long divisor_l, long or_mul, long human_result_l, long hu_mul) ;
static void SetNaturalNumber(XI64* target, long num) ;
static void GetParamsForDivide(long * target, long * mul) ;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/**
 @brief  Test the correctness to the XI64 Operations that were changed 
  while removing warnings from CQ62382 : XI64Div
 @return  Always 1
 @ingroup General_Tests
*/
int TestXI64s (void)
{
	int result ; 
	XI64 number_representation ;
	XI64 temp ; 
	long high ; 
	unsigned long low ; 
	long msb_one ; 
	long msb_two ; 

	msb_one = 0x80000000L ; 
	msb_two = 0x80000000 ; 

	CU_ASSERT(msb_one == msb_two) ; 

	/* step 0: Sanity check - Divide 2 simple numbers 	*/
	result = CheckDivideRaw(0,500,0,500,0,1) ;  
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideRaw(0,500,0,250,0,2) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideRaw(0,250,0,500,0,0) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideRaw(1,500,1,250,0,1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideRaw(10,500,10,250,0,1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	/* End of sanity check */

	/* step 1: Check division of under 32 bit negative and positive numbers */
	result = CheckDivideSmall(-5,-1,5) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(5,-1,-5) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(-5,1,-5) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(5,1,5) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	result = CheckDivideSmall(-7,-7,1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(7,-7,-1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(-7,7,-1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(7,7,1) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	result = CheckDivideSmall(-100,-25,4) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(1938,-6,-323) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	result = CheckDivideSmall(1938,6,323) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	result = CheckDivideSmall(-415,5,-83) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	result = CheckDivideSmall(-415,500,0) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(1250,10000,0) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	result = CheckDivideSmall(1250,-10000,0) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 
	/* End of check division under 32 bit */
	

	/* step 2: Check division of bigger than 32 bits */
	/*2^30*2^10/(1*2^9) == 2^30*2*/
	result = CheckDivideCannon(1073741824,1024,1,512,1073741824,2) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	/*-2^30*2^10/(1*2^9) == -2^30*2*/
	result = CheckDivideCannon(1073741824,-1024,1,512,1073741824,-2) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	/*-2^30*2^10/(-1*2^9) == 2^30*2*/
	result = CheckDivideCannon(1073741824,-1024,1,-512,1073741824,2) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	/*2^30*2^10/(-1*2^9) == -2^30*2*/
	result = CheckDivideCannon(1073741824,1024,1,-512,1073741824,-2) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	/*2^30*2^10*9/(1*2^10) == 2^30*9*/
	result = CheckDivideCannon(1073741824,1024*9,1,1024,1073741824,9) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	/*2^30*2^10*9/(2^30*2^10) == 1*9*/
	result = CheckDivideCannon(1073741824,1024*9,1073741824,1024,1,9) ; 
	CU_ASSERT(TEST_64_TRUE == result) ; 

	return 1 ; 
}

static int CheckDivideRaw(long dividend_high, unsigned long dividend_low, 
				   long divisor_high,unsigned long divisor_low,
				   long human_result_high, unsigned long human_result_low) 
{
	XI64 result, dividend, divisor, human_result ; 

	XI64SetLong(&human_result,human_result_high,human_result_low) ; 
	XI64SetLong(&dividend, dividend_high, dividend_low) ; 
	XI64SetLong(&divisor, divisor_high, divisor_low) ; 
	XI64Div(&result, &dividend, &divisor) ; 

	if (XI64Equal(&result,&human_result) ) {
		return TEST_64_TRUE; 
	} 

	return TEST_64_FALSE ; 
}


static int CheckDivideSmall(long dividend, long divisor, long human_result) 
{
	long end_mul, or_mul,hu_mul ;
	GetParamsForDivide(&dividend, &end_mul);
	GetParamsForDivide(&divisor, &or_mul);
	GetParamsForDivide(&human_result, &hu_mul);
	return CheckDivideCannon(dividend, end_mul, divisor, or_mul, human_result, hu_mul) ; 

}

static int CheckDivideCannon(long dividend_l, long end_mul, long divisor_l, long or_mul, long human_result_l, long hu_mul) 
{
	XI64 dividend, divisor, result, human_result ; 
	XI64 zero, temp ; 

	XI64SetLong (&zero,0,0) ; 
	
	XI64SetLong(&dividend, 0, dividend_l); 
	SetNaturalNumber(&temp,end_mul)	;
	XI64Mul(&dividend, &dividend,&temp); 

	XI64SetLong(&divisor, 0, divisor_l); 
	SetNaturalNumber(&temp,or_mul)	;
	XI64Mul(&divisor,&divisor, &temp); 

	XI64SetLong(&human_result, 0, human_result_l); 
	SetNaturalNumber(&temp,hu_mul)	;
	XI64Mul(&human_result,&human_result, &temp); 


	XI64Div(&result, &dividend, &divisor) ; 

	if (XI64Equal(&result,&human_result) ) {
		return TEST_64_TRUE; 
	} 

	return TEST_64_FALSE ; 

	
}


static void SetNaturalNumber(XI64* target, long num) 
{
	XI64 temp ; 
	XI64 zero ; 
	XI64SetLong(&zero, 0, 0) ; 

	if (num < 0 ) {
		XI64SetLong(&temp, 0, 0-num) ; 
		XI64Sub(target, &zero, &temp) ; 
	} else {
		XI64SetLong(target, 0, num) ; 
	}
}

static void GetParamsForDivide(long * target, long * mul) 
{
	if (*target < 0 ) {
		*target = *target*(-1) ; 
		*mul =  -1 ; 
	} else {
		*mul = 1 ; 
	}
}
