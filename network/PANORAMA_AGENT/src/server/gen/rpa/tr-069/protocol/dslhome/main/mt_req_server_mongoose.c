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

#include "alloc.h"
#include "mt_req_server.h"
#include "mt_cwmp.h"
#include "rg_error.h"

#include <misc_funcs.h>
#include <main/mt_main.h>

#include "dcf.h"
#include "pan_conf.h"
#include "pan_common.h"
#include "pan_main.h" /* for init flag */
#include "tr069_rpa.h"

#include "rg_conf_entries.h"
#include "mongoose.h"
#include "pan_mt.h"

static struct mg_context *mg_ctx = NULL;
static char passwd_file_path[128];
static char *last_user = NULL;

extern int mt_req_server_port_get(int num);

#define PASSWDFILE "pan_cnr_pass_db.mongoose"

static void CNR_InitTransaction(void *data);

static void CNR_cb(struct mg_connection *conn,
				   const struct mg_request_info *info,
				   void *user_data)
{
	/* To send to the browser from the CNR callback */
	static const char *standard_reply ="HTTP/1.1 200 OK\r\n"
			"Content-Type: text/xml\r\n";
	PANOS_DECLARE_FUNCTION("CNR_cb");

	PANOS_LOG_INFO("CNR processing");
	mg_printf(conn, "%s", standard_reply);
	if(g_init_flag){
	    PAN_MT_CallByRef(CNR_InitTransaction, NULL);
	}
}

static void CNR_InitTransaction(void *data)
{

	PANOS_DECLARE_FUNCTION("CNR_InitTransaction");

	PANOS_LOG_INFO("CNR: Init Transaction");

	mt_cwmp_init_transaction(CWMP_EVENT_CODE_CONNECTION_REQUEST, NULL);
}

/*mt_req_server_t *mt_req_server_open(http_cb_t *cb, mgt_srv_t *mgt_srv, int (*cgi_handler)(void *context, http_conn_t *hc), void *context,
									char *req_url_path)*/
void mt_req_server_open(void *ptr)
{
	int len_res, len, fd;
	char str_port[10], *uri = NULL;
	const char *resource = NULL;
	char *auth_realm = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_realm);

	PANOS_DECLARE_FUNCTION("mt_req_server_open");

	PANOS_LOG_INFO("begin");
		
	snprintf(passwd_file_path, sizeof(passwd_file_path),"%s/pan_cnr_pass_db.mongoose",
			 PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_S_FILES__DEFAULT_STORAGE_DIR)->ds.string.buf);
	snprintf(str_port, sizeof(str_port), "%d", mt_req_server_port_get(0));

	/* for safety, cleanup previous instance */
	mt_req_server_close();
		 
	/* Get the random URI and build the full resource path */
	/* resource = mt_random_cgi_path_get(req_url_path); */
	resource = mt_random_cgi_path_get();
	if (!resource) {
		PANOS_LOG_INFO( "cannot get the random url path");
		goto Error;
	}

	if(auth_realm[0] == '\0'){
		PANOS_LOG_INFO( "auth realm is empty");
		goto Error;
	}

	/* example: "/toto=.htpasswd" */
	len_res = strlen(resource);
	len = strlen(passwd_file_path) + len_res + 3 /* 1 '/', 1 '=', and final '\0' */;
	uri = PANOS_Alloc(len);
	if (NULL == uri) {
		PANOS_LOG_FATAL( "out of memory");
		goto Error;
	}
	memset(uri, 0, len);
	snprintf(uri, len, "/%s=%s", resource, passwd_file_path);

	/* Create an empty file, O_TRUNC to reset the file to 0 each time, this needs write mode at opening time */
	if (fd = open(passwd_file_path, O_CREAT | O_TRUNC | O_WRONLY ,S_IRUSR | S_IWUSR), fd < 0) {
		PANOS_LOG_INFO( "cannot create the password db");
		goto Error;
	}
	close(fd);

	/* Now that we have all the required parameters, open a server context */
	mg_ctx = mg_start();

	if (NULL == mg_ctx) {
		PANOS_LOG_INFO( "cannot start webwerver for configuration");
		goto Error;
	}

	/* Adding options to the server context */
	if(1 != mg_set_option(mg_ctx, "ports", str_port)) {
		PANOS_LOG_INFO( "cannot set webserver listening port");
		goto Error;
	}

	if(1 != mg_set_option(mg_ctx, "auth_realm", auth_realm))
	{
		PANOS_LOG_INFO( "mg_set_option[auth_realm] failed");
		goto Error;
	}

	mt_req_server_update_auth_params();

	if ( 1 != mg_set_option(mg_ctx, "auth_gpass", passwd_file_path)) {
		PANOS_LOG_INFO( "cannot add option 'auth_gpass'");
		goto Error;
	}

	/* We don't let the client list directories */
	if ( 1 != mg_set_option(mg_ctx, "dir_list", "no")) {
		PANOS_LOG_INFO( "cannot add option 'dir_list'");
		goto Error;
	}

	/* We serve one client at a time */
	if ( 1 != mg_set_option(mg_ctx, "max_threads", "1")) {
		PANOS_LOG_INFO( "cannot add option 'max_threads'");
		goto Error;
	}

	PANOS_LOG_INFO("protecting URI %s", uri);

	if ( 1 != mg_set_option(mg_ctx, "protect", uri)) {
		PANOS_LOG_INFO( "cannot add option 'protect'");
		PANOS_VFree(uri);
		goto Error;
	}

	/* Register the callback associated to the URI */
	uri[len_res + 1] = '\0'; /* just the resource with the leading '/' */
	mg_set_uri_callback(mg_ctx, (const char *)uri, CNR_cb /* harcoded, we don't use the parameter passed */, NULL);
	PANOS_VFree(uri);

	PANOS_LOG_INFO("HTTP server opened successfully");

	return;

Error:
	mt_req_server_close();
	PANOS_LOG_ERROR("failed to open HTTP server");
}

/* NDS_CODE_CHANGE_START */
/*void mt_req_server_close(mt_req_server_t *t)*/
void mt_req_server_close(void)
{
    /*
      if (t->cgi)
      http_cgi_unregister(t->server, t->cgi);
      if (t->server)
      http_close(t->server);
      PANOS_VFree(t);
    */
    if(mg_ctx)
    {
	mg_stop(mg_ctx);
	mg_ctx = NULL;
	PANOS_VZFree(last_user);
    }
}

void mt_req_server_update_auth_params(void)
{
    /* set user/pass by updating the file and realm by mg_set_option(mg_ctx, "auth_realm", realm) */
    char *user = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_username);
    char *pass = set_get_path_strz(rg_conf, Scwmp "/" Sconn_req_password);

    PANOS_DECLARE_FUNCTION("mt_req_server_update_auth_params");

    if((user[0] == '\0') || (pass[0] == '\0')) /* NDS ADDED */
    {
	PANOS_LOG_INFO( "one of user=%s/pass=%s is empty", user, pass);
    }
    else
    {
	if (last_user!=NULL && strcmp(last_user,user)!=0)
	{
	    /* need to delete previous user */
	    if(0 != mg_modify_passwords_file(mg_ctx, passwd_file_path, last_user, ""))
	    {
		PANOS_LOG_INFO( "mg_modify_passwords_file failed");
	    }
	}
	if(0 != mg_modify_passwords_file(mg_ctx, passwd_file_path, user, pass))
	{
	    PANOS_LOG_INFO( "mg_modify_passwords_file failed");
	}
	/* NDS_CODE */
	PANOS_VZFree(last_user);
	/* NDS_CODE_END */
    }
}


