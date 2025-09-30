
/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       NetFrontPeerSsl.c
 * \brief      Netfront ssl management
 *
 * \copydoc    PeerSsl
 * \addtogroup PeerSsl
 * \ingroup    Peer
 *
 * \brief      TBD
 *
 *
 *    TBD 
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/


#include "NetFrontP.h"
#include <include/MhwTypes.h>

#if 0
#include "NetFrontMulti.h"
#include "MhwNetFront.h"

#include "NetFrontKeyCode.h"
#include "nfplugin.h"

#include "MhwNetFrontEngine.h"
#include "MhwNetFrontConfig.h"

/*!
 * \name Global Variables
 * @{
 */
/*!
 *
 *           Detailed description
 *
 * \brief    Global variable   
 */

/* debug/statistic scope */
Int32 nbCreatedSockets = 0;

/*!
 *
 *           Detailed description
 *
 * \brief    Global variable   
 */
Int32 nbConnectedSockets = 0;

/*!
 *
 *           Detailed description
 *
 * \brief    Global variable   
 */
Int32 nbClosedSockets = 0;	

/*! @} *//* end of Member Group "Global Variable" */


static Int32 sslConnect(NetFrontSsl * aNetFrontSsl);
static Int32 setSocket(NetFrontSsl * aNetFrontSsl);

#endif

/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_init()
 */
/*!
 * This function aims at deciding whether checking certificates must be set or not.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]        CheckPeer 
 *                     check certificates
 * \param[in,out]    timeout 
 *                     path name leading to certificate as an embedded file within mhwa
 * 
 * \retval   SLIM_E_OK
 * 
 */
/******************************************************************************\
\******************************************************************************/
slim_int 
ssp_init(	int CheckPeer,	\
			const char *CAfile )
{
	NetFrontContext* netfront;

	NETFRONT_TRACE_ENTER("ssp_init", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

	netfront = (NetFrontContext*)s_netfront;
	netfront->netfront_config->check_certificate=CheckPeer;

	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_init::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_init", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return SLIM_E_OK;

}




/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_open_proc()
 */
/*!
 * This function aims at creating a NetFrontSsl structure used by the wrapper to manage
 * ssl internally. By default connexions are unsecured, before being upgraded to secured 
 * later on
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]   in_user_data 
 *                UNUSED
 * \param[in]    in_domain
 *              UNUSED
 * \param[out]    out_desc
 *              ssl structure used internally by the wrapper
 * \retval   SLIM_E_OK
 *				when ssl structure has been created correctly
 * \retval   SLIM_E_GENERIC
 *				when ssl structure could not be created
 */
/******************************************************************************\
\******************************************************************************/
slim_int 
ssp_open_proc(	slim_opaque in_user_data,	\
						slim_int in_domain,			\
						slim_opaque *out_desc)
{

	NetFrontSsl * phs_ssl_peer;

	NETFRONT_TRACE_ENTER("ssp_open_proc", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
    
	phs_ssl_peer = MhwMemAllocStatic(sizeof(NetFrontSsl));
    if (phs_ssl_peer == NULL)
    {
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_open_proc::		Not enough memory..."));
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_open_proc::		return SLIM_E_GENERIC"));
		NETFRONT_TRACE_EXIT("ssp_open_proc", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SLIM_E_GENERIC;
    }

	phs_ssl_peer->fd = -1;
    phs_ssl_peer->is_update_to_ssl = SOCKET_HTTP;

	*out_desc = (slim_opaque)phs_ssl_peer;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_open_proc::		return SLIM_E_OK"));
    NETFRONT_TRACE_EXIT("ssp_open_proc", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
    return SLIM_E_OK;
}




/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_connect()
 */
/*!
 * This function aims both at creating a "free" (unsecured) socket and both connecting 
 * it to the remote server via HTTPS. Either an intermediate proxy or a straight ssl server
 * will be targeted through this connexion.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              ssl structure used internally by the wrapper
 * \param[out]    in_addr
 *              IP address of the remote secured server (e.g. XX.XX.XX.XX)
 * \param[out]    in_port
 *              PORT of the remote secured server		 (e.g. 443)
 * \retval   SLIM_E_OK
 *				both socket creation and connexion performed properly
 * \retval   SLIM_E_WOULD_BLOCK
 *				socket creation performed properly but connexion achievement is postponed
 * \retval   SLIM_E_GENERIC
 *				either socket creation or connexion failed
 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_ssl_connect (slim_opaque in_user_data, \
						  slim_opaque in_desc, \
						  slim_ip_addr *in_addr, \
						  slim_int in_port) 
{
 /*   struct Mhw_sockaddr_in  nalsock_addr;
	Int32					error;

		
    NETFRONT_TRACE_ENTER("ssp_ssl_connect", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
    NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect",	\
        "entering: in_addr == %d.%d.%d.%d,								\
		in_port == %d",												\
        *((unsigned char *)&in_addr->fAddr),					\
        *(((unsigned char *)&in_addr->fAddr)+1),				\
        *(((unsigned char *)&in_addr->fAddr)+2),				\
        *(((unsigned char *)&in_addr->fAddr)+3),				\
        (unsigned short)in_port ));


	/* socket creation and settings => file descriptor * /
	error = setSocket((NetFrontSsl *)in_desc);
	if (error < 0)
	{
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect::		return SLIM_E_GENERIC"));
		NETFRONT_TRACE_EXIT("ssp_ssl_connect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SLIM_E_GENERIC;			
	}

	nalsock_addr.sin_family = MHWNAL_AF_INET;
	nalsock_addr.sin_port = Mhw_htons((unsigned short)in_port);
	memcpy( &nalsock_addr.sin_addr._s_addr, &in_addr->fAddr, 4 );

	/* socket connection * /
	error = Mhw_connect(((NetFrontSsl*)in_desc)->fd, (struct Mhw_sockaddr *)&nalsock_addr, sizeof(struct Mhw_sockaddr));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect::		after calling Mhw_connect: ((NetFrontSsl*)in_desc)->fd == %d, error == %d", ((NetFrontSsl*)in_desc)->fd, error));

	if (error == 0) 
	{
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect::		return SLIM_E_OK"));
		NETFRONT_TRACE_EXIT("ssp_ssl_connect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SLIM_E_OK; 
	} 
	else if (error == MHWNAL_EINPROGRESS) 
	{
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect::		return SLIM_E_WOULDBLOCK"));
		NETFRONT_TRACE_EXIT("ssp_ssl_connect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SLIM_E_WOULDBLOCK;
	} 
	else 
	{
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_connect::		return SLIM_E_GENERIC"));
		NETFRONT_TRACE_EXIT("ssp_ssl_connect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SLIM_E_GENERIC;
	}
	*/
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_is_connected()
 */
/*!
 * This function is requested by/from EzFront as a callback once the connexion has been
 * definitely achieved and acknowledged from/by internal ezFront core.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]     in_desc
 *              UNUSED
 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_ssl_is_connected(	slim_opaque in_user_data, \
						slim_opaque in_desc)
{
	NETFRONT_TRACE_ENTER("ssp_ssl_is_connected", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	nbConnectedSockets++;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_is_connected::		nbConnectedSockets == %d", nbConnectedSockets));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_is_connected::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_ssl_is_connected", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return SLIM_E_OK;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_upgrade()
 */
/*!
 * This function is requested by/from EzFront to swith a previous "clear" connexion
 * to a secured one.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]     in_user_data 
 *             UNUSED
 * \param[in]     in_desc
 *             ssl structure used internally by the wrapper
 * \param[in]    in_ssl_flag
 *              in charge of updating current clear connexion into a secured one
 * \param[in]    in_url_host
 *              UNUSED
 * \param[in]     in_url_len
 *             UNUSED
 * \param[in]    in_url_port
 *              UNUSED
 * \retval   SLIM_E_OK
 *				upgrade has been achieved properly
 * \retval   SLIM_E_GENERIC
 *				upgrade has failed
 */
/******************************************************************************\
\******************************************************************************/
slim_int 
ssp_ssl_upgrade(slim_opaque in_user_data,	\
				slim_opaque in_desc,		\
				slim_int in_ssl_flag,		\
				slim_char *in_url_host,		\
				slim_int in_url_len,		\
				slim_int in_url_port)
{
	Int32 err;

    NETFRONT_TRACE_ENTER("ssp_ssl_upgrade", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
    NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_upgrade",	\
        "entering: in_url_host == %s,							\
		in_url_port == %d",										\
        in_url_host,											\
        in_url_port));
    

    err = sslConnect((NetFrontSsl*) in_desc);
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_upgrade::	after calling... sslConnect => socket ((NetFrontSsl*)in_desc)->fd == %d, err == %d",  ((NetFrontSsl*)in_desc)->fd, err));

    if(err < 0)
    {
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_upgrade::		return SLIM_E_GENERIC"));
			NETFRONT_TRACE_EXIT("ssp_ssl_upgrade", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SLIM_E_GENERIC;
    }

    ((NetFrontSsl*)in_desc)->is_update_to_ssl = SOCKET_HTTPS;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_upgrade::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_ssl_upgrade", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
    return SLIM_E_OK;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_read()
 */
/*!
 * This function is requested by/from EzFront to read clear data from the socket : 
 * either un-encrypted data from the a secured socket (HTTPS) or "free" data from
 * the unsecured socket (PROXY).
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              ssl structure used internally by the wrapper
 * \param[out]    out_buf
 *              buffer filled in with clear data upraised to EzFront engine
 * \param[in]    in_len
 *              length of data to be collected
 * \retval   SLIM_E_WOULDBLOCK
 *				data are not ready to be retrieved yet 
 * \retval   >=0
 *				reading successful: number of bytes upraised from socket reception
 * \retval   SLIM_E_GENERIC
 *				reading has failed
 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_ssl_read(	slim_opaque in_user_data,	\
				slim_opaque in_desc,		\
				slim_byte *out_buf,			\
				slim_int in_len)
{
	int p;

/*	NETFRONT_TRACE_ENTER("ssp_ssl_read", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

    if (SOCKET_HTTPS == ((NetFrontSsl*)in_desc)->is_update_to_ssl)
    {
		p =	MhwSSLSocketRecv(((NetFrontSsl*)in_desc)->aSslSocket,	(Card8*)out_buf,	in_len);
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_read::	after calling...MhwSSLSocketRecv =>		p == %d bytes read from socket ((NetFrontSsl*)in_desc)->fd == %d",  p, ((NetFrontSsl*)in_desc)->fd));
    }
    else
    {
        p = Mhw_recv(((NetFrontSsl*)in_desc)->fd, (char *)out_buf, in_len, 0);
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_read::	after calling...Mhw_recv =>		p == %d bytes read from socket ((NetFrontSsl*)in_desc)->fd == %d",  p, ((NetFrontSsl*)in_desc)->fd));
    }

    if (p>=0)
    {
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_read::	return p == %d", p));
		NETFRONT_TRACE_EXIT("ssp_ssl_read", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return p;	/* return number of bytes rather than SLIM_E_OK * / 
    }
    else /*	if (p < 0) * /
	{
		if( p == MHWNAL_EWOULDBLOCK || p == MHWNAL_EAGAIN )
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_read::	return SLIM_E_WOULDBLOCK"));
			NETFRONT_TRACE_EXIT("ssp_ssl_read", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SLIM_E_WOULDBLOCK;
		}
		else /* error case * /
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_read::		return SLIM_E_GENERIC"));
			NETFRONT_TRACE_EXIT("ssp_ssl_read", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SLIM_E_GENERIC;
		}
	}*/
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_write()
 */
/*!
 * This function is requested by/from EzFront to write clear data to the socket : 
 * either to the secured socket (HTTPS) or to the unsecured socket (PROXY).
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              ssl structure used internally by the wrapper
 * \param[in]    in_buf
 *              buffer filled in with data by EzFront engine to the socket
 * \param[in]    in_len
 *              length of data to be sent
 * \retval   SLIM_E_WOULDBLOCK
 *				data are not ready to be transmitted yet 
 * \retval   >=0
 *				writing successful: number of bytes actually transmitted to the socket
 * \retval   SLIM_E_GENERIC
 *				writing has failed
 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_ssl_write(	slim_opaque in_user_data,	\
				slim_opaque in_desc,		\
				slim_byte *in_buf,			\
				slim_int in_len)
{
	Int32 p;
/*
	NETFRONT_TRACE_ENTER("ssp_ssl_write", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

    if (SOCKET_HTTPS == ((NetFrontSsl*)in_desc)->is_update_to_ssl)
    {
		p =	MhwSSLSocketSend(((NetFrontSsl*)in_desc)->aSslSocket,	(Card8*)in_buf,	in_len);
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_write::	after calling...MhwSSLSocketSend =>		p == %d bytes written onto socket ((NetFrontSsl*)in_desc)->fd == %d",  p, ((NetFrontSsl*)in_desc)->fd));
    }
    else
    {
        p = Mhw_send(((NetFrontSsl*)in_desc)->fd, (const char*)in_buf, in_len, 0);
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_write::	after calling...Mhw_send =>		p == %d bytes written onto socket ((NetFrontSsl*)in_desc)->fd == %d",  p, ((NetFrontSsl*)in_desc)->fd));
    }

    if (p>=0)
    {
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_write::	return p == %d", p));
		NETFRONT_TRACE_EXIT("ssp_ssl_write", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return p;	/* return number of bytes rather than SLIM_E_OK * / 
    }
    else /*	if (p < 0) * /
	{
		if( p == MHWNAL_EWOULDBLOCK || p == MHWNAL_EAGAIN )
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_write::	return SLIM_E_WOULDBLOCK"));
			NETFRONT_TRACE_EXIT("ssp_ssl_write", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SLIM_E_WOULDBLOCK;
		}
		else /* error case * /
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_write::		return SLIM_E_GENERIC"));
			NETFRONT_TRACE_EXIT("ssp_ssl_write", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		    return SLIM_E_GENERIC;
		}
	}*/
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_check_keep_alive()
 */
/*!
 * This function is requested by/from EzFront as a callback to let the wrapper know
 * the current connexion has not ben released.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              UNUSED
 * \param[in]    in_len
 *              length of data to be sent
 * \retval     SLIM_E_OK
 *				keep alive is running
 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_check_keep_alive(	slim_opaque in_user_data,	\
						slim_opaque in_desc)
{
	NETFRONT_TRACE_ENTER("ssp_check_keep_alive", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_check_keep_alive::	ssp_check_keep_alive called on socket ((NetFrontSsl*)in_desc)->fd == %d", ((NetFrontSsl*)in_desc)->fd));
	NETFRONT_TRACE_EXIT("ssp_check_keep_alive", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
    return SLIM_E_OK;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_shutdown()
 */
/*!
 * This function is requested by/from EzFront as a callback to shut down ssl engine.
 * Inherited from <Fusion>>, involved by openSSL. No straight mapping in MHW. SSL is
 * released later on by ssp_ssl_close.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]     in_desc
 *             UNUSED
 * \param[in]    in_len
 *              length of data to be sent
 * \return   void
 */
/******************************************************************************\
\******************************************************************************/
void
ssp_ssl_shutdown(	slim_opaque in_user_data,	\
					slim_opaque in_desc)
{
	NETFRONT_TRACE_ENTER("ssp_ssl_shutdown", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_shutdown::		nothing to be done here. This function has been let as an (empty) mapping to SSL_shutdown()"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_shutdown::		There is no counterpart API within Mhwa SSL stack matching <openssl> SSL_shutdown()"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_shutdown::		Complete destruction shall be foreseen later on, inside ssp_ssl_shutdown()"));
	NETFRONT_TRACE_EXIT("ssp_ssl_shutdown", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_close()
 */
/*!
 * This function is requested by/from EzFront to close current connexion and delete
 * its associated socket (either "clear" or "secured").
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              ssl structure used internally by the wrapper
 * \param[in]    in_len
 *              length of data to be sent
 * \return   void

 */
/******************************************************************************\
\******************************************************************************/
void 
ssp_ssl_close(slim_opaque in_user_data,		\
			  slim_opaque in_desc)
{
	Int32 errorClose;

  /*  NETFRONT_TRACE_ENTER("ssp_ssl_close", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

	/* secured sockets destruction * /
    if (SOCKET_HTTPS == ((NetFrontSsl*)in_desc)->is_update_to_ssl)
	{
		if (NULL != ((NetFrontSsl*)in_desc)->aSslSocket)
		{
			errorClose = MhwSSLSocketClose(((NetFrontSsl*)in_desc)->aSslSocket);
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... after calling MhwSSLSocketClose()"));
			if (errorClose <= 0)
			{
				NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... failure closing SSL-Socket: errorClose == %d", errorClose));
			}
			((NetFrontSsl*)in_desc)->aSslSocket = NULL;
			/* useless MhwSSLProtDeleteSession() => already done implicitly within MhwSSLSocketClose * /
			((NetFrontSsl*)in_desc)->anSSLSession = NULL;
		}
		else /* shouldn't go there : this piece of code makes sense as an additional check driven from if (SOCKET_HTTPS == ((NetFrontSsl*)in_desc)->is_update_to_ssl) * /
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... called on SSL-Socket ((NetFrontSsl*)in_desc)->aSslSocket == NULL"));
		}
	}
	
	/* unsecured sockets destruction * /
	if (((NetFrontSsl*)in_desc)->fd < 0)
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... failure because called on negative fd => socket ((NetFrontSsl*)in_desc)->fd == %d", ((NetFrontSsl*)in_desc)->fd));
	else 
	{ /* fd >= 0 * / 
		errorClose = Mhw_close(((NetFrontSsl*)in_desc)->fd);
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... after calling Mhw_close()"));
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... failure closing socket ((NetFrontSsl*)in_desc)->fd == %d, errorClose == %d", ((NetFrontSsl*)in_desc)->fd, errorClose));
		if (errorClose < 0)
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::	... failure closing free socket ((NetFrontSsl*)in_desc)->fd == %d, errorClose == %d", ((NetFrontSsl*)in_desc)->fd, errorClose));
		}		
	}

	nbConnectedSockets--; 
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::		nbConnectedSockets == %d", nbConnectedSockets));
	nbClosedSockets--;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::		nbClosedSockets == %d", nbClosedSockets));
	nbCreatedSockets--;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::		nbCreatedSockets == %d", nbCreatedSockets));
	MhwMemFreeStatic(((NetFrontSsl*)in_desc));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_close::		return;"));
	NETFRONT_TRACE_EXIT("ssp_ssl_close", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));*/
	return;
}




/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_get_ssl_info_proc()
 */
/*!
 * \brief	UNUSED
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 */
/******************************************************************************\
\******************************************************************************/
void
ssp_get_ssl_info_proc(slim_opaque in_user_data, slim_opaque in_desc, TSSLSocketInfo *out_info)
{
	NETFRONT_TRACE_ENTER("ssp_get_ssl_info_proc", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_get_ssl_info_proc::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_get_ssl_info_proc", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_socket_check_read_write_proc()
 */
/*!
 * UNUSED
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 */
/******************************************************************************\
\******************************************************************************/
slim_int 
ssp_socket_check_read_write_proc(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_rw)
{
	NETFRONT_TRACE_ENTER("ssp_socket_check_read_write_proc", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_socket_check_read_write_proc::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_socket_check_read_write_proc", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return SLIM_E_OK;
}


/******************************************************************************\
\******************************************************************************/
/*
 *  ssp_ssl_do_handshake()
 */
/*!
 * This function is requested by/from EzFront as a callback to let the wrapper know
 * handshake is expected. However: handshake is managed internally by our ssl stack
 * (MhwSsl or openSSL) and should not be activated by an external call from ezFront.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              UNUSED
 * \return   void

 */
/******************************************************************************\
\******************************************************************************/
slim_int
ssp_ssl_do_handshake(slim_opaque in_user_data, slim_opaque in_desc)
{
	NETFRONT_TRACE_ENTER("ssp_ssl_do_handshake", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("ssp_ssl_do_handshake::		return SLIM_E_OK"));
	NETFRONT_TRACE_EXIT("ssp_ssl_do_handshake", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return SLIM_E_OK;
}




/******************************************************************************\
\******************************************************************************/
/*
 *  sslConnect()
 */
/*!
 * This function is managed internally by/from the wrapper to activate SSL. 
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    in_desc
 *              UNUSED
 * \retval   0
 *		everything was properly achieved in beginning SSL
 * \retval  SSL_ERR_SET_CONNECTED
 *		something went wrong in beginning ssl 
 */
/******************************************************************************\
\******************************************************************************/
static Int32 sslConnect(NetFrontSsl * aNetFrontSsl)
{
	Int32 errorCode = 0;
	Int32 len;
	NetFrontContext* netfront;
	/*MhwSSLCipherSpec cipherList = SSL_RSA_WITH_DES_CBC_SHA; 

	NETFRONT_TRACE_ENTER("setConnected", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

	len = sizeof(errorCode);

	if (Mhw_getsockopt(aNetFrontSsl->fd, MHWNAL_SOL_SOCKET, MHWNAL_SO_ERROR, &errorCode, &len) != 0 || errorCode != 0)
	{
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		after calling ... Mhw_getsockopt:	failure =>	errorCode == %d", errorCode));
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		return SSL_ERR_SET_CONNECTED"));
		NETFRONT_TRACE_EXIT("setConnected", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SSL_ERR_SET_CONNECTED;
	}
	else
	{
		/*if (aNetFrontSsl->is_update_to_ssl == SOCKET_HTTPS)	* /
		netfront = (NetFrontContext*)s_netfront;

		errorCode=MhwSSLProtCreateSession(1, &cipherList, 0, 0x01 /* USAGE_SCOPE* /, netfront->netfront_config->check_certificate, &(aNetFrontSsl->anSSLSession));
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		after calling ... MhwSSLProtCreateSession: => errorCode == %d, aNetFrontSsl->anSSLSession == %x", errorCode, aNetFrontSsl->anSSLSession));
		
		if (errorCode != 0) 
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		after calling ... MhwSSLProtCreateSession: =>	errorCode == %d, aNetFrontSsl->fd == %d", errorCode, aNetFrontSsl->fd));
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		return SSL_ERR_SET_CONNECTED"));
			NETFRONT_TRACE_EXIT("setConnected", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SSL_ERR_SET_CONNECTED;
		}
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		aNetFrontSsl->anSSLSession == %x, aNetFrontSsl->anSSLSession"));

		errorCode=MhwSSLSocketCreate(aNetFrontSsl->anSSLSession, aNetFrontSsl->fd, &aNetFrontSsl->aSslSocket);		
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		after calling ... MhwSSLSocketCreate: => errorCode == %d, aNetFrontSsl->aSslSocket == %x", errorCode, aNetFrontSsl->aSslSocket));
		
		if (errorCode != 0) 
		{	      		
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		failure => errorCode == %d, aNetFrontSsl->fd == %d", errorCode, aNetFrontSsl->fd));
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		return SSL_ERR_SET_CONNECTED"));
			MhwSSLSocketClose(aNetFrontSsl->aSslSocket);
			NETFRONT_TRACE_EXIT("sslConnect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return SSL_ERR_SET_CONNECTED;
		}

		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("sslConnect::		return errorCode == %d", errorCode));
		NETFRONT_TRACE_EXIT("sslConnect", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return errorCode;
	}*/
}

/******************************************************************************\
\******************************************************************************/
/*
 *  setSocket()
 */
/*!
 * This function is managed internally by/from the wrapper to initialize a "clear"
 * (HTTP) link. Meaning : neutral socket creation, socket settings, remote connexion.
 *
 * \brief    This function has been collected from <<Fusion>> (which has been itself 
 * retrieved from a piece of code submitted from/by Access as an example to <<Fusion>>)
 *
 *
 * \param[in]    in_user_data 
 *              UNUSED
 * \param[in]    aNetFrontSsl
 *              ssl structure used internally by the wrapper
 * \retval  >0
 *		file descriptor : everything was properly achieved in creating clear socket
 * \retval  SSL_ERR_SET_SOCKET or <0
 *		something went wrong in creating clear socket
 */
/******************************************************************************\
\******************************************************************************/
static Int32 setSocket(NetFrontSsl * aNetFrontSsl)
{
	Int32					errorCode = 0;
/*	struct Mhw_linger		opLinger;
	Int32					bufsize = 65535;

	NETFRONT_TRACE_ENTER("setSocket", NETFRONT_TRACE_MEDIUM, ("-> ENTER"));

	opLinger.l_onoff = 1;
    opLinger.l_linger = 0;

	/* scoket creation * /
    aNetFrontSsl->fd = Mhw_socket(MHWNAL_AF_INET, MHWNAL_SOCK_STREAM, 0);
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		after calling... Mhw_socket:	aNetFrontSsl->fd == %d", aNetFrontSsl->fd));
	
	if (aNetFrontSsl->fd < 0)
	{		
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		failure on socket aNetFrontSsl->fd == %d", aNetFrontSsl->fd));
		NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		return SSL_ERR_SET_SOCKET == %d", SSL_ERR_SET_SOCKET));
		NETFRONT_TRACE_EXIT("setSocket", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
		return SSL_ERR_SET_SOCKET;
	}
	else	/* socket settings * /
	{	
		errorCode = Mhw_setsockopt(aNetFrontSsl->fd, MHWNAL_SOL_SOCKET, MHWNAL_SO_RCVBUF, &bufsize, sizeof(bufsize));
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		after calling... Mhw_setsockopt[MHWNAL_SO_RCVBUF] on socket	aNetFrontSsl->fd == %d", aNetFrontSsl->fd));
		if (errorCode < 0)
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		return errorCode == %d", errorCode));
			NETFRONT_TRACE_EXIT("setSocket", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return errorCode;
		}

		errorCode = Mhw_setsockopt(aNetFrontSsl->fd, MHWNAL_SOL_SOCKET, MHWNAL_SO_LINGER, (const char *) &opLinger, sizeof(opLinger));
        NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		after calling... Mhw_setsockopt[MHWNAL_SO_LINGER] on socket	aNetFrontSsl->fd == %d", aNetFrontSsl->fd));
		if (errorCode < 0)
		{
			NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		return errorCode == %d", errorCode));
			NETFRONT_TRACE_EXIT("setSocket", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
			return errorCode;
		}
	}

	nbCreatedSockets++;
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		nbCreatedSockets == %d", nbCreatedSockets));
	NETFRONT_TRACE(NETFRONT_TRACE_MEDIUM, ("setSocket::		return aNetFrontSsl->fd == %d", aNetFrontSsl->fd));
	NETFRONT_TRACE_EXIT("setSocket", NETFRONT_TRACE_MEDIUM, ("<- EXIT"));
	return aNetFrontSsl->fd;*/
}

/*! @} *//* end of PeerSsl */



