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
**  IDENTIFIER	 : $Id: udp_ip.h,v 1.1 2006/05/03 11:48:46 lelalem Exp $
**
**  CREATION 	 : 
**  AUTHOR	     : 
**
**  MODIFICATION : 24 Avril 2006 (17:09) 
**  BY           : Lahcen ELALEM (lelalem)
**
** DESCRIPTION	 : 
*/
#ifndef _UDP_IP_H_
#define _UDP_IP_H_

/*
 * Udp protocol header.
 * Per RFC 768, September, 1981.
 */
struct udphdr {
	unsigned short	uh_sport;		/* source port */
	unsigned short	uh_dport;		/* destination port */
	unsigned short	uh_ulen;		/* udp length */
	unsigned short	uh_sum;			/* udp checksum */
};

/*
 * Overlay for ip header used by other protocols (tcp, udp).
 */
struct ipovly {
	unsigned char	ih_x1[9];		/* (unused) */
	unsigned char	ih_pr;			/* protocol */
	unsigned short	ih_len;			/* protocol length */
	struct	in_addr ih_src;		/* source internet address */
	struct	in_addr ih_dst;		/* destination internet address */
};

/*
 * UDP kernel structures and variables.
 */
struct	udpiphdr {
	struct 	ipovly ui_i;		/* overlaid ip structure */
	struct	udphdr ui_u;		/* udp header */
};
#define	ui_x1		ui_i.ih_x1
#define	ui_pr		ui_i.ih_pr
#define	ui_len		ui_i.ih_len
#define	ui_src		ui_i.ih_src
#define	ui_dst		ui_i.ih_dst
#define	ui_sport	ui_u.uh_sport
#define	ui_dport	ui_u.uh_dport
#define	ui_ulen		ui_u.uh_ulen
#define	ui_sum		ui_u.uh_sum




/*
 * Definitions for internet protocol version 4.
 * Per RFC 791, September 1981.
 */
#define	IPVERSION	4

/*
 * Structure of an internet header, naked of options.
 */
struct ip {
	unsigned char	ip_vhl;			/* version << 4 | header length >> 2 */
	unsigned char	ip_tos;			/* type of service */
	unsigned short	ip_len;			/* total length */
	unsigned short	ip_id;			/* identification */
	unsigned short	ip_off;			/* fragment offset field */
#define	IP_RF 0x8000			/* reserved fragment flag */
#define	IP_DF 0x4000			/* dont fragment flag */
#define	IP_MF 0x2000			/* more fragments flag */
#define	IP_OFFMASK 0x1fff		/* mask for fragmenting bits */
	unsigned char	ip_ttl;			/* time to live */
	unsigned char	ip_p;			/* protocol */
	unsigned short	ip_sum;			/* checksum */
	struct	in_addr ip_src,ip_dst;	/* source and dest address */
};

#define	IP_MAKE_VHL(v, hl)	((v) << 4 | (hl))
#define	IP_VHL_HL(vhl)		((vhl) & 0x0f)
#define	IP_VHL_V(vhl)		((vhl) >> 4)
#define	IP_VHL_BORING		0x45


unsigned short	htons (unsigned short s) {
#if NET_BYTE_ORDER == NET_BIG_ENDIAN
  return s;
#elif NET_BYTE_ORDER == NET_LITTLE_ENDIAN
  char tab [2];
  tab [0] = ((char*)&s)[1];
  tab [1] = ((char*)&s)[0];
  s = *(unsigned short*)tab;
  return s;
#endif
}

static __inline unsigned short in_pseudo(unsigned int sum, unsigned int b, unsigned int c) {
  sum += b;
  if (sum  <= b) /* carry */
	sum += 1;
  sum += c;
  if (sum  <= c) /* carry */
	sum += 1;

  sum = (sum & 0xffff) + (sum >> 16);
  if (sum > 0xffff)
	sum -= 0xffff;
  return (sum);
}

#define	IPPROTO_UDP		17		/* user datagram protocol */
#define	IPPROTO_IP		0		/* dummy for IP */

#define MHW_ADDC(x) if (sum < x) sum+= 1
static __inline unsigned int in_cksum_hdr(const struct ip *ip) {
	register unsigned int sum = 0;
	register unsigned int *aip = (unsigned int *)ip;

	sum += aip [0];
	MHW_ADDC(aip [0]);
	sum += aip [1];
	MHW_ADDC(aip [1]);
	sum += aip [2];
	MHW_ADDC(aip [2]);
	sum += aip [3];
	MHW_ADDC(aip [3]);
	sum += aip [4];
	MHW_ADDC(aip [4]);

	sum = (sum & 0xffff) + (sum >> 16);
	if (sum > 0xffff)
		sum -= 0xffff;

	return ~sum & 0xffff;
}


#endif /* _UDP_IP_H_ */

