/*
 * pppd.h - PPP daemon global declarations.
 *
 * Copyright (c) 1989 Carnegie Mellon University.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by Carnegie Mellon University.  The name of the
 * University may not be used to endorse or promote products derived
 * from this software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
 *
 * $FreeBSD: src/usr.sbin/pppd/pppd.h,v 1.13 1999/08/28 01:19:08 peter Exp $
 */

/*
 * TODO:
 */
/**/
#ifndef __PPPD_H__
#define __PPPD_H__

#include "pppd/local.h"
#include <port/types.h>
#include <port/netfile.h>

#include <mhwcore/net/ppp_defs.h>

/* temporaire */
extern struct ppp_descriptor ppp_desc[]; /* instanceS du démon ppp */
extern struct protent *protocols[]; /* les protocoles  de ppp */

/*
 * Limits.
 */

#define NUM_PPP		1	/* One PPP interface supported (per process) */
#define MAXWORDLEN	1024	/* max length of word in file (incl null) */
#define MAXARGS		1	/* max # args to a command */
#define MAXNAMELEN	256	/* max length of hostname or name for auth */
#define MAXSECRETLEN	256	/* max length of password or secret */

/*
 * This structure is used to store information about certain
 * options, such as where the option value came from (/etc/ppp/options,
 * command line, etc.) and whether it came from a privileged source.
 */
struct option_info {
    int	    priv;		/* was value set by sysadmin? */
    char    *source;		/* where option came from */
};

/*
 * Option variables and default values.
 */
struct pppd_options {
#ifdef PPP_FILTER
  int	dflag;		/* Tell libpcap we want debugging */
#endif
  int	debug;		/* Debug flag */
  int	kdebugflag;		/* Tell kernel to print debug messages */
  int	default_device;	/* dependent on the used profile */
  char	devnam[MAXPATHLEN];	/* Device name */
  int	crtscts;		/* Use hardware flow control */
  int	modem;		/* Use modem control lines */
  int	inspeed;		/* Input/Output speed requested */
  unsigned int netmask;		/* IP netmask to set on interface */
  int	lockflag;		/* Create lock file to lock the serial dev */
  int	nodetach;		/* Don't detach from controlling MhwSerialDev */
  char	*connector;	/* Script to establish physical link */
  char	*disconnector;	/* Script to disestablish physical link */
  char	*welcomer;	/* Script to run after phys link estab. */
  int	max_con_attempts;	/* Maximum connect tries in non-demand mode */
  int	maxconnect;		/* Maximum connect time */
  /*  char	user[MAXNAMELEN];	 *//* Username for PAP */
  char	passwd[MAXSECRETLEN];	/* Password for PAP */
  int	auth_required;	/* Peer is required to authenticate */
  int	defaultroute;	/* assign default route through interface */
  int	proxyarp;		/* Set up proxy ARP entry for peer */
  int	uselogin;		/* Use /etc/passwd for checking PAP */
  int	lcp_echo_interval; 	/* Interval between LCP echo-requests */
  int	lcp_echo_fails;	/* Tolerance to unanswered echo-requests */
  char	our_name[MAXNAMELEN];	/* Our name for authentication purposes */
  char	remote_name[MAXNAMELEN]; /* Peer's name for authentication */
  int	explicit_remote;	/* User specified explicit remote name */
  int	usehostname;	/* Use hostname for our_name */
  int	disable_defaultip;	/* Don't use hostname for default IP adrs */
  char	*ipparam;	/* Extra parameter for ip up/down scripts */
  int	cryptpap;		/* Passwords in pap-secrets are encrypted */
  int	idle_time_limit;	/* Disconnect if idle for this many seconds */
  int	holdoff;		/* # seconds to pause before reconnecting */
  int	refuse_pap;		/* Set to say we won't do PAP */
  int	refuse_chap;	/* Set to say we won't do CHAP */

#ifdef MSLANMAN
  int	ms_lanman;    	/* Nonzero if use LanMan password instead of NT */
  /* Has meaning only with MS-CHAP challenges */
#endif

  struct option_info auth_req_info;
  struct option_info connector_info;
  struct option_info disconnector_info;
  struct option_info welcomer_info;
  struct option_info devnam_info;
#ifdef PPP_FILTER
  struct	bpf_program pass_filter;/* Filter program for packets to pass */
  struct	bpf_program active_filter; /* Filter program for link-active pkts */
  pcap_t  pc;			/* Fake struct pcap so we can compile expr */
#endif
};

/**
 * Dans la version actuelle, une seule instance est supportée.
 * mais il se peut que dans les versions futures plusieurs instances peuvent coexistées 
 * d'ou la nécessité de cette structure
 */
#define IFNAME_SIZE 32
typedef struct ppp_descriptor {
  unsigned int pppd_thread; /* pppd main thread */
  char	      user[MAXNAMELEN];                /* Our name for authenticating ourselves */
  int         done;                  /* 1 : sysinit done - 0 : not yet */
  char        ifname [IFNAME_SIZE];  /* Interface name */
  char        hostname[MAXNAMELEN];	 /* Our hostname */
  int         phase;			     /* where the link is at. Current state of link. see values below*/
  int         sockfd;                /* socket for doing interface ioctls */
  int         if_is_up;		         /* the interface is currently up */
  int relaunch;                      /* le nombre de temtatives */

  unsigned int   ifaddrs[2];	         /* local and remote addresses we set */
  unsigned int   default_route_gateway; /* gateway addr for default route */
  unsigned int   proxy_arp_addr;	     /* remote addr for proxy arp */

  int         demand;                /* Do dial-on-demand */
  int         persist;               /* Reopen link after it goes down */
  int         locked;                /* le device utilisé par pppd est réservé */
  char        *no_ppp_msg;           /* message dans le cas ou PPP n'est pas dispo */

  int	      ttyfd;		         /* Serial device file descriptor */
  char        target [MAXNAMELEN];  /* target number (phone number)*/
  unsigned long         local_addr;
  unsigned long         remote_addr;
  unsigned long         dns [2];

  char        *progname;			/* Name of this program */
  int         baud_rate;			/* Actual bits/second for serial device */

  int	      hungup;		/* Physical layer has disconnected */
  int         ppp_ifunit;			/* Interface unit number */

  long      etime;	/* End and Start time */
  long      stime;	/* End and Start time */
  int		  minutes;	/* connection duration */

  int         privileged;                     /* we're running as real uid root */

  int need_holdoff;		/* need holdoff period before restarting */
  int kill_link;
  int open_ccp_flag;

  unsigned char      outpacket_buf [PPP_MRU+PPP_HDRLEN]; /* buffer for outgoing packet */
  unsigned char      inpacket_buf  [PPP_MRU+PPP_HDRLEN]; /* buffer for incoming packet */

  int conn_running;    /* we have a [dis]connector running */

  struct pppd_options options; /* Option variables and default values. */
} ppp_descriptor;

/*
 * Values for phase.
 */
#define PHASE_DEAD		0
#define PHASE_INITIALIZE	1
#define PHASE_DORMANT		2
#define PHASE_ESTABLISH		3
#define PHASE_AUTHENTICATE	4
#define PHASE_CALLBACK		5
#define PHASE_NETWORK		6
#define PHASE_TERMINATE		7
#define PHASE_HOLDOFF		8

/*
 * The following struct gives the addresses of procedures to call
 * for a particular protocol.
 */
struct protent {
    unsigned short protocol;		/* PPP protocol number */
    /* Initialization procedure */
    void (*init) (int unit);
    /* Process a received packet */
    void (*input) (int unit, unsigned char *pkt, int len);
    /* Process a received protocol-reject */
    void (*protrej) (int unit);
    /* Lower layer has come up */
    void (*lowerup) (int unit);
    /* Lower layer has gone down */
    void (*lowerdown) (int unit);
    /* Open the protocol */
    void (*open) (int unit);
    /* Close the protocol */
    void (*close) (int unit, char *reason);
    /* Print a packet in readable form */
    int  (*printpkt) (unsigned char *pkt, int len,
			  void (*printer) (void *, char *, ...),
			  void *arg);
    /* Process a received data packet */
    void (*datainput) (int unit, unsigned char *pkt, int len);
    int  enabled_flag;		/* 0 iff protocol is disabled */
    char *name;			/* Text name of protocol */
    /* Check requested options, assign defaults */
    void (*check_options) (int);
    /* Configure interface for demand-dial */
/*      int  (*demand_conf) (int unit); */
    /* Say whether to bring up link for this pkt */
    int  (*active_pkt) (unsigned char *pkt, int len);
};

/*
 * Prototypes.
 */

/* Procedures exported from main.c. */
extern void cleanup (int unit);		/* Cleanup and exit with status */
void ppp_timeout (void (*func)(void *), void *arg, int t);
				/* Call func(arg) after t seconds */
void ppp_untimeout (void (*func)(void *), void *arg);
				/* Cancel call to func(arg) */
int run_program (char *prog, char **args, int must_exist);
				/* Run program prog with args in child */
void demuxprotrej (int, int);
				/* Demultiplex a Protocol-Reject */
/* Procedures exported from auth.c */
void link_required (int);	  /* we are starting to use the link */
void link_terminated (int);  /* we are finished with the link */
void link_down (int);	  /* the LCP layer has left the Opened state */
void link_established (int); /* the link is up; authenticate now */
void np_up (int, int);	  /* a network protocol has come up */
void np_down (int, int);	  /* a network protocol has gone down */
void np_finished (int, int); /* a network protocol no longer needs link */
void auth_peer_fail (int, int);
				/* peer failed to authenticate itself */
void auth_peer_success (int, int, char *, int);
				/* peer successfully authenticated itself */
void auth_withpeer_fail (int, int);
				/* we failed to authenticate ourselves */
void auth_withpeer_success (int, int);
				/* we successfully authenticated ourselves */
void auth_check_options (int unit);
				/* check authentication options supplied */
void auth_reset (int);	/* check what secrets we have */
int  check_passwd (int, char *, int, char *, int, char **, int *);
				/* Check peer-supplied username/password */
int  get_secret (int, char *, char *, char *, int *, int);
				/* get "secret" for chap */
int  auth_ip_addr (int, unsigned int);
				/* check if IP address is authorized */
int  bad_ip_adrs (unsigned int);
				/* check if IP address is unreasonable */
void check_access (struct net_file*, char *);
				/* check permissions on secrets file */

/* Procedures exported from demand.c */
/*  void demand_conf (void);	 *//* config interface(s) for demand-dial */
/*  void demand_block (void);	 *//* set all NPs to queue up packets */
/*  void demand_unblock (void);  *//* set all NPs to pass packets */
/*  void demand_discard (void);  *//* set all NPs to discard packets */
/*  void demand_rexmit (int);	 *//* retransmit saved frames for an NP */
/*  int  loop_chars (unsigned char *, int);  *//* process chars from loopback */
/*  int  loop_frame (unsigned char *, int);  *//* process frame from loopback */

/* Procedures exported from sys-*.c */
void sys_init (void);	/* Do system-dependent initialization */
void sys_cleanup (void);	/* Restore system state before exiting */
void sys_check_options (void); /* Check options specified */
void sys_close (void);	/* Clean up in a child before execing */
int  ppp_available (void);	/* Test whether ppp kernel support exists */
void establish_ppp (int);	/* Turn serial port into a ppp interface */
void disestablish_ppp (int); /* Restore port to normal operation */
void clean_check (void);	/* Check if line was 8-bit clean */
void restore_tty (int);	/* Restore port's original parameters */
void output_packet (int, unsigned char *, int); /* Output a PPP packet */
void wait_input (struct net_timeval *); /* Wait for input, with timeout */
#ifdef MHW_PPP_LOOP
void restore_loop (void);	/* Transfer ppp unit back to loopback */
void wait_loop_output (struct net_timeval *);/* Wait for pkt from loopback, with timeout */
#endif
void wait_time (struct net_timeval *); /* Wait for given length of time */
int  read_packet (unsigned char *, int flags); /* Read PPP packet */
/*  int  get_loop_output (void);  *//* Read pkts from loopback */
void ppp_send_config (int, int, unsigned int, int, int);
				/* Configure i/f transmit parameters */
void ppp_set_xaccm (int, ext_accm);
				/* Set extended transmit ACCM */
void ppp_recv_config (int, int, unsigned int, int, int);
				/* Configure i/f receive parameters */
int  ccp_test (int, unsigned char *, int, int);
				/* Test support for compression scheme */
void ccp_flags_set (int, int, int);
				/* Set kernel CCP state */
int  ccp_fatal_error (int); /* Test for fatal decomp error in kernel */
int  get_idle_time (int, struct ppp_idle *);
				/* Find out how long link has been idle */
int  sifvjcomp (int, int, int, int);
				/* Configure VJ TCP header compression */
int  sifup (int);		/* Configure i/f up (for IP) */
int  sifnpmode (int u, int proto, enum NPmode mode);
				/* Set mode for handling packets for proto */
int  sifdown (int);	/* Configure i/f down (for IP) */
int  sifaddr (int, unsigned int, unsigned int, unsigned int);
				/* Configure IP addresses for i/f */
int  cifaddr (int, unsigned int, unsigned int);
				/* Reset i/f IP addresses */
int  sifdefaultroute (int, unsigned int, unsigned int);
				/* Create default route through i/f */
int  cifdefaultroute (int, unsigned int, unsigned int);
				/* Delete default route through i/f */
int  sifproxyarp (int, unsigned int);
				/* Add proxy ARP entry for peer */
int  cifproxyarp (int, unsigned int);
				/* Delete proxy ARP entry for peer */
unsigned int GetMask (unsigned int); /* Get appropriate netmask for address */
int  lock (char *);	/* Create lock file for device */
void unlock (void);	/* Delete previously-created lock file */
/*  int  daemon (int, int); */	/* Detach us from terminal session */
void logwtmp (const char *, const char *, const char *);
				/* Write entry to wtmp file */
int  get_host_seed (void);	/* Get host-dependent random number seed */
#ifdef PPP_FILTER
int  set_filters (struct bpf_program *pass, struct bpf_program *active);
				/* Set filter programs in kernel */
#endif

/* Procedures exported from options.c */
int  parse_args (int argc, char **argv);
				/* Parse options from arguments given */
void pppd_usage (void);		/* Print a usage message */
int  options_from_file (char *filename, int must_exist, int check_prot,
			    int privileged);
				/* Parse options from an options file */
int  options_from_user (void); /* Parse options from user's .ppprc */
int  options_for_tty (void); /* Parse options from /etc/ppp/options.MhwSerialDev */
void pppd_scan_args (int argc, char **argv);
				/* Look for MhwSerialDev name in command-line args */
#ifndef NO_AUTH_FILES
int  getword (struct file *f, char *word, int *newlinep, char *filename);
				/* Read a word from a file */
#else
int  getword (char * f, char *word, int *newlinep, char *filename);
				/* Read a word from a file */
#endif
void option_error (char *fmt, ...);
				/* Print an error message about an option */
int setipaddr (char *);	/* set IP addresses */

/*  extern struct option_info auth_req_info; */
/*  extern struct option_info connector_info; */
/*  extern struct option_info disconnector_info; */
/*  extern struct option_info welcomer_info; */
/*  extern struct option_info devnam_info; */

/*
 * Inline versions of get/put char/short/long.
 * Pointer is advanced; we assume that both arguments
 * are lvalues and will already be in registers.
 * cp MUST be unsigned char *.
 */
#define GETCHAR(c, cp) { \
	(c) = *(cp)++; \
}
#define PUTCHAR(c, cp) { \
	*(cp)++ = (unsigned char) (c); \
}


#define GETSHORT(s, cp) { \
	(s) = *(cp)++ << 8; \
	(s) |= *(cp)++; \
}
#define PUTSHORT(s, cp) { \
	*(cp)++ = (unsigned char) ((s) >> 8); \
	*(cp)++ = (unsigned char) (s); \
}

#define GETLONG(l, cp) { \
	(l) = *(cp)++ << 8; \
	(l) |= *(cp)++; (l) <<= 8; \
	(l) |= *(cp)++; (l) <<= 8; \
	(l) |= *(cp)++; \
}
#define PUTLONG(l, cp) { \
	*(cp)++ = (unsigned char) ((l) >> 24); \
	*(cp)++ = (unsigned char) ((l) >> 16); \
	*(cp)++ = (unsigned char) ((l) >> 8); \
	*(cp)++ = (unsigned char) (l); \
}

#define INCPTR(n, cp)	((cp) += (n))
#define DECPTR(n, cp)	((cp) -= (n))

/*
 * System dependent definitions for user-level 4.3BSD UNIX implementation.
 */

#define DEMUXPROTREJ(u, p)	demuxprotrej(u, p)

#define TIMEOUT(r, f, t)	ppp_timeout((r), (f), (t))
#define UNTIMEOUT(r, f)		ppp_untimeout((r), (f))

#define BCOPY(s, d, l)		net_memcpy(d, s, l)
#define BZERO(s, n)		    net_memset(s, 0, n)

#if defined (DEBUG_PPP)
#define PRINTMSG(m, l)	{ m[l] = '\0'; MhwTraces(NET_LOG_INFO, "Remote message: %s", m); }
#else
#define PRINTMSG(m,l)
#endif

/*
 * NO_MEMORY - log an error message saying we ran out of memory, and quit.
 */
#define NO_MEMORY(msg,code) {\
  MhwTraces(NET_LOG_ERR, "\n\tMemory exhausted allocating %s(code=%d)\n", msg, code);\
  cleanup (unit);\
}


/*
 * MAKEHEADER - Add Header fields to a packet.
 */
#define MAKEHEADER(p, t) { \
    PUTCHAR(PPP_ALLSTATIONS, p); \
    PUTCHAR(PPP_UI, p); \
    PUTSHORT(t, p); }


#ifdef DEBUGALL
#define DEBUGMAIN	1
#define DEBUGFSM	1
#define DEBUGLCP	1
#define DEBUGIPCP	1
#define DEBUGUPAP	1
#define DEBUGCHAP	1
#endif

#ifndef LOG_PPP			/* we use LOG_LOCAL2 for MhwTraces by default */
#if defined(DEBUGMAIN) || defined(DEBUGFSM) || defined(DEBUGSYS) \
  || defined(DEBUGLCP) || defined(DEBUGIPCP) || defined(DEBUGUPAP) \
  || defined(DEBUGCHAP) || defined(DEBUG)
#define LOG_PPP LOG_LOCAL2
#else
#define LOG_PPP LOG_DAEMON
#endif
#endif /* LOG_PPP */

#ifdef DEBUGMAIN
#define MAINDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define MAINDEBUG(x)
#endif

#ifdef DEBUGSYS
#define SYSDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define SYSDEBUG(x)
#endif

#ifdef DEBUGFSM
#define FSMDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define FSMDEBUG(x)
#endif

#ifdef DEBUGLCP
#define LCPDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define LCPDEBUG(x)
#endif

#ifdef DEBUGIPCP
#define IPCPDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define IPCPDEBUG(x)
#endif

#ifdef DEBUGUPAP
#define UPAPDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define UPAPDEBUG(x)
#endif

#ifdef DEBUGCHAP
#define CHAPDEBUG(x)	if (ppp_desc[unit].options.debug) {MhwTraces(NET_LOG_INFO, "\n");MhwTraces x; }
#else
#define CHAPDEBUG(x)
#endif

#ifdef DEBUGIPXCP
#define IPXCPDEBUG(x)	if (ppp_desc[unit].options.debug) MhwTraces x
#else
#define IPXCPDEBUG(x)
#endif

#ifndef SIGTYPE
#if defined(sun) || defined(SYSV) || defined(POSIX_SOURCE)
#define SIGTYPE void
#else
#define SIGTYPE int
#endif /* defined(sun) || defined(SYSV) || defined(POSIX_SOURCE) */
#endif /* SIGTYPE */

#ifndef MIN
#define MIN(a, b)	((a) < (b)? (a): (b))
#endif
#ifndef MAX
#define MAX(a, b)	((a) > (b)? (a): (b))
#endif

#endif /* __PPP_H__ */
