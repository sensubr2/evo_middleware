/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 *
 *  rg/pkg/dslhome/cwmp_session.c *
 *
 * This file is Jungo's confidential and proprietary property.
 * This file may not be copied,
 * distributed or otherwise used in any way without
 * the express prior approval of Jungo Ltd.
 * For information contact info@jungo.com
 *
 *
 */

#include "cwmp_session.h"
#include "cwmp_soap_encoder.h"
#include "cwmp_soap_strings.h"
#include <util/alloc.h>
#include <util/str.h>
#include <util/rg_error.h>
#include <xml/xml_parse.h>
#include "rg_conf_entries.h"

/* NDS_CODE for committing the set before sending envelope */
#include "pan_conf.h"
#include "pan_err.h"
#include "pan_mt.h"
#include "http_api_async.h"
#include "panos.h"

#include <poll.h>

#include "alloc.h"

#define MAX_PENDING_ENVELOPES 10
#define MAX_NO_MORE_ACS_REQUESTS 4
#define CWMP_ENVELOPE_SIZE_LIMIT (64000L)


typedef struct pending_envelope_t_tag
{
	struct pending_envelope_t_tag *next;
	char *envelope;
} pending_envelope_t;

typedef struct http_opt_t {
	HTTP_API_Option_t option;
	union {
		long longparam;
		void* pointerparam;
	} param;
} http_opt;

struct cwmp_session_tag
{
	cwmp_session_params_t params;
	cwmp_session_cb_t *cb;
	void *context;
	xml_parse_t *parser;
	xml_t *tree; /* parsed XML tree */
	HTTP_API_Handle_t * http_session_handle;
	int is_http_running;
	HTTP_API_Slist_t* http_sent_headers;
	char* http_sent_http_body;
	char* userpwd;
	int is_holding_requests; /* set if ACS asked to hold requests */
	pending_envelope_t *pending_requests;
	pending_envelope_t *pending_responses;
	int unacked_sends; /* number of method calls sent to ACS which were not
			* acknowledged yet */
	int unacked_receives; /* number of method calls received from ACS which
			   * were not acknowledged yet */
	int no_more_acs_requests; /* count each ACS notification that no more
				   * requests will be sent, either by
				   * NoMoreRequests in SOAP
				   * header or by an empty envelope. */
	int close_session; /* set by fault method handler to close session */
	int no_more_cpe_requests;
	cwmp_session_methods_t *cur_method; /* currently executing method */
	void *cur_method_context; /* value returned from call to currently executing
				   * method function */
	char *cur_envelope_id; /* envelope ID of the call of currently executing
				* method. */
	SYSTEM_STATUS error_code;
    char *auth_challenge; 
	PANOS_SEM_t sem;
};

static cwmp_soap_buffer csb;
static bool isRunning=false;

/* Method context that is returned to specify that the session was closed */
static u8 session_closed_context;

static void send_one_envelope ( cwmp_session_t *sess, char *envelope );

/* shared http queue object */
HTTP_API_ASYNC_Handle_t * http_queue_handle = NULL;

static void *cwmp_session_fault_method ( void *context, xml_t **args,
		cwmp_session_t *sess );
static void handle_finished_session(void* userdata);
static size_t cwmp_session_recv_cb(const void *ptr, size_t size, size_t nmemb, void *context);
static size_t cwmp_session_header_recv_parsed ( const void *ptr, size_t size, size_t nmemb, void *userdata);
static void cwmp_session_done(cwmp_session_t* sess, cwmp_session_err_t err);
static void http_notification_cb(HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);

/* Add a new envelope at the end of the pending_envelopes list */
static void pending_envelope_enqueue ( pending_envelope_t **pending_envelopes,
									   char *envelope )
{
	int i;

	for ( i=0; *pending_envelopes;
			pending_envelopes=& ( *pending_envelopes )->next, i++ );
	if ( i >= MAX_PENDING_ENVELOPES )
	{
		rg_error ( LNOTICE, "cwmp_session: too many pending envelopes (%d).", i );
		return;
	}
	*pending_envelopes = zalloc_e ( sizeof ( pending_envelope_t ) );
	( *pending_envelopes )->envelope = strdup_e ( envelope );
}

/* Pop the first envelope from the begining of the pending_envelopes list */
static char *pending_envelope_dequeue ( pending_envelope_t **pending_envelopes )
{
	pending_envelope_t *head = *pending_envelopes;
	char *envelope;

	if ( !head )
		return NULL;

	envelope = head->envelope;
	*pending_envelopes = head->next;
	PANOS_VFree ( head );
	return envelope;
}

cwmp_session_t *cwmp_session_open ( cwmp_session_params_t *params,
									cwmp_session_cb_t *cb, void *context )
{
	int i;
	cwmp_session_t *sess = zalloc_e ( sizeof ( cwmp_session_t ) );
	SYSTEM_STATUS res;
	uint32_t timeout_sec;
	PANOS_DECLARE_FUNCTION("cwmp_session_open");
	E_CND(sess!=NULL);

	/* Copy params */
	sess->params = *params;
	sess->params.acs_url = strdup_e ( params->acs_url );
	E_CND(sess->params.acs_url!=NULL);
	sess->params.cert_file_path = strdup_e ( params->cert_file_path );
	E_CND(sess->params.cert_file_path!=NULL);
	sess->cb = cb;
	sess->context = context;
	csb.len = 0U;
	sess->auth_challenge = strdup_n (params->auth_challenge);

	PANOS_LOG_INFO("params->username:%s, params->passwd:%s", params->username, params->passwd);

	cwmp_session_update_auth_params(sess, params->username, params->passwd);

	/* CURL timeouts are in seconds while param is in msec */
	timeout_sec = (params->timeout_ms)/1000;
	if(!timeout_sec){
		timeout_sec = 150U;
	}

	http_opt httpparams []= {
		{.option = HTTP_API_OPT_WRITEFUNCTION, .param.pointerparam = cwmp_session_recv_cb},
		{.option = HTTP_API_OPT_HEADERFUNCTION, .param.pointerparam = cwmp_session_header_recv_parsed},
		{.option = HTTP_API_OPT_WRITEDATA, .param.pointerparam = sess},
		{.option = HTTP_API_OPT_WRITEHEADER, .param.pointerparam = sess},
		{.option = HTTP_API_OPT_COOKIEFILE, .param.pointerparam = ""},
		{.option = HTTP_API_OPT_SSL_VERIFYHOST, .param.longparam = 2L},
		{.option = HTTP_API_OPT_SSL_VERIFYPEER, .param.longparam = 1L},
		{.option = HTTP_API_OPT_FOLLOWLOCATION, .param.longparam = 1L},
		{.option = HTTP_API_OPT_MAXREDIRS, .param.longparam = 5L},
		{.option = HTTP_API_OPT_HTTPAUTH, .param.longparam = (HTTP_API_AUTH_BASIC | HTTP_API_AUTH_DIGEST)},
		{.option = HTTP_API_OPT_TIMEOUT, .param.longparam = timeout_sec},
		{.option = HTTP_API_OPT_CONNECTTIMEOUT, .param.longparam = 30},
		{.option = HTTP_API_OPT_PRIVATE, .param.pointerparam = sess},
		{.option = HTTP_API_OPT_FAILONERROR, .param.longparam = 1L},
		{.option = HTTP_API_OPT_MAXFILESIZE, .param.longparam = CWMP_ENVELOPE_SIZE_LIMIT},
	};

	sess->http_session_handle = HTTP_API_SessionCreate();
	E_CND(sess->http_session_handle!=NULL);

	for (i = 0; i < sizeof(httpparams) / sizeof(http_opt); i++)
	{
		res = HTTP_API_Setopt(sess->http_session_handle, httpparams[i].option, httpparams[i].param);
		E_CND(res==HTTP_API_E_OK);
	}

	if (!str_isempty(sess->params.cert_file_path))
	{
		res = HTTP_API_Setopt(sess->http_session_handle, HTTP_API_OPT_CAINFO, sess->params.cert_file_path);
		E_CND(res==HTTP_API_E_OK);
	}

	(void)PANOS_SEM_Create(&(sess->sem), PAN_UTIL_GetSemName(), 1U);

	return sess;

E_EXIT:

	if(sess)
	{
		cwmp_session_close(sess);
	}

	return NULL;
}

void cwmp_session_close ( cwmp_session_t *sess )
{
	char *envelope;
	int sem_value;
	if (NULL==sess)
	{
		rg_error(LERR, "Can't close null session");
		return;
	}

	if ( sess->cur_method && sess->cur_method_context )
		sess->cur_method->func_cancel ( sess->cur_method_context );

	(void)PANOS_SEM_Getvalue(&(sess->sem), &sem_value);
	if ( sem_value < 1 )
	{
		rg_error(LINFO, "Canceling download before closing session");
		HTTP_API_ASYNC_CancelDownload(http_queue_handle, sess->http_session_handle);
		if(PANOS_SEM_TimedWait(&(sess->sem), 1000U))
		{
			rg_error(LERR, "cancel timeout");
		}
		rg_error(LINFO, "continuing termination now that the download was canceled");
		HTTP_API_SessionDestroy(sess->http_session_handle);
		sess->http_session_handle = NULL;
		HTTP_API_SlistFreeAll(sess->http_sent_headers);
		sess->http_sent_headers = NULL;
		HTTP_API_ASYNC_DestroyQueue(http_queue_handle);
		http_queue_handle = NULL;
	}
	PANOS_SEM_Destroy(&sess->sem);
	if ( sess->http_session_handle )
	{
		HTTP_API_SessionDestroy(sess->http_session_handle);
		sess->http_session_handle = NULL;
		HTTP_API_SlistFreeAll(sess->http_sent_headers);
		sess->http_sent_headers = NULL;
	}
	if ( http_queue_handle )
	{
		HTTP_API_ASYNC_ResetQueue(http_queue_handle);
	}
	if ( sess->parser )
		xml_parse_close ( sess->parser );

	while ( ( envelope = pending_envelope_dequeue ( &sess->pending_requests ) ) )
		PANOS_VFree ( envelope );

	while ( ( envelope = pending_envelope_dequeue ( &sess->pending_responses ) ) )
		PANOS_VFree ( envelope );

	PANOS_VFree ( sess->params.acs_url );
	PANOS_VFree ( sess->params.cert_file_path );
	str_free ( &sess->params.auth_challenge );
	str_free ( &sess->userpwd );
	str_free ( &sess->cur_envelope_id );
	str_free ( &sess->auth_challenge );
	PANOS_VFree ( sess );
}

static void session_finished_notify ( cwmp_session_t *sess,
									  cwmp_session_err_t err )
{
	rg_error ( LDEBUG, "cwmp_session: session finished" );

	/* Note that session_finished may close the session; code after calling
	 * this function should not access sess. */
	sess->cb->session_finished ( sess->context, err );
}

static cwmp_session_methods_t *method_search ( cwmp_session_t *sess,
		char *method_name )
{
	cwmp_method_ops_t *ops;
	cwmp_session_methods_t *method = NULL;
	static cwmp_session_methods_t fault_method = { NULL,
			cwmp_session_fault_method, 1
												 };

	if ( !str_cmp ( SOAP_FAULT, method_name ) )
	{
		fault_method.method_string = SOAP_FAULT;
		return &fault_method;
	}

	for ( ops = sess->params.methods; ops; ops = ops->next )
	{
		for ( method = ops->method_table; method->method_string; method++ )
		{
			if ( !str_cmp ( method->method_string, method_name ) )
				return method;
		}
	}

	return NULL;
}

static void methods_handler ( cwmp_session_t *sess, xml_t **env_body )
{
	xml_t **xml_method = xml_get_son ( env_body ), *response = NULL;
	char *method_name = xml_get_name ( xml_method );
	void *method_context;
	
		sess->cur_method = method_search ( sess, method_name );
	rg_error ( LDEBUG, "Method: %s, cur_method: %p, executing handler %p",
			   method_name, sess->cur_method, sess->cur_method ?
			   sess->cur_method->func : NULL );
	if ( !sess->cur_method )
	{
		cwmp_soap_encode_fault ( &response, CWMP_ERR_METHOD_NOT_SUPPORTED, NULL );
		/* Update counter as if a method call was received. This is needed since
		 * the counter will be decremented when the fault is sent. */
		sess->unacked_receives++;
		cwmp_session_method_return ( sess, response );
		return;
	}

	if ( sess->cur_method->is_response )
		sess->unacked_sends--;
	else
		sess->unacked_receives++;

	rg_error ( LDEBUG, "cwmp_session: got RPC: %s",
			   sess->cur_method->method_string );

	/* Call method handler */
	method_context =
		sess->cur_method->func ( sess->cur_method->context, xml_method, sess );
	/* Method handler may have closed the session - check before setting its
	 * return value
	 */
	if ( method_context != &session_closed_context )
		sess->cur_method_context = method_context;
}

static cwmp_session_err_t envelope_handler ( cwmp_session_t *sess,
		xml_t **envelope )
{
	xml_t **header;
	int err = 0;
	int no_more_acs_requests;

	/* Check if this is an empty message from ACS */
	if ( !*envelope )
	{
		rg_error ( LDEBUG, "cwmp_session: got empty envelope" );
		sess->no_more_acs_requests++;
		sess->is_holding_requests = 0;
		cwmp_session_method_return ( sess, NULL );
		return CWMP_SESS_ERR_OK;
	}

	/* Verify that received tree root element name is Envelope. */
	if ( str_cmp ( xml_get_name ( envelope ), SOAP_ENVELOPE ) )
	{
		rg_error ( LDEBUG, "cwmp_session: doc is not an Envelope (%s)",
				   xml_get_name ( envelope ) );
		return CWMP_SESS_ERR_BAD_ENVELOPE;
	}

	header = xml_get ( envelope, SOAP_HEADER );
	/* Note: if the following header elements are not defined in the message,
	 * or if ACS sent empty message - they should be interpreted as false. */
	sess->is_holding_requests = xml_get_bool_full ( header, CWMP_HOLD_REQUESTS,
								&err );

	no_more_acs_requests  = xml_get_bool_full ( header, CWMP_NO_MORE_REQUESTS,
							&err );
	if ( err )
		return CWMP_SESS_ERR_BAD_ENVELOPE;
	if ( no_more_acs_requests )
		sess->no_more_acs_requests++;

	str_cpy ( &sess->cur_envelope_id, xml_get_str ( header, CWMP_ID ) );
	/* Call method handler */
	methods_handler ( sess, xml_get ( envelope, SOAP_BODY ) );
	return CWMP_SESS_ERR_OK;
}

static cwmp_session_err_t soap_parse ( cwmp_session_t *sess, char *buf, int len )
{
	cwmp_session_err_t err;
	xml_t *sess_tree;
		
	if ( len && !sess->parser )
	{
		/* A new parser is needed for each envelope */
		sess->parser = xml_parse_open ( &sess->tree, XML_PARSE_STRIP_NAME_SPACES );
		if ( !sess->parser )
		{
			rg_error ( LERR, "cwmp_session: Cannot reopen parser" );
			return CWMP_SESS_ERR_INTERNAL_SESSION_ERROR;
		}
	}

	if ( sess->parser && xml_parse_buf ( sess->parser, buf, len ) )
		return CWMP_SESS_ERR_BAD_XML;

	if ( len )
		return CWMP_SESS_ERR_OK;

	/* End of envelope received */
	if ( sess->parser )
	{
		xml_parse_close ( sess->parser );
		sess->parser = NULL;
	}
	sess_tree = sess->tree;
	sess->tree = NULL;

	err = envelope_handler ( sess, &sess_tree );

	xml_free ( &sess_tree );

	return err;
}


static size_t cwmp_session_recv_cb(const void *ptr, size_t size, size_t nmemb, void *context)
{
	int len = size * nmemb;
	cwmp_session_t *sess = context;
	cwmp_session_err_t err;

	/* handling ONLY chunks of data which are passed on to XML parser leaving EOM detection for CURL control */
	if(len>0)
	{
		err = soap_parse ( sess, ( char * ) ptr, len );
		if(err != CWMP_SESS_ERR_OK)
		{
			rg_error ( LERR, "error status from soap_parse");
			/* by accepting 0 CURL will pass the exception on */
			len = 0;
		}
	}

	return len;
}

/* This functions practically does what cwmp_session_recv_cb has done in the WGET implementation.
In addition this function is the reverse for send_one_envelope regarding the CURL easy object */
static void cwmp_session_done(cwmp_session_t* sess, cwmp_session_err_t err)
{
	HTTP_API_SlistFreeAll(sess->http_sent_headers);
	sess->http_sent_headers = NULL;
	str_free ( &sess->userpwd );

	if(err == CWMP_SESS_ERR_OK)
	{
		sess->is_http_running = 0;

		/* passing zero means the end of the transfer hence envelope handling */
		err = soap_parse ( sess, NULL, 0);

		/* There are 3 cases in this location:
		* 1. soap_parse() returned an error, in which case session is still open.
		* 2. soap_parse() returned no error and session is still open - cwmp
		*	  expects session to continue.
		* 3. soap_parse() returned no error and session was closed indirectly
		*	  (through the call to cwmp_session_method_return()).
		*/
	}
	else if (err == CWMP_SESS_ERR_FILESIZE_EXCEEDED)
	{
		sess->is_http_running = 0;

		xml_t *response = NULL;

		cwmp_soap_encode_fault ( &response, CWMP_ERR_RESRC_EXCEEDED, NULL );
		/* Update counter as if a method call was received. This is needed since
		 * the counter will be decremented when the fault is sent. */
		sess->unacked_receives++;
		cwmp_session_method_return ( sess, response );
		err = CWMP_SESS_ERR_OK;
	}

	/* re-evaluate err which can be affected by bad XML or method handler */
	if(err != CWMP_SESS_ERR_OK)
	{
		/* Parse error or method handler error - finish the session */
		session_finished_notify ( sess, err );
	}
}

static size_t cwmp_session_header_recv_parsed ( const void *ptr, size_t size, size_t nmemb, void *userdata)
{
	int end;
	int start;
	char field[100];
	int response;
	char *tmp = zalloc_e(size*nmemb + 1);
	char *val;
	memcpy(tmp, ptr, size * nmemb);
	cwmp_session_t *sess = userdata;
	if (tmp[0]=='H' && tmp[1]=='T' && tmp[2]=='T' && tmp[3]=='P')
	{
		sscanf(tmp+9, "%d", &response);
		rg_error ( LDEBUG, "userdata=0x%x, response code=%d", userdata, response);//should check http status code
	}
	else if (!(tmp[0]=='\r' && tmp[1]=='\n'))//line between headers and body
	{
		tmp[size*nmemb]=0;
		sscanf(tmp, "%100[^:] ", field);
		start = strlen(field);
		while (tmp[start]==':' || tmp[start]==' ' || tmp[start]=='\t' || tmp[start]=='\r' || tmp[start]=='\n')
			start++;
		end = (size * nmemb) - start;
		while ((tmp+start)[end-1]=='\r' || (tmp+start)[end-1]=='\n')
		{
			(tmp+start)[end-1] = 0;
	 		end--;
		}
		val = tmp + start;
		rg_error ( LDEBUG, "userdata=0x%x, field=%s, value=%s", userdata, field, val);
		///start parsing headers
		if ((!str_cmp ( "www-authenticate", field )) && str_cmp ( sess->params.auth_challenge, val ))
		{
			str_cpy ( &sess->params.auth_challenge, val );
			if ( sess->cb && sess->cb->auth_challenge_changed )
				sess->cb->auth_challenge_changed ( sess->context, val );
		}
	}
	PANOS_VFree(tmp);
	return size*nmemb;
}

void cwmp_session_method_return ( cwmp_session_t *sess, xml_t *response )
{
    char *envelope = NULL;
    xml_t *xfault = NULL;

    if ( response )
    {
	csb.len = 0;
    
	rg_error ( LDEBUG, "returning envelope: %s", xml_get_name(&response));
	envelope = cwmp_soap_encode_envelope ( &response, sess->cur_envelope_id, &csb );
	xml_free(&response);
	
	if ( NULL == envelope )
	{
	    rg_error( LERR, "envelope too large");
	    cwmp_soap_encode_fault ( &xfault, CWMP_ERR_RESRC_EXCEEDED, "response envelope too large" );
	    envelope = cwmp_soap_encode_envelope ( &xfault, sess->cur_envelope_id, &csb );
	}
    }
    cwmp_session_method_return_envelope(sess, envelope);
}

void cwmp_session_method_return_envelope ( cwmp_session_t *sess, char *envelope )
{
	int normal_finish;
	int rv = -1;

	if(envelope)
	{
	    cwmp_session_send_envelope ( sess, envelope, sess->cur_method && sess->cur_method->is_response );
	}

	str_free ( &sess->cur_envelope_id );
	sess->cur_method = NULL;
	sess->cur_method_context = NULL;

	if ( sess->is_http_running )
		return;

	normal_finish = !sess->pending_requests && !sess->pending_responses &&
	    sess->no_more_cpe_requests && ( !sess->unacked_sends || sess->no_more_acs_requests >= MAX_NO_MORE_ACS_REQUESTS )
	    && !sess->unacked_receives && sess->no_more_acs_requests;
	if ( normal_finish || sess->close_session )
	{
	    session_finished_notify ( sess, CWMP_SESS_ERR_OK );
	    return;
	}

	do{
	    /* Send next envelope, or empty envelope if nothing to send */
	    envelope = pending_envelope_dequeue ( &sess->pending_responses );
	    if ( !envelope )
		envelope = pending_envelope_dequeue ( &sess->pending_requests );

	    /* reset buf to purge any previous stale writing */
	    csb.len = 0;
	    csb.buf[0] = '\0';

	    /* envelope is NULL when both queues are empty */
	    if(envelope)
	    {
		rv = cwmp_soap_buffer_write(&csb, "%s", envelope);
		PANOS_VFree ( envelope );
	    }
	    else
	    {
		rv = 0;
	    }
	} while(rv); /* if writing to csb failed, move to next envelope */
	    
	send_one_envelope ( sess, csb.buf );
}

static void send_one_envelope ( cwmp_session_t *sess, char *envelope )
{
	SYSTEM_STATUS res;
	int i;
	int is_empty_envelope;

	PANOS_DECLARE_FUNCTION("send_one_envelope");

	/* NDS_CODE commit changes to the config set */
	PAN_CONF_SaveConf();

	E_CND(http_queue_handle != NULL);

	sess->http_sent_http_body = envelope;
	is_empty_envelope = str_isempty (envelope);
	sess->no_more_cpe_requests = sess->no_more_cpe_requests ||
		(!sess->is_holding_requests && is_empty_envelope);
	
	sess->http_sent_headers = HTTP_API_SlistAppend(sess->http_sent_headers, "Accept:");
	sess->http_sent_headers = HTTP_API_SlistAppend(sess->http_sent_headers, "Expect:");
	if (!is_empty_envelope)
	{
		sess->http_sent_headers = HTTP_API_SlistAppend(sess->http_sent_headers, "Content-Type: text/xml; charset=utf-8\r\nSOAPAction:");
	}

	http_opt httpparams []= {
			{.option = HTTP_API_OPT_URL, .param.pointerparam = sess->params.acs_url},
			{.option = HTTP_API_OPT_HTTPHEADER, .param.pointerparam = sess->http_sent_headers},
			{.option = HTTP_API_OPT_POSTFIELDS, .param.pointerparam = sess->http_sent_http_body},
			{.option = HTTP_API_OPT_POSTFIELDSIZE, .param.longparam = str_len ( sess->http_sent_http_body )},
			{.option = HTTP_API_OPT_USERPWD, .param.pointerparam = sess->userpwd},
		};

	for (i = 0; i < sizeof(httpparams) / sizeof(http_opt); i++)
	{
		res = HTTP_API_Setopt(sess->http_session_handle, httpparams[i].option, httpparams[i].param);
		if (HTTP_API_E_OK!=res)
		{
			PANOS_LOG_ERROR("http setopt %d", httpparams[i].option);
			E_GO_ERR("");
		}
	}

	PANOS_LOG_INFO("cwmp_session: sending %senvelope to ACS(%s)", is_empty_envelope ? "empty " : "", sess->params.acs_url );
	HTTP_API_ASYNC_Perform(http_queue_handle, sess->http_session_handle, http_notification_cb, sess);
	PANOS_SEM_Wait(&(sess->sem));
	sess->is_http_running = 1;
	return;
E_EXIT:
	PANOS_LOG_ERROR("cwmp_session: Cannot open wget" );
	return;
}

static void handle_finished_session(void* userdata)
{
	SYSTEM_STATUS sess_err;
	if (isRunning){
	cwmp_session_t *sess = (cwmp_session_t*)userdata;
	rg_error ( LDEBUG, "http_session_handle=0x%x result=%d desc=%s", sess->http_session_handle,
		sess->error_code, HTTP_API_Strerror(sess->error_code));
	switch(sess->error_code)
	{
		case HTTP_API_E_OK:
			sess_err = CWMP_SESS_ERR_OK;
			break;
		case HTTP_API_E_OPERATION_TIMEOUTED:
			sess_err = CWMP_SESS_ERR_TIMEOUT_ERROR;
			break;
		case HTTP_API_E_COULDNT_RESOLVE_HOST:
			sess_err = CWMP_SESS_ERR_HOSTNAME_RESOLUTION_ERROR;
			break;
		case HTTP_API_E_COULDNT_CONNECT:
		case HTTP_API_E_COULDNT_RESOLVE_PROXY:
			sess_err = CWMP_SESS_ERR_NO_RESPONSE;
			break;
		case HTTP_API_E_HTTP_POST_ERROR:
			sess_err = CWMP_SESS_ERR_HTTP_SERVER_ERROR;
			break;
		case HTTP_API_E_FILESIZE_EXCEEDED:
			sess_err = CWMP_SESS_ERR_FILESIZE_EXCEEDED;
			break;
		default:
			sess_err = CWMP_SESS_ERR_INTERNAL_ERROR;
			break;
	}
	/* more CWMP statuses that might require attention:
		CWMP_SESS_ERR_HTTP_AUTH_ERROR
		CWMP_SESS_ERR_FILE_NOT_FOUND
		CWMP_SESS_ERR_OTHER_ERROR
		CWMP_SESS_ERR_TLS_ERROR
		*/
		cwmp_session_done(sess, sess_err);
    }
}

static void http_notification_cb(HTTP_API_Handle_t *sessionHandle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
	cwmp_session_t *sess = userData;
	(void)PANOS_SEM_Post(&(sess->sem));
	sess->error_code=status;
	if (HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED!=event)
	{
		rg_error(LINFO, "Download event=%d", event);
		PAN_MT_CallByRef(handle_finished_session, sess);
	}
	else
	{
		rg_error(LINFO, "Download canceled");
	}
}

void cwmp_session_send_envelope ( cwmp_session_t *sess, char *envelope,
								  int is_request )
{
	rg_error ( LDEBUG, "SEND ENVELOPE" );


	if ( is_request )
		sess->unacked_sends++;
	else
		sess->unacked_receives--;

	if ( sess->is_http_running || ( is_request && sess->is_holding_requests ) )
	{
		if ( is_request )
			pending_envelope_enqueue ( &sess->pending_requests, envelope );
		else
			pending_envelope_enqueue ( &sess->pending_responses, envelope );
		return;
	}

	send_one_envelope ( sess, envelope );
}

/* Server Fault method handler */
static void *cwmp_session_fault_method ( void *context, xml_t **args,
		cwmp_session_t *sess )
{

	rg_error ( LDEBUG, "cwmp_session: received Fault %d from ACS: %s",
			   xml_get_int ( xml_get ( xml_get ( args, SOAP_DETAIL) , CWMP_FAULT ), CWMP_FAULT_CODE ),
			   xml_get_str ( xml_get ( xml_get ( args, SOAP_DETAIL) , CWMP_FAULT ), CWMP_FAULT_STR ) );

	sess->close_session = 1;

	cwmp_session_method_return ( sess, NULL );
	return &session_closed_context;
}

void *cwmp_session_null_method ( void *context, xml_t **args,
								 cwmp_session_t *sess )
{
	cwmp_session_method_return ( sess, NULL );
	return NULL;
}


void cwmp_error_set ( cwmp_error_t *err, cwmp_error_code_t code, const char *fmt, ... )
{
	if ( !err )
		return;

	err->code = code;
	if ( fmt )
	{
		va_list arg;

		va_start ( arg, fmt );
		str_vprintf_full ( &err->str, 0, fmt, arg );
		va_end ( arg );
	}
	else
		str_free ( &err->str );
}

void cwmp_error_clear ( cwmp_error_t *err )
{
	err->code = 0;
	str_free ( &err->str );
}
void cwmp_session_update_auth_params( cwmp_session_t *sess, char *username, char *passwd)
{
	int userpwd_len;
	username = username ? username : "";
	passwd = passwd ? passwd : "";
	if (sess->userpwd!=NULL)
	{
		str_free ( &sess->userpwd );
	}
   	userpwd_len = strlen(username) + strlen(passwd) + 2;
	sess->userpwd = zalloc_e(userpwd_len);
	snprintf(sess->userpwd, userpwd_len, "%s:%s", username, passwd);
	rg_error( LDEBUG, "userpwd=%s", sess->userpwd);
}

char *cwmp_session_url ( cwmp_session_t *sess )
{
	return NULL==sess ? "" : sess->params.acs_url;
}

int cwmp_session_init(void)
{
	int rv = -1;
	uint32_t priority = HTTP_API_ASYNC_THR_PRIORITY_DEFAULT;
	if(HTTP_API_E_OK != HTTP_API_Init())
	{
	rg_error( LERR, "HTTP_API_Init failed");
	}
	else if(HTTP_API_E_OK != HTTP_API_ASYNC_Init())
	{
	rg_error( LERR, "HTTP_API_ASYNC_Init failed");
	}
	else {
	    if(PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_B_GENERIC__SPECIFY_HTTP_PRIORITY )->ds.boolean)
	    {
		priority = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_MAIN_THREAD__PRIORITY)->ds.uint32;
	    }
	    http_queue_handle = HTTP_API_ASYNC_CreateQueue(priority, NULL);
	   if(http_queue_handle != NULL)
	   {
		   rg_error( LDEBUG, "http_queue_handle=%p", http_queue_handle);
		   rv = 0;
	   }
	   else{
		   rg_error( LERR, "HTTP_API_ASYNC_CreateQueue failed");
	   }
	}

	cwmp_soap_encoder_init();

        csb.capacity = PAN_CONF_ATTR_Get(PANMW_ATTR_CODE_U_GENERIC__MAX_ENVELOPE_SIZE)->ds.uint32;
        csb.buf = (char*)PANOS_Alloc(csb.capacity);

	if(NULL == csb.buf)
	{
	    rg_error( LERR, "Could not allocate envelope memory");
	    rv = -1;
	}

	isRunning=true;
	return rv;
}

void cwmp_session_term(void)
{
    PANOS_VFree(csb.buf);
    cwmp_soap_encoder_term();
    if(http_queue_handle){
	HTTP_API_ASYNC_DestroyQueue(http_queue_handle);
	http_queue_handle = NULL;
    }
    HTTP_API_ASYNC_Term();
    HTTP_API_Term();
	isRunning=false;
}

cwmp_soap_buffer* cwmp_session_get_csb(cwmp_session_t *sess)
{
    return &csb;
}

int cwmp_session_set_soap_header(cwmp_session_t *sess)
{
    return cwmp_soap_buffer_header(&csb, sess->cur_envelope_id);
}

int cwmp_session_set_soap_footer(cwmp_session_t *sess)
{
    return cwmp_soap_buffer_footer(&csb);
}

