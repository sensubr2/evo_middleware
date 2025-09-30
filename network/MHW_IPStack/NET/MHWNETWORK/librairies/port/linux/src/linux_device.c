/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : linux
**
**  COMPOSANT    : linux_device.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: linux_device.c,v 1.11 2006/07/03 14:54:35 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 30 Mai 2006 (18:17) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#include <stdarg.h>
#include <time.h>
#include <sys/time.h>
#include <string.h>

#include <sys/stat.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <port/os_dep.h>

#include <signal.h>

/* il faut partager cet appel, c'est proteger par un mutex */
void MhwTraces (int, const char* format, ...);
#define DISPLAY MhwTraces

#define IFERROR(error)   \
  if (error < 0) {       \
	return error;        \
  }

static int signal_init(void);
void (*device_notification) (int sig);

/**
 * Set up port's speed, parameters, etc.
 * Set up the serial port on `fd' for 8 bits, no parity,
 * at the requested speed, etc.  If `local' is true, set CLOCAL
 * regardless of whether the modem option was specified.
 * setup serial device.
 * returns 0 if OK 
 * otherwise error < 0
 */
int do_setup (int fd, int local) {
  struct termios tios;
  int error = -1;

/*    inspeed = B115200; */

  error = tcflush(fd, TCIOFLUSH);
  IFERROR (error);

  error = tcgetattr(fd, &tios);
  IFERROR (error);

/*    tios.c_cflag = CS8 | ~CSTOPB | CREAD | ~PARENB | ~PARODD | HUPCL | CLOCAL | ~CRTSCTS; */
  tios.c_cflag = CS8 | CREAD | CRTSCTS /*  | ~CSTOPB | ~PARENB | ~PARODD */
#ifndef NO_MODEM
	;
#else
	| CLOCAL;
#endif

/*    tios.c_iflag = ~IGNBRK | ~BRKINT | ~IGNPAR | ~PARMRK | ~INPCK | 
	  ~ISTRIP | ~INLCR | ~IGNCR | ICRNL | ~IUCLC | IXON | ~IXANY | ~IXOFF | ~IMAXBEL; */
  tios.c_iflag = 0/*   | IXON */;

/*    tios.c_oflag = OPOST |  ~OLCUC | ONLCR | ~OCRNL |  ~ONOCR | ~ONLRET | 
	  ~OFILL |  ~OFDEL | NL0 |  CR0 |  TAB0 | BS0 | VT0 | FF0; */
  tios.c_oflag = OPOST | ONLCR | NL0 |  CR0 |  TAB0 | BS0 | VT0 | FF0;

/*    tios.c_lflag = ISIG | ICANON | ~XCASE | ECHO | ECHOE | ECHOK | 
	  ~ECHONL | ECHOCTL | ~ECHOPRT | ECHOKE | ~NOFLSH | ~TOSTOP | IEXTEN; */
  tios.c_lflag = 0;

  tios.c_cc[VMIN]   = 1;
  tios.c_cc[VTIME]  = 0;
  /*  tios.c_cc[VSTOP]  = 0x13; */	/* DC3 = XOFF = ^S */
  /*  tios.c_cc[VSTART] = 0x11; */	/* DC1 = XON  = ^Q */
  
  error = cfsetospeed(&tios, /*  inspeed */B115200);
  IFERROR (error);
  error = tcsetattr(fd, TCSANOW, &tios);
  IFERROR (error);

  /* signal handler installation */
    error = signal_init();
  IFERROR (error);

  return 0;
}

long do_open(const char *pathname, int flags, void (*up_layer_notify)(int)) {
  device_notification = up_layer_notify;
  int error, desc = open (pathname, O_RDWR | O_NOCTTY | O_NDELAY);
  if (desc > 0) {  
	error = fcntl(desc, F_SETFL, 0);
	if (error < 0) {
	  DISPLAY (1, "fcntl(F_SETFL) error : %d\n", error);
	  return error;
	}
  }
  return (long)desc;
}

int do_write(int fd, const char* buf, unsigned int count) {
  return write (fd, buf, count);
}

int do_read (int desc, char* buff, int len, int to) {
  (void)to;
  return read (desc, buff, len);
}

int do_close(int fd) {
  return close (fd);
}

#ifndef NO_MODEM
static int MdmRead (int desc, char* buf, int len, char* pattern) {
  char c;
  int error = 0;
  int idx_debut = -1;
  int idx = 0;
  do {
	error = read (desc, &c, 1);
	IFERROR (error);
	if ((*pattern == 'L' || *pattern == 'P') && c == ':') {
	  buf [idx++] = c;
	  error = read (desc, &c, 1);
	  buf [idx++] = c;
	  buf [idx] = 0;
	  return idx;
	}
	if (c == '\n') {
	  if (idx == 0) {
		continue;
	  } else {
		buf [idx] = 0;
		if (pattern [0] != buf [0]) {
		  idx = idx_debut = 0;
		  continue;
		}
		return idx;
	  }
	}
	buf [idx++] = c;
  } while (1);
}
#endif

int do_connect (int desc, const char *target) {
#ifndef NO_MODEM
  char rx [256];
  int error, len;
  error = write (desc, "ATE0M0\n", strlen ("ATE0M0\n"));
  IFERROR (error);
  error = MdmRead (desc, rx, 256, "OK");
  IFERROR (error);
  DISPLAY (1, "\n[%s]\n", rx);

  memcpy (rx, "ATDT", 4);
  len = strlen (target);
  memcpy (&rx[4], target, len);
  len +=4;
  rx[len++] = '\n';
  rx[len] = 0;
  DISPLAY (1, "\nTarget : [%s]\n", rx);

  error = write (desc, rx, len);
  IFERROR (error);
  error = MdmRead (desc, rx, 256, "C");
  IFERROR (error);
  DISPLAY (1, "\n[%s]\n", rx);

  if (strncmp (rx, "CONNECT", 7) != 0) {
	IFERROR (-1);
  }
  error = write (desc, "\n\r", strlen ("\n\r"));
  IFERROR (error);
#endif
  return 0;
}

int do_disconnect(int fd) {
  return 0;
}

extern void dev_notify (int sig);
/* local fcts */
/* void dev_notify (int sig) { */
/*   switch (sig) { */
/*   case SIGHUP : */
/* 	if (device_notification != NULL) device_notification (NET_DISCONNECTED); */
/* 	break; */
/*   case SIGINT : */
/*   case SIGTERM : */
/* 	if (device_notification != NULL) device_notification (NET_TERMINATED); */
/* 	break; */
/*   default: */
/* 	break; */
/*   } */
/* } */
int signal_init() {
    sigset_t mask;
    struct sigaction sa;
    /*
     * Compute mask of all interesting signals and install signal handlers
     * for each.  Only one signal handler may be active at a time.  Therefore,
     * all other signals should be masked when any handler is executing.
     */
    sigemptyset(&mask);
    sigaddset(&mask, SIGHUP);
/*      sigaddset(&mask, SIGINT); */
/*      sigaddset(&mask, SIGTERM); */

#define SIGNAL(s, handler)	{ \
	sa.sa_handler = handler; \
	if (sigaction(s, &sa, NULL) < 0) \
	    return -1;\
    }

    sa.sa_mask = mask;
    sa.sa_flags = 0;
    SIGNAL(SIGHUP, dev_notify /*hup*/);		/* Hangup */
	/*      SIGNAL(SIGINT, dev_notify *//*term*//*);*/		/* Interrupt */
	/*      SIGNAL(SIGTERM, dev_notify *//*term*//*);*/		/* Terminate */
	return 0;
}





