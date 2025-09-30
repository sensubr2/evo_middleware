/*
 * main.c - Point-to-Point Protocol main module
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
 */

/*  #ifndef lint */
/*  static char rcsid[] = "$FreeBSD: src/usr.sbin/pppd/main.c,v 1.19.2.1 2002/07/30 03:50:40 peter Exp $"; */
/*  #endif */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>
#include <port/MhwMath.h>
#include <port/rt_api.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>
#include <port/os_dep.h>

#include <mhwsys/socket.h>

#include <port/MhwNetApi.h>

#include "pppd/pppd.h"
#include "pppd/magic.h"
#include "pppd/fsm.h"
#include "pppd/lcp.h"
#include "pppd/ipcp.h"
#include "pppd/upap.h"
#include "pppd/chap.h"
#include "pppd/ccp.h"
#include "pppd/pathnames.h"
#include "pppd/patchlevel.h"

#include "pppd/local.h"
#include "pppd/debug.h"

void cleanup (int);
static int  get_input (int unit);
static void hup (int);
static void term (int);
static void holdoff_end (void *);

/* pour la gestion des timeout */
extern void calltimeout (void);
extern struct net_timeval *timeleft (struct net_timeval *);

/* ppp daemon thread body */ 
static void *pppd_main(void* args);

/**
 * Dans la version actuelle, une seule instance est supportée.
 * mais il se peut que dans les versions futures, le mode multi-instance devient nécessaire.
 * d'ou la nécessité de cette structure.
 * dans le cas du multi-instances : toutes les variables globales suivantes disparaiteront => migration vers la structure au-dessus
 */
struct ppp_descriptor ppp_desc[NPPP]; /* instance du démon ppp */
static int ppp_index = 0;
int ppp_errno = 0; /* global pppd error */
/*  unsigned int wait_child_end; */
unsigned int sem_ppp_open = -1;
unsigned int sem_ppp_close = -1;
unsigned int sem_ppp_lock = -1;
struct Args  main_args;
static int ppp_down = 1;
static int ppp_connecting = 0;
static int ppp_connected = 0;

static void (*upper_layer_notify)(int);
extern void (*device_layer_notify)(int);

extern void (*get_dns_addresses) (struct in_addr *addr, int *count);
extern void ppp_get_dns_addresses (struct in_addr *addr, int *count);

/*
 * PPP Data Link Layer "protocol" table.
 * One entry per supported protocol.
 * The last entry must be NET_NULL.
 */
struct protent *protocols[] = {
  &lcp_protent,
  &pap_protent,
  &chap_protent,
#ifdef CBCP_SUPPORT
  &cbcp_protent,
#endif
  &ipcp_protent,
  &ccp_protent,
#ifdef IPX_CHANGE
  &ipxcp_protent,
#endif
#ifdef AT_CHANGE
  &atcp_protent,
#endif
  NET_NULL
};

#ifdef DEBUG_PPP
static char *msg_phase [] = {
  "PHASE_DEAD",
  "PHASE_INITIALIZE",
  "PHASE_DORMANT",
  "PHASE_ESTABLISH",
  "PHASE_AUTHENTICATE",
  "PHASE_CALLBACK",
  "PHASE_NETWORK",
  "PHASE_TERMINATE",
  "PHASE_HOLDOFF"
};
#endif

int openPPP(struct Args *args, char *user, char* target, char* devname/*  , int flags */, void (*notify)(int)) {
  int i = 0;
  int unit = ppp_index;
  if (unit < 0) {
	PPPTraces ((0, "pppd.main.openPPP : Invalid PPPD Index\n"));
	return -1;
  }

  if (ppp_connected) {
	PPPTraces ((0, "pppd.main.openPPP : already connected\n"));
	return -1;
  }

  device_layer_notify = net_notify;
  if (get_dns_addresses == NET_NULL)
	get_dns_addresses = ppp_get_dns_addresses;

  /* synchronisation avec la machine d'état*/
  if (sem_ppp_lock == -1) sem_ppp_lock = net_mutex_create(); /* "global pppd lock" */

  net_mutex_lock(sem_ppp_lock);
  
  if (ppp_index >= NPPP) {
	PPPTraces ((0, "pppd.main.openPPP : the maximum number of ppp interface is reached\n"));
	net_mutex_unlock(sem_ppp_lock);
	return -1;
  }
  if (ppp_down == 0) {
	PPPTraces ((1, "pppd.main.openPPP : pppd is already started\n"));
	net_mutex_unlock(sem_ppp_lock);
	return -1;
  }
  PPPTraces ((1, "pppd.main.openPPP : <user=%s / target=%s / devname=%s>", user, target, devname));
  net_memset (&ppp_desc[unit], 0, sizeof (ppp_desc[unit]));

  ppp_errno          =  0; /* global pppd error */
  sem_ppp_open       = -1;
  sem_ppp_close      = -1;

#ifdef PPP_FILTER
  ppp_desc[unit].options.dflag = 0;		/* Tell libpcap we want debugging */
#endif
#if defined (DEBUG_PPP)
  ppp_desc[unit].options.debug = 1;		/* Debug flag */
#else
  ppp_desc[unit].options.debug = 0;		/* Debug flag */
#endif

  ppp_desc[unit].options.kdebugflag = 1;		/* Tell kernel to print debug messages */
  ppp_desc[unit].options.default_device = 1;	/* dependent on profil */
  net_memcpy (ppp_desc[unit].options.devnam, devname, ((i = net_strlen (devname)) > MAXPATHLEN) ? MAXPATHLEN : i);
  ppp_desc[unit].options.crtscts = 0;		/* Use hardware flow control */
  ppp_desc[unit].options.modem = 1;		/* Use modem control lines */
  ppp_desc[unit].options.inspeed = 0;		/* Input/Output speed requested */
  ppp_desc[unit].options.netmask = 0;		/* IP netmask to set on interface */
  ppp_desc[unit].options.lockflag = 0;		/* Create lock file to lock the serial dev */
  ppp_desc[unit].options.nodetach = 0;		/* Don't detach from controlling MhwSerialDev */
  ppp_desc[unit].options.connector = NET_NULL;	/* Script to establish physical link */
  ppp_desc[unit].options.disconnector = NET_NULL;	/* Script to disestablish physical link */
  ppp_desc[unit].options.welcomer = NET_NULL;	/* Script to run after phys link estab. */

  /*une valeur supperieur à 1 est incompatible avec org.dvb.net.rc (mhp) : c'est l'application qui décide !! */
  ppp_desc[unit].options.max_con_attempts = 1;	/* Maximum connect tries in non-demand mode */

  ppp_desc[unit].options.maxconnect = 0;		/* Maximum connect time */
  ppp_desc[unit].options.auth_required = 1;	/* Peer is required to authenticate */
  ppp_desc[unit].options.defaultroute = 0;	/* assign default route through interface */
  ppp_desc[unit].options.proxyarp = 0;		/* Set up proxy ARP entry for peer */
  ppp_desc[unit].options.uselogin = 0;		/* Use /etc/passwd for checking PAP */
  ppp_desc[unit].options.lcp_echo_interval = 0; 	/* Interval between LCP echo-requests */
  ppp_desc[unit].options.lcp_echo_fails = 0;	/* Tolerance to unanswered echo-requests */
  ppp_desc[unit].options.explicit_remote = 0;	/* User specified explicit remote name */
  ppp_desc[unit].options.usehostname = 0;	/* Use hostname for our_name */
  ppp_desc[unit].options.disable_defaultip = 0;	/* Don't use hostname for default IP adrs */
  ppp_desc[unit].options.ipparam = NET_NULL;	/* Extra parameter for ip up/down scripts */
  ppp_desc[unit].options.idle_time_limit = 0;	/* Disconnect if idle for this many seconds */
  ppp_desc[unit].options.holdoff = 0;		/* # seconds to pause before reconnecting */
  ppp_desc[unit].options.refuse_pap = 0;		/* Set to say we won't do PAP */
  ppp_desc[unit].options.refuse_chap = 0;	/* Set to say we won't do CHAP */
#ifdef MSLANMAN
  ppp_desc[unit].options.ms_lanman = 0;    	/* Nonzero if use LanMan password instead of NT */
  /* Has meaning only with MS-CHAP challenges */
#endif

  ppp_desc[unit].no_ppp_msg = "Sorry - this system lacks PPP kernel support\n";
  ppp_desc[unit].phase = PHASE_INITIALIZE; /* phase initiale de la FSM de PPP */
  ppp_desc[unit].relaunch = 3;

  /* aucune politique de nommage n'est définie !!! */
  ppp_desc[unit].hostname[0] = 0;
  ppp_desc[unit].hostname [net_strlen (ppp_desc[unit].hostname)] = 0; /* :-))) */

  net_memcpy (ppp_desc[unit].user, user, net_strlen (user));
  net_memcpy (ppp_desc[unit].target, target, net_strlen (target));

  /* attach ppp network interface */
/*    pppattach (NET_NULL); */

  /* argument utilisateur */
  main_args.argc = args->argc;
  main_args.argv = args->argv;

  /* synchronisation avec la machine d'état*/
  if (sem_ppp_open == -1) sem_ppp_open = net_sem_create (0);

  /* upper layer notify fonction */
  upper_layer_notify = notify;
  /* lancement de la machine d'état*/
  ppp_desc[unit].pppd_thread = net_thread_create("pppd", 0, pppd_main, &main_args);
  if (ppp_desc[unit].pppd_thread == 0) {
	PPPTraces ((0, "pppd.main : pppd thread creation failed"));
	ppp_errno = -1;
	goto end;
  }

  PPPTraces ((1, "pppd.openPPP : <daemon thread id= 0x%08x / sem_ppp_open id= 0x%08x>", (int)ppp_desc[unit].pppd_thread, (int)sem_ppp_open));
  PPPTraces ((1, "pppd.main : waiting on sem_ppp_open => id= 0x%08x", sem_ppp_open));

  ppp_connecting = 1;
  net_mutex_unlock(sem_ppp_lock);
  net_sem_wait (sem_ppp_open);
  net_mutex_lock(sem_ppp_lock);
  ppp_connecting = 0;
 end:
  if (ppp_errno == 0) {PPPTraces ((1, "pppd.main.openPPP : <PPPD daemon is started => id=%d / errno=%d>", unit, ppp_errno));}
  else                {PPPTraces ((1, "pppd.main.openPPP : <PPPD daemon NOT started => id=%d / errno=%d>", unit, ppp_errno));}
  PPPTraces ((1, "pppd.main : destroy sem_ppp_open"));
  net_sem_destroy (sem_ppp_open);
  sem_ppp_open = -1;
  if (ppp_errno == 0) {
	ppp_connected = 1;
	ppp_index++;
	ppp_down = 0;
	net_mutex_unlock (sem_ppp_lock);
	PPPTraces ((1, "pppd.main : returned pppd unit %d", unit));
	return unit;
  } else {
	ppp_down = 1;
	net_mutex_unlock(sem_ppp_lock);
	PPPTraces ((1, "pppd.main : openPPP failed", unit));
	return ppp_errno;
  }
}

int closePPP (int id) {
  PPPTraces ((1, "pppd.main.closePPP ... (id:%d)\n", id));

  if ((ppp_down && !ppp_connecting) || (id < 0)) {
	PPPTraces ((NET_LOG_INFO, "\tpppd.main.closePPP : pppd is down OR invalid ppp descriptor => nothing to do ...\n"));
	return 0;
  }

  if (sem_ppp_close == -1) sem_ppp_close = net_sem_create (0);

  net_mutex_lock(sem_ppp_lock);

  if (ppp_desc[id].conn_running == 1) {
	if (dev_disconnect (ppp_desc[id].ttyfd) < 0) {
	  PPPTraces ((1, "pppd.main.closePPP : disconnect failed"));
	}
  }

  term (id);
  PPPTraces ((1, "pppd.main.closePPP : shutdown requested"));

  net_mutex_unlock(sem_ppp_lock);
  PPPTraces ((1, "pppd.main.closePPP : waiting end of pppd"));
  net_sem_wait (sem_ppp_close);
  net_mutex_lock(sem_ppp_lock);

/*    PPPTraces ((1, " PPPD.main.closePPP : mhw_close call\n")); */
/*    mhw_close(ppp_desc[unit].ttyfd); */
  if (ppp_connected == 1) {
	ppp_index--;
	ppp_connected = 0;
  }
  
  PPPTraces ((1, "pppd.main.closePPP : destroy \"sem_ppp_close\""));
  net_sem_destroy (sem_ppp_close);
  sem_ppp_close = -1;
  ppp_down = 1;
  ppp_connecting = 0;
  PPPTraces ((1, "pppd.main.closePPP : ppp connection closed", id));
  net_mutex_unlock(sem_ppp_lock);
  /**/
  /*   net_sem_destroy (sem_ppp_lock);  */ /* il est là tout le temps, toute la vie de la STB*/
/*   sem_ppp_lock = -1; */

  return 0;
}

void *pppd_main(void* args) {
  int              i, error;
  struct net_timeval   timo = {0, 0};
  struct protent   *protp;
  int              connect_attempts = 0;

  int argc     = ((struct Args*)args)->argc;
  char **argv  = ((struct Args*)args)->argv;
  int unit = 0; /* temporaire :-))) !!!!*/

  CPU_USE_GET_TICKS();

  PPPTraces ((1, "pppd.main.pppd_main ... \n"));
  MhwTraces (1, "### >>> PPPD thread ID = 0x%x <<< ###\n", net_thread_id ());

  net_mutex_lock(sem_ppp_lock);
  /*
   * Initialize to the standard option set, then parse, in order,
   * the system options file, the user's options file,
   * the MhwSerialDev's options file, and the command line arguments.
   */
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i)
	(*protp->init)(0);

  ppp_desc[unit].progname = *argv;

  /* lecture des options apartir du fichier de config */
  if (!options_from_file(_PATH_SYSOPTIONS/* "/etc/ppp/options" */, !ppp_desc[unit].privileged, 0, 1) || !options_from_user()) {
	ppp_errno = -1; /**/
	goto pppd_end_1;
  }
  if ( !options_for_tty() || !parse_args(argc-1, argv+1)) {
	ppp_errno = -1; /**/
	goto pppd_end_1;
  }

  /**
   * attach  supported network interfaces : this is the ppp network interface
   */
  pppattach (NET_NULL);

  /*
   * Check that we are running as root.
   * root !!?
   */

  if (!ppp_available()) {
	option_error(ppp_desc[unit].no_ppp_msg);
	ppp_errno = -1; /**/
	goto pppd_end_2;
  }

  /*
   * Check that the options given are valid and consistent.
   */
  sys_check_options(); /* vide */
  auth_check_options(0);
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i)
	if (protp->check_options != NET_NULL)
	  (*protp->check_options)(0);
  if (ppp_desc[unit].demand && ppp_desc[unit].options.connector == 0) {
	option_error("connect script required for demand-dialling\n");
	ppp_errno = -1; /**/
	goto pppd_end_2;
  }

  /*
   * Initialize system-dependent stuff and magic number package.
   */
  sys_init (); /* création socket pour les ioctls */
  magic_init ();
  
  for (;;) {
	PPPTraces ((1, "\npppd.main.pppd_main : connection start & ppp negociation\n"));
	ppp_desc[unit].need_holdoff = 1;

	/*
	 * Lock the device if we've been asked to.
	 */
	if (ppp_desc[unit].options.lockflag && !ppp_desc[unit].options.default_device) {
	  if (lock(ppp_desc[unit].options.devnam) < 0) {
		ppp_errno = -1; /**/
		goto pppd_end_2;
	  }
	  ppp_desc[unit].locked = 1;
	}

	/*
	 * Open the serial device and set it up to be the ppp interface.
	 * First we open it in non-blocking mode so we can set the
	 * various termios flags appropriately.  If we aren't dialling
	 * out and we want to use the modem lines, we reopen it later
	 * in order to wait for the carrier detect signal from the modem.
	 */
	while ((ppp_desc[unit].relaunch > 0) && 
		   ((ppp_desc[unit].ttyfd = mhw_open(ppp_desc[unit].options.devnam, MHW_O_NONBLOCK | MHW_O_RDWR)) < 0)) {
	  PPPTraces ((1, "pppd.main.pppd_main : ppp => relaunch = %d / connect attempts = %d / max_con_attempts = %d\n", 
				 ppp_desc[unit].relaunch, connect_attempts, ppp_desc[unit].options.max_con_attempts));
	  ppp_desc[unit].relaunch--;
	  if (!ppp_desc[unit].persist || (ppp_errno != 0)) {
		PPPTraces ((1, "pppd.main.pppd_main : peristence mode desactivated\n"));	  
		ppp_errno = -1;
		goto pppd_end_2;
	  }
	}
	if ((ppp_desc[unit].ttyfd < 0) || (ppp_errno != 0)) {
	  PPPTraces ((0, "pppd.main.pppd_main : mhw_open ERROR\n"));
	  ppp_errno = -1;
	  goto pppd_end_2;
	}

	PPPTraces ((1, "pppd.main.pppd_main : serial device opened correctly\n"));
	ppp_desc[unit].hungup = 0;
	ppp_desc[unit].kill_link = 0;

	/* set line speed, flow control, etc.; clear CLOCAL if modem option */
	setup_device (ppp_desc[unit].ttyfd, 0);
	ppp_desc[unit].conn_running = 1;
	do {
	  /* run connection */
	  PPPTraces ((1, "pppd.main.pppd_main : the %d attempt to connect the modem ...", connect_attempts + 1));
	  net_mutex_unlock(sem_ppp_lock);
	  ppp_errno = dev_connect (ppp_desc[unit].ttyfd, ppp_desc[unit].target);
	  if ((++connect_attempts < ppp_desc[unit].options.max_con_attempts) && (ppp_errno != 0) && ppp_desc[unit].need_holdoff) {
		PPPTraces ((1, "pppd.main.pppd_main : %d seconds to pause before reconnecting the modem ...", ppp_desc[unit].options.holdoff));
		MhwNetSleep (ppp_desc[unit].options.holdoff);
	  }
	  net_mutex_lock(sem_ppp_lock);
	} while (ppp_errno != 0 && (connect_attempts < ppp_desc[unit].options.max_con_attempts) && (ppp_desc[unit].kill_link == 0));
	ppp_desc[unit].conn_running = 0;

	if (ppp_errno != 0) {
	  PPPTraces ((NET_LOG_ERR, "Connect failed"));
	  goto pppd_end_3;
	}
	PPPTraces ((1, "pppd.main.pppd_main : connection done after %d connect attempts\n",connect_attempts));
	PPPTraces ((1, "pppd.main.pppd_main : set up the serial device as a ppp interface\n"));

	/* set up the serial device as a ppp interface */
	establish_ppp(ppp_desc[unit].ttyfd);
	if (ppp_errno < 0)
	  goto pppd_end_4;

	/* programation de la reception de l'evenement data du modem  : intr handler thread creation */
	if (init_device (ppp_desc[unit].ttyfd) == 0) {
	  ppp_errno = -1;
	  goto pppd_end_4;
	}

	/*
	 * Start opening the connection and wait for
	 * incoming events (reply, timeout, etc.).
	 */
	PPPTraces ((NET_LOG_NOTICE, "pppd.main.pppd_main : Connect: %s <--> %s\n", ppp_desc[unit].ifname, ppp_desc[unit].options.devnam));
	ppp_desc[unit].stime = MhwTime((long *) NET_NULL);
	lcp_lowerup(0);
	lcp_open(0);		/* Start protocol */
	/**/
	for (ppp_desc[unit].phase = PHASE_ESTABLISH; ((ppp_desc[unit].phase != PHASE_DEAD)  && (!ppp_desc[unit].hungup)); ) {
/* 	  if ((sem_ppp_open != -1) && (ppp_desc[unit].phase == PHASE_TERMINATE)) { */
/* 		ppp_errno = -1; */
/* 		net_sem_post (sem_ppp_open); */
/* 		PPPTraces ((1, "pppd.main : wake up user thread => sem id= 0x%08x", sem_ppp_open)); */
/* 		break; */
/* 	  } */
	  net_mutex_unlock(sem_ppp_lock);
	  wait_input(timeleft(&timo));
#ifdef NET_DEBUG
	  PPPTraces ((1, "pppd.main.pppd_main : waiting (%d) - phase : %s \n", timo.tv_sec + 1, msg_phase[ppp_desc[unit].phase]));
#endif
	  calltimeout();
	  error = get_input(unit);
	  net_mutex_lock(sem_ppp_lock);
	  if (error < 0) {
		if ((error == NET_ETIMEDOUT) || (error == NET_EWOULDBLOCK))
		  continue;
		if (ppp_desc[unit].phase == PHASE_ESTABLISH) {
		  PPPTraces ((1, "pppd.main.pppd_main : get_input error\n"));
		  break;
		}
	  }

	  if (ppp_desc[unit].kill_link) {
		lcp_close (0, "User request");
		ppp_desc[unit].kill_link = 0;
	  }
	  if (ppp_desc[unit].open_ccp_flag) {
		if (ppp_desc[unit].phase == PHASE_NETWORK) {
		  ccp_fsm[0].flags = OPT_RESTART; /* clears OPT_SILENT */
		  (*ccp_protent.open)(0);
		}
		ppp_desc[unit].open_ccp_flag = 0;
	  }
	  PPPTraces ((1, "pppd.main.pppd_main : <ppp state machine => %s >\n", msg_phase[ppp_desc[unit].phase]));
	}

	/*
	 * Restore any system state we modified before exiting :
	 * mark the interface down, delete default route and/or proxy arp entry.
	 */

#ifdef MHW_PPP_LOOP
	if (ppp_desc[unit].demand)
	  restore_loop();
#endif

	if (ppp_desc[unit].locked) {
	  unlock();
	  ppp_desc[unit].locked = 0;
	}

	sys_cleanup();

	if (ppp_desc[unit].options.holdoff > 0 && ppp_desc[unit].need_holdoff) {
	  ppp_desc[unit].phase = PHASE_HOLDOFF;
	  TIMEOUT(holdoff_end, NET_NULL, ppp_desc[unit].options.holdoff);
	  do {
#ifdef NET_DEBUG
		timo.tv_sec  = 2;
		timo.tv_usec = 0;
#else
		timo.tv_sec = ppp_desc[unit].options.holdoff;
		timo.tv_usec = 0;
#endif
		net_mutex_unlock(sem_ppp_lock);
		wait_time(timeleft(&timo));
		net_mutex_lock(sem_ppp_lock);
		calltimeout();
		if (ppp_desc[unit].kill_link) {
		  if (!ppp_desc[unit].persist)
			sys_cleanup();
		  ppp_desc[unit].kill_link = 0;
		  ppp_desc[unit].phase = PHASE_DORMANT; /* allow signal to end holdoff */
		}
	  } while (ppp_desc[unit].phase == PHASE_HOLDOFF);
	}

	break; /**/
  }

 pppd_end_4:
  if (ppp_desc[unit].ttyfd > 0) disestablish_ppp (ppp_desc[unit].ttyfd);
  if (dev_disconnect (ppp_desc[unit].ttyfd) < 0) {
	PPPTraces ((NET_LOG_WARNING, "pppd.main.pppd_main : disconnect method failed"));
  } else {
	PPPTraces ((NET_LOG_INFO, "pppd.main.pppd_main : physical link disconnected.\n"));
  }

 pppd_end_3:
  if (ppp_desc[unit].ttyfd > 0) {
	mhw_close (ppp_desc[unit].ttyfd);
	ppp_desc[unit].ttyfd = -1;
  }
 pppd_end_2:
  sys_close ();

 pppd_end_1:
  /*ppp_errno = -1;*/ /* Keep the value because it contains the pattern index */
  if (sem_ppp_open != -1) {
	PPPTraces ((1, "pppd.main : wake up user thread (pppd_end_1) => sem id= 0x%08x", sem_ppp_open));
	net_sem_post (sem_ppp_open);
  }
  PPPTraces ((NET_LOG_INFO, "pppd.main.pppd_main : pppd daemon finished\n"));
  if (sem_ppp_close != -1) {
	PPPTraces ((NET_LOG_INFO, "pppd.main.pppd_main : wakeup the closePPP caller\n"));
	net_sem_post (sem_ppp_close); /* the connection is closed */
  }
  net_mutex_unlock(sem_ppp_lock);

  MhwTraces (1, "pppd.main : E N D\n");
/*   error = 0; */
/*   net_thread_exit(&error); */
  CPU_USE_ADD_TICKS();
  return 0;
}

/*
 * holdoff_end - called via a timeout when the holdoff period ends.
 */
static void holdoff_end(void *arg) {
  ppp_desc[(int)arg].phase = PHASE_DORMANT;
}

/*
 * get_input - called when incoming data is available.
 */
static int get_input (int unit) {
  int len, i;
  unsigned char *p;
  unsigned short protocol;
  struct protent *protp;

/*    PPPTraces ((NET_LOG_INFO, "pppd.main.get_input\n")); */
  p = ppp_desc[unit].inpacket_buf;	/* point to beginning of packet buffer */

  len = read_packet(ppp_desc[unit].inpacket_buf, 0/*IO_NDELAY*/);
  if (len < 0) {
/*  	MhwTraces (NET_LOG_NOTICE, "pppd.main.get_input : read_packet call error or timedout => %d\n", len); */
	return len;
  }
  if (len == 0) {
/*  	ppp_desc[unit].etime = MhwTime((long *) NET_NULL); */
/*  	ppp_desc[unit].minutes = (ppp_desc[unit].etime-ppp_desc[unit].stime)/60; */
/*  	MhwTraces (NET_LOG_NOTICE, "pppd.main.get_input : Modem hangup, connected for %d minutes\n", (ppp_desc[unit].minutes >1) ? ppp_desc[unit].minutes : 1); */
	ppp_desc[unit].hungup = 1;
	lcp_lowerdown (0);	/* serial link is no longer available */
	link_terminated (0);
	return 0;
  }

  if (ppp_desc[unit].options.debug /*&& (debugflags & DBG_INPACKET)*/)
	log_packet (p, len, "rcvd ", NET_LOG_DEBUG);

  if (len < PPP_HDRLEN) {
	MAINDEBUG((NET_LOG_INFO, "io(): Received short packet."));
	return 1; /**/
  }

  p += 2;				/* Skip address and control */
  GETSHORT(protocol, p);
  len -= PPP_HDRLEN;

  /*
   * Toss all non-LCP packets unless LCP is OPEN.
   */
  if (protocol != PPP_LCP && lcp_fsm[0].state != OPENED) {
	MAINDEBUG((NET_LOG_INFO,
			   "get_input: Received non-LCP packet when LCP not open.(%x)", protocol));
/*    	return; */
  }

  /*
   * Until we get past the authentication phase, toss all packets
   * except LCP, LQR and authentication packets.
   */
  if (ppp_desc[unit].phase <= PHASE_AUTHENTICATE
	  && !(protocol == PPP_LCP || protocol == PPP_LQR
		   || protocol == PPP_PAP || protocol == PPP_CHAP)) {
	MAINDEBUG((NET_LOG_INFO, "get_input: discarding proto 0x%x in phase %d",
			   protocol, ppp_desc[unit].phase));
	return 1; /**/
  }

  /*
   * Upcall the proper protocol input routine.
   */
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i) {
	if (protp->protocol == protocol && protp->enabled_flag) {
	  (*protp->input)(0, p, len);
	  return 1;
	}
	if (protocol == (protp->protocol & ~0x8000) && protp->enabled_flag
	    && protp->datainput != NET_NULL) {
	  (*protp->datainput)(0, p, len);
	  return 1;
	}
  }

  if (ppp_desc[unit].options.debug)
	MhwTraces (NET_LOG_WARNING, "pppd.main.get_input :Unsupported protocol (0x%x) received", protocol);
  lcp_sprotrej(0, p - PPP_HDRLEN, len + PPP_HDRLEN);
  return 1;
}

/*
 * cleanup - restore anything which needs to be restored before we exit
 */
void cleanup(int unit) {
  PPPTraces ((NET_LOG_INFO, "pppd.main.cleanup\n"));
  if (ppp_down && !ppp_connecting) {
	PPPTraces ((NET_LOG_INFO, "\tpppd.main.cleanup : pppd is down => nothing to do ...\n"));
	return;
  }
  ppp_connecting = 0;
  ppp_down = 1;
  sys_cleanup();

  if (ppp_desc[unit].ttyfd >= 0) {
	PPPTraces ((1, "pppd.main.cleanup : disestablish_ppp call\n"));
	disestablish_ppp(ppp_desc[unit].ttyfd); 
	/* if modem : drop dtr to hang up*/
	PPPTraces ((1, "pppd.main.cleanup : mhw_close call\n"));
	mhw_close(ppp_desc[unit].ttyfd);
	ppp_desc[unit].ttyfd = -1;
  }

  if (ppp_desc[unit].locked)
	unlock();
}

void*   net_notify_thread (void *arg);
/**
 * signal notification : see port/os_dep.h
 *
 */
void*   net_notify_thread (void *arg) {
  int unit = 0; /* temporaire !!!!*/
  int sig = *((int*)arg);

  MhwTraces (1, "### >>> net_notify thread ID = 0x%x <<< ###\n", net_thread_id ());
  CPU_USE_GET_TICKS();
  net_mutex_lock(sem_ppp_lock);
  PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify_thread START <signal = %d>\n", sig));
  switch (sig) {
  case NET_DISCONNECTED :
	PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify_thread: NET_DISCONNECTED\n"));
	hup(unit);
	break;
  case NET_TERMINATED :
	PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify_thread: NET_TERMINATED\n"));
	term(unit);
	break;
  default:
	PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify_thread: Bad signal\n"));
	break;
  }
  net_mutex_unlock(sem_ppp_lock);
  if (upper_layer_notify) upper_layer_notify(sig);
  PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify_thread END\n"));
  CPU_USE_ADD_TICKS();
  return NET_NULL;
}

static int net_notify_args; /* proteger par "sem_ppp_lock" */
void net_notify (int sig) {
  unsigned long th;
  net_notify_args = sig;

  PPPTraces ((NET_LOG_INFO, "pppd.main.net_notify : net_notify_thread creation <signal = %d\n", net_notify_args));
  th = net_thread_create("net_notify", 0, net_notify_thread, &net_notify_args);
  if (th == 0) /**/
	net_notify_thread (&net_notify_args);
}

/*
 * hup - Catch NET_DISCONNECTED signal.
 *
 * Indicates that the physical layer has been disconnected.
 * We don't rely on this indication; if the user has sent this
 * signal, we just take the link down.
 */
static void hup(int unit) {
  PPPTraces ((NET_LOG_INFO, "pppd.main.hup : Hangup (NET_DISCONNECTED)\n"));
  ppp_desc[unit].hungup = 1;
}

/*
 * term - Catch NET_TERMINATED signal (^C) !!!???.
 *
 * Indicates that we should initiate a graceful disconnect and exit.
 */
static void term(int unit) {
  PPPTraces ((NET_LOG_INFO, "pppd.main.term : Terminating ...\n"));
  if (ppp_down && !ppp_connecting) {
	PPPTraces ((NET_LOG_INFO, "\tpppd.main.term : pppd is down => nothing to do ...\n"));
	return;
  }
  ppp_desc[unit].persist = 0;		/* don't try to restart */
  ppp_desc[unit].kill_link = 1;

  /* temporairement on sort pas clean :-))) */
  /* ça va être fait plus tard */
  if (!ppp_down || ppp_connecting) {
	PPPTraces ((NET_LOG_INFO, "pppd.main.term : lcp_close call\n"));
	lcp_close(0, "User request");
	ppp_down = 1;
	ppp_connecting = 0;
  }
}

/*
 * flags : 
 * 0 : desactive les traces
 * 1 : active les traces.
 */
void debugPPP (int unit, int flags) {
  PPPTraces ((NET_LOG_INFO, "pppd.main.debugPPP\n"));
  ppp_desc[unit].options.debug = flags;
}

/*
 * open_ccp
 *
 * Try to (re)negotiate compression.
 */
void openCCP(int unit) {
  PPPTraces ((NET_LOG_INFO, "pppd.main.openCCP\n"));
  ppp_desc[unit].open_ccp_flag = 1;
}
