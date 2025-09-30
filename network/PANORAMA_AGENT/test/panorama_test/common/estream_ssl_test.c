/* LICENSE_CODE JUNGO */

#define OS_INCLUDE_STD
#define OS_INCLUDE_STDARG
#define OS_INCLUDE_IOCTL
#define OS_INCLUDE_SOCKET
#define OS_INCLUDE_INET
#include <os_includes.h>
#include <util/alloc.h>
#include <estream_ssl.h>
#include "estream_int.h"
#include <util/rg_memory.h>
#include <util/rg_error.h>
#include <util/rg_ssl.h>
#include <openssl/err.h>
#include <openssl/ssl3.h>
#include "rg_error_crypto.h"

typedef struct {
    u32 ip;
    u16 port;
    SSL_SESSION *session;
} session_cache_entry_t;

struct estream_ssl_info_t {
    SSL *ssl;
    SSL_CTX *ctx;
};

static session_cache_entry_t session_cache; /* 1 element session cache */

static int essl_should_read(estream_t *e)
{
    return SSL_want_read(e->ssl->priv->ssl);
}

static int essl_should_write(estream_t *e)
{
    return SSL_want_write(e->ssl->priv->ssl);
}

static int essl_accept_connect(estream_t *e)
{
    int rc, i;
    if (!e->ssl->negotiations && !e->is_accept &&
	e->flags & ESTREAM_SSL_SESSION_CACHE &&
	e->peer_ip == session_cache.ip &&
	e->peer_port == session_cache.port &&
	session_cache.session)
    {
	SSL_set_session(e->ssl->priv->ssl, session_cache.session);
    }

    e->ssl->negotiations++;

    if (e->is_accept)
	rc = SSL_accept(e->ssl->priv->ssl);
    else
	rc = SSL_connect(e->ssl->priv->ssl);
    if (BIO_sock_should_retry(rc))
    {
	errno = EWOULDBLOCK;
	return -1;
    }
    if (rc<=0)
    {
	const char *err_data = "";
	int err_data_flags = 0;
	char *buf, *ssl_err;
	int err;
	
 	err = ERR_peek_error_line_data(NULL, NULL, &err_data, &err_data_flags);
	buf = ERR_error_string(err, NULL);
	/* skip to the error description buffer, ERR_error_string always
	 * returns 5 fields. */
	for (ssl_err = buf, i = 0; i < 4; i++)
	    ssl_err = strchr(ssl_err, ':')+1;
	sprintf(e->ssl->last_error_code, "%s", ssl_err);
#ifdef SSL3_ERR_ALERT_CODE_PREFIX
	/* extract ssl3 alert number if present */
	if (err_data_flags & ERR_TXT_STRING &&
	    !strncmp(err_data, SSL3_ERR_ALERT_CODE_PREFIX,
	    strlen(SSL3_ERR_ALERT_CODE_PREFIX)))
	{
	    e->ssl->last_s3_alert = atoi(err_data +
		strlen(SSL3_ERR_ALERT_CODE_PREFIX));
	}
#endif
	rg_error_ssl(LDEBUG);
	rg_error(LDEBUG, "ssl: error connecting on fd %d", e->sock);
	estream_ssl_sessions_delete();
	errno = EFAULT;
	return -1;
    }
    /* we can check here the peer ID's certificates and info */

    rg_error(LDEBUG, "%s SSL session", SSL_session_reused(e->ssl->priv->ssl) ?
	"reused" : "new");

    if (!e->is_accept && e->flags & ESTREAM_SSL_SESSION_CACHE)
    {
	SSL_SESSION_free(session_cache.session);
    	session_cache.session = SSL_get1_session(e->ssl->priv->ssl);
	session_cache.ip = e->peer_ip;
	session_cache.port = e->peer_port;
    }

#ifdef CONFIG_RG_CABLEHOME
    /* CH TLS clients must ignore renegotiation requests */
    if (!e->is_accept &&  e->flags & ESTREAM_SSL_CH_CLIENT)
	SSL_ctrl(e->ssl->priv->ssl, SSL_CTRL_SET_NO_RENEGOTIATION, 0, 0);
#endif

    return 0;
}

static int essl_read(estream_t *e, char *buf, int len)
{
    int rc;
    if (!len)
	return 0;
    rc = SSL_read(e->ssl->priv->ssl, buf, len);
    if (rc<=0 && BIO_sock_should_retry(rc))
    {
	errno = EWOULDBLOCK;
	return -1;
    }
    if (rc<=0)
    {
	if (!rc)
	    return 0; /* normal connection closing */
	errno = EFAULT;
	return rg_error_f(LDEBUG, "fd %d error %d", e->sock, rc);
    }
    return rc;
}

static int essl_buffered_data(estream_t *e)
{
    return SSL_pending(e->ssl->priv->ssl);
}

static int essl_write(estream_t *e, char *buf, int len)
{
    int rc;
    rc = SSL_write(e->ssl->priv->ssl, buf, len);
    if (rc<=0 && BIO_sock_should_retry(rc))
    {
	errno = EWOULDBLOCK;
	return -1;
    }
    if (rc<0)
    {
	rg_error_ssl(LDEBUG);
	rg_error_f(LDEBUG, "fd %d error %d", e->sock, rc);
	errno = EFAULT;
	return rc;
    }

    return rc;
}

static void essl_close(estream_t *e)
{
    if (!e->ssl)
	return;
    if (e->ssl->priv)
    {
	if (e->ssl->priv->ssl)
	    SSL_free(e->ssl->priv->ssl);
	free(e->ssl->priv);
    }
    free(e->ssl);
    e->ssl = NULL;
}

static int essl_peer_cn_get(estream_t *e, char **cn)
{
    X509 *cert = NULL;
    X509_NAME *name;
    int len;

    /* Note that SSL_get_verify_result() returns X509_V_OK also when the peer
     * does not return a certificate; also SSL_get_peer_certificate() returns
     * peer certificate even if it was not verified. Therefore both conditions
     * need to be checked here. */
    if (SSL_get_verify_result(e->ssl->priv->ssl) != X509_V_OK ||
	!(cert = SSL_get_peer_certificate(e->ssl->priv->ssl)) ||
	!(name = X509_get_subject_name(cert)) ||
	(len = X509_NAME_get_text_by_NID(name, NID_commonName, NULL, 0)) <= 0 ||
	!cn)
    {
	goto Exit;
    }

    *cn = malloc_e(len+1);
    X509_NAME_get_text_by_NID(name, NID_commonName, *cn, len+1);

Exit:
    X509_free(cert);
    return cert ? 1 : 0;
}

int estream_ssl_open(estream_t *e, void *ssl_ctx)
{
    SSL_CTX *ctx = ssl_ctx;
    rg_ssl_type_t ssl_type = 0;

    if (!(e->ssl = zalloc_l(sizeof(estream_ssl_t))))
	return -1;
    if (!(e->ssl->priv = zalloc_l(sizeof(estream_ssl_info_t))))
	return -1;

    e->ssl->accept_connect = essl_accept_connect;
    e->ssl->read = essl_read;
    e->ssl->write = essl_write;
    e->ssl->should_read = essl_should_read;
    e->ssl->should_write = essl_should_write;
    e->ssl->buffered_data = essl_buffered_data;
    e->ssl->close = essl_close;
    e->ssl->peer_cn_get = essl_peer_cn_get;
    e->ssl->last_s3_alert = -1;

    ssl_type |= e->flags&ESTREAM_SSL_CH_CLIENT ? RG_SSL_CH_CLIENT : 0;
    ssl_type |= e->is_accept ? RG_SSL_SERVER : 0;
#if 0
    ssl_type |= e->flags&ESTREAM_SSL_VERIFY_PEER ? RG_SSL_VERIFY_PEER : 0;
    ssl_type |= e->flags&ESTREAM_SSL_VERIFY_FAIL_IF_NO_PEER_CERT ?
	RG_SSL_VERIFY_FAIL_IF_NO_PEER_CERT : 0;
    ssl_type |= e->flags&ESTREAM_SSL_VERIFY_FAIL_IF_CERT_NOT_DIRECT ?
	RG_SSL_VERIFY_FAIL_IF_CERT_NOT_DIRECT : 0;
    ssl_type |= e->flags&ESTREAM_SSL_VERIFY_CERT_TIME ?
	RG_SSL_VERIFY_CERT_TIME : 0;
#endif

    e->ssl->priv->ctx = ctx ? ctx : rg_ssl_ctx_alloc(ssl_type, -1, -1);
    if (!e->ssl->priv->ctx)
    {
	rg_error_ssl(LERR);
	return rg_error(LERR, "estream_ssl_open: failed getting SSL CTX");
    }
    e->ssl->priv->ssl = SSL_new(e->ssl->priv->ctx);
    if (!ctx)
	SSL_CTX_free(e->ssl->priv->ctx);
    if (!e->ssl->priv->ssl)
    {
	rg_error_ssl(LERR);
	return rg_error(LERR, "estream_ssl_open: failed creating SSL handle");
    }
    if (e->is_accept)
	SSL_set_accept_state(e->ssl->priv->ssl);
    else
	SSL_set_connect_state(e->ssl->priv->ssl);
    SSL_set_fd(e->ssl->priv->ssl, e->sock);
    return 0;
}

void estream_ssl_init(void)
{
    estream_ssl_open_func = estream_ssl_open;
}

void estream_ssl_uninit(void)
{
    estream_ssl_open_func = NULL;
}

void estream_ssl_sessions_delete(void)
{
    SSL_SESSION_free(session_cache.session);
    session_cache.session = NULL;
}
