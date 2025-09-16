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


#include <string.h> /* for strcpy */
#include "device_resolver_common.h"

PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE         	 dev_type, 
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len)
{
    strcpy(p_dev_path,"pc_device"); 
    return MS_STATUS_OK ; 
}

