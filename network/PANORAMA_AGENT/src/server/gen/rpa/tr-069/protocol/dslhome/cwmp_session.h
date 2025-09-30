/****************************************************************************
 * Copyright  (C) 2000 - 2008 Jungo Ltd. All Rights Reserved.
 * 
 *  rg/pkg/dslhome/cwmp_session.h * 
 * 
 * This file is Jungo's confidential and proprietary property. 
 * This file may not be copied, 
 * distributed or otherwise used in any way without 
 * the express prior approval of Jungo Ltd. 
 * For information contact info@jungo.com
 * 
 * 
 */

#ifndef _CWMP_SESSION_H_
#define _CWMP_SESSION_H_

#include <rg_types.h>
#include <xml/rg_xml.h>


typedef enum {
	CWMP_ERR_NO_ERROR = 0,
	CWMP_SRV_ERR_METHOD_NOT_SUPPORTED = 8000,
	CWMP_SRV_ERR_REQUEST_DENIED = 8001,
	CWMP_SRV_ERR_INTERNAL_ERROR = 8002,
	CWMP_SRV_ERR_INVALID_ARGS = 8003,
	CWMP_SRV_ERR_RESRC_EXCEEDED = 8004,
	CWMP_SRV_ERR_RETRY_REQ = 8005,
	CWMP_ERR_METHOD_NOT_SUPPORTED = 9000,
	CWMP_ERR_REQUEST_DENIED = 9001,
	CWMP_ERR_INTERNAL_ERROR = 9002,
	CWMP_ERR_INVALID_ARGS = 9003,
	CWMP_ERR_RESRC_EXCEEDED = 9004,
	CWMP_ERR_INVALID_PARM_NAME = 9005,
	CWMP_ERR_INVALID_PARM_TYPE = 9006,
	CWMP_ERR_INVALID_PARM_VAL = 9007,
	CWMP_ERR_NON_WRITE_PARM = 9008,
	CWMP_ERR_REQUEST_REJECTED = 9009,
	CWMP_ERR_DOWNLOAD_FAIL = 9010,
	CWMP_ERR_UPLOAD_FAIL = 9011,
	CWMP_ERR_AUTH_FAIL = 9012,
	CWMP_UNSUPPORTED_PROTO = 9013,
} cwmp_error_code_t;

typedef struct {
	cwmp_error_code_t code; 
	char *str;
} cwmp_error_t;

typedef struct cwmp_soap_buffer_tag{
    char* buf;
    size_t capacity;
    size_t len;
}cwmp_soap_buffer;

/* Set code and formatted string of err */
void cwmp_error_set(cwmp_error_t *err, cwmp_error_code_t code, const char *fmt, ...);
/* Free error string (if needed) and set code to 0 */
void cwmp_error_clear(cwmp_error_t *err);

typedef struct cwmp_session_tag cwmp_session_t;

typedef struct {
	char *method_string;
	/* args holds a set of method arguments; the function should check their
	 * value. When the function finishes - it should call
	 * cwmp_session_method_return() with its response. response may be NULL if
	 * no value should be returned. The returned value, if not NULL, is used
	 * later to close the method action when the session is closed.
	 */
	void *(*func)(void *context, xml_t **args, cwmp_session_t *sess);
	int is_response; /* If != 0 - this is a method response handler, otherwise
			  * this is a method call handler. */
	void (*func_cancel)(void *func_context); /* Cancel the method action */

	void *context;
} cwmp_session_methods_t;

typedef struct cwmp_method_ops_tag {
	struct cwmp_method_ops_tag *next;
	void (*open_methods)(void *cwmp);
	void (*close_methods)(void *cwmp);
	cwmp_session_methods_t *method_table;
} cwmp_method_ops_t;

typedef struct {
	int max_envelopes; /* max number of envelopes to send in one message */
	char *acs_url; /* URL of ACS to open session to */
	char *username; 
	char *passwd; 
	cwmp_method_ops_t *methods; /* supported method tables list */
	int timeout_ms; /* If 0 - no timeout */
	char *auth_challenge;
	char *cert_file_path;
} cwmp_session_params_t;

typedef enum {
	CWMP_SESS_ERR_OK = 0,
	/* The following are relevant wget errors */
	CWMP_SESS_ERR_FILE_NOT_FOUND = 1,
	CWMP_SESS_ERR_NO_RESPONSE = 2,
	CWMP_SESS_ERR_INTERNAL_ERROR = 3,
	CWMP_SESS_ERR_HOSTNAME_RESOLUTION_ERROR = 4,
	CWMP_SESS_ERR_HTTP_AUTH_ERROR = 5,
	CWMP_SESS_ERR_HTTP_SERVER_ERROR = 6,
	CWMP_SESS_ERR_OTHER_ERROR = 7,
	CWMP_SESS_ERR_TLS_ERROR = 8,
	CWMP_SESS_ERR_TIMEOUT_ERROR = 9,
	/* The following are message errors */
	CWMP_SESS_ERR_BAD_XML = 10,
	CWMP_SESS_ERR_BAD_ENVELOPE = 11,
	CWMP_SESS_ERR_METHOD_NOT_FOUND = 12,
	CWMP_SESS_ERR_INTERNAL_SESSION_ERROR = 13,
	CWMP_SESS_ERR_FILESIZE_EXCEEDED = 14,
} cwmp_session_err_t;

typedef struct {
	/* Function called when the session should be closed. */
	void (*session_finished)(void *context, cwmp_session_err_t err);
	/* Function called when HTTP auth challenge is changed; in particular,
	 * when a server sends an auth header for the first time */
	void (*auth_challenge_changed)(void *context, char *auth_challenge);
} cwmp_session_cb_t;



cwmp_session_t *cwmp_session_open(cwmp_session_params_t *params,
	cwmp_session_cb_t *cb, void *context);

void cwmp_session_close(cwmp_session_t *sess);

/* Called by method functions when method is finished. Return the response to
 * ACS (if response != NULL) and continue session activity. */
void cwmp_session_method_return(cwmp_session_t *sess, xml_t *response);
void cwmp_session_method_return_envelope ( cwmp_session_t *sess, char *envelope );

/* Send the NULL-terminated envelope to the ACS. is_request is set if the
 * envelope contains a request, otherwise it is a response.
 * This is used for determining session termination conditions. */
void cwmp_session_send_envelope(cwmp_session_t *sess, char *envelope,
	int is_request);

/* Empty method handler, to be used as handler for responses. */
void *cwmp_session_null_method(void *context, xml_t **args, 
	cwmp_session_t *sess);

/* Get ACS URL of current session */
char *cwmp_session_url(cwmp_session_t *sess);

/* Set ACS username and password for next envelope */
void cwmp_session_update_auth_params(cwmp_session_t *sess, char *username, char *passwd);

int cwmp_session_init(void);
void cwmp_session_term(void);

cwmp_soap_buffer* cwmp_session_get_csb(cwmp_session_t *sess);
int cwmp_session_set_soap_header(cwmp_session_t *sess);
int cwmp_session_set_soap_footer(cwmp_session_t *sess);

#endif

