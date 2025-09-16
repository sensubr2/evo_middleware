#ifndef _OPENTV_HTTP_H_
#define _OPENTV_HTTP_H_

/*********** START OF EXCERPT FROM OPENTVX.H */
#include <stddef.h>

/*! @brief  xxx */
#define	HTTP_RESOLVING_NAME			101 
/*! @brief  xxx */
#define	HTTP_NAME_RESOLVED			102
/*! @brief  xxx */
#define	HTTP_CONNECTING_TO_SERVER		103
/*! @brief  xxx */
#define	HTTP_CONNECTED_TO_SERVER		104
/*! @brief  xxx */
#define	HTTP_SENDING_REQUEST			105
/*! @brief  xxx */
#define	HTTP_REQUEST_SENT			106
/*! @brief  xxx */
#define	HTTP_CLOSING_REQUEST			108
/*! @brief  xxx */
#define	HTTP_REQUEST_CLOSED			109
/*! @brief  xxx */
#define	HTTP_RECEIVED_HEADER			110
/*! @brief  xxx */
#define	HTTP_RECEIVED_DATA			111
/*! @brief  xxx */
#define	HTTP_RECEIVED_MIME_HEADERS		112
/*! @brief  xxx */
#define	HTTP_RECEIVED_MIME_DATA			113
/*! @brief  xxx */
#define HTTP_CHUNK_BUFFER_OVERFLOW		114
/*! @brief  xxx */
#define HTTP_CHUNK_TRAILER_BUFFER_OVERFLOW      115
/*! @brief  xxx */
#define HTTP_CHUNK_RECV_COMPLETE		116
/*! @brief  xxx */
#define	HTTP_CHUNK_TRAILER_RECV_COMPLETE	117
/*! @brief  xxx */
#define	HTTP_RECEIVED_CHUNK_HEADER		118
/*! @brief  xxx */
#define	HTTP_PROVIDE_REQUEST_DATA		119

/*! @brief  xxx */
#define HTTP_NO_COND	 	                0

/*! @brief  xxx */
#define	HTTP_ERR_GENERIC			-1
/*! @brief  xxx */
#define	HTTP_ERR_USER_ABORT			-2
/*! @brief  xxx */
#define	HTTP_ERR_TCP_ERROR			-3
/*! @brief  xxx */
#define	HTTP_ERR_PROTO_ERROR			-4
/*! @brief  xxx */
#define	HTTP_ERR_OUT_OF_MEMORY			-5
/*! @brief  xxx */
#define	HTTP_ERR_INVALID_URL			-6
/*! @brief  xxx */
#define	HTTP_ERR_NO_MORE_CONNS			-7
/*! @brief  xxx */
#define	HTTP_ERR_NO_DATA			-8
/*! @brief  xxx */
#define	HTTP_ERR_INVALID_HANDLE			-9
/*! @brief  xxx */
#define	HTTP_ERR_SERV_STATUS			-10
/*! @brief  xxx */
#define	HTTP_ERR_NAME_LOOKUP_FAILED	        -11
/*! @brief  xxx */
#define	HTTP_ERR_INVALID_METHOD			-12
/*! @brief  xxx */
#define HTTP_ERR_CONNECTION_REFUSED		-13

/* this is only temporary */
#define	HTTP_ERR_AUTH_ERR		        -10

/*********** END OF EXCERPT FROM OPENTVX.H */


typedef unsigned long	u_int32;
typedef signed long		int32;
typedef void* http_hdr_t_;
typedef void http_hdr_t; /* For FLM code that is compatible with opentvx.h */
typedef int32   o_http_handle_t;
typedef u_int32			handle_t;


/*! @brief http_method */
typedef enum _http_method {
	GET, /*!< @brief GET */
	POST, /*!< @brief POST */
	HEAD /*!< @brief HEAD */
} http_method_t;

/* @brief notify_t {ASYNC}
@param[in] handle handle
@param[in] event event
@param[in] tag tag
@param[in] detail detail
@return int32
*/
typedef int32 (*notify_t)(o_http_handle_t handle, int32 event, void *tag, int32 detail);

/*! @brief o_http_hdr_create
@return http_hdr_t_ 
*/
http_hdr_t_ o_http_hdr_create(void);

/*! brief o_http_req_open
@param[in] hdr hdr
@param[in] url url {SIZENULL SIZECONST(256)}
@param[in] method method
@param[in] tag tag
@param[in] notify notify
@param[in] session_handle session_handle
@param[in] data data {SIZEPARAM(len) SIZECONST(256)}
@param[in] len len
@return o_http_handle_t
*/
o_http_handle_t o_http_req_open(http_hdr_t_ hdr, char *url, http_method_t method, void *tag, 
		notify_t notify, handle_t session_handle,
		char *data, size_t len);

/*! @brief o_http_req_read_header
@param[in] handle handle
@return http_hdr_t_
*/
http_hdr_t_ o_http_req_read_header(o_http_handle_t handle);

/*! @brief o_http_req_read_data
@param[in] handle handle
@param[in] offset offset
@param[in] buf buf {SIZEPARAM(len) SIZECONST(256)}
@param[in] len len
@return int32
*/
int32 o_http_req_read_data(o_http_handle_t handle, size_t offset, char *buf, size_t len);

/*! @brief o_http_req_close
@param[in] handle handle
@return int32
*/
int32 o_http_req_close(o_http_handle_t handle);

/*! @brief o_http_req_read_header
@param[in] handle handle
@return http_hdr_t_
*/
http_hdr_t_ o_http_req_read_header(o_http_handle_t handle);

/*! @brief o_http_hdr_get_data_len
@param[in] hdr hdr
@return size_t
*/
size_t o_http_hdr_get_data_len(http_hdr_t_ hdr);

/*! @brief o_http_hdr_destroy
@param[in] hdr hdr
@return int32
*/
int32 o_http_hdr_destroy(http_hdr_t_ hdr);

/*! @brief o_http_hdr_add_hdr_entry
@param[in] hdr hdr
@param[in] s1 s1 {SIZENULL SIZECONST(256)}
@param[in] s2 s2 {SIZENULL SIZECONST(256)}
@return size_t
*/
int32 o_http_hdr_add_hdr_entry(http_hdr_t_ hdr, const char *s1, const char *s2);

#endif /* _OPENTV_HTTP_H_ */ 
