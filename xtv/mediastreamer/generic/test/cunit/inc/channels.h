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

/** @addtogroup channels channels
 * @{
 */
/**
 * 
 * @file   channels.h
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


/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

int CHANNELS_GetNumChannels(void);

char* CHANNELS_GetChannelName(int channel_index);

int CHANNELS_ResolveChannelParamsByType(
    MS_TEST_CHANNEL_TYPE channel_type,
    XUSHORT *p_num_pids,
    MS_TEST_PID *p_pid_array,
    MS_TEST_STREAM_CONFIG *p_stream_config,
    XULONG *p_is_scrambled);

int CHANNELS_ResolveChannelParamsByName(
    char *channel_name,
    XUSHORT *p_num_pids,
    MS_TEST_PID *p_pid_array,
    MS_TEST_STREAM_CONFIG *p_stream_config,
    XULONG *p_is_scrambled);

/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup channels
 */





