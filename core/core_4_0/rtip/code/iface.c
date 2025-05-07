/*                                                                        */
/* IFACE.C - Interface functions                                          */
/*                                                                        */
/* EBS - RTIP                                                             */
/*                                                                        */
/* Copyright Peter Van Oudenaren , 1993                                   */
/* All rights reserved.                                                   */
/* This code may not be redistributed in source or linkable object form   */
/* without the consent of its author.                                     */
/*                                                                        */
/* Module description:                                                    */
/*   This module provides a portable interface layer to the device        */
/*   drivers and all the routines which access/modify the routing table.  */
/*   The implementor fills in device driver entry points in a table in    */
/*   tcdevtbl.c.   All RTIP device accesses are done through routines in  */
/*   this module. The driver is never directly called.                    */
/*                                                                        */

/*  Functions in this module                                              */
/*  tc_ino2_iface      - Given an interface number returns the associated */
/*                       interface structure.                             */
/*  tc_interface_init  - One time strtup of an interface                  */
/*  tc_interface_open  - Open an interface.                               */
/*  tc_interface_send  - Request that a packet be sent                    */
/*  tc_interface_stats - Return driver statistics for an interface        */
/*  tc_interface_close - Close an interface.                              */


#include "osenv.h"  /* IPW */
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include <string.h>
#include "osport.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_SNMP))
#include "snmp.h"     /* IPW */
#endif
#include "rtipdbug.h"
#if (defined(INCLUDE_RTIP))
#if (defined(INCLUDE_PPP))
#include "ppp.h"
#endif
#endif
#include "os.h"
#include "inlines.h"


#define DEBUG_RT     0
#define DEBUG_USECNT 0          /* debug info for routing table use count */
#define DEBUG_LOOP   0
#define DISPLAY_OUTPUT_PKT 0    /* if set, interface_write will call */
                                /* DEBUG_LOG to print output pkt   */
#define MEASURE_MAX_OUT_QUE 1
#if (MEASURE_MAX_OUT_QUE)
long max_out_queue = 0;
#endif

/* start xmit completion timer (add 1 to ensure at least   */
/* one second has passed before decrementing the           */
/* timer)                                                  */
#define START_XMIT_TIMER(pi) \
  pi->xmit_done_timer = (pi->pdev && (pi->pdev->iface_type == RS232_IFACE)) \
                          ? (CFG_RS232_XMIT_TIMER + 1) \
                          : (CFG_ETHER_XMIT_TIMER + 1);
                          
/* ********************************************************************   */
#if (INCLUDE_ROUTING_TABLE)
static BOOLEAN rt_match(PFCBYTE dest_ip_addr, PROUTE prt);
#endif
void    finish_interface_close(PIFACE pi);
int     loop_xmit(PIFACE pi, DCU msg);
BOOLEAN _tc_interface_mcast(PIFACE pi, PFBYTE mclist, int nipaddrs, int add);
BOOLEAN interface_mcast_entry(PIFACE pi, PFCBYTE mcast_ip_addr, int op);
BOOLEAN setup_mcast(PIFACE pi);
BOOLEAN save_mcast_entry(PIFACE pi, PFCBYTE mcast_ip_addr, 
                         PFBYTE mcast_eth_addr);
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
void igmp_send_report(PIFACE pi, PFBYTE ip_addr);
#endif
#if (INCLUDE_IGMP_V2)
void igmp_leave_group(PIFACE pi, PFBYTE mcast_ip_addr);
#endif

/* ********************************************************************   */
/*  Interface device table.                                               */
/*  The device drive is attached to the interface structure by pointing   */
/*  the interface structure at the dev table entry.                       */
extern EDEVTABLE  *devices_ptr;
extern int  total_devices;
extern int  default_mcast_iface;

#if (INCLUDE_ROUTING_TABLE)
extern ROUTE  rt_table[CFG_RTSIZE];   /* routing table */
extern POS_LIST root_rt_default;
#else
extern byte  default_gateway_address[IP_ALEN];
#endif
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
extern const byte  ip_igmp_all_hosts[IP_ALEN];
#endif

/* ********************************************************************   */
/* ROUTING TABLE ROUTINES                                                 */
/* ********************************************************************   */

#if (INCLUDE_ROUTING_TABLE)
/* ********************************************************************   */
/* rt_get_output() - get interface and IP address to send pkt to          */
/*                                                                        */
/*   Gets interface and IP address from routing table for an IP address.  */
/*   If the entry is for a gateway, sets send_addr to the gateway         */
/*   address from the routing table.  If the entry is not for a gateway,  */
/*   sets send_addr to dest_ip_addr.                                      */
/*                                                                        */
/*   Returns interface to send to or -1 if no entry found.  Also sets     */
/*   send_addr to IP address to send to.                                  */

int rt_get_output(PFBYTE dest_ip_addr, PFBYTE send_addr, PANYPORT port, BOOLEAN *is_gw)  /*__fn__*/
{
PROUTE prt;
int    iface_no;
int    device_off;
PIFACE pi;
    
    if (is_gw)
        *is_gw = FALSE;

    /* check if sending to itself; if so then send to loopback interface   */
    if ( (pi=tc_get_local_pi(dest_ip_addr)) != (PIFACE)0 )
    {
        /* the device is not in loopback mode, so send to LOOPBACK device   */
        /* if it is open                                                    */
        device_off = tc_find_device_minor(LOOP_DEVICE, -1);
        pi = tc_ino2_device(device_off);
        if ( (device_off < 0) || !pi )
            return(-1);
        if (send_addr)
            tc_mv4(send_addr, dest_ip_addr, IP_ALEN);
        return(pi->ctrl.index);
    }
    prt = rt_get(dest_ip_addr);
    if (prt)
    {
        /* save info from the entry into send_addr                    */
        /* NOTE: do not need to claim semaphore here since usecnt     */
        /*       is incremented, therefore, entry cannot be deleted   */
        /*       or modified (except ttl) until usecnt is decremented */
        /*       by rt_free                                           */

        /* set address to send to, i.e. if gateway entry, get from     */
        /* gateway entry in table, if not gateway send to dest address */
        /* connected to                                                */
        if (send_addr)
        {
            if (prt->rt_flags & RT_GW)
                tc_mv4(send_addr, prt->rt_gw, IP_ALEN);     /* gateway */
            else
                tc_mv4(send_addr, dest_ip_addr, IP_ALEN);       /* local */
        }

        iface_no = prt->rt_iface;

        /* get interface before decrement usecnt   */
#if (DEBUG_RT)
            DEBUG_LOG("rt_get_output() - interface to send to = ", LEVEL_3, 
                EBS_INT1, iface_no, 0);
#endif

        if (is_gw && (prt->rt_flags & RT_GW))
        {
            *is_gw = TRUE;
#if (INCLUDE_BUILD_STATIC_ROUTES)
            if (tc_cmp4(prt->rt_dest, RT_DEFAULT, IP_ALEN))
            {
                rt_add(dest_ip_addr, ip_ffaddr, prt->rt_gw, prt->rt_metric, 
                       prt->rt_iface, prt->rt_ttl, prt->rt_tag, SNMP_LOCAL);
            }
#endif
        }

#if (DEBUG_USECNT)
        DEBUG_ERROR("rt_get_output: port = ", EBS_INT1, port, 0);
#endif
#if (INCLUDE_RT_LOCK)
        /* either save prt for freeing later or free it now   */
        if (port)
        {
#if (DEBUG_USECNT)
            DEBUG_ERROR("rt_get_output: port->prt = ", DINT1, prt, 0);
#endif
            port->prt = prt;
        }
        else
            rt_free(prt);
#endif

        return(iface_no);
    }

    return(-1);
}


/* ********************************************************************   */
/* rt_get() - get entry in routing table for an IP address                */
/*                                                                        */
/*   Get and return a routing table entry which matches an IP address.    */
/*                                                                        */
/*   Returns the routing table entry which matches the IP address         */
/*                                                                        */

PROUTE rt_get(PFCBYTE dest_ip_addr)                      /*__fn__*/
{
int    i;
PROUTE prt;
PROUTE gw_prt;
PROUTE net_prt;
byte   net_masklen;
byte   gw_masklen;

    OS_CLAIM_TABLE(RT_GET_TABLE_CLAIM)

    gw_prt = 0;
    gw_masklen = 0;
    net_prt = 0;
    net_masklen = 0;
    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        /* if entry is not valid, continue   */
#if (INCLUDE_RIP)
        if ( RT_FREE(prt) || (prt->rt_flags & RT_DEL) || 
             (prt->rt_metric == RTM_INF) )
#else
        if ( RT_FREE(prt) || (prt->rt_flags & RT_DEL) )
#endif
        {
            prt = (PROUTE)0;
            continue;       
        }

        /* see if the current entry is a match but the matches will   */
        /* be prioritized where hosts, then networks then gateways    */
        /* are the priorities                                         */
        if ( !tc_cmp4(prt->rt_dest, RT_DEFAULT, IP_ALEN) && /* if not default gw */
             rt_match(dest_ip_addr, prt) )
        {
            /* found a match;                             */
            /* if host entry (highest priority) then done */
            if ( tc_cmp4(prt->rt_mask, ip_ffaddr, IP_ALEN) &&
                 !(prt->rt_flags & RT_GW) )
            {
#if (DEBUG_RT)
                    DEBUG_LOG("rt_get - found non-gw interface,metric = ", 
                        LEVEL_3, EBS_INT2, prt->rt_iface, prt->rt_metric);                  
#endif
                break;
            }

            /* if network entry, save it in case do not find host entry   */
            else if (!(prt->rt_flags & RT_GW))  /* if not gateway */
            {
                if (prt->rt_masklen > net_masklen)
                {
                    net_prt = prt;
                    net_masklen = prt->rt_masklen;
                }
#if (DEBUG_RT)
                    DEBUG_LOG("did not break-found network entry", LEVEL_3, NOVAR, 0, 0);
#endif
            }

            /* gateway entry, save if in case do not find host or network   */
            /* entry                                                        */
            else
            {
                if (prt->rt_masklen > gw_masklen)
                {
                    gw_prt = prt;
                    gw_masklen = prt->rt_masklen;
                }
#if (DEBUG_RT)
                    DEBUG_LOG("did not break-found gw entry", LEVEL_3, NOVAR, 0, 0);
#endif
            }
        }
        prt = (PROUTE)0;
    }

    /* get network entry if did not find host entry   */
    if (!prt) 
    {
        /* get network entry if did not find host entry     */
        if (net_prt)
            prt = net_prt;

        /* get gatway if did not find host or network entry     */
        else if (gw_prt)
            prt = gw_prt;

        /* get default gateway if did not find one     */
        else
            prt = (PROUTE)root_rt_default;  /* may be null also. */
    }

    if (prt)
    {
#if (INCLUDE_RT_LOCK)
        prt->rt_usecnt++;
#if (DEBUG_USECNT)
            DEBUG_ERROR("rt_get: use cnt incr:", EBS_INT2, prt->rt_usecnt, prt);
#endif
#endif
#if (DEBUG_RT)
            DEBUG_LOG("rt_get - found interface = ", LEVEL_3, EBS_INT1, prt->rt_iface, 0);
#endif
    }
    else
    {
#if (DEBUG_RT)
            DEBUG_ERROR("rt_get failed", NOVAR, 0, 0);
#endif
    }

    OS_RELEASE_TABLE()

    return(prt);
}

/* ********************************************************************   */
/* rt_match() - determines if IP address matches a routing table entry    */
/*                                                                        */
/*   Determines if IP address when masked by the mask in the routing      */
/*   table entry matches the routing table entry.                         */
/*                                                                        */
/*   Returns TRUE if entry matches, FALSE if it does not                  */
/*                                                                        */

static BOOLEAN rt_match(PFCBYTE dest_ip_addr, PROUTE prt)   /*__fn__*/
{
#if (LONG_W_ALLIGN)
int i;
#endif

#if (DEBUG_RT)
        DEBUG_LOG("rt_match: dest_ip_addr = ", LEVEL_3, IPADDR, dest_ip_addr, 0);
        DEBUG_LOG("rt_match: prt->rt_dest = ", LEVEL_3, IPADDR, prt->rt_dest, 0);
        DEBUG_LOG("rt_match: prt->rt_mask = ", LEVEL_3, IPADDR, prt->rt_mask, 0);
        DEBUG_LOG("rt_match: prt->rt_iface = ", LEVEL_3, EBS_INT1, prt->rt_iface, 0);
#endif

#if (LONG_W_ALLIGN)
    for (i=3; i>= 0; i--)
    {
        if ( (prt->rt_mask[i] & dest_ip_addr[i]) !=  
             (prt->rt_mask[i] & prt->rt_dest[i]) )
        {
#if (DEBUG_RT)
                DEBUG_LOG("rt_match: it did not match", LEVEL_3, NOVAR, 0, 0);
#endif
            return(FALSE);
        }
    }
#if (DEBUG_RT)
        DEBUG_LOG("rt_match: it matched", LEVEL_3, NOVAR, 0, 0);
#endif
    return(TRUE);
#else
    return( (BOOLEAN)((*(dword*)prt->rt_mask & *(dword*)dest_ip_addr) ==
                      (*(dword*)prt->rt_mask & *(dword*)prt->rt_dest)) );
#endif
}
#endif      /* INCLUDE_ROUTING_TABLE */


/* ********************************************************************     */
/* rt_add_one() - adds an entry to routing table                            */
/*                                                                          */
/*   NOTE: if entry is not a gateway (gw = 0), gw will be set to the local  */
/*         IP address of the outgoing interface                             */
/*   NOTE: for default entry, net should be ip_nulladdr or RT_DEFAULT       */
/*                                                                          */
/*   Returns 0 if entry added, -1 if not added due to no entry available.   */
/*   Sets errno upon error.                                                 */
/*                                                                          */

#if (defined(INCLUDE_SNMP))
int rt_add_one(PFCBYTE dest, PFCBYTE mask, PFCBYTE gw, dword metric,   /*__fn__*/
               int iface, int ttl, int tag, int snmp_proto)              /*__fn__*/
#else
int rt_add_one(PFCBYTE dest, PFCBYTE mask, PFCBYTE gw, dword metric,   /*__fn__*/
               int iface, int ttl, int tag)              /*__fn__*/
#endif
{
#if (INCLUDE_ROUTING_TABLE)
int     i,j;
byte    m,masklen;
PROUTE  prt, prt_free;
PIFACE  pi;
BOOLEAN gw_match;

    /* check if interface exists and is open   */
    if ((pi = tc_ino2_iface(iface, SET_ERRNO)) == 0)  /* will set errno */
        return(-1);

    /* calculate number of significant 1 bits in mask (used for best   */
    /* fit match)                                                      */
    masklen = 0;
    for (j=0; j<4; j++)
    {
        for (m=1; m!=0; m <<= 1)
        {
            if (m & mask[j])
                masklen++;
        }
    }

    OS_CLAIM_TABLE(RT_ADD_TABLE_CLAIM)

    /* check if entry already exists and find a free entry    */
    /* NOTE: an entry is free if ttl (time to live) is 0      */
    prt_free = (PROUTE)0;
    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        /* first compare gateway           */
        gw_match = TRUE;
        if ( (prt->rt_flags & RT_GW) && gw)
        {
            /* both are gateways   */
            if (!tc_cmp4(prt->rt_gw, gw, IP_ALEN) )
                gw_match = FALSE;
        }
        else if ((prt->rt_flags & RT_GW) || gw)
        {
            /* one is a gateway but the other isn't   */
            gw_match = FALSE;
        }

        /* if entry already exists   */
        if (!RT_FREE(prt))
        {
            if ( tc_cmp4((prt->rt_dest), dest, IP_ALEN) &&
                 (prt->rt_masklen == masklen) &&
                 gw_match )
            {
                prt->rt_opencnt++;
                OS_RELEASE_TABLE()
                return(0);
            }
        }
        if (RT_FREE(prt) && !prt_free)
        {
            prt_free = prt;
            j = i;
        }
    }

    /* insert new info in entry   */
    if (prt_free)
    {
        DEBUG_LOG("rt_add - added to entry at offset = ", LEVEL_3, EBS_INT1, j, 0);
        tc_mv4((prt_free->rt_dest),  dest,  IP_ALEN);
        tc_mv4((prt_free->rt_mask), mask, IP_ALEN);
        prt_free->rt_iface  = iface;
        metric = (metric == RT_USEIFACEMETRIC)? pi->addr.metric : metric;
        metric = (metric > RTM_INF)? RTM_INF : metric;
        prt_free->rt_metric = metric; 
        prt_free->rt_flags  = RT_CHANGED;
#if (INCLUDE_RT_TTL)
        prt_free->rt_ttl    = ttl;
#else
        ARGSUSED_INT(ttl);
        prt_free->rt_flags |= RT_INUSE;
#endif
        prt_free->rt_masklen = masklen;
        prt_free->rt_opencnt = 1;

        if (gw)
        {
            prt_free->rt_flags  |= RT_GW;
            tc_mv4((prt_free->rt_gw), gw, IP_ALEN);

            /* if default gateway, add to list of default gateways   */
            if (tc_cmp4(dest, (RT_DEFAULT), IP_ALEN))
            {
                root_rt_default = 
                    os_list_add_rear_off(root_rt_default,
                                        (POS_LIST)prt_free, ROUTE_OFFSET);
            }

        }
        else
        {
            tc_mv4((prt_free->rt_gw), pi->addr.my_ip_addr, IP_ALEN);
        }
        prt_free->rt_tag = tag;
#if (INCLUDE_RT_LOCK)
        prt_free->rt_usecnt = 0;
#if (DEBUG_USECNT)
        DEBUG_ERROR("rt_add_one: use cnt clear:", DINT2, prt_free->rt_usecnt, prt_free);
#endif
#endif
        DEBUG_LOG("Routing Table Entry", LEVEL_3, RT_ENTRY, j, 0);

#if (defined(INCLUDE_SNMP))
            prt_free->snmp_proto = snmp_proto;
            calc_sys_up_time();
            prt_free->route_age = MIB_VAR(SysUpTime);
#endif

        OS_RELEASE_TABLE()
#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE && INCLUDE_UDP)
        /* Since rotues may have changed clear all sockets that may be
        caching a route */
        clear_udp_iface_cache();
#endif

#if (INCLUDE_RIP && !CFG_RIP_LISTEN_ONLY)
        _rip_trigger_update();
#endif
        return(0);
    }       /* end of if adding a new entry */

    OS_RELEASE_TABLE()
#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE && INCLUDE_UDP)
    /* Since rotues may have changed clear all sockets that may be
       caching a route */
    clear_udp_iface_cache();
#endif
    return(set_errno(ERTFULL));

#else
    ARGSUSED_INT(iface);
    ARGSUSED_INT(ttl);
    ARGSUSED_PVOID(dest);
    ARGSUSED_PVOID(mask);

    /* if there is a gateway, save the address   */
    if (gw) 
    {
        tc_mv4(default_gateway_address, gw, IP_ALEN);
    }
    return(0);
#endif
}

#if (INCLUDE_ROUTING_TABLE)
/* ********************************************************************   */
/* rt_add_from_iface() - adds an entry to routing table for the interface */
/*                                                                        */
/*   Adds entry to routing table for the interface.  If the interface     */
/*   is a ethernet interface, it adds a network entry (non-host).  If it  */
/*   is slip or loopback, it adds a host entry.                           */
/*                                                                        */
/*   NOTE: xn_set_ip must have been called prior to this routine          */
/*                                                                        */
/*   Returns 0 if entry added, -1 if not added due to no entry available. */
/*   Sets errno upon error.                                               */
/*                                                                        */
int rt_add_from_iface(PIFACE pi)       /*__fn__*/
{
byte net_addr[IP_ALEN];
int  i;
int  ret_val;

    /* for ethernet or cable interface and rs232 where remote address       */
    /* is unknown, set non-host (i.e. network) entry                        */
    /*    net    = my_ip_addr & my_ip_mask                                  */
    /*    mask   = interface mask                                           */
    /*    gw     = 0                                                        */
    /*    metric = default for this iface                                   */
    /*    ttl    = no timeout                                               */
    if ( (pi->pdev->iface_type == ETHER_IFACE) ||
         (pi->pdev->iface_type == CABLE_IFACE) ||
         ((pi->pdev->iface_type == RS232_IFACE) && 
           tc_cmp4(pi->addr.his_ip_addr, ip_nulladdr, IP_ALEN)) )
    {
        for (i=3; i>= 0; i--)
            net_addr[i] = (byte)(pi->addr.my_ip_mask[i] & pi->addr.my_ip_addr[i]);

        return(rt_add(net_addr, pi->addr.my_ip_mask, 0, 
                     pi->addr.metric, pi->ctrl.index, RT_INF, 0, SNMP_LOCAL));  /* INCLUDE_RIP */
    }

    /* for loopback and slip/ppp interfaces, set host entry              */
    /*    net    = his_ip_addr (CSLIP/SLIP/PPP), my_ip_addr (LOOP BACK)  */
    /*    mask   = all fs (CSLIP/SLIP), ff000000 (LOOP BACK)             */
    /*    gw     = 0                                                     */
    /*    metric = iface cost                                            */
    /*    ttl    = no timeout                                            */
    else if (pi->pdev->iface_type == LOOP_IFACE)
    {
        if (pi->addr.my_ip_addr[0] == 0x7f)
        {
            return(rt_add(pi->addr.my_ip_addr, (PFCBYTE)ip_lbmask, 0,
                          pi->addr.metric, pi->ctrl.index, RT_INF, 0, SNMP_LOCAL));  /* INCLUDE_RIP */
        }
        else
        {
            ret_val = rt_add(pi->addr.my_ip_addr, (PFCBYTE)ip_ffaddr, 0,
                             pi->addr.metric, pi->ctrl.index, RT_INF, 0, SNMP_LOCAL); /* INCLUDE_RIP */
            if (ret_val < 0)
                return(ret_val);
            net_addr[0] = 0x7f;
            net_addr[1] = 0x00;
            net_addr[2] = 0x00;
            net_addr[3] = 0x01;
            return(rt_add(net_addr, (PFCBYTE)ip_lbmask, 0, pi->addr.metric,
                          pi->ctrl.index, RT_INF, 0, SNMP_LOCAL)); /* INCLUDE_RIP */
        }
    }
    else if (pi->pdev->iface_type == RS232_IFACE) 
        return(rt_add(pi->addr.his_ip_addr, (PFCBYTE)ip_ffaddr, 0,
                     pi->addr.metric, pi->ctrl.index, RT_INF, 0, SNMP_LOCAL));  /* INCLUDE_RIP */

    else
    {
        DEBUG_ERROR("rt_add_from_iface() - unknown device", NOVAR, 0, 0);
        return(-1);     /* internal error */
    }
}

/* ********************************************************************        */
/* rt_del_from_iface() - deletes an entry from routing table for the interface */
/*                                                                             */
/*   Deletes an entry from routing table for the interface.  If the interface  */
/*   is a ethernet interface, it deletes a network entry (non-host).  If it    */
/*   is slip or loopback, it deletes a host entry.                             */
/*                                                                             */
/*   NOTE: xn_set_ip must have been called prior to this routine               */
/*                                                                             */
/*   Returns 0 if entry deleted, -1 if not deleted due to no entry available.  */
/*   Sets errno upon error.                                                    */
/*                                                                             */
int rt_del_from_iface(PIFACE pi)       /*__fn__*/
{
byte net_addr[IP_ALEN];
int  i;

    /* for ethernet or cable interface and rs232 where remote address       */
    /* is unknown, delete non-host (i.e. network) entry                     */
    /*    net    = my_ip_addr & my_ip_mask                                  */
    /*    mask   = interface mask                                           */
    if ( (pi->pdev->iface_type == ETHER_IFACE) ||
         (pi->pdev->iface_type == CABLE_IFACE) ||
         ((pi->pdev->iface_type == RS232_IFACE) && 
           tc_cmp4(pi->addr.his_ip_addr, ip_nulladdr, IP_ALEN)) )
    {
        for (i=3; i>= 0; i--)
            net_addr[i] = (byte)(pi->addr.my_ip_mask[i] & pi->addr.my_ip_addr[i]);

        return(rt_del(net_addr, pi->addr.my_ip_mask));
    }

    /* for loopback and slip interfaces, delete host entry       */
    /*    net    = my_ip_addr                                    */
    /*    mask   = all fs (CSLIP/SLIP/PPP), ff000000 (LOOP BACK) */
    else if (pi->pdev->iface_type == LOOP_IFACE)
        return(rt_del(pi->addr.my_ip_addr, (PFBYTE)ip_lbmask));

    else if (pi->pdev->iface_type == RS232_IFACE)
        return(rt_del(pi->addr.his_ip_addr, (PFBYTE)ip_ffaddr));

    else
    {
        DEBUG_ERROR("rt_del_from_iface() - unknown device", NOVAR, 0, 0);
        return(-1);     /* internal error */
    }
}

/* ********************************************************************   */
/* rt_del() - delete an entry from routing table                          */
/*                                                                        */
/*   Deletes entry which has net for network address and mask for network */
/*   mask.  If net is all 0's (RT_DEFAULT) it refers to the default entry */
/*   but the mask still has to match.  An entry is deleted by setting its */
/*   time to live (rt_ttl) to 0.                                          */
/*                                                                        */
/*   Returns 0 if found an entry to delete or -1 if no entry was found.   */
/*                                                                        */
int rt_del(PFBYTE net, PFCBYTE mask)              /*__fn__*/
{
int    i;
PROUTE prt;

    OS_CLAIM_TABLE(RT_DEL_TABLE_CLAIM)

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));
        
        /* both net and mask must match    */
        if ( (tc_cmp4(net, prt->rt_dest, IP_ALEN)) &&
             (tc_cmp4(mask, prt->rt_mask, IP_ALEN)) ) 
        {
            /* make sure the entry has not already been deleted   */
            if ( !(prt->rt_flags & RT_DEL) && !RT_FREE(prt) )
            {
                if (prt->rt_opencnt > 1)
                {
                    prt->rt_opencnt--;
                    OS_RELEASE_TABLE()
                    return(0);
                }

                /* mark entry invalid but not for the case where          */
                /* it is in use; if it is in use mark it needs to be      */
                /* deleted when not in use and no more accesses to it are */
                /* allowed                                                */
#if (INCLUDE_RT_LOCK)
                if (prt->rt_usecnt)
                    prt->rt_flags |= RT_DEL;  
                else
                {
                    RT_SET_FREE(prt);

                    /* if this is the default entry, delete it from list   */
                    if (tc_cmp4(net, (RT_DEFAULT), IP_ALEN))
                    {
                        root_rt_default =
                            os_list_remove_off(root_rt_default, (POS_LIST)prt, 
                                               ROUTE_OFFSET);
                    }
                }
#else
                RT_SET_FREE(prt);

                /* if this is the default entry, delete it from list   */
                if (tc_cmp4(net, (RT_DEFAULT), IP_ALEN))
                {
                    root_rt_default =
                        os_list_remove_off(root_rt_default, (POS_LIST)prt, 
                                       ROUTE_OFFSET);
                }
#endif
                OS_RELEASE_TABLE()
#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE && INCLUDE_UDP)
                /* Since rotues may have changed clear all sockets that may be
                   caching a route */
                clear_udp_iface_cache();
#endif
                return(0);
            }
        }
    }

    OS_RELEASE_TABLE()
#if (INCLUDE_UDP_IFACE_CACHE && CFG_SYNCHRONIZE_UDP_IFACE_CACHE && INCLUDE_UDP)
    /* Since rotues may have changed clear all sockets that may be
       caching a route */
    clear_udp_iface_cache();
#endif
    return(-1);
}

/* ********************************************************************       */
/* rt_del_iface() - delete entries from routing table for an interface        */
/*                                                                            */
/*   Deletes all entries for an interface.                                    */
/*   If net is all 0's (RT_DEFAULT) it refers to the default entry            */
/*   but the mask still has to match.  An entry is deleted by setting its     */
/*   time to live (rt_ttl) to 0.                                              */
/*                                                                            */
/*   Returns TRUE if found an entry to delete or FALSE if no entry was found. */
/*                                                                            */
void rt_del_iface(int iface_no)              /*__fn__*/
{
int    i;
PROUTE prt;

    OS_CLAIM_TABLE(RT_DIFACE_TABLE_CLAIM)

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        if (!RT_FREE(prt) && (prt->rt_iface == iface_no))
        {
            if (prt->rt_opencnt > 1)
            {
                prt->rt_opencnt--;
                OS_RELEASE_TABLE()
                return;
            }

            /* mark entry invalid but not for the case where          */
            /* it is in use; if it is in use mark it needs to be      */
            /* deleted when not in use and no more accesses to it are */
            /* allowed                                                */
#if (INCLUDE_RT_LOCK)
            if (prt->rt_usecnt)
                prt->rt_flags |= RT_DEL;  
            else
            {
                RT_SET_FREE(prt);

                /* if this is the default entry, delete it from list   */
                if (tc_cmp4(prt->rt_dest, (RT_DEFAULT), IP_ALEN))
                {
                    root_rt_default =
                        os_list_remove_off(root_rt_default, (POS_LIST)prt, 
                                           ROUTE_OFFSET);
                }
            }
#else
            RT_SET_FREE(prt);

            if (tc_cmp4(prt->rt_dest, (RT_DEFAULT), IP_ALEN))
            {
                root_rt_default =
                    os_list_remove_off(root_rt_default, (POS_LIST)prt, 
                                       ROUTE_OFFSET);
            }
#endif
        }
    }
    OS_RELEASE_TABLE()
}


/* ********************************************************************   */
/* rt_redirect() - redirect a gateway entry                               */
/*                                                                        */
/*   Modifies a gateway entry to send to a different gateway as a         */
/*   result of an ICMP REDIRECT message                                   */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */

void rt_redirect(PIFACE pi, PFBYTE src_ip_addr, PFBYTE orig_dest_ip_addr, PFBYTE new_gw_addr)  /*__fn__*/
{
int i;
PROUTE prt;
BOOLEAN error;

    error = FALSE;
    prt = rt_get(orig_dest_ip_addr);
    if (prt)
    {
        /* silently discard ICMP msg if source of the redirect is not   */
        /* the first-hop gateway for the specified destination          */
        if ( !(prt->rt_flags & RT_GW) ||    /* if not gateway */
             (!tc_cmp4(src_ip_addr, prt->rt_gw, IP_ALEN)) )  
            error = TRUE;

        /* silently discard ICMP msg if the new gateway address is   */
        /* not on the same net through which the redirect arrived    */
        for (i=3; i>= 0; i--)
        {
            if ( (pi->addr.my_ip_mask[i] & new_gw_addr[i]) !=  
                 (pi->addr.my_ip_mask[i] & pi->addr.my_ip_addr[i]) )
                error = TRUE;
        }

        if (!error)
        {
            /* PASSED ERROR TESTS       */
            /* if host entry, update it */
            if (tc_cmp4(prt->rt_mask, ip_ffaddr, IP_ALEN))
            {
                OS_CLAIM_TABLE(RT_REDIRECT_TABLE_CLAIM)
                tc_mv4((prt->rt_gw), new_gw_addr, IP_ALEN);
                OS_RELEASE_TABLE()
#if (INCLUDE_RT_LOCK)
                rt_free(prt);
#endif
                return;
            }
#if (INCLUDE_RT_LOCK)
            rt_free(prt);
#endif
        }
    }

    /* if here a host entry was not found, if an error was not detected   */
    /* then add a host entry to the routing table                         */
    if (!error)
        rt_add(orig_dest_ip_addr, (PFBYTE)ip_ffaddr, new_gw_addr,
               pi->addr.metric, pi->ctrl.index, RT_INF, 0, SNMP_ICMP); 
}

#if (INCLUDE_RT_LOCK)
/* ********************************************************************    */
/* rt_free() - decrements use count for route                              */
/*                                                                         */
/*   When entry no longer being used, rt_free() is called to decrement the */
/*   use count.  If an attempt was previously made to delete the entry and */
/*   the use count is now 0, the entry is set to invalid.                  */
/*                                                                         */
/*   Returns nothing.                                                      */
/*                                                                         */

void rt_free(PROUTE prt)               /*__fn__*/
{
    OS_CLAIM_TABLE(RT_FREE_TABLE_CLAIM)

    if (prt->rt_usecnt > 0)
        prt->rt_usecnt--;

#if (DEBUG_USECNT)
    DEBUG_ERROR("rt_free: use cnt decr:", DINT2, prt->rt_usecnt, prt);
#endif

    /* if an attempt was made to delete entry but someone was accessing   */
    /* entry and now noone is accessing this entry then delete it         */
    if ( (prt->rt_flags & RT_DEL) && (prt->rt_usecnt == 0) )
    {
        RT_SET_FREE(prt);

        /* if this is the default entry, remove it   */
        if (tc_cmp4(prt->rt_dest, (RT_DEFAULT), IP_ALEN))
        {
            root_rt_default =
                os_list_remove_off(root_rt_default, (POS_LIST)prt, 
                                   ROUTE_OFFSET);
        }
    }

    OS_RELEASE_TABLE()
}
#endif

#if (INCLUDE_RT_TTL)
/* ********************************************************************   */
/* rt_timer() - routing table time to live maintenance routine            */
/*                                                                        */
/*   Decrements time to live entries for all valid routing table entries  */
/*   until the time to live is infinite.  This routine is called every    */
/*   second.                                                              */
/*                                                                        */
/*   Returns nothing                                                      */

void rt_timer(void)                             /*__fn__*/
{
int    i;
PROUTE prt;

    OS_CLAIM_TABLE(RT_TIMER_TABLE_CLAIM)

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        if ( !RT_FREE(prt) && (prt->rt_ttl != RT_INF) )
        {
            /* decrement time to live but not for the case where   */
            /* it is in use and the timer is about to expire       */
#if (INCLUDE_RT_LOCK)
            if ( !(prt->rt_usecnt) || (prt->rt_ttl > 1) )
#else
            if (prt->rt_ttl > 0) 
#endif
            {
                prt->rt_ttl--;  /* NOTE: if entry is 0 it is invalid */

#if (INCLUDE_RIP)
                /* This gives RIP a chance to tell neighboring routers that this   */
                /*  route has timed out                                            */
                if ( (prt->rt_ttl == 0) && (prt->rt_metric < RTM_INF) )
                {
                    prt->rt_ttl = RIP_GARBAGE_TTL;
                    prt->rt_metric = RTM_INF;
#if (!defined(RIP_LISTEN_ONLY))
                    prt->rt_flags |= RT_CHANGED;
                    _rip_trigger_update();
#endif
                }
#endif

                /* if this is the default entry, delete reference to it   */
                if ( (prt->rt_ttl == 0) && 
                     (tc_cmp4(prt->rt_dest, (RT_DEFAULT), IP_ALEN)) )
                {
                    root_rt_default = 
                        os_list_add_rear_off(root_rt_default,
                                             (POS_LIST)prt, ROUTE_OFFSET);
                }
            }
#if (INCLUDE_RT_LOCK)
            else
                prt->rt_flags |= RT_DEL;
#endif
        }
    }       

    OS_RELEASE_TABLE()
}
#endif  /* INCLUDE_RT_TTL */

#endif  /* INCLUDE_ROUTING_TABLE */

/* ********************************************************************     */
/* rt_init() - initializes routing table                                    */
/*                                                                          */
/*   Initializes routing table to all entries invalid.  Entries are invalid */
/*   if the time to live is 0.                                              */
/*                                                                          */
/*   Return nothing                                                         */
/*                                                                          */

void rt_init(void)                         /*__fn__*/
{
#if (INCLUDE_ROUTING_TABLE)
int   i;

    for (i=0; i < CFG_RTSIZE; i++)
        RT_SET_FREE_INDEX(i);
    root_rt_default = (POS_LIST)0; 
#else
    tc_mv4(default_gateway_address, ip_nulladdr, IP_ALEN);
#endif
}

/* ********************************************************************     */
/* rt_get_iface() - return interface based on IP addr and routing table     */
/*                                                                          */
/*   Returns interface structure associated with ip address.  If none       */
/*   founds returns the default gateway interface which currently is        */
/*   packet interface. If no default gateway found, returns 0.              */
/*                                                                          */
/*   If send_addr is not 0, the address to send to is returned in send_addr */
/*   (i.e. either gateway address from routing table or ip_addr passed      */
/*   to this routine.                                                       */
/*   If is_gw is not 0, this flag is set to TRUE if the matching routine    */
/*   table entry is a gateway.                                              */
/*                                                                          */
/*   Returns interface structure associated with ip address.                */
/*                                                                          */

PIFACE rt_get_iface(PFBYTE ip_addr, PFBYTE send_addr, PANYPORT port, BOOLEAN *is_gw)    /*__fn__*/
{
PIFACE pi;
#if (!INCLUDE_ROUTING_TABLE)
int i;
#else
int iface;
#endif

    /* check for broadcast; if not broadcast, search routing table      */
    /* NOTE: netwrite will still send to all interfaces except loopback */
    /*       still send to bc address and netwrite will send to all     */
    /*       interfaces for broadcast                                   */
    if ( (ip_addr[0] == ip_broadaddr[0]) &&           /* 0xff */
          tc_cmp4(ip_addr,  ip_broadaddr, IP_ALEN) )
    {
        if (send_addr)
            tc_mv4(send_addr, ip_addr, IP_ALEN); 
        return(tc_get_nxt_bc_iface(0));
    }

#if (INCLUDE_ROUTING_TABLE)
    /* **************************************************   */
    iface = rt_get_output(ip_addr, send_addr, port, is_gw);

    DEBUG_LOG("rt_get_iface - interface = ", LEVEL_3, EBS_INT1, iface, 0);
    DEBUG_LOG("rt_get_iface - ip addr = ", LEVEL_3, IPADDR, ip_addr, 0);
    PI_FROM_OFF(pi, iface)
    return(pi);
#else       /* INCLUDE_ROUTING_TABLE */

    ARGSUSED_PVOID(port);

    if (is_gw)
        *is_gw = FALSE;

    /* return interface 0; if there is not routing table there   */
    /* should be only one interface                              */
    pi = (PIFACE) &ifaces[0];
    if ( !(pi->pdev) || !(pi->open_count) || 
         !(pi->addr.valid_flags & IP_ADDR_VALID) )
        return((PIFACE)0);

    /* if RS232 doesn't matter since used by ARP   */
    if (send_addr)
        tc_mv4(send_addr, ip_addr, IP_ALEN); 
    if (pi->pdev->iface_type != RS232_IFACE)
    {
        for (i=3; i>= 0; i--)
        {
            if ( (pi->addr.my_ip_mask[i] & ip_addr[i]) !=  
                 (pi->addr.my_ip_mask[i] & pi->addr.my_ip_addr[i]) )
            {
                if (tc_cmp4(default_gateway_address, ip_nulladdr, IP_ALEN))
                    pi = (PIFACE)0;
                else
                {
                    if (send_addr)
                    {
                        tc_mv4(send_addr, default_gateway_address, IP_ALEN);
                        if (is_gw)
                            *is_gw = TRUE;
                    }
                }
                break;
            }
        }
    }
    return(pi);

#endif      /* INCLUDE_ROUTING_TABLE */
}

/* ********************************************************************   */
/* INTERFACE ROUTINES                                                     */
/* ********************************************************************   */

/* ********************************************************************   */
/* tc_ino2_iface() - return interface structure for the interface number  */
/*                                                                        */
/*   Convert an interface number to a structure.  The interface must      */
/*   be opened.                                                           */
/*   The parameter do_set_errno is set to DONT_SET_ERRNO or SET_ERRNO.    */
/*   (i.e. if the interface is closed, do not set errno value OR          */
/*         set errno to EIFACECLOSED if the interface is closed)          */
/*                                                                        */
/*   Called by lots of routines throughout the package                    */
/*                                                                        */
/*   Returns interface structure if successful or 0 if not.               */
/*   If errno is set sets errno if an error was detected.                 */
/*                                                                        */

PIFACE tc_ino2_iface(int iface_no, BOOLEAN do_set_errno)   /*__fn__*/
{
PIFACE pi;
int    err;

    /* check for valid interface number   */
    if (iface_no < 0 || iface_no >= CFG_NIFACES)
    {
        err = EBADIFACE;
        goto iface_error_exit;
    }
    else
    {
        pi = (PIFACE) &ifaces[iface_no];
        if (pi->open_count <= 0)
        {
            err = EIFACECLOSED;
            goto iface_error_exit;
        }
    }
    return(pi);

iface_error_exit:
    if (do_set_errno)
        set_errno(err);
    return((PIFACE)0);
}

/* ********************************************************************   */
/* tc_ino2_device() - return interface structure for the device number    */
/*                                                                        */
/*   Convert an device offset to an interface structure if there is one.  */
/*   The device offset is the offset in the device table.                 */
/*   NOTE: there is one only if the device is open.                       */
/*                                                                        */
/*   Returns interface structure if successful or 0 if not.               */
/*   If errno is set sets errno if an error was detected.                 */
/*                                                                        */

PIFACE tc_ino2_device(int device_off)      /*__fn__*/
{
PIFACE pi;
#if (CFG_NIFACES != 1)
int iface_no;
#endif

    /* check for valid device number   */
    if (device_off >= 0 || device_off <= total_devices)
    {
#if (CFG_NIFACES == 1)
        pi = (PIFACE) &ifaces[0];
        if (pi->open_count) /* if valid, i.e. open */
        {
            if ( (devices_ptr[device_off].device_id == pi->pdev->device_id) &&
                 (devices_ptr[device_off].minor_number == pi->pdev->minor_number) )
            {
                return(pi);
            }
        }
#else
        for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
        {
/*          OS_CLAIM_IFACE(iface_no, DEVICE_CLAIM_IFACE)   */
            PI_FROM_OFF(pi, iface_no)
            if (pi && pi->open_count) /* if valid, i.e. open */
            {
                if ( (devices_ptr[device_off].device_id == pi->pdev->device_id) &&
                     (devices_ptr[device_off].minor_number == pi->pdev->minor_number) )
                {
/*                  OS_RELEASE_IFACE(iface_no)   */
                    return(pi);
                }
            }
/*          OS_RELEASE_IFACE(iface_no)   */
        }
#endif
    }
    return((PIFACE)0);
}


/* ********************************************************************   */
/* tc_device_id() - returns device id given the interface number          */
/*                                                                        */
/*   Convert an interface number to a device id.                          */
/*                                                                        */
/*   Returns interface type if successful or -1 if not.                   */
/*                                                                        */

int tc_device_id(int iface_no)   /*__fn__*/
{
PIFACE pi;

    PI_FROM_OFF(pi, iface_no)
    if (!pi)
        return(-1);

    return(pi->pdev->device_id);
}

/* ********************************************************************   */
/* tc_iface_type() - returns interface type given the interface number    */
/*                                                                        */
/*   Convert an interface number to a interface type.                     */
/*                                                                        */
/*   Called by lots of routines throughout the package                    */
/*                                                                        */
/*   Returns interface type if successful or -1 if not.                   */
/*                                                                        */

int tc_iface_type(int iface_no)   /*__fn__*/
{
PIFACE pi;

    PI_FROM_OFF(pi, iface_no)
    if (!pi)
        return(-1);

    return(pi->pdev->iface_type);
}

/* ********************************************************************   */
/* tc_find_device_minor() - find device table entry                       */
/*                                                                        */
/*   Given the device id and the minor number, searches and returns the   */
/*   offset of the specified device in the device table.  A minor number  */
/*   of -1 means match any minor number.  The device does not need to     */
/*   be open.                                                             */
/*                                                                        */
/*   Returns offset in device table or -1 if device not found             */

int tc_find_device_minor(int device_id, int minor_number)   /*__fn__*/
{
int device_off;

    for (device_off = 0; ; device_off++)
    {
        if (devices_ptr[device_off].open == NULLP_FUNC) /* if end of table */
            return(-1);

        if ( (devices_ptr[device_off].device_id == device_id) &&
             ((devices_ptr[device_off].minor_number == minor_number) ||
              (minor_number == -1)) )
            break;
    }
    return(device_off);
}

/* get interface number for local interface with IP address ip_addr   */
int get_local_ifaceno(PFBYTE ip_addr)
{
#if (CFG_NIFACES != 1)
PIFACE pi;
int    iface_no;
#endif

#if (CFG_NIFACES == 1)
    return(0);
#else
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
    {
        pi = tc_ino2_iface(iface_no, DONT_SET_ERRNO);
        if (pi && (pi->addr.valid_flags & IP_ADDR_VALID) &&
            (pi->pdev->iface_type != LOOP_IFACE))
        {
            if (tc_cmp4(pi->addr.my_ip_addr, ip_addr, IP_ALEN))
                return(iface_no);
        }
    }
    return(-1);
#endif
}


#if (defined(INCLUDE_SNMP))
/* ********************************************************************   */
/* tc_find_iface_minor() - find device table entry                        */
/*                                                                        */
/*   Given the device id and the minor number, searches and returns the   */
/*   offset of the specified device in the device table.                  */
/*                                                                        */
/*   Returns offset in device table or -1 if device not found             */

int tc_find_iface_minor(int iface_type, int minor_number)   /*__fn__*/
{
int device_off;

    for (device_off = 0; ; device_off++)
    {
        if (devices_ptr[device_off].open == NULLP_FUNC) /* if end of table */
            return(-1);

        if ( (devices_ptr[device_off].iface_type == iface_type) &&
             (devices_ptr[device_off].minor_number == minor_number) )
            break;
    }
    return(device_off);
}
#endif

/* ********************************************************************   */
/* tc_interface_info() - returns interface information                    */
/*                                                                        */
/*   Returns information about an opened interface                        */
/*                                                                        */
/*   The macro xn_iface_info() is defined to be tc_iface_info()           */
/*                                                                        */
/*   Returns 0 if successful or -1 if not.                                */
/*   If errno is set sets errno if an error was detected.                 */
/*                                                                        */

int tc_interface_info(int iface_no, PIFACE_INFO pi_info)   /*__fn__*/
{
PIFACE pi;

    pi = tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(-1);

    pi_info->device_id = tc_device_id(iface_no);
    tc_mv4(pi_info->my_ip_address, pi->addr.my_ip_addr, IP_ALEN);
    tc_mv4(pi_info->bootp_ip_address, pi->addr.bootp_ip_addr, IP_ALEN);
    tc_mv4(pi_info->ip_mask, pi->addr.my_ip_mask, IP_ALEN);
    tc_mv4(pi_info->his_ip_address, pi->addr.his_ip_addr, IP_ALEN);
    pi_info->mtu = (int)(pi->addr.mtu);
    pi_info->remote_mtu = (int)(pi->addr.remote_mtu);
    return(0);
}

/* ********************************************************************   */
/* ROUTER ROUTINES                                                        */
/* ********************************************************************   */

#if (INCLUDE_ROUTER)
#if (!INCLUDE_ROUTING_TABLE)
error: INCLUDE_ROUTING_TABLE must be set if INCLUDE_ROUTER is set
#endif

/* ********************************************************************   */
/* tc_get_route() - return interface for router at IP addr                */
/*                                                                        */
/*   Returns interface structure associated with a gateway ip address.    */
/*                                                                        */
PIFACE tc_get_route(PFBYTE ip_addr)     /*__fn__*/
{
int    i;
PROUTE prt;
PIFACE pi = (PIFACE)0;

    OS_CLAIM_TABLE(RT_GETR_TABLE_CLAIM)

    for (i=0; i < CFG_RTSIZE; i++)
    {
        prt = (PROUTE)(&(rt_table[i]));

        /* if entry is not valid, continue   */
        if ( RT_FREE(prt) || (prt->rt_flags & RT_DEL) )
        {
            prt = (PROUTE)0;
            continue;       
        }

        /* see if the current entry is a match and a gateway   */
        if ( tc_cmp4(prt->rt_gw, ip_addr, IP_ALEN) &&   
             (prt->rt_flags | RT_GW) )
        {
#if (DEBUG_RT)
                DEBUG_LOG("rt_get - found non-gw interface,metric = ", LEVEL_3, EBS_INT2, 
                    prt->rt_iface, prt->rt_metric);                 
#endif
            pi = tc_ino2_iface(prt->rt_iface, DONT_SET_ERRNO);
            if (pi)
                break;
        }
    }

    OS_RELEASE_TABLE()
    return(pi);
}
#endif      /* INCLUDE_ROUTER */

/* ********************************************************************   */
/* tc_get_nxt_bc_iface() - return first interface for broadcast           */
/*                                                                        */
/*   Returns first interface to send broadcast package to.  The first     */
/*   possible match is *iface. It then updates *iface to the next iface   */
/*   number.  An interface is a valid broadcast interface if it is open,  */
/*   it has its ip and mask set and it is not a loopback interface.       */
/*                                                                        */
PIFACE tc_get_nxt_bc_iface(int iface)   /*__fn__*/
{
PIFACE pi;
#if (CFG_NIFACES != 1)
PIFACE ret_pi;
int    iface_off;
#endif

#if (CFG_NIFACES == 1)
    pi = (PIFACE) &ifaces[iface];
    if ( (pi->addr.valid_flags == IP_ADDR_VALID) && (pi->pdev) )
    {
        if (pi->pdev->device_id != LOOP_DEVICE) 
        {
#if (defined(INCLUDE_PPP))
                if (pi->pdev->device_id == PPP_DEVICE)
                {
                    /* state must be opened   */
                    if (pi->edv->fsm[IPcp].state != fsmOPENED) 
                        return((PIFACE)0);;
                }
#endif
            return(pi);
        }
    }
    return((PIFACE)0);
#else
    ret_pi = (PIFACE)0;

    for (iface_off = iface; iface_off < CFG_NIFACES; iface_off++)
    {
        /* get interface, don't care if open since valid flags will only   */
        /* be set if open and don't want tc_ino2_iface to report error     */
        PI_FROM_OFF(pi, iface_off)

        /* xn_set_ip must have been called prior to this routine   */
        if (!pi || pi->addr.valid_flags != IP_ADDR_VALID)
            continue;

#if (defined(INCLUDE_PPP))
        if (pi->pdev->device_id == PPP_DEVICE)
        {
            /* state must be opened   */
            if (!pi->edv || pi->edv->fsm[IPcp].state != fsmOPENED) 
                continue;
        }
#endif

        /* if iface is valid broadcast    */
        if (pi->pdev->device_id != LOOP_DEVICE)
        {
            ret_pi = pi;
            break;   
        }
    }

    return(ret_pi);
#endif
}

/* ********************************************************************               */
/* tc_get_src_ip() - get local IP address for interface associated with an IP address */
/*                                                                                    */
/*   Get local IP address for interface associated with an dest_ip_addr and           */
/*   store it in src_ip_addr                                                          */
/*                                                                                    */
/*   Returns interface structure (PIFACE) if an interface is found or 0               */
/*   if one is not found                                                              */
/*                                                                                    */

PIFACE tc_get_src_ip(PFBYTE src_ip_addr, PFBYTE dest_ip_addr)  /*__fn__*/
{
PIFACE pi;
byte   temp_ip_addr[IP_ALEN];

    /* get interface will send to   */
    pi = rt_get_iface(dest_ip_addr, (PFBYTE)temp_ip_addr, (PANYPORT)0, (BOOLEAN *)0);
    if (pi)
    {  
        /* use my ip address for that interface will send to   */
        tc_mv4(src_ip_addr, (pi->addr.my_ip_addr), IP_ALEN);
                                                 /* fixed value                  */
                                                 /* NOTE: ip_dest set from input */
                                                 /*       msg during listen or   */
                                                 /*       by connect             */
    }
    return(pi);     /* 0 if failure */
}

/* ********************************************************************   */
/* INTERFACE ROUTINES                                                     */
/* ********************************************************************   */

/* ********************************************************************    */
/* tc_interface_open() - open an interface                                 */
/*                                                                         */
/*   Returns offset into interface table (>=0) if successful, -1 if not    */
/*   NOTE: CSLIP, SLIP and PPP all use RS232, therefore, minor_number must */
/*         be offset in RS232 structure                                    */
/*   Sets errno if an error was detected                                   */
/*                                                                         */

int tc_interface_open(int device_id, int minor_number)  /*__fn__*/
{
PIFACE pi, pi_test;
int    ret_val;
int    device_off;      /* offset in device table */
int    iface_no;        /* ofset in interface table */
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
int    i;
#endif

    DEBUG_LOG("tc_interface_open - device_id, minor_number = ", LEVEL_3, EBS_INT2, 
        device_id, minor_number);

    /* **************************************************   */
    /* find a matching entry in interface table             */
    pi = (PIFACE)0;
#if (CFG_NIFACES == 1)
    iface_no = 0;
#else
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#endif
    {
        PI_FROM_OFF(pi_test, iface_no)
        if (pi_test)
        {
            OS_CLAIM_IFACE(iface_no, OPEN1_CLAIM_IFACE)
            /* check if matches, NOTE: if open_count, then pdev is set up   */
            if (pi_test->open_count &&
                (pi_test->pdev->device_id == device_id) && 
                (pi_test->minor_number == minor_number) )
            {
                pi = pi_test;           
#if (CFG_NIFACES > 1)
                break;          /* break with interface still claimed */
#endif
            }
            else
            {
                OS_RELEASE_IFACE(iface_no)
            }
        }
    }

    /* **************************************************         */
    /* if no matching entry in interface table, find a free entry */
    if (!pi)
    {
#if (CFG_NIFACES == 1)
        iface_no = 0;
#else
        for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#endif
        {
            PI_FROM_OFF(pi_test, iface_no)
            if (pi_test)
            {
                OS_CLAIM_IFACE(iface_no, OPEN1_CLAIM_IFACE)
                if (pi_test->open_count == 0)
                {
                    pi = pi_test;
#if (CFG_NIFACES != 1)
                    break;              /* break with interface still claimed */
#endif
                }
                else
                {
                    OS_RELEASE_IFACE(iface_no)
                }
            }
        }
    }

    if (!pi)
    {
        DEBUG_ERROR("tc_interface_open() - no interface struct; iface_no = ", EBS_INT1, 
            iface_no, 0);
        return(set_errno(EIFACEFULL));
    }

    /* **************************************************             */
    /* at this point, an entry was found and the interface is claimed */
    if (pi->open_count && pi->pdev && 
        (pi->pdev->iface_type != RS232_IFACE))  /* already done by xn_attach */
    {
        pi->open_count++;
        ret_val = pi->ctrl.index;        
        goto done;
    }

    /* **************************************************   */
    /* find device_id in device table                       */
    device_off = tc_find_device_minor(device_id, minor_number);
    if (device_off < 0)
    {
        OS_RELEASE_IFACE(iface_no);   
        return(set_errno(EBADDEVICE));
    }

    /* **************************************************   */
    pi->xmit_que_depth = 1;     /* depth of driver output que; can be */
                                /* set higher by device open   */
#if (INCLUDE_XMIT_QUE)
    pi->xmit_started = 0;       /* xmits in progress */
#endif
    pi->max_output_que = -1;    /* no limit (default) */
    pi->no_output_que  = 0;     /* nothing queued yet */

    /* Set up the addresses of the io routines    */
    pi->pdev = (PDEVTABLE) &devices_ptr[device_off];  /* IO routines, types etc */

    /* for the interface, set the offset of this interface from the   */
    /* first entry in the table of the same type; used for access     */
    /* to data structures for devices which have multiple entries     */
    /* in the device table                                            */
    pi->minor_number = minor_number;

    /* **************************************************           */
    /* set the addr structure to all 0's, i.e.                      */
    /*    pi->addr->dhcp_status = DHCP_EXTEND_IDLE;                 */
    /*    pi->addr->orig_lease_time = 0;                            */
    /*   Set the local interface ip address to all 0's. for now.    */
    /*   This must be change by set ip address or bootp             */
    /*    tc_mv4(pi->addr.my_ip_addr, ip_nulladdr, IP_ALEN);        */
    /*   Set the remote interface ip address to all 0's. for now.   */
    /*   This must be change by attach if dedicated line            */
    /*    tc_mv4(pi->addr.his_ip_addr, ip_nulladdr, IP_ALEN);       */
    /*    pi->addr.valid_flags = 0;                                 */
    /*    pi->addr.remote_mtu = 0;                                  */
    tc_memset((PFBYTE)&pi->addr, 0, sizeof(struct _iface_ip));

    /* Set up a default class 'C' mask   */
    pi->addr.my_ip_mask[0] = 0xff;
    pi->addr.my_ip_mask[1] = 0xff;
    pi->addr.my_ip_mask[2] = 0xff;
    pi->addr.my_ip_mask[3] = 0x00;

    /* setup MTU based upon device table default;                            */
    /* xn_pkt_data_max will use this value etc as well as                    */
    /* TCP will instruct the other side not to send packets larger than this */
    /* (i.e. mss in sync message)                                            */
    pi->addr.mtu = devices_ptr[device_off].mtu; 
    pi->addr.remote_mtu = devices_ptr[device_off].mtu; /* default */
    pi->addr.max_mss_out = devices_ptr[device_off].max_mss_out; 

#if (INCLUDE_FRAG)
    /* First guess: 1fff = max 8-byte offset in incoming fragment */
    pi->addr.max_reasm_size = 0x1fffUL*8UL + pi->addr.remote_mtu;
    if (pi->addr.max_reasm_size > CFG_MAX_FRAG)
    {
      /* Second guess: configured maximum is smaller */
      pi->addr.max_reasm_size = CFG_MAX_FRAG;
    }
    /* NB. This value may be overwritten subsequently by DHCP */
#endif

    /* **************************************************   */
    /* clear multicast info                                 */
    pi->mcast.lenmclist = 0;
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
    for (i=0; i < CFG_MCLISTSIZE; i++)
    {
        pi->mcast.report_timer[i] = 0;
#if (INCLUDE_IGMP_V2)
        pi->mcast.last_host_toreply[i] = FALSE;
#endif
    }
#endif

#if (INCLUDE_IGMP_V2)
    pi->mcast.mcast_querier = IGMP_V2; /* assume querier running version 2 at start */
#endif

    /* **************************************************        */
    /* reset values for tracking output packets done by IP layer */
    pi->xmit_done = 0;
    pi->xmit_done_timer = 0;
    pi->ctrl.list_output = 0;
#if (INCLUDE_XMIT_QUE)
    pi->ctrl.list_xmit = 0;
#else
    pi->xmit_dcu = (DCU)0;
#endif

    /* **************************************************                   */
    /* Now for the board level open. And get the ethernet address into the  */
    /* interface structure                                                  */
    if (!(*(pi->pdev->open))(pi))
    {
        DEBUG_ERROR("tc_interface_open - device open failed, errno = ", 
            EBS_INT1, xn_getlasterror(), 0);
        pi->pdev = (PDEVTABLE)0;
        ret_val =  -1;
    }
    else
    {
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
#if (CFG_MCLISTSIZE > 0)
        /* IGMP hosts must join the ALL HOSTS GROUP (224.0.0.1)   */
        if (!interface_mcast_entry(pi, ip_igmp_all_hosts, ADD_ENTRY))
        {
            OS_RELEASE_IFACE(iface_no)
            pi->pdev = (PDEVTABLE)0;
            return(-1);
        }
#endif
#endif
        pi->open_count++;

#if (defined(INCLUDE_SNMP))
        calc_sys_up_time();
        pi->lastchange = MIB_VAR(SysUpTime);
        SEND_SNMP_TRAP(TRAP_LINK_UP, 0, (POID)0, (struct req_desc *)0);
#endif
        ret_val = pi->ctrl.index;        
    }

/* **************************************************   */
done:

   OS_RELEASE_IFACE(iface_no)
   return(ret_val);
}



/* ********************************************************************    */
/* This routine calls the driver statistics function. See the demo program */
/* for an example of its use.                                              */
/*                                                                         */

BOOLEAN tc_interface_stats(int iface_no)                      /*__fn__*/
{
  PIFACE pi;
  BOOLEAN ret_val;

  ret_val = FALSE;
  pi = (PIFACE) tc_ino2_iface(iface_no, DONT_SET_ERRNO);

  if (pi)
  {
    OS_CLAIM_IFACE(pi->ctrl.index, STATS_CLAIM_IFACE)
    
    if (pi->pdev->statistics)
    {
      ret_val = pi->pdev->statistics(pi);
    }
    
    OS_RELEASE_IFACE(pi->ctrl.index)
  }
  
  return(ret_val);
}

/* ********************************************************************   */
/* tc_interface_close() - closes an interface                             */
/*                                                                        */
/*   Close down an interface. Releases all resources.                     */
/*                                                                        */
/*   Returns 0 if successful, -1 if not                                   */
/*   Sets errno if an error was detected                                  */
/*                                                                        */

int tc_interface_close(int iface_no)                      /*__fn__*/
{
PIFACE pi;
int    ret_val;

    DEBUG_LOG("tc_interface_close() - start", LEVEL_3, NOVAR, 0, 0);

#if (INCLUDE_ERROR_CHECKING)
    /* if xn_rtip_init() has not called, return error   */
    if (!rtip_initialized)
        return(set_errno(ENOTINITIALIZED));
#endif

    PI_FROM_OFF(pi, iface_no)
    if (!pi)
    {
        set_errno(EBADIFACE);
        return(-1);
    }

    if (!pi->open_count)
        return(0);

    /* Signal IP layer via sending it a DCU with flag set in dcu_flags   */
    /* to perform an event.  In this case, the event is to perform       */
    /* the interface close.  This will cause the routine                 */
    /* finish_interface_close() to be called by the IP layer.            */
    ret_val = signal_ip_via_dcu(pi, CLOSE_IFACE);
    if (ret_val)
        return(set_errno(ret_val));

    DEBUG_LOG("tc_interface_close() - end", LEVEL_3, NOVAR, 0, 0);
    return(0);
}

/* ********************************************************************   */
/* signal_ip_via_dcu - Signal IP layer to perform event                   */
/*                                                                        */
/*   Signal IP layer via sending it a DCU with flag set in dcu_flags      */
/*   to perform an event.  Possible values for flag are CLOSE_IFACE       */
/*   (finish closing an interface) or MODEM_DROP                          */
/*                                                                        */
/*   Returns 0 if successful, errno if not successful                     */
/*   Sets errno if an error was detected                                  */
/*                                                                        */
int signal_ip_via_dcu(PIFACE pi, int flag)                      /*__fn__*/
{
DCU    msg;

    DEBUG_LOG("signal_ip_via_dcu() - flag - ", LEVEL_3, EBS_INT1, flag, 0);

    /* just set flag so close; will be done by IP layer              */
    /* NOTE: need to do this so do not close interface while packets */
    /*       are on the output list                                  */
    /* NOTE: msg will be freed by the IP layer                       */
    msg = os_alloc_packet(0, CLOSE_IFACE_ALLOC);
    if (!msg)
        return(ENOPKTS);

    /* tell IP layer to close the interface   */
    DCUTOCONTROL(msg).dcu_flags = flag;

    /* claim interface structure                                            */
    /* NOTE: does not claim udp or tcp semaphores because this is a drastic */
    /*       close and another task might have the semaphore claimed        */
    OS_CLAIM_IFACE(pi->ctrl.index, CLOSE_CLAIM_IFACE)

    /* add to end of output list (don't check limit since don't want   */
    /* to loose the close event)                                       */
    pi->no_output_que++;

#if (MEASURE_MAX_OUT_QUE)
    if (pi->no_output_que > max_out_queue)
        max_out_queue = pi->no_output_que;
#endif

    pi->ctrl.list_output = 
        os_list_add_rear_off(pi->ctrl.list_output, (POS_LIST)msg, 
                             OUTPUT_LIST_OFFSET);

    /* if not already sending, then signal the IP task to wake up and   */
    /* send this packet                                                 */
#if (INCLUDE_XMIT_QUE)
    if (pi->xmit_started < pi->xmit_que_depth)
#else
    if (!pi->xmit_dcu)
#endif
    {
        if (flag == CLOSE_IFACE)
        {
            /* set flag so xn_rtip_exit knows to wait until close done   */
            pi->iface_flags |= CLOSE_IN_PROGRESS;   

            /* call the routine to process packets in output list      */
            /* directly; when output packet queued above is processed, */
            /* closing of the interface will be performed              */
            tc_process_output(pi);
        }
        else        /* MODEM_DROP */
        {
            /* called from ISR so just signal   */
            ks_invoke_output(pi);
        }
    }

    OS_RELEASE_IFACE(pi->ctrl.index)

    DEBUG_LOG("signal_ip_via_dcu() - end", LEVEL_3, NOVAR, 0, 0);
    return(0);
}

/* ********************************************************************   */
/* finish_interface_close() - closes an interface                         */
/*                                                                        */
/*   Close down an interface. Releases all resources.                     */
/*   Called when interface closed and output queue empties.               */
/*   ASSUMPTION: called with interface semaphore claimed                  */
/*                                                                        */
/*   Returns 0 if successful, -1 if not                                   */
/*   Sets errno if an error was detected                                  */
/*                                                                        */

void finish_interface_close(PIFACE pi)
{
DCU msg;

    DEBUG_ERROR("finish_interface_close called", NOVAR, 0, 0);

    pi->open_count--;
    /* Release buffers if no longer open by anyone   */
    if (pi->open_count == 0)
    {
#if (defined(INCLUDE_SNMP))
        calc_sys_up_time();
        pi->lastchange = MIB_VAR(SysUpTime);
#endif
        /* delete all entries in routing table for this interface   */
        rt_del_iface(pi->ctrl.index);

        /* Close down the device driver   */
        if (pi->pdev->close)
            pi->pdev->close(pi);
        pi->pdev = (PDEVTABLE)0;

        /* free all DCUs on the output list   */
        OS_ENTER_CRITICAL();
        while (pi->ctrl.list_output)
        {
            msg = (DCU)(pi->ctrl.list_output);
            pi->ctrl.list_output = 
                os_list_remove_off(pi->ctrl.list_output, (POS_LIST)msg,
                                   OUTPUT_LIST_OFFSET);
            OS_EXIT_CRITICAL();
            os_free_packet(msg);
            OS_ENTER_CRITICAL();
        }

#if (INCLUDE_XMIT_QUE)
        /* free all DCUs on the xmit list   */
        while (pi->ctrl.list_xmit)
        {
            msg = (DCU)(pi->ctrl.list_xmit);
            pi->ctrl.list_xmit = 
                os_list_remove_off(pi->ctrl.list_xmit, (POS_LIST)msg,
                                   XMIT_LIST_OFFSET);
            OS_EXIT_CRITICAL();
            os_free_packet(msg);
            OS_ENTER_CRITICAL();
        }
#endif

        /* free all DCUs on the input list           */
        /* NOTE: loop above left interrupts disabled */
        while (pi->ctrl.list_input)
        {
            msg = (DCU)(pi->ctrl.list_input);
            pi->ctrl.list_input = 
                os_list_remove_off(pi->ctrl.list_input, (POS_LIST)msg,
                                   PACKET_OFFSET);
            OS_EXIT_CRITICAL();
            os_free_packet(msg);
            OS_ENTER_CRITICAL();
        }

        OS_EXIT_CRITICAL();
    }
}

/* ********************************************************************   */
/* INTERFACE MULTICAST                                                    */
/* ********************************************************************   */

/* ********************************************************************   */
/* tc_interface_mcast() - set-up/add/delete a multicast list              */
/*                                                                        */
/*   This function sets up, adds to, deletes from or clears the           */
/*   multicast list for an interface.  It also sets up the device         */
/*   driver for that interface to accept packets sent to any              */
/*   of the multicast addresses in the list.                              */
/*                                                                        */
/*   Returns TRUE if successful, FALSE if an error is detected            */
/*                                                                        */

BOOLEAN tc_interface_mcast(int iface_no, PFBYTE mclist, int nipaddrs, int add) /*__fn__*/
{
PIFACE pi;
BOOLEAN ret_val;

    /* if default interface specifed and the default interface was setup   */
    /* by xn_interface_opt, then use the default                           */
    if ( (iface_no == -1) && (default_mcast_iface >= 0) )
        iface_no = default_mcast_iface;

    pi = (PIFACE) tc_ino2_iface(iface_no, SET_ERRNO);
    if (!pi)
        return(FALSE);
    OS_CLAIM_IFACE(pi->ctrl.index, MCAST1_CLAIM_IFACE)

    ret_val = _tc_interface_mcast(pi, mclist, nipaddrs, add);

    OS_RELEASE_IFACE(pi->ctrl.index)
    return(ret_val);
}

/* ********************************************************************   */
/* _tc_interface_mcast() - set-up/add/delete a multicast list             */
/*                                                                        */
/*   This function sets up, adds to, deletes from or clears the           */
/*   multicast list for an interface.  It also sets up the device         */
/*   driver for that interface to accept packets sent to any              */
/*   of the multicast addresses in the list.                              */
/*                                                                        */
/*   Returns TRUE if successful, FALSE if an error is detected            */
/*                                                                        */

BOOLEAN _tc_interface_mcast(PIFACE pi, PFBYTE mclist, int nipaddrs, int add) /*__fn__*/
{
PFBYTE pmcaddr;
PFBYTE pipaddr;
int i;

    /* save multicast info in interface structure   */
    switch (add)
    {
    case SET_ENTRY:
        if (nipaddrs > CFG_MCLISTSIZE)      /* Make sure we can fit it */
        {
            set_errno(EMCASTFULL);
            return(FALSE);
        }

        pmcaddr = (PFBYTE) &pi->mcast.mclist[0];
        pipaddr = mclist;
        pi->mcast.lenmclist = 0;
        for (i = 0; i < nipaddrs ; i++)
        {
            ETHER_MAP_IP_MULTICAST(pipaddr, pmcaddr);
            if (!save_mcast_entry(pi, pipaddr, pmcaddr))
            {
                pi->mcast.lenmclist = 0;
                set_errno(EFAULT);
                return(FALSE);
            }
            pmcaddr += 6;
            pipaddr += IP_ALEN;
        }
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        /* IGMP hosts must join the ALL HOSTS GROUP (224.0.0.1)   */
        if ( (pi->mcast.lenmclist+1) > CFG_MCLISTSIZE )
        {
            pi->mcast.lenmclist = 0;
            set_errno(EMCASTFULL);
            return(FALSE);
        }
        if (!interface_mcast_entry(pi, ip_igmp_all_hosts, ADD_ENTRY))
        {
            pi->mcast.lenmclist = 0;
            return(FALSE);
        }
#endif
        break;

    case ADD_ENTRY:
    case DELETE_ENTRY:
        pipaddr = mclist;
        for (i = 0; i < nipaddrs ; i++)
        {
            /* perform specified operation on the address;    */
            if (!interface_mcast_entry(pi, pipaddr, add))
                return(FALSE);
            pipaddr += IP_ALEN;
        }
        break;          

    case CLEAR_ENTRY:
        pi->mcast.lenmclist = 0;
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        if (!interface_mcast_entry(pi, ip_igmp_all_hosts, ADD_ENTRY))
        {
            pi->mcast.lenmclist = 0;
            return(FALSE);
        }
#endif
        break;

    default:
        DEBUG_ERROR("_tc_interface_mcast: illegal parameter add = ",
            EBS_INT1, add, 0);
    }

    /* set up the device driver to accepts multicast addresses in the list   */
    /* NOTE: always setting up driver even if list has not changed           */
    return(setup_mcast(pi));
}

/* ********************************************************************   */
/* interface_mcast_entry() - add/delete a multicast list                  */
/*                                                                        */
/*   This function adds to or deletes entries from the                    */
/*   multicast list for an interface.                                     */
/*                                                                        */
/*   Returns TRUE if successful, FALSE if an error is detected            */
/*                                                                        */

BOOLEAN interface_mcast_entry(PIFACE pi, PFCBYTE mcast_ip_addr, int op)
{
int i, j;
byte mcast_eth_addr[ETH_ALEN];

    ETHER_MAP_IP_MULTICAST(mcast_ip_addr, mcast_eth_addr);

    /* find the multicast IP address   */
    for (i=0; i<pi->mcast.lenmclist; i++)
    {
        if (tc_comparen(&(pi->mcast.mclist_ip[i][0]), mcast_ip_addr, IP_ALEN))
        {
            /* found the multicast address in the table; if requested to add,    */
            /* it is an error                                                    */
            if (op == ADD_ENTRY)
            {
                pi->mcast.mcast_cnt[i]++;
                return(TRUE);
            }

            /* delete: pointing to entry to delete; remove the current    */
            /*         entry by ripple copying the rest of the            */
            /*         table up 1 entry                                   */
            else
            {
                /* if another user is using the multicast address   */
                /* don't delete it from the table                   */
                pi->mcast.mcast_cnt[i]--;
                if (pi->mcast.mcast_cnt[i] > 0)
                    return(TRUE);
                
#if (INCLUDE_IGMP_V2)
                if (pi->mcast.mcast_querier == IGMP_V2 &&
                    pi->mcast.last_host_toreply[i])       /*if last host to reply to a query for */
                {
                    OS_RELEASE_IFACE(pi->ctrl.index)
                    if (pi->mcast.report_timer[i])      /* don't want a report to be sent after */
                        pi->mcast.report_timer[i] = 0;  /* leaving the group */
                    igmp_leave_group(pi, (PFBYTE)mcast_ip_addr); /*this group, let querier know                          */
                    OS_CLAIM_IFACE(pi->ctrl.index, MCAST4_CLAIM_IFACE)
                }
#endif
                for (j=i; j<(pi->mcast.lenmclist-1); j++)
                {
                    tc_movebytes(&(pi->mcast.mclist[j*ETH_ALEN]), 
                                 &(pi->mcast.mclist[(j+1)*ETH_ALEN]), 
                                 ETH_ALEN);
                    tc_mv4(&(pi->mcast.mclist_ip[j][0]), 
                           &(pi->mcast.mclist_ip[j+1][0]), IP_ALEN);
                    pi->mcast.mcast_cnt[j] = pi->mcast.mcast_cnt[j+1];
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
                        pi->mcast.report_timer[j] = 
                            pi->mcast.report_timer[j+1];
#endif
                }
                pi->mcast.lenmclist--;
                return(TRUE);       /* success */
            }
        }           /* end of if found entry in table */
    }

    /* NOT FOUND IN TABLE                                             */
    /* add: if here then IP address was not in the list; if is within */
    /*      the table it will be the first free entry                 */
    if (op == ADD_ENTRY)
    {
        /* make entry will fit   */
        if ((pi->mcast.lenmclist+1) > CFG_MCLISTSIZE)
        {
            set_errno(EMCASTFULL);
            return(FALSE);
        }

        if (!save_mcast_entry(pi, mcast_ip_addr, mcast_eth_addr))
        {
            set_errno(EFAULT);
            return(FALSE);
        }
        return(TRUE);       /* success */
    }

    /* delete: entry not found, return error   */
    set_errno(EMCASTNOTFOUND);
    return(FALSE);
}

/* ********************************************************************   */
/* setup_mcast - set up multicast in device driver                        */
/*                                                                        */
/*    Call the device driver routine (pointed to in device table)         */
/*    to set up driver for multicast.  The multicast information          */
/*    is stored in the device table.                                      */
/*                                                                        */
/*    The interface semaphore is claimed when this routine is called.     */
/*                                                                        */
/*    Returns TRUE if successful, FALSE if failure                        */
/*                                                                        */

BOOLEAN setup_mcast(PIFACE pi)
{
BOOLEAN ret_val;

    /* set up driver for multicast; if no routine in the device table   */
    /* then the driver does not need to be setup to accept multicast    */
    ret_val = TRUE;         
    if (pi->pdev && pi->pdev->setmcast)
    {
        ret_val = pi->pdev->setmcast(pi);
    }
    return(ret_val);
}

/* ********************************************************************   */
/* save_mcast_entry() - save multicast entry information                  */
/*                                                                        */
/*   Saves multicast information in next available entry in multicast     */
/*   table for the specified interface.  A check must be made             */
/*   for room in table before this routine is called.  The address        */
/*   is checked to see if it is a legal multicast address.                */
/*                                                                        */
/*   Interface semaphore must be claimed when this routine is called.     */
/*                                                                        */
/*   Returns nothing                                                      */
/*                                                                        */

BOOLEAN save_mcast_entry(PIFACE pi, PFCBYTE mcast_ip_addr, 
                         PFBYTE mcast_eth_addr)
{
int    off;
PFBYTE pmcaddr;
byte   ill_mcast[IP_ALEN];
#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
dword  mcast_addr_conc, my_ip_addr_conc;
int    i;
#endif

    /* illegal mcast addr is {0xe0, 0, 0, 0}   */
    tc_memset(ill_mcast, 0, IP_ALEN);
    ill_mcast[0] = 0xe0;

    if ( IP_ISMCAST_ADDR(mcast_ip_addr[0]) && 
         !tc_cmp4(mcast_ip_addr, ill_mcast, IP_ALEN) )
    {
        off = pi->mcast.lenmclist;
        pmcaddr = (PFBYTE) &(pi->mcast.mclist[off*ETH_ALEN]);

        /* set up a new entry at the end of the list   */
        tc_movebytes(pmcaddr, (PFBYTE)mcast_eth_addr, ETH_ALEN);
        tc_mv4(&(pi->mcast.mclist_ip[off][0]), mcast_ip_addr, IP_ALEN);
        pi->mcast.mcast_cnt[off] = 1;
        pi->mcast.lenmclist++;

#if (INCLUDE_IGMP || INCLUDE_IGMP_V2)
        pi->mcast.report_timer[off] = 0;
        OS_RELEASE_IFACE(pi->ctrl.index);
#if (INCLUDE_IGMP_V2)
        if (!tc_cmp4((PFBYTE)mcast_ip_addr, (PFBYTE)ip_igmp_all_hosts, IP_ALEN))
        {
            pi->mcast.last_host_toreply[off] = TRUE;  /* last one to send a report */
        }
#endif
        igmp_send_report(pi, (PFBYTE)&(pi->mcast.mclist_ip[off][0]));

        /* repeat the sending of the report after a short delay in case this   */
        /* initial unsolicited membership report gets lost or damamged         */
        mcast_addr_conc = 0;
        my_ip_addr_conc = 0;
        for (i = 0; i < IP_ALEN; i++)
            mcast_addr_conc = (mcast_addr_conc << 8) | 
                              ((unsigned long) (* (mcast_ip_addr+i)));
        for (i = 0; i < IP_ALEN; i++)
            my_ip_addr_conc = (my_ip_addr_conc << 8) | 
                              ((unsigned long) pi->addr.my_ip_addr[i]);
        pi->mcast.report_timer[off] = ((mcast_addr_conc + my_ip_addr_conc) % 
                                      CFG_IGMP_MAX_DELAY) + 1;                

        OS_CLAIM_IFACE(pi->ctrl.index, MCAST3_CLAIM_IFACE)
#endif
        return(TRUE);
    }
    return(FALSE);
}

/* ********************************************************************   */
/* MULTICAST LOOPBACK                                                     */
/* ********************************************************************   */
/* mcast_write_loop() - send mcast packet loopback                        */
/*                                                                        */
/*   If the destination address of the packet msg is a multicast address  */
/*   we are listening to, then the packet is sent to the loopback         */
/*   interface.  The loopback transmit will make a copy of the packet     */
/*   and send it to the IP exchange.                                      */
/*                                                                        */
/*   Returns 0 if successful or errno if failure                          */
/*                                                                        */

int mcast_write_loop(DCU msg)           /*__fn__*/
{
PIPPKT pip;
PIFACE pi;
int    iface_no;
#if (INCLUDE_LOOP)
int    status;
#endif
int    ret_status;

    pip = DCUTOIPPKT(msg);
    ret_status = 0;

    /* loop thru interfaces looking for both an open loopback interface   */
    /* and a matching multicast address                                   */
#if (CFG_NIFACES == 1)
    iface_no = 0;
#else
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#endif
    {
        OS_CLAIM_IFACE(iface_no, MCAST2_CLAIM_IFACE)  
        PI_FROM_OFF(pi, iface_no)
        if (pi && pi->open_count)   /* if valid, i.e. open */
        {
            if ( pi->pdev && (pi->pdev->device_id == LOOP_DEVICE) &&
                 is_local_mcast(pi, pip->ip_dest) )
            {
#if (INCLUDE_LOOP)
                status = loop_xmit(pi, msg);
                if (status)
                {
                    DEBUG_ERROR("ERROR(RTIP): mcast_write_loop - transmit error",
                        NOVAR, 0, 0);
                    UPDATE_INFO(pi, xmit_errors, 1)
                    ret_status = status;
                }
#else
                ret_status = EIFACECLOSED;
#endif
            }
        }           /* end of if device open */
        OS_RELEASE_IFACE(iface_no);
    }               /* end of loop thru interfaces */
    return(ret_status);
}

/* ********************************************************************   */
/* INTERFACE WRITE                                                        */
/* ********************************************************************   */

/* ********************************************************************   */
/* tc_interface_send() - Send a packet                                    */
/*                                                                        */
/*  This routine is called to send a packet. It queues the packet on      */
/*  the output list associated with the interface.  The packet will       */
/*  be sent by the IP layer.                                              */
/*                                                                        */
/*  If PKT_FLAG_KEEP is not set, msg will be freed (either by this        */
/*  routine or after packet has been sent)                                */
/*                                                                        */
/*  Returns 0 if success or errno value if failure                        */

int tc_interface_send(PIFACE pi, DCU msg)      /*__fn__*/
{
int ret_val;

    ret_val = 0;        /* assume success */

    OS_CLAIM_IFACE(pi->ctrl.index, SEND_CLAIM_IFACE)

#if (DEBUG_SEND_NO_BLOCK)
    DEBUG_ERROR("tc_interface_send: add DCU,data to output list", DINT2, 
        msg, DCUTODATA(msg));
#endif

    /* add to end of output list   */
    if ( (pi->max_output_que == -1) ||              /* no limit or */
         (pi->no_output_que < pi->max_output_que) ) /* que not full */
    {
        pi->no_output_que++;
#if (MEASURE_MAX_OUT_QUE)
        if (pi->no_output_que > max_out_queue)
            max_out_queue = pi->no_output_que;
#endif
        DCUTOCONTROL(msg).dcu_flags |= PKT_SEND_IN_PROG;

        pi->ctrl.list_output = 
            os_list_add_rear_off(pi->ctrl.list_output, (POS_LIST)msg, 
                                 OUTPUT_LIST_OFFSET);

        /* if not already sending, start up the send    */
#if (INCLUDE_XMIT_QUE)
        if (pi->xmit_started < pi->xmit_que_depth)
#else
        if (!pi->xmit_dcu)
#endif
        {
            tc_process_output(pi);
            /*OS_SET_IP_SIGNAL(pi);   */
        }
    }
    else
    {
        FREE_DCU(msg, DCUTOCONTROL(msg).dcu_flags)
/*      ret_val = EOUTPUTFULL;   */
        DEBUG_ERROR("tc_interface_send: xmit dropped,out list full: num in que = ", 
            EBS_INT1, pi->no_output_que, 0);
    }

    OS_RELEASE_IFACE(pi->ctrl.index)

    return(ret_val);
}

/* ********************************************************************   */
/* tc_process_output() - Process output queue                             */
/*                                                                        */
/*  This routine is called by the IP layer to send packets on the         */
/*  output queue (packets were queued by tc_interface_send).              */
/*  If a previous transmit completed or a transmit is not in progress,    */
/*  and there is a packet on the output queue, it starts transmitting     */
/*  a packet from the output queue.                                       */
/*                                                                        */
/*  ASSUMPTIONS: interface semaphore is claimed when called               */
/*                                                                        */
/*  Returns TRUE if there was any processing to do; FALSE if it did       */
/*  not do anything                                                       */

BOOLEAN tc_process_output(PIFACE pi)
{
BOOLEAN xmit_finished;
BOOLEAN succ;
DCU     msg;
BOOLEAN processed_output = FALSE;

    /* **************************************************                  */
    /* PROCESS OUTPUT FROM IP LAYER -                                      */
    /*   tc_interface_send - puts packet on output list and signals        */
    /*                       IP layer if xmit not in progress              */
    /*   DRIVER interrupt - signals IP tasks when output complete          */
    /*   IP layer - starts output of all packets (calls _interface_write); */
    /*              processes completion of outputs                        */
    /*                                                                     */
    /* THE FOLLOWING FLAGS ETC ARE USED:                                   */
#if (INCLUDE_XMIT_QUE)
    /*   pi->ctrl.list_xmit: xmit list of packet which are in progress   */
    /*                  of being xmitted                                 */
#else
    /*   pi->xmit_dcu:  packet which is being sent (but not completed)   */
    /*                  (protected by IFACE SEMAPHORE)                   */
#endif
    /*   pi->xmit_done: flag set by device driver to let IP layer know     */
    /*                  it was signalled due to send complete;             */
    /*                  (protected by disabling interrupts)                */
    /*   msg->dcu_flags: flags which keeps track of if a packet was freed  */
    /*                  but has not been returned to the free list since   */
    /*                  output has not completed                           */
    /*   pi->ctrl.list_output, dcu->ctrl.list3(OUTPUT_LIST_OFFSET): output */
    /*                  list of packets waiting to be sent                 */
    /*                  (protected by IFACE SEMAPHORE)                     */
    /* **************************************************                  */
    OS_ENTER_CRITICAL();    /* Disable interrupts since checking xmit_done */

    /* if signal was due to xmit complete or         */
    /*    signal was due to need to start a new xmit */
#if (INCLUDE_XMIT_QUE)
    while ( (pi->xmit_done && pi->ctrl.list_xmit)   ||  
            (pi->xmit_started < pi->xmit_que_depth && pi->ctrl.list_output) )       
#else
    while ( (pi->xmit_done && pi->xmit_dcu)   ||    /* if signal was due to send complete */
            (!pi->xmit_dcu && pi->ctrl.list_output) )       
#endif
    {
        /* **************************************************              */
        /* if previous send of a DCU is done or timed out;                 */
        /* NOTE: IP task was signalled from the driver interrupt routine   */
        /*       when send completed                                       */
        /* NOTE: for rs232 this means there is room in the circular buffer */
#if (INCLUDE_XMIT_QUE)
        if (pi->xmit_done && pi->ctrl.list_xmit)
#else
        if (pi->xmit_done && pi->xmit_dcu)
#endif
        {
            pi->xmit_done--;

            OS_EXIT_CRITICAL();          /* enable interrupts */
            processed_output = TRUE;

#if (DEBUG_SEND_NO_BLOCK)
#if (INCLUDE_XMIT_QUE)
                DEBUG_ERROR("tc_ip_interpret: send done, xmit_done", DINT2, 
                    pi->ctrl.list_xmit, pi->xmit_done);
#else
                DEBUG_ERROR("tc_ip_interpret: send done, xmit_done", DINT2, 
                    pi->xmit_dcu, pi->xmit_done);
#endif
#endif

            /* call device driver xmit complete routine   */
            xmit_finished = TRUE;
            succ = TRUE;
            if (pi->xmit_status)
            {
                succ = FALSE;
            }
            if (pi->pdev->xmit_done)
            {
#if (INCLUDE_XMIT_QUE)
                xmit_finished = pi->pdev->xmit_done(pi, 
                                                    (DCU)(pi->ctrl.list_xmit), 
                                                    succ); 
#else
                xmit_finished = pi->pdev->xmit_done(pi, pi->xmit_dcu, succ); 
#endif
            }

            /* if xmit done or error   */
            if (xmit_finished)      
            {
                /* stop xmit completion timer   */
                pi->xmit_done_timer = 0;

#if (INCLUDE_XMIT_QUE)
                /* remove msg from xmit list   */
                msg = (DCU)(pi->ctrl.list_xmit);
                pi->ctrl.list_xmit = 
                    os_list_remove_off(pi->ctrl.list_xmit, (POS_LIST)msg,
                                       XMIT_LIST_OFFSET);
                pi->xmit_started--;

                /* if another xmit has already been started, then   */
                /* start the xmit completion timer for it           */
                /* NOTE: we only keep one timer instead of one per  */
                /*       DCU, so if they are timing out, they could */
                /*       actually take longer to time out           */
                if (pi->ctrl.list_xmit)
                {
                    START_XMIT_TIMER(pi)
                }
#else
                msg = pi->xmit_dcu;
                pi->xmit_dcu = (DCU)0;
#endif

                DCUTOCONTROL(msg).dcu_flags &= ~PKT_SEND_IN_PROG;
                if (DCUTOCONTROL(msg).dcu_flags & PKT_FREE)
                {
#if (DEBUG_SEND_NO_BLOCK)
                        DEBUG_ERROR("tc_ip_interpret: free DCU, data", DINT2, 
                            msg, DCUTODATA(msg));
#endif
                    os_free_packet(msg);        /* Free message */
                }

                else
                {
                    /* Give the result to release message.
                       - If there is someone waiting on the packet 
                         tc_release message will wake him up;
                       - It will free the packet if not PKT_FLAG_KEEP */
                    tc_release_message(msg, pi->xmit_status); 
                }

#if (DEBUG_SEND_NO_BLOCK)
                DEBUG_ERROR("tc_ip_interpret: xmit done - reset xmit dcu", 
                    NOVAR, 0, 0);
#endif
            }
        }
        else
        {
            OS_EXIT_CRITICAL();          /* enable interrupts */
        }

        /* **************************************************               */
        /* start sending another packet if one is not in progress and the   */
        /* output list is not empty                                         */
        /* NOTE: the IP task could have been signalled to start a send when */
        /* one was not in progress; or it could have been signalled when    */
        /* a send completed                                                 */
#if (INCLUDE_XMIT_QUE)
        if (pi->xmit_started < pi->xmit_que_depth && pi->ctrl.list_output)
#else
        if (!pi->xmit_dcu && pi->ctrl.list_output)
#endif
        {
            processed_output = TRUE;

            /* remove msg from output list   */
#if (INCLUDE_XMIT_QUE)
            msg = (DCU)pi->ctrl.list_output;
#else
            msg = pi->xmit_dcu = (DCU)pi->ctrl.list_output;
#endif
            pi->ctrl.list_output = 
                os_list_remove_off(pi->ctrl.list_output, (POS_LIST)msg,
                                   OUTPUT_LIST_OFFSET);
            pi->no_output_que--;

#if (INCLUDE_XMIT_QUE)
            /* add msg to xmit list   */
            pi->ctrl.list_xmit = 
                os_list_add_rear_off(pi->ctrl.list_xmit, (POS_LIST)msg, 
                                     XMIT_LIST_OFFSET);
            pi->xmit_started++;
#endif

#if (DEBUG_SEND_NO_BLOCK)
                DEBUG_ERROR("tc_ip_interpret: start send: msg, list_output after remove", 
                    DINT2, msg, pi->ctrl.list_output);
#endif

            /* if DCU is not a packet to be xmitted but is a DCU used   */
            /* to signal the IP layer to do something special           */
            if ( DCUTOCONTROL(msg).dcu_flags & (CLOSE_IFACE | MODEM_DROP) )
            {
                /* if this DCU specified closing the interface, then close      */
                /* it                                                           */
                /* NOTE: this was a special packet queued by xn_interface_close */
                /*       so that closing the interface can be done in sync with */
                /*       the output queue; i.e. so the interface is not         */
                /*       closed while there are packets on the output queue     */
                if (DCUTOCONTROL(msg).dcu_flags & CLOSE_IFACE) 
                {
                    /* reset flag so xn_rtip_exit knows not to wait until close done   */
                    pi->iface_flags &= ~CLOSE_IN_PROGRESS;

                    /* finish the close (and reset CLOSE_IFACE flag)   */
                    finish_interface_close(pi);         /* NOTE: releases and */
                                                        /* claims iface sem   */
                }

#if (defined(INCLUDE_PPP) || INCLUDE_SLIP || INCLUDE_CSLIP)
                /* if this DCU specified to call callback                       */
                /* (i.e. call rs232_connection_drop)                            */
                /* NOTE: this was a special packet queued by xn_interface_close */
                /*       so that closing the interface can be done in sync with */
                /*       the output queue; i.e. so the interface is not         */
                /*       closed while there are packets on the output queue     */
                else if (DCUTOCONTROL(msg).dcu_flags & MODEM_DROP) 
                {
                    /* callback to application   */
                    rs232_connection_lost(pi->ctrl.index);
                }
#endif

                os_free_packet(msg);
#if (!INCLUDE_XMIT_QUE)
                pi->xmit_dcu = (DCU)0;
#endif
            }
            else
            {
                /* start xmit completion timer   */
                START_XMIT_TIMER(pi)

                /* DRIVER XFER THE PACKET            */
                /* (0 = success; 0x3fff = xmit done) */
                pi->xmit_status = _interface_write(pi, msg);
                if (pi->xmit_status != 0)       /* if send complete or error */
                {
                    if (pi->xmit_status == 0x3fff)      /* if send complete */
                        pi->xmit_status = 0;            /* success */
                    OS_ENTER_CRITICAL();         /* Disable interrupts for xmit_done */
                    pi->xmit_done++;
                    OS_EXIT_CRITICAL();          /* enable interrupts */
                }
            }
        }
        OS_ENTER_CRITICAL();         /* Disable interrupts  */
    }       /* end of while */

    OS_EXIT_CRITICAL();          /* enable interrupts */

    return(processed_output);
}

/* ********************************************************************   */
/* _interface_write() - call device driver to send packet                 */
/*                                                                        */
/*   Calls appropriate device driver specified in device table to send    */
/*   a message.                                                           */
/*                                                                        */
/*   Returns 0 if successful or errno (nonzero) if not successful         */

int _interface_write(PIFACE pi, DCU msg)              /*__fn__*/
{
#if (INCLUDE_LOOP)
PETHER pe;
PIPPKT pip;
#endif
int    status;

    if (!pi->open_count)
    {
        DEBUG_LOG("error, interface not open, interface = ", LEVEL_3, EBS_INT1, 
            pi->ctrl.index, 0);
        return(EIFACECLOSED);
    }

#if (DISPLAY_OUTPUT_PKT)
    DEBUG_LOG("interface_write: OUTPUT PACKET = ", LEVEL_3, PKT, 
        (PFBYTE)DCUTOETHERPKT(msg), DCUTOPACKET(msg)->length);
#endif

    /* **************************************************             */
    /* if sending to loop back address, do not send it out but        */
    /* send it back to itself, i.e. put it on IP exchange (i.e. input */
    /* queue)                                                         */
    /* NOTE: sending to a local IP address will call loop_xmit below  */
    /*       (pi->pdev->xmit)                                         */
#if (INCLUDE_LOOP)
    pip = DCUTOIPPKT(msg);
    pe = DCUTOETHERPKT(msg);
    if (pi->pdev->iface_type != RS232_IFACE)
    {
        if ( (pe->eth_type == hs2net(EIP)) && (pip->ip_dest[0] == IP_LOOP_ADDR))
        {
            #if (DEBUG_LOOP)
                DEBUG_ERROR("iface - loop pkt", PKT, 
                    DCUTODATA(msg), DCUTOPACKET(msg)->length);
                DEBUG_ERROR("iface - size = ", EBS_INT1, 
                    DCUTOPACKET(msg)->length, 0);
            #endif
            DEBUG_LOG("iface - sending loop back", LEVEL_3, NOVAR, 0, 0);
            DEBUG_LOG("interface_write, ip type =", LEVEL_3, EBS_INT1, 
                pip->ip_proto, 0);
            status = loop_xmit(pi, msg);
            if (status)
            {
                DEBUG_ERROR("ERROR(RTIP): _interface_write() - transmit error",
                    NOVAR, 0, 0);
                UPDATE_INFO(pi, xmit_errors, 1)
                return(status);
            }
            else
            {
                UPDATE_INFO(pi, xmit_packets, 1)
                UPDATE_INFO(pi, xmit_bytes, (dword)(DCUTOPACKET(msg)->length))
                return(0);
            }
        }
    }
#endif

    /* **************************************************                */
    /* Call device driver to send the packet. Retry once on failure      */
    DEBUG_LOG("interface_write - sending pkt", LEVEL_3, NOVAR, 0, 0);

    status=pi->pdev->xmit(pi, msg);
    if (status != 0 && status != 0x3fff)
    {
        DEBUG_LOG("error : interface_write - xmit error", LEVEL_3, NOVAR, 0, 0);
        UPDATE_INFO(pi, xmit_errors, 1)
        return(status);
    }
    else
    {
        UPDATE_INFO(pi, xmit_packets, 1)
        UPDATE_INFO(pi, xmit_bytes, (dword)(DCUTOPACKET(msg)->length))
    }
    return(status);   /* success - SEND_NO_BLOCK */
}

/* ********************************************************************   */
/* xmit_done_timer - process any device driver xmits which have timed out */
/*                                                                        */
/*   Decrements timer for any xmit in progress for all interfaces.  If    */
/*   a xmit has timed out it signals the IP layer with the error          */
/*   so the next xmit can be started.                                     */
/*                                                                        */
/*   Returns nothing                                                      */

void xmit_done_timer(void)
{
PIFACE pi;
int iface_no;

#if (CFG_NIFACES != 1)
    for (iface_no = 0; iface_no < CFG_NIFACES; iface_no++)
#else
    iface_no = 0;
#endif
    {
        PI_FROM_OFF(pi, iface_no)
#if (INCLUDE_XMIT_QUE)
        if (pi && pi->ctrl.list_xmit)
#else
        if (pi && pi->xmit_dcu)
#endif
        {
            OS_CLAIM_IFACE(iface_no, XMIT_DONE_IFACE)
            if (pi->xmit_done_timer == 1)
            {
                DEBUG_ERROR("xmit_done_timer: xmit timed out", NOVAR, 0, 0);
                pi->xmit_done_timer = 0;
                pi->xmit_status = ENETDOWN; /* pass errno back to IP layer */

#if (INCLUDE_TRK_PKTS)
                track_sem_info();
#endif

                /* timed out   */
                ks_invoke_output(pi);
            }
            else if (pi->xmit_done_timer > 1)
            {                                                      
                if (pi->xmit_done_timer <= CFG_ETHER_XMIT_TIMER)
                {
                    DEBUG_ERROR("xmit_done_timer: xmit timer decr", EBS_INT2,
                        pi->xmit_done_timer, ks_get_ticks());
                }
                pi->xmit_done_timer--;
            }

            OS_RELEASE_IFACE(iface_no)
        }
    }
}

