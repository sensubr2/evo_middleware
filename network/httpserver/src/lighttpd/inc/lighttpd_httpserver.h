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
 * Contains functions declarations in lighttpd and using httpserver structures.
 */

#ifndef _LIGHTTPD_HTTPSERVER_H_
#define _LIGHTTPD_HTTPSERVER_H_

#include <httpserver_common.h>

#if defined(ENABLE_NEXUS_DRIVER)
typedef uint16_t in_port_t;
#endif 

#define BUFFER_PIECE_SIZE   64

/*!
 * @brief
 *  Enumeration defining the different types of ITC events
 */
typedef enum _Lighttpd_Pbag_Lookup_Type_t
{
    LIGHTTPD_PBAG_LOOKUP_TYPE_NONE = 0,             /*!< @brief Never used */
    LIGHTTPD_PBAG_LOOKUP_TYPE_AUTH,                 /*!< @brief Look for authentication*/
    LIGHTTPD_PBAG_LOOKUP_TYPE_CB,                   /*!< @brief Look for callback */
    LIGHTTPD_PBAG_LOOKUP_TYPE_ALIAS,                /*!< @brief Look for alias */
    LIGHTTPD_PBAG_LOOKUP_TYPE_LAST                  /*!< @brief Never used */

} Lighttpd_Pbag_Lookup_Type_t;

int32_t Lighttpd_Pbag_Lookup(connection * lighttpd_conn,
                             char * uri,
                             Lighttpd_Pbag_Lookup_Type_t lookup_type,
                             HTTPSERVER_PBag_t ** pbag);

int Lighttpd_Connection_Create(connection * lighttpd_conn,
                               server * lighttpd_srv);

int Lighttpd_Connection_Destroy(connection * lighttpd_conn);

handler_t Lighttpd_Http_Response_Prepare(server * srv,
                                         connection * con);

void Lighttpd_Prepare_Authentication(server *srv,
                                     connection *con,
                                     HTTPSERVER_PBag_t ** pbag);

int Lighttpd_Connection_Handle_response_end(server *srv,
                                            connection *con);

void Lighttpd_Connection_Leave_When_CB(server *srv,
                                       connection *con,
                                       int * done);

int Lighttpd_Server_Init(server * srv);

int Lighttpd_Server_Term(server * srv);

int Lighttpd_SetConfig(server * srv);

handler_t Lighttpd_ITC_Event_Handler(server *srv,
                                     void *context,
                                     int revents);

int Lighttpd_ITC_queue_handler_register(server *srv);

int Lighttpd_ITC_queue_handler_unregister(server *srv);

int Lighttpd_add_server_socket(server * srv,
                               char * ipaddr,
                               uint16_t port,
                               bool isSSL);

int Lighttpd_remove_server_socket(server * srv,
                                  uint32_t idx);

int Lighttpd_look_for_existing_socket(server * srv,
                                      char * ipaddr,
                                      uint16_t port,
                                      uint32_t * idx);

int Lighttpd_add_to_dlist_authentication(server * srv,
                                         char * user,
                                         char * passwd,
                                         char * realm);

int Lighttpd_remove_from_dlist_authentication(server * srv,
                                              char * user,
                                              char * passwd,
                                              char * realm);

handler_t Lighttpd_Alias_Prepare_Physical_Path(server *srv,
                                               connection *con);

int32_t SU_DLIST_FindMatchingAuthModule(const void *data,
                                        const void *key);

int Lighttpd_find_digest_from_user(server * srv,
                                   char * user,
                                   unsigned char ** digest);

int32_t SU_DLIST_FindUSer(const void *data,
                          const void *key);

int Lighttpd_Custom_chunkqueue_append_buffer(chunkqueue *cq,
                                             const uint8_t * write_buffer,
                                             uint32_t write_buffer_len);

data_unset *Lighttpd_Custom_array_get_element_name_by_id(array *a,
                                                         int ndx);

int Lighttpd_Proxy_Check_Condition(server *srv, connection *con);

#if defined(DEBUG) || defined(RELEASE_DBG)
void SU_DLIST_Dump_DigestListContent(SYSTEMUTIL_DLIST_List_t list,
                                     SYSTEMUTIL_DLIST_ListNode_t lnode,
                                     void *context);
#endif

/* For fixing Warning Type - [-Wmissing-prototypes] */
#ifdef ENABLE_LP64_SUPPORT
int buffer_prepare_copy(buffer *b, size_t size);
int buffer_copy_string_len_int(buffer *b, const char *s, size_t s_len);
#endif

int buffer_copy_string_buffer(buffer *b,
			      const buffer *src);

/**/

/* Lighttpd functions formerly static */
handler_t network_server_handle_fdevent(server *srv, void *context, int revents);
chunk *chunkqueue_get_unused_chunk(chunkqueue *cq);
int chunkqueue_append_chunk(chunkqueue *cq, chunk *c);
void https_add_ssl_entries(connection *con);
/**/

#endif /* _LIGHTTPD_HTTPSERVER_H_ */

