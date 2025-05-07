/*                                                                               */
/* ARP.C - Address Resolution Protocol                                           */
/*                                                                               */
/* EBS - RTIP                                                                    */
/*                                                                               */
/* Copyright Peter Van Oudenaren , 1993                                          */
/* All rights reserved.                                                          */
/* This code may not be redistributed in source or linkable object form          */
/* without the consent of its author.                                            */
/*                                                                               */
/*  Module description:                                                          */
/*  This module provides the address resolution protocol. Packets addressed to   */
/*  an IP address are sent to this module via tc_netwrite(). It looks up the     */
/*  IP address up in the interface's local arp cache and resolves the ethernet   */
/*  address and queues the packet for transmition. If the address is not in      */
/*  the cache an address resolution request is broadcast and the packet is       */
/*  queued for writing when the request is resolved.                             */
/*  This module also contains code to reply to ARP requests for this IP address. */
/*  If INCLUDE_RARP (rtip.h) is non-zero the functionality needed to implement   */
/*  xn_rarp() (rtipapi.c) is compiled in.                                        */
/*                                                                               */
/*  if INCLUDE_RARP_SRV (xnconf.h) is non-zero a primitive RARP server is        */
/*  compiled in. The rarp server is hard wired to certain ethernet addresses.    */
/*  The IP to ethernet table must be loaded for your local network or you must   */
/*  write  a module to load it from disk.                                        */
/*                                                                               */




/*  Functions in this module                                                                         */
/* tc_netwrite       - Resolve an IP address to an ethernet address and sent                         */
/* tc_arp_interpret  - Process an incoming arp packet                                                */
/* tc_arp_timeout    - called periodically (1/sec) mark entries stale as                             */
/*                     appropriate, retry unanswered requests or time them out.                      */
/* tc_arp_cachelook  - (static) Search the arp cache for an IP to ENET map.                          */
/* tc_arp_cachealloc - (static) Grab an unused or recycle an in-use cache entry                      */
/* tc_arp_just_update_cache - (static) Update existing cache entries when receive an ARP packet      */
/* tc_arp_add_entry_to_cache - (static) Add an entry to cache when I am the target for an ARP packet */
/*                     they are put in the ether output queue.                                       */
/* tc_arp_qsend      - (static) the packet send routine for                */
/*                     if the resolved address is a host                   */
/* tc_arp_qpurge     - (static) A host arp request timed out. Purge all    */
/*                     output packets waiting for the request to complete. */
/* tc_arp_send       - (static) Broadcast an arp request                   */
/* tc_rarp_send      - Send a RARP request (see xn_rarp())                 */
/* tc_rarp_reply     - Reply to a rarp request. (unsupported)              */
/* tc_rarp_lookup    - Map an ethernet to an IP address for rarp server    */
/*                     (unsupported)                                       */


#include "osenv.h"
#include "ostype.h"
#include "type.h"
#include "ucos.h"
#include "xnconf.h"
#include "ebs.h"
#include "rtip.h"
#include "osport.h"
#include "os.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"
#endif
#include "rtipdbug.h"
#if (defined(INCLUDE_RTIP))
#if (defined(INCLUDE_PPP))
#include "ppp.h"
#endif
#endif
#include <string.h>
#include <socket.h>
#include "inlines.h"

#define NEW_ARP 1

#define DEBUG_ARP 0
#define DISPLAY_ARP_RETRIES 1   /* display messages thru DEBUG_ERROR */
                                /* when get arp retries   */

#if (INCLUDE_IPV4)

/* ********************************************************************   */
/* Protoypes of private functions for arp                                 */
#if (INCLUDE_ARP)
static int tc_arp_cachelook(PFBYTE ipn);
static int tc_arp_cachealloc(void);
static void tc_arp_just_update_cache(PFBYTE ipn, PFBYTE hrdn, PIFACE pi, int entry_num);
static int tc_arp_add_entry_to_cache(PFBYTE ipn, PFBYTE hrdn, PIFACE pi);
static void tc_arp_qsend(word index);
static void tc_arp_qpurge(word index);
#endif
#if (INCLUDE_RARP_SRV)
void tc_rarp_reply(PIFACE pi, DCU msg, PFBYTE ip_address);
PFBYTE tc_rarp_lookup(PFBYTE ether_address);
#endif

/* ********************************************************************   */
#if (INCLUDE_ARP)
  extern ARPCACHE tc_arpcache[CFG_ARPCLEN];        /* arp cache */
#endif

#if (INCLUDE_RARP_SRV)
  extern struct rarp_table rt[RT_TABLE_SIZE];
#endif

#if (INCLUDE_ARP)
  extern dword arpc_res_tmeout;
#endif

#if (INCLUDE_MEASURE_PERFORMANCE)
  extern BOOLEAN do_sock_arp_cache;
#endif

/* ********************************************************************        */
/* tc_do_interface_send() - Send a packet and enable TCP retransmission        */
/*                                                                             */
/*  This routine is called to send a packet.  If the package is TCP, then      */
/*  arp must have been resolved, therefore, enable TCP timeout retransmission. */
/*                                                                             */
/*  Returns 0 if success or errno value if failure                             */
/*                                                                             */
int tc_do_interface_send(PIFACE pi, DCU msg)      /*__fn__*/
{
#if (INCLUDE_TCP)
PTCPPORT port;

    /* if TCP packet, set sincetime and retrans_en so timeout knowns when    */
    /* last tcp packet was sent                                              */
    /* NOTE: if arp not resolved then timeout will not retry TCP packets     */
    if ( (DCUTOETHERPKT(msg)->eth_type == hs2net(EIP)) &&
         (DCUTOIPPKT(msg)->ip_proto == PROTTCP) )
    {
        DEBUG_LOG("tc_do_interface_send - send TCP pkt", LEVEL_3, NOVAR, 0, 0);
        port = (PTCPPORT)(DCUTOCONTROL(msg).port);

        /* set time last TCP pkt sent (used for timeout) unless specified   */
        /* not to for reset pkts and window probes; do not retrans          */
        /* reset pkts since if get pkts with unknown port will send reset,  */
        /* therefore, if sincetime is cleared for these, it could delay     */
        /* transitioning out of TWAIT or LAST (due to timers expiring)      */
        /* indefinitely                                                     */
        DEBUG_LOG("tc_do_interface_send - tcp flags", LEVEL_3, EBS_INT1,
            DCUTOTCPPKT(msg)->tcp_flags, 0);

        /* arp resolved, therefore, retransmit if timeout   */
        if (port)
            TCP_SETUP_RETRANS(port)
    }
    else
    {
        DEBUG_LOG("tc_do_interface_send - sent non TCP pkt", LEVEL_3, NOVAR, 0, 0);
    }
#endif

#if (defined(INCLUDE_PPP))
    DCUTOPACKET(msg)->protocol = PPP_IP_PROTOCOL;
#endif

    /* send it to output exchange   */
    return(tc_interface_send(pi, msg));
}

/* ********************************************************************        */
/*  tc_netwrite() - Send a packet to a remote IP address                       */
/*                                                                             */
/*  Send the IP packet at msg to the host at ipn. If the host's                */
/*  address is not yet resolved send out an arp request and enqueue            */
/*  the packet for sending when the address is resolved. If already            */
/*  resolved send the packet. If requested to block until sent, we             */
/*  set flags in the packet that tell the IP task and timer tasks              */
/*  to signal us when the packet was sent or when we time out.                 */
/*  If the user requested it, we keep the packet. Otherwise we discard         */
/*  the packet.  NOTE: this will work with a 0 passed for port but since       */
/*  there is not port signal, signalling when packet is sent out cannot        */
/*  and will not be done.                                                      */
/*                                                                             */
/*  Returns 0 if the packet was sent or it was enqueued. Returns nonzero       */
/*  errno if the ARP request was not sent or signal was specified and we know  */
/*  it was not sent within wait_count                                          */
/*                                                                             */
/*  The process is locked while we scan the arp cache                          */

int tc_netwrite(PIFACE pi, PANYPORT port, DCU msg, PFBYTE ipn, int flags, word wait_count) /*__fn__*/
{
#if (INCLUDE_ARP)
  int     found;
  BOOLEAN wait_for_arp;
  BOOLEAN on_arp_list;
  int     on_list_no;
#endif
PETHER  pe;
int     ret_val;
BOOLEAN is_bc;
BOOLEAN is_net_bc;
BOOLEAN is_mc;
BOOLEAN do_arp;
PIPPKT  pip;
#if (CFG_NIFACES != 1)
  int     iface;
  int     rval;
  DCU     msg2;
  PIFACE  pi2;
#endif

    DEBUG_LOG("tc_netwrite() entered, iface = ", LEVEL_3, EBS_INT1, pi->ctrl.index, 0);

#if (!INCLUDE_ARP)
    ARGSUSED_INT(wait_count);
#endif
   
    /* Check for bogus flag values   */
    if (!port)
        flags &= ~PKT_FLAG_SIGNAL;

    /* Store the flags (discard or not) in the msg   */
    DCUTOCONTROL(msg).dcu_flags = flags;    

    /* Store the port structure (may be zero) in the msg   */
    DCUTOCONTROL(msg).port = (PANYPORT) port;
    
    /* Bind the sent signal if needed   */
    if (flags & PKT_FLAG_SIGNAL)
    {
        OS_BIND_SENT_SIGNAL((PANYPORT)port);
        OS_CLEAR_SENT_SIGNAL(port);
    }
   
    pe = DCUTOETHERPKT(msg);

#if (INCLUDE_ARP)
#if (INCLUDE_SOCK_ARP_CACHE)
    /* If cacheing see if the last entry we used in the arp table
       for this socket matches the IPN we are sending. If so
       check to be sure the IPN matches the arp table entry and
       if so send to that ethernet address and go to post processing */
#if (INCLUDE_MEASURE_PERFORMANCE)
if (do_sock_arp_cache)
{
#endif /* (INCLUDE_MEASURE_PERFORMANCE) */
    OS_CLAIM_TABLE(ARP_SOCK_ARP_TABLE_CLAIM)
    if (port && port->port_cache_flags & SOCK_ARP_CACHE_VALID)
    {
        found = port->cached_arp_index;
        if (tc_arpcache[found].arpc_state == ARPC_STATE_RESOLVED
            && tc_cmp4(ipn, tc_arpcache[found].arpc_ip_addr, 4))
        {
            /* / They match so send the packet   */
            /* *******************************   */
            /* Only send if interface is open    */
            if (pi->pdev)
            {
                /* copy ethernet addr from cache to output msg   */
                tc_movebytes((PFBYTE)pe->eth_dest,(PFBYTE)tc_arpcache[found].arpc_hw_addr ,ETH_ALEN);
                /* Send the packet, i.e. put it on output exchange   */
                DEBUG_LOG("tc_netwrite - cache hit call tc_interface_send", LEVEL_3, NOVAR, 0, 0);
                INCR_INFO(pi, xmit_ucast)
#if (NEW_ARP)
                ret_val = tc_do_interface_send(pi, msg);
                OS_RELEASE_TABLE()
#else /* (NEW_ARP) */
                OS_RELEASE_TABLE()
                ret_val = tc_do_interface_send(pi, msg);
#endif /* (NEW_ARP) */
                wait_for_arp = FALSE;       /* Don't wait for resolution  */
                /* We've sent the packet now wait for completion if required   */
                goto post_interface_send;   /* Go to normal post processing */
            }
        }
        /* Cache doesn't match or device is closed so invalidate   */
        port->port_cache_flags &= ~SOCK_ARP_CACHE_VALID;
    }       
    OS_RELEASE_TABLE()
#if (INCLUDE_MEASURE_PERFORMANCE)
}
#endif /* (INCLUDE_MEASURE_PERFORMANCE) */
    /* Otherwise we fall through to normal processing   */
#endif /* (INCLUDE_SOCK_ARP_CACHE) */

    wait_for_arp = FALSE;           /* If true block & wait for resolution  */
    
    /* For recovering if a send times out             */
    /* What list should we remove the message from    */
    on_arp_list = FALSE;
    on_list_no = 0;
#endif /* (INCLUDE_ARP) */

    do_arp = TRUE;
    ret_val = 0;                    /* success */
    is_bc = FALSE;          /* later we set if broadcast  */
    is_mc = FALSE;          /* later we set if mcast */
    pip = DCUTOIPPKT(msg);

 
    /* **************************************************                   */
    /* Check if it is a broadcast. If so use the ethernet broadcast address */
    /* and send the msg to all interfaces execpt loopback                   */
    /* check the first byte before calling compare                          */
    /* NOTE: even though an interface was passed in, the interface number   */
    /*       was only determined it was not used for anything (UDP only)    */
    if ( (ipn[0] == ip_broadaddr[0]) &&           /* 0xff */
          tc_cmp4(ipn, ip_broadaddr, 4))
    {
        is_bc = TRUE;
    }

    /* Check if it is a net-directed broadcast. If so use the ethernet    */
    /* broadcast address and send to the specified interface              */
    is_net_bc = is_net_broadcast(pi, ipn);

    if (is_net_bc || is_bc)
        tc_movebytes((PFBYTE)pe->eth_dest, (PFBYTE)broadaddr, ETH_ALEN);

    /* Check if it is a multicast. If so convert the IP address to    */
    /* an ethernet multicast address                                  */
    /* and send the msg to all interfaces execpt loopback             */
    if (IP_ISMCAST_ADDR(ipn[0]))
    {
        is_mc = TRUE;
        ETHER_MAP_IP_MULTICAST((PFBYTE) &ipn[0], (PFBYTE)&pe->eth_dest[0]);

        /* send the packet loopback also if we are listening of the   */
        /* same address we are sending to and the option is enabled   */
        if ( (pip->ip_proto != PROTIGMP) && 
             port && (port->options & SO_MCAST_LOOP) ) 
        {
            if (mcast_write_loop(msg))
            {
                DEBUG_ERROR("tc_netwrite - sending to loopback mcast failed",
                    NOVAR, 0, 0);
            }
        }
    }

    /* **************************************************   */
    /* check if legal to do broadcast or multicast          */
    if (is_bc || is_net_bc || is_mc)
    {
        do_arp = FALSE;

        /* double check the packet is UDP or IGMP   */
        if ( (pip->ip_proto != PROTUDP) &&
             (pip->ip_proto != PROTIGMP) )
        {
            FREE_DCU(msg, flags)
            return(EADDRNOTAVAIL);
        }
    }

    /* **************************************************          */
    /* if interface has closed, error                              */
    /* NOTE: we do not want to return here in case it is broadcast */
    if (!pi->pdev && !is_bc)
    {
        FREE_DCU(msg, flags)
        return(EIFACECLOSED);
    }

#if (defined(INCLUDE_PPP) || INCLUDE_SLIP || INCLUDE_CSLIP)
    /* **************************************************   */
    /* If driver is CSLIP, SLIP or PPP do not ARP           */
    else if (pi->pdev->iface_type == RS232_IFACE)
    {
#if (defined(INCLUDE_PPP))
            /* check if PPP is open                                     */
            /* NOTE: this is done here where the IP packet is queued on */
            /*       the output list instead of when the IP packet is   */
            /*       sent; if you wait until the packet is sent, the    */
            /*       PPP connection could have started the close after  */
            /*       the IP packet sent (by send etc) but before it is  */
            /*       output by the IP layer                             */
            if (pi->pdev->device_id == PPP_DEVICE)  
            {
                ret_val = check_ppp_open(pi);
                if (ret_val)
                {
                    FREE_DCU(msg, flags)
                    return(ret_val);
                }
            }
#endif /* (defined(INCLUDE_PPP)) */

        do_arp = FALSE;
    }
#endif /* (defined(INCLUDE_PPP) || INCLUDE_SLIP || INCLUDE_CSLIP) */

    /* No ARP on Cable Modem Interface */
    else if (pi->pdev->iface_type == CABLE_IFACE)
    {
        do_arp = FALSE;
    }

    /* **************************************************            */
    /* if multicast or broadcast, don't need to arp                  */
    /* broadcast: need to send to every interface (except loop back) */
    /* multicast: only send to one interface which is specified by   */
    /*            routing table                                      */
    if (!do_arp)
    {
        /* for multicast or net-directed broadcast, or                */
        /* for rs232 or cable unicast,                                */
        /* send to the interface specified                            */
        if (!is_bc)
        {
            if (is_net_bc || is_mc)
            {
              INCR_INFO(pi, xmit_nucast)
            }
            else
            {
              INCR_INFO(pi, xmit_ucast)
            }
            
            return(tc_do_interface_send(pi, msg));
        }

        /* send the packet out on all the interfaces (except LOOPBACK)   */
        else
        {
#if (CFG_NIFACES == 1)
            if ( (pi = tc_get_nxt_bc_iface(0)) != 0 )
            {
                /* set up the correct IP address for the interface going out   */
                /* on                                                          */
                if (port && port->port_flags & PORT_WILD) 
                    tc_mv4(pip->ip_src, pi->addr.my_ip_addr, 4);

                INCR_INFO(pi, xmit_nucast)
                return(tc_do_interface_send(pi, msg));
            }
#else
            iface = 0;
            while ( (pi = tc_get_nxt_bc_iface(iface)) != 0 )
            {
                /* get next interface to try in next loop   */
                iface = pi->ctrl.index + 1;

                /* set up the correct IP address for the interface going out   */
                /* on                                                          */
                if (port && port->port_flags & PORT_WILD) 
                    tc_mv4(pip->ip_src, pi->addr.my_ip_addr, 4);

                /* see if this is the last interface to send to (i.e.   */
                /* pi2 will be 0 if it is)                              */
                pi2 = tc_get_nxt_bc_iface(iface);

                /* if don't want to keep or want to signal, and         */
                /* it is not the last interface, then copy the DCU and  */
                /* send the copy which will not signal and will be      */
                /* discarded                                            */
                if ( (!(DCUTOCONTROL(msg).dcu_flags & PKT_FLAG_KEEP) || 
                       (DCUTOCONTROL(msg).dcu_flags & PKT_FLAG_SIGNAL)) && 
                     pi2 )  
                {
                    msg2 = os_alloc_packet(DCUTOPACKET(msg)->length, CAST_ALLOC); 

                    if (!msg2)
                    {
                        DEBUG_LOG("loop_xmit - os_alloc_packet failed", 
                            LEVEL_3, NOVAR, 0, 0);
                        rval = ENOPKTS;
                    }
                    else
                    {
                        /* copy msg to lbmsg which was just allocated (set flags to no keep,   */
                        /* no signal)                                                          */
                        COPY_DCU_FLAGS(msg2, msg)

                        rval = tc_do_interface_send(pi, msg2);
                    }
                }
                else
                {
                    /* (keep and don't signal) or last time thru loop   */
                    rval = tc_do_interface_send(pi, msg);
                }

                /* if error, continue to broadcast but return errno   */
                if (rval)          
                    ret_val = rval;
                INCR_INFO(pi, xmit_nucast)
            }   /* end of while */
            return(ret_val);
#endif /* (CFG_NIFACES... */
        }       /* if (!is_bc) else */
    }

    /* **************************************************                 */
    /* Check if it is a loopback.  If so the ethernet address will not be */
    /* used since it will not be sent over the network but will be sent   */
    /* to itself, therefore, clear the ethernet address and put the msg   */
    /* on the output exchange                                             */
    else if ( ret_val == 0 &&
              ((ipn[0] == IP_LOOP_ADDR) || tc_get_local_pi(ipn)) )
    {
        DEBUG_LOG("tc_netwrite() - sending loopback msg", LEVEL_3, NOVAR, 0, 0);
        tc_memset((PFBYTE)pe->eth_dest, 0, ETH_ALEN);
        INCR_INFO(pi, xmit_ucast)
        return(tc_do_interface_send(pi, msg));
    }

    /* **************************************************   */
    /* proceed to the arp layer                             */
    DEBUG_LOG("tc_netwrite() - sending packet msg - not lb,slip or bc", 
        LEVEL_3, NOVAR, 0, 0);

#if (!INCLUDE_ARP)
    FREE_DCU(msg, flags)
    return(EWOULDARP);
#else
    
    /* **************************************************   */
    /* We'll be searching the cache. Don't change it on us  */
    OS_CLAIM_TABLE(ARP_SEARCH_TABLE_CLAIM)

    /* **************************************************               */
    /* See if the address is already resolved, i.e IP->ethernet address */
    /* is already in the cache                                          */
    found = tc_arp_cachelook(ipn);
    if (found >= 0)
    {
        /* found arp entry, queue it if pending   */
        if (tc_arpcache[found].arpc_state == ARPC_STATE_PENDING)
        {
            DEBUG_LOG("tc_netwrite - pending:send to arpcache exchg", LEVEL_3, NOVAR, 0, 0);
            /* save interface for when address resolved an put msg arp cache   */
            DCUTOCONTROL(msg).pi_out = pi;  
            os_sndx_arpcache_list((word)found, msg);

#if (NEW_ARP)
            OS_RELEASE_TABLE()
#endif
            wait_for_arp = TRUE;
            on_arp_list = TRUE;
            on_list_no = found;
        }

        /* found arp entry and not pending, therefore, send pkt   */
        else
        {
            DEBUG_LOG("tc_netwrite - not pending:send pkt", LEVEL_3, NOVAR, 0, 0);

            /* copy ethernet addr from cache to output msg   */
            pe = DCUTOETHERPKT(msg);
            tc_movebytes((PFBYTE)pe->eth_dest,(PFBYTE)tc_arpcache[found].arpc_hw_addr ,ETH_ALEN);
#if (INCLUDE_SOCK_ARP_CACHE)
            /* If cacheing and we got a hit in the arp cache then
               save away the index so we can bypass all of this 
               next time */
            if (port)
            {
                port->port_cache_flags |= SOCK_ARP_CACHE_VALID;
                port->cached_arp_index = found;
            }
#endif
            /* Send the packet, i.e. put it on output exchange   */
            DEBUG_LOG("tc_netwrite - not pending call tc_interface_send", LEVEL_3, NOVAR, 0, 0);
#if (NEW_ARP)
            OS_RELEASE_TABLE()
#endif
            INCR_INFO(pi, xmit_ucast)
            ret_val = tc_do_interface_send(pi, msg);
        }
    }

    /* if no entry in cache   */
    else
    {
        found = tc_arp_cachealloc();
        if (found >= 0)
        {
            /* Set up the cache table entry               */
            /* ip address, state, timeout and retry count */
            tc_movebytes((PFBYTE)tc_arpcache[found].arpc_ip_addr,(PFBYTE)ipn, 
                         IP_ALEN);
            tc_arpcache[found].arpc_state = ARPC_STATE_PENDING;
            DEBUG_LOG("netwrite - set state, index", LEVEL_3, EBS_INT2, 
                     ARPC_STATE_PENDING, found);
                                        
            /* double the retry timer on the first send so the timer doesn't   */
            /* retry it too quickly                                            */
            tc_arpcache[found].arpc_ttl = ARPC_REQ_TIMEOUT*2;
            tc_arpcache[found].arpc_nretries = ARPC_MAX_RETRIES;
            tc_arpcache[found].pi = pi;  /* save for retries */

            DEBUG_LOG("Arp send", LEVEL_3, NOVAR, 0, 0);
#if (NEW_ARP)
            /* save interface for when address resolved and queue the    */
            /* message in arp cache to be sent later when                */
            /* address is resolved                                       */
            DCUTOCONTROL(msg).pi_out = pi;
            os_sndx_arpcache_list((word)found, msg);

            OS_RELEASE_TABLE()

            on_arp_list = TRUE;
            wait_for_arp = TRUE;
            on_list_no = found;
            DEBUG_LOG("netwrite - sent to arpcache, index =", LEVEL_3, EBS_INT1, found, 0);

            tc_arp_send(pi, ipn);
#else
            ret_val = tc_arp_send(pi, ipn);
            if (ret_val)   /* if error detected */
            {
                DEBUG_LOG("ERROR(rtip) : tc_netwrite - Arp send fail", LEVEL_3, NOVAR, 0, 0);
                tc_arpcache[found].arpc_state = ARPC_STATE_FREE;
                FREE_DCU(msg, flags)            /* Free message since not */
                                                /* queued on arp cache   */
                OS_RELEASE_TABLE()
                return(ret_val);
            }
            else
            {
                /* save interface for when address resolved and queue the    */
                /* message in arp cache to be sent later when                */
                /* address is resolved                                       */
                DCUTOCONTROL(msg).pi_out = pi;
                os_sndx_arpcache_list((word)found, msg);

                on_arp_list = TRUE;
                wait_for_arp = TRUE;
                on_list_no = found;
                DEBUG_LOG("netwrite - sent to arpcache, index =", LEVEL_3, EBS_INT1, found, 0);
            }
#endif  /* NEW_ARP */
        }

        /* ******                                     */
        /* if arp cache alloc failed, set errno value */
        else
        {
#if (NEW_ARP)
            OS_RELEASE_TABLE()
#endif
            FREE_DCU(msg, flags)
            ret_val = EARPFULL;
        }
    }
#if (!NEW_ARP)
    OS_RELEASE_TABLE()
#endif

#if (INCLUDE_SOCK_ARP_CACHE)
post_interface_send:
#endif
    /* **************************************************   */
    if (flags & PKT_FLAG_SIGNAL)
    {
        /* Wait for the packet to be send.   */
        DEBUG_LOG("netwrite - block waiting for sent signal", LEVEL_3, NOVAR, 0, 0);
        if (OS_TEST_SENT_SIGNAL(port, wait_count))
        {
            ret_val = port->ctrl.sent_status;   /* Were awake  */
                                                /* use send status   */
        }
        else
        {
            if (wait_for_arp)
            {
                /* Wait Timed out. remove the packet from the arp cache   */
                /* if its still there.                                    */
                OS_CLAIM_TABLE(ARP_REMOVE_TABLE_CLAIM)

                /* make sure the signal is cleared. - If a signal was sent
                    between the time we timed out and when we claimed the
                    arp cache this will clear it. */
                OS_CLEAR_SENT_SIGNAL(port);

                /* Remove the packet from the arp cache.
                    if it is there */
                if (on_arp_list)
                    os_rmvx_arpcache_list((word)on_list_no, msg);
                OS_RELEASE_TABLE()
            }
            ret_val = ETIMEDOUT;
        }
    }
    return(ret_val);
#endif  /* INCLUDE_ARP  */
}

/* ********************************************************************   */
/* ARP INTERPRET                                                          */
/* ********************************************************************   */

/* ********************************************************************        */
/*  Interpret an incoming ARP packet. Called from the interface input routine. */
/*                                                                             */
void tc_arp_interpret(PIFACE pi, DCU msg)                      /*__fn__*/
{
PARPPKT pa;
#if (INCLUDE_ARP)
  PETHER  pe;
  byte temp_ip[IP_ALEN];
  BOOLEAN entry_updated;
  int found;
#endif
#if (INCLUDE_ROUTER && INCLUDE_PROXY_ARP && INCLUDE_ARP)
  PIFACE proxy_pi;
  PIFACE pi_out;
#endif
#if (INCLUDE_ARP || INCLUDE_RARP || INCLUDE_RARP_SRV)
  word opcode;  /* in network order */
  word hw_type; /* in network order */
  word pr_type; /* in network order */
#endif /* (INCLUDE_ARP || INCLUDE_RARP || INCLUDE_RARP_SRV) */

    /* Look at the packet       */
    pa = DCUTOARPPKT(msg);
    DEBUG_LOG("tc_arp_interpret - Arp In, iface = ", LEVEL_3, EBS_INT1,
        pi->ctrl.index, 0);

    DEBUG_LOG("  pt ip_eth_dest", LEVEL_3, IPADDR, (PFBYTE)(pa->ar_tpa), 0);
    DEBUG_LOG("  pt ip_src", LEVEL_3, IPADDR, (PFBYTE)(pa->ar_spa), 0);

#if (INCLUDE_ARP || INCLUDE_RARP || INCLUDE_RARP_SRV)
    /* get word values in host order */
    opcode = net2hs(pa->ar_opcode);
    hw_type = net2hs(pa->ar_hw_type);
    pr_type = net2hs(pa->ar_pr_type);
#endif /* (INCLUDE_ARP || INCLUDE_RARP || INCLUDE_RARP_SRV) */
    
#if (INCLUDE_ARP)
    pe = DCUTOETHERPKT(msg);

    
    if ( ((opcode == ARPREQ) || (opcode == ARPREP)) &&
         (hw_type == HTYPE) &&              /* check h/w type */
         (pa->ar_hw_len == ETH_ALEN) &&     /* optional check for # of bytes in ethernet address */
         (pr_type == ARPPRO) &&             /* check for protocol type */
         (pa->ar_pr_len == 4) )             /* optional check for # of bytes in an IP address */
    {
        entry_updated = FALSE;  /* set to true if existing entry in cache  */
                                /* is superseded   */
        found = tc_arp_cachelook(pa->ar_spa);
        if (found >= 0 ) 
        {
#if (DEBUG_ARP)
            DEBUG_ERROR("Arp Entry Before", ARPC_ENTRY, found,0);
#endif
            OS_CLAIM_TABLE(ARP_INTERPRET_TABLE_CLAIM)
            /* only update if entry exists in my cache already   */
            tc_arp_just_update_cache((PFBYTE)pa->ar_spa, (PFBYTE)pa->ar_sha, 
                                     pi, found);  
#if (DEBUG_ARP)
            DEBUG_ERROR("Arp Entry Update", ARPC_ENTRY, found,0);
#endif
            OS_RELEASE_TABLE() 
            entry_updated = TRUE;
        }

        /* check if IP addresses is destined for us or we are a proxy arp   */
#if (INCLUDE_ROUTER && INCLUDE_PROXY_ARP)
        proxy_pi = rt_get_iface(pa->ar_tpa, 0, 0, 0);

        pi_out = tc_get_local_pi((PFBYTE)pa->ar_tpa);
        if (pi_out ||
            (proxy_pi != 0 && pi != proxy_pi) )
        {
            if (pi_out)
                pi = pi_out;
#else
        if ((pi=tc_get_local_pi((PFBYTE)pa->ar_tpa)) != 0)
        { 
#endif
            if (entry_updated == FALSE) 
            {
                OS_CLAIM_TABLE(ARP_ADDIN_TABLE_CLAIM)
                /* since I am the target add an entry   */
                found = tc_arp_add_entry_to_cache((PFBYTE)pa->ar_spa, 
                                                  (PFBYTE)pa->ar_sha, pi); 
#if (DEBUG_ARP)
                DEBUG_ERROR("Arp Entry Add", ARPC_ENTRY, found,0);
#endif
                /* send any packets enqueued on this request       */
                /* in my cache since I will probably have          */
                /* some reason to talk to the sender in the future */
                tc_arp_qsend((word)found);  
                OS_RELEASE_TABLE()                       
            }
            if (opcode == ARPREQ)  /* if this is a request I must reply */
            {
                tc_movebytes((PFBYTE)pa->ar_tha, (PFBYTE)pa->ar_sha,ETH_ALEN);  
                            /* His hw address    */

                /* switch IP addresses                                 */
                /* NOTE: if proxy arp, do not put local IP address but */
                /* put address which is being ARPed.  This fools       */
                /* remote machine to think it should send the request  */
                /* to this machine.  This machine will forward the     */
                /* packet (assuming INCLUDE_ROUTER is set)             */
                tc_mv4(temp_ip, pa->ar_tpa, 4);
                tc_mv4(pa->ar_tpa, pa->ar_spa,4);        
                                        /* His IP address    */
                tc_mv4(pa->ar_spa, temp_ip, 4);
                                    /* My IP address    */
                tc_movebytes((PFBYTE)pa->ar_sha, (PFBYTE)pi->addr.my_hw_addr,
                    ETH_ALEN);                         /* My hw address  */
                pa->ar_hw_type = hs2net(HTYPE);        /* Type, (redundant)  */
                pa->ar_opcode = hs2net(ARPREP);        /* network order reply opcode */
                tc_movebytes((PFBYTE)pe->eth_dest, (PFBYTE)pa->ar_tha,
                             ETH_ALEN);     /* h/w place to send to  */
                tc_movebytes((PFBYTE)pe->eth_source, (PFBYTE)pi->addr.my_hw_addr,
                            ETH_ALEN);      /* Me  */
                /* Enqueue the reply for sending over the wire    */
                DCUTOPACKET(msg)->length = sizeof(*pa)+ETH_HLEN_BYTES;
                DEBUG_LOG("tc_arp_interpret - I'm being arped - call tc_interface send", LEVEL_3, NOVAR, 0, 0);
                tc_interface_send(pi, msg);
                return;
            }
            else    /* must be a reply */
            {
                if (found >= 0) 
                {
                    OS_CLAIM_TABLE(ARP_REPLY_TABLE_CLAIM)
                    tc_arp_qsend((word)found);  /* send any packets enqueued on this request */
                    OS_RELEASE_TABLE()                  /* by setting dest hardware and putting */
                }                                                               /* on output queue */
            }
        }
    }
#endif          /* INCLUDE_ARP */

/* *************************************************   */
#if (INCLUDE_RARP)
    /* check for RARP reply   */
    else if (opcode == RARPR &&
             tc_comparen((PFBYTE)pa->ar_tha,(PFBYTE)pi->addr.my_hw_addr,ETH_ALEN))
    {
        /* If setting IP address successful, signal xn_rarp that we got a    */
        /* reply; otherwise, let it timeout                                  */
        /* NOTE: set_ip could set error but thats ok since initiated         */
        /*       by an api call anyway                                       */
        if (!set_ip(pi->ctrl.index, (PFBYTE)pa->ar_tpa, (PFCBYTE)0))
        {
            OS_SET_RARP_SIGNAL(pi);
        }
    }
#endif

#if (INCLUDE_RARP_SRV)
    /* In the unlikely event that you need a rarp server, here it is.   */
    else if (opcode==RARPQ)
    {
    PFBYTE p;
        /* Look up the senders hardware address in our data base. If found   */
        /* we have is IP address.                                            */
        p = tc_rarp_lookup((PFBYTE)pa->ar_sha);
        if (p)
        {
            /* Send his ip address back to him.   */
            tc_rarp_reply(pi, msg, p);
            return;
        }
    }
#endif

    /* Send the packet buffer back to the free buffer exchange   */
    os_free_packet(msg);               /* Free the input packet */
    return;
}

/* ********************************************************************   */
/* RELEASE MESSAGE                                                        */
/* ********************************************************************   */

/* ********************************************************************   */
/* tc_release_message - Release a packet that was queued for sending      */
/*                                                                        */
/*  A packet was either sent or the send timed out. If the caller         */
/*  requested we signal it, we place the status in the port structure     */
/*  and signal the caller.                                                */
/*                                                                        */
/*  If the caller wants the message freed the message is freed            */
/*                                                                        */
/*  This routine is called by process output and arp purge routines.      */
/*                                                                        */
/*  The arp semaphore must be claimed when this routine is called         */
/*  since it coordinates with the cleanup code in tc_netwrite.            */

void tc_release_message(DCU msg, int errno_val)  /*__fn__*/
{
PANYPORT port;
int  dcu_flags;

    /* get info for possible signal below: do this before freeing the
       packet */
    dcu_flags = DCUTOCONTROL(msg).dcu_flags;
    port = (PANYPORT)0;
    if (dcu_flags & PKT_FLAG_SIGNAL)
        port = DCUTOCONTROL(msg).port;

    /* Release the packet-unless it is flagged as a keeper      */
    if (!(dcu_flags & PKT_FLAG_KEEP))
    {
        DEBUG_LOG("tc_release_message() - threw DCU away", LEVEL_3, NOVAR, 0, 0);
        os_free_packet(msg);    /* Release message frees the packet */
    }

    /* If the caller wants notification the packet was sent let'm know     */
    /* do signal here: do not do this before freeing the packet or
       might wake-up task which will free the packet and then
       the dcu_flags might change */
    if (port)
    {
        /* Tell the port if the send worked   */
        port->ctrl.rtip_errno = errno_val;
        /* Signal TRUE if errno is 0 (no error) else False   */
        os_set_sent_signal(port, (BOOLEAN) (errno_val == 0));
    }
}

#if (INCLUDE_ARP)
/* ********************************************************************   */
/* ARP ROUTINES                                                           */
/* ********************************************************************   */

/* ********************************************************************   */
/* tc_arp_purge_timeout() - delete entry in arp cache                     */
/*                                                                        */
/* Process an entry in the arp cache that needs to be deleted due to      */
/* timeout, snmp request etc                                              */
void tc_arp_purge_timeout(int i)
{
    tc_arpcache[i].arpc_state = ARPC_STATE_FREE;
    tc_arp_qpurge((word)i); /* purge the queue for this entry */
}

/* ********************************************************************   */
/*  This routine is called periodically (default == 1 second).            */
/*  It scans the arp cache looking for reqests that have timed out        */
/*  or have become stale.                                                 */
/*                                                                        */
/*  Scan the arp cache. If ttl expires fire off                           */
/*  a retry, cancel an ARP_PENDING state or mark an entry stale.          */
/*  Flush queues of pending packets if there is no hope that they         */
/*  will be resolved.                                                     */
/*                                                                        */
/*  Called from the backstop routine in tc_tcpip_main() every second      */
/*                                                                        */
/*  Returns nothing                                                       */
/*                                                                        */

void tc_arp_timeout(dword gran)                                   /*__fn__*/
{
int i;

/*    DEBUG_LOG("\ntc_arp_timeout() entered", LEVEL_3, NOVAR, 0, 0);   */

    OS_CLAIM_TABLE(ARP_TMEOUT_TABLE_CLAIM)

    for (i=0; i < CFG_ARPCLEN; i++)   /* loop thru arp table */
    {
        switch(tc_arpcache[i].arpc_state)
        {
        case ARPC_STATE_FREE:
            continue;

        case ARPC_STATE_PENDING:
            /* decrement timeout/retry counter   */
            if (tc_arpcache[i].arpc_ttl >= gran)
                tc_arpcache[i].arpc_ttl -= gran;
            else
                tc_arpcache[i].arpc_ttl = 0;

            DEBUG_LOG("tc_arp_timeout - arp/gw index = ", LEVEL_3, EBS_INT1, i, 0);

            /* if timeout   */
            if (!tc_arpcache[i].arpc_ttl)
            {
                DEBUG_LOG("tc_arp_timeout - timeout, check for retry index = ", LEVEL_3, EBS_INT1, i, 0);
                if (tc_arpcache[i].arpc_nretries)
                {
                    tc_arpcache[i].arpc_nretries -= 1;

#if (DISPLAY_ARP_RETRIES)
                    DEBUG_ERROR("tc_arp_timeout - retries left = ", 
                        EBS_INT1, tc_arpcache[i].arpc_nretries, 0);
                    DEBUG_ERROR("tc_arp_timeout - IP addr arping ", 
                        IPADDR, tc_arpcache[i].arpc_ip_addr, 0);
#else
                    DEBUG_LOG("tc_arp_timeout - retries left = ", 
                        LEVEL_3, EBS_INT1, tc_arpcache[i].arpc_nretries, 0);
                    DEBUG_LOG("tc_arp_timeout - IP addr arping ", 
                        LEVEL_3, IPADDR, tc_arpcache[i].arpc_ip_addr, 0);
#endif

                    /* Retries remaining. Try again   */
                    tc_arpcache[i].arpc_ttl = ARPC_REQ_TIMEOUT;
                    tc_arp_send(tc_arpcache[i].pi, tc_arpcache[i].arpc_ip_addr);
                }

                else
                {
                    /* No retries remaining. purge output queues   */
                    tc_arp_purge_timeout(i);
                }
            }
            break;
        case ARPC_STATE_RESOLVED:
            tc_arpcache[i].arpc_ttl -= gran;
            if (!tc_arpcache[i].arpc_ttl)
                 tc_arpcache[i].arpc_state = ARPC_STATE_FREE;
            break;
        default:
            DEBUG_ERROR("tc_arp_to - unknown arpc_state: ", EBS_INT1, 
                tc_arpcache[i].arpc_state, 0);
            break;
        }   /* end of switch */
    }
    OS_RELEASE_TABLE()
}

/* ********************************************************************   */
/* tc_arp_cachelook() - find entry in arp cache                           */
/*                                                                        */
/*  Search the cache for the entries which are not free with ip address   */
/*  at ipn.                                                               */
/*                                                                        */
/*  The cache should be locked                                            */
/*                                                                        */
/*  Returns the index in the arp cache. Or returns -1 if not found.       */
/*                                                                        */

static int tc_arp_cachelook(PFBYTE ipn)           /*__fn__*/
{
int i,found;

    found = -1;

    DEBUG_LOG("tc_arp_cachloop - looking for ", LEVEL_3, IPADDR, ipn, 0);

    /* linear search to see if we already have this entry   */
    for (i=0; found<0 && i<CFG_ARPCLEN; i++) 
    {
        if ( (tc_arpcache[i].arpc_state != ARPC_STATE_FREE) &&
             (tc_cmp4(ipn, tc_arpcache[i].arpc_ip_addr, 4)) )
            found = i;
    }
    return(found);
}

/* ********************************************************************    */
/* tc_arp_cachealloc() - allocate a arp cache entry                        */
/*                                                                         */
/* Search the cache for a free entry or one that may be reused. Return the */
/*  index or -1 if not found.                                              */
/*                                                                         */
/* The cache should be locked                                              */
/*                                                                         */
/* Returns the index in the arp cache. Or returns -1 if not found.         */
/*                                                                         */

static int tc_arp_cachealloc()                          /*__fn__*/
{
int   i,found;
dword timer;

    timer = arpc_res_tmeout;
    found = -1;

    for (i=0; i<CFG_ARPCLEN; i++) 
    {
        /* FREE is 0. (the initial value)   */
        if (tc_arpcache[i].arpc_state == ARPC_STATE_FREE)
        {   found = i;   break; }

        /* only recycle entries in the resolved state. not pending    */
        /* take the oldest resolved entry.                            */
        if (tc_arpcache[i].arpc_state == ARPC_STATE_RESOLVED)
        {
            if (tc_arpcache[i].arpc_ttl <= timer)
            {
                timer = tc_arpcache[i].arpc_ttl;
                found = i;
            }
        }
    }

    return(found);
}


/* ********************************************************************    */
/* tc_arp_just_update_cache() -  update an arp cache entry                 */
/*                                                                         */
/*  We just received an ARP packet from a host which exists in our cache,  */
/*  so need to update ethernet address for that host in our cache          */
/*                                                                         */
/*  The cache should be locked                                             */
/*                                                                         */
/*      Returns nothing                                                    */
/*                                                                         */

static void tc_arp_just_update_cache(PFBYTE ipn, PFBYTE hrdn, PIFACE pi, int entry_num) /*__fn__*/
{
    DEBUG_LOG("tc_arp_update - cache entry", LEVEL_3, IPADDR, ipn, 0);

    /* do the update to the cache   */
    tc_movebytes((PFBYTE)tc_arpcache[entry_num].arpc_hw_addr, (PFBYTE)hrdn,
         ETH_ALEN);
    tc_mv4(tc_arpcache[entry_num].arpc_ip_addr, ipn, 4);
    tc_arpcache[entry_num].arpc_ttl = arpc_res_tmeout;
    if (pi && !tc_arpcache[entry_num].pi)
    tc_arpcache[entry_num].pi = pi;  /* save for SNMP */

    /* Now mark the state RESOLVED   */
    tc_arpcache[entry_num].arpc_state = ARPC_STATE_RESOLVED;

}

/* ********************************************************************     */
/* tc_arp_add_entry_to_cache() -  add a new entry to arp cache              */
/*                                                                          */
/*  We just received an ARP packet and we are the target protocol address   */
/*  so we need to add the senders protocol and ethernet address to our      */
/*  cache if it does not exist there yet                                    */
/*                                                                          */
/*                                                                          */
/*  The cache should be locked                                              */
/*                                                                          */
/*      Returns the index of the new entry if it was successfully added to  */
/*  cache otherwise it returns -1                                           */
/*                                                                          */

static int tc_arp_add_entry_to_cache(PFBYTE ipn, PFBYTE hrdn, PIFACE pi) /*__fn__*/
{
int found;

    DEBUG_LOG("tc_arp_update - add cache entry", LEVEL_3, IPADDR, ipn, 0);

    /* Allocate a cache entry   */
    found = tc_arp_cachealloc();

    if (found >= 0)
    {
    /* do the update to the cache   */
    tc_movebytes((PFBYTE)tc_arpcache[found].arpc_hw_addr, (PFBYTE)hrdn,
             ETH_ALEN);
    tc_mv4(tc_arpcache[found].arpc_ip_addr, ipn, 4);
    tc_arpcache[found].arpc_ttl = arpc_res_tmeout;
        if (pi && !tc_arpcache[found].pi)
        tc_arpcache[found].pi = pi;  /* save for SNMP */

    /* Now mark the state RESOLVED   */
    tc_arpcache[found].arpc_state = ARPC_STATE_RESOLVED;

    }
    return(found);
}

/* ********************************************************************   */
/* tc_arp_qsend() - send packets on arp queue entry                       */
/*                                                                        */
/*   Sends any packets enqueued on this request by setting each packets   */
/*   destination hardware address and putting it on the output queue.     */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */
static void tc_arp_qsend(word index)                       /*__fn__*/
{
DCU    msg;
PETHER pe;
PIFACE pi;

    do 
    {
        msg = os_rcvx_arpcache_list(index);
        if (msg)
        {
            pe = DCUTOETHERPKT(msg);
            tc_movebytes( (PFBYTE)pe->eth_dest,(PFBYTE)tc_arpcache[index].arpc_hw_addr ,ETH_ALEN);
            pi = DCUTOCONTROL(msg).pi_out;

            /* Call interface send. And give the result to release message.
               if there is someone waiting on the packet release message
               will wake him up */
            tc_do_interface_send(pi, msg);
        }
    } while (msg);
}

/* ********************************************************************   */
/* tc_arp_qpurge() - purge packets on arp cache entry                     */
/*                                                                        */
/*   Purges all packets enqueued on this request by returning each packet */
/*   to the free packet exchange. (called when an arp request times out)  */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */
static void tc_arp_qpurge(word index)                             /*__fn__*/
{
DCU msg;
#if (INCLUDE_TCP)
PTCPPORT port;
#endif

    do 
    {
        msg = os_rcvx_arpcache_list(index);
        if (msg)
        {
#if (INCLUDE_TCP)
            /* set up condition such that tc_tcp_timeout will detect      */
            /* the failure (same condition as if it had given up retries) */
            port = (PTCPPORT)(DCUTOCONTROL(msg).port);
            if (port)
            {
                if (port->ap.port_type == TCPPORTTYPE)
                {
                    DEBUG_ERROR("tc_arp_qpurge - giveup retry", NOVAR, 0, 0);
                    port->ap.port_flags |= RETRANS_EN;
                    port->ap.port_flags |= RETRANS_RUNNING;
                    port->sincetime = CFG_RETRANS_TMO + 1;
                    port->lasttime = port->rto + 1;
                    DEBUG_LOG("tc_tcp_force_timeout - port_flags = ", LEVEL_3, EBS_INT1, 
                            port->ap.port_flags, 0);
                }
            }
#endif

            DEBUG_LOG("tc_arp_qpurge - purge arp cache - rqst timed out", LEVEL_3, NOVAR, 0, 0);
            tc_release_message(msg, ETIMEDOUT);
        }
    } while (msg);
}

/* ********************************************************************   */
/* tc_arp_send() - send an arp request                                    */
/*                                                                        */
/*   Sends an arp request trying to resolve the IP address ipn.           */
/*                                                                        */
/*  Returns errno value where 0 means success                             */
/*                                                                        */
int tc_arp_send(PIFACE pi, PFBYTE ipn)            /*__fn__*/
{
DCU     msg;
PARPPKT pa;
PETHER  pe;

    DEBUG_LOG("tc_arp_send entered", LEVEL_3, NOVAR, 0, 0);

    /* grab a buffer to send the arp request out on (will be freed when sent)   */
    msg = os_alloc_packet(sizeof(*pa)+ETH_HLEN_BYTES, ARP_SEND_ALLOC);
    if (!msg)
    {
        DEBUG_LOG("ERROR(rtip) : tc_arp_send - os_alloc_packet failed", LEVEL_3, NOVAR, 0, 0);
        return(ENOPKTS);
    }

    pa = DCUTOARPPKT(msg);
    pe = DCUTOETHERPKT(msg);

    tc_movebytes((PFBYTE)pe->eth_dest, (PFBYTE)broadaddr, ETH_ALEN);   /* hardware place to send to */
    tc_movebytes((PFBYTE)pe->eth_source, (PFBYTE)pi->addr.my_hw_addr, ETH_ALEN);   /* Me */
    pe->eth_type = hs2net(EARP);
    pa->ar_hw_type = hs2net(HTYPE);              /* Type, (redundant)  */
    pa->ar_pr_type = hs2net(ARPPRO);             /* network order reply opcode  */
    pa->ar_hw_len = ETH_ALEN;
    pa->ar_pr_len = 4;
    pa->ar_opcode = hs2net(ARPREQ);              /* network order reply opcode  */
    tc_movebytes((PFBYTE)pa->ar_sha, (PFBYTE) pi->addr.my_hw_addr, ETH_ALEN);
                                                      /* My hw address    */
    tc_mv4(pa->ar_spa, pi->addr.my_ip_addr, 4); 
                                                     /* My IP address    */
    tc_movebytes((PFBYTE)pa->ar_tha, (PFBYTE)broadaddr, ETH_ALEN);  
                                                     /* His hw address    */
    tc_mv4(pa->ar_tpa, ipn,4);                       /* His IP address  */

    /* Enqueue the reply for sending over the wire    */
    DCUTOPACKET(msg)->length = sizeof(*pa)+ETH_HLEN_BYTES;
    return(tc_interface_send(pi, msg));
}


/* ********************************************************************   */
/* removes references to port in the arp cache; called when a port        */
/* is being freed                                                         */
void tc_arp_closeport(PANYPORT port)                            /*__fn__*/
{
int index;
DCU msg;

/*    DEBUG_LOG("tc_arp_closeport() entered", LEVEL_3, NOVAR, 0, 0);   */
    OS_CLAIM_TABLE(ARP_TMEOUT_TABLE_CLAIM)

    for (index=0; index < CFG_ARPCLEN; index++)   /* loop thru arp table */
    {
        if ( (tc_arpcache[index].arpc_state == ARPC_STATE_PENDING) ||
             (tc_arpcache[index].arpc_state == ARPC_STATE_RESOLVED) )
        {
            OS_CLAIM_CRITICAL(ARPCP_CLAIM_CRITICAL)
            msg = (DCU)(tc_arpcache[index].ctrl.msg_list);
            while (msg)
            {
                if (port == DCUTOCONTROL(msg).port)
                    DCUTOCONTROL(msg).port = (PANYPORT)0;
                msg = (DCU)
                    os_list_next_entry_off(tc_arpcache[index].ctrl.msg_list, 
                                       (POS_LIST)msg, PACKET_OFFSET);
            }
            OS_RELEASE_CRITICAL();
        }
    }
    OS_RELEASE_TABLE()
}
#endif  /* INCLUDE_ARP */


/* ********************************************************************   */
/* RARP FUNCTIONS                                                         */
/* ********************************************************************   */

#if (INCLUDE_RARP)
/* ********************************************************************   */
/* tc_rarp_send() - send a RARP request                                   */
/*                                                                        */
/*   Formats and sends a RARP request on interface pi.                    */
/*                                                                        */
/*   Return 0 if successful, ERRNO if not                                 */
/*                                                                        */

int tc_rarp_send(PIFACE pi)            /*__fn__*/
{
DCU     msg;
PARPPKT pa;
PETHER  pe;

    /* grab a buffer to send the arp request out on   */
    msg = os_alloc_packet(sizeof(*pa)+ETH_HLEN_BYTES, RARP_SEND_ALLOC);
    if (!msg)
    {
        DEBUG_LOG("ERROR(rtip) : tc_rarp_send - os_alloc_packet failed", LEVEL_3, NOVAR, 0, 0);
        return(ENOPKTS);
    }

    pa = DCUTOARPPKT(msg);
    pe = DCUTOETHERPKT(msg);

    tc_movebytes((PFBYTE)pe->eth_dest,(PFBYTE)broadaddr,ETH_ALEN);   
                                                  /* hw place to send to    */
    tc_movebytes((PFBYTE)pe->eth_source,(PFBYTE)pi->addr.my_hw_addr,ETH_ALEN);
                                                 /* Me    */
    pe->eth_type   = hs2net(ERARP);
    pa->ar_hw_type = hs2net(HTYPE);              /* Type, (redundant)  */
    pa->ar_pr_type = hs2net(ARPPRO);             /* network order protocol */
    pa->ar_hw_len = ETH_ALEN;
    pa->ar_pr_len = 4;
    pa->ar_opcode =  hs2net(RARPQ);              /* network order opcode  */
    tc_movebytes((PFBYTE)pa->ar_sha, (PFBYTE)pi->addr.my_hw_addr, ETH_ALEN);
                                                 /* My hw address    */
    tc_movebytes((PFBYTE)pa->ar_tha, (PFBYTE)pi->addr.my_hw_addr, ETH_ALEN);
                                                 /* My hw address    */

    /* Enqueue the reply for sending over the wire    */
    DCUTOPACKET(msg)->length = sizeof(*pa)+ETH_HLEN_BYTES;
    return(tc_interface_send(pi, msg));
}
#endif      /* INCLUDE_RARP */

/* ********************************************************************   */
/* RARP SERVER FUNCTIONS                                                  */
/* ********************************************************************   */

#if (INCLUDE_RARP_SRV)

/* ********************************************************************    */
/* tc_rarp_reply() - reply to a RARP request                               */
/*                                                                         */
/*   Sends a reply to a RARP request.                                      */
/*   NOTE: you need to fill in the table that feeds tc_rarp_lookup(), i.e. */
/*         rt                                                              */
/*                                                                         */
/*   Returns nothing                                                       */

void tc_rarp_reply(PIFACE pi, DCU msg, PFBYTE ip_address)    /*__fn__*/
{
PARPPKT pa;
PETHER  pe;

    pa = DCUTOARPPKT(msg);
    pe = DCUTOETHERPKT(msg);

    /* Return the ether net packet by copying the source into the dest   */
    tc_movebytes((PFBYTE)pe->eth_dest,(PFBYTE)pe->eth_source,ETH_ALEN);   
                                                    /* hw place to send to    */
    tc_movebytes((PFBYTE)pe->eth_source,(PFBYTE)pi->addr.my_hw_addr,ETH_ALEN);
                                                   /* My ether address    */

    /* Put the RARPER's IP address in the target protocol address   */
    /* The hardware address is already in target.                   */
    tc_mv4(pa->ar_tpa, ip_address,4);

    /* Supply my ip and ethernet address   */
    tc_mv4(pa->ar_spa, pi->addr.my_ip_addr,4);
    tc_movebytes((PFBYTE)pa->ar_sha, (PFBYTE)pi->addr.my_hw_addr ,ETH_ALEN);
                                                   /* My hw address    */

    /* Reload the packet. This is redundant since the packet was set up by the   */
    /* sender, but it documents the packet structure so we do it.                */
    pe->eth_type = hs2net(ERARP);
    pa->ar_hw_type = hs2net(HTYPE);              /* Type, (redundant)  */
    pa->ar_pr_type = hs2net(ARPPRO);             /* network order protocol */
    pa->ar_hw_len  = ETH_ALEN;
    pa->ar_pr_len  = 4;

    /* Set the opcode to reply   */
    pa->ar_opcode = hs2net(RARPR);               /* network order opcode  */

    /* Enqueue the reply for sending over the wire    */
    DCUTOPACKET(msg)->length = sizeof(*pa)+ETH_HLEN_BYTES;
    tc_interface_send(pi, msg);
}

/* ********************************************************************   */
/* tc_rarp_lookup() - look for a match in the rarp table                  */
/*                                                                        */
/*  Given an ethernet address look up its IP address in a table.          */
/*  We only have two stations "scott" and "rachel" so we return           */
/*  either of their addresses if a match occurs.                          */
/*                                                                        */
/*  If you generalize this the rarp server will be fully functional       */
/*                                                                        */

PFBYTE tc_rarp_lookup(PFBYTE ether_address)                   /*__fn__*/
{
dword *p;
int i;
    
    for (i = 0; ; i++)
    {
        /* Look for null termination   */
        p = (dword *) rt[i].ip_addr;
        if (!*p)
            break;
        if (tc_comparen(ether_address,(PFBYTE)rt[i].ether_addr,ETH_ALEN))
            return((PFBYTE ) rt[i].ip_addr);
    }
    return((PFBYTE ) 0);
}
#endif  /* INCLUDE_RARP_SRV */

#endif  /* INCLUDE_IPV4 */

