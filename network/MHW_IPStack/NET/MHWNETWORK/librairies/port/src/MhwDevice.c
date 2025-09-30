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
**  COMPOSANT    : MhwDevice.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: MhwDevice.c,v 1.25 2006/10/19 12:49:14 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 19 Octobre 2006 (14:33) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#if !defined (WIN32)

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <mhwsys/filio.h>
#include <port/os_dep.h>
#include <port/MhwNetMemory.h>
#include <util/util.h>
#include <port/MhwMath.h>
#include <port/rt_api.h>
#include <mhwcore/net/ppp_defs.h>
#include <port/MhwDevice.h>

int dev_read (struct net_file *fp, struct net_uio *uio, int flags);
int dev_write(struct net_file *fp, struct net_uio *uio, int flags);
int dev_ioctl(struct net_file *fp, unsigned long cmd, register char * data);
int dev_close(struct net_file *fp);
void *dev_intr (void *args);

struct MhwSerialDev*  dev_open (const char *name);

struct linesw linesw[MAXDISC] = {{NET_NULL},};

int  dev_flush (struct MhwSerialDev *tp, int rw) {
  int ch = -1;
/*  #ifdef NET_DEBUG */
/*    MhwTraces(1, "\ndev_flush : NOT IMPLEMENTED\n"); */
/*  #endif */
/*    if (rw | MHW_FREAD) */
/*  	; */
/*    if (rw | MHW_FWRITE) */
/*  	; */
  do{
	ch = net_getc(&tp->t_canq);
  } while(ch != -1);
  do{
	ch = net_getc(&tp->t_outq);
  } while(ch != -1);

/*    net_getc(&tp->t_rawq); */
  return 0;
}

/*
 * Handle modem control transition on a MhwSerialDev.
 * Flag indicates new state of carrier.
 * Returns 0 if the line should be turned off, otherwise 1.
 */
int	 dev_modem (struct MhwSerialDev *tp, int flag) {
  return 1;
}

/* ================================================================ */
/* ================================================================ */
/* ================================================================ */
int dev_read (struct net_file *fp, struct net_uio *uio, int flags) {
  int len = -1, cnt;
  struct MhwSerialDev *dev = (struct MhwSerialDev *)fp->f_data;
  if (dev == NET_NULL)
	return -1;
  if (*linesw[dev->t_line].l_read != 0) {
	cnt = uio->uio_resid; 
	len = (*linesw[dev->t_line].l_read)(dev, uio, flags);
	if (len < 0)
	  return len;
	return (cnt - uio->uio_resid);
  }
  return -1;
}

int dev_write(struct net_file *fp, struct net_uio *uio, int flags) {
  struct MhwSerialDev *dev = (struct MhwSerialDev *)fp->f_data;
  if (dev == NET_NULL)
	return -1;
  if (*linesw[dev->t_line].l_write != 0)
	return (*linesw[dev->t_line].l_write)(dev, uio, flags);
  return -1;
}

/*
 * Ioctls for all MhwSerialDev devices. Called after line-discipline specific ioctl
 * has been called to do discipline-specific functions and/or reject any
 * of these ioctl commands.
 */
int dev_ioctl (struct net_file *fp, unsigned long cmd, register char * data) {
  register struct MhwSerialDev *tp = (struct MhwSerialDev *)((fp != NET_NULL) ? fp->f_data : NET_NULL);
  int s, error = 0;

  if (tp == NET_NULL) {
	MhwTraces (1, "\nport.MhwDevice.dev_ioctl : invalid serial line object");
	return -1;
  }

  switch (cmd) {
  case TIOCGETD:			/* get line discipline */
	*(int *)data = tp->t_line;
	error = 0;
	break;
  case TIOCSETD: {		/* set line discipline */
	register int t = *(int *)data;
	unsigned int device = tp->t_dev;

	if (t != tp->t_line) {
	  s = spltty();
	  if (tp->t_line != -1)
		if (*linesw[tp->t_line].l_close != 0) {
		  MhwTraces (1, "port.MhwDevice.dev_ioctl : cmd=TIOCSETD / l_close call\n");
		  (*linesw[tp->t_line].l_close)(tp, /*  flag */0);
		}
	  if (*linesw[t].l_open != 0) {
		MhwTraces (1, "port.MhwDevice.dev_ioctl : cmd=TIOCSETD / l_open call 1\n");
		error = (*linesw[t].l_open)(device, tp);
		if (error) {
		  if ((tp->t_line != -1) && (*linesw[tp->t_line].l_open != 0)) {
			MhwTraces (1, "port.MhwDevice.dev_ioctl : cmd=TIOCSETD / l_open call 2\n");
			  (*linesw[tp->t_line].l_open)(device, tp);
		  }
		  splx(s);
		  return (error);
		}
	  }
	  tp->t_line = t;
	  error = 0;
	  splx(s);
	}
	break;
  }
  case MHW_FIONBIO:
	if (*(int *)data != 0)
	  tp->t_flags |= MHW_FNONBLOCK;
	else
	  tp->t_flags &= ~MHW_FNONBLOCK;
	error = 0;
	break;
	
  case MHW_FIOASYNC:
	if (*(int *)data != 0)
	  tp->t_flags |= MHW_FASYNC;
	else
	  tp->t_flags &= ~MHW_FASYNC;
	error = 0;
	break;
	
  case TIOCGETF : /* get line flags */
	(*(int *)data) = tp->t_flags;
	error = 0;
	break;
	
  case TIOCSETF : /* set line flags */
	tp->t_flags = (*(int *)data);
	error = 0;
	break;

  default:
	if ((tp->t_line != -1) && (*linesw[tp->t_line].l_ioctl != 0))
	  error = (*linesw[tp->t_line].l_ioctl)(tp, cmd, data, 0 /*flags*/);
	else
	  error = NET_ENXIO; /* le periph n'est pas initialisé */
  }
  return error;
}

extern struct net_fileops badfileops;

static int INTERRUPT = 0;
int dev_close(struct net_file *fp) {
	int error = 0;

	INTERRUPT = 1;
	MhwTraces (1, "port.MhwDevice.dev_close : INTERRUPT = %d\n", INTERRUPT);
	MhwNetSleep (3);
	if (fp && fp->f_data) {
	  struct MhwSerialDev* dev = (struct MhwSerialDev*)fp->f_data;
	  if (dev) {
		/**/
		if ((dev->t_line != -1) && (*linesw[dev->t_line].l_close != 0)) {
		  MhwTraces (1, "port.MhwDevice.dev_close : \"line discipline close\" call\n");
		  error = (*linesw[dev->t_line].l_close)(dev, 0);
		  MhwTraces (1, "port.MhwDevice.dev_close : \"line discipline close\" call : ret=%d / dev=0x%08x\n", error, dev);
		}
		if (dev->t_state & (TS_CONNECTED | TS_CONNECTING)) {
		  MhwTraces (1, "port.MhwDevice.dev_close : do_disconnect call\n");
		  error = do_disconnect(dev->t_dev);
		  if (error < 0)
			MhwTraces (1, "port.MhwDevice.dev_close : do_disconnect error\n");
		}
		MhwTraces (1, "port.MhwDevice.dev_close : do_close call\n");
		do_close (dev->t_dev);
		fp->f_data = 0;
		dev->t_dev = -1;
		net_memset ((char *)dev, -1, sizeof(struct MhwSerialDev));
		NetFree(dev);
	  }
	}
	MhwTraces (1, "port.MhwDevice.dev_close : E N D\n");
	return (error);
}

struct	net_fileops deviceops = {
	dev_read,
	dev_write,
	dev_ioctl,
	NET_NULL,
	dev_close
};

/*  __inline int fo_poll(struct net_file *fp, int events, struct net_ucred *active_cred, unsigned long selector); */

int dev_out(struct MhwSerialDev *t);
void  dev_notify (int sig);

void (*device_layer_notify)(int) = NET_NULL;
void  dev_notify (int sig) {
  MhwTraces (1, "port.MhwDevice.dev_notify : <signal=%d>\n", sig);
  if (device_layer_notify != NET_NULL)
	device_layer_notify (sig);
  INTERRUPT = 1;
}

struct MhwSerialDev*  dev_open (const char *name) {
  struct MhwSerialDev* dev;
  int desc;
  MALLOC(dev, struct MhwSerialDev *, sizeof(struct MhwSerialDev)/*  , M_DEVICE*/, M_WAITOK);
  if (dev == 0)
	return NET_NULL;
  net_memset ((char *)dev, 0, sizeof(struct MhwSerialDev));
  dev->t_line = -1; /* inpossible de l'utiliser avant l'affectation d'une discipline */
  dev->t_dev  = -1;
  desc = (int)do_open (name, MHW_O_RDWR, dev_notify);
  if (desc < 0) {
	NetFree(dev);
	return NET_NULL;
  }
  net_memcpy (dev->name, name, min (net_strlen (name), DEVICE_NAME_LENGTH));
  dev->t_dev   = desc;
  dev->t_oproc = dev_out;
  dev->t_notify = dev_notify; /* ce n'est pas utilisée ça le sera plus tard dans les versions à venir */
  return dev;
}

int dev_connect (int fd, const char *target) {
  struct MhwSerialDev* dev = (struct MhwSerialDev*)getObject (fd);
  int error, desc = dev->t_dev;
  dev->t_state |= TS_CONNECTING;
  MhwTraces (1, "\ndev_connect : call of do_connect\n");
  error = do_connect (desc, target);
  if (error != 0) {
	MhwTraces (1, "\ndev_connect : error in do_connect\n\n");
	return error;
  }
  dev->t_state &= ~TS_CONNECTING;
  dev->t_state |= TS_CONNECTED;

 /* pour faire un reset sur les datas existantes sur la ligne : "~" commence une trame PPP*/
/*    MhwNetSleep (1); */
/*    do_write (desc, "~~\r", 3); */
/*    MhwNetSleep (1); */

#ifdef NET_DEBUG
  MhwTraces (1, "\nmodem connecté <%s>\n", target);
#endif /* NET_DEBUG */
  return 0;
}

int dev_disconnect (int desc) {
  struct MhwSerialDev* dev = (struct MhwSerialDev*)getObject (desc);
  int fd = dev->t_dev;
  INTERRUPT = 1;
  MhwTraces (1, "\nport.MhwDevice.dev_disconnect : INTERRUPT = %d\n", INTERRUPT);
  if ((dev->t_state & (TS_CONNECTED | TS_CONNECTING)) == 0) {
	MhwTraces (1, "\nport.MhwDevice.dev_disconnect : modem not connected\n");
	return 0;
  }
  MhwTraces (1, "\nport.MhwDevice.dev_disconnect : call of do_disconnect\n");
  return do_disconnect (fd);
}

#define RX_BUFFER_SIZE 1600
static char rx_buffer [RX_BUFFER_SIZE];

#ifndef SIMULATION

/**
 * routine d'interruption
 * appeler lors de la reception d'un (des) caractère(s)
 */
void *dev_intr (void *args) {
  int i = 0, len = 0, old = 0, time_count = 0;
  struct MhwSerialDev *dev;

  MhwTraces (1, "mhw.port.dev_intr : interrupt handler starting\n");
  dev = (struct MhwSerialDev*)args;
  if (dev == NET_NULL) {
	MhwTraces (1, "mhw.port.dev_intr : INITIALISATION ERROR\n");
	return NET_NULL;
  }

  while (!INTERRUPT && (dev->t_dev != -1)) {
	CPU_USE_GET_TICKS();
#ifdef NET_DEBUG
/* 		MhwTraces (1, "mhw.port.dev_intr <STOP IT=%d> : A L I V E\n", INTERRUPT); */
#endif
	if (*linesw[dev->t_line].l_read != 0) {
	  char *buf = rx_buffer;
#ifdef NET_DEBUG
	  /*  	  net_memset (buf, 0, RX_BUFFER_SIZE); */
#endif
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("SL", 2, 0);
#endif
	len = do_read (dev->t_dev, buf, RX_BUFFER_SIZE, 3*1000/* timeout de 5 sec*/); /* programmable pour + tard*/
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("SL", 2, 1);
#endif
	  if (len < 0) {
		if (old < 0) time_count += 5 + 5; /* (+ 5) est temp*/
		else         {old = len; time_count  = 5;}

		if (time_count < 5/* timeout de 10 sec */ && (!INTERRUPT)) goto loop;; /* programmable pour + tard*/
		time_count = old = 0;
		if (dev->t_dev != -1)
		  (*linesw[dev->t_line].l_rint) (-1, dev); /* error or timedout case */
/*  #ifdef NET_DEBUG */
/*  		MhwTraces (1, "mhw.port.dev_intr <INTERRUPT=%d> : TIMEDOUT\n", INTERRUPT); */
/*  #endif */
	  } else {
		len &= 0x0000FFFF; /* remove nack pattern index */
		time_count = old = 0;
#ifdef RW_DUMP
		DUMP_IO(buf,len,"dev_intr");
#endif
		if (dev->t_dev != -1)
		  for (i = 0;  i < len && (!INTERRUPT); i++)
			(*linesw[dev->t_line].l_rint) ((buf[i] & 0x000000FF), dev);
/*  #ifdef RW_DUMP */
/*  		MhwTraces (1, "<mhw.port.dev_intr: %d>\n", len); */
/*  #endif */
		len = 0; /* .!.?.!. */
	  }
	} else {
	  MhwTraces (1, "mhw.port.dev_intr : line not correctly initialized\n");
	  return NET_NULL;
	}
  loop:
	CPU_USE_ADD_TICKS();
  }
  MhwTraces (1, "\n\tmhw.port.dev_intr : E N D\n\n");
  net_thread_exit (NET_NULL);
  return NET_NULL;
}

#else
/* simulation flux provenant du modem */
typedef struct Entry {
  int length;
  char *data;
} Entry;

/* declaration de data */
#include <mdm/traces.h>

void *dev_intr (void *args) {
  int i = 0, len = 0, j;
  char c;
  Entry *p = data;
  struct MhwSerialDev *dev = (struct MhwSerialDev*)args;
  if (dev == NET_NULL)
	return NET_NULL;

  MhwTraces (1, "### >>> dev_intr thread ID = 0x%x <<< ###\n", net_thread_id () );
  while (p[i].length != 0) {
	j = 0;
	MhwTraces(1, ">> %c", p[i].data[j++]);
	while (j < p[i].length) {
	if (*linesw[dev->t_line].l_read != 0)
	  (*linesw[dev->t_line].l_rint) ((p[i].data[j++] & 0x000000FF), dev);
	};
	MhwTraces(1, "\n");
	/*  	if  ((p[i].data[j-1] & 0x000000FF) == 0x7E) *//* fin de trame */
/*  	  net_sleep (1); */
	i++;
  }
}
#endif

unsigned long init_device (int desc) {
  struct MhwSerialDev* dev = (struct MhwSerialDev*)getObject (desc);
  if (dev == 0) {
	MhwTraces (1, "mhw.port.init_device : error (dev == NET_NULL)\n");
	return 0;
  }
  INTERRUPT = 0;
  MhwTraces (1, "mhw.port.init_device : INTR thread creation / INTERRUPT = %d\n", INTERRUPT);
  dev->t_thread = net_thread_create("intr_device_modem", 0, dev_intr, dev);
  return dev->t_thread;
}

/* les anciennes variables (pour infos) */
/* restore_term - crtscts - local - modem - inspeed - baud_rate */
int setup_device (int desc, int local) {
  struct MhwSerialDev* dev = (struct MhwSerialDev*)getObject (desc);
  int error = -1, fd;

  if (dev == 0)
	return -1;
  fd = dev->t_dev;
  error = do_setup (fd, local);
  if (error < 0) {
	MhwTraces (1, "\nmhw.port.setup_device : setup error\n");
	return error;
  }
  return 0;
}

#endif /* WIN32 */
