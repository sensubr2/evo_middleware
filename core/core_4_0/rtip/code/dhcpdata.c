/*                                                                      */
/* DHCPDATA.C - DHCP GLOBAL DATA                                        */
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
/*      which is not constant.                                          */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "xnconf.h"  /* IPW */

#if (defined(INCLUDE_RTIP))

#if (defined(INCLUDE_DHCP_CLI))

#include "ebs.h"     /* IPW */
#include "rtip.h"
#include "dhcp.h"

/* ********************************************************************   */
/* DHCP API                                                               */
/* ********************************************************************   */
DHCP_callback_fp choose_dhcp_offer;

/* timer information   */
EBS_TIMER dhcp_timer_info;       

/* used to register DHCP init fnc   */
INIT_FNCS dhcp_fnc;      

#endif /* (defined(INCLUDE_DHCP_CLI)) */
#endif /* (defined(INCLUDE_RTIP)) */
