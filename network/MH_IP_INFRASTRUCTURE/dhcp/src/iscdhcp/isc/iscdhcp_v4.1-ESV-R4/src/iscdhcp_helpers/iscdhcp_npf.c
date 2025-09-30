/* iscdhcp_npf.c

Copyright (c) NDS Limited 2012-2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include "dhcpd.h"
#include <iscdhcp_diag.h>
#include <iscdhcp_dhcp.h>
#include <nds/xnet.h>
#include <nds/xrawsock.h>

#if 0
#include <iscdhcp_xrawsock.h>
#endif

#include <errno.h>
#include <net/if.h>

#ifndef ETH_P_IP
#define ETH_P_IP        0x0800          /* Internet Protocol packet     */
#endif

struct sockaddr_pkt_custom
{
   unsigned short spkt_family;
   unsigned char spkt_device[14];
   unsigned short spkt_protocol;
};

static isc_boolean_t if_register_fd_again( struct interface_info *info );

/* Reinitializes the specified interface after an address change.   This
   is not required for packet-filter APIs. */

#ifdef USE_NPF_SEND
void if_reinitialize_send (info)
struct interface_info *info;
{
   if_deregister_send(info);
   if_register_send(info);
}
#endif

#ifdef USE_NPF_RECEIVE
void if_reinitialize_receive (info)
struct interface_info *info;
{
   if_deregister_receive(info);
   if_register_receive(info);
}
#endif

#if defined (USE_NPF_SEND) || defined (USE_NPF_RECEIVE)

#define NPF_ALIGNMENT sizeof(long)
#define NPF_WORDALIGN(x) (((x)+(NPF_ALIGNMENT-1))&~(NPF_ALIGNMENT-1))

#define ISCDHCP_NB_INSTRUCTIONS    7U

XNetInstruction iscdhcp_npf_filter [] = {

      /*The 12th byte in the ip packet should be 0x800.This identifies that this is ip protocol*/
      {XNET_OPCODE_CMP_HW_ABS_EQ , 12 , 0x0800 , 0 , 5},

      /*The 16th byte in the ip packet should be 0x45.Version =4 and Header Length: 20 bytes*/
      {XNET_OPCODE_CMP_B_ABS_EQ  , 14 , 0x45   , 0 , 4},

      /*The 23th byte in the ip packet should be 0x11.Protocol=UDP*/
      {XNET_OPCODE_CMP_B_ABS_EQ  , 23 , 0x11   , 0 , 3},

      /* Make sure it's to the right port (server port) */
      {XNET_OPCODE_CMP_HW_ABS_EQ , 34 , 0x0043 , 1 , 0},

      /* Make sure it's to the right port (server port) */
      {XNET_OPCODE_CMP_HW_ABS_EQ , 34 , 0x0044 , 0 , 1},

      /* Packet is accepted */
      {XNET_OPCODE_ACCEPT_PACKET , 0  , 0      , 0 , 0},

      /* Packet is rejected */
      {XNET_OPCODE_REJECT_PACKET , 0  , 0      , 0 , 0},
};
#endif

/* Called by get_interface_list for each interface that's discovered.
   Opens a packet filter for each interface and adds it to the select
   mask. */

#if defined (USE_NPF_SEND) || defined (USE_NPF_RECEIVE)

int if_register_npf (info)
struct interface_info *info;
{
   XNetFilterSettings iscdhcp_npf_packet_filter;
   int rawSock = -1;

   ISCDHCP_DIAG_LOG_DECLARE("if_register_npf");
   ISCDHCP_DIAG_LOG_INFO(("Really creating v4 socket for interface %s",info->name));

   /* Init the filter */
   (void)memset(&iscdhcp_npf_packet_filter,0,sizeof(XNetFilterSettings));
   iscdhcp_npf_packet_filter.numInstructions = ISCDHCP_NB_INSTRUCTIONS;
   iscdhcp_npf_packet_filter.instructions = iscdhcp_npf_filter;

   /* Create the NPF raw socket */
   if (0 > (rawSock = xnet_create_raw_socket(info->name,
               O_NONBLOCK,
               &iscdhcp_npf_packet_filter)))
   {
#if 0
      if (errno == ENOPROTOOPT || errno == EPROTONOSUPPORT ||
            errno == ESOCKTNOSUPPORT || errno == EPFNOSUPPORT ||
            errno == EAFNOSUPPORT || errno == EINVAL) {
         log_error ("socket: %m");
      }
#endif
      log_error ("Open a socket for NPF: %m");
      goto end;
   }
   if (-1 == info->index)
      info->index = if_nametoindex(info->name);

   ISCDHCP_DIAG_LOG_INFO(("Created raw socket : %d",rawSock));

   get_hw_addr(info->name,
         &info->hw_address);
end:
   return rawSock;
}
#endif /* USE_NPF_SEND || USE_NPF_RECEIVE */

static isc_boolean_t
if_register_fd_again( info )
   struct interface_info *info;
{
   isc_boolean_t l_return = ISC_TRUE;

   /* unregister the io object */
   omapi_unregister_io_object ((omapi_object_t *)info);
#ifdef USE_NPF_RECEIVE
   if_reinitialize_receive(info);
#endif /* USE_NPF_RECEIVE */
#ifdef USE_NPF_SEND
   if_reinitialize_send(info);
#endif /* USE_NPF_SEND */
#if defined (F_SETFD)
   if (0 <= info -> rfdesc)
   {
      if (fcntl (info -> rfdesc, F_SETFD, 1) < 0)
         log_error ("Can't set close-on-exec on %s: %m",
               info -> name);
      /* register the io object */
      omapi_register_io_object((omapi_object_t *)info,
            if_readsocket, 
            0, got_one, 0, 0);
   }
   else
   {
      log_error ("Socket input (%d) is not ready on %s: %m",
            info -> rfdesc, info -> name);
      l_return = ISC_FALSE;
   }
#endif
   if (0 <= info -> wfdesc)
   {
#if defined (F_SETFD)
      if (info -> rfdesc != info -> wfdesc) {
         if (fcntl (info -> wfdesc, F_SETFD, 1) < 0)
            log_error ("Can't set close-on-exec on %s: %m",
                  info -> name);
      }
#endif
   }
   else
   {
      log_error ("Socket output (%d) is not ready on %s: %m",
            info -> wfdesc, info -> name);
      l_return = ISC_FALSE;
   }
   return l_return;
}

#ifdef USE_NPF_SEND
void if_register_send (info)
struct interface_info *info;
{
   /* If we're using the npf API for sending and receiving,
      we don't need to register this interface twice. */
   if (info -> wfdesc == -1)
   {
#ifndef USE_NPF_RECEIVE
      /* Open a NPF raw socket */
      info -> wfdesc = if_register_npf (info, interface);
#else
      info -> wfdesc = info -> rfdesc;
#endif
   }
   else
   {
      log_info("Trying to create a socket without closing the previous one");
   }

   if (!quiet_interface_discovery)
      log_info ("Sending on   NPF/%s/%s%s%s",
            info -> name,
            print_hw_addr (info -> hw_address.hbuf [0],
               info -> hw_address.hlen - 1,
               &info -> hw_address.hbuf [1]),
            (info -> shared_network ? "/" : ""),
            (info -> shared_network ?
             info -> shared_network -> name : ""));
}

void if_deregister_send (info)
struct interface_info *info;
{
   /* If we're using the npf API for sending and receiving,
      we don't need to register this interface twice. */
#ifndef USE_NPF_RECEIVE
   xnet_close_raw_socket (info -> wfdesc);
#endif
   info -> wfdesc = -1;

   if (!quiet_interface_discovery)
      log_info ("Disabling output on NPF/%s/%s%s%s",
            info -> name,
            print_hw_addr (info -> hw_address.hbuf [0],
               info -> hw_address.hlen - 1,
               &info -> hw_address.hbuf [1]),
            (info -> shared_network ? "/" : ""),
            (info -> shared_network ?
             info -> shared_network -> name : ""));
}
#endif /* USE_NPF_SEND */

#if defined (USE_NPF_RECEIVE)
void if_register_receive (info)
struct interface_info *info;
{
    /* Open a NPF raw socket */
    if (info -> rfdesc == -1)
    {
       info -> rfdesc = if_register_npf (info);
    }
    else
    {
       log_info("Trying to create a socket without closing the previous one");
    }

      if (!quiet_interface_discovery)
         log_info ("Listening on NPF/%s/%s%s%s",
                   info -> name,
                   print_hw_addr (info -> hw_address.hbuf [0],
                                  info -> hw_address.hlen - 1,
                                  &info -> hw_address.hbuf [1]),
                                  (info -> shared_network ? "/" : ""),
                                  (info -> shared_network ?
                                        info -> shared_network -> name : ""));
}

void if_deregister_receive (info)
struct interface_info *info;
{
   xnet_close_raw_socket(info -> rfdesc);
   info -> rfdesc = -1;

   if (!quiet_interface_discovery)
      log_info ("Disabling input on NPF/%s/%s%s%s",
            info -> name,
            print_hw_addr (info -> hw_address.hbuf [0],
               info -> hw_address.hlen - 1,
               &info -> hw_address.hbuf [1]),
            (info -> shared_network ? "/" : ""),
            (info -> shared_network ?
             info -> shared_network -> name : ""));
}
#endif /* USE_NPF_RECEIVE */

#ifdef USE_NPF_SEND
ssize_t send_packet (interface, packet, raw, len, from, to, hto)
struct interface_info *interface;
struct packet *packet;
struct dhcp_packet *raw;
size_t len;
struct in_addr from;
struct sockaddr_in *to;
struct hardware *hto;
{
   unsigned hbufp = 0, ibufp = 0;
   double hh [16];
   double ih [1536 / sizeof (double)];
   unsigned char *buf = (unsigned char *)ih;
#if 0  /* to set to 0 when the new utilities helper with raw sock is delivered */
   struct sockaddr_pkt_custom sa;
#endif
   int result;
   int fudge;

   ISCDHCP_DIAG_LOG_DECLARE("send_packet");

   if (!strcmp (interface -> name, "fallback"))
      return send_fallback (interface, packet, raw,
            len, from, to, hto);

   /* Assemble the headers... */
   assemble_hw_header (interface, (unsigned char *)hh, &hbufp, hto);
   fudge = hbufp % 4;   /* IP header must be word-aligned. */
   memcpy (buf + fudge, (unsigned char *)hh, hbufp);

   ibufp = hbufp + fudge;
   assemble_udp_ip_header (interface,
         buf,
         &ibufp,
         from.s_addr,
         to -> sin_addr.s_addr,
         to -> sin_port,
         (unsigned char *)raw,
         len);
   (void)memcpy (buf + ibufp,
         raw,
         len);

   /*
    * If the socket is still not created and registered
    *  (for instance, the itnerface was not yet ready during the creation),
    * try to do it again. The interface could be now ready.
    */
   if (0 > interface -> wfdesc)
   {
      if (!if_register_fd_again(interface))
      {
         return -1;
      }
   }

   ISCDHCP_DIAG_LOG_INFO(("Send on fd %d",interface -> wfdesc));

#if 0
   ISCDHCP_DIAG_LOG_INFO(("Packet to be send : \n"));
   {
      int u = 0;
      unsigned char * ptr = (unsigned char *)(buf + fudge);
      int len2 = (ibufp + len - fudge);

      ISCDHCP_DIAG_LOG_INFO(("paquet len : %d",len2));

      for(u = 0; u < len2; u++)
      {
         ISCDHCP_DIAG_LOG_INFO(("%02x ",*ptr));
         ptr += sizeof(char);
      }
   }
#endif

#if 0  /* to set to 0 when the new utilities helper with raw sock is delivered */
   /* For some reason, SOCK_PACKET sockets can't be connected,
      so we have to do a sentdo every time. */
   (void)memset (&sa, 0, sizeof(struct sockaddr_pkt_custom));
   sa.spkt_family = AF_PACKET;
   (void)strncpy ((char *)sa.spkt_device,
         (const char *)interface -> ifp,
         sizeof sa.spkt_device);
   sa.spkt_protocol = htons(ETH_P_IP);

   result = sendto ((int)(interface -> wfdesc),
         (const void *)(buf + fudge),
         (size_t)(ibufp + len - fudge),
         (int)0,
         (const struct sockaddr *)&sa,
         (socklen_t)(sizeof sa));
#else
   result = send((int)(interface -> wfdesc),
         (const void *)(buf + fudge),
         (size_t)(ibufp + len - fudge),
         (int)0);
#endif
   if (result < 0)
   {
      ISCDHCP_DIAG_LOG_INFO(("errno (%d) on fd (%d)",errno,interface -> wfdesc));
      log_error ("send_packet: %m");
   }
   return result;
}
#endif /* USE_NPF_SEND */

#ifdef USE_NPF_RECEIVE
ssize_t receive_packet (interface, buf, len, from, hfrom)
   struct interface_info *interface;
   unsigned char *buf;
   size_t len;
   struct sockaddr_in *from;
   struct hardware *hfrom;
{
   int length = 0;
   int offset = 0;
   unsigned char ibuf [1536];
   unsigned bufix = 0;
   unsigned paylen;

   /*
    * If the socket is still not created and registered
    *  (for instance, the itnerface was not yet ready during the creation),
    * try to do it again. The interface could be now ready.
    */
   if (0 > interface -> rfdesc)
   {
      if (!if_register_fd_again(interface))
      {
         return -1;
      }
   }

   length = read (interface -> rfdesc, ibuf, sizeof ibuf);
   if (length <= 0)
      return length;

   bufix = 0;
   /* Decode the physical header... */
   offset = decode_hw_header (interface, ibuf, bufix, hfrom);

   /* If a physical layer checksum failed (dunno of any
      physical layer that supports this, but WTH), skip this
      packet. */
   if (offset < 0) {
      return 0;
   }

   bufix += offset;
   length -= offset;

   /* Decode the IP and UDP headers... */
   offset = decode_udp_ip_header (interface, ibuf, bufix, from,
                   (unsigned)length, &paylen);

   /* If the IP or UDP checksum was bad, skip the packet... */
   if (offset < 0)
      return 0;

   bufix += offset;
   length -= offset;

   if (length < paylen)
      log_fatal("Internal inconsistency at %s:%d.", MDL);

   /* Copy out the data in the packet... */
   memcpy(buf, &ibuf[bufix], paylen);
   return paylen;
}

int can_unicast_without_arp (ip)
struct interface_info *ip;
{
      return 1;
}

int can_receive_unicast_unconfigured (ip)
struct interface_info *ip;
{
      return 1;
}

int supports_multiple_interfaces (ip)
struct interface_info *ip;
{
      return 1;
}

void maybe_setup_fallback ()
{
   isc_result_t status;
   struct interface_info *fbi = (struct interface_info *)0;
   if (setup_fallback (&fbi, MDL)) {
      if_register_fallback (fbi);
      status = omapi_register_io_object ((omapi_object_t *)fbi,
                                         if_readsocket, 0,
                                         fallback_discard, 0, 0);
      if (status != ISC_R_SUCCESS)
         log_fatal ("Can't register I/O handle for %s: %s",
                    fbi -> name, isc_result_totext (status));
      interface_dereference (&fbi, MDL);
   }
}

void
get_hw_addr(const char *name, struct hardware *hw)
{
   iscdhcp_get_hw_addr_from_if_conf(name,
                                    hw);
}
#endif
