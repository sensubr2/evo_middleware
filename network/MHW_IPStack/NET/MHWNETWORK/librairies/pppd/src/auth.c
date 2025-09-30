/*
 * auth.c - PPP authentication and phase control.
 *
 * Copyright (c) 1993 The Australian National University.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms are permitted
 * provided that the above copyright notice and this paragraph are
 * duplicated in all such forms and that any documentation,
 * advertising materials, and other materials related to such
 * distribution and use acknowledge that the software was developed
 * by the Australian National University.  The name of the University
 * may not be used to endorse or promote products derived from this
 * software without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED ``AS IS'' AND WITHOUT ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
 * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE.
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
/*  static char rcsid[] = "$FreeBSD: src/usr.sbin/pppd/auth.c,v 1.24.2.2 2002/03/12 08:55:22 maxim Exp $"; */
/*  #endif */

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>
#include <port/MhwNetMemory.h>
#include <util/util.h>
#include <port/os_dep.h>

#include <mhwsys/socket.h>
#include <mhwcore/netinet/in.h>
#include <mhwcore/net/if_dl.h>

#include <util/net/MhwInet.h>

#ifdef USE_PAM
#include <security/pam_appl.h>
#endif

#ifdef HAS_SHADOW
#include <shadow.h>
#ifndef PW_PPP
#define PW_PPP PW_LOGIN
#endif
#endif

#include "pppd/pppd.h"
#include "pppd/fsm.h"
#include "pppd/lcp.h"
#include "pppd/ipcp.h"
#include "pppd/upap.h"
#include "pppd/chap.h"
#ifdef CBCP_SUPPORT
#include "pppd/cbcp.h"
#endif
#include "pppd/pathnames.h"


/* temporaire */
extern char * ppp_pap_secrets;
extern char * ppp_chap_secrets;

/* Used for storing a sequence of words.  Usually malloced. */
struct wordlist {
  struct wordlist	*next;
  char		word[1];
};

/* Bits in scan_authfile return value */
#define NONWILD_SERVER	1
#define NONWILD_CLIENT	2

#define ISWILD(word)	(word[0] == '*' && word[1] == 0)

/* The name by which the peer authenticated itself to us. */
char peer_authname[MAXNAMELEN];

/* Records which authentication operations haven't completed yet. */
static int auth_pending[NUM_PPP];

/* Set if we have successfully called plogin() */
static int logged_in;

/* Set if not wild or blank */
static int non_wildclient;

/* Set if we have run the /etc/ppp/auth-up script. */
static int did_authup;

/* List of addresses which the peer may use. */
static struct wordlist *addresses[NUM_PPP];

/* Number of network protocols which we have opened. */
static int num_np_open;

/* Number of network protocols which have come up. */
static int num_np_up;

/* Set if we got the contents of passwd[] from the pap-secrets file. */
static int passwd_from_file;

/* Bits in auth_pending[] */
#define PAP_WITHPEER	1
#define PAP_PEER	2
#define CHAP_WITHPEER	4
#define CHAP_PEER	8

/* Prototypes for procedures local to this file. */

static void network_phase (int);
static void check_idle (void *);
static void connect_time_expired (void *);
static int  plogin (char *, char *, char **, int *);
static void plogout (void);
static int  null_login (int);
static int  get_pap_passwd (int, char *);
static int  have_pap_secret (int unit);
static int  have_chap_secret (int, char *, char *, unsigned int);
static int  ip_addr_check (unsigned int, struct wordlist *);
#ifndef NO_AUTH_FILES
static int  scan_authfile (int, struct file *, char *, char *, unsigned int, char *,
							   struct wordlist **, char *);
#else
static int  scan_authfile (int, char *, char *, char *, unsigned int, char *,
							   struct wordlist **, char *);
#endif
static void free_wordlist (struct wordlist *);
static void auth_set_ip_addr (int);
static void auth_script (char *);
static void set_allowed_addrs (int, struct wordlist *);

/*
 * An Open on LCP has requested a change from Dead to Establish phase.
 * Do what's necessary to bring the physical layer up.
 */
void link_required(int unit) {
}

/*
 * LCP has terminated the link; go to the Dead phase and take the
 * physical layer down.
 */
void link_terminated(int unit) {
/*    extern	long	etime, stime; */
/*    extern	int	minutes; */

  if (ppp_desc[unit].phase == PHASE_DEAD)
	return;
  if (logged_in)
	plogout();
  ppp_desc[unit].phase = PHASE_DEAD;
  ppp_desc[unit].etime = MhwTime((long *) NET_NULL);
  ppp_desc[unit].minutes = (ppp_desc[unit].etime-ppp_desc[unit].stime)/60;
  MhwTraces(NET_LOG_INFO, "pppd : Connection terminated, connected for %d minutes\n", ppp_desc[unit].minutes > 1 ? ppp_desc[unit].minutes : 1);
}

/*
 * LCP has gone down; it will either die or try to re-establish.
 */
void link_down(int unit) {
  int i;
  struct protent *protp;

  if (did_authup) {
	auth_script(_PATH_AUTHDOWN);
	did_authup = 0;
  }
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i) {
	if (!protp->enabled_flag)
	  continue;
	if (protp->protocol != PPP_LCP && protp->lowerdown != NET_NULL)
	  (*protp->lowerdown)(unit);
	if (protp->protocol < 0xC000 && protp->close != NET_NULL)
	  (*protp->close)(unit, "LCP down");
  }
  num_np_open = 0;
  num_np_up = 0;
  if (ppp_desc[unit].phase != PHASE_DEAD)
	ppp_desc[unit].phase = PHASE_TERMINATE;
}

/*
 * The link is established.
 * Proceed to the Dead, Authenticate or Network phase as appropriate.
 */
void link_established(int unit) {
  int auth;
  lcp_options *wo = &lcp_wantoptions[unit];
  lcp_options *go = &lcp_gotoptions[unit];
  lcp_options *ho = &lcp_hisoptions[unit];
  int i;
  struct protent *protp;

  /*
   * Tell higher-level protocols that LCP is up.
   */
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i)
	if (protp->protocol != PPP_LCP && protp->enabled_flag
	    && protp->lowerup != NET_NULL)
	  (*protp->lowerup)(unit);

  if (ppp_desc[unit].options.auth_required && !(go->neg_chap || go->neg_upap)) {
	/*
	 * We wanted the peer to authenticate itself, and it refused:
	 * treat it as though it authenticated with PAP using a username
	 * of "" and a password of "".  If that's not OK, boot it out.
	 */
	if (!wo->neg_upap || !null_login(unit)) {
	  MhwTraces (1, "pppd : peer refused to authenticate");
	  lcp_close(unit, "peer refused to authenticate");
	  return;
	}
  }

  ppp_desc[unit].phase = PHASE_AUTHENTICATE;
  auth = 0;

/*    if (go->neg_chap) { */
/*  	ChapAuthPeer(unit, ppp_desc[unit].options.our_name, go->chap_mdtype); */
/*  	ChapAuthPeer(unit, "g2cnx", go->chap_mdtype); */
/*  	auth |= CHAP_PEER; */
/*    } else if (go->neg_upap) { */
/*  	upap_authpeer(unit); */
/*  	auth |= PAP_PEER; */
/*    } */
  if (ho->neg_chap) {
	ChapAuthWithPeer(unit, ppp_desc[unit].user, ho->chap_mdtype);
	auth |= CHAP_WITHPEER;
  } else if (ho->neg_upap) {
	if (ppp_desc[unit].options.passwd[0] == 0) {
	  passwd_from_file = 1;
	  if (!get_pap_passwd(unit, ppp_desc[unit].options.passwd))
		MhwTraces (1, "No secret found for PAP login");
	}
	upap_authwithpeer(unit, ppp_desc[unit].user, ppp_desc[unit].options.passwd);
	auth |= PAP_WITHPEER;
  }
  auth_pending[unit] = auth;

  if (!auth)
	network_phase(unit);
}

/*
 * Proceed to the network phase.
 */
static void network_phase(int unit) {
  int i;
  struct protent *protp;
  lcp_options *go = &lcp_gotoptions[unit];

  /*
   * If the peer had to authenticate, run the auth-up script now.
   */
  if ((go->neg_chap || go->neg_upap) && !did_authup) {
	auth_script(_PATH_AUTHUP);
	did_authup = 1;
  }

#ifdef CBCP_SUPPORT
  /*
   * If we negotiated callback, do it now.
   */
  if (go->neg_cbcp) {
	phase = PHASE_CALLBACK;
	(*cbcp_protent.open)(unit);
	return;
  }
#endif

  ppp_desc[unit].phase = PHASE_NETWORK;
#if 0
  if (!ppp_desc[unit].demand)
	set_filters(&pass_filter, &active_filter);
#endif
  for (i = 0; (protp = protocols[i]) != NET_NULL; ++i)
	if (protp->protocol < 0xC000 && protp->enabled_flag
	    && protp->open != NET_NULL) {
	  (*protp->open)(unit);
	  if (protp->protocol != PPP_CCP)
		++num_np_open;
	}

  if (num_np_open == 0)
	/* nothing to do */
	lcp_close(0, "No network protocols running");
}

/*
 * The peer has failed to authenticate himself using `protocol'.
 */
void auth_peer_fail(int unit, int protocol) {
  /*
   * Authentication failure: take the link down
   */
  lcp_close(unit, "Authentication failed");
}

/*
 * The peer has been successfully authenticated using `protocol'.
 */
void auth_peer_success(int unit, int protocol, char *name, int namelen) {
  int bit;

  switch (protocol) {
  case PPP_CHAP:
	bit = CHAP_PEER;
	break;
  case PPP_PAP:
	bit = PAP_PEER;
	break;
  default:
	MhwTraces (1, "auth_peer_success: unknown protocol %x",
	       protocol);
	return;
  }

  /*
   * Save the authenticated name of the peer for later.
   */
  if (namelen > sizeof(peer_authname) - 1)
	namelen = sizeof(peer_authname) - 1;
  BCOPY(name, peer_authname, namelen);
  peer_authname[namelen] = 0;

  /*
   * If we have overridden addresses based on auth info
   * then set that information now before continuing.
   */
  auth_set_ip_addr(unit);

/*    script_setenv("PEERNAME", peer_authname); */

  /*
   * If there is no more authentication still to be done,
   * proceed to the network (or callback) phase.
   */
  if ((auth_pending[unit] &= ~bit) == 0)
	network_phase(unit);
}

/*
 * We have failed to authenticate ourselves to the peer using `protocol'.
 */
void auth_withpeer_fail(int unit, int protocol) {
  if (passwd_from_file)
	BZERO(ppp_desc[unit].options.passwd, MAXSECRETLEN);
  /*
   * We've failed to authenticate ourselves to our peer.
   * He'll probably take the link down, and there's not much
   * we can do except wait for that.
   */
}

/*
 * We have successfully authenticated ourselves with the peer using `protocol'.
 */
void auth_withpeer_success(int unit, int protocol) {
  int bit;

  switch (protocol) {
  case PPP_CHAP:
	bit = CHAP_WITHPEER;
	break;
  case PPP_PAP:
	if (passwd_from_file)
	  BZERO(ppp_desc[unit].options.passwd, MAXSECRETLEN);
	bit = PAP_WITHPEER;
	break;
  default:
	MhwTraces (1, "auth_peer_success: unknown protocol %x", protocol);
	bit = 0;
  }

  /*
   * If we have overridden addresses based on auth info
   * then set that information now before continuing.
   */
  auth_set_ip_addr(unit);

  /*
   * If there is no more authentication still being done,
   * proceed to the network (or callback) phase.
   */
  if ((auth_pending[unit] &= ~bit) == 0)
	network_phase(unit);
}


/*
 * np_up - a network protocol has come up.
 */
void np_up(int unit, int proto) {
  if (num_np_up == 0) {
	/*
	 * At this point we consider that the link has come up successfully.
	 */
	ppp_desc[unit].need_holdoff = 0;

	if (ppp_desc[unit].options.idle_time_limit > 0)
	  TIMEOUT(check_idle, (void*)unit, ppp_desc[unit].options.idle_time_limit);

	/*
	 * Set a timeout to close the connection once the maximum
	 * connect time has expired.
	 */
	if (ppp_desc[unit].options.maxconnect > 0)
	  TIMEOUT(connect_time_expired, (void*)unit, ppp_desc[unit].options.maxconnect);

	/*
	 * Detach now, if the updetach option was given.
	 */
/*  	if (nodetach == -1) */
/*  	  detach(); */
  }
  ++num_np_up;
}

/*
 * np_down - a network protocol has gone down.
 */
void
np_down(unit, proto)
	 int unit, proto;
{
  if (--num_np_up == 0 && ppp_desc[unit].options.idle_time_limit > 0) {
	UNTIMEOUT(check_idle, NET_NULL);
  }
}

/*
 * np_finished - a network protocol has finished using the link.
 */
void
np_finished(unit, proto)
	 int unit, proto;
{
  if (--num_np_open <= 0) {
	/* no further use for the link: shut up shop. */
	lcp_close(0, "No network protocols running");
  }
}

/*
 * check_idle - check whether the link has been idle for long
 * enough that we can shut it down.
 */
static void check_idle(void *arg) {
  struct ppp_idle idle;
  long itime;
  int unit = (int)arg;

  if (!get_idle_time(0, &idle))
	return;
  itime = MIN(idle.xmit_idle, idle.recv_idle);
  if (itime >= ppp_desc[unit].options.idle_time_limit) {
	/* link is idle: shut it down. */
	MhwTraces (1, "Terminating connection due to lack of activity.");
	lcp_close(0, "Link inactive");
  } else {
	TIMEOUT(check_idle, (void*)unit, ppp_desc[unit].options.idle_time_limit - itime);
  }
}

/*
 * connect_time_expired - log a message and close the connection.
 */
static void connect_time_expired(void *arg) {
  MhwTraces (1, "Connect time expired");
  lcp_close((int)arg, "Connect time expired");	/* Close connection */
}

/*
 * auth_check_options - called to check authentication options.
 */
void auth_check_options (int unit) {
  lcp_options *wo = &lcp_wantoptions[0];
  int can_auth;
  ipcp_options *ipwo = &ipcp_wantoptions[0];
  unsigned int remote;

  /* Default our_name to hostname, and user to our_name */
  if (ppp_desc[unit].options.our_name[0] == 0 || ppp_desc[unit].options.usehostname)
	net_strcpy(ppp_desc[unit].options.our_name, ppp_desc[unit].hostname);
  if (ppp_desc[unit].user[0] == 0)
	net_strcpy(ppp_desc[unit].user, ppp_desc[unit].options.our_name);

  /* If authentication is required, ask peer for CHAP or PAP. */
  if (ppp_desc[unit].options.auth_required && !wo->neg_chap && !wo->neg_upap) {
	wo->neg_chap = 1;
	wo->neg_upap = 1;
  }

  /*
   * Check whether we have appropriate secrets to use
   * to authenticate the peer.
   */
  can_auth = wo->neg_upap && (ppp_desc[unit].options.uselogin || have_pap_secret(unit));
  if (!can_auth && wo->neg_chap) {
	remote = ipwo->accept_remote? 0: ipwo->hisaddr;
	can_auth = have_chap_secret(unit, ppp_desc[unit].options.remote_name, ppp_desc[unit].options.our_name, remote);
  }

  if (ppp_desc[unit].options.auth_required && !can_auth) {
	option_error("peer authentication required but no suitable secret(s) found\n");
	if (ppp_desc[unit].options.remote_name[0] == 0)
	  option_error("for authenticating any peer to us (%s)\n", ppp_desc[unit].options.our_name);
	else
	  option_error("for authenticating peer %s to us (%s)\n",
				   ppp_desc[unit].options.remote_name, ppp_desc[unit].options.our_name);
	mhw_exit(1);
  }

  /*
   * Check whether the user tried to override certain values
   * set by root.
   */
  if (!ppp_desc[unit].options.auth_required && ppp_desc[unit].options.auth_req_info.priv > 0) {
	if (!ppp_desc[unit].options.default_device && ppp_desc[unit].options.devnam_info.priv == 0) {
	  option_error("can't override device name when noauth option used");
	  mhw_exit(1);
	}
	if ((ppp_desc[unit].options.connector != NET_NULL && ppp_desc[unit].options.connector_info.priv == 0)
	    || (ppp_desc[unit].options.disconnector != NET_NULL && ppp_desc[unit].options.disconnector_info.priv == 0)
	    || (ppp_desc[unit].options.welcomer != NET_NULL && ppp_desc[unit].options.welcomer_info.priv == 0)) {
	  option_error("can't override connect, disconnect or welcome");
	  option_error("option values when noauth option used");
	  mhw_exit(1);
	}
  }
}

/*
 * auth_reset - called when LCP is starting negotiations to recheck
 * authentication options, i.e. whether we have appropriate secrets
 * to use for authenticating ourselves and/or the peer.
 */
void auth_reset(int unit) {
  lcp_options *go = &lcp_gotoptions[unit];
  lcp_options *ao = &lcp_allowoptions[0];
  ipcp_options *ipwo = &ipcp_wantoptions[0];
  unsigned int remote;
#ifndef NO_AUTHENTICATION
  ao->neg_upap = !ppp_desc[unit].options.refuse_pap && (ppp_desc[unit].options.passwd[0] != 0 || get_pap_passwd(unit, NET_NULL));
  ao->neg_chap = !ppp_desc[unit].options.refuse_chap
	&& have_chap_secret(unit, ppp_desc[unit].user, ppp_desc[unit].options.remote_name, (unsigned int)0);

  if (go->neg_upap && !ppp_desc[unit].options.uselogin && !have_pap_secret(unit))
	go->neg_upap = 0;

  if (go->neg_chap) {
	remote = ipwo->accept_remote? 0: ipwo->hisaddr;
	if (!have_chap_secret(unit, ppp_desc[unit].options.remote_name, ppp_desc[unit].options.our_name, remote))
	  go->neg_chap = 0;
  }

#else
  go->neg_upap = 0;
  go->neg_chap = 0;
#endif
}


/*
 * check_passwd - Check the user name and passwd against the PAP secrets
 * file.  If requested, also check against the system password database,
 * and login the user if OK.
 *
 * returns:
 *	UPAP_AUTHNAK: Authentication failed.
 *	UPAP_AUTHACK: Authentication succeeded.
 * In either case, msg points to an appropriate message.
 */
int check_passwd(
	 int unit,
	 char *auser,
	 int userlen,
	 char *apasswd,
	 int passwdlen,
	 char **msg,
	 int *msglen
) {
  int ret;
  char *filename;
#ifndef NO_AUTH_FILES
  struct file *f;
#else
  char * f;
#endif
  struct wordlist *addrs;
  unsigned int remote;
  ipcp_options *ipwo = &ipcp_wantoptions[unit];
  char passwd[256], user[256];
  char secret[MAXWORDLEN];
  static int attempts = 0;
  int len;

  /*
   * Make copies of apasswd and auser, then null-terminate them.
   */
  len = MIN(passwdlen, sizeof(passwd) - 1);
  BCOPY(apasswd, passwd, len);
  passwd[len] = '\0';
  len = MIN(userlen, sizeof(user) - 1);
  BCOPY(auser, user, len);
  user[len] = '\0';
  *msg = (char *) 0;

  /*
   * Open the file of pap secrets and scan for a suitable secret
   * for authenticating this user.
   */
#ifndef NO_AUTH_FILES
  filename = _PATH_UPAPFILE;
#else
  filename = 0;
#endif
  addrs = NET_NULL;
  ret = UPAP_AUTHACK;
#ifndef NO_AUTH_FILES
  f = open_file(filename, "r");
#else
  {
	int flen = net_strlen (ppp_pap_secrets);
	if (ppp_pap_secrets[flen - 1] == '\n') {
	  ppp_pap_secrets[flen - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_pap_secrets terminated with \\n => [ppp_pap_secrets]", ppp_pap_secrets);
	}
	f = ppp_pap_secrets;
  }
#endif
  if (f == NET_NULL) {
	MhwTraces (1, "Can't open PAP password file %s: %m", filename);
	ret = UPAP_AUTHNAK;
  } else {
#ifndef NO_AUTH_FILES
	check_access(f, filename);
#endif
	remote = ipwo->accept_remote ? 0 : ipwo->hisaddr;
	if (scan_authfile(unit, f, user, ppp_desc[unit].options.our_name, remote,
					  secret, &addrs, filename) < 0) {
	  MhwTraces (1, "WARN : no PAP secret found for %s", user);
	} else {
	  if (secret[0] != 0) {
		/* password given in pap-secrets - must match */
		if ((ppp_desc[unit].options.cryptpap || net_strcmp(ppp_desc[unit].options.passwd, secret) != 0)
		    && net_strcmp(net_crypt(ppp_desc[unit].options.passwd, secret), secret) != 0) {
		  ret = UPAP_AUTHNAK;
		  MhwTraces (1, "WARN :PAP authentication failure for %s", user);
		}
	  }
	}
#ifndef NO_AUTH_FILES
	close_file(f);
#endif
  }

  if (ppp_desc[unit].options.uselogin && ret == UPAP_AUTHACK) {
	ret = plogin(user, passwd, msg, msglen);
	if (ret == UPAP_AUTHNAK) {
	  MhwTraces (1, "PAP login failure for %s", user);
	}
  }

  if (ret == UPAP_AUTHNAK) {
	if (*msg == (char *) 0)
	  *msg = "Login incorrect";
	*msglen = net_strlen(*msg);
	/*
	 * Frustrate passwd stealer programs.
	 * Allow 10 tries, but start backing off after 3 (stolen from login).
	 * On 10'th, drop the connection.
	 */
	if (attempts++ >= 10) {
	  MhwTraces (1, "%d LOGIN FAILURES ON %s, %s",
			 attempts, ppp_desc[unit].options.devnam, user);
	  cleanup(unit);
	}
	if (attempts > 3)
	  MhwNetSleep ((unsigned int) (attempts - 3) * 5);
	if (addrs != NET_NULL)
	  free_wordlist(addrs);

  } else {
	attempts = 0;			/* Reset count */
	if (*msg == (char *) 0)
	  *msg = "Login ok";
	*msglen = net_strlen(*msg);
	set_allowed_addrs(unit, addrs);
  }

  BZERO(passwd, sizeof(passwd));
  BZERO(secret, sizeof(secret));

  return ret;
}

/*
 * Check if an "entry" is in the file "fname" - used by ppplogin.
 * Taken from libexec/ftpd/ftpd.c
 * Returns: 0 if not found, 1 if found, 2 if file can't be opened for reading.
 */
/*  static int checkfile(char *fname, char *name) { */
/*    struct file *fd; */
/*    int found = 0; */
/*    char *p, line[100]; */

/*    if ((fd = open_file(fname, "r")) != NET_NULL) { */
/*  	while (fgets(line, sizeof(line), fd) != NET_NULL) */
/*  	  if ((p = strchr(line, '\n')) != NET_NULL) { */
/*  		*p = '\0'; */
/*  		if (line[0] == '#') */
/*  		  continue; */
/*  		if (net_strcmp(line, name) == 0) { */
/*  		  found = 1; */
/*  		  break; */
/*  		} */
/*  	  } */
/*  	(void) close_file(fd); */
/*    } else { */
/*  	return(2); */
/*    } */
/*    return (found); */
/*  } */

/*
 * This function is needed for PAM.
 */

#ifdef USE_PAM
static char *PAM_username = "";
static char *PAM_password = "";

#ifdef PAM_ESTABLISH_CRED       /* new PAM defines :(^ */
#define MY_PAM_STRERROR(err_code)  (char *) pam_strerror(pamh,err_code)
#else
#define MY_PAM_STRERROR(err_code)  (char *) pam_strerror(err_code)
#endif

static int pam_conv (int num_msg,
                     const struct pam_message **msg,
                     struct pam_response **resp,
                     void *appdata_ptr)
{
  int count = 0, replies = 0;
  struct pam_response *reply = NET_NULL;
  int size = 0;

  for (count = 0; count < num_msg; count++) {
	  size += sizeof (struct pam_response);
	  reply = NetRealloc (reply, size); /* ANSI: is malloc() if reply==NET_NULL */
	  if (!reply)
	    return PAM_CONV_ERR;

	  switch (msg[count]->msg_style) {
		case PAM_PROMPT_ECHO_ON:
		  reply[replies].resp_retcode = PAM_SUCCESS;
		  reply[replies++].resp = net_strdup(PAM_username); /* never NET_NULL */
		  break;

		case PAM_PROMPT_ECHO_OFF:
		  reply[replies].resp_retcode = PAM_SUCCESS;
		  reply[replies++].resp = net_strdup(PAM_password); /* never NET_NULL */
		  break;

		case PAM_TEXT_INFO:
		  reply[replies].resp_retcode = PAM_SUCCESS;
		  reply[replies++].resp = NET_NULL;
		  break;

		case PAM_ERROR_MSG:
		default:
		  NetFree (reply);
		  reply = NET_NULL;
		  return PAM_CONV_ERR;
		}
	}

  if (resp) {
	*resp = reply;
  } else {
	NetFree (reply);
	reply = NET_NULL;
  }
  return PAM_SUCCESS;
}
#endif

/*
 * plogin - Check the user name and password against the system
 * password database, and login the user if OK.
 *
 * returns:
 *	UPAP_AUTHNAK: Login failed.
 *	UPAP_AUTHACK: Login succeeded.
 * In either case, msg points to an appropriate message.
 *
 * UPAP_AUTHACK should only be returned *after* wtmp and utmp are updated.
 */

static int plogin(char *user, char *passwd, char **msg, int *msglen) {

#ifdef USE_PAM

  struct pam_conv pam_conversation;
  pam_handle_t *pamh;
  int pam_error;
  /*
   * Fill the pam_conversion structure
   */
  net_memset (&pam_conversation, '\0', sizeof (struct pam_conv));
  pam_conversation.conv = &pam_conv;

  pam_error = pam_start ("ppp", user, &pam_conversation, &pamh);

  if (pam_error != PAM_SUCCESS) {
	*msg = MY_PAM_STRERROR (pam_error);
	return UPAP_AUTHNAK;
  }
  /*
   * Define the fields for the credintial validation
   */
  (void) pam_set_item (pamh, PAM_TTY, devnam);
  PAM_username = user;
  PAM_password = passwd;
  /*
   * Validate the user
   */
  pam_error = pam_authenticate (pamh, PAM_SILENT);
  if (pam_error == PAM_SUCCESS) {
	pam_error = pam_acct_mgmt (pamh, PAM_SILENT);

	/* start a session for this user. Session closed when link ends. */
	if (pam_error == PAM_SUCCESS)
	  (void) pam_open_session (pamh, PAM_SILENT);
  }

  *msg = MY_PAM_STRERROR (pam_error);

  PAM_username =
    PAM_password = "";
  /*
   * Clean up the mess
   */
  (void) pam_end (pamh, pam_error);

  if (pam_error != PAM_SUCCESS)
	return UPAP_AUTHNAK;
  /*
   * Use the non-PAM methods directly
   */
#else /* #ifdef USE_PAM */

/*    struct passwd *pw; */
/*    struct utmp utmp; */
/*    struct net_timeval tp; */
/*    char *MhwSerialDev; */

#ifdef HAS_SHADOW
  struct spwd *spwd;
  struct spwd *getspnam();
#endif

/*    pw = getpwnam(user); */
/*    endpwent(); */
/*    if (pw == NET_NULL) { */
/*  	return (UPAP_AUTHNAK); */
/*    } */
  /*
   * Check that the user is not listed in /etc/ppp/ppp.deny
   * and that the user's shell is listed in /etc/ppp/ppp.shells
   * if /etc/ppp/ppp.shells exists.
   */

/*    if (checkfile(_PATH_PPPDENY, user) == 1) { */
/*  	MhwTraces(NET_LOG_WARNING, "upap user %s: login denied in %s", */
/*  		   user, _PATH_PPPDENY); */
/*  	return (UPAP_AUTHNAK); */
/*    } */

/*    if (checkfile(_PATH_PPPSHELLS, pw->pw_shell) == 0) { */
/*  	MhwTraces(NET_LOG_WARNING, "upap user %s: shell %s not in %s", */
/*  		   user, pw->pw_shell, _PATH_PPPSHELLS); */
/*  	return (UPAP_AUTHNAK); */
/*    } */

#ifdef HAS_SHADOW
  spwd = getspnam(user);
  endspent();
  if (spwd) {
	/* check the age of the password entry */
	long now = MhwTime(NET_NULL) / 86400L;

	if ((spwd->sp_expire > 0 && now >= spwd->sp_expire)
	    || ((spwd->sp_max >= 0 && spwd->sp_max < 10000)
			&& spwd->sp_lstchg >= 0
			&& now >= spwd->sp_lstchg + spwd->sp_max)) {
	  MhwTraces (1, "Password for %s has expired", user);
	  return (UPAP_AUTHNAK);
	}
	pw->pw_passwd = spwd->sp_pwdp;
  }
#endif

  /*
   * If no passwd, don't let them login.
   */
  if (passwd == NET_NULL || *passwd == '\0') /** l.e **/
	  return (UPAP_AUTHNAK);

/*    if (pw->pw_passwd == NET_NULL || *pw->pw_passwd == '\0' */
/*  	  || net_strcmp(crypt(passwd, pw->pw_passwd), pw->pw_passwd) != 0) */
/*  	return (UPAP_AUTHNAK); */

/*    if (pw->pw_expire) { */
/*  	(void)gettimeofday(&tp, (struct timezone *)NET_NULL); */
/*  	if (tp.tv_sec >= pw->pw_expire) { */
/*  	  MhwTraces(NET_LOG_INFO, "pap user %s account expired", user); */
/*  	  return (UPAP_AUTHNAK); */
/*  	} */
/*    } */

  /* These functions are not enabled for PAM. The reason for this is that */
  /* there is not necessarily a "passwd" entry for this user. That is     */
  /* real purpose of 'PAM' -- to virtualize the account data from the     */
  /* application. If you want to do the same thing, write the entry in    */
  /* the 'session' hook.                                                  */

  /* Log in wtmp and utmp using login() */

/*    tty = devnam; */
/*    if (net_strncmp(tty, _PATH_DEV, sizeof _PATH_DEV - 1) == 0) */
/*  	tty += 5; */

/*    if (logout(tty)) */		/* Already entered (by login?) */
/*  	logwtmp(tty, "", ""); */

#if defined(_PATH_LASTLOG)
  {
	struct lastlog ll;
	int fd;

	if ((fd = open(_PATH_LASTLOG, O_RDWR, 0)) >= 0) {
	  (void)lseek(fd, (net_off_t)(pw->pw_uid * sizeof(ll)), SEEK_SET);
	  net_memset((void *)&ll, 0, sizeof(ll));
	  (void)MhwTime(&ll.ll_time);
	  (void)strncpy(ll.ll_line, tty, sizeof(ll.ll_line));
	  (void)write(fd, (char *)&ll, sizeof(ll));
	  (void)close(fd);
	}
  }
#endif

/*    net_memset((void *)&utmp, 0, sizeof(utmp)); */
/*    (void)MhwTime(&utmp.ut_time); */
/*    (void)strncpy(utmp.ut_name, user, sizeof(utmp.ut_name)); */
/*    (void)strncpy(utmp.ut_host, ":PPP", sizeof(utmp.ut_host)); */
/*    (void)strncpy(utmp.ut_line, tty, sizeof(utmp.ut_line)); */
/*    login(&utmp); */		/* This logs us in wtmp too */

#endif /* #ifdef USE_PAM */

  MhwTraces (1, "user %s logged in", user);
  logged_in = NET_TRUE;

  return (UPAP_AUTHACK);
}

/*
 * plogout - Logout the user.
 */
static void
plogout()
{
#ifdef USE_PAM
  struct pam_conv pam_conversation;
  pam_handle_t *pamh;
  int pam_error;
  /*
   * Fill the pam_conversion structure. The PAM specification states that the
   * session must be able to be closed by a totally different handle from which
   * it was created. Hold the PAM group to their own specification!
   */
  net_memset (&pam_conversation, '\0', sizeof (struct pam_conv));
  pam_conversation.conv = &pam_conv;

  pam_error = pam_start ("ppp", user, &pam_conversation, &pamh);
  if (pam_error == PAM_SUCCESS) {
	(void) pam_set_item (pamh, PAM_TTY, devnam);
	(void) pam_close_session (pamh, PAM_SILENT);
	(void) pam_end (pamh, PAM_SUCCESS);
  }

#else
/*    char *tty; */

/*    tty = devnam; */
/*    if (net_strncmp(tty, _PATH_DEV, sizeof _PATH_DEV - 1) == 0) */
/*  	tty += 5; */
/*    logwtmp(tty, "", "");	 */	/* Wipe out wtmp logout entry */
/*    logout(tty);			 *//* Wipe out utmp */
#endif

  logged_in = NET_FALSE;
}


/*
 * null_login - Check if a username of "" and a password of "" are
 * acceptable, and iff so, set the list of acceptable IP addresses
 * and return 1.
 */
static int null_login(int unit) {
#ifndef NO_AUTH_FILES
  struct file *f;
  char *filename = _PATH_UPAPFILE;
#else
  char * f;
  char *filename = 0;
#endif
  int i, ret;
  struct wordlist *addrs;
  char secret[MAXWORDLEN];

  /*
   * Open the file of pap secrets and scan for a suitable secret.
   * We don't accept a wildcard client.
   */
  addrs = NET_NULL;
#ifndef NO_AUTH_FILES
  f = open_file(filename, "r");
#else
  {
	int len = net_strlen (ppp_pap_secrets);
	if (ppp_pap_secrets[len - 1] == '\n') {
	  ppp_pap_secrets[len - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_pap_secrets terminated with \\n => [ppp_pap_secrets]", ppp_pap_secrets);
	}
	f = ppp_pap_secrets;
  }
#endif
  if (f == NET_NULL)
	return 0;
#ifndef NO_AUTH_FILES
  check_access(f, filename);
#endif

  i = scan_authfile(unit, f, "", ppp_desc[unit].options.our_name, (unsigned int)0, secret, &addrs, filename);
  ret = i >= 0 && (i & NONWILD_CLIENT) != 0 && secret[0] == 0;
  BZERO(secret, sizeof(secret));

  if (ret)
	set_allowed_addrs(unit, addrs);
  else
	free_wordlist(addrs);
#ifndef NO_AUTH_FILES
  close_file(f);
#endif
  return ret;
}


/*
 * get_pap_passwd - get a password for authenticating ourselves with
 * our peer using PAP.  Returns 1 on success, 0 if no suitable password
 * could be found.
 */
static int get_pap_passwd(int unit, char *passwd) {
#ifndef NO_AUTH_FILES
  char *filename = _PATH_UPAPFILE;
  struct file *f;
#else
  char *filename = 0;
  char * f;
#endif
  int ret;
  struct wordlist *addrs;
  char secret[MAXWORDLEN];

  addrs = NET_NULL;
#ifndef NO_AUTH_FILES
  f = open_file(filename, "r");
#else
  {
	int len = net_strlen (ppp_pap_secrets);
	if (ppp_pap_secrets[len - 1] == '\n') {
	  ppp_pap_secrets[len - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_pap_secrets terminated with \\n => [ppp_pap_secrets]", ppp_pap_secrets);
	}
	f = ppp_pap_secrets;
  }
#endif

  if (f == NET_NULL)
	return 0;
#ifndef NO_AUTH_FILES
  check_access(f, filename);
#endif
  ret = scan_authfile(unit, f, ppp_desc[unit].user,
					  ppp_desc[unit].options.remote_name[0]? ppp_desc[unit].options.remote_name: NET_NULL,
					  (unsigned int)0, secret, NET_NULL, filename);
#ifndef NO_AUTH_FILES
  close_file(f);
#endif
  if (ret < 0)
	return 0;
  if (passwd != NET_NULL) {
	net_strncpy(passwd, secret, MAXSECRETLEN);
	passwd[MAXSECRETLEN-1] = 0;
  }
  BZERO(secret, sizeof(secret));
  return 1;
}


/*
 * have_pap_secret - check whether we have a PAP file with any
 * secrets that we could possibly use for authenticating the peer.
 */
static int have_pap_secret(int unit) {
#ifndef NO_AUTH_FILES
  struct file *f;
  char *filename = _PATH_UPAPFILE;
#else
  char * f = ppp_pap_secrets;
  char *filename = 0;
#endif
  int ret;

  ipcp_options *ipwo = &ipcp_wantoptions[0];
  unsigned int remote;

#ifndef NO_AUTH_FILES
  f = open_file(filename, "r");
#else
  {
	int len = net_strlen (ppp_pap_secrets);
	if (ppp_pap_secrets[len - 1] == '\n') {
	  ppp_pap_secrets[len - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_pap_secrets terminated with \\n => [ppp_pap_secrets]", ppp_pap_secrets);
	}
  }
#endif
  if (f == NET_NULL)
	return 0;

  remote = ipwo->accept_remote? 0: ipwo->hisaddr;
  ret = scan_authfile(unit, f, NET_NULL, ppp_desc[unit].options.our_name, remote, NET_NULL, NET_NULL, filename);
#ifndef NO_AUTH_FILES
  close_file(f);
#endif
  if (ret < 0)
	return 0;

  return 1;
}


/*
 * have_chap_secret - check whether we have a CHAP file with a
 * secret that we could possibly use for authenticating `client'
 * on `server'.  Either can be the null string, meaning we don't
 * know the identity yet.
 */
static int have_chap_secret(int unit, char *client, char *server, unsigned int remote) {
  int ret;
#ifndef NO_AUTH_FILES
  struct file *f;
  char *filename;

  filename = _PATH_CHAPFILE;
  f = open_file(filename, "r");
  if (f == NET_NULL)
	return 0;
#endif

  if (client[0] == 0)
	client = NET_NULL;
  else if (server[0] == 0)
	server = NET_NULL;

#ifndef NO_AUTH_FILES
  ret = scan_authfile(unit, f, client, server, remote, NET_NULL, NET_NULL, filename);
  close_file(f);
#else
  {
	int len = net_strlen (ppp_pap_secrets);
	if (ppp_pap_secrets[len - 1] == '\n') {
	  ppp_pap_secrets[len - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_pap_secrets terminated with \\n => [ppp_pap_secrets]", ppp_pap_secrets);
	}
  }
  ret = scan_authfile(unit, ppp_chap_secrets, client, server, remote, NET_NULL, NET_NULL, 0);
#endif
  if (ret < 0)
	return 0;
  return 1;
}


/*
 * get_secret - open the CHAP secret file and return the secret
 * for authenticating the given client on the given server.
 * (We could be either client or server).
 */
int get_secret(unit, client, server, secret, secret_len, save_addrs)
	 int unit;
	 char *client;
	 char *server;
	 char *secret;
	 int *secret_len;
	 int save_addrs;
{
#ifndef NO_AUTH_FILES
  struct file *f;
  char *filename = _PATH_CHAPFILE;
#else
  char * f = ppp_chap_secrets;
  char *filename = 0;
#endif
  int ret, len;
  struct wordlist *addrs;
  char secbuf[MAXWORDLEN];

#ifdef NO_AUTH_FILES
  {
	int flen = net_strlen (ppp_chap_secrets);
	if (ppp_chap_secrets[flen - 1] == '\n') {
	  ppp_chap_secrets[flen - 1] = 0;
	  MhwTraces (1, "pppd.auth : ppp_chap_secrets terminated with \\n => [ppp_chap_secrets]", ppp_chap_secrets);
	}
  }
#endif

  addrs = NET_NULL;
  secbuf[0] = 0;

#ifndef NO_AUTH_FILES
  f = open_file(filename, "r");
#endif
  if (f == NET_NULL) {
	MhwTraces (1, "Can't open chap secret file %s: %m", filename);
	return 0;
  }
#ifndef NO_AUTH_FILES
  check_access(f, filename);
#endif

  ret = scan_authfile(unit, f, client, server, (unsigned int)0, secbuf, &addrs, filename);
#ifndef NO_AUTH_FILES
  close_file(f);
#endif
  if (ret < 0)
	return 0;

  if (save_addrs)
	set_allowed_addrs(unit, addrs);

  len = net_strlen(secbuf);
  if (len > MAXSECRETLEN) {
	MhwTraces (1, "Secret for %s on %s is too long", client, server);
	len = MAXSECRETLEN;
  }
  BCOPY(secbuf, secret, len);
  BZERO(secbuf, sizeof(secbuf));
  *secret_len = len;

  return 1;
}

/*
 * set_allowed_addrs() - set the list of allowed addresses.
 */
static void set_allowed_addrs(int unit, struct wordlist *addrs) {
  if (addresses[unit] != NET_NULL)
	free_wordlist(addresses[unit]);
  addresses[unit] = addrs;

  /*
   * If there's only one authorized address we might as well
   * ask our peer for that one right away
   */
  if (addrs != NET_NULL && addrs->next == NET_NULL) {
	char *p = addrs->word;
	struct ipcp_options *wo = &ipcp_wantoptions[unit];
	unsigned int a;
/*  	struct hostent *hp; */

	if (*p != '!' && *p != '-' && net_strchr(p, '/') == NET_NULL) {
/*  	  hp = gethostbyname(p); */
/*  	  if (hp != NET_NULL && hp->h_addrtype == AF_INET) */
/*  		a = *(unsigned int *)hp->h_addr; */
/*  	  else */
		a = inet_addr(p);
	  if (a != (unsigned int) -1)
		wo->hisaddr = a;
	}
  }
}

static void auth_set_ip_addr(int unit) {
  struct wordlist *addrs;

  if (non_wildclient && (addrs = addresses[unit]) != NET_NULL) {
	for (; addrs != NET_NULL; addrs = addrs->next) {
	  /* Look for address overrides, and set them if we have any */
	  if (net_strchr(addrs->word, ':') != NET_NULL) {
		if (setipaddr(addrs->word))
		  break;
	  }
	}
  }
}

/*
 * auth_ip_addr - check whether the peer is authorized to use
 * a given IP address.  Returns 1 if authorized, 0 otherwise.
 */
int auth_ip_addr(int unit, unsigned int addr) {
  if (addr == NET_NULL)
	return !ppp_desc[unit].options.auth_required;
  return ip_addr_check(addr, addresses[unit]);
}

static int ip_addr_check(unsigned int addr, struct wordlist *addrs) {
  int            x, y;
  unsigned int      a, mask;
  int            accept;
  char           *ptr_word, *ptr_mask;
/*    struct hostent *hp; */
/*    struct netent  *np; */

  /* don't allow loopback or multicast address */
  if (bad_ip_adrs(addr))
	return 0;

/*    if (addrs == NET_NULL) */
/*  	return !ppp_desc[unit].options.auth_required; */		/* no addresses authorized */

  x = y = 0;
  for (; addrs != NET_NULL; addrs = addrs->next) {
	y++;
	/* "-" means no addresses authorized, "*" means any address allowed */
	ptr_word = addrs->word;
	if (net_strcmp(ptr_word, "-") == 0)
	  break;
	if (net_strcmp(ptr_word, "*") == 0)
	  return 1;

	/*
	 * A colon in the string means that we wish to force a specific
	 * local:remote address, but we ignore these for now.
	 */
	if (net_strchr(addrs->word, ':') != NET_NULL)
	  x++;
	else {

	  accept = 1;
	  if (*ptr_word == '!') {
	    accept = 0;
	    ++ptr_word;
	  }

	  mask = ~ (unsigned int) 0;
	  ptr_mask = net_strchr (ptr_word, '/');
	  if (ptr_mask != NET_NULL) {
	    int bit_count;

	    bit_count = (int) net_strtol (ptr_mask+1, (char **) 0, 10);
	    if (bit_count <= 0 || bit_count > 32) {
		  MhwTraces (1, "invalid address length %s in auth. address list", ptr_mask);
		  continue;
	    }
	    *ptr_mask = '\0';
	    mask <<= 32 - bit_count;
	  }

/*  	  hp = gethostbyname(ptr_word); */
/*  	  if (hp != NET_NULL && hp->h_addrtype == AF_INET) { */
/*  	    a = *(unsigned int *)hp->h_addr; */
/*  	  } else { */
/*  	    np = getnetbyname (ptr_word); */
/*  	    if (np != NET_NULL && np->n_addrtype == AF_INET) { */
/*  		  a = htonl (*(unsigned int *)np->n_net); */
/*  		  if (ptr_mask == NET_NULL) { */
		    /* calculate appropriate mask for net */
/*  		    ah = ntohl(a); */
/*  		    if (IN_CLASSA(ah)) */
/*  			  mask = IN_CLASSA_NET; */
/*  		    else if (IN_CLASSB(ah)) */
/*  			  mask = IN_CLASSB_NET; */
/*  		    else if (IN_CLASSC(ah)) */
/*  			  mask = IN_CLASSC_NET; */
/*  		  } */
/*  	    } else { */
		  a = inet_addr (ptr_word);
/*  	    } */
/*  	  } */

	  if (ptr_mask != NET_NULL)
	    *ptr_mask = '/';

	  if (a == (unsigned int)-1L)
	    MhwTraces (NET_LOG_WARNING,
				"unknown host %s in auth. address list",
				addrs->word);
	  else
	    /* Here a and addr are in network byte order,
	       and mask is in host order. */
	    if (((addr ^ a) & htonl(mask)) == 0)
		  return accept;
    }	/* else */
  }
  return x == y;			/* not in list => can't have it */
}

/*
 * bad_ip_adrs - return 1 if the IP address is one we don't want
 * to use, such as an address in the loopback net or a multicast address.
 * addr is in network byte order.
 */
int bad_ip_adrs(unsigned int addr) {
  addr = ntohl (addr);
  return (((addr >> IN_CLASSA_NSHIFT) == IN_LOOPBACKNET) || (IN_MULTICAST(addr) || IN_BADCLASS(addr)));
}

/*
 * check_access - complain if a secret file has too-liberal permissions.
 */
void
check_access(f, filename)
	 struct net_file *f;
	 char *filename;
{
  /* ================================= */
  /*
  Protection :
	si le fichier à les droits : 
       lecture/écriture/exécution des autres
	   et
       lecture/écriture/exécution du groupe
	alors => warning
  */
  /* ================================= */
/*    struct stat sbuf; */

/*    if (fstat(fileno(f), &sbuf) < 0) { */
/*  	MhwTraces(NET_LOG_WARNING, "cannot stat secret file %s: %m", filename); */
/*    } else if ((sbuf.st_mode & (S_IRWXG | S_IRWXO)) != 0) { */
/*  	MhwTraces(NET_LOG_WARNING, "Warning - secret file %s has world and/or group access", filename); */
/*    } */
}


/*
 * scan_authfile - Scan an authorization file for a secret suitable
 * for authenticating `client' on `server'.  The return value is -1
 * if no secret is found, otherwise >= 0.  The return value has
 * NONWILD_CLIENT set if the secret didn't have "*" for the client, and
 * NONWILD_SERVER set if the secret didn't have "*" for the server.
 * Any following words on the line (i.e. address authorization
 * info) are placed in a wordlist and returned in *addrs.  
 */
static int scan_authfile(unit, f, client, server, ipaddr, secret, addrs, filename)
	 int unit;
#ifndef NO_AUTH_FILES
	 struct file *f;
#else
	 char * f;
#endif
	 char *client;
	 char *server;
	 unsigned int ipaddr;
	 char *secret;
	 struct wordlist **addrs;
	 char *filename;
{

#ifdef NO_AUTH_FILES
	 char * ptr_f = f;
	 int idx;
#endif
  int newline;
  int got_flag, best_flag;
/*    struct file *sf; */
  struct wordlist *ap, *addr_list, *alist, *alast;
  char word[MAXWORDLEN];
/*    char atfile[MAXWORDLEN]; */
  char lsecret[MAXWORDLEN];
  int b;

  if (addrs != NET_NULL)
	*addrs = NET_NULL;
  addr_list = NET_NULL;
#ifndef NO_AUTH_FILES
  if (!(getword(f, word, &newline, filename)))
#else
  if ((idx = getword(ptr_f, word, &newline, filename)) == 0)
#endif
	return -1;		/* file is empty??? */
#ifdef NO_AUTH_FILES
	 ptr_f+=idx;
#endif
  
  newline = 1;
  best_flag = -1;
  for (;;) {
	/*
	 * Skip until we find a word at the start of a line.
	 */
#ifndef NO_AUTH_FILES
	while (!newline && getword(f, word, &newline, filename));
#else
	while (!newline && ((idx = getword(ptr_f, word, &newline, filename)) != 0)) ptr_f+=idx;
#endif
	if (!newline)
	  break;		/* got to end of file */

	/*
	 * Got a client - check if it's a match or a wildcard.
	 */
	got_flag = 0;
	if (client != NET_NULL && net_strcmp(word, client) != 0 && !ISWILD(word)) {
	  newline = 0;
	  continue;
	}
	if (!ISWILD(word))
	  got_flag = NONWILD_CLIENT;

	/*
	 * Now get a server and check if it matches.
	 */
#ifndef NO_AUTH_FILES
	if (!getword(f, word, &newline, filename))
#else
	if ((idx = getword(ptr_f, word, &newline, filename)) == 0)
#endif
	  break;
#ifdef NO_AUTH_FILES
	ptr_f+=idx;
#endif
	if (newline)
	  continue;
	if (server != NET_NULL && net_strcmp(word, server) != 0 && !ISWILD(word))
	  continue;
	if (!ISWILD(word))
	  got_flag |= NONWILD_SERVER;

	/*
	 * Got some sort of a match - see if it's better than what
	 * we have already.
	 */
	if (got_flag <= best_flag)
	  continue;

	/*
	 * Get the secret.
	 */
#ifndef NO_AUTH_FILES
	if (!getword(f, word, &newline, filename))
#else
	if ((idx = getword(ptr_f, word, &newline, filename)) == 0)
#endif
	  break;
#ifdef NO_AUTH_FILES
	ptr_f+=idx;
#endif

	if (newline)
	  continue;
#ifndef NO_AUTH_FILES
	/*
	 * Special syntax: @filename means read secret from file.
	 */
	if (word[0] == '@') {
	  net_strcpy(atfile, word+1);
	  if ((sf = open_file(atfile, "r")) == NET_NULL) {
		MhwTraces(NET_LOG_WARNING, "can't open indirect secret file %s",
		       atfile);
		continue;
	  }
	  check_access(sf, atfile);
	  if (!getword(sf, word, &xxx, atfile)) {
		MhwTraces(NET_LOG_WARNING, "no secret in indirect secret file %s",
		       atfile);
		close_file(sf);
		continue;
	  }
	  close_file(sf);
	}
#endif

	if (secret != NET_NULL)
	  net_strcpy(lsecret, word);

	/*
	 * Now read address authorization info and make a wordlist.
	 */
	alist = alast = NET_NULL;
	for (;;) {
#ifndef NO_AUTH_FILES
	  if (!getword(f, word, &newline, filename) || newline)
#else
		if (((idx = getword(ptr_f, word, &newline, filename)) == 0) || newline)
#endif
		break;
#ifdef NO_AUTH_FILES
	  ptr_f += idx;
#endif

	  ap = (struct wordlist *) NetMalloc(sizeof(struct wordlist) + net_strlen(word), 0);
	  if (ap == NET_NULL)
		NO_MEMORY("authorized addresses", 1);
	  ap->next = NET_NULL;
	  net_strcpy(ap->word, word);
	  if (alist == NET_NULL)
		alist = ap;
	  else
		alast->next = ap;
	  alast = ap;
	}

	/*
	 * Check if the given IP address is allowed by the wordlist.
	 */
	if (ipaddr == NET_NULL)
	  b = !ppp_desc[unit].options.auth_required;
	else
	  b = ip_addr_check(ipaddr, alist);
	if (ipaddr != 0 && !b) {
	  free_wordlist(alist);
	  continue;
	}

	/*
	 * This is the best so far; remember it.
	 */
	best_flag = got_flag;
	if (addr_list)
	  free_wordlist(addr_list);
	addr_list = alist;
	if (secret != NET_NULL)
	  net_strcpy(secret, lsecret);

	if (!newline)
	  break;
  }

  if (addrs != NET_NULL)
	*addrs = addr_list;
  else if (addr_list != NET_NULL)
	free_wordlist(addr_list);

  non_wildclient = (best_flag & NONWILD_CLIENT) && client != NET_NULL &&
	*client != '\0';
  return best_flag;
}

/*
 * free_wordlist - release memory allocated for a wordlist.
 */
static void free_wordlist(struct wordlist *wp) {
  struct wordlist *next;

  while (wp != NET_NULL) {
	next = wp->next;
	NetFree(wp);
	wp = next;
  }
}

/*
 * auth_script - execute a script with arguments
 * interface-name peer-name real-user MhwSerialDev speed
 */
static void auth_script(char *script) {
/*    char strspeed[32]; */
/*    struct passwd *pw; */
/*    char struid[32]; */
/*    char *user_name; */
/*    char *argv[8]; */

/*    if ((pw = getpwuid(getuid())) != NET_NULL && pw->pw_name != NET_NULL) */
/*  	user_name = pw->pw_name; */
/*    else { */
/*  	snprintf(struid, 32, "%d", getuid()); */
/*  	user_name = struid; */
/*    } */

/*  	user_name = "xxx"; */

/*    snprintf(strspeed, 32, "%d", baud_rate); */

/*    argv[0] = script; */
/*    argv[1] = ifname; */
/*    argv[2] = peer_authname; */
/*    argv[3] = user_name; */
/*    argv[4] = devnam; */
/*    argv[5] = strspeed; */
/*    argv[6] = NET_NULL; */

/*    run_program(script, argv, 0); */
}








