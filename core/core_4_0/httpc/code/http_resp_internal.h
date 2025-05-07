#ifndef _HTTP_RESP_INTERNAL_
#define _HTTP_RESP_INTERNAL_

#if defined(__cplusplus)
extern "C"
{
#endif

#include "type.h"
#include "apitype.h"
#include <string.h>
#include <time.h>
#include "apixdbg.h"
#include "coredbg.h"
#include "api_cmm.h"
#include "cmi_cmm.h"

#include "mem_obj.h"

#define MAX_BUF_SIZE 1024

#include "http_defines.h"


#define MAX_CONTENT_TYPE_LENGTH (50)

#define HTTP_MAX_ULONG_VALUE   (~((ULONG)0)) /* CQ895662 */

#ifndef MAX_AGE_FIELD_LENGTH
#define MAX_AGE_FIELD_LENGTH   (11)
#endif



#define MEMORY_ERROR                  2
#define MAX_COOKIE_CRUMB_LENGTH 1024



/***********************************
  Constant declarations
************************************/



typedef enum _date_type
{
  FM_RFC1123_DATE = 0,
  FM_RFC850_DATE,
  FM_ASCTIME_DATE
}DATE_TYPE;

typedef enum date_elements
{
  WKDAY = 0,
  WEEKDAY,
  SP,
  COMMA,
  HYPHEN,
  COLON,
  DAY,
  MONTH,
  YEAR,
  HOUR,
  MIN,
  SEC,
  EMPTY
}DATE_ELEMENTS;


typedef struct _date_format
{
  DATE_TYPE format_type;
  DATE_ELEMENTS rule[15];
}DATE_FORMAT;



/*    ---IMPORTANT --                                   */
/* all TOKEN text strings must be in ALPHABETICAL ORDER */

/* token text strings for field name */

/* text line ending characters */
#define SPACE                 0x20
#define CARRIAGE_RETURN       0x0D
#define HORIZONTAL_TAB        0x09
#define LINE_FEED             0x0A
#define SEMI_COLON            0x3B 
#define BUFFER_EXHAUSTED      4
#define INVALID_TIMESTAMP_VALUE  (0xFFFFFFFF)
#define SECS_TO_MS            (1000)
#define MAX_ATTRIBUTES        6
#define BREAK_NOW             7

/* token text for authentication header attributes
and this is authentication header order that needs to be sent to SGW server
..caution!!! - dont change this order */

// declare all static functions here..

void ConvertTimeStampToHttpDate(HTTP_TIME_STAMP time_stamp, UBYTE *p_HttpDate);
READSTATUS DefaultHeaderHanlder (HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS HandleHeaderSectionEndToken (HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS PARSE_Http_Response(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER* header_response);
READSTATUS ReadResponseStatusLine(HEADER_BUFFER_OBJECT *buffer,
                                       ULONG *p_response_status,
                                       HTTP_RESPONSE_HEADER* header_response);


READSTATUS ReadToken(HEADER_BUFFER_OBJECT *buffer,const TOKEN *p_tokenList,TOKEN_TYPE *p_ret_token);
READSTATUS ReadNumber(HEADER_BUFFER_OBJECT *buffer, ULONG *p_numValue);
READSTATUS SwallowUnwantedCharsInHeader(HEADER_BUFFER_OBJECT *buffer);
READSTATUS SwallowUnwantedCharsInSubHeader(HEADER_BUFFER_OBJECT *buffer);
READSTATUS ReadSubToken(HEADER_BUFFER_OBJECT *buffer,const TOKEN *p_tokenList,TOKEN_TYPE *p_ret_token);
READSTATUS ReadMaxAgeValue(HEADER_BUFFER_OBJECT *buffer, char *value);

                                       
READSTATUS ReadCacheControl(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadConxStatus(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadContentRange(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadAcceptRange(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadKeepAlive(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ConvertTimeStrToHttpDate(HEADER_BUFFER_OBJECT *buffer, HTTP_DATE *p_objModDate);
READSTATUS ConvertTimeStrToHttpDate(HEADER_BUFFER_OBJECT *buffer, HTTP_DATE *p_objModDate);
READSTATUS ReadExpireHeader(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadDateHeader(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER *header_response);
READSTATUS ReadEntityHeaders(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadContentLength(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadContentType(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadLastModified(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadNewURL(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadTransferEncoding(HEADER_BUFFER_OBJECT *buffer, HTTP_RESPONSE_HEADER * header_response);
READSTATUS ReadResponseStatusLine(HEADER_BUFFER_OBJECT *buffer,
                                       ULONG *p_response_status,
                                       HTTP_RESPONSE_HEADER* header_response);

typedef  READSTATUS(*ENTITY_HANDLER)(HEADER_BUFFER_OBJECT *header_buffer, HTTP_RESPONSE_HEADER *header_response);


#if defined(__cplusplus)
}
#endif

#endif
