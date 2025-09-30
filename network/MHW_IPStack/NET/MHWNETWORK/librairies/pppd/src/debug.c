/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : pppd
**
**  COMPOSANT    : debug.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: debug.c,v 1.6 2006/04/26 11:54:17 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 12 Avril 2006 (11:24) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/MhwNetTime.h>
#include <port/internal.h>
#include <port/netfile.h>
#include <util/util.h>
#include <port/os_dep.h>

#include "pppd/pppd.h"
#include "pppd/debug.h"

/*
 * log_packet - format a packet and log it.
 */

char line[256];			/* line to be logged accumulated here */
char *linep;

void log_packet(unsigned char *p, int len, char *prefix, int level) {
  line[0] = '\n';
  net_strcpy(&line[1], prefix);
  linep = line + net_strlen(line);
  format_packet(p, len, pr_log, NET_NULL);
  if (linep != line)
	MhwTraces(level, "%s\n", line);
}

/*
 * format_packet - make a readable representation of a packet,
 * calling `printer(arg, format, ...)' to output it.
 */
void format_packet(unsigned char *p, int len, void (*printer) (void *, char *, ...), void *arg) {
  int i, n;
  unsigned short proto;
  unsigned char x;
  struct protent *protp;

  if (len >= PPP_HDRLEN && p[0] == PPP_ALLSTATIONS && p[1] == PPP_UI) {
	p += 2;
	GETSHORT(proto, p);
	len -= PPP_HDRLEN;
	for (i = 0; (protp = protocols[i]) != NET_NULL; ++i)
	  if (proto == protp->protocol)
		break;
	if (protp != NET_NULL) {
	  printer(arg, "[%s", protp->name);
	  n = (*protp->printpkt)(p, len, printer, arg);
	  printer(arg, "]");
	  p += n;
	  len -= n;
	} else {
	  printer(arg, "[proto=0x%x]", proto);
	}
  }

  for (; len > 0; --len) {
	GETCHAR(x, p);
	printer(arg, " %.2x", x);
  }
}

void pr_log (void *arg, char *fmt, ...) {
  int n;
  va_list pvar;
  char buf[256];

#if __STDC__
  va_start(pvar, fmt);
#else
  void *arg;
  char *fmt;
  va_start(pvar);
  arg = va_arg(pvar, void *);
  fmt = va_arg(pvar, char *);
#endif

  n = vfmtmsg(buf, sizeof(buf), fmt, pvar);
  va_end(pvar);

  if (linep + n + 1 > line + sizeof(line)) {
	MhwTraces(NET_LOG_DEBUG, "%s", line);
	linep = line;
  }
  net_strcpy(linep, buf);
  linep += n;
}

/*
 * print_string - print a readable representation of a string using
 * printer.
 */
void
print_string(p, len, printer, arg)
	 char *p;
	 int len;
	 void (*printer) (void *, char *, ...);
	 void *arg;
{
  int c;

  printer(arg, "\"");
  for (; len > 0; --len) {
	c = *p++;
	if (' ' <= c && c <= '~') {
	  if (c == '\\' || c == '"')
		printer(arg, "\\");
	  printer(arg, "%c", c);
	} else {
	  switch (c) {
	  case '\n':
		printer(arg, "\\n");
		break;
	  case '\r':
		printer(arg, "\\r");
		break;
	  case '\t':
		printer(arg, "\\t");
		break;
	  default:
		printer(arg, "\\%.3o", c);
	  }
	}
  }
  printer(arg, "\"");
}

/*
 * fmtmsg - format a message into a buffer.  Like sprintf except we
 * also specify the length of the output buffer, and we handle
 * %r (recursive format), %m (error message) and %I (IP address) formats.
 * Doesn't do floating-point formats.
 * Returns the number of chars put into buf.
 */
int fmtmsg (char *buf, int buflen, char *fmt, ...) {
  va_list args;
  int n;

#if __STDC__
  va_start(args, fmt);
#else
  char *buf;
  int buflen;
  char *fmt;
  va_start(args);
  buf = va_arg(args, char *);
  buflen = va_arg(args, int);
  fmt = va_arg(args, char *);
#endif
  n = vfmtmsg(buf, buflen, fmt, args);
  va_end(args);
  return n;
}


char *ip_ntoa (unsigned int);
/*
 * vfmtmsg - like fmtmsg, takes a va_list instead of a list of args.
 */
#define OUTCHAR(c)	(buflen > 0? (--buflen, *buf++ = (c)): 0)

int vfmtmsg(buf, buflen, fmt, args)
	 char *buf;
	 int buflen;
	 char *fmt;
	 va_list args;
{
  int c, i, n;
  int width, prec, fillch;
  int base, len, neg, quoted;
  unsigned long val = 0;
  char *str, *f, *buf0;
  unsigned char *p;
  char num[32];
  long t;
  static char hexchars[] = "0123456789abcdef";

  buf0 = buf;
  --buflen;
  while (buflen > 0) {
	for (f = fmt; *f != '%' && *f != 0; ++f)
	  ;
	if (f > fmt) {
	  len = f - fmt;
	  if (len > buflen)
		len = buflen;
	  net_memcpy(buf, fmt, len);
	  buf += len;
	  buflen -= len;
	  fmt = f;
	}
	if (*fmt == 0)
	  break;
	c = *++fmt;
	width = prec = 0;
	fillch = ' ';
	if (c == '0') {
	  fillch = '0';
	  c = *++fmt;
	}
	if (c == '*') {
	  width = va_arg(args, int);
	  c = *++fmt;
	} else {
	  while (net_isdigit(c)) {
		width = width * 10 + c - '0';
		c = *++fmt;
	  }
	}
	if (c == '.') {
	  c = *++fmt;
	  if (c == '*') {
		prec = va_arg(args, int);
		c = *++fmt;
	  } else {
		while (net_isdigit(c)) {
		  prec = prec * 10 + c - '0';
		  c = *++fmt;
		}
	  }
	}
	str = 0;
	base = 0;
	neg = 0;
	++fmt;
	switch (c) {
	case 'd':
	  i = va_arg(args, int);
	  if (i < 0) {
		neg = 1;
		val = -i;
	  } else
		val = i;
	  base = 10;
	  break;
	case 'o':
	  val = va_arg(args, unsigned int);
	  base = 8;
	  break;
	case 'x':
	  val = va_arg(args, unsigned int);
	  base = 16;
	  break;
	case 'p':
	  val = (unsigned long) va_arg(args, void *);
	  base = 16;
	  neg = 2;
	  break;
	case 's':
	  str = va_arg(args, char *);
	  break;
	case 'c':
	  num[0] = va_arg(args, int);
	  num[1] = 0;
	  str = num;
	  break;
	case 'm':
	  str = "";
/*  	  str = strerror(errno); */
	  break;
	case 'I':
	  str = ip_ntoa(va_arg(args, unsigned int));
	  break;
	case 'r':
	  f = va_arg(args, char *);
#ifdef ST20TP4
		n = vfmtmsg(buf, buflen + 1, f, va_arg(args, char *));
#else
#ifndef PPC403
	  n = vfmtmsg(buf, buflen + 1, f, va_arg(args, va_list));
#else
	  /* On the powerpc, a va_list is an array of 1 structure */
	  n = vfmtmsg(buf, buflen + 1, f, va_arg(args, void *));
#endif
#endif

	  buf += n;
	  buflen -= n;
	  continue;
	case 't':
	  MhwTime(&t);
	  str = "ctime n'est pas supportée => faire le portage SVP\n";
/*  	  str = ctime(&t); */
	  str += 4;		/* chop off the day name */
	  str[15] = 0;	/* chop off year and newline */
	  break;
	case 'v':		/* "visible" string */
	case 'q':		/* quoted string */
	  quoted = c == 'q';
	  p = va_arg(args, unsigned char *);
	  if (fillch == '0' && prec > 0) {
		n = prec;
	  } else {
		n = net_strlen((char *)p);
		if (prec > 0 && prec < n)
		  n = prec;
	  }
	  while (n > 0 && buflen > 0) {
		c = *p++;
		--n;
		if (!quoted && c >= 0x80) {
		  OUTCHAR('M');
		  OUTCHAR('-');
		  c -= 0x80;
		}
		if (quoted && (c == '"' || c == '\\'))
		  OUTCHAR('\\');
		if (c < 0x20 || (0x7f <= c && c < 0xa0)) {
		  if (quoted) {
			OUTCHAR('\\');
			switch (c) {
			case '\t':	OUTCHAR('t');	break;
			case '\n':	OUTCHAR('n');	break;
			case '\b':	OUTCHAR('b');	break;
			case '\f':	OUTCHAR('f');	break;
			default:
			  OUTCHAR('x');
			  OUTCHAR(hexchars[c >> 4]);
			  OUTCHAR(hexchars[c & 0xf]);
			}
		  } else {
			if (c == '\t')
			  OUTCHAR(c);
			else {
			  OUTCHAR('^');
			  OUTCHAR(c ^ 0x40);
			}
		  }
		} else
		  OUTCHAR(c);
	  }
	  continue;
	default:
	  *buf++ = '%';
	  if (c != '%')
		--fmt;		/* so %z outputs %z etc. */
	  --buflen;
	  continue;
	}
	if (base != 0) {
	  str = num + sizeof(num);
	  *--str = 0;
	  while (str > num + neg) {
		*--str = hexchars[val % base];
		val = val / base;
		if (--prec <= 0 && val == 0)
		  break;
	  }
	  switch (neg) {
	  case 1:
		*--str = '-';
		break;
	  case 2:
		*--str = 'x';
		*--str = '0';
		break;
	  }
	  len = num + sizeof(num) - 1 - str;
	} else {
	  len = net_strlen(str);
	  if (prec > 0 && len > prec)
		len = prec;
	}
	if (width > 0) {
	  if (width > buflen)
		width = buflen;
	  if ((n = width - len) > 0) {
		buflen -= n;
		for (; n > 0; --n)
		  *buf++ = fillch;
	  }
	}
	if (len > buflen)
	  len = buflen;
	net_memcpy(buf, str, len);
	buf += len;
	buflen -= len;
  }
  *buf = 0;
  return buf - buf0;
}
