/* Copyright © 2004 - 2005 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL	
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior  
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

/* 
**  PROJECT   	 : CMA-S
**  PACKAGE  	 : 
**
**  COMPONENT	 : 
**  IDENTIFIER	 : $Id: udp_ip.c,v 1.3 2006/10/18 17:30:50 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 17 Octobre 2006 (12:57) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
/*
 * UDP protocol implementation.
 * Per RFC 768, August, 1980.
 */
#if !defined (WIN32)

#include <port/types.h>
#include <port/MhwNetError.h>
#include <port/internal.h>
#include <util/util.h>

#include <mhwsys/socket.h>
#include <mhwsys/socketvar.h>
#include <mhwsys/sysctl.h>


#include <mhwcore/netinet/in.h>
#include <mhwcore/netinet/in_systm.h>
#include <mhwcore/netinet/ip_var.h>
#include <mhwcore/netinet/ip.h>
#include <mhwcore/netinet/udp.h>
#include <mhwcore/netinet/udp_var.h>

#include <port/in_cksum.h>

int loop_in_cksum(register char* data, register int len);
unsigned short	loop_in_cksum_skip(unsigned char *data, int len, int skip);
int build_udp_header(char* data, int len /* 1316 = 7 * 188 */);


int build_udp_header(char* data, int len /* 1316 = 7 * 188 */) {
	register struct udpiphdr *ui;
	register struct ip *ip;
	int hlen = sizeof (struct ip);

	/*
	 * Fill in mbuf with extended UDP header
	 * and addresses and length put into network format.
	 */
	ui = (struct udpiphdr *)data;

	net_bzero(ui->ui_x1, sizeof(ui->ui_x1));	/* XXX still needed? */
	((struct ip *)ui)->ip_tos = IPTOS_LOWDELAY;	/* XXX */
	ui->ui_pr    = IPPROTO_UDP;
	ui->ui_src.s_addr = (unsigned long) 0xD66B15AC; /* "172.21.107.214" */
	ui->ui_dst.s_addr = (unsigned long) 0x1413A8C0; /* "192.168.19.20"  */
	ui->ui_sport = 0xB822;     /* 8888 */
	ui->ui_dport = 0x0004;     /* 1024 */
	ui->ui_ulen  = htons((unsigned short)len + sizeof(struct udphdr));

	/*
	 * Set up checksum and output datagram.
	 */
	ui->ui_sum = in_pseudo(ui->ui_src.s_addr, ui->ui_dst.s_addr,
						htons((unsigned short)len + sizeof(struct udphdr) + IPPROTO_UDP));

	((struct ip *)ui)->ip_len = sizeof (struct udpiphdr) + len;
	((struct ip *)ui)->ip_ttl = 64;	/* XXX */


	ip = (struct ip *)data;
	ip->ip_vhl = IP_MAKE_VHL(IPVERSION, hlen >> 2);
	hlen = IP_VHL_HL(ip->ip_vhl) << 2;

	ui->ui_sum = loop_in_cksum_skip(data, ip->ip_len, hlen); /* udp checksum */

	ip->ip_len = htons(ip->ip_len);
	ip->ip_off = htons(ip->ip_off);
	ip->ip_sum = 0;

	if (hlen == sizeof(struct ip)) {
	  ip->ip_sum = in_cksum_hdr(ip);
	} else {
	  ip->ip_sum = loop_in_cksum(data, hlen);
	}

	return 0;
}

/*
 * Checksum routine for Internet Protocol family headers (Portable Version).
 *
 * This routine is very heavily used in the network
 * code and should be modified for each CPU to be as fast as possible.
 */

#define ADDCARRY(x)  {if (x > 65535) {x -= 65535;}}
#define REDUCE {l_util.l = sum; sum = l_util.s[0] + l_util.s[1]; ADDCARRY(sum);}

int loop_in_cksum(register char *data, register int len) {
	register unsigned short *w;
	register int sum = 0;
	register int mlen = 0;
	int byte_swapped = 0;
	union {
		char	c[2];
		unsigned short	s;
	} s_util;
	union {
		unsigned short s[2];
		long	l;
	} l_util;

	for (;len;) {
		w = (unsigned short *)data;
		if (mlen == -1) {
			/*
			 * The first byte of this mbuf is the continuation
			 * of a word spanning between this mbuf and the
			 * last mbuf.
			 *
			 * s_util.c[0] is already saved when scanning previous
			 * mbuf.
			 */
			s_util.c[1] = *(char *)w;
			sum += s_util.s;
			w = (unsigned short *)((char *)w + 1);
			mlen = len - 1;
			len--;
		} else
			mlen = len;
		if (len < mlen)
			mlen = len;
		len -= mlen;
		/*
		 * Force to even boundary.
		 */
		if ((1 & (int) w) && (mlen > 0)) {
			REDUCE;
			sum <<= 8;
			s_util.c[0] = *(unsigned char *)w;
			w = (unsigned short *)((char *)w + 1);
			mlen--;
			byte_swapped = 1;
		}
		/*
		 * Unroll the loop to make overhead from
		 * branches &c small.
		 */
		while ((mlen -= 32) >= 0) {
			sum += w[0]; sum += w[1]; sum += w[2]; sum += w[3];
			sum += w[4]; sum += w[5]; sum += w[6]; sum += w[7];
			sum += w[8]; sum += w[9]; sum += w[10]; sum += w[11];
			sum += w[12]; sum += w[13]; sum += w[14]; sum += w[15];
			w += 16;
		}
		mlen += 32;
		while ((mlen -= 8) >= 0) {
			sum += w[0]; sum += w[1]; sum += w[2]; sum += w[3];
			w += 4;
		}
		mlen += 8;
		if (mlen == 0 && byte_swapped == 0)
			continue;
		REDUCE;
		while ((mlen -= 2) >= 0) {
			sum += *w++;
		}
		if (byte_swapped) {
			REDUCE;
			sum <<= 8;
			byte_swapped = 0;
			if (mlen == -1) {
				s_util.c[1] = *(char *)w;
				sum += s_util.s;
				mlen = 0;
			} else
				mlen = -1;
		} else if (mlen == -1)
			s_util.c[0] = *(char *)w;
	}
	if (len)
		MhwTraces(1, "cksum: out of data (len:%d / mlen:%d / sum:0x%x)\n", len, mlen, sum);
	if (mlen == -1) {
		/* The last mbuf has odd # of bytes. Follow the
		   standard (the odd byte may be shifted left by 8 bits
		   or not as determined by endian-ness of the machine) */
		s_util.c[1] = 0;
		sum += s_util.s;
	}
	REDUCE;
	return (~sum & 0xffff);
}

unsigned short	loop_in_cksum_skip(unsigned char *data, int len, int skip) {
	register unsigned short *w;
	register int sum = 0;
	register int mlen = 0;
	int byte_swapped = 0;
	union {
		char	c[2];
		unsigned short	s;
	} s_util;
	union {
		unsigned short s[2];
		long	l;
	} l_util;

	len -= skip;
	mlen = len;
	w = (unsigned short *)(data + skip);
	goto skip_start;

	for (;len;) {
skip_start:
		len -= mlen;
		/*
		 * Force to even boundary.
		 */
		if ((1 & (int) w) && (mlen > 0)) {
			REDUCE;
			sum <<= 8;
			s_util.c[0] = *(unsigned char *)w;
			w = (unsigned short *)((char *)w + 1);
			mlen--;
			byte_swapped = 1;
		}
		/*
		 * Unroll the loop to make overhead from
		 * branches &c small.
		 */
		while ((mlen -= 32) >= 0) {
			sum += w[0]; sum += w[1]; sum += w[2]; sum += w[3];
			sum += w[4]; sum += w[5]; sum += w[6]; sum += w[7];
			sum += w[8]; sum += w[9]; sum += w[10]; sum += w[11];
			sum += w[12]; sum += w[13]; sum += w[14]; sum += w[15];
			w += 16;
		}
		mlen += 32;
		while ((mlen -= 8) >= 0) {
			sum += w[0]; sum += w[1]; sum += w[2]; sum += w[3];
			w += 4;
		}
		mlen += 8;
		if (mlen == 0 && byte_swapped == 0)
			continue;
		REDUCE;
		while ((mlen -= 2) >= 0) {
			sum += *w++;
		}
		if (byte_swapped) {
			REDUCE;
			sum <<= 8;
			byte_swapped = 0;
			if (mlen == -1) {
				s_util.c[1] = *(char *)w;
				sum += s_util.s;
				mlen = 0;
			} else
				mlen = -1;
		} else if (mlen == -1)
			s_util.c[0] = *(char *)w;
	}
	if (len)
		MhwTraces(1, "cksum: out of data\n");
	if (mlen == -1) {
		/* The last mbuf has odd # of bytes. Follow the
		   standard (the odd byte may be shifted left by 8 bits
		   or not as determined by endian-ness of the machine) */
		s_util.c[1] = 0;
		sum += s_util.s;
	}
	REDUCE;
	return (~sum & 0xffff);
}
#endif /* WIN32 */
