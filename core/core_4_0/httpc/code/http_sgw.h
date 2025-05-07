#ifndef _HTTP_SGW_
#define _HTTP_SGW_


#if defined(__cplusplus)
extern "C"
{
#endif

#include "apiofs.h"
#include "httpcevt.h"   
#include "http_header.h"
#include "http_socket.h"
#include "httpctsk.h"
#include "SocketClass.h"

typedef enum
{
  AUTHENTICATION_TYPE=0,
  OPAQUE,
  NONCE,
  REALM,
  ALGORITHM,
  USERNAME,
  RESPONSE,
  URI,

  /* others */
  AUTH_ATTR_NOT_IN_LIST,
  AUTH_HEADER_SECTION_END,

/* no more token */
  AUTH_ATTR_NONE
}AUTHENTICATE_ATTRIBUTE_TYPE;

/* token text for authenticae header attributes*/
typedef struct _authenticate_token
{
  AUTHENTICATE_ATTRIBUTE_TYPE authAttrType;
  char *authAttrText;
}AUTHENTICATE_ATTRIBUTE;


typedef struct _cookie_info
{
  BOOLEAN cookie_in_use;
  ADDR_OBJECT server_addr;
  MEMORY_TAG cookie_tag;
  MEMORY_TAG next_server_cookie_tag;
}COOKIE_INFO;

#define MAX_COOKIE_CRUMB_LENGTH 1024

ADDR_OBJECT * GetAddressFromCurrentIndex(HTTP_SOCKET_OBJECT *http_socket_object);


STATUS HTTUpdateCookieDatabase(HTTPFNCLBK client_id,
                                      ADDR_OBJECT *server_addr,
                                      MEMORY_TAG name_value_tag);

STATUS HTTGetServerCookie(HTTPFNCLBK client_id,
                                 ADDR_OBJECT *server_addr,
                                 MEMORY_TAG *name_value_tag);


READSTATUS ReadCookie(HEADER_BUFFER_OBJECT*buffer, HTTP_RESPONSE_HEADER *header_response);

READSTATUS ReadAuthenticateAttr(HEADER_BUFFER_OBJECT *buffer,
                                    const AUTHENTICATE_ATTRIBUTE *p_attrList,
                                    AUTHENTICATE_ATTRIBUTE_TYPE *p_ret_attr);

READSTATUS ReadAuthenticateAttrValue(HEADER_BUFFER_OBJECT *buffer,
                                         UBYTE *attr_value,
                                        USHORT attr_value_len) ; 

READSTATUS ReadAuthenticateHeaderInfo(HEADER_BUFFER_OBJECT *buffer,HTTP_AUTH_ATTR *attribute);
READSTATUS ParseAuthenticateRespHeader(HEADER_BUFFER_OBJECT *buffer,HTTP_RESPONSE_HEADER *header_response);
void GetCookie(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs);
void GetAuthenticationDetails(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs);

STATUS RequestNewCookieStruct(MEMORY_TAG *mem_tag,
                                     ADDR_OBJECT *server_ip_addr,
                                     MEMORY_TAG name_value_tag);

#if defined(__cplusplus)
}
#endif

#endif

