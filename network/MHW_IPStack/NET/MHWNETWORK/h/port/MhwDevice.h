/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : port
**
**  COMPOSANT    : MhwDevice.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwDevice.h,v 1.8 2005/11/22 15:38:23 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 21 Novembre 2005 (17:22) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _MHW_DEVICE_H_
#define _MHW_DEVICE_H_

#include <port/types.h>
#include <mhwsys/clist.h>
#include <mhwsys/uio.h>

/* number of available network interface */
#define NLOOP 1   /* local loop back interface */
#define NSL   1   /* number of existing serial line interface */
#define NPPP  1   /* number of ppp network interface */

extern struct linesw linesw[];
#define SLIPDISC    4       /* serial IP discipline */
#define PPPDISC     5		/* PPP discipline */
#define MAXDISC     8      /* max number of supported interfaces */

/* serial device object */
struct MhwSerialDev {
#define DEVICE_NAME_LENGTH 32
  char  name [DEVICE_NAME_LENGTH];  /* device name */
  int	t_line;			            /* Interface to device drivers. [API (linesw)] */
  void	*t_sc;			            /* référence vers l'interface réseau */
  unsigned int t_dev;                      /* descripteur du device utilise */
  unsigned long t_thread;                      /* descripteur du th de récéption */
  int	t_flags;		            /* Device and driver FLAGS. */

  int	t_state;		            /* Device and driver (TS*) state. */

  struct	clist t_canq;		    /* Device canonical queue. */
  struct	clist t_outq;		    /* Device output queue. */
  struct	clist t_rawq;		    /* Device raw input queue. */
  
  unsigned int t_ospeed;                   /* input speed */
  unsigned int t_iflag;                    /* input flags */

#define	NCCS		20
  unsigned char	t_cc[NCCS];	/* control chars */

  int	(*t_oproc) (struct MhwSerialDev *);      /* Start output. */
  void	(*t_notify) (int signal);      /* notify unexpected signal. */
  void	(*t_stop)  (struct MhwSerialDev *, int); /* Stop output. */
};

#define IO_NDELAY       0x10            /* FNDELAY flag set in file table */
/* state : flags in t_state*/
#define	TS_ASYNC	    0x00002		    /* MhwSerialDev in async I/O mode. */
#define	TS_CONNECTED	0x020000	    /* Connection open. */
#define	TS_CONNECTING	0x020000	    /* Connection open. */
#define TS_TTSTOP       0x00100         /* Output paused. */

/*
 * Line discipline switch table
 */
struct linesw {
	int	(*l_open)	(unsigned int dev, struct MhwSerialDev *tp);
	int	(*l_close)	(struct MhwSerialDev *tp, int flag);
	int	(*l_read)	(struct MhwSerialDev *tp, struct net_uio *uio, int flag);
	int	(*l_write)	(struct MhwSerialDev *tp, struct net_uio *uio, int flag);
	int	(*l_ioctl)	(struct MhwSerialDev *tp, unsigned long cmd, char * data, int flag/*  , struct proc *p */);
	int	(*l_rint)	(int c, struct MhwSerialDev *tp);
	int	(*l_start)	(struct MhwSerialDev *tp);
	int	(*l_modem)	(struct MhwSerialDev *tp, int flag);
};

#define      TTY_QUOTE       0x00000100      /* Character quoted */

/*
 * device specific routines
 */
int           setup_device (int, int); /* Set up port's speed, parameters, etc. */
int           dev_flush (struct MhwSerialDev*, int mode_rw);
int           dev_connect (int desc, const char *target);
int           dev_disconnect (int desc);
int	          dev_modem (struct MhwSerialDev *tp, int flag /* 0 : OFF - 1 : ON */);
unsigned long init_device (int desc);

/**
 * device io control
 */
#define	TIOCGETD	_IOR('t', 1, int)	/* get line discipline */
#define	TIOCSETD	_IOW('t', 2, int)	/* set line discipline */
#define	TIOCGETF	_IOR('t', 3, int)	/* get line flags */
#define	TIOCSETF	_IOW('t', 4, int)	/* set line flags */

#endif /* _MHW_DEVICE_H_ */
