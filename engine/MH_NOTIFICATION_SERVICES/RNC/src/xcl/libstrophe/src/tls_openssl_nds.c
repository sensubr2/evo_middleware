/* tls_openssl.c
** strophe XMPP client library -- TLS abstraction openssl impl.
**
** Copyright (C) 2005-008 Collecta, Inc. 
**
**  This software is provided AS-IS with no warranty, either express
**  or implied.
**
**  This software is distributed under license and may not be copied,
**  modified or distributed except as expressly authorized under the
**  terms of the license contained in the file LICENSE.txt in this
**  distribution.
*/

/** @file
 *  TLS implementation with OpenSSL.
 */

#include <string.h>

#ifndef _WIN32
#include <sys/select.h>
#else
#include <winsock2.h>
#endif

#include <ssl.h>
#include <rand.h>

#include "common.h"
#include "tls.h"
#include "sock.h"

#include "err.h"
#include "rnc_utils.h"
struct _tls {
    xmpp_ctx_t *ctx;
    sock_t sock;
    SSL_CTX *ssl_ctx;
    SSL *ssl;
    int lasterror;
};

void tls_initialize(void)
{
    SSL_library_init();
    SSL_load_error_strings();
}

void tls_shutdown(void)
{
    return;
}

int tls_error(tls_t *tls)
{
    return tls->lasterror;
}

tls_t *tls_new(xmpp_ctx_t *ctx, sock_t sock)
{
    tls_t *tls = xmpp_alloc(ctx, sizeof(*tls));

    if (tls) {
        int ret = 0;
        memset(tls, 0, sizeof(*tls));

        tls->ctx = ctx;
        tls->sock = sock;
        tls->ssl_ctx = SSL_CTX_new(TLSv1_2_client_method());

#if ( 0 )
        /* This function is disabled in ssl component */
        SSL_CTX_set_client_cert_cb(tls->ssl_ctx, NULL);
#endif        
        SSL_CTX_set_mode (tls->ssl_ctx, SSL_MODE_ENABLE_PARTIAL_WRITE);

        if ( !SSL_CTX_load_verify_locations( tls->ssl_ctx, RNC_UTILS_GetCertificateFileName(), NULL ) )
        {
            xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));
            xmpp_debug(ctx, "xmpp", "SSL failed read certificate");
        }
        SSL_CTX_set_verify (tls->ssl_ctx, SSL_VERIFY_PEER, NULL);

        tls->ssl = SSL_new(tls->ssl_ctx);

        xmpp_debug(ctx, "xmpp", "SSL_set_fd");
        ret = SSL_set_fd(tls->ssl, sock);
        xmpp_debug(ctx, "xmpp", "SSL_set_fd- ret %d", ret);
        if (ret <= 0) {
            tls->lasterror = SSL_get_error(tls->ssl, ret);
            xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));
            tls_error(tls);
            tls_free(tls);
            tls = NULL;
        }
    }

    return tls;
}

void tls_free(tls_t *tls)
{
    SSL_free(tls->ssl);
    SSL_CTX_free(tls->ssl_ctx);
    xmpp_free(tls->ctx, tls);
    return;
}

int tls_set_credentials(tls_t *tls, const char *cafilename)
{
    return -1;
}

int tls_start(tls_t *tls)
{
    int ret = -1;
    int lasterror = 0;
#ifdef ENABLE_RETRY_LIMIT_FOR_SSL_CONNECT
    unsigned int retry_count = 0;
#endif
    /* Since we're non-blocking, loop the connect call until it succeeds or fails */
    while (ret == -1)
    {
        ret = SSL_connect(tls->ssl);
        lasterror = SSL_get_error(tls->ssl, ret);

        xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d ", ret, lasterror );

        /* * Wait for something to happen on the sock before looping back In this case there are only 3 valid error code that should be ignored as described in the SSL_connect function
         * * * Error - SSL_ERROR_WANT_X509_LOOKUP -- generated  for client certificate validation - NOT used now - treat as error */
#ifdef ENABLE_RETRY_LIMIT_FOR_SSL_CONNECT
         retry_count++;
#endif

        if ((ret == -1)
             &&(lasterror == SSL_ERROR_WANT_READ || lasterror == SSL_ERROR_WANT_WRITE)
#ifdef ENABLE_RETRY_LIMIT_FOR_SSL_CONNECT
             &&(retry_count++ < SSL_RETRY_COUNT)
#endif
           )
        {
            fd_set fds;
            struct timeval tv;

            tv.tv_sec = 0;
            tv.tv_usec = 1000;

            FD_ZERO(&fds); 
            FD_SET(tls->sock, &fds);

            select(tls->sock + 1, &fds, &fds, NULL, &tv);
        }
        else
        {
            break;
        }
    }

    if (ret <= 0) {
        tls->lasterror = SSL_get_error(tls->ssl, ret);
        xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));

        return 0;
    }

    return 1;

}

int tls_stop(tls_t *tls)
{
    int ret;

    ret = SSL_shutdown(tls->ssl);

    if (ret <= 0) {
    tls->lasterror = SSL_get_error(tls->ssl, ret);
        xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));
    return 0;
    }

    return 1;
}

int tls_is_recoverable(int error)
{
    return (error == SSL_ERROR_NONE || error == SSL_ERROR_WANT_READ
        || error == SSL_ERROR_WANT_WRITE
        || error == SSL_ERROR_WANT_CONNECT
        || error == SSL_ERROR_WANT_ACCEPT);
}

int tls_pending(tls_t *tls)
{
    return SSL_pending(tls->ssl);
}

int tls_read(tls_t *tls, void * const buff, const size_t len)
{
    int ret = SSL_read(tls->ssl, buff, len);

    if (ret <= 0) {
    tls->lasterror = SSL_get_error(tls->ssl, ret);
        xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));
    }

    return ret;
}

int tls_write(tls_t *tls, const void * const buff, const size_t len)
{
    int ret = SSL_write(tls->ssl, buff, len);

    if (ret <= 0) {
    tls->lasterror = SSL_get_error(tls->ssl, ret);
        xmpp_debug(tls->ctx, "xmpp", "SSL_connect- ret %d, %d, %s ", ret,  SSL_get_error(tls->ssl, ret), ERR_error_string(ERR_get_error(), NULL));
    }

    return ret;
}

int tls_clear_pending_write(tls_t *tls)
{
    return 0;
}
