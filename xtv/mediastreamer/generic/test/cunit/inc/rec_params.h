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

/** @addtogroup file_params file_params
 * @{
 */
/**
 * 
 * @file   file_params.h
 * @author Gal Moshitch
 * @date   Sat Mar  7 23:41:02 2009
 * 
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */							    

/* project include files */			
#include "ms_test.h"			    


/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define MAX_FILE_NAME 25 /* should be enough for directory name and file name in 8.3 format */

typedef void (*RECORDING_FOUND_CALLBACK)(char *file_name);

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

int REC_PARAMS_IsValidRecodingName(char* file_name);

void REC_PARAMS_FindRecordings(RECORDING_FOUND_CALLBACK callback);

int REC_PARAMS_Serialize(char *file_name,
			XUSHORT num_pids,
			MS_TEST_PID *pid_array,
			MS_TEST_STREAM_CONFIG stream_config,
			XULONG is_scrambled);

int REC_PARAMS_Deserialize(char *file_name,
			   XUSHORT *p_num_pids,
			   MS_TEST_PID *pid_array,
			   MS_TEST_STREAM_CONFIG *p_stream_config,
			   XULONG *p_is_scrambled);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup file_params
 */





