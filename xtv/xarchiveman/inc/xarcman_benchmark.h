/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/

#ifndef XARCHIVEMAN_BENCHMARK_H
#define XARCHIVEMAN_BENCHMARK_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#ifdef XARCMAN_CONFIG_DEBUG_ON
/*===========================================================================*/
/** @brief run a certain test on the archive manager
    @param[in] test_id the test id
    @return None 
*/
PUBFUNC void XARCMAN_BENCHMARK_RunTest(_in_ int test_id);
/*===========================================================================*/

#else
/* Disable archive manager tests in nondebug */
#define XARCMAN_BENCHMARK_RunTest(a)	0

#endif /* XARCMAN_CONFIG_DEBUG_ON */

#endif /* XARCHIVEMAN_BENCHMARK_H */

