#ifndef HTTPCEXCLUSIVE_H
#define HTTPCEXCLUSIVE_H

#include "http_resp_export.h"
#include "http_resp_internal.h"



/* Day and Month names used in converting HTTP date strings to/from timestamps */
static const char * f_httpDayNames[ ] =
{
  "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};

static const char *f_httpMonthNames[12] =
{
  "Jan", "Feb", "Mar", "Apr", "May", "Jun",
  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

static const TOKEN f_field_name_list[] =
{
  { ACCEPT_RANGES,     "accept-ranges"    },
  { CACHE_CONTROL,     "cache-control"    },
  { CONNECTION,        "connection"       },
  { CONTENT_LENGTH,    "content-length"   },
  { CONTENT_RANGE,     "content-range"    },
  { CONTENT_TYPE,      "content-type"     },
  { DATE,              "date"             },
  { EXPIRES,           "expires"          },
  { KEEP_ALIVE,        "keep-alive"       },
  { LAST_MODIFIED,     "last-modified"    },
  { LOCATION,          "location"         },

  { SET_SERVER_COOKIE, "set-cookie"       },

  { TRANSFER_ENCODING, "transfer-encoding"},

  { WWW_AUTHENTICATE,  "www-authenticate" },

  { TOKEN_NONE,         NULL              }
};

/* token text strings for HTTP version */
static const TOKEN f_http_version_list[] =
{
  { HTTP_V1_0,      "http/1.0"       },
  { HTTP_V1_1,      "http/1.1"       },
  { TOKEN_NONE,      NULL            }
};

 
static ENTITY_HANDLER ent_handler[]=
{
    NULL,
    NULL,
    ReadCacheControl,
    ReadConxStatus,
    ReadContentLength,
    ReadContentType,
    ReadLastModified,
    ReadNewURL,
    ReadTransferEncoding,
    ReadContentRange,
    ReadAcceptRange,
    ReadExpireHeader,
    ReadDateHeader,
    ReadKeepAlive,
    ParseAuthenticateRespHeader,
    ReadCookie
};

/* date format rules */
static const DATE_FORMAT f_date_format[] =
{
  { FM_RFC1123_DATE, {WKDAY,  COMMA,SP,   DAY,SP,    MONTH,SP,    YEAR, SP, HOUR, COLON,MIN,COLON,SEC,  EMPTY}},
  { FM_RFC850_DATE , {WEEKDAY,COMMA,SP,   DAY,HYPHEN,MONTH,HYPHEN,YEAR, SP, HOUR, COLON,MIN,COLON,SEC,  EMPTY}},
  { FM_ASCTIME_DATE, {WKDAY,  SP,   MONTH,SP, DAY,   SP,   HOUR,  COLON,MIN,COLON,SEC,  SP, YEAR, EMPTY,EMPTY}}
};

/* miscellaneous token text strings */
static const TOKEN f_misc_list[] =
{
  { CHUNKED,            "chunked"           },
  { CONX_CLOSE,         "close"             },
  { CONX_KEEPALIVE,     "keep-alive"        },
  { MAX_REQUESTS,       "max"               },
  { MAX_AGE,            "max-age"           },
  { MUST_REVALIDATE,    "must-revalidate"   },
  { NO_CACHE,           "no-cache"          },
  { NO_STORE,           "no-store"          },
  { PRIVATE,            "private"           },
  { KEEPALIVE_TIME,     "timeout"           },
  { TOKEN_NONE,  NULL                       }

};

#endif

