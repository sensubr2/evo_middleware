/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/main/mt_req_server.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "alloc.h"
#include "mt_req_server.h"
#include "mt_cwmp.h"
#include "rg_error.h"

#include <misc_funcs.h>
#include <main/mt_main.h>

#include "mt_req_server.h"
#include "tr069_rpa.h"

static const char* default_port_mapping_handler_getUrl(void);
static void default_port_mapping_handler_httpServerOpened(int port);
static void default_port_mapping_handler_httpServerClosed(void);

static mt_req_server_port_mapping_handler_t default_port_mapping_handler = {
	default_port_mapping_handler_getUrl,
	default_port_mapping_handler_httpServerOpened,
	default_port_mapping_handler_httpServerClosed
};
static const mt_req_server_port_mapping_handler_t *p_port_mapping_handler = &default_port_mapping_handler;

void mt_req_server_register_port_mapping_handler(const mt_req_server_port_mapping_handler_t* handler)
{
	p_port_mapping_handler = handler;
}

const mt_req_server_port_mapping_handler_t* mt_req_server_get_port_mapping_handler(void){
	return p_port_mapping_handler;
}

int mt_req_server_port_get(int num)
{
	char * str_port =  set_get_path_str(rg_conf, Scwmp "/" Sconn_req_port);
	int port = 0;
	
	if (str_port) {
		port = atoi(str_port);		
	}
	/* 3.2.2 ACS Connection Initiation , the port should be 7547 according to IANA.
	However, it should be written in panorama's config file, otherwise we assume that the port can be taken,
	therefore, we should try getting a free port for panorama's connection request internal port. */
	if (port <= 0)
    {
        if (0 >= (port = socket((int)AF_INET, SOCK_STREAM, IPPROTO_TCP)))
        {
			rg_error(LERR, "socket failed (errno : %d)",errno);
        }
		else
		{
			close(port); /* free the port for the connection request's server to use*/
			set_set_path_int(rg_conf, Scwmp "/" Sconn_req_port, port);
		}
    }
	return port;
}

const char *mt_random_cgi_path_get(void)
{
	set_t **set = set_set(rg_conf, Scwmp "/" Sconn_req_url );

	if (set_son_get_str(set)) {
		return set_son_get_str(set);
	}

	set_set(set, str_itoa(rand()));
	
	/* persistently save the settings */
	/* original code: mt_rg_conf_save(FLASH_DELAYED_LOW_PRIORITY); */
	if (PAN_CONF_SaveConf() != PAN_STATUS_OK) {
		rg_error(LERR, "cannot save persistently the settings");
	}

	return (set_son_get_str(set));
}

char *mt_req_server_connection_request_URL_get(void)
{
	return (char*)p_port_mapping_handler->getUrl();
}

static const char* default_port_mapping_handler_getUrl(void)
{
	char *url = PANOS_StrDup("");
	const char *ip = tr069_rpa_get_current_ip();

	if( NULL == ip || '\0' == *ip ) /* NDS Change */
	{
	ip = "127.0.0.1";
	rg_error(LERR, "cannot get ip information, will be set to loopback value");
	}

	str_printf(&url,"http://%s:%d/%s", ip, mt_req_server_port_get(0),
		   mt_random_cgi_path_get());
	return url;
}

static void default_port_mapping_handler_httpServerOpened(int port){}
static void default_port_mapping_handler_httpServerClosed(void){}

/* implementation of mt_req_server.h is based on server library */
