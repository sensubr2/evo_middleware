/**
 * @file	systemutil_tbx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project		$project $
 * @component		$component $
 * @interface		$filename$
 * @identifier		$id   $
 * @creation		$date $
 * @author		$author $
 * @version		$revision $
 * @modification	$author:$$date:$$modtime:$
 *
 */

/******************************************************************************/
/***************************** I N C L U D E S ********************************/
/******************************************************************************/
#include <string.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>

/* MW header files */
#include "systemutil_cmn_private.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"
#include "systemutil_tbx_net.h"
#include "systemutil_tbx.h"

E_DEF_MODULE("systemutil_tbx.c");

/******************************************************************************/
/********************************** MACROS ************************************/
/******************************************************************************/
#define SCHEME_MAX  20


/*****************************************************************************/
/*** D E C L A R A T I O N S *************************************************/
/*****************************************************************************/

/* private variables */
static uint32_t g_ref_count = 0U;

/* public variables */
bool g_su_tbx_net_initialized = false;

/* HOST_NAME_MAX == 64 */
#ifndef HOST_NAME_MAX
#define HOST_NAME_MAX 64
#endif

struct s_url
{
    char* url;                  /* Original URL */
    int  port;                  /* Port number */
    char host[HOST_NAME_MAX];   /* Extracted hostname */
    char scheme[SCHEME_MAX];    /* URL scheme == service */
    char proto[SCHEME_MAX];     /* tcp, udp ... */
};

static SYSTEM_STATUS SYSTEMUTIL_TBX_NET_P_UrlParse (struct s_url* u);

/******************************************************************************/
/*** I M P L E M E N T A T I O N **********************************************/
/******************************************************************************/

/******************************************************************************/
static  char *SYSTEMUTIL_TBX_NET_P_Search(const char *s, const char *chaine)
{
    while(*s)
    {
        if(strchr(chaine, *s))
        {
            break;
        }
        s++;
    }
    return (char*)s;
}


static SYSTEM_STATUS SYSTEMUTIL_TBX_NET_P_UrlParse (struct s_url* u)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    char* url_ptr = u->url;
    char* begin = u->url;
    char* scheme= u->scheme;
    char* hostname = u->host;
    int port = -1;
    char* pp = NULL;
    struct servent *service=NULL;
    E_ENTER("SYSTEMUTIL_TBX_NET_P_UrlParse");

    do
    {
        /* Get scheme and default port from /etc/services */
        url_ptr = (char*) strstr(begin, "://");
        if( (url_ptr == NULL ) || (url_ptr == begin ) )
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        memcpy(scheme, begin, url_ptr - begin );
        scheme[url_ptr - begin] ='\0';

        service = getservbyname(scheme, NULL);
        if(service)
        {
            port = ntohs(service->s_port);
            /*   free(service);*/
        }

        url_ptr += strlen("://");

        /*Get Hostname*/
        begin=url_ptr;
        if (*begin == '[')
        {
            ++begin;
            url_ptr = (char*) strchr (begin, ']');
            if(NULL == url_ptr)
            {
                status = SYSTEMUTIL_STATUS_FAILED;
                break;
            }

            if(NULL == (strchr (":/?#", *(url_ptr+1))))
            {
                status = SYSTEMUTIL_STATUS_FAILED;
                break;
            }
            pp = url_ptr + 1;
        }
        else
        {
            url_ptr = SYSTEMUTIL_TBX_NET_P_Search (begin, ":/?#");
            pp = url_ptr;
        }

        if(begin == url_ptr)
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        memcpy (hostname, begin, url_ptr - begin);
        hostname[url_ptr - begin] = '\0';

        /*Get port */
        begin = pp;
        if (*begin == ':')
        {
            ++begin;
            url_ptr = SYSTEMUTIL_TBX_NET_P_Search (begin, "/?#");

            if(begin == url_ptr)
            {
                status = SYSTEMUTIL_STATUS_FAILED;
                break;
            }

            port = 0;
            while(begin != url_ptr)
            {
                if(!isdigit(*begin))
                {
                    status = SYSTEMUTIL_STATUS_FAILED;
                    break;
                }

                port = 10 * port + (*begin - '0');

                if(port > 65535)
                {
                    status = SYSTEMUTIL_STATUS_FAILED;
                    break;
                }
                ++begin;
            }
        }

        if(service)
        {
            strcpy(u->proto, service->s_proto);
        }
        u->port = port;
        status = (port == -1)? SYSTEMUTIL_STATUS_FAILED : SYSTEMUTIL_STATUS_OK;
    }while(false);

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_TBX_NET_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("Init");

    if (0U == g_ref_count)
    {
        g_su_tbx_net_initialized = true;
        g_ref_count = 1U;
    }
    else
    {
        g_ref_count++;
    }

    return status;
}

SYSTEM_STATUS SYSTEMUTIL_TBX_NET_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("Term");

    if (1U == g_ref_count)
    {
        g_su_tbx_net_initialized = false;
        g_ref_count = 0U;
    }
    else
    {
        g_ref_count--;
    }

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_TBX_NET_GetAddrInfo(const uint8_t *addrStr, int family,
                                             struct sockaddr_storage *addresses,
                                             uint32_t nbAddr, uint32_t *nbAddrReturned)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    struct s_url u; /*={addrStr,-1,"","",""};*/
    int port = -1;
    char* host = NULL;
    int err;
    struct addrinfo hints, *res;
    uint32_t i = 0U;
    struct sockaddr_storage *ss = addresses;
    const struct addrinfo *ptr=NULL;
    struct sockaddr_in *sin;
    struct sockaddr_in6 *sin6;
    struct in6_addr v6_addr;
    uint32_t nbRet = 0U;
    E_ENTER("SYSTEMUTIL_TBX_NET_GetAddrInfo");

    do
    {
        if(g_ref_count <= 0U)
        {
            status = SYSTEMUTIL_STATUS_NOT_INITIALISED;
            break;
        }

        if((addrStr == NULL) || (nbAddrReturned == NULL) )
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
            break;
        }

        *nbAddrReturned = 0U;

        if(strlen((const char*)addrStr) == 0U)
        {
            status = SYSTEMUTIL_STATUS_INVALID_OBJECT;
            break;
        }

        if((family != AF_UNSPEC) && (family != AF_INET) && (family != AF_INET6))
        {
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
            break;
        }

        u.url = (char*) addrStr;
        if(strstr((const char*)addrStr,"://") != NULL )
        {
            status = SYSTEMUTIL_TBX_NET_P_UrlParse (&u);
            if(status != SYSTEMUTIL_STATUS_OK)
            {
                status = SYSTEMUTIL_STATUS_INVALID_OBJECT;
                break;
            }
            host = u.host;
            port = u.port;
        }
        else
        {
            host = (char*)addrStr;
            port = -1;
        }

        /*Get addresses */
        memset(&hints,0, sizeof hints);
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_family = AF_UNSPEC;

        /*causes getaddrinfo to fail when requesting ipv6
         * address with AF_INET and vice versa.*/
        /* hints.ai_family = family;*/

        /*flags may be used in future for AI_PASSIVE and NI_NUMERICHOST */
        /* hints.ai_flags |= flags;*/

        err = inet_pton(AF_INET, host, &v6_addr);
        if (err == 1) /* valid IPv4 text address? */
        {

            hints.ai_family = AF_INET;
            hints.ai_flags |= AI_NUMERICHOST;
        }
        else
        {
            err = inet_pton(AF_INET6, host, &v6_addr);
            if (err == 1) /* valid IPv6 text address? */
            {
                hints.ai_family = AF_INET6;
                hints.ai_flags |= AI_NUMERICHOST;
            }
        }

        err = getaddrinfo (host, NULL /*service*/, &hints, &res);
        if (err != 0 || res == NULL)
        {
            /*printf ("failed: %s.\n",  gai_strerror (err) );*/
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        if(addresses && (nbAddr>0))
        {
            memset(addresses, 0, nbAddr * sizeof(struct sockaddr_storage));
        }

        i = 0;
        nbRet = 0;
        for (ptr = res; ptr != NULL ; ptr = ptr->ai_next )
        {
            if((family != AF_UNSPEC) && (ptr->ai_family != family))
            {
                continue;
            }
            nbRet++;

            if((i < nbAddr) && addresses)
            {
                ss = &addresses[i];
                memset(ss, 0, sizeof(struct sockaddr_storage));
                memcpy(ss, ptr->ai_addr, ptr->ai_addrlen);

                switch(ss->ss_family)
                {
                    case AF_INET:
                        ss->ss_family = AF_INET;
                        sin = (struct sockaddr_in *)(void *)ss;
                        if(port > -1)
                        {
                            sin->sin_port = htons(port);
                        }
                        break;
                    case AF_INET6:
                        ss->ss_family = AF_INET6;
                        sin6 = (struct sockaddr_in6 *)(void *)ss;
                        if(port > -1)
                        {
                            sin6->sin6_port = htons(port);
                        }
                        break;
                    default:  break;
                }

                i++;
            }
        }

        *nbAddrReturned = nbRet;
        if(*nbAddrReturned == 0U)
        {
            status = SYSTEMUTIL_STATUS_OK;
        }else  if((*nbAddrReturned > nbAddr) || (!addresses) )
        {
            status = SYSTEMUTIL_STATUS_NO_SPACE;
        }

        freeaddrinfo (res);

    }while (false);

    return status;
}

