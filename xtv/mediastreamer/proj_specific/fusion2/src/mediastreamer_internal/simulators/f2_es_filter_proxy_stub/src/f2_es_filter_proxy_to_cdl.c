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
 * @file   f2_es_filter_proxy_to_cdl.c
 * @author shmor
 * @date   Sun Jul  1 10:51:31 2007
 * 
 * @brief  Implements Fusion2's ES filter proxy by calling CDL 
 * 
 */


#include "mpm_device.h"
#include "CDL_external_api.h"

/** 
 * @brief starts audio ES filter. 
 * 
 * @param xconn 
 * 
 * @return MPM_STATUS_OK in success , or MPM_STATUS_NOT_OK in case 
 *         of a failure. 
 */
SYSTEM_STATUS  MPM_DEVICE_StartAudioESFilter(MCM_MEDIACONN_HANDLE  xconn)
{
    if(CDL_StartAudioESFilter(xconn)== 0 )
    {
	return MPM_STATUS_OK ;
    }
    return MPM_STATUS_NOT_OK; 
    
}

/** 
 * @brief stops audio ES filters
 * 
 * @param xconn 
 * 
 * @return MPM_STATUS_OK in success , or MPM_STATUS_NOT_OK in case 
 *         of a failure.
 */
SYSTEM_STATUS MPM_DEVICE_StopAudioESFilter(MCM_MEDIACONN_HANDLE xconn)
{
    if( CDL_StopAudioESFilter(xconn) == 0)
    {
	return MPM_STATUS_OK; 
    }
    return MPM_STATUS_NOT_OK; 
}    

/** 
 * @brief starts video ES filters
 * 
 * @param xconn 
 * 
 * @return MPM_STATUS_OK in success , or MPM_STATUS_NOT_OK in case 
 *         of a failure.
 */
SYSTEM_STATUS MPM_DEVICE_StartVideoESFilter(MCM_MEDIACONN_HANDLE xconn)
{
    if( CDL_StartVideoESFilter(xconn) == 0 ) 
    {
	return MPM_STATUS_OK; 
    }
    return MPM_STATUS_NOT_OK; 
}

/** 
 * @brief stops video ES filter
 * 
 * @param xconn 
 * 
 * @return MPM_STATUS_OK in success , or MPM_STATUS_NOT_OK in case 
 *         of a failure. 
 */
SYSTEM_STATUS MPM_DEVICE_StopVideoESFilter(MCM_MEDIACONN_HANDLE xconn)
{
    if(CDL_StopVideoESFilter(xconn) == 0 )
    {
	return MPM_STATUS_OK; 
    }
    return MPM_STATUS_NOT_OK; 
}
