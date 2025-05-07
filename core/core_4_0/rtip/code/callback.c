/*
* CALLBACK.C                                                   Version 2.4
*
* Callback functions from RTIP and ERTFS. The functions are arranged
* in 3 sections. A common section, RTIP section, and ERTFS section.
*
* Copyright (c) 1993, 1994, 1995 Etc Bin Systems
*               All Rights Reserved.
*
* Author: Peter Van Oudenaren and David Moore
*
* USER: You must implement these functions as appropriate for your system.
* Inspect each and modify as necessary. Please consult the RTIP or ERTFS
* manual for more guidance, and contact EBS if you need more explanation.
*
***********************************************************************/

#include "osenv.h"
#include "ostype.h"  /* IPW */
#include "type.h"
#include "ucos.h"
#include "osport.h"
#include "xnconf.h"  /* IPW */
#include "ebs.h"     /* IPW */
#include "rtip.h"
#if (defined(INCLUDE_RTIP))
#if (defined(INCLUDE_PPP) && INCLUDE_CHAP)
#include "ppp.h"
#endif
#endif      /* INCLUDE_RTIP */
#if (defined(INCLUDE_SNMP))
#include "snmp.h"
#endif
#include "rtipdbug.h"
#include <stdio.h>


#if (defined(INCLUDE_RTIP) || defined(INCLUDE_ERTFS))
/* ==========================================================================   */
/* (1) COMMON SUBROUTINES REQUIRED BY SMXNET and ERTFS                          */
/* ==========================================================================   */

#if (!USE_DB_L0)  
/* ********************************************************************      */
/* RTIP DEBUG CALLBACKS                                                      */
/* ********************************************************************      */
#ifdef _UCOS
  #include <debug.h>  /* from ST20 toolset */
#else
  #define DISPLAY_INT_SIZE 400
  char display_from_interrupt[DISPLAY_INT_SIZE+1] = {0};
#endif


void do_screen_output(char *msg)
{
#ifdef USE_HDI_DEBUG
  {
    extern void hdiDebugMessage(char *msg);

    hdiDebugMessage(msg);
  }
#else
	debugmessage(msg);
#endif
}


char *timestring(char *buff)
{
	dword timestamp = ks_get_ticks();
	int days, hrs, mins, secs, millisecs;

	millisecs = (int)(timestamp % ks_ticks_p_sec()) * ks_msec_p_tick();
	secs = (int)((timestamp / ks_ticks_p_sec()) % 60);
	mins = (int)((timestamp / (ks_ticks_p_sec() * 60)) % 60);
	hrs =  (int)((timestamp / (ks_ticks_p_sec() * 60 * 60)) % 24);
	days = (int)(timestamp / (ks_ticks_p_sec() * 60 * 60 * 24));
	
	sprintf(buff, "%03d-%02d:%02d:%02d.%03d", days, hrs, mins, secs, millisecs);

	return buff;
}


void  aos_wr_screen_string(PFCCHAR in_string, BOOLEAN from_interrupt)   
{
	char timestr[20];

  ARGSUSED_INT(from_interrupt);
  
  do_screen_output(timestring(timestr));
  do_screen_output(" ");
  do_screen_output((char *)in_string);
  do_screen_output("\n");
}



/* displays any errors which occured during an interrupt service routine;      */
/* called from timer task                                                      */
void aos_wr_interrupt_string(void)
{
#ifndef _UCOS
    if (tc_strlen(display_from_interrupt))
    {
        OS_ENTER_CRITICAL(); /* Disable interrupts */
        aos_wr_screen_string(display_from_interrupt, FALSE);
        display_from_interrupt[0] = '\0';
        OS_EXIT_CRITICAL();
    }
#endif
}

#endif /* !USE_DB_L0 */

#endif /* INCLUDE_RTIP || INCLUDE_ERTFS */

#if (defined(INCLUDE_RTIP))
/* ==========================================================================        */
/* (2) SUBROUTINES REQUIRED BY SMXNET/RTIP (see Chapter 11 of RTIP Reference Manual) */
/* ==========================================================================        */

#if (defined(INCLUDE_PPP) || INCLUDE_SLIP || INCLUDE_CSLIP)
/* ******************************************************************** */
/* CALLBACK ROUTINE FROM RTIP WHEN MODEM DROP (IP layer and PPP layer)  */
/* ******************************************************************** */

/* the following defines enable code to perform specific action in    */
/* response to a modem drop;                                          */
/* NOTE: sockets are not connected with an interface; it depends upon */
/*       the values in the routing table as to which interface        */
/*       a packet will be sent out on, therefore, if you have         */
/*       more than one interface, performing the following action     */
/*       on all the sockets in the system might not be what you       */
/*       want to do                                                   */
#define WAKEUP_SOCKETS  0   /* set to 1 if want to wake up all sockets */
                            /* blocked on recv, send etc   */
#define ABORT_SOCKETS   0   /* set to 1 if want to abort all sockets */
                            /* NOTE: we do not want to do this for      */
                            /*       TCREG since will abort sync socket */

#if (WAKEUP_SOCKETS)
extern PTCPPORT root_tcp_active_list;   /* Head of list of active TCP ports  */
extern PUDPPORT root_udp_active_list;   /* Head of list of active UDP ports */
#endif      /* WAKEUP_SOCKETS */

/* Carrier Detect Loss - possible action to take for a carrier loss;   */
/* Performs the following:                                             */
/*   - signals PPP open with FAILURE (xn_lcp_open)                     */
/*   - signals all sockets in the system with FAILURE (causing any     */
/*     API calls which are blocked to return failure)                  */
void rs232_connection_lost(int iface_no)
{
#if (WAKEUP_SOCKETS)
PTCPPORT port;
PUDPPORT pu_port; 

#if (INCLUDE_TCP)
    port = root_tcp_active_list;
    while (port)
    {
        port->ap.ctrl.rtip_errno = EPPPLINEDOWN;    /* pass to set signal routine */
        os_set_sent_signal((PANYPORT)port, FALSE);  /* wake up ARP */
        os_set_read_signal((PANYPORT)port, FALSE);  /* wake up read  */
        os_set_write_signal((PANYPORT)port, FALSE); /* wake up write and connect */

        port = port->ptcpnext;    /* get nxt port in linked list */
    }
#endif      /* INCLUDE_TCP */

#if (INCLUDE_UDP)
    pu_port = root_udp_active_list;
    while (pu_port)
    {
        pu_port->ap.ctrl.rtip_errno = EPPPLINEDOWN;    /* pass to set signal routine */
        os_set_read_signal((PANYPORT)pu_port, FALSE);  /* wake up read */
        os_set_sent_signal((PANYPORT)pu_port, FALSE);  /* wake up arp */

        pu_port = pu_port->pudpnext;
    }
#endif      /* INCLUDE_UDP */
#endif      /* WAKEUP_SOCKETS */

#if (ABORT_SOCKETS)
    xn_abort(-1, FALSE);        /* do not send reset for TCP sockets */
                                /* since not connected to remote   */
                                /* host                            */
#endif

    ARGSUSED_INT(iface_no);
}
#endif

#if (defined(INCLUDE_PPP) && INCLUDE_CHAP)
/* ********************************************************************                 */
/* CALLBACK ROUTINE FROM RTIP CHAP                                                      */
/* ********************************************************************                 */
/* Function:                                                                            */
/*   chap_get_random_value - calculate a random value for a CHAP challenge              */
/*                                                                                      */
/* Summary:                                                                             */
/*  void chap_get_random_value(PFBYTE rand_len, PFBYTE rand_value)                      */
/*    PFBYTE rand_len   - length of the random value                                    */
/*    PFBYTE rand_value - random value                                                  */
/*                                                                                      */
/* Description:                                                                         */
/*  Calculates a random length and value for a CHAP challenge.  The length is at        */
/*  least MD5_SIZE (16) bytes.                                                          */
/*                                                                                      */
/* Returns:                                                                             */
/*  Nothing                                                                             */
void chap_get_random_value(PFBYTE rand_len, PFBYTE rand_value)
{
word rand_num;
int i;

    *rand_len = (byte)(ks_get_ticks() % 25);
    if (*rand_len < MD5_SIZE)
        *rand_len = (byte)MD5_SIZE;

    /* set random number value for challenge      */
    /* tbd                                        */
    for (i=0; i < *rand_len; i++)
    {
        rand_num = (word)(ks_get_ticks() & 0x4);
        rand_value[i] = (byte)(ks_get_ticks() >> rand_num);
    }
}
#endif      /* INCLUDE_PPP && INCLUDE_CHAP */


#if (INCLUDE_SLIP || INCLUDE_CSLIP || defined(INCLUDE_PPP))
/* ********************************************************************      */
/* RAW PACKET MODE - callback from RTIP                                      */
/* ********************************************************************      */
/* callback routine, i.e. called from RTIP network stack (see rs232.c)       */
/* when a character is input and in raw mode;                                */
/* displays the character on the screen                                      */
void raw_mode_in_char(byte chr)     /*__fn__*/
{
  char msg[2];

  if (chr != '\r')
  {
    msg[0] = (char)chr;
    msg[1] = '\0';
    do_screen_output(msg);
  }
}
#endif      /* SLIP or CSLIP or PPP */


#endif /* INCLUDE_RTIP */



