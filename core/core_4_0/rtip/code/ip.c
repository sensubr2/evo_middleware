/*                                                                        */
/* IP.C - IP, RARP and ARP interpreter                                    */
/*                                                                        */
/* EBS - RTIP                                                             */
/*                                                                        */
/* Copyright Peter Van Oudenaren , 1993                                   */
/* All rights reserved.                                                   */
/* This code may not be redistributed in source or linkable object form   */
/* without the consent of its author.                                     */
/*                                                                        */
/*  Module description:                                                   */
/*     This module contains code to handle the IP layer.  It includes     */
/*     code to interpret and dispatch incoming IP packets, to             */
/*     handle IP fragmentation/packet reassembly and to perform           */
/*     simple router capablilities.                                       */
/*     NOTE: fragmentation and router code inclusion is controlled by     */
/*           INCLUDE_FRAG and INCLUDE_ROUTER                              */
/*                                                                        */
/* Routines in this module                                                */
/*                                                                        */
/* tc_ip_interpret()     - Take incoming ip packets and dispatch them to  */
/*                         the appropriate handlers. (IP, UDP, ICMP)      */


#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "osport.h"  /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#include "os.h"
#include "inlines.h"


#if (INCLUDE_ROUTER)
  #define FRAG_ROUTER 0       /* tbd - DO NOT CHANGE */
                              /* router will fragment   */
#endif


/* ********************************************************************   */
/* external data                                                          */
extern int  current_free_packets;
#if (INCLUDE_ROUTER)
extern dword  ip_forwarding;
#endif

#if (INCLUDE_FRAG)
/* NOTE: fragment table is protected by arp semaphore   */
extern IP_FRAGLIST  frag_table[CFG_MAXFRAGS];

#endif /* INCLUDE_FRAG */

extern dword  ip_ttl_val;

/* ********************************************************************   */
/* local routines                                                         */
#if (INCLUDE_IPV4)
void tc_ipv4_interpret(PIFACE pi, DCU msg);
#endif
#if (INCLUDE_FRAG)
DCU ipf_check_complete(int table_entry);
#endif

#if (INCLUDE_ROUTER)
void route_pkg(PIFACE pi, DCU msg, PIPPKT pip);
void tc_send_router_frags(PIFACE pi, DCU orig_msg, PFBYTE send_ip_addr);
#endif

#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
int ip_options_format(PANYPORT port, DCU msg, int frag_off);
#endif

#if (INCLUDE_RAW)
    extern POS_LIST root_raw_lists[NUM_UDP_LISTS];   
#endif

/* ********************************************************************      */
/* INTERPRET IP PACKETS                                                      */
/* ********************************************************************      */
/* tc_ip_interpret() - interpret incoming IP packet                          */
/*                                                                           */
/* This task takes a data packet from the os specific                        */
/* queuing layer and branches to ARP/RARP handlers or processes it as        */
/* an IP packet. If the packet is IP it performs a checksum and dispatches   */
/* the packet to either the UDP, TCP or ICMP layers. The TCP layer is called */
/* using a message exchange, the others are called directly.                 */
/*                                                                           */

void tc_ip_interpret(PIFACE pi, DCU msg)                             /*__fn__*/
{
PETHER  pe;
BOOLEAN processed_output;
#if (PROCESS_ALL)
    BOOLEAN processed_dcu;
#endif
#if (TCP_WAIT_SEND)
    BOOLEAN processed_one_dcu = FALSE;
#endif


#if (DEBUG_SEND_NO_BLOCK)
    DEBUG_ERROR("ip_interpret entered", NOVAR, 0, 0);
#endif /* DEBUG_SEND_NO_BLOCK */

    /* **************************************************   */
    /* Get the interface from the packet                    */
    if (!pi || !pi->open_count)
    {
        /* This won't happen unless interface is closed   */
        INCR_SNMP(IpInHdrErrors)
        return;
    }

#if (DEBUG_SEND_NO_BLOCK)
    DEBUG_ERROR("tc_ip_interpret entered: sig cnt, xmit_done = ", DINT1, 
        pi->xmit_done, 0);
#endif

#if (PROCESS_ALL)
    processed_output = TRUE;
    processed_dcu = TRUE;
    while (processed_dcu || processed_output)
    {
        OS_IFACE_SIGNAL_CLEAR(OS_HNDL_TO_SIGNAL(IF_EX_IP), pi);
#else
    {   /* code block to account for indentation and keep lint happy */
#endif

        /* **************************************************   */
        /* Process output. 
           First check if there is anything to do before incurring subroutine
           overhead
        */
#if (INCLUDE_XMIT_QUE)
        OS_CLAIM_IFACE(pi->ctrl.index, SEND_CLAIM_IFACE)
#endif

        /* WHF 16May2000: delayed the following line until AFTER claiming iface
           as that involves waiting on a semaphore - which we mustn't do if we
           have interrupts locked. In any case, it is only intended to protect
           reading of the pi->xmit variables (I think).
        */
        OS_ENTER_CRITICAL();
    
        /* if signal was due to xmit complete or         */
        /*    signal was due to need to start a new xmit */
#if (INCLUDE_XMIT_QUE)
        if ( (pi->xmit_done && pi->ctrl.list_xmit)   ||     
             (pi->xmit_started < pi->xmit_que_depth && pi->ctrl.list_output) )      
#else
        if ( (pi->xmit_done && pi->xmit_dcu)   ||
                (!pi->xmit_dcu && pi->ctrl.list_output) )       
#endif
        {
            OS_EXIT_CRITICAL();
#if (!INCLUDE_XMIT_QUE)
            OS_CLAIM_IFACE(pi->ctrl.index, SEND_CLAIM_IFACE)
#endif

            /* process output queue (i.e. start xmits etc)   */
            processed_output = tc_process_output(pi);

#if (!INCLUDE_XMIT_QUE)
            OS_RELEASE_IFACE(pi->ctrl.index)
#endif
        }
        else
        {
            OS_EXIT_CRITICAL();
            processed_output = FALSE;
        }

#if (INCLUDE_XMIT_QUE)
        OS_RELEASE_IFACE(pi->ctrl.index)
#endif

#if (!PROCESS_ALL)
        if (processed_output)
            return;
#endif

        /* **************************************************   */
        /* PROCESS IP PACKET                                    */
        if (msg)
        {
#if (PROCESS_ALL)
            processed_dcu = TRUE;
#endif

#if (TCP_WAIT_SEND)
            processed_one_dcu = TRUE;
#endif
        }
        else
        {
#if (DEBUG_SEND_NO_BLOCK)
            DEBUG_ERROR("tc_ip_interpret: OOPPS - IP signal but no msg etc",
                NOVAR, 0, 0);
#endif

#if (PROCESS_ALL)
            processed_dcu = FALSE;
            continue;
#else
            return;
#endif
        }

#if (DEBUG_SEND_NO_BLOCK)
        DEBUG_ERROR("tc_ip_interpret: process IP msg: interpret msg,data = ", DINT2, 
            msg, DCUTODATA(msg));
#endif

        INCR_SNMP(IpInReceives)

        pe = DCUTOETHERPKT(msg);

        /* *************************************************       */
        /* host order versions of ethernet packet types    */
        switch (net2hs(pe->eth_type))
        {
        /* PROCESS ARP PACKETS   */
        case EARP:
            UPDATE_INFO(pi, rcv_arp_packets, 1)
            tc_arp_interpret(pi, msg);
            break;

        /* PROCESS RARP PACKETS   */
        case ERARP:
            UPDATE_INFO(pi, rcv_rarp_packets, 1)
            tc_arp_interpret(pi, msg);
            break;

        /* PROCESS IP PACKETS   */
#if (INCLUDE_IPV4)
        case EIP:
#if (DEBUG_SEND_NO_BLOCK)
            DEBUG_ERROR("tc_ip_interpret - IP PACKET", NOVAR, 0, 0);
#endif
            DEBUG_LOG("tc_ip_interpret - IP", LEVEL_3, NOVAR, 0, 0);
            UPDATE_INFO(pi, rcv_ip_packets, 1)
            tc_ipv4_interpret(pi, msg);
            break;
#endif              /* INCLUDE_IPV4 */

        /* PROCESS UNKNOWN PROTOCOL PACKETS (NOT RARP, BOOTP OR IP)   */
        default:
#if (INCLUDE_ICMP)
            if (check_send_icmp(msg))
            {
                tc_icmp_send(msg, ICMP_T_DEST_UNREACH, ICMP_C_PROTUR, 0);
            }
#endif
            DEBUG_LOG("tc_ip_interpret - OOPS unk packet, ether type =", LEVEL_3, EBS_INT1, pe->eth_type, 0);
            UPDATE_INFO(pi, unk_packets, 1)
            INCR_SNMP(IpInUnknownProtos)
            os_free_packet(msg);                /* Free the input message */
            break;
        }       /* switch ether type */

#if (PROCESS_ALL)
    }       /* end of while loop */
#else
    }       /* end of code block */
#endif
#if (INCLUDE_TCP && TCP_WAIT_SEND)
    /* ******                                                             */
    /* if there are no packets on the input exchange then process any     */
    /* TCP outputs, i.e. interpret will not output any TCP packets        */
    /* until all the queued input packets have been processed; this       */
    /* is done as per RFC1122 in order to cut down on the network traffic */

    if (processed_one_dcu)
    {
        tc_tcp_output();
    }
#endif
}

#if (INCLUDE_IPV4)
/* ********************************************************************   */
/* INTERPRET IPV4 PACKETS                                                 */
/* ********************************************************************   */
void tc_ipv4_interpret(PIFACE pi, DCU msg)
{
PIPPKT  pip;
PFBYTE  ipn;
int     header_len_words;
int     header_len_bytes;
#if (INCLUDE_RAW)
BOOLEAN found_raw;
#endif
#if (INCLUDE_KEEP_STATS)
BOOLEAN is_net_bc;
#endif

    /* **************************************************   */
    DEBUG_LOG("ip_interpret - INPUT PKT", LEVEL_3, NOVAR, 0, 0);
    DEBUG_LOG("PACKET = ", LEVEL_3, PKT, (PFBYTE)DCUTOETHERPKT(msg), 40);

    /* **************************************************   */
    DCUSETUPIP(msg);
    pip = DCUTOIPPKT(msg);

    /* get number of words in header; value in packet is number   */
    /* of 4 bytes words (i.e. number of dwords) but we want       */
    /* number of 2 byte words                                     */
    header_len_words = (pip->ip_verlen&0x0f) * 2;
    header_len_bytes = header_len_words * 2;

    DCUTOPACKET(msg)->ip_option_len = header_len_bytes - IP_HLEN_BYTES;

    /* setup PROTOCOL header; must be done after ip_option_len is setup   */
    DCUSETUPPROT(msg);

    /* save info from packet in DCU   */
    IP_HLEN_DCU(msg) = (byte)(IP_HLEN(pip));
    IP_LEN_DCU(msg)  = net2hs(pip->ip_len);

/*  DEBUG_ERROR("ip_len = ", DINT1, net2hs(pip->ip_len), 0);   */

    /* **************************************************               */
    /* filter the packet if it is multicast; some drivers cannot be     */
    /* set up to filter or they have a limit on the number of addresses */
    /* which can be filtered; when this limit is reached the driver     */
    /* is configured to accept all multicast packets                    */
    ipn = pip->ip_dest;
    if (IP_ISMCAST_ADDR(ipn[0]) && !is_local_mcast(pi, ipn))
    {
        DEBUG_ERROR("tc_ip_interpret: MULICAST NOT LISTENING TO: iface = ",
            EBS_INT1, pi->ctrl.index, 0);
        /* DEBUG_ERROR("PKT:", PKT, DCUTODATA(msg), DCUTOPACKET(msg)->length);   */
        DEBUG_ERROR("                 IP PROTOCOL:", EBS_INT1, pip->ip_proto, 0);
        DEBUG_ERROR("                 IP dest:", IPADDR, ipn, 0);
        DEBUG_ERROR("                 IP src :", IPADDR, pip->ip_src, 0);
        os_free_packet(msg);        /* Free the input message */
        return;
    }

    /* **************************************************   */
    /* update statistics                                    */
    UPDATE_INFO(pi, rcv_packets, 1)
    UPDATE_INFO(pi, rcv_bytes, (dword)(DCUTOPACKET(msg)->length))

#if (INCLUDE_KEEP_STATS)
    /* Check if it is a net-directed broadcast. If so use the ethernet    */
    /* broadcast address and send to the specified interface              */
    is_net_bc = is_net_broadcast(pi, ipn);

    if ( ((ipn[0] == ip_broadaddr[0]) &&           /* 0xff */
            tc_cmp4(ipn,  ip_broadaddr, 4)) ||
            IP_ISMCAST_ADDR(ipn[0]) || is_net_bc )
    {
        INCR_INFO(pi, rcv_nucast)
    }
    else
    {
        INCR_INFO(pi, rcv_ucast)
    }
#endif

    /* **************************************************          */
    /* if getting low on packets send quench for this input packet */
#if (INCLUDE_ICMP)
    if ( (current_free_packets <= CFG_PKT_QUENCH) &&
            (check_send_icmp(msg)) )
    {
        tc_icmp_send(msg, ICMP_T_SOURCE_QUENCH, 
                     ICMP_C_SOURCE_QUENCH, 0);
    }
#endif

    /* **************************************************   */
    /* Checksum calculation                                 */
    if ( (pip->ip_cksum) &&
         tc_ip_chksum((PFWORD )&pip->ip_verlen, header_len_words))
    {
        DEBUG_ERROR("PACKET = ", PKT, (PFBYTE)pip, 20);
#if (INCLUDE_ICMP)
        if (check_send_icmp(msg))
        {
            tc_icmp_send(msg, ICMP_T_PARAM_PROBLEM, 
                         ICMP_C_PTR_VALID, ICMP_P_IPCHKSUM);
        }
#endif
        UPDATE_INFO(pi, ip_cksum, 1)
        INCR_SNMP(IpInHdrErrors)
        DEBUG_ERROR("IP Checksum Error-chksum,hdr interface = ", EBS_INT2, 
            tc_ip_chksum((PFWORD)&pip->ip_verlen, pi->ctrl.index), 
            pi->ctrl.index);
        DEBUG_ERROR("                   header size, total len = ",
            EBS_INT2, header_len_words, net2hs(pip->ip_len));
        /* DEBUG_ERROR("PACKET = ", PKT, (PFBYTE)DCUTOETHERPKT(msg), 60);   */
        os_free_packet(msg);        /* Free the input message */
        return;
    }


    /* **************************************************       */
    /* check if packet destined for                             */
    /* - my IP address according to any of the interfaces       */
    /*   interface structure (TCP and UDP find ports will check */
    /*   it against ports IP address bound to)                  */
    /* - UDP limited broadcast (255.255.255.255)                */
    /* - net directed broadcast (netid.255 for class C)         */
    /* - LOOPBACK address                                       */

    /* First check if it is destined for this interface before   */
    /* Incurring overhead of calling tc_get_local_pi()           */
    if (!tc_cmp4(pi->addr.my_ip_addr, pip->ip_dest, 4))
    {
        if (!tc_get_local_pi(pip->ip_dest) &&
            !(pip->ip_proto==PROTUDP   && 
            tc_cmp4(ip_broadaddr, pip->ip_dest, IP_ALEN)) &&
            !(pip->ip_proto==PROTUDP && 
            tc_cmp4(pi->addr.my_net_bc_ip_addr, pip->ip_dest, IP_ALEN)) &&
            !(pip->ip_dest[0] == IP_LOOP_ADDR))
        {
            /* Drop/forward everything else but                       */
            /* - multicast UDP, IGMP                                  */
            /* - ip addresses with dest == 0000 if udp. (for bootp)   */
            /*   i.e. bootp is used to determine its IP address, thus */
            /*   it does not know it yet and puts a IP addr of 0 for  */
            /*   its source IP address                                */
            if ( (!(IP_ISMCAST_ADDR(pip->ip_dest[0]) && 
                    (pip->ip_proto == PROTUDP))) &&
                    (!(pip->ip_proto==PROTUDP && 
                    tc_cmp4(pi->addr.my_ip_addr, ip_nulladdr, IP_ALEN))) &&
                    (!(IP_ISMCAST_ADDR(pip->ip_dest[0]) && 
                    (pip->ip_proto == PROTIGMP))) )
            {
                /* before dropping, if we can perform simple routing   */
                /* forward the packet if possible                      */
                /* NOTE: RTIP IS NOT A "ROUTER"                        */
                /* NOTE: the code will not fall through here if the    */
                /*       msg is limited broadcast, 0xff.0xff.0xff.0xff */
                /*       (i.e. limited broadcast are not forwarded);   */
                /*       the code will fall through to here for net-   */
                /*       directed broadcasts (netid.0xff) which        */
                /*       are not for our network (i.e. net-directed    */
                /*       broadcasts for another network are            */
                /*       forwarded if possible)                        */
#if (INCLUDE_ROUTER)
                if (ip_forwarding == 1)       /* if enabled  */
                                                /* (2=disabled)   */
                    route_pkg(pi, msg, pip);  /* will free msg */
                else
                {
                    /* Not ours. drop the packet   */
                    os_free_packet(msg);

                    UPDATE_INFO(pi, ip_dropped, 1)
                    INCR_SNMP(IpInAddrErrors)
                    DEBUG_LOG("tc_ip_interpret - dropped pkt", LEVEL_3, NOVAR, 0, 0);
                }
#else
                /* Not ours. drop the packet   */
                os_free_packet(msg);

                UPDATE_INFO(pi, ip_dropped, 1)
                INCR_SNMP(IpInAddrErrors)
                DEBUG_LOG("tc_ip_interpret - dropped pkt", LEVEL_3, NOVAR, 0, 0);
#endif

                return;
            }
        }
    }

    /* **************************************************   */
#if (INCLUDE_KEEP_STATS)
    if ((header_len_bytes) > IP_HLEN_BYTES)
    {
        UPDATE_INFO(pi, ip_options, 1)
    }
#endif

    /* **************************************************        */
    /* Check if fragmented packet                                */
    /* NOTE: if more frag bit or frag offset is set must be frag */
    if (pip->ip_fragoff & hs2net(IP_HASFRAG))
    {
        UPDATE_INFO(pi, ip_fragments, 1)
        INCR_SNMP(IpReasmReqds)
#if (INCLUDE_FRAG)
        /* save fragment in fragment table    */
        msg = ipf_add(pi, msg);

        /* if all the fragments have not arrived do nothing else   */
        if (!msg)
            return;

        /* Look at the packet       */
        pip = DCUTOIPPKT(msg);
#else
        DEBUG_ERROR("IP Fragmentation not supported", NOVAR, 0, 0);
        INCR_SNMP(IpInHdrErrors)
        os_free_packet(msg);        /* Free the input message */
        return;
#endif
    }

    /* **************************************************   */
#if (INCLUDE_RAW)
    /* pass to all raw sockets                          */
    /* NOTE: RAW interpret will NOT free ms             */
    /* Only call raw_interpret if we have any listeners */
    if (root_raw_lists[ACTIVE_LIST])
        found_raw = tc_raw_interpret(pi, msg);
    else
        found_raw = FALSE;
#endif

    /* **************************************************   */
    /* Now dispatch the packet to the appropriate handler   */
    switch (pip->ip_proto)
    {
#if (INCLUDE_UDP)
        /* PROCESS UDP PACKETS   */
        case PROTUDP:
            DEBUG_LOG("tc_ip_interpret - UDP", LEVEL_3, NOVAR, 0, 0);
            INCR_SNMP(IpInDelivers)
            tc_udp_interpret(pi, msg);
            break;
#endif

#if (INCLUDE_TCP)
        /* PROCESS TCP PACKETS   */
        case PROTTCP:
            INCR_SNMP(IpInDelivers)
            tc_tcp_interpret(pi, msg);
            break;

#endif

#if (INCLUDE_ICMP)
        /* PROCESS ICMP PACKETS   */
        case PROTICMP:
            INCR_SNMP(IpInDelivers)
            tc_icmp_interpret(pi, msg);
            break;
#endif

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        /* PROCESS IGMP PACKETS   */
        case PROTIGMP:
            INCR_SNMP(IpInDelivers)
            tc_igmp_interpret(pi, msg);
            break;
#endif

        /* PROCESS UNKNOWN PROTOCOL PACKETS (not UDP, TCP or ICMP)   */
        /* NOTE: if a RAW packet matched the protocol then no        */
        /*       error occurred                                      */
        default:
#if (INCLUDE_RAW)
            if (!found_raw)
            {
#endif
#if (INCLUDE_ICMP)
                if (check_send_icmp(msg))
                {
                    tc_icmp_send(msg,ICMP_T_DEST_UNREACH,ICMP_C_PROTUR, 0);
                }
#endif
                                        
                UPDATE_INFO(pi, ip_unknown, 1)
                INCR_SNMP(IpInUnknownProtos)
                DEBUG_ERROR("ERROR(RTIP): tc_ip_interpret() - Unknown Protocol Type", NOVAR, 0, 0);
#if (INCLUDE_RAW)
            }
#endif
            os_free_packet(msg);        /* Free the input message */
            break;
    }   /* switch iptype */
}
#endif

/* ********************************************************************   */
/* IP UTILITY ROUTINES                                                    */
/* ********************************************************************   */

/* ********************************************************************   */
/* ip_alloc_packet() - allocate a packet for output                       */
/*                                                                        */
/*   Allocates a packet and does general setup for output, i.e.           */
/*     - sets up prot.ptr field in the DCU to point to the                */
/*       start of the TCP/UDP/ICMP/IGMP header                            */
/*     - sets up IP option length                                         */
/*   If port parameter is 0 then there are no IP options.                 */
/*                                                                        */
/*   Returns the DCU                                                      */

DCU ip_alloc_packet(PANYPORT port, int nbytes, int frag_off, int who)
{
DCU msg;

#if (!INCLUDE_IP_OPTIONS)
    ARGSUSED_INT(frag_off)
    ARGSUSED_PVOID(port)
#endif

    if ( (msg = os_alloc_packet(nbytes, who)) == (DCU)0 )
    {
        DEBUG_ERROR("ERROR(rtip) - get_new_out_pkt - os_alloc_packet failed", NOVAR, 0, 0);
        return((DCU)0);
    }

    DCUSETUPIP(msg);

    /* calculate and save the length of the options   */
    DCUTOPACKET(msg)->ip_option_len = 0;

#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
    /* Only call ip_options_format if there are ip_options   */
    if (port && port->ip_options)
    {
        /* set up options length and write the options in the output packet   */
        DCUTOPACKET(msg)->ip_option_len = ip_options_format(port, msg, 
                                                            frag_off);
    }
#endif
#if (INCLUDE_IGMP_V2)
    else if (who == IGMP_ALLOC)
    {
        DCUTOPACKET(msg)->ip_options |= RALERT_OPTION;
        DCUTOPACKET(msg)->ip_option_len = ip_options_format((PANYPORT)0,
                                                            msg, frag_off);
    }
#endif

    /* set up pointer to protocol header   */
    DCUSETUPPROT(msg)

    return(msg);
}

#if (INCLUDE_IPV4)
/* ********************************************************************   */
/* setup_ipv4_header() - sets up an IP header                             */
/*                                                                        */
/*   Sets up IPV4 header including the checksum based upon input          */
/*   parameters.  len is ip_len (total length of current frag which       */
/*   includes IP header, protocol header and data                         */
/*                                                                        */
/*   If ttl is non-zero, uses parameter ttl for IP header                 */
/*                                                                        */
/*   NOTE: assumes protocol, ip src, ip dest and fragment offset          */
/*         fields are already set up                                      */
/*                                                                        */
/*   Returns nothing                                                      */

void setup_ipv4_header(DCU msg, PANYPORT port, word len, word frag_off, BOOLEAN more_frag, int ttl)
{
PIPPKT pip;
int    ip_hlen;

    pip = DCUTOIPPKT(msg);

    ip_hlen = IP_HLEN_BYTES + msg->ip_option_len;

    /* set frag offset    */
    pip->ip_fragoff = hs2net((word)(frag_off >> 3)); 

    /* NOTE: UDP: the template has not been written yet   */
    if (more_frag)       /* if not last fragment */
        pip->ip_fragoff |= hs2net(IP_MOREFRAG);   /* set frag bit on all but last frag */

    /* convert header length to words   */
    pip->ip_verlen = (byte)((ip_hlen) / 4);
    pip->ip_verlen |= 0x40;     /* set to version 4 */

    pip->ip_tos = 0;            /* type of service */

    /* only set ip seq not frag   */
    if (frag_off == 0)
    {
        pip->ip_id = hs2net(ipsequence++);
    }

    /* set IP TTL; if setsockopt() was called to set a TTL value, use it   */
    /* otherwise use the default                                           */
    if (ttl > 0)
        pip->ip_ttl = (byte)ttl;
    else if ( (port && port->ip_ttl != -1) &&
         (!IP_ISMCAST_ADDR(pip->ip_dest[0])) )
        pip->ip_ttl = (byte)port->ip_ttl;
    else if ( (port && port->mcast_ip_ttl != -1) &&
          (IP_ISMCAST_ADDR(pip->ip_dest[0])) )
        pip->ip_ttl = (byte)port->mcast_ip_ttl;
    else
    {
        /* use default: if multicast (UDP only) the default is 1    */
        /* (as per RFC 1112);                                       */
        /* otherwise use value set by configuration (CFG_IP_TTL)    */
        /* NOTE: default(ip_ttl_val) can also be changed by SNMP    */
        if ( IP_ISMCAST_ADDR(pip->ip_dest[0]) || 
             (pip->ip_proto == PROTIGMP) )
            pip->ip_ttl = 1;
        else
            pip->ip_ttl = (byte)ip_ttl_val;
    }

    pip->ip_len = hs2net(len);

    /* calc ip checksum; pass in header length in terms of 16-bit words   */
    /* NOTE: ip_hlen is in terms of bytes                                 */
    pip->ip_cksum = 0;
    pip->ip_cksum = tc_ip_chksum((PFWORD)&(pip->ip_verlen), ip_hlen / 2);

    IP_LEN_DCU(msg) = len;
    IP_HLEN_DCU(msg) = (byte)ip_hlen;
}
#endif      /* INCLUDE_IPV4 */


/* ********************************************************************   */
/* check if address is net-directed broadcast address                     */
BOOLEAN is_net_broadcast(PIFACE pi, PFBYTE ipn)
{
    return (tc_cmp4(ipn, pi->addr.my_net_bc_ip_addr, 4));
}

/* ********************************************************************   */
/* tc_get_local_pi() - locate interface structure based by IP address     */
/*                                                                        */
/* This routine locates the pi interface structure for the supplied IP    */
/* address.  If it is found, the pi address is returned.  Otherwise,      */
/* the IP address is not on 'us' so we cannot ARP reply.                  */

PIFACE tc_get_local_pi(PFBYTE ip_addr)  /*__fn__*/
{
int    iface_no;
PIFACE pi;

#if (CFG_NIFACES == 1)
    iface_no = 0;;
#else
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#endif
    {
        PI_FROM_OFF(pi, iface_no)
        if ( pi && pi->open_count && (pi->addr.valid_flags & IP_ADDR_VALID) &&
             (pi->pdev->device_id != LOOP_DEVICE) )
        {
            if (tc_cmp4(ip_addr, pi->addr.my_ip_addr, 4)) 
            {
                return(pi);
            }
        }
    }
    return((PIFACE)0);
}

/* ********************************************************************   */
/* is_local_mcast() - checks if address is local multicast address        */
/*                                                                        */
/*   Returns TRUE if the address ipn is a local multicast address         */
/*   listening on.                                                        */

BOOLEAN is_local_mcast(PIFACE pi, PFBYTE ipn)
{
BOOLEAN found;
int i;

    found = FALSE;

    /* filter the multicast input packet                          */
    /* NOTE: statistics will not be updated since this could only */
    /*       occur if the driver did not filter the packet        */
    if ( IP_ISMCAST_ADDR(ipn[0]) )
    {
        for (i=0; i < pi->mcast.lenmclist; i++)
        {
            if ( tc_cmp4(&(pi->mcast.mclist_ip[i][0]), ipn, 4) )
                found = TRUE;
        }
    }
    return(found);
}

#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
/* ********************************************************************   */
/* IP OPTIONS                                                             */
/* ********************************************************************   */
/* format IP options in msg                                               */
int ip_options_format(PANYPORT port, DCU msg, int frag_off)
{
PFBYTE pb;
int    option_len;

    option_len = 0;
    pb = (PFBYTE)DCUTOIPPKT(msg)+IP_HLEN_BYTES;  /* pt to option area of outgoing */

#if (INCLUDE_IGMP_V2)
    /*process router alert option   */

    /* this must be first since port is 0 for this option and if 0 is       */
    /* used in all the other if statements the PC could reboot              */
    /* if this is true, the other options should not exist at the same time */

    if (DCUTOPACKET(msg)->ip_options & RALERT_OPTION) 
    {
        *pb = ROUTER_ALERT_OPTION;  /*set type field */
        *(pb+1) = ROUTER_ALERT_LEN;     /*set length field */
        *(pb+2) = 0;                       /*set data field */
        *(pb+3) = 0;                       /*set data field */
        pb += ROUTER_ALERT_LEN;
        option_len += ROUTER_ALERT_LEN;
    }
    else
    {
#endif

    /* process record route option   */
    if ( (port->ip_options & SO_RECORD_ROUTE_OPTION) && (frag_off == 0) )
    {
        *pb = RECORD_ROUTE_OPTION;                    /* set type field */
        *(pb+1) = (byte)(port->route_option_len + 3); /* set length field */
        *(pb+2) = 4;                                  /* set pointer field */
        tc_memset(pb+3, 0, port->route_option_len);
        pb += (port->route_option_len + 3);
        option_len += (port->route_option_len + 3);
    }

    /* process loose source route option   */
    if (port->ip_options & SO_LOOSE_ROUTE_OPTION)
    {
        *pb = LOOSE_ROUTE_OPTION;
        *(pb+1) = (byte)(port->route_option_len + 3);  /* set length field */
        *(pb+2) = 4;                                   /* set pointer field */
        tc_movebytes(pb+3, port->route_option_addresses, 
                     port->route_option_len);
        pb += (port->route_option_len + 3);
        option_len += (port->route_option_len + 3);
    }

    /* process strict source route option   */
    if (port->ip_options & SO_STRICT_ROUTE_OPTION)
    {
        *pb = STRICT_ROUTE_OPTION;
        *(pb+1) = (byte)(port->route_option_len + 3); /* set length field */
        *(pb+2) = 4;                                  /* set pointer field */
        tc_movebytes(pb+3, port->route_option_addresses, 
                     port->route_option_len);
        pb += (port->route_option_len + 3);
        option_len += (port->route_option_len + 3);
    }

    if (port->ip_options & SO_TIMESTAMP_OPTION)
    {
        *pb = TIMESTAMP_OPTION;
        *(pb+1) = (byte)(port->route_option_len + 3); /* set length field */
        *(pb+2) = 4;                                  /* set pointer field */
        tc_memset(pb+3, 0, port->route_option_len);
        pb += (port->route_option_len + 3);
        option_len += (port->route_option_len + 3);
    }

#if (INCLUDE_IGMP_V2)
    }
#endif

    /* pad with NOP to put on mod 4 boundary (tbd)   */
    while (option_len % 4)
    {
        *pb = TCP_NOP_OPTION;
        option_len += 1;
        pb += 1;
    }
    return(option_len);
}

/* calculate length of IP options which will be sent upon output   */
int calc_ip_option_len(PANYPORT port)
{
int    option_len;

    option_len = 0;

#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
    /* process record route option   */
    if (port->ip_options & SO_RECORD_ROUTE_OPTION)
    {
        option_len += (port->route_option_len + 3);
    }

    /* process loose source route option   */
    if (port->ip_options & SO_LOOSE_ROUTE_OPTION)
    {
        option_len += (port->route_option_len + 3);
    }

    /* process strict source route option   */
    if (port->ip_options & SO_STRICT_ROUTE_OPTION)
    {
        option_len += (port->route_option_len + 3);
    }

    if (port->ip_options & SO_TIMESTAMP_OPTION)
    {
        option_len += (port->route_option_len + 3);
    }

    /* pad with NOP to put on mod 4 boundary (tbd)   */
    while (option_len % 4)
    {
        option_len += 1;
    }
#endif
    return(option_len);
}

/* set up an IP option information in the port structure and calculate   */
/* the new length of IP options for the port                             */
int ip_set_option(PANYPORT port, int option_name, PFCCHAR option_value)
{
PROUTE_INFO proute;

    switch (option_name)
    {
#if (INCLUDE_IPV4 && INCLUDE_IP_OPTIONS)
        case SO_RECORD_ROUTE_OPTION:
        case SO_LOOSE_ROUTE_OPTION:
        case SO_STRICT_ROUTE_OPTION:
            /* save the route info in the port structure   */
            proute = (PROUTE_INFO)option_value;
            port->route_option_len = proute->route_len;
            port->route_option_addresses  = proute->route_addresses;
            break;
        case SO_TIMESTAMP_OPTION:  
#endif
        default:
            return(set_errno(EOPNOTSUPPORT));
    }

    /* set length of option (this might be different for fragments)   */
    port->ip_option_len = calc_ip_option_len(port);
    return(0);
}
#endif


/* ********************************************************************   */
/* Fragmentation Utilities                                                */
/* ********************************************************************   */

/* is_frag() - determines if msg fragmented                             */
/*                                                                      */
/*   Determines if msg is part of a fragmented packet, i.e. if the      */
/*   frag offset field is not zero; to be more specific the fragment    */
/*   bit must be set (this field consists of a flag and an offset which */
/*   must both be 0 on a non-fragmented packet)                         */
/*                                                                      */
/*   Returns TRUE if packet is fragmented, FALSE if it is not           */

BOOLEAN is_frag(DCU msg)    /*__fn__*/
{
PIPPKT pip;

    pip = DCUTOIPPKT(msg);

    if (pip->ip_fragoff & hs2net(IP_HASFRAG))
        return(TRUE);

    return(FALSE);
}

/* is_frag_not_first() - determines if msg fragmented and not first fragment   */
/*                                                                             */
/*   Determines if msg is part of a fragmented packet and it is not the        */
/*   first fragment, i.e. it is fragmented if the frag bit is set and it       */
/*   is not the first if the frag offset field is not zero.  This routine      */
/*   is used to determine if there is a protocol field in the header, i.e.     */
/*   if it is a fragmented packet but not the first fragment then there        */
/*   is not a protocol header.  This applies to UDP and TCP.  Raw packets      */
/*   never have a protocol header.                                             */
/*                                                                             */
/*   Returns TRUE if packet is fragmented but not first frag, FALSE if it is   */
/*   not fragmented or the first fragment in a packet                          */

BOOLEAN is_frag_not_first(DCU msg)  /*__fn__*/
{
word   fragoff;

    fragoff = net2hs(DCUTOIPPKT(msg)->ip_fragoff) & IP_HASFRAG;
    if (fragoff != 0 && ((fragoff & IP_FRAGOFF) != 0))
    {
        return(TRUE);
    }
    return(FALSE);

    
}

#if (INCLUDE_FRAG)
/* ********************************************************************   */
/* Fragmentation Table Routines (Interpret and Timer)                     */
/* ********************************************************************   */

/* ********************************************************************   */
/* ipf_add() - add fragment to fragment table, check if complete message  */
/*                                                                        */
/*    Put the incoming IP fragment msg in the fragment                    */
/*    table in the entry which contains the fragment for the same         */
/*    message or start a new entry in the table.  The chain of fragments  */
/*    for each entry are keep in order.                                   */
/*                                                                        */
/*    Returns the completed message or 0 if not all fragments for the     */
/*    message have been received or error (no free table entries)         */

DCU ipf_add(PIFACE pi, DCU msg)     /*__fn__*/
{
int     i;
int     table_entry;
word    ipf_id;
dword   ipf_src;
byte    ipf_prot;
DCU     curr_fr_msg; 
DCU     pprev;
DCU     return_msg;
word    fragoff;
word    data_len;
DCU     msg_tbl;
PIPPKT  pip;

#if (!INCLUDE_KEEP_STATS)
    ARGSUSED_PVOID(pi);
#endif

    OS_CLAIM_TABLE(IPF_ADD_TABLE_CLAIM)     /* protect the frag table  */
                                            /* list while modifying   */

    ipf_id   = DCUTOIPPKT(msg)->ip_id;
    tc_mv4((PFBYTE)&ipf_src, DCUTOIPPKT(msg)->ip_src, IP_ALEN);
    ipf_prot = DCUTOIPPKT(msg)->ip_proto;

    DCUTOPACKET(msg)->frag_next = (DCU)0;      /* Fragment list management */

    /* Get the fragment offset from the packet and store it in native form   */
    fragoff = (word) (net2hs(DCUTOIPPKT(msg)->ip_fragoff) & IP_FRAGOFF);
    fragoff <<= 3;
    DCUTOPACKET(msg)->fragoff_info = fragoff;

    /* **************************************************           */
    /* loop thru fragment table looking for an entry which contains */
    /* fragments from the same message (before it was fragmented);  */
    /* sets table_entry to match or a free entry                    */
    table_entry = -1;
    for (i = 0; i < CFG_MAXFRAGS; i++)
    {
        /* check for match                                           */
        /* NOTE: IP interpret already checked if msg intended for us */
        if ( (ipf_id   == frag_table[i].ipf_id)  && 
             (ipf_src  == frag_table[i].ipf_src) &&
             (ipf_prot == frag_table[i].ipf_prot) )
        {
            table_entry = i;
            break;
        }

        /* if first free entry, save it in case don't find a match   */
        else if (table_entry < 0 && !frag_table[i].ipf_next)
            table_entry = i;
    }

    /* **************************************************             */
    /* if did not find an entry in table, i.e. this is first fragment */
    /* of a message and the table is full, then return                */
    if (table_entry == -1)
    {
        OS_RELEASE_TABLE()  
        UPDATE_INFO(pi, ip_dropped, 1)
        DEBUG_ERROR("ERROR: rtip - ipfadd() - frag dropped cuz no room",
            NOVAR, 0, 0);
        os_free_packet(msg);        /* Free the input message */
        return((DCU)0);
    }

    /* **************************************************            */
    /* check if fragment offset exceeds limit; if so drop the packet */
    /* and free any entries in the table for that fragment           */
    pip = DCUTOIPPKT(msg);
    data_len = (word)(net2hs(pip->ip_len) - IP_HLEN(pip));

    if (((dword)fragoff + data_len) > ((ipf_prot == PROTICMP) ? CFG_MAX_FRAG_ICMP
                                                              : pi->addr.max_reasm_size))
    {
        msg_tbl = frag_table[table_entry].ipf_next;
        if (msg_tbl)
        {
            os_free_packet(msg_tbl);
            frag_table[i].ipf_next = (DCU)0;    /* mark empty */
        }
        OS_RELEASE_TABLE()  
        os_free_packet(msg);
        return((DCU)0);
    }

    /* **************************************************     */
    /* add the fragment to the linked list at the table entry */

    /* if first fragment of message, add it to the beginning of list   */
    if (!frag_table[table_entry].ipf_next)  
    {
        frag_table[table_entry].ipf_ttl = CFG_IP_FRAG_TTL; 
        frag_table[table_entry].ipf_id = ipf_id;
        frag_table[table_entry].ipf_src = ipf_src;  
        frag_table[table_entry].ipf_prot = ipf_prot;    

        frag_table[table_entry].ipf_next = msg;
    }

    /* if other fragments have previously arrived, loop thru fragment    */
    /* previously received for this message and insert the message       */
    /* in spot keeping the fragment in the correct order                 */
    else   
    {
        curr_fr_msg = frag_table[table_entry].ipf_next;

        pprev = (DCU)0;  
        while (curr_fr_msg)
        {
            /* if we are less than an element in the list, insert before;   */
            /* this is done instead of adding to end since could be out     */
            /* of order                                                     */
            if (DCUTOPACKET(msg)->fragoff_info < 
                DCUTOPACKET(curr_fr_msg)->fragoff_info)
            {
                DCUTOPACKET(msg)->frag_next = curr_fr_msg;
                if (pprev)
                    DCUTOPACKET(pprev)->frag_next = msg;
                else
                    frag_table[table_entry].ipf_next = msg;
                break;
            }
 
            /* if we are greater than an element in the list keep going;   */
            /* if there is another element in the list, get it and         */
            /* loop again                                                  */
            if (!DCUTOPACKET(curr_fr_msg)->frag_next)
            {
                /* We are at the end of the list.   */
                DCUTOPACKET(curr_fr_msg)->frag_next =  msg;
                break;
            }

            /* if we are not at the end of the list, continue   */
            pprev = curr_fr_msg;
            curr_fr_msg =   DCUTOPACKET(curr_fr_msg)->frag_next;
        }            
    }

    /* **************************************************          */
    /* check if have the complete packet; if complete return it to */
    /* IP layer and free the fragment table entry                  */
    return_msg = ipf_check_complete(table_entry);
    if (return_msg)
    {
        frag_table[table_entry].ipf_next = (DCU)0;  /* mark entry free */
        INCR_SNMP(IpReasmOKs)
    }

    OS_RELEASE_TABLE()

    return(return_msg);
}

/* ********************************************************************     */
/* ipf_check_complete() - Check if all fragments for a message have arrived */
/*                                                                          */
/*   Checks if all the fragments have arrived and calls ipf_join() to       */
/*   joins UDP/TCP/ICMP header into the first fragment if all               */
/*   the fragments of the message have been received.                       */
/*                                                                          */
/* Returns the message if there is all the fragment for the package have    */
/* arrived or 0 if there is a hole in message                               */

DCU ipf_check_complete(int table_entry)     /*__fn__*/
{
DCU curr_fr_msg;
DCU plast;
word off;
PIPPKT  pip;
 
    /* first check if all the fragments for the message have arrived;   */
    /* return 0 if there are any holes                                  */
    off = 0;
    plast = curr_fr_msg = frag_table[table_entry].ipf_next;
    while (curr_fr_msg)
    {
        plast = curr_fr_msg;

        /* If the fragment offsets are not contiguous we don't have a   */
        /* complete packet                                              */
        if (off != DCUTOPACKET(curr_fr_msg)->fragoff_info)
        {
            return((DCU)0);
        }

        /* no hole, therefore, get expected offset of next frag    */
        pip = DCUTOIPPKT(plast);
        off = (word) (DCUTOPACKET(curr_fr_msg)->fragoff_info + 
              net2hs(pip->ip_len) - IP_HLEN(pip));

        curr_fr_msg = DCUTOPACKET(curr_fr_msg)->frag_next;
    }

    if (!plast)
        return((DCU)0);

    /* If more frags is set we're not at the end   */
    if (DCUTOIPPKT(plast)->ip_fragoff & hs2net(IP_MOREFRAG))
        return((DCU)0);

    /* **************************************************             */
    /* If we are here all the fragments for the message have arrived, */
    /* return the entry                                               */
    return(ipf_join(table_entry));
}

/* ********************************************************************    */
/* ipf_join() - Join packets until get UDP/TCP/ICMP header in 1st pkt      */
/*                                                                         */
/* Joins the fragments of entry table_entry in the fragment table          */
/* together into one message to the point where the UDP/TCP/ICMP           */
/* header are in the first packet.                                         */
/*                                                                         */
/* Returns the fragmented message consisting of the header joined together */

DCU ipf_join(int table_entry)     /*__fn__*/
{
DCU    plast;
PFBYTE p_data_to;
PFBYTE p_data_from;
word   nxt_dlen;
word   total_dlen;
word   head_ip_len;
word   curr_ip_len;
word   dlen_to_copy;
PIPPKT head_pip;
PIPPKT pip_nxt;
DCU    head_msg;
DCU    msg_nxt;
 
    /* join at least the UDP/ICMP/TCP header into the first pkt   */
    /* NOTE: there always is enough room in the first packet for  */
    /*       the UDP/TCP/ICMP header                              */
    head_msg = frag_table[table_entry].ipf_next;

    head_pip = DCUTOIPPKT(head_msg);
    head_ip_len = net2hs(head_pip->ip_len);
    total_dlen = (word) (head_ip_len - IP_HLEN(head_pip));
    p_data_to = DCUTODATA(head_msg) + ETH_HLEN_BYTES + head_ip_len;

    msg_nxt = DCUTOPACKET(head_msg)->frag_next;

    /* NOTE: the TCP and ICMP header lengths are the same and both are   */
    /*       larger than the UDP header length so join the larger amount */
    /* NOTE: dlen refers to DATA and header                              */
    while ( msg_nxt && (total_dlen < TCP_HLEN_BYTES) )
    {
        pip_nxt = DCUTOIPPKT(msg_nxt);
        curr_ip_len = net2hs(pip_nxt->ip_len);
        nxt_dlen = (word) (curr_ip_len - IP_HLEN(pip_nxt));

        /* determine amount of data to copy   */
        dlen_to_copy = nxt_dlen;
        if (total_dlen + ETH_HLEN_BYTES + nxt_dlen > CFG_ETHERSIZE)
            dlen_to_copy = (word) (CFG_ETHERSIZE - head_ip_len - ETH_HLEN_BYTES);

        /* copy data from start of next DCU to end of head DCU   */
        p_data_from = DCUTODATA(msg_nxt) + ETH_HLEN_BYTES + IP_HLEN(pip_nxt);
        tc_movebytes(p_data_to, p_data_from, dlen_to_copy);

        p_data_to += dlen_to_copy;
        total_dlen = (word)(total_dlen + dlen_to_copy);
        head_ip_len = (word)(head_ip_len + dlen_to_copy);
        curr_ip_len = (word)(curr_ip_len - dlen_to_copy);

        /* set up for next fragment   */
        plast = msg_nxt;
        msg_nxt = DCUTOPACKET(msg_nxt)->frag_next;

        /* if packet exhausted, free it                                   */
        /* NOTE: always freeing the second packet in the list             */
        /* NOTE: the udp_len never changes                                */
        /* NOTE: the ip_len of the head packet is adjusted after the loop */
        if (dlen_to_copy >= nxt_dlen)
        {
            DCUTOPACKET(plast)->frag_next = (DCU)0;
            os_free_packet(plast);    
            DCUTOPACKET(head_msg)->frag_next = msg_nxt;  
        }
        /* packet not exhausted so slide the data to the   */
        /* beginning of packet and adjust the IP len       */
        else
        {
            tc_movebytes(p_data_from, p_data_from+dlen_to_copy, 
                nxt_dlen-dlen_to_copy);
            pip_nxt->ip_len = hs2net(curr_ip_len);
        }

    } 

    DCUTOIPPKT(head_msg)->ip_len = hs2net(head_ip_len);

    return(head_msg);
}

/* ********************************************************************   */
/* ipf_timer() - performs maintance of the fragment table                 */
/*                                                                        */
/*    Called once per second to discard any messages in the fragment      */
/*    table which have expired                                            */
/*                                                                        */
/*    Returns nothing                                                     */

void ipf_timer(void)   /*__fn__*/
{
int i;
DCU msg;

    OS_CLAIM_TABLE(IPF_TIMER1_TABLE_CLAIM)

    for (i=0; i < CFG_MAXFRAGS; i++)
    {
        /* if entry is empty   */
        if (!frag_table[i].ipf_next)
            continue;

        /* decrement time-to-live and check for timeout   */
        frag_table[i].ipf_ttl--;
        if (frag_table[i].ipf_ttl <= 0)
        {
            /* timeout   */
            msg = frag_table[i].ipf_next;

            OS_RELEASE_TABLE()  /* release for icmp send */

            /* send an ICMP message; will only send if the first fragment   */
            /* has been received (RFC1122 - 3.2.2)                          */
            /* i.e. the offset of the first frag must be 0                  */
            tc_icmp_send(msg, ICMP_T_TIME_EXCEEDED, ICMP_C_TEXP_FRAG, 0);

            OS_CLAIM_TABLE(IPF_TIMER2_TABLE_CLAIM)

            /* free the entry   */
            os_free_packet(msg);
            frag_table[i].ipf_next = (DCU)0;    /* mark empty */
            INCR_SNMP(IpReasmFails)
        }
    }

    OS_RELEASE_TABLE()
}


/* ********************************************************************   */
/* Various Fragmentation Routines                                         */
/* ********************************************************************   */

#if (INCLUDE_UDP || INCLUDE_RAW)
/* ********************************************************************   */
/* ipf_extract_data() - extract UDP data from fragmented message          */
/*                                                                        */
/*    Copies data from UDP fragmented packet into buffer.  Copies at      */
/*    most buflen bytes.                                                  */
/*    prototcol_hlen is the size of the protocol header (possibly         */
/*    a UDP header).  Only the first fragment has a protocol header.      */
/*                                                                        */
/*    Returns number of bytes written to buffer.                          */
/*                                                                        */

int ipf_extract_data(DCU msg, PFBYTE buffer, int buflen, int protocol_hlen,
                     BOOLEAN save_ip_hdr)   /*__fn__*/
{
int tot_len;
int ip_hlen;
int dlen;
PIPPKT pip;
PFBYTE pdata;

    tot_len = 0;

    while (msg && buflen)
    {
        pip = DCUTOIPPKT(msg);

        if ( save_ip_hdr && (tot_len == 0) )
            ip_hlen = 0;
        else
            ip_hlen = (word)IP_HLEN(pip);       
        dlen = net2hs(pip->ip_len) - ip_hlen - protocol_hlen;  

        /* if will overflow buffer, limit it   */
        if (dlen > buflen)
            dlen = buflen;

        /* copy the data from curr frag to the buffer   */
        pdata = DCUTODATA(msg) + ip_hlen + ETH_HLEN_BYTES + protocol_hlen;
        tc_movebytes(buffer+tot_len, pdata, dlen);

        tot_len += dlen;
        buflen -= dlen;
        protocol_hlen = 0;  /* only the first frag has a prototol (UDP) header */
        msg = DCUTOPACKET(msg)->frag_next;
    }

    return(tot_len);
}
#endif

#if (INCLUDE_UDP || INCLUDE_RAW || INCLUDE_PING || INCLUDE_ROUTER)
/* ********************************************************************      */
/* ipf_create_pkt() - create fragmented UDP/ICMP packet                      */
/*                                                                           */
/*   Creates a fragmented UDP/ICMP packet (i.e. linked DCUs) with frag info  */
/*   and len filled in the IP header but without the data filled in.         */
/*   msg is the first fragment which contains the ETHERNET, IP and protocol  */
/*   headers but no data.                                                    */
/*                                                                           */
/*   NOTE: if port is 0 there are no IP options                              */
/*                                                                           */
/*   Returns the fragmented UDP/ICMP packet or if an error is detected       */
/*   returns 0 and frees msg                                                 */
/*                                                                           */

DCU ipf_create_pkt(PIFACE pi, PANYPORT port, DCU msg, int buflen, int protocol_hlen)   /*__fn__*/
{
DCU       head_msg;
PETHER    penew;
PIPPKT    pipnew;
word      maxdlen;      /* amt of data (including UDP header) to send in each frag  */
word      frag_offset;   
word      curr_dlen;    /* amount of data (not including UDP header) to send */
                        /* in current frag   */
word      curr_hlen;
DCU       pprev;
int       phlen;

    /* NOTE: UDP and ICMP header are 8 and 5 bytes repectively, therefore,   */
    /*       the header will always fit in the first fragment                */

    /* get data length for each fragment packet (does not include IP header)   */
    /* NOTE: must be multiple of 8 octects                                     */
    /* NOTE: packet is ICMP or UDP only (not TCP which uses port->sendsize)    */
    pipnew = DCUTOIPPKT(msg);
    maxdlen = (word) ((pi->addr.mtu - IP_HLEN(pipnew)) & ~7); 

    /* get frag offset of origional msg; for msg created by local machine   */
    /* this will always be 0; for msgs which ROUTER code is forwarding      */
    /* it might not be 0                                                    */
    frag_offset = (word)(net2hs(pipnew->ip_fragoff) & IP_FRAGOFF);
    frag_offset <<= 3;

    /* all but last frag   */
    head_msg = (DCU)0;
    pprev = (DCU)0;

    phlen = 0;

    while (buflen > 0)
    {
        /* get lengths (IP header, protocol headers, data)   */
        curr_dlen = maxdlen;
        curr_hlen = 0;
        if (!head_msg)       /* if first packet */
        {
            /* first frag has protcol header   */
            curr_dlen = (word)((curr_dlen - protocol_hlen) & ~7);
            curr_hlen = (word)protocol_hlen;
        }

        /* on last loop only send what is left     */
        if ((word)buflen < curr_dlen)
            curr_dlen = (word)buflen;

        /* if not first pkt, get new fragment and link it in   */
        if (head_msg)
        {
            /* alloc packet and set up IP options   */
            msg = ip_alloc_packet(port, CFG_ETHERSIZE, 
                                  frag_offset+protocol_hlen, FRAG_ALLOC);
            if (!msg)
            {
                os_free_packet(head_msg);
                set_errno(ENOPKTS);
                return((DCU)0);
            }

            penew  = DCUTOETHERPKT(msg);

            /* copy ETHERNET header from first msg   */
            tc_movebytes((PFBYTE)penew, DCUTODATA(head_msg), 
                         ETH_HLEN_BYTES);

#if (INCLUDE_IPV4)
            pipnew = DCUTOIPPKT(msg);

            /* copy IP header from first msg   */
            tc_movebytes((PFBYTE)pipnew, DCUTOIPPKT(head_msg), 
                         IP_HLEN_BYTES);
#endif
            DCUTOPACKET(pprev)->frag_next = msg;
        }
        else        /* first frag */
        {
            head_msg = msg;
        }

        /* set up selected entries in IP header                        */
        /* NOTE: UDP: the template has not been written yet            */
        /* NOTE: even if first msg, curr_dlen might have been modified */
        setup_ipv4_header(msg, (PANYPORT)port, 
                          /* ip_len   */
                          (word)(curr_dlen + curr_hlen +
                                 IP_HLEN_BYTES + 
                                 DCUTOPACKET(msg)->ip_option_len),  
                          /* frag_off     */
                          (word)(frag_offset+phlen),
                          curr_dlen < (word)buflen ? TRUE : FALSE,
                          0);

        /* done by os_alloc but just to be sure do it again   */
        DCUTOPACKET(msg)->frag_next = (DCU)0;

        /* get ready for next loop   */
        pprev = msg;
        buflen = buflen - curr_dlen;
        frag_offset = (word)(frag_offset + curr_dlen);
        phlen = protocol_hlen;

        INCR_SNMP(IpFragCreates)
    }
    INCR_SNMP(IpFragOKs)
    return(head_msg);
}
#endif

#if (INCLUDE_UDP || INCLUDE_RAW || INCLUDE_ROUTER || INCLUDE_PING)
/* ********************************************************************   */
/* ipf_fill_pkt() - fill in data in fragmented packet                     */
/*                                                                        */
/*   Fills data in a fragmented packet (i.e. linked DCUs).  Also          */
/*   sets up the len.  Used to create fragmented UDP packets and by the   */
/*   router to fragment a packet it is forwarding.                        */
/*                                                                        */
/*   msg is the fragmented packet.                                        */
/*   buffer is data portion of packet.                                    */
/*                                                                        */
/*   Returns the fragmented packet or 0 upon error                        */
/*                                                                        */

DCU ipf_fill_pkt(PIFACE pi, DCU msg, PFBYTE buffer, int buflen, int protocol_hlen) /*__fn__*/
{
DCU     head_msg;
PIPPKT  pipnew;
word    maxdlen;        /* amt of data (include any header) to send in each frag  */
word    buf_offset;   
word    curr_dlen;      /* amount of data (not including any header) to send */
                        /* in current frag   */
word    ip_hlen;
PFBYTE  pdata;
#if (INCLUDE_PING)
word    off;
#endif

    /* NOTE: UDP and ICMP header are 8 and 5 bytes repectively, therefore,   */
    /*       the header will always fit in the first fragment                */

    /* get data length for each fragment packet (does not include IP header)   */
    /* NOTE: must be multiple of 8 octects                                     */
    /* NOTE: packet is ICMP or UDP only (not TCP which uses port->sendsize)    */
    /* NOTE: leaves room for options - tbd maybe pass in options?              */
    pipnew = DCUTOIPPKT(msg);
    maxdlen = (word)((pi->addr.mtu - IP_HLEN(pipnew)) & ~7); 

    buf_offset = 0;

    /* all but last frag   */
    head_msg = (DCU)0;
    while (buflen > 0)
    {
        /* if not first pkt, get new fragment and link it in   */
        if (head_msg)
        {
            msg = DCUTOPACKET(msg)->frag_next;
            if (!msg)   /* if run out of DCUs; should never happen unless */
                        /* there is a bug in ipf_create_pkt()   */
            {
                os_free_packet(head_msg);
                return((DCU)0);     /* tbd: what errno?? */
            }
        }
        else        /* first frag */
            head_msg = msg;
        
        /* get pointer to where to copy the data; the first packet needs   */
        /* room for the header (UDP header if there is one)                */
        pipnew = DCUTOIPPKT(msg);
        ip_hlen = (word)IP_HLEN(pipnew);        

        pdata = (PFBYTE)pipnew + ip_hlen;

        curr_dlen = maxdlen;
        if (msg == head_msg)       /* if first packet */
        {
            pdata += protocol_hlen;
            curr_dlen = (word)(curr_dlen - protocol_hlen);
        }

        /* on last loop only send what is left     */
        if ((word)buflen < curr_dlen)
            curr_dlen = (word)buflen;

        if (buffer)
        {
            /* UDP or RAW                                              */
            /* copy the data bytes into the packet that we are sending */
            tc_movebytes(pdata, buffer+buf_offset, curr_dlen);
        }
#if (INCLUDE_PING)
        else
        {
            /* PING                                                          */
            /* fill in the packet that we are sending with a fixed data byte */
            for (off = 0; off < (word)curr_dlen; off++) 
                *pdata++ = 0x5e;

            DCUTOPACKET(msg)->length = 0;
            if (msg == head_msg)
                DCUTOPACKET(msg)->length = ICMP_HLEN_BYTES;

            DCUTOPACKET(msg)->length = DCUTOPACKET(msg)->length + 
                                       IP_TLEN_BYTES + 
                                       DCUTOPACKET(msg)->ip_option_len +
                                       curr_dlen;
        }
#endif          /* INCLUDE_PING */

        /* get ready for next loop   */
        buflen = (word)(buflen - curr_dlen);
        buf_offset = (word)(buf_offset + curr_dlen);
    }
    return(head_msg);
}
#endif

#if (INCLUDE_UDP)
/* ********************************************************************   */
/* ipf_send_udp_pkt() - send a fragmented UDP packet                      */
/*                                                                        */
/*   Sends a fragmented UDP packet by calling tc_udp_pk_send() for each   */
/*   fragment.  All the fields except for the checksums were filled in    */
/*   before calling ipf_send_udp_pkt().                                   */
/*                                                                        */
/*   Returns 0 if the send was sent or errno if an error was detected     */
/*                                                                        */

int ipf_send_udp_pkt(PIFACE pi, PFBYTE to, PUDPPORT pport, DCU msg,   /*__fn__*/
                     word total_dlen, word wait_count, int dcu_flags) /*__fn__*/
{
int  status;
DCU  next_msg;
word dlen;
PIPPKT  pip;

    while (msg)
    {
        next_msg = DCUTOPACKET(msg)->frag_next;

        /* if packet is going to be freed after it is sent, unhook it from    */
        /* the fragment to prevent netwrite from freeing all the fragments    */
        if (!(dcu_flags & PKT_FLAG_KEEP))
        {
            DCUTOPACKET(msg)->frag_next = (DCU)0;
        }

        /* call UDP send -                                                   */
        /* NOTE: the len and fragoff fields in the IP header were set up by  */
        /*       ipf_create_pkt(); set the length for pk_send assumming      */
        /*       there is a UDP header since pk_send recalculates ip_len     */
        /*       assuming there is one                                       */
        pip = DCUTOIPPKT(msg);

        dlen = (word)(net2hs(pip->ip_len) - IP_HLEN(pip));
        if ( (pport->ap.port_type == UDPPORTTYPE) &&
             !is_frag_not_first(msg))
        {
            dlen = (word)(dlen - UDP_HLEN_BYTES);
        }
        status = tc_udp_pk_send(pi, to, pport, msg, dlen, total_dlen, 
                                wait_count, dcu_flags);
        if (status)
        {
            /* error so don't continue but if caller is expecting netwrite   */
            /* to free the packet then free the rest of the dcus on the      */
            /* frag list that won't be sent                                  */
            /* NOTE: netwrite always frees packet if specified even if       */
            /*       error                                                   */
            if (!(dcu_flags & PKT_FLAG_KEEP))
                os_free_packet(next_msg);   
            return(status);
        }

        msg = next_msg;
    }
    return(0);
}
#endif      /* INCLUDE_UDP */

#if (INCLUDE_PING || INCLUDE_ROUTER || INCLUDE_FRAG)
/* ********************************************************************   */
int ipf_netwrite(PIFACE pi, PANYPORT port, DCU msg, PFBYTE ipn, word flags, word wait_count) /*__fn__*/
{
int  status;
DCU  next_msg;

    while (msg)
    {
        next_msg = DCUTOPACKET(msg)->frag_next;

        /* if netwrite is going to free the packet, unhook it from the   */
        /* fragment to prevent netwrite from freeing all the fragments   */
        if (!(flags & PKT_FLAG_KEEP))
            DCUTOPACKET(msg)->frag_next = (DCU)0;

        status = tc_netwrite(pi, port, msg, ipn, flags, wait_count);
        if (status)
        {
            if (!(flags & PKT_FLAG_KEEP))
                os_free_packet(next_msg);
            return(status);
        }

        msg = next_msg;
    }
    return(0);
}
#endif /* (INCLUDE_PING || INCLUDE_ROUTER || INCLUDE_FRAG) */

#if (INCLUDE_TCP)
/* ********************************************************************   */
/* if hlen = -1 or setup=FALSE, do not set data_start or data_len         */
word ipf_tcp_tlen(DCU msg, int hlen)        /*__fn__*/
{
word tlen;
DCU curr_msg;
PIPPKT pip;

    curr_msg = msg;
    tlen = 0;

    /* probably a faster way to do this    */
    while (curr_msg)
    {
        pip = DCUTOIPPKT(curr_msg);
        tlen = (word)(tlen + net2hs(pip->ip_len) - IP_HLEN(pip));   

        if (hlen >= 0)
        {
            /* fix these up for enqueue()   */
            DCUTOPACKET(curr_msg)->data_start = 
                (word)(IP_TLEN_BYTES + hlen);
            DCUTOPACKET(curr_msg)->data_len = (word) (net2hs(pip->ip_len) - 
                                              IP_HLEN(pip) - hlen);
            hlen = 0;
        }
        curr_msg = DCUTOPACKET(curr_msg)->frag_next;
    }

    return(tlen);
}
#endif      /* INCLUDE_TCP */

#endif      /* INCLUDE_FRAGMENT */



#if (INCLUDE_ROUTER)
/* ********************************************************************       */
/* ROUTER ROUTINES                                                            */
/* ********************************************************************       */
/* process_router_options() - processes router options                        */
/*                                                                            */
/*   Processes options that a router is interested in.                        */
/*                                                                            */
/*   Returns TRUE if successful or FALSE if not (i.e. could not follow        */
/*   the strict routing requirements).  If returns FALSE, pi and send_ip_addr */
/*   might be set to invalid values.                                          */
/*                                                                            */
BOOLEAN process_router_options(PIFACE *pi_out, PFBYTE send_ip_addr, /*__fn__*/
                               PIPPKT pip, int header_len_bytes)    /*__fn__*/
{
PIFACE pi;
PFBYTE pb;
int option_len;
int ptr;
int len;
    
    pb = (PFBYTE)&(pip->ip_verlen) + IP_HLEN_BYTES; /* point to code field */
                                                    /* of first option   */
    option_len = header_len_bytes - IP_HLEN_BYTES;

    /* options are of the form: code:length:pointer where each field   */
    /* is 1 byte                                                       */
    while (option_len > 0)
    {
        len = *(pb+1);
        ptr = *(pb+2) - 1;
        switch (*pb & 0x1f)     /* option number (mask out copy and option */
                                /* class fields   */
        {
            case END_OF_LIST_OPTION:  /* end of options */
                return(TRUE);

            /* process record route option   */
            case RECORD_ROUTE_OPTION:
                /* insert local IP address into the route option but only    */
                /* if there is room, i.e. the ptr field is less then length  */
                /* field                                                     */
                if (len >= ptr)
                {
                    tc_mv4((PFBYTE)(pb+ptr), (*pi_out)->addr.my_ip_addr, IP_ALEN);  
                                    /* NOTE: insert IP address interface pkt   */
                                    /*       sending out on                    */
                    *(pb+2) += 4;   /* increment ptr by 4 */
                }
                break;

            /* process loose source route option   */
            case LOOSE_ROUTE_OPTION:
                if (len >= ptr)
                {
                    pi = tc_get_route((PFBYTE)(pb+ptr));
                    if (pi)
                    {
                        *pi_out = pi;
                        tc_mv4(send_ip_addr, (PFBYTE)(pb+ptr), 4);
                        tc_mv4((PFBYTE)(pb+ptr), (*pi_out)->addr.my_ip_addr, 4);  
                                        /* NOTE: insert IP address interface pkt   */
                                        /*       sending out on                    */
                        *(pb+2) += 4;
                    }
                }
                break;

            /* process strict source route option   */
            case STRICT_ROUTE_OPTION:
                *pi_out = tc_get_route((PFBYTE)(pb+ptr));
                tc_mv4(send_ip_addr, (PFBYTE)(pb+ptr), 4);
                if (!(*pi_out))
                    return(FALSE);   /* did not find route */
                tc_mv4((PFBYTE)(pb+ptr), (*pi_out)->addr.my_ip_addr, 4);  
                                    /* NOTE: insert IP address interface pkt   */
                                    /*       sending out on                    */
                *(pb+2) += 4;
                break;

            case TIMESTAMP_OPTION:
                break;
        }
        option_len -= *(pb+1);
        pb += *(pb+1);              /* point to next option */
    }

    return(TRUE);
}

/* forward an IP packet which was sent to us but we are not the final   */
/* destination                                                          */
void route_pkg(PIFACE pi, DCU msg, PIPPKT pip)  /*__fn__*/
{
PIFACE pi_out;
PETHER pe;
byte   send_ip_addr[IP_ALEN];
int    header_len_bytes;
int    header_len_words;

    header_len_words = (pip->ip_verlen&0x0f) << 1;
    header_len_bytes = header_len_words << 1;

    /* get interface from routing table for output;   */
    pi_out = rt_get_iface(pip->ip_dest, (PFBYTE)send_ip_addr, 
                          (PANYPORT)0, (BOOLEAN *)0);

    pe = DCUTOETHERPKT(msg);

    /* decrement time to live   */
    pip->ip_ttl--;

    /* if cannot find a next hop or ttl has expired (NOTE: a packet   */
    /* coming in with TTL=1 will be dropped, normally a packet with   */
    /* TTL=0 will not be received)                                    */
    if ( !pi_out || (pip->ip_ttl <= 0) )
    {
        /* send ICMP TIME_EXCEEDED message   */
        if (pip->ip_ttl <= 0)
            tc_icmp_send(msg, ICMP_T_TIME_EXCEEDED, ICMP_C_TEXP_TTL, 0);

        INCR_SNMP(IpOutNoRoutes)
        os_free_packet(msg);
        return;
    }

    /* process router options   */
    if (header_len_bytes > IP_HLEN_BYTES)
    {
        /* process any IP options that are meant for a router   */
        if (!process_router_options(&pi_out, send_ip_addr, pip, 
                                    header_len_bytes))
        {
            INCR_SNMP(IpOutNoRoutes)

            /* drop the packet since could not follow the strict routing   */
            /* requirements                                                */
            os_free_packet(msg);
            return;
        }
    }

    /* replace source ethernet address with our own                      */
    /* NOTE: make sure this is done after processing the options since   */
    /*       the output interface might be change by SOURCE ROUTE option */
    tc_movebytes(pe->eth_source, pi_out->addr.my_hw_addr, ETH_ALEN);

    /* we have changed packet due by changing TTL and possibly due to options   */
    /* specified so if the packet has an IP checksum (it is optional),          */
    /* recalculate it                                                           */
    if (pip->ip_cksum)
    {
        pip->ip_cksum = 0;
        pip->ip_cksum = tc_ip_chksum((PFWORD) &pip->ip_verlen, header_len_words);
    }

    /* NOTE: at this point we definatly have a pi since returned above   */
    /*       if did not and router option routine returns FALSE if       */
    /*       fails                                                       */
    /* Send the packet on.  Discard it when through.                     */
    /* Do not signal.                                                    */
#if (FRAG_ROUTER)
    if ( (DCUTOPACKET(msg)->length - sizeof(struct _ether)) > 
        pi_out->addr.mtu )
        tc_send_router_frags(pi_out, msg, send_ip_addr);
    else
#endif
    {
        if (tc_netwrite(pi_out, (PANYPORT)0, msg, send_ip_addr, NO_DCU_FLAGS, 
                        (word)(40*ks_ticks_p_sec())) != 0)
        {
            os_free_packet(msg);
        }
    }

    UPDATE_INFO(pi, ip_routed, 1)
    INCR_SNMP(IpForwDatagrams)
}

#if (FRAG_ROUTER)
void tc_send_router_frags(PIFACE pi, DCU orig_msg, PFBYTE send_ip_addr)
{
int    len;
PIPPKT pip;
int    hdr_len;  /* len of IP and ETHER header in orig msg */
DCU    msg;

/*    msg = os_alloc_packet(0);  // tbd -> 0   */
/* SARAH HEREHERE - is this okay ???           */
    if ( (msg = os_alloc_packet(pi_out->addr.mtu, FRAG_ALLOC)) == (DCU)0 )
    {
        DEBUG_ERROR("ERROR(rtip) - tc_send_router_frags - os_alloc_packet failed", NOVAR, 0, 0);
        goto exit_proc;
    }

    pip = DCUTOIPPKT(orig_msg);
    hdr_len = IP_HLEN(pip) + ETH_HLEN_BYTES;

    /* copy the ethernet and IP header to the first msg   */
    /* tbd - copy selected IP options and fix ip_verlen   */
    tc_movebytes(DCUTODATA(msg), DCUTODATA(orig_msg), hdr_len);

    len = DCUTOPACKET(orig_msg)->length - hdr_len;
    msg = ipf_create_pkt(pi, msg, len, 0);
    if (!msg)
        goto exit_proc;

    /* fill in the data into the fragments    */
    msg = ipf_fill_pkt(pi, msg, DCUTOIPPKT(orig_msg)+IP_HLEN_BYTES, len, 0);
    if (!msg)
        goto exit_proc;

    /* send all the fragments; will free packets after sent   */
    ipf_netwrite(pi, (PANYPORT)0, msg, send_ip_addr, NO_DCU_FLAGS, 0);
exit_proc:
/* SARAH HEREHERE - is this okay ???   */
    os_free_packet(orig_msg);                /* Free the input message */
}
#endif
#endif      /* INCLUDE_ROUTER */

