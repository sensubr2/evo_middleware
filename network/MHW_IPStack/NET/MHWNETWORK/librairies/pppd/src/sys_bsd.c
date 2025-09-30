/*
 * sys-bsd.c - System-dependent procedures for setting up
 * PPP interfaces on bsd-4.4-ish systems (including 386BSD, NetBSD, etc.)
 *
 * Copyright (c) 1989 Carnegie Mellon University.
 * Copyright (c) 1995 The Australian National University.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by Carnegie Mellon University and The Australian National University.
 * The names of the Universities may not be used to endorse or promote
 * products derived from this software without specific prior written
 * permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 */

/*  #ifndef lint */
/*  static char rcsid[] = "$FreeBSD: src/usr.sbin/pppd/sys-bsd.c,v 1.17.2.1 2002/09/17 16:53:55 nectar Exp $"; */
/*  #endif */
/*	$NetBSD: sys-bsd.c,v 1.1.1.3 1997/09/26 18:53:04 christos Exp $	*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/MhwNetMemory.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>
#include <util/util.h>
#include <port/os_dep.h>

#include <mhwsys/socket.h>
#ifdef PPP_FILTER
#include <mhwcore/net/bpf.h>
#endif

#include <mhwcore/net/if.h>
#include <mhwcore/net/if_ppp.h>
#include <mhwcore/net/route.h>
#include <mhwcore/net/if_dl.h>
#include <mhwcore/netinet/in.h>

#include <mhwcore/netinet/if_ether.h> /*  #include <net/if_ether.h> */

/*added.le*/
#include <mhwsys/sockio.h>

#include "pppd/pppd.h"
#include "pppd/fsm.h"
#include "pppd/ipcp.h"
#include "pppd/debug.h"

#include <port/MhwNetApi.h>

static int initdisc    = -1;	/* Initial TTY discipline for ppp_fd */
static int initfdflags = -1;	/* Initial file descriptor flags for ppp_fd */
static int ppp_fd      = -1;		/* fd which is set to PPP discipline */
static int rtm_seq     =  0;
extern int ppp_errno; /* global pppd error */

#ifdef MHW_PPP_LOOP
static int loop_slave = -1;
static int loop_master;
static char loop_name[20];
static unsigned char inbuf[512]; /* buffer for chars read from loopback */
#endif

/* Prototypes for procedures local to this file. */
static int dodefaultroute (unsigned int, int);
static int get_ether_addr (unsigned int, struct sockaddr_dl *);
void cleanup(int unit);

/*
 * sys_init - System-dependent initialization.
 */
void sys_init() {
  int unit = 0; /* temporaire !!!!!!*/
  /* Get an internet socket for doing socket ioctl's on. */
  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.sys_init\n"));
  if (ppp_desc[unit].done)
	return; /* c'est déjà fait. */
  net_strcpy (ppp_desc[unit].ifname, "ppp0");
  if ((ppp_desc[unit].sockfd = mhw_socket(AF_INET, SOCK_DGRAM, 0)) >= 0) { /* descripteur valid */
	  ppp_desc[unit].done = 1;
	  return; /* socket creation OK */
  }
  /* cas d'erreur */
  PPPTraces ((NET_LOG_ERR, "pppd.sys_bsd.sys_init : Couldn't create IP socket\n"));
  cleanup(unit);
}

/*
 * sys_cleanup - restore any system state we modified before exiting:
 * mark the interface down, delete default route and/or proxy arp entry.
 */
void sys_cleanup() {
    struct ifreq ifr;

  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.sys_cleanup\n"));
    if (ppp_desc[0].if_is_up) {
	  net_strncpy(ifr.ifr_name, ppp_desc[0].ifname, sizeof(ifr.ifr_name));
	  if ((mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFFLAGS, (char *)&ifr) >= 0) && ((ifr.ifr_flags & IFF_UP) != 0)) {
	    ifr.ifr_flags &= ~IFF_UP;
	    mhw_ioctl(ppp_desc[0].sockfd, SIOCSIFFLAGS, (char *)&ifr);
	  }
    }
    if (ppp_desc[0].ifaddrs[0] != 0)
	  cifaddr(0, ppp_desc[0].ifaddrs[0], ppp_desc[0].ifaddrs[1]);
    if (ppp_desc[0].default_route_gateway)
	  cifdefaultroute(0, 0, ppp_desc[0].default_route_gateway);
    if (ppp_desc[0].proxy_arp_addr)
	  cifproxyarp(0, ppp_desc[0].proxy_arp_addr);
}

/*
 * sys_close - Clean up in a child process before execing.
 */
void sys_close() {
  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.sys_close\n"));
  if (ppp_desc[0].done && ppp_desc[0].sockfd > 0) {
	  mhw_close(ppp_desc[0].sockfd);
	  ppp_desc[0].sockfd = -1;
	  ppp_desc[0].done = 0;
  }
#ifdef MHW_PPP_LOOP
    if (loop_slave >= 0) {
	close(loop_slave);
	close(loop_master);
    }
#endif
}

/*
 * sys_check_options - check the options that the user specified
 */
void sys_check_options () {
}

/*
 * ppp_available - check whether the system has any ppp interfaces
 * (in fact we check whether we can do an ioctl on ppp0).
 */
int ppp_available () {
    int ok;
    struct ifreq ifr;
/*  	struct file* sf; */

    ppp_desc[0].no_ppp_msg = "\
This system lacks kernel support for PPP.  To include PPP support\n\
in the kernel, please follow the steps detailed in the README.bsd\n\
file in the ppp-2.2 distribution.\n";

  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.ppp_available\n"));
  if (ppp_desc[0].done == 0)
	sys_init ();

  net_strncpy(ifr.ifr_name, "ppp0", sizeof (ifr.ifr_name));
  ok = (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFFLAGS, (char *) &ifr) >= 0);
  
  return ok;
}

/*
 * establish_ppp - Turn the serial port into a ppp interface.
 */
void establish_ppp(int fd) {
    int pppdisc = PPPDISC;
    int x;
	int unit = 0; /* temporaire !!!!*/

	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.establish_ppp\n"));
	initdisc = -1;
	ppp_fd = -1;
	initfdflags = -1;

    /*
     * Save the old line discipline of fd, and set it to PPP.
     */
    if (mhw_ioctl(fd, TIOCGETD, (char *)&initdisc) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : Couldn't save the old line discipline\n");
	  ppp_errno = -1;
	  return;
    }
    if (mhw_ioctl(fd, TIOCSETD, (char *)&pppdisc) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : Couldn't set line discipline to PPP\n");
	  ppp_errno = -1;
	  return;
    }

	/*
	 * Find out which interface we were given.
	 */
	if (mhw_ioctl(fd, PPPIOCGUNIT, (char *)&ppp_desc[unit].ppp_ifunit) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : mhw_ioctl (PPPIOCGUNIT) error\n");
	  ppp_errno = -1;
	  return;
	}

    ppp_fd = fd;

    /*
     * Enable debug in the driver if requested.
     */
    if (ppp_desc[unit].options.kdebugflag) {
	  if (mhw_ioctl(fd, PPPIOCGFLAGS, (char *)&x) < 0) {
		MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : Couldn't get the device flags\n");
	  } else {
	    x |= (ppp_desc[unit].options.kdebugflag & 0xFF) * SC_DEBUG;
	    if (mhw_ioctl(fd, PPPIOCSFLAGS, (char *) &x) < 0)
		  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : Couldn't enable debug in the driver\n");
	  }
    }

    /*
     * Set device for non-blocking reads.
     */
    if ((mhw_ioctl(fd, TIOCGETF, (char *)&initfdflags)) == -1) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.establish_ppp : mhw_ioctl => Couldn't get device flags\n");
	  ppp_errno = -1;
	  return;
    }

	initfdflags |= MHW_O_NONBLOCK;

    if ((mhw_ioctl(fd, TIOCSETF, (char *)&initfdflags)) == -1) {
	  MhwTraces(NET_LOG_WARNING, "Couldn't set device to non-blocking mode\n");
	  ppp_errno = -1;
	  return;
    }
	if (ppp_desc[unit].hungup)
	  ppp_errno = -1;

}

/*
 * restore_loop - reattach the ppp unit to the loopback.
 */
#ifdef MHW_PPP_LOOP
void restore_loop () {
    int x;
	int unit = 0; /* temporaire !!!!*/

	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.restore_loop\n"));
    /*
     * Transfer the ppp interface back to the loopback.
     */
    if (mhw_ioctl(ppp_fd, PPPIOCXFERUNIT, 0) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.restore_loop : mhw_ioctl(transfer ppp unit) error\n");
	  cleanup(unit);
    }
    x = PPPDISC;
    if (mhw_ioctl(loop_slave, TIOCSETD, (char *)&x) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.restore_loop : mhw_ioctl(TIOCSETD) error\n");
	  cleanup(unit);
    }

    /*
     * Check that we got the same unit again.
     */
    if (mhw_ioctl(loop_slave, PPPIOCGUNIT, (char *)&x) < 0) {	
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.restore_loop : mhw_ioctl(PPPIOCGUNIT) error\n");
	  cleanup(unit);
    }
    if (x != ppp_desc[0].ppp_ifunit) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.restore_loop : transfer_ppp failed: wanted unit %d, got %d",
				ppp_desc[0].ppp_ifunit, x);
	  cleanup(unit);
    }
    ppp_fd = loop_slave;
}
#endif

/*
 * disestablish_ppp - Restore the serial port to normal operation.
 */
void disestablish_ppp(int fd) {
  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.disestablish_ppp\n"));
  /* Reset non-blocking mode on fd. */
  if (initfdflags != -1 && ((mhw_ioctl(fd, TIOCSETF, (char *)&initfdflags)) < 0))
	MhwTraces(NET_LOG_WARNING, "pppd.sys_bsd.disestablish_ppp : Couldn't restore device fd flags\n");
  initfdflags = -1;
  
  /* Restore old line discipline. */
  if (initdisc >= 0 && mhw_ioctl(fd, TIOCSETD, (char *)&initdisc) < 0)
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.disestablish_ppp : ioctl(TIOCSETD) error\n");
  initdisc = -1;
  
  if (fd == ppp_fd)
	ppp_fd = -1;
  rtm_seq = 0;
}

/*
 * Check whether the link seems not to be 8-bit clean.
 */
void clean_check () {
    int x;
    char *s;

  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.clean_check\n"));
    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) == 0) {
	s = NET_NULL;
	switch (~x & (SC_RCV_B7_0|SC_RCV_B7_1|SC_RCV_EVNP|SC_RCV_ODDP)) {
	case SC_RCV_B7_0:
	    s = "bit 7 set to 1";
	    break;
	case SC_RCV_B7_1:
	    s = "bit 7 set to 0";
	    break;
	case SC_RCV_EVNP:
	    s = "odd parity";
	    break;
	case SC_RCV_ODDP:
	    s = "even parity";
	    break;
	}
	if (s != NET_NULL) {
	    MhwTraces(NET_LOG_WARNING, "Serial link is not 8-bit clean:");
	    MhwTraces(NET_LOG_WARNING, "All received characters had %s", s);
	}
    }
}

/*
 * output - Output PPP packet.
 */
int ggg = 1;
void output_packet(int unit, unsigned char *p, int len) {
  int error;

  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.output_packet\n"));
  if (ppp_desc[unit].options.debug) {
#ifdef RW_DUMP
	DUMP_IO(p,len,"output");
#endif
	log_packet(p, len, "sent ", NET_LOG_DEBUG);
  }
  if (ggg) { /* !!! */
	ggg = 0;
	MhwNetSleep (1);
  }
  if ((error = NetWrite (ppp_desc[unit].ttyfd, p, len, 0)) < 0) {
	if (error != NET_EIO)
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.output_packet : write error => %d\n", error);
  }
}

/*
 * wait_input - wait until there is data available on ttyfd,
 * for the length of time specified by *timo (indefinite
 * if timo is NET_NULL).
 */
void wait_input(struct net_timeval *timo) {
#ifdef MHW_PPP_SELECT
    mhwfd_set ready;
    int n;

	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.wait_input\n"));
    if (ppp_desc[unit].ttyfd >= FD_SETSIZE) {
	    MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.wait_input : descriptor too big");
	    cleanup(1);
    }
    FD_ZERO(&ready);
    FD_SET(ppp_desc[unit].ttyfd, &ready);
    n = NetSelect(ppp_desc[unit].ttyfd+1, &ready, NET_NULL, &ready, timo);
    if (n < 0 && n != NET_EINTR) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.wait_input : select error => %d\n", n);
	  cleanup(1);
    }
#endif
}

/*
 * wait_loop_output - wait until there is data available on the
 * loopback, for the length of time specified by *timo (indefinite
 * if timo is NET_NULL).
 */
#ifdef MHW_PPP_LOOP
void wait_loop_output(struct net_timeval *timo) {
    mhwfd_set ready;
    int n;
	int unit = 0; /* temporaire !!!!!!*/

	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.wait_loop_output\n"));
    if (loop_master >= MHWFD_SETSIZE) {
	    MhwTraces(NET_LOG_ERR, "descriptor too big");
	    cleanup(unit);
    }
    MHWFD_ZERO(&ready);
    MHWFD_SET(loop_master, &ready);
    n = NetSelect(loop_master + 1, &ready, NET_NULL, &ready, timo);
    if (n < 0 && n != NET_EINTR) {
	MhwTraces(NET_LOG_ERR, "select\n");
	cleanup(unit);
    }
}
#endif

/*
 * wait_time - wait for a given length of time or until a
 * signal is received.
 */
void wait_time(struct net_timeval *timo) {
/*      int n; */

  PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.wait_time : %d secs %d usec\n", timo->tv_sec, timo->tv_usec));
  if (timo->tv_sec == 0) timo->tv_sec = 1;
  /*  n = */ MhwNetSleep (timo->tv_sec);

/*      if (n != 0 && n != NET_EINTR) { */
/*  	  MhwTraces(NET_LOG_ERR, "select\n"); */
/*  	  cleanup(1); */
/*      } */
}

/*
 * read_packet - get a PPP packet from the serial device.
 */
int read_packet(unsigned char *buf, int flags) {
	int unit = 0;
    int len = 0;
/*  	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.read_packet\n")); */
    if ((len = NetRead(ppp_desc[unit].ttyfd, buf, PPP_MTU + PPP_HDRLEN, flags)) < 0) {
	  if ((len < 0) && ((len == NET_ETIMEDOUT) || (len == NET_EWOULDBLOCK) || (len == NET_EINTR)))
	    return len;
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.read_packet : read error => %d\n", len);
	  cleanup(unit);
    }
	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.read_packet : %d bytes\n", len));
    return len;
}

/*
 * get_loop_output - read characters from the loopback, form them
 * into frames, and detect when we want to bring the real link up.
 * Return value is 1 if we need to bring up the link, 0 otherwise.
 */
#ifdef MHW_PPP_LOOP
int get_loop_output() {
    int rv = 0;
    int n;
	PPPTraces ((NET_LOG_INFO, "pppd.sys_bsd.get_loop_output\n"));
    while ((n = NetRead(loop_master, inbuf, sizeof(inbuf), 0)) >= 0) {
	  if (loop_chars(inbuf, n))
	    rv = 1;
    }

    if (n == 0) {
	  MhwTraces(NET_LOG_ERR, "eof on loopback");
	  cleanup(1);
    } else if (n != NET_EWOULDBLOCK){
	  MhwTraces(NET_LOG_ERR, "read from loopback\n");
	  cleanup(1);
    }

    return rv;
}
#endif

/*
 * ppp_send_config - configure the transmit characteristics of
 * the ppp interface.
 */
void ppp_send_config(int unit, int mtu, unsigned int asyncmap, int pcomp, int accomp) {
    unsigned int x;
    struct ifreq ifr;

    net_strncpy(ifr.ifr_name, ppp_desc[unit].ifname, sizeof (ifr.ifr_name));
    ifr.ifr_mtu = mtu;
    if (mhw_ioctl(ppp_desc[unit].sockfd, SIOCSIFMTU, (char *) &ifr) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_send_config : mhw_ioctl(SIOCSIFMTU) error\n");
	cleanup(unit);
    }

    if (mhw_ioctl(ppp_fd, PPPIOCSASYNCMAP, (char *) &asyncmap) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_send_config : mhw_ioctl(PPPIOCSASYNCMAP) error\n");
	cleanup(unit);
    }

    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_send_config : mhw_ioctl (PPPIOCGFLAGS) error\n");
	cleanup(unit);
    }
    x = pcomp? x | SC_COMP_PROT: x &~ SC_COMP_PROT;
    x = accomp? x | SC_COMP_AC: x &~ SC_COMP_AC;
    if (mhw_ioctl(ppp_fd, PPPIOCSFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_send_config : mhw_ioctl(PPPIOCSFLAGS) error\n");
	cleanup(unit);
    }
}


/*
 * ppp_set_xaccm - set the extended transmit ACCM for the interface.
 */
void ppp_set_xaccm( int unit, ext_accm accm) {
  int error;
  if (((error = mhw_ioctl(ppp_fd, PPPIOCSXASYNCMAP, (char *)accm)) < 0) && (error != NET_ENOTTY))
	MhwTraces(NET_LOG_WARNING, "pppd.sys_bsd.ppp_set_xaccm : mhw_ioctl(set extended ACCM) error\n");
}

/*
 * ppp_recv_config - configure the receive-side characteristics of
 * the ppp interface.
 */
void ppp_recv_config( int unit, int mru, unsigned int asyncmap, int pcomp, int accomp) {
    int x;

    if (mhw_ioctl(ppp_fd, PPPIOCSMRU, (char *) &mru) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_recv_config : mhw_ioctl(PPPIOCSMRU) error\n");
	cleanup(unit);
    }
    if (mhw_ioctl(ppp_fd, PPPIOCSRASYNCMAP, (char *) &asyncmap) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_recv_config : mhw_ioctl(PPPIOCSRASYNCMAP) error\n");
	cleanup(unit);
    }
    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_recv_config : mhw_ioctl (PPPIOCGFLAGS) error\n");
	cleanup(unit);
    }
    x = !accomp? x | SC_REJ_COMP_AC: x &~ SC_REJ_COMP_AC;
    if (mhw_ioctl(ppp_fd, PPPIOCSFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ppp_recv_config : mhw_ioctl(PPPIOCSFLAGS) error\n");
	cleanup(unit);
    }
}

/*
 * ccp_test - ask kernel whether a given compression method
 * is acceptable for use.  Returns 1 if the method and parameters
 * are OK, 0 if the method is known but the parameters are not OK
 * (e.g. code size should be reduced), or -1 if the method is unknown.
 */
int ccp_test(unit, opt_ptr, opt_len, for_transmit)
    int unit, opt_len, for_transmit;
    unsigned char *opt_ptr;
{
  int error;
  struct ppp_option_data data;
  
  data.ptr = opt_ptr;
  data.length = opt_len;
  data.transmit = for_transmit;
  if ((error = mhw_ioctl(/*ttyfd*/ppp_fd, PPPIOCSCOMPRESS, (char *) &data)) >= 0)
	return 1;
  return (error == NET_ENOBUFS) ? 0 : -1;
}

/*
 * ccp_flags_set - inform kernel about the current state of CCP.
 */
void ccp_flags_set(unit, isopen, isup)
    int unit, isopen, isup;
{
    int x;

    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ccp_flags_set : mhw_ioctl (PPPIOCGFLAGS) error\n");
	return;
    }
    x = isopen? x | SC_CCP_OPEN: x &~ SC_CCP_OPEN;
    x = isup? x | SC_CCP_UP: x &~ SC_CCP_UP;
    if (mhw_ioctl(ppp_fd, PPPIOCSFLAGS, (char *) &x) < 0)
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ccp_flags_set : mhw_ioctl(PPPIOCSFLAGS) error\n");
}

/*
 * ccp_fatal_error - returns 1 if decompression was disabled as a
 * result of an error detected after decompression of a packet,
 * 0 otherwise.  This is necessary because of patent nonsense.
 */
int
ccp_fatal_error(unit)
    int unit;
{
    int x;

    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.ccp_fatal_error : mhw_ioctl(PPPIOCGFLAGS) error\n");
	return 0;
    }
    return x & SC_DC_FERROR;
}

/*
 * get_idle_time - return how long the link has been idle.
 */
int
get_idle_time(u, ip)
    int u;
    struct ppp_idle *ip;
{
    return mhw_ioctl(ppp_fd, PPPIOCGIDLE, (char *)ip) >= 0;
}


#ifdef PPP_FILTER
/*
 * set_filters - transfer the pass and active filters to the kernel.
 */
int
set_filters(pass, active)
    struct bpf_program *pass, *active;
{
    int ret = 1;

    if (pass->bf_len > 0) {
	if (mhw_ioctl(getFile(ppp_fd), PPPIOCSPASS, pass) < 0) {
	    MhwTraces(NET_LOG_ERR, "Couldn't set pass-filter in kernel\n");
	    ret = 0;
	}
    }
    if (active->bf_len > 0) {
	if (mhw_ioctl(getFile(ppp_fd), PPPIOCSACTIVE, active) < 0) {
	    MhwTraces(NET_LOG_ERR, "Couldn't set active-filter in kernel\n");
	    ret = 0;
	}
    }
    return ret;
}
#endif

/*
 * sifvjcomp - config tcp header compression
 */
int
sifvjcomp(u, vjcomp, cidcomp, maxcid)
    int u, vjcomp, cidcomp, maxcid;
{
    unsigned int x;

    if (mhw_ioctl(ppp_fd, PPPIOCGFLAGS, (char *) &x) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifvjcomp : mhw_ioctl (PPPIOCGFLAGS) error\n");
	return 0;
    }
    x = vjcomp ? x | SC_COMP_TCP: x &~ SC_COMP_TCP;
    x = cidcomp? x & ~SC_NO_TCP_CCID: x | SC_NO_TCP_CCID;
    if (mhw_ioctl(ppp_fd, PPPIOCSFLAGS, (char *) &x) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifvjcomp : mhw_ioctl(PPPIOCSFLAGS) error\n");
	  return 0;
    }
    if (vjcomp && mhw_ioctl(ppp_fd, PPPIOCSMAXCID, (char *) &maxcid) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifvjcomp : mhw_ioctl(PPPIOCSFLAGS) error\n");
	  return 0;
    }
    return 1;
}

/*
 * sifup - Config the interface up and enable IP packets to pass.
 */
int
sifup(u)
    int u;
{
    struct ifreq ifr;

    net_strncpy(ifr.ifr_name, ppp_desc[0].ifname, sizeof (ifr.ifr_name));
    if (mhw_ioctl(ppp_desc[u].sockfd, SIOCGIFFLAGS, (char *) &ifr) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifup : mhw_ioctl (SIOCGIFFLAGS) error\n");
	return 0;
    }
    ifr.ifr_flags |= IFF_UP;
    if (mhw_ioctl(ppp_desc[u].sockfd, SIOCSIFFLAGS, (char *) &ifr) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifup : mhw_ioctl(SIOCSIFFLAGS) error\n");
	return 0;
    }
    ppp_desc[u].if_is_up = 1;
    return 1;
}

/*
 * sifnpmode - Set the mode for handling packets for a given NP.
 */
int
sifnpmode(u, proto, mode)
    int u;
    int proto;
    enum NPmode mode;
{
    struct npioctl npi;

    npi.protocol = proto;
    npi.mode = mode;
    if (mhw_ioctl(ppp_fd, PPPIOCSNPMODE, (char *)&npi) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifnpmode : mhw_ioctl(set NP %d mode to %d) error\n", proto, mode);
	return 0;
    }
    return 1;
}

/*
 * sifdown - Config the interface down and disable IP.
 */
int sifdown(int u) {
  struct ifreq ifr;
  int rv;
  struct npioctl npi;

  rv = 1;
  npi.protocol = PPP_IP;
  npi.mode = NPMODE_ERROR;
  mhw_ioctl(ppp_fd, PPPIOCSNPMODE, (char *) &npi);
  /* ignore errors, because ppp_fd might have been closed by now. */

  net_strncpy(ifr.ifr_name, ppp_desc[u].ifname, sizeof (ifr.ifr_name));
  if (mhw_ioctl(ppp_desc[u].sockfd, SIOCGIFFLAGS, (char *) &ifr) < 0) {
	MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifdown : mhw_ioctl (SIOCGIFFLAGS) error\n");
	rv = 0;
  } else {
	ifr.ifr_flags &= ~IFF_UP;
	if (mhw_ioctl(ppp_desc[u].sockfd, SIOCSIFFLAGS, (char *) &ifr) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.sifdown : mhw_ioctl(SIOCSIFFLAGS) error\n");
	  rv = 0;
	}
  }
  ppp_desc[u].if_is_up = 0;

  return rv;
}

/*
 * SET_SA_FAMILY - set the sa_family field of a struct sockaddr,
 * if it exists.
 */
#define SET_SA_FAMILY(addr, family)		\
    BZERO((char *) &(addr), sizeof(addr));	\
    addr.sa_family = (family); 			\
    addr.sa_len = sizeof(addr);

/*
 * sifaddr - Config the interface IP addresses and netmask.
 */
int sifaddr(int u, unsigned int o, unsigned int h, unsigned int m) {
  int error;
  struct ifaliasreq ifra;
  struct ifreq ifr;
  
  net_memset ((char *)&ifra, 0, sizeof (struct ifaliasreq) );
  net_memset ((char *)&ifr, 0, sizeof (struct ifreq) );
  
  net_strncpy(ifra.ifra_name, ppp_desc[u].ifname, sizeof(ifra.ifra_name));
  SET_SA_FAMILY(ifra.ifra_addr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_addr)->sin_addr.s_addr = o;
  SET_SA_FAMILY(ifra.ifra_broadaddr, AF_INET);
  ((struct sockaddr_in *) &ifra.ifra_broadaddr)->sin_addr.s_addr = h;
  if (m != 0) {
	SET_SA_FAMILY(ifra.ifra_mask, AF_INET);
	((struct sockaddr_in *) &ifra.ifra_mask)->sin_addr.s_addr = m;
  } else
	BZERO(&ifra.ifra_mask, sizeof(ifra.ifra_mask));
  BZERO(&ifr, sizeof(ifr));
  net_strncpy(ifr.ifr_name, ppp_desc[u].ifname, sizeof(ifr.ifr_name));
  if ((error = mhw_ioctl(ppp_desc[u].sockfd, SIOCDIFADDR, (char *) &ifr)) < 0) {
	if (error != NET_EADDRNOTAVAIL)
	  MhwTraces(NET_LOG_WARNING, "Couldn't remove interface address\n");
  }
  if ((error = mhw_ioctl(ppp_desc[u].sockfd, SIOCAIFADDR, (char *) &ifra)) < 0) {
	if (error != NET_EEXIST) {
	  MhwTraces(NET_LOG_ERR, "Couldn't set interface address\n");
	  return 0;
	}
	MhwTraces(NET_LOG_WARNING,
			  "Couldn't set interface address: Address %s already exists",
			  ip_ntoa(o));
  }
  ppp_desc[u].ifaddrs[0] = o;
  ppp_desc[u].ifaddrs[1] = h;
  return 1;
}

/*
 * cifaddr - Clear the interface IP addresses, and delete routes
 * through the interface if possible.
 * 1 si OK
 * 0 si adresse pas valable
 */
int cifaddr(int u, unsigned int o, unsigned int h) {
    struct ifaliasreq ifra;
	int error;

	net_memset ((char *)&ifra, 0, sizeof (struct ifaliasreq) );
    ppp_desc[0].ifaddrs[0] = 0;
    net_strncpy(ifra.ifra_name, ppp_desc[0].ifname, sizeof(ifra.ifra_name));
    SET_SA_FAMILY(ifra.ifra_addr, AF_INET);
    ((struct sockaddr_in *) &ifra.ifra_addr)->sin_addr.s_addr = o;
    SET_SA_FAMILY(ifra.ifra_broadaddr, AF_INET);
    ((struct sockaddr_in *) &ifra.ifra_broadaddr)->sin_addr.s_addr = h;
    BZERO(&ifra.ifra_mask, sizeof(ifra.ifra_mask));
    if ((error = mhw_ioctl(ppp_desc[0].sockfd, SIOCDIFADDR, (char *) &ifra)) < 0) {
	  if (error != NET_EADDRNOTAVAIL)
	    MhwTraces(NET_LOG_WARNING, "Couldn't delete interface address\n");
	  return 0;
    }
    return 1;
}

/*
 * sifdefaultroute - assign a default route through the address given.
 */
int sifdefaultroute(int u, unsigned int l, unsigned int g) {
    return dodefaultroute(g, 's');
}

/*
 * cifdefaultroute - delete a default route through the address given.
 */
int cifdefaultroute(int u, unsigned int l, unsigned int g) {
    return dodefaultroute(g, 'c');
}

/*
 * dodefaultroute - talk to a routing socket to add/delete a default route.
 */
int dodefaultroute(unsigned int g, int cmd) {
    int routes;
    struct {
	struct rt_msghdr	hdr;
	struct sockaddr_in	dst;
	struct sockaddr_in	gway;
	struct sockaddr_in	mask;
    } rtmsg;

    if ((routes = mhw_socket(PF_ROUTE, SOCK_RAW, AF_INET)) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't %s default route: socket\n",
	       cmd=='s'? "add": "delete");
	return 0;
    }

    net_memset(&rtmsg, 0, sizeof(rtmsg));
    rtmsg.hdr.rtm_type = cmd == 's'? RTM_ADD: RTM_DELETE;
    rtmsg.hdr.rtm_flags = RTF_UP | RTF_GATEWAY | RTF_STATIC;
    rtmsg.hdr.rtm_version = RTM_VERSION;
    rtmsg.hdr.rtm_seq = ++rtm_seq;
    rtmsg.hdr.rtm_addrs = RTA_DST | RTA_GATEWAY | RTA_NETMASK;
    rtmsg.dst.sin_len = sizeof(rtmsg.dst);
    rtmsg.dst.sin_family = AF_INET;
    rtmsg.gway.sin_len = sizeof(rtmsg.gway);
    rtmsg.gway.sin_family = AF_INET;
    rtmsg.gway.sin_addr.s_addr = g;
    rtmsg.mask.sin_len = sizeof(rtmsg.dst);
    rtmsg.mask.sin_family = AF_INET;

    rtmsg.hdr.rtm_msglen = sizeof(rtmsg);
    if (NetWrite(routes, (char*)&rtmsg, sizeof(rtmsg), 0) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't %s default route\n",
	       cmd=='s'? "add": "delete");
	
	mhw_close(routes);
	return 0;
    }

	mhw_close(routes);
    ppp_desc[0].default_route_gateway = (cmd == 's')? g: 0;
    return 1;
}

#if RTM_VERSION >= 3

/*
 * sifproxyarp - Make a proxy ARP entry for the peer.
 */
static struct {
    struct rt_msghdr		hdr;
    struct sockaddr_inarp	dst;
    struct sockaddr_dl		hwa;
    char			extra[128];
} arpmsg;

static int arpmsg_valid;

int
sifproxyarp(unit, hisaddr)
    int unit;
    unsigned int hisaddr;
{
    int routes;

    /*
     * Get the hardware address of an interface on the same subnet
     * as our local address.
     */
    net_memset(&arpmsg, 0, sizeof(arpmsg));
    if (!get_ether_addr(hisaddr, &arpmsg.hwa)) {
	MhwTraces(NET_LOG_ERR, "Cannot determine ethernet address for proxy ARP");
	return 0;
    }

    if ((routes = mhw_socket(PF_ROUTE, SOCK_RAW, AF_INET)) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't add proxy arp entry: socket\n");
	return 0;
    }

    arpmsg.hdr.rtm_type = RTM_ADD;
    arpmsg.hdr.rtm_flags = RTF_ANNOUNCE | RTF_HOST | RTF_STATIC;
    arpmsg.hdr.rtm_version = RTM_VERSION;
    arpmsg.hdr.rtm_seq = ++rtm_seq;
    arpmsg.hdr.rtm_addrs = RTA_DST | RTA_GATEWAY;
    arpmsg.hdr.rtm_inits = RTV_EXPIRE;
    arpmsg.dst.sin_len = sizeof(struct sockaddr_inarp);
    arpmsg.dst.sin_family = AF_INET;
    arpmsg.dst.sin_addr.s_addr = hisaddr;
    arpmsg.dst.sin_other = SIN_PROXY;

    arpmsg.hdr.rtm_msglen = (char *) &arpmsg.hwa - (char *) &arpmsg
	+ arpmsg.hwa.sdl_len;
    if (NetWrite(routes, (char*)&arpmsg, arpmsg.hdr.rtm_msglen, 0) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't add proxy arp entry\n");
	mhw_close(routes);
	return 0;
    }

    mhw_close(routes);
    arpmsg_valid = 1;
    ppp_desc[unit].proxy_arp_addr = hisaddr;
    return 1;
}

/*
 * cifproxyarp - Delete the proxy ARP entry for the peer.
 */
int
cifproxyarp(unit, hisaddr)
    int unit;
    unsigned int hisaddr;
{
    int routes;

    if (!arpmsg_valid)
	return 0;
    arpmsg_valid = 0;

    arpmsg.hdr.rtm_type = RTM_DELETE;
    arpmsg.hdr.rtm_seq = ++rtm_seq;

    if ((routes = mhw_socket(PF_ROUTE, SOCK_RAW, AF_INET)) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't delete proxy arp entry: socket\n");
	return 0;
    }

    if (NetWrite(routes, (char*)&arpmsg, arpmsg.hdr.rtm_msglen, 0) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't delete proxy arp entry\n");
	mhw_close(routes);
	return 0;
    }

	mhw_close(routes);
    ppp_desc[unit].proxy_arp_addr = 0;
    return 1;
}

#else	/* RTM_VERSION */

/*
 * sifproxyarp - Make a proxy ARP entry for the peer.
 */
int sifproxyarp(unit, hisaddr)
    int unit;
    unsigned int hisaddr;
{
    struct arpreq arpreq;
    struct {
	struct sockaddr_dl	sdl;
	char			space[128];
    } dls;

    BZERO(&arpreq, sizeof(arpreq));

    /*
     * Get the hardware address of an interface on the same subnet
     * as our local address.
     */
    if (!get_ether_addr(hisaddr, &dls.sdl)) {
	MhwTraces(NET_LOG_ERR, "Cannot determine ethernet address for proxy ARP");
	return 0;
    }

    arpreq.arp_ha.sa_len = sizeof(struct sockaddr);
    arpreq.arp_ha.sa_family = AF_UNSPEC;
    BCOPY(LLADDR(&dls.sdl), arpreq.arp_ha.sa_data, dls.sdl.sdl_alen);
    SET_SA_FAMILY(arpreq.arp_pa, AF_INET);
    ((struct sockaddr_in *) &arpreq.arp_pa)->sin_addr.s_addr = hisaddr;
    arpreq.arp_flags = ATF_PERM | ATF_PUBL;
    if (mhw_ioctl(ppp_desc[unit].sockfd, SIOCSARP, (char *)&arpreq) < 0) {
	MhwTraces(NET_LOG_ERR, "Couldn't add proxy arp entry\n");
	return 0;
    }

    ppp_desc[unit].proxy_arp_addr = hisaddr;
    return 1;
}

/*
 * cifproxyarp - Delete the proxy ARP entry for the peer.
 */
int
cifproxyarp(unit, hisaddr)
    int unit;
    unsigned int hisaddr;
{
    struct arpreq arpreq;

    BZERO(&arpreq, sizeof(arpreq));
    SET_SA_FAMILY(arpreq.arp_pa, AF_INET);
    ((struct sockaddr_in *) &arpreq.arp_pa)->sin_addr.s_addr = hisaddr;
    if (mhw_ioctl(ppp_desc[unit].sockfd, SIOCDARP, (char *)&arpreq) < 0) {
	MhwTraces(NET_LOG_WARNING, "Couldn't delete proxy arp entry\n");
	return 0;
    }
    ppp_desc[unit].proxy_arp_addr = 0;
    return 1;
}
#endif	/* RTM_VERSION */

/*
 * get_ether_addr - get the hardware address of an interface on the
 * the same subnet as ipaddr.
 */
#define MAX_IFS		32

int get_ether_addr(unsigned int ipaddr, struct sockaddr_dl *hwaddr) {
    struct ifreq *ifr, *ifend, *ifp;
    unsigned int ina, mask;
    struct sockaddr_dl *dla;
    struct ifreq ifreq;
    struct ifconf ifc;
    struct ifreq ifs[MAX_IFS];

    ifc.ifc_len = sizeof(ifs);
    ifc.ifc_req = ifs;
    if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFCONF, (char *)&ifc) < 0) {
	  MhwTraces(NET_LOG_ERR, "pppd.sys_bsd.get_ether_addr : mhw_ioctl(SIOCGIFCONF) error\n");
	return 0;
    }

    /*
     * Scan through looking for an interface with an Internet
     * address on the same subnet as `ipaddr'.
     */
    ifend = (struct ifreq *) (ifc.ifc_buf + ifc.ifc_len);
    for (ifr = ifc.ifc_req; ifr < ifend;
		ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
		    + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)))) {
	if (ifr->ifr_addr.sa_family == AF_INET) {
	    ina = ((struct sockaddr_in *) &ifr->ifr_addr)->sin_addr.s_addr;
	    net_strncpy(ifreq.ifr_name, ifr->ifr_name, sizeof(ifreq.ifr_name));
	    /*
	     * Check that the interface is up, and not point-to-point
	     * or loopback.
	     */
	    if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFFLAGS, (char *)&ifreq) < 0)
		continue;
	    if ((ifreq.ifr_flags &
		 (IFF_UP|IFF_BROADCAST|IFF_POINTOPOINT|IFF_LOOPBACK|IFF_NOARP))
		 != (IFF_UP|IFF_BROADCAST))
		continue;
	    /*
	     * Get its netmask and check that it's on the right subnet.
	     */
	    if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFNETMASK, (char *)&ifreq) < 0)
		continue;
	    mask = ((struct sockaddr_in *) &ifreq.ifr_addr)->sin_addr.s_addr;
	    if ((ipaddr & mask) != (ina & mask))
		continue;

	    break;
	}
    }

    if (ifr >= ifend)
	return 0;
    MhwTraces(NET_LOG_INFO, "found interface %s for proxy arp", ifr->ifr_name);

    /*
     * Now scan through again looking for a link-level address
     * for this interface.
     */
    ifp = ifr;
    for (ifr = ifc.ifc_req; ifr < ifend; ) {
	if (net_strcmp(ifp->ifr_name, ifr->ifr_name) == 0
	    && ifr->ifr_addr.sa_family == AF_LINK) {
	    /*
	     * Found the link-level address - copy it out
	     */
	    dla = (struct sockaddr_dl *) &ifr->ifr_addr;
	    BCOPY(dla, hwaddr, dla->sdl_len);
	    return 1;
	}
	ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
	    + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)));
    }

    return 0;
}

/*
 * Return user specified netmask, modified by any mask we might determine
 * for address `addr' (in network byte order).
 * Here we scan through the system's list of interfaces, looking for
 * any non-point-to-point interfaces which might appear to be on the same
 * network as `addr'. If we find any, we OR in their netmask to the
 * user-specified netmask.
 */
unsigned int GetMask(unsigned int addr) {
  unsigned int     mask, nmask, ina;
  struct ifreq  *ifr, *ifend, ifreq;
  struct ifconf ifc;
  struct ifreq  ifs[MAX_IFS];
  
  addr = ntohl(addr);
  if (IN_CLASSA(addr))	/* determine network mask for address class */
	nmask = IN_CLASSA_NET;
  else if (IN_CLASSB(addr))
	nmask = IN_CLASSB_NET;
  else
	nmask = IN_CLASSC_NET;
  /* class D nets are disallowed by bad_ip_adrs */
  mask = ppp_desc[0].options.netmask | htonl(nmask);
  
  /*
   * Scan through the system's network interfaces.
   */
  ifc.ifc_len = sizeof(ifs);
  ifc.ifc_req = ifs;
  if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFCONF, (char *)&ifc) < 0) {
	MhwTraces(NET_LOG_WARNING, "pppd.sys_bsd.GetMask : mhw_ioctl(SIOCGIFCONF) error\n");
	return mask;
  }
  ifend = (struct ifreq *) (ifc.ifc_buf + ifc.ifc_len);
  for (ifr = ifc.ifc_req; ifr < ifend;
	   ifr = (struct ifreq *) ((char *)&ifr->ifr_addr
							   + MAX(ifr->ifr_addr.sa_len, sizeof(ifr->ifr_addr)))) {
	/*
	 * Check the interface's internet address.
	 */
	if (ifr->ifr_addr.sa_family != AF_INET)
	  continue;
	ina = ((struct sockaddr_in *) &ifr->ifr_addr)->sin_addr.s_addr;
	if ((ntohl(ina) & nmask) != (addr & nmask))
	  continue;
	/*
	 * Check that the interface is up, and not point-to-point or loopback.
	 */
	net_strncpy(ifreq.ifr_name, ifr->ifr_name, sizeof(ifreq.ifr_name));
	if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFFLAGS, (char *)&ifreq) < 0)
	  continue;
	if ((ifreq.ifr_flags & (IFF_UP|IFF_POINTOPOINT|IFF_LOOPBACK))
	    != IFF_UP)
	  continue;
	/*
	 * Get its netmask and OR it into our mask.
	 */
	if (mhw_ioctl(ppp_desc[0].sockfd, SIOCGIFNETMASK, (char *)&ifreq) < 0)
	  continue;
	mask |= ((struct sockaddr_in *)&ifreq.ifr_addr)->sin_addr.s_addr;
  }
  return mask;
}

/*
 * org :
 * Use the hostid as part of the random number seed.
 * mhw :
 * use of local variable address as part of the random number seed. (why not)
 */
int get_host_seed () {
  int i = 0, j; /* l'emplacement dans la pile dépend du moment du lancement de ppp et de la phase d'init de la boite */
  j = (int)&i; /* pour eviter les WARNING */
  return j;
}

/*
 * lock - create a lock file for the named lock device
 */

int lock(char *dev) {
  MhwTraces (1, "lock on <%s>\n", dev);
  return 0;
}

/*
 * unlock - remove our lockfile
 */
void unlock() {
  MhwTraces (1, "unlock\n");
}

unsigned long getPPPLocalAddr () {
  return ppp_desc[0].local_addr;
}

unsigned long getPPPRemoteAddr () {
  return ppp_desc[0].remote_addr;
}

/**
 * get dns server addresses
 *
 * Cette méthode permet de récupérer les adresses du serveur DNS négocier par PPP.
 * ppp_unit : est la valeur retourner par l'appel à openPPP
 * addr     : est un emplacement mémoire, réserver par l'appelant, de {2 * sizeof (unsigned long)}
 *
 */
void ppp_getDNSAddresses (int ppp_unit, struct in_addr *addr) {
  MhwTraces(1, "pppd.sys_bsd.ppp_getDNSAddresses\n");
  addr[0].s_addr = ppp_desc[ppp_unit].dns [0];
  addr[1].s_addr = ppp_desc[ppp_unit].dns [1];
}
void ppp_get_dns_addresses (struct in_addr *addr, int *count) {
  if (addr == NET_NULL) {
	MhwTraces(1, "pppd.sys_bsd.ppp_get_dns_addresses failed : null address\n");
	*count = 0;
	return;
  }
  ppp_getDNSAddresses(0/*faire attention : une seule interface PPP*/, addr);
  *count = 2;
}

