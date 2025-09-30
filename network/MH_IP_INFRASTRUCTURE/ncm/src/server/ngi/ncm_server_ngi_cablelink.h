#ifndef _NCM_SERVER_NGI_CABLELINK_H_
#define _NCM_SERVER_NGI_CABLELINK_H_
/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <ncm_cablelink.h>

#include <ncm_server_ngi_main.h>
#include <ncm_server_cablelink.h>


SYSTEM_STATUS ncm_server_ngi_cablelink_get_capabilities(
                        const NGIDevice * dev,
                        NGICableLinkCapabilities * capabilities);

void ncm_server_ngi_interface_init_cablelink_vt(
                    ncm_server_interface_status * interface);



#endif /* _NCM_SERVER_NGI_CABLELINK_H_ */
