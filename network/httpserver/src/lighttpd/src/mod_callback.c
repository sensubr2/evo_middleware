#include "base.h"
#include "log.h"
#include "buffer.h"

#include "plugin.h"

#include "stat_cache.h"
#include "etag.h"
#include "http_chunk.h"
#include "response.h"

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <httpserver_common.h>
#include <lighttpd_httpserver.h>
#include <connections.h>

/* plugin config for all request/connections */

typedef struct {
  int empty;       /* Not used. For STBS, no empty structure.*/
} plugin_config;

typedef struct {
	PLUGIN_DATA;

	plugin_config **config_storage;

	plugin_config conf;
} plugin_data;

/* init the plugin data */
LINT_ERRORS_ONLY /* Macro is open source code */
INIT_FUNC(mod_callback_init) {
LINT_RESTORE
	plugin_data *p;
	
	LIGHTTPD_DEBUG_FN_ENTRY("mod_callback_init");

	p = calloc(1, sizeof(*p));

	return p;
}

/* detroy the plugin data */
FREE_FUNC(mod_callback_free) {
	plugin_data *p = p_d;

	UNUSED(srv);

	if (!p) return HANDLER_GO_ON;

	if (p->config_storage) {
		free(p->config_storage);
	}

	free(p);

	return HANDLER_GO_ON;
}

/* handle plugin config and check values */

SETDEFAULTS_FUNC(mod_callback_set_defaults) {
	plugin_data *p = p_d;
	size_t i = 0;

	config_values_t cv[] = {
		{ NULL,                         NULL, T_CONFIG_UNSET, T_CONFIG_SCOPE_UNSET }
	};

	if (!p) return HANDLER_ERROR;

	p->config_storage = calloc(1, srv->config_context->used * sizeof(specific_config *));

	for (i = 0; i < srv->config_context->used; i++) {
		data_config const* config = (data_config const*)srv->config_context->data[i];

		if (0 != config_insert_values_global(srv, config->value, cv, i == 0 ? T_CONFIG_SCOPE_SERVER : T_CONFIG_SCOPE_CONNECTION)) {
			return HANDLER_ERROR;
		}
	}

	return HANDLER_GO_ON;
}

URICB_FUNC(mod_callback_uri_callback)
{
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)(con->httpserver_conn);
   char len_str[32] = {0};

   LIGHTTPD_DEBUG_FN_ENTRY("mod_callback_uri_callback");
   LIGHTTPD_DEBUG_PARAMS(("httpserver_conn->write_buffer : %p, httpserver_conn->write_buffer_len : %u",httpserver_conn->write_buffer,httpserver_conn->write_buffer_len));

   (void)snprintf(len_str,32U,"%u",(uint32_t)(httpserver_conn->write_buffer_len));

   response_header_overwrite(srv, con, CONST_STR_LEN("Content-Length"), len_str,strlen(len_str));

   (void)Lighttpd_Custom_chunkqueue_append_buffer(con->write_queue,
		                                (uint8_t*)httpserver_conn->write_buffer,
                                        (uint32_t)httpserver_conn->write_buffer_len);

   con->file_finished = 1;

   return HANDLER_FINISHED;
}

static handler_t mod_callback_connection_reset(server *srv, connection *con, void *p_d)
{
    HTTPSERVER_Connection_t * httpserver_conn = NULL;

    LIGHTTPD_DEBUG_FN_ENTRY("mod_callback_connection_reset");

    if(NULL != con)
    {
        httpserver_conn = (HTTPSERVER_Connection_t *)(con->httpserver_conn);

        if(NULL != httpserver_conn)
        {
            httpserver_conn->cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
            httpserver_conn->hasCb = false;
        }
    }

    return HANDLER_FINISHED;
}

static handler_t mod_callback_check_callback(server *srv, connection *con, void *p_d)
{
    handler_t r = HANDLER_GO_ON;
    HTTPSERVER_PBag_t * pbag = NULL;
    HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
    int32_t rc = -1;
    char * uri = con->uri.path->ptr;

    LIGHTTPD_DEBUG_FN_ENTRY("mod_callback_check_callback");

    (void)p_d;

    /* Exclude all http method except GET, POST, HEAD, PUT, DELETE and OPTIONS */
    if((HTTP_METHOD_HEAD    == con->request.http_method) ||
       (HTTP_METHOD_POST    == con->request.http_method) ||
       (HTTP_METHOD_GET     == con->request.http_method) ||
       (HTTP_METHOD_PUT     == con->request.http_method) ||
       (HTTP_METHOD_DELETE  == con->request.http_method) ||
       (HTTP_METHOD_OPTIONS == con->request.http_method)||
       (HTTP_METHOD_PATCH == con->request.http_method))
    {
        /* Look for callback */
        rc = Lighttpd_Pbag_Lookup(con,
                                  uri,
                                  LIGHTTPD_PBAG_LOOKUP_TYPE_CB,
                                  &pbag);
        if(1 == rc)
        {
            if(NULL != pbag->uri_cb)
            {
                httpserver_conn->hasCb = true;
                httpserver_conn->cb_status = HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED;

                r = HANDLER_FINISHED;
            }
        }

        if(true == httpserver_conn->hasCb)
        {
            connection_set_state(srv, con, CON_STATE_WAIT4CLIENT);

            /* Call the API Client Callback */
            (void)pbag->uri_cb(httpserver_conn,
                               httpserver_conn->cb_status,
                               pbag->user_data);

            /* Leave the state machine loop,
             * so that we dont wait for the API client to call the write API
             * */
            httpserver_conn->leave_state_machine = true;

            /* Delete all events on the fd*/
            (void)fdevent_event_del(srv->ev,
                                    &(con->fde_ndx),
                                    con->fd);
        }
        else
        {
            /* Whatever was the value of the Connection header,
             * do not terminate the connection till the auth process is not finished.
             * */
            con->keep_alive = 1;

        }
    }
    else
    {
        /* Method not supported */
        con->http_status = 501;

        /* Dont go further */
        r = HANDLER_FINISHED;
    }

    return r;
}

static handler_t mod_callback_physical_check_callback(server *srv, connection *con, void *p_d)
{
    handler_t r = HANDLER_GO_ON;
    HTTPSERVER_PBag_t * pbag = NULL;
    HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
    int32_t rc = -1;
    char * uri = con->physical.path->ptr;

    LIGHTTPD_DEBUG_FN_ENTRY("mod_callback_physical_check_callback");

    (void)p_d;

    /* If no callback was detected till now*/
    if(false == httpserver_conn->hasCb)
    {
        /* Give a second chance to find a matching callback */
        rc = Lighttpd_Pbag_Lookup(con,
                                  uri,
                                  LIGHTTPD_PBAG_LOOKUP_TYPE_CB,
                                  &pbag);
        if(1 == rc)
        {
            if(NULL != pbag->uri_cb)
            {
                httpserver_conn->hasCb = true;
                httpserver_conn->cb_status = HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED;

                r = HANDLER_FINISHED;
            }
        }

        if(true == httpserver_conn->hasCb)
        {
            connection_set_state(srv, con, CON_STATE_WAIT4CLIENT);

            /* Call the API Client Callback */
            (void)pbag->uri_cb(httpserver_conn,
                               httpserver_conn->cb_status,
                               pbag->user_data);

            /* Leave the state machine loop,
             * so that we dont wait for the API client to call the write API
             * */
            httpserver_conn->leave_state_machine = true;

            /* Delete all events on the fd*/
            (void)fdevent_event_del(srv->ev,
                                    &(con->fde_ndx),
                                    con->fd);
        }
        else
        {
            /* Whatever was the value of the Connection header,
             * do not terminate the connection till the auth process is not finished.
             * */
            con->keep_alive = 1;
        }
    }

    return r;
}

/* this function is called at dlopen() time and inits the callbacks */

int mod_callback_plugin_init(plugin *p);
int mod_callback_plugin_init(plugin *p) {
    p->version     = LIGHTTPD_VERSION_ID;
    p->name        = buffer_init_string("callback");

    p->init        = mod_callback_init;
    p->set_defaults  = mod_callback_set_defaults;
    p->cleanup     = mod_callback_free;
    p->handle_uri_callback =  mod_callback_uri_callback;
    p->handle_uri_clean =  mod_callback_check_callback;
    p->handle_physical= mod_callback_physical_check_callback;
    p->connection_reset =  mod_callback_connection_reset;
    p->data        = NULL;

    return 0;
}
