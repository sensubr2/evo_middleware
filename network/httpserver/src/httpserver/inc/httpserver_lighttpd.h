/*
Copyright (c) {company} Limited 2005-2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Contains functions declarations in httpserver and using lighttpd structures.
 */

#ifndef HTTPSERVER_LIGHTTPD_H
#define HTTPSERVER_LIGHTTPD_H

#include <httpserver_common.h>

/* Structures */
struct binding_http_methods
{
    http_method_t        method_number;
    char               * method_string;
};
/**/

/* Extern */
extern const struct binding_http_methods g_httpserver_binding_http_methods_tab[];
extern data_unset *Lighttpd_Custom_array_get_element_name_by_id(array *a,
                                                                int ndx);
/**/

/* Functions declarations */
int HTTPSERVER_getMatchingHttpMethod(int method_number,
                                     char * method_string,
                                     size_t method_string_len);

int HTTPSERVER_getHttpHeaderById(connection * lighttpd_conn,
                                 int idx,
                                 char ** header_name,
                                 size_t * header_name_len,
                                 char ** header_value,
                                 size_t * header_value_len);

int HTTPSERVER_getHttpHeaderValue(connection * lighttpd_conn,
                                  char * header_name,
                                  char ** header_value,
                                  size_t * header_value_len);

/* HTTPSERVER_getPostPayloadChunksCount:
 *   lighttpd_conn      : Handle to lightpd connection.
 *   chunks_count       : number of chunks
 *   description        : in case of payload beyond 1000 bytes data will be
 *   stored in chunks.this api will return in how many chunks the data is stored
 */
int HTTPSERVER_getPostPayloadChunksCount(connection * lighttpd_conn,
                                          size_t * chunks_count);

/* HTTPSERVER_getCompletePostPayload:
 *   lighttpd_conn      : Handle to lightpd connection.
 *   payload            : Returns a ptr to the received data. A terminating null has been appended for convenience.
 *   payload_len        : Returns the length of the data, excluding the trailing null).  Typically the same as Content-Length.
 */
int HTTPSERVER_getCompletePostPayload(connection * lighttpd_conn,
                                      char ** payload,
                                      size_t * payload_len);

/* HTTPSERVER_getPostPayload:
 *   lighttpd_conn      : Handle to lightpd connection.
 *   payload            : Returns a ptr to the received data. A terminating null has been appended for convenience.
 *   payload_used_bytes : Returns the length of the data, including the null (typically Content-Length + 1).
 *   payload_len        : Returns the length of the data, excluding the trailing null).  Typically the same as Content-Length.
 */
int HTTPSERVER_getPostPayload(connection * lighttpd_conn,
                              char ** payload,
                              size_t * payload_used_bytes,
                              size_t * payload_len);

int HTTPSERVER_getQuery(connection * lighttpd_conn,
                        char ** query,
                        size_t * query_len);

int HTTPSERVER_getPath(connection * lighttpd_conn,
                       char ** path,
                       size_t * path_len);

int HTTPSERVER_getRawPath(connection * lighttpd_conn,
                          char ** path,
                          size_t * path_len);

int HTTPSERVER_getDstIpAddr(connection * lighttpd_conn,
                           char * dst_ipaddr,
                           size_t dst_ipaddr_len);

int HTTPSERVER_getUri(connection * lighttpd_conn,
                      char * uri,
                      size_t * uri_len);


#endif /* HTTPSERVER_LIGHTTPD_H */
