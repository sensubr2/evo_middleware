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
 * @file   device_resolver_stub.c
 * @author Gal Moshitch
 * @date   Thu Jul 27 11:46:09 2006
 * 
 * @brief Implements the call to resolve a device in a stub mode - will return an empty string.
 *        This is done through the core mdm_device API.
 * 
 */


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <stdio.h>
#include "ms_types.h"
#include "event_mgr.h"
#include "device_resolver_common.h"
#include<string.h>



PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE         	 dev_type, 
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{    
    strncpy(p_dev_path, "/NDS/bin/video_es", dev_path_max_len);
    return MS_STATUS_OK;
}
