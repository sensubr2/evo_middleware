#ifndef NETFRONT_PEER_H
#define NETFRONT_PEER_H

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
 * \file       NetFrontPeer.h
 * \brief      TBD
 *
 * \copydoc    Peer_Main
 * \addtogroup Peer_Main Peer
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


/*!
 * \typedef NetFrontDnsRequest
 *
 * \brief    Ask for DNS resolution
 */
typedef struct netfront_dns_request_{
   TDNSPeer          instance_id;
   char			     *name;
   MhwSchThreadId    thread_id;
   MhwMemHandle	   monitor;
   struct hostent    requested_addr;
   slim_int          status;
   slim_int          nb_retry;
   Card16            timer;
   Card8             resolved; 
   Card8             timeout;   
}
NetFrontDnsRequest;


/*!
 * \typedef NetFrontDns
 *
 * \brief    DNS resolution
 */
typedef struct netfront_dns_{
   /* not used 
   TDNSWakeUpCallbackProc  callback;
   slim_opaque             callback_arg;
   struct Mhw_sockaddr_in  server_addr[2];
   */
   MhwMemHandle            monitor;
   slim_int                max_retry;
   slim_int                retry_interval;
   slim_int                timeout;
   int                     type;          
   NetFrontDnsRequest**    ticket_request;
}
NetFrontDns;


/*!
 * \typedef NetFrontWavePeer
 *
 * \brief    Graphic
 */
typedef struct netfront_wave_peer_{
   
   TScreenContext index;
   
   MHWClientID    client;
   MHWDrawableID  drawable;
   MHWGContextID  context;
   MHWPixmapID    buffer;
   void*          off_screen;
   MhwRegion      dirty_region;
   MhwRegion      tmp_region;
   MhwPainter     painter;

   
   
   MHWFontID   default_font;          /*!< default font*/
   int         default_font_style;
   int         default_font_size;      
      
   
   int   drawing_method; /*!< param */
   
   
   int   depth;          /*!<  Drawable geometry */
   int   width;
   int   height;
   int   nb_bytes;

   int   x;              /*!< translation coordinates for drawing */
                         /*!< can be != 0 in lightweight mode */
   int   y;
}
NetFrontWavePeer;



/****************/
/* SSL features */
/****************/

/* internal stuff */
#define SOCKET_HTTP  0
#define SOCKET_HTTPS 1

#define SSL_ERR_NO				0
#define SSL_ERR_SET_SOCKET		-1
#define SSL_ERR_SET_CONNECTED	-2


typedef struct NetFrontSsl_
{
	Int32			fd;
    Bool			is_update_to_ssl;
    MhwSSLSocket	*aSslSocket;
	MhwSSLSession	*anSSLSession;
} NetFrontSsl;



/* public wrapping */
slim_int ssp_init(int CheckPeer, const char *CAfile);
slim_int ssp_open_proc(slim_opaque in_user_data, slim_int in_domain, slim_opaque *out_desc);
slim_int ssp_ssl_connect (slim_opaque in_user_data, slim_opaque in_desc, slim_ip_addr *in_addr, slim_int in_port);
slim_int ssp_ssl_upgrade(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_ssl_flag, slim_char *in_url_host, slim_int in_url_len, slim_int in_url_port);
slim_int ssp_ssl_read(slim_opaque in_user_data, slim_opaque in_desc,slim_byte *out_buf, slim_int in_len);
slim_int ssp_ssl_write(slim_opaque in_user_data, slim_opaque in_desc, slim_byte *in_buf, slim_int in_len);
slim_int ssp_check_keep_alive(slim_opaque in_user_data, slim_opaque in_desc);
void ssp_get_ssl_info_proc(slim_opaque in_user_data, slim_opaque in_desc, TSSLSocketInfo *out_info);
slim_int ssp_socket_check_read_write_proc(slim_opaque in_user_data, slim_opaque in_desc, slim_int in_rw);
void ssp_ssl_close(slim_opaque in_user_data, slim_opaque in_desc);
slim_int ssp_ssl_is_connected(slim_opaque in_user_data, slim_opaque in_desc);
void ssp_ssl_shutdown(slim_opaque in_user_data, slim_opaque in_desc);
slim_int ssp_ssl_do_handshake(slim_opaque in_user_data, slim_opaque in_desc);



/*******************/
/* Plugin features */
/*******************/


Int32 NetFrontXL_Init(hEZFront self);


#endif /*NETFRONT_PEER_H*/
