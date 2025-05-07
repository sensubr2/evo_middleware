
#ifndef HTTP_URL_H
#define HTTP_URL_H
/* ANSI includes */
#include <string.h>
#include <ctype.h>

#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */
#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */

#include "httpcevt.h"   /* HTTPC events & payloads */
#include "httpc.h"
#include "coredbg.h"
#include "httphdr_stream.h"
#include "httphdr_cache.h"

/* default ports */
#ifndef TCP_DEFAULT_HTTP_PORT
#define TCP_DEFAULT_HTTP_PORT         80
#endif
#ifndef TCP_DEFAULT_HTTPS_PORT
#define TCP_DEFAULT_HTTPS_PORT        443
#endif

/* TODO: keep it here untill include path issue is resolved */
/* net path */
typedef struct
{
   NET_LOC net_loc;
   char   *uri;
} HTTP_URL;


const char *NetLoc_InitFromUrl(NET_LOC *self,const char *url,BOOLEAN isSecure);
extern void HttpUrl_Init(HTTP_URL *self,const char *src,BOOLEAN isSecure,UBYTE useProxy);
extern void HttpUrl_UnInit(HTTP_URL *self);

/*Internal functions*/

 const char *HttpUrl_GetSchema(BOOLEAN useProxy,BOOLEAN isSecure);
 void        HttpUrl_SetUri(HTTP_URL *self,const char *schema,const char *src_url, UBYTE useProxy);
 void        HttpUrl_EncodeSpaces(char *dest_url,const char *src_url);
 ULONG       HttpUrl_EstimateLength(const char *src_url);

 void NetLoc_SetDefaultPort(NET_LOC *self,BOOLEAN isSecure);
 const char *NetLoc_SetPort(NET_LOC *self,const char *p_port,BOOLEAN isSecure);
 const char *NetLoc_SetHost(NET_LOC *self,const char *domain);
 const char*NetLoc_SkipSchemaIfPresent(const char *url);


#endif


