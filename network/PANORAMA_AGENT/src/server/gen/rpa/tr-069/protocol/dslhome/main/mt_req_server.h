/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/main/mt_req_server.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _MT_REQ_SERVER_H_
#define _MT_REQ_SERVER_H_

#define HTTP_AUTH_NONE   0x0
#define HTTP_AUTH_BASIC  0x1 
#define HTTP_AUTH_DIGEST 0x2
#define HTTP_AUTH_PROXY  0x4

/* NDS_CODE_CHANGE_START */

typedef struct mt_req_server_port_mapping_handler_tag{
	const char* (*getUrl)(void);
	void (*httpServerOpened)(int port);
	void (*httpServerClosed)(void);
}mt_req_server_port_mapping_handler_t;

/* should be called before module initialized */
void mt_req_server_register_port_mapping_handler(const mt_req_server_port_mapping_handler_t* handler);
/* always returns valid object, default implementation is used if custom handler
   not registered */
const mt_req_server_port_mapping_handler_t* mt_req_server_get_port_mapping_handler(void);

const char *mt_random_cgi_path_get(void);

int mt_req_server_port_get(int num);

char *mt_req_server_connection_request_URL_get(void);

/* startup func, prototyped as PAN_MT_CB */
void mt_req_server_open(void *ptr);

/* trigger CNR server to update the authentication (digest) params, returns 0 on success */
void mt_req_server_update_auth_params(void);

void mt_req_server_close(void);


/* NDS_CODE_CHANGE_END */

#endif

