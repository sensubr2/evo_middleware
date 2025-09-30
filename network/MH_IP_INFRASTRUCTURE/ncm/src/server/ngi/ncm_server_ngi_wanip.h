#ifndef _NCM_SERVER_NGI_WANIP_H_
#define _NCM_SERVER_NGI_WANIP_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */



/**************************/
/*        Include         */
/**************************/

#include <ncm_server_interface.h>   /* for ncm_server_interface_status */

#include <ncm_server_ngi_main.h>    /* for NGI defines */



/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_ngi_wanip_get_capabilities(
                        const NGIDevice * dev,
                        NGIWANIPConnectionCapabilities * capabilities);

SYSTEM_STATUS ncm_server_ngi_wanip_init_event_queue(
                        int * event_queue_fd);

SYSTEM_STATUS ncm_server_ngi_wanip_term_event_queue(
                        int event_queue_fd);

void ncm_server_ngi_wanip_interface_init(
                        ncm_server_interface_status *interface);


#endif /* _NCM_SERVER_NGI_WANIP_H_ */
