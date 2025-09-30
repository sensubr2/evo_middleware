/*
 Copyright (c) NDS Limited 2010

 P R O P R I E T A R Y & C O N F I D E N T I A L

 The copyright of this code and related documentation together with
 any other associated intellectual property rights are vested in
 NDS Limited and may not be used except in accordance with the terms
 of the licence that you have entered into with NDS Limited.
 Use of this material without an express licence from NDS Limited
 shall be an infringement of copyright and any other intellectual
 property rights that may be incorporated with this material.
 */

#ifndef USE_CASE_W_DUMMY_SERVER_H_
#define USE_CASE_W_DUMMY_SERVER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "../test_init.h"
#include "common_utils.h"

#include "upnp.h"
#include "upnptools.h"

#define DEFAULT_WEB_DIR "./web"

#define DESC_URL_SIZE 200

struct pollfd
{
	int fd;
	short events;
	short revents;
};

/*********************************************************************************
 * Function Declaration
 ********************************************************************************/

uint32_t launch_http_server(char *server_name);
void end_http_server(void);
uint32_t InitRedirectionDevice(UpnpDevice_Handle dev_hnd, const char *ip_address, unsigned short * port, Upnp_FunPtr CB_Fun, const char *desc_doc_filename);
void demand_notification(char * notif_uri, char *rcpt_buffer);

//int demand_notification( void *buffer, size_t len, char *rcpt_buffer);
//void demand_notification(int sock, char * notif_uri, char *rcpt_buffer);

#ifdef __cplusplus
}
#endif
#endif /* USE_CASE_W_DUMMY_SERVER_H_ */
