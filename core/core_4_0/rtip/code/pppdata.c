/* PPPDATA.C - PPP GLOBAL DATA                                          */
/*                                                                      */
/* EBS - RTIP                                                           */
/*                                                                      */
/* Copyright Peter Van Oudenaren , 1993                                 */
/* All rights reserved.                                                 */
/* This code may not be redistributed in source or linkable object form */
/* without the consent of its author.                                   */
/*                                                                      */
/*  Module description:                                                 */
/*      This module contains all the global data for PPP                */
/*      which is not constant.                                          */
/*                                                                      */
/*  Revision History:                                                   */
/*  11/98      initial coding                                           */
/*                                                                      */

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"
#include "rtip.h"
#if (defined(INCLUDE_PPP))
	#include "ppp.h"
#endif


#if (defined(INCLUDE_RTIP))
/* ********************************************************************   */
/* ********************************************************************   */
/* ************************ PPP ***************************************   */
/* ********************************************************************   */
/* ********************************************************************   */
#if (defined(INCLUDE_PPP))

/* ********************************************************************   */
/* PPPFSM                                                                 */
/* ********************************************************************   */

/* ********************************************************************   */
/* PPPLCP                                                                 */
/* ********************************************************************   */

/* ********************************************************************   */
/* PPPIPCP                                                                */
/* ********************************************************************   */

/* ********************************************************************   */
/* PPPPAP                                                                 */
/* ********************************************************************   */

/* ********************************************************************   */
/* PPPUSER                                                                */
/* ********************************************************************   */
#if (!PAP_FILE)
    char  pap_users[CFG_PAP_USERS][CFG_USER_REC_LEN];
#endif

#if (INCLUDE_CHAP)
/* ********************************************************************   */
/* PPPCHAP                                                                */
/* ********************************************************************   */

char  local_host[CFG_CHAP_NAMELEN+1];

struct _chap_secrets  chap_machine_secrets[CFG_CHAP_SECRETS];
#endif

/* ********************************************************************   */
/* CONTROL BLOCKS                                                         */
/* ********************************************************************   */
struct ppp_s   ppp_cb[CFG_NUM_RS232];     /* PPP control block */
struct lcp_s   lcp_cb[CFG_NUM_RS232];     /* LCP control block */
struct ipcp_s  ipcp_cb[CFG_NUM_RS232];        /* IPCP control block */
struct pap_s   pap_cb[CFG_NUM_RS232];     /* PAP control block */
#if (INCLUDE_CHAP)
struct chap_s  chap_cb[CFG_NUM_RS232];        /* CHAP control block */
#endif

#endif /*defined(INCLUDE_PPP) */
#endif /*defined(INCLUDE_RTIP) */

