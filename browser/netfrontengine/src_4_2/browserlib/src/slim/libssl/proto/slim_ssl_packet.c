/*
	slim_ssl_packet.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libssl.h>

#ifdef SLIM_CONFIG_USE_SSL

/*
	return > 0		: bytes written
	SSL_E_TCP_WRITE	: general error
	E_WOULDBLOCK	: no data available, wait for data
	E_IOSLEEP		: no data available, wait for data (can sleep)
*/
slim_int
iTSSL_SendPacket(iTSSL *self, slim_byte *in_data, slim_int in_size)
{
	slim_int nwrite;
	slim_int sock;
	TSSLClass *classe;

	sock = self->fFd;
	classe = self->fClass;

	SLIM_ASSERT(in_size > 0);
	nwrite = (*classe->fTCPWritePeer)(sock, in_data, in_size);
	if (nwrite == SLIM_E_GENERIC)
		return SLIM_SSL_E_TCP_WRITE;
	/* nwrite is written bytes or E_WOULDBLOCK/ISLEEP */
	return (nwrite == 0 ? SLIM_E_WOULDBLOCK : nwrite);
}


/*
	return > 0		: bytes read
	SSL_E_EOF		: no data (end of data)
	SSL_E_TPC_READ	: general error
	E_WOULDBLOCK	: no data available, wait for data
	E_IOSLEEP		: no data available, wait for data (can sleep)
*/
slim_int
iTSSL_RecvPacket(iTSSL *self, slim_byte *out_data, slim_int in_size)
{
	slim_int nread;
	slim_int sock;
	TSSLClass *classe;

	sock = self->fFd;
	classe = self->fClass;

	SLIM_ASSERT(in_size > 0);
	nread = (*classe->fTCPReadPeer)(sock, out_data, in_size);
	if (nread == 0)
		return SLIM_SSL_E_EOF;	/* Recv FIN. EOF */
	if (nread == SLIM_E_GENERIC)
		return SLIM_SSL_E_TCP_READ;
	/* nread is read bytes or E_WOULDBLOCK/ISLEEP */
	return nread;
}

#endif /* SLIM_CONFIG_USE_SSL */
