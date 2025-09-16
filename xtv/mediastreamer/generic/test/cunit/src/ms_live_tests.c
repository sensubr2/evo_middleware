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

/** @addtogroup ms_live_tests ms_live_tests
 * @{
 */
/**
 * 
 * @file   ms_live_tests.c
 * @author Haggai Maron
 * @date   Wed mar 23 11:23:37 2011
 * 
 * @brief  CUnit live tests for MS regression.
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include "helpers.h"
/*****************************************************************************\
\Definitions		      					    
\*****************************************************************************/


/*****************************************************************************\
\Prototypes
\*****************************************************************************/
void ms_live_mpeg2_scrambled_10_seconds(void);
void ms_live_mpeg2_clear_10_seconds(void);
void ms_live_mpeg4_scrambled_10_seconds(void);
void ms_live_mpeg4_clear_10_seconds(void);

/*****************************************************************************\
\Tests
\*****************************************************************************/

void ms_live_mpeg2_scrambled_10_seconds(void){
    ms_live_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED, 10);    

}

void ms_live_mpeg2_clear_10_seconds(void){
    ms_live_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR, 10);
}

void ms_live_mpeg4_scrambled_10_seconds(void){
    ms_live_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED, 10);
}
/*since we do not have mpeg4 clear stream now this test is never used. when we will have this stream it should be added to live.sut in order to use it   */
void ms_live_mpeg4_clear_10_seconds(void){
    ms_live_X_seconds(MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR, 10);
}
