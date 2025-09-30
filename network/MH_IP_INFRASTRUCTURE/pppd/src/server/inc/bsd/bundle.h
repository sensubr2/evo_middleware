/*-
 * Copyright (c) 1996 - 2001 Brian Somers <brian@Awfulhak.org>
 *          based on work by Toshiharu OHNO <tony-o@iij.ad.jp>
 *                           Internet Initiative Japan, Inc (IIJ)
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * $FreeBSD: src/usr.sbin/ppp/bundle.h,v 1.22 2001/06/13 21:52:16 brian Exp $
 */
#include <stdbool.h>
#include <pppd_messages.h>
#include <pppd_api.h>
#include <pppd_common.h>
#include <pppd_server.h>
#include <vgc_rp.h>
#define	PHASE_DEAD		0	/* Link is dead */
#define	PHASE_ESTABLISH		1	/* Establishing link */
#define	PHASE_AUTHENTICATE	2	/* Being authenticated */
#define	PHASE_NETWORK		3	/* We're alive ! */
#define	PHASE_TERMINATE		4	/* Terminating link */


struct datalink;
struct physical;
struct link;
struct bundle {
  struct iface *iface;        /* Interface information */
	int tun_fd;									/* To store Tuner FD */
	int modem_fd;								/* To Store ModemFD */
  u_int phase;                /* Curent phase */
  struct fsm_parent fsm;      /* Our callback functions */
  struct datalink *links;     /* Our data links */
  struct {
    struct {
      char name[AUTHLEN];     /* PAP/CHAP system name */
      char key[AUTHLEN];      /* PAP/CHAP key */
    } auth;
    char label[50];           /* last thing `load'ed */
  } cfg;

  struct ncp ncp;

	SYSTEM_STATUS error_code; /* To store what error */

};

extern struct bundle *bundle_Create(PPPD_SERVER_Info*,  PPPD_AuthInfo* ,PPPD_PPPConfiguration* ,
PPPD_IPConfiguration*,PPPD_AppConfiguration* );
extern void bundle_Destroy(struct bundle *);
extern const char *bundle_PhaseName(struct bundle *);
#define bundle_Phase(b) ((b)->phase)
extern void bundle_NewPhase(struct bundle *, u_int);

extern void bundle_Close(struct bundle *);
extern void bundle_Down(struct bundle *, int);
extern void bundle_Open(struct bundle *);

extern struct datalink *bundle2datalink(struct bundle *, const char *);
extern int bundle_HighestState(struct bundle *);
