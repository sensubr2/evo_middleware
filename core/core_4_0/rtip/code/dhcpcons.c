/*                                                                      */
/* DHCPCONS.C - DHCP CONSTANT GLOBAL DATA                               */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module contains all the global data for DHCP               */
/*      which is never modified.                                        */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "xnconf.h"  /* IPW */

#if (defined(INCLUDE_DHCP_CLI))

#include "ebs.h"
#include "rtip.h"
#include "dhcp.h"



/* ********************************************************************   */
/* DHCPAPI                                                                */
/* ********************************************************************   */
const DHCP_conf dhcp_default_conf =
{
    (PFDHCP_param)(0),  /* plist */
    0,                  /* plist_entries */
    TRUE,               /* request_std_params */
    TRUE,               /* apply_std_params */
    /*86400,            // lease_time -- 1 day   */
    1000,
    {0,0,0,0},          /* client_ip_addr */
    {0,0,0,0},          /* req_ip_addr */
    (PFBYTE)(0),        /* vendor_specific */
    0                   /* vs_size */
};

/* ********************************************************************   */
/* DHCPPROC                                                               */
/* ********************************************************************   */
const DHCP_param std_param_lst[DHCP_STD_PARAMS] = 
{
    {ROUTER_OPTION, 50},
    {MDRS, 50},
    {DEFAULT_IP_TTL, 50},
    {SUBNET_MASK, 50},
    {PATH_MTU_AT, 50},
    {STATIC_ROUTE_OP, 50},
    {ARP_CT_OP, 50},
    {TCP_DEFAULT_TTL, 50},
    {TCP_KA_INTERVAL, 50},
    {TCP_KA_GARBAGE, 50}
};

#endif

