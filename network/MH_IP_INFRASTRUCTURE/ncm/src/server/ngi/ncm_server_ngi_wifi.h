/**
 ******************************************************************
 *
 * @file ncm_server_ngi_wifi.h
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


#ifndef _NCM_SERVER_NGI_WIFI_H_
#define _NCM_SERVER_NGI_WIFI_H_


#include <ncm_wifi.h>

#include <ncm_server_ngi_main.h>
#include <ncm_server_wifi.h>

SYSTEM_STATUS ncm_server_ngi_wifi_init_event_queue(
                        int * event_queue_fd);

SYSTEM_STATUS ncm_server_ngi_wifi_term_event_queue(
                        int event_queue_fd);

SYSTEM_STATUS ncm_server_ngi_wifi_interface_init(
                    ncm_server_interface_status * interface);

SYSTEM_STATUS ncm_server_ngi_wifi_interface_uninit(
                    ncm_server_interface_status * interface);

void ncm_server_ngi_wifi_interface_scan_completed_cb(
        ncm_server_interface_status * interface);


#endif /*_NCM_SERVER_NGI_WIFI_H_*/
