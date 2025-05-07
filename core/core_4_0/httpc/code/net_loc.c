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

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif


#include "httpcevt.h"   /* HTTPC events & payloads */
#include "httpc.h"
#include "coredbg.h"
#include "httphdr_stream.h"
#include "httphdr_cache.h"


#include "type.h"
#include "http_url.h"

#include <ctype.h>
#include <string.h>

void NetLoc_SetDefaultPort(NET_LOC *self,BOOLEAN isSecure)
{

    if(TRUE == isSecure)
    {
        self->secure_port = TCP_DEFAULT_HTTPS_PORT;
    }
    else
    {
        self->port = TCP_DEFAULT_HTTP_PORT;
    }
}

const char *NetLoc_SetPort(NET_LOC *self,const char *p_port,BOOLEAN isSecure)
{
    USHORT port = 0;

    while(isdigit((int)*++p_port))
    {
        port = (int)(port * 10) + (int)(*p_port - '0'); /*TODO: value overflow: what if port > 65535? */
    }

    if(TRUE == isSecure)
    {
        self->secure_port = port;
    }
    else
    {
        self->port = port;
    }
    return p_port;
}

const char *NetLoc_SetHost(NET_LOC *self,const char *url)
{

    const char *p_port = NULL;
    size_t      len    = 0;

    /*lint -e613 *//*lint -e831 */

    if('[' == *url)
    {
        ++url;
        len = strchr(url,']') - url; /* TODO: what if closing ] was not found? */
        p_port = url + len + 1;
    }
    else
    {
        for(p_port=url; ('\0'!= *p_port)&&(':' != *p_port)&&('/' != *p_port)&&('\\' != *p_port); ++p_port);
        len = (p_port - url);
        if(len > sizeof(self->host_id)) /* protection against buffer overflow */
            len = sizeof(self->host_id);
    }
    strncpy((char *)self->host_id,url,len);
    
    /*lint +e613 *//*lint +e831 */

    
    return p_port;
}

const char*NetLoc_SkipSchemaIfPresent(const char *url)
{
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int ind = 0;
    if(0 != strncasecmp_s("http",4,url,4,&ind)) return url;
#else
    if(0 != strncmp("http",url,4)) return url;
#endif
    if('s' == url[4]) return (url + 8); /* skip https:// */
    return url + 7; /* skip http:// */
}

const char *NetLoc_InitFromUrl(NET_LOC *self,const char *url,BOOLEAN isSecure)
{
    const char *p_current = NULL, *temp_loc;
    memset(self,0x00,sizeof(NET_LOC));
    p_current = NetLoc_SkipSchemaIfPresent(url);
    temp_loc = p_current;
    p_current = NetLoc_SetHost(self,p_current);
    if(':' == *p_current)
    {
        p_current = NetLoc_SetPort(self,p_current,isSecure);
    }
    else
    {
        NetLoc_SetDefaultPort(self,isSecure);
    }
    return temp_loc;
}
