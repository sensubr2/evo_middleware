#ifndef __HTTP_REQUEST__H__
#define __HTTP_REQUEST__H__

/* ANSI includes */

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
#include "http_url.h"
#include "http_header.h"

#include "SocketClass.h"
#include "http_socket.h"
#include "DnsMediator.h"

/* Intramodule includes */
#include "ipevent.h"    /* IP/HTTPC event definitions */
#include "httpctsk.h"   /* HTTPC Task data structure and externals */
#include "httpcint.h"   /* HTTPC intra task function prototypes */
#include "httpip.h"     /* HTTPC IP interface function prototypes */
#include "http_dns.h"



/*Function Prototypes*/


void GetDate(HTTP_SESSION *HttpSession, HTTP_HEADER_INPUTS *Inputs);
void GetUserAgent(HTTP_CONNECTION *htt_conn , HTTP_HEADER_INPUTS *Inputs);
STATUS FormHeaderFromScratch(HTTP_SESSION        *HttpSession,
                               HTTP_CONNECTION       *htt_conn);
STATUS FormHeader(HTTP_SESSION         *HttpSession,
                     HTTP_HEADER_INPUTS     *Inputs,
                     HTTP_CONNECTION        *htt_conn);

STATUS GetCachedData(HTTP_SESSION *HttpSession,
                    HTTP_HEADER_INPUTS  *Inputs);
STATUS GetClientProprietaryData(HTTP_SESSION *HttpSession,
                                     HTTP_HEADER_INPUTS  *Inputs);


void Add_PostPayload(HTTP_SESSION *HttpSession);
void FormFinalRequest(HTTP_SESSION *HttpSession);
void FillRequiredDataForHeaderCreation(HTTP_SESSION      *HttpSession,
                                           HTTP_CONNECTION     *htt_conn,
                                           HTTP_HEADER_INPUTS  *Inputs);


BOOLEAN IsHeaderTypeFull(HTTP_HEADER_TYPE header_type_bitmask);
BOOLEAN IsHeaderTypeStandard(HTTP_HEADER_TYPE header_type_bitmask);
BOOLEAN IsHeaderTypeClientProprietary(HTTP_HEADER_TYPE header_type_bitmask);

STATUS FormHeaderFromCache(HTTP_HEADER   *self,
                                    char          *p_cache_hdr,
                                    ULONG         size_in_cache);

STATUS CreateHttpRequest(HTTP_SESSION *HttpSession,
                              const HTTP_URL *p_url,
                              HTTP_CONNECTION *htt_conn);
STATUS FormAndSendUnAuthorizedAccessRequest(HTTP_SESSION *HttpSession);



#endif /*__HTTP_REQUEST__H__*/


