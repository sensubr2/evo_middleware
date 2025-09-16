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

/**
 * 
 * @file   ms_es_filter_proxy_to_fusion.c
 * @author Gal Moshitch
 * @date   Tue May  1 11:16:03 2007
 * 
 * @brief  Implements the ES filter proxy through Fusion.
 *          
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "ms_es_filter_proxy.h" 
#include "ms_xdebug.h"
#include "ms_types.h"
#include "mpm_device.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ES_FILTER_PROXY_FILE_ID, 
			"MOR_MS_ES_FILTER_PROXY");

/*****************************************************************************\
  \Private Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Public functions implementation 
\*****************************************************************************/

/*===========================================================================*/
int ES_FILTER_PROXY_StartVideo(XCONNECTION connection)
{
    SYSTEM_STATUS sysStatus = MPM_DEVICE_StartDevice(
	connection , 
	MPM_DEVICE_DECODE_VIDEO_ES_FILTER); 
    
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
	return 0 ; 
    }
    return -1; 
}

/*===========================================================================*/
int ES_FILTER_PROXY_StopVideo(XCONNECTION connection)
{
    SYSTEM_STATUS sysStatus = MPM_DEVICE_StopDevice(
	connection , 
	MPM_DEVICE_DECODE_VIDEO_ES_FILTER); 

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
	return 0 ; 
    }
    return -1; 
}

/*===========================================================================*/
int ES_FILTER_PROXY_StartAudio(XCONNECTION connection)
{
    SYSTEM_STATUS sysStatus = MPM_DEVICE_StartDevice(
	connection , 
	MPM_DEVICE_DECODE_AUDIO_ES_FILTER); 

    if(SYSTEM_STATUS_IS_OK(sysStatus ))
    {
	return 0 ; 
    }
    return -1; 
}


/*===========================================================================*/
int ES_FILTER_PROXY_StopAudio(XCONNECTION connection)
{
    SYSTEM_STATUS sysStatus = MPM_DEVICE_StopDevice(
	connection , 
	MPM_DEVICE_DECODE_AUDIO_ES_FILTER); 

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
	return 0 ; 
    }
    return -1; 
}
