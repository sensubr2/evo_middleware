#ifndef HTTP_RESP_EXPORT_H__
#define HTTP_RESP_EXPORT_H__

#if defined(__cplusplus)
extern "C"
{
#endif
/* resulting status of a read process */
#ifndef __HAVE_HTTP_TIME_STAMP
#define __HAVE_HTTP_TIME_STAMP
typedef ULONG HTTP_TIME_STAMP;
#endif /*__HAVE_HTTP_TIME_STAMP*/

/* For PDL, http stack supports download of assets */
/* of size >4GB(ULONG max capacity) if compiler supports long long */
#ifdef SUPPORTED_64_BIT_TYPES
typedef unsigned long long ULONG_ULONG;
#else
typedef ULONG ULONG_ULONG;
#endif



#ifdef HTTP_SGW_USED
#define MAX_NONCE_SIZE               (35)
#define MAX_USERNAME_SIZE            (35) /* verifier expects username and response size to be 32 bytes */                                       
#define MAX_RESPONSE_SIZE            (35)
#define MAX_REALM_SIZE               (20)
#define MAX_OPAQUE_SIZE              (10)
#define MAX_AUTH_TYPE_SIZE           (10)
#define MAX_ALGORITHM_SIZE           (10)
#else
/* optimize to 2 byte in !SGW_USED to save some memory */
#define MAX_NONCE_SIZE               (2)
#define MAX_USERNAME_SIZE            (2) /* verifier expects username and response size to be 32 bytes */                                       
#define MAX_RESPONSE_SIZE            (2)
#define MAX_REALM_SIZE               (2)
#define MAX_OPAQUE_SIZE              (2)
#define MAX_AUTH_TYPE_SIZE           (2)
#define MAX_ALGORITHM_SIZE           (2)

#endif

#define NDS_DIGEST_AUTHENTICATION   "digest"


typedef struct tag_http_auth_attr__
{
   UBYTE auth_type[MAX_AUTH_TYPE_SIZE]; 
   UBYTE opaque[MAX_OPAQUE_SIZE];
   UBYTE realm[MAX_REALM_SIZE];
   UBYTE nonce[MAX_NONCE_SIZE];
   UBYTE algorithm[MAX_ALGORITHM_SIZE];
   UBYTE username[MAX_USERNAME_SIZE];
   UBYTE response[MAX_RESPONSE_SIZE];    
}HTTP_AUTH_ATTR;

typedef struct tag_http_authentication__
{
   UBYTE *auth_buff;
   USHORT buff_len;
   HTTP_AUTH_ATTR attr;
}HTTP_AUTHENTICATION;


typedef struct _http_date
{
  USHORT Year;
  char Month[4];
  UBYTE Day;
  UBYTE Hor;
  UBYTE Min;
  UBYTE Sec;
}HTTP_DATE;

typedef enum
{
  READ_FAILURE =0,
  HEADER_FINISHED,
  HEADER_UNFINISHED,
  NO_MEMORY,
  READ_DONE
}READSTATUS;
typedef enum _token_type
{
  /* http versions */

  HTTP_V1_0=0,
  HTTP_V1_1,

  /* field names */
  
  CACHE_CONTROL,
  CONNECTION,
  CONTENT_LENGTH,
  CONTENT_TYPE,
  LAST_MODIFIED,
  LOCATION,
  TRANSFER_ENCODING,
  CONTENT_RANGE,
  ACCEPT_RANGES,
  EXPIRES,
  DATE,
  KEEP_ALIVE,
  WWW_AUTHENTICATE,
  SET_SERVER_COOKIE,

  /* field values */
  
  CONX_CLOSE,
  CONX_KEEPALIVE,
  MAX_REQUESTS,
  KEEPALIVE_TIME,
  NO_CACHE,
  PRIVATE,
  NO_STORE,
  MUST_REVALIDATE,
  CHUNKED,
  MAX_AGE,

  /* others */
  
  TOKEN_NOT_IN_LIST,
  HEADERS_SECTION_END,

  /* no more token */
  
  TOKEN_NONE

}TOKEN_TYPE;

typedef struct _token
{
  TOKEN_TYPE tokenType;
  char *tokenText;
}TOKEN;

typedef enum transfer_state
{
  NO_TRANSFER_ENCODING = 0,
  CHUNK_SIZE,
  CHUNK_DATA,
  CHUNK_DATA_CRLF,
  TRAILER_HEADERS
}TRANSFER_STATE;

typedef struct tag_http_cache_control__
{
  HTTP_TIME_STAMP     http_resp_date;        /* Date directive from Http response in ulong format    */
  HTTP_TIME_STAMP     http_resp_expires;     /* Expires directive from Http response in ulong format */
  HTTP_TIME_STAMP     http_resp_cache_maxage; /* max_age field from cache-control directive of Http response in ulong format */

}CACHE_CONTROL_VALUE;

typedef MEMORY_OBJECT HTTP_CONTENT_TYPE;
typedef MEMORY_OBJECT COOKIE_OBJECT;
typedef MEMORY_OBJECT HTTP_REDIRECTED_URL;

typedef struct tag_http_content_length
{
   ULONG_ULONG      size;
   BOOLEAN          IsContentLengthPresent; /* TRUE/FALSE*/   
   BOOLEAN          IsCacheble;   
   TRANSFER_STATE   transfer_state;
   HTTP_TIME_STAMP  time_stamp;             /* modification date (0 if not supplied) */
}HTTP_CONTENT;

typedef struct _http_version
{
   UBYTE major;
   UBYTE minor;
}HTTP_VERSION;
typedef struct _keep_alive
{
   BOOLEAN alive_status;
   ULONG alive_time;
}HTTP_KEEP_ALIVE;

typedef struct tag_http_response__
{
	HTTP_VERSION        version;
	ULONG               status_code;
	ULONG                     http_continue_hdr_length; /* Used to keep the byte count once the 100 continue header is read CQ1103308*/
	UBYTE                     continue_cnt;       /* Used to keep the number of 100 continue response receieved CQ1103308*/
	HTTP_KEEP_ALIVE     keep_alive;
	ULONG               max_requests;
	CACHE_CONTROL_VALUE cache_control_info;
	HTTP_CONTENT        content;
	HTTP_CONTENT_TYPE   content_type; /*Brief Mime type*/
	HTTP_REDIRECTED_URL new_url;
	COOKIE_OBJECT       cookie;
	HTTP_AUTHENTICATION auth_details;
}HTTP_RESPONSE_HEADER;

typedef struct tag_http_data_
{
   UBYTE *Header;
   ULONG Length;
   ULONG_ULONG byte_count;
}HTTP_DATA;

typedef struct _response_buffer_object
{
   MEMORY_OBJECT  http_internal_memory; 
   UBYTE *client_buffer;
   ULONG client_buffer_size;
   ULONG curr_indx_to_buffer;      
   ULONG total_bytes_already_read;
}RESPONSE_BUFFER_OBJECT;

typedef struct _header_buffer_object 
{
	MEMORY_OBJECT hdr_mem_obj;
	ULONG curr_indx_to_buffer;
}HEADER_BUFFER_OBJECT;

 READSTATUS PARSE_Http_Response(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER* header_response);
 STATUS ReadChar(HEADER_BUFFER_OBJECT *buffer, UBYTE *p_rt_data);
 void UnGetChar(HEADER_BUFFER_OBJECT *buffer);
 READSTATUS ReadHeaderInformation (HEADER_BUFFER_OBJECT *buffer,char *p_data,int length);
 BOOLEAN FindMatchedChar(const char data,UBYTE *p_matched_char_count,const TOKEN *p_tokenList,char **p_token_text,UBYTE *p_index);
 
/*Helper functions*/
void FreeNewURLMemoryFromResponseHeader(HTTP_RESPONSE_HEADER *session_parsed_response);

#if defined(__cplusplus)
}
#endif

#endif
