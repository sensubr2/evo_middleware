/*
 * Copyright (c) NDS France  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of NDS France.
 */

/*
**  PROJET       : MEDIAHIGHWAY
**  PACKAGE      : mhw
**
**  COMPOSANT    : eth_device.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: eth_device.c,v 1.9 2006/07/03 14:20:06 lelalem Exp $
**
**  CREATION     : 08 Mars 2004 (15:40) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 29 Juin 2006 (13:08) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#ifdef ETHERNET_DEVICE

#include <stdarg.h> /* fichier extern */

#include "common.h" /* !! */
#include "eth_device.h"
#ifdef THREAD_SEQ
#include <port/rt_api.h>
#endif

struct EthernetDescriptor ethernet_desc;
/**
 * returns the client ID if OK
 * otherwise -1 (error case);
 * synchronous call
 */
long ethernet_open (
	long deviceID /* ETHERNET_DEVICE_ID */,
	unsigned long circular_buffer_size,
	unsigned char *mac_addr,
	unsigned int filtre
) {
  long clientID = 0, error = 0, ret = 0, report = 0;
  unsigned char em_addr [128], *p = em_addr;


  MhwTraces (0, "\nopening Ethernet Network Interface with IP address => <%d.%d.%d.%2d>\n", 
			 (((unsigned char*)&filtre) [0] & 0x0FF), (((unsigned char*)&filtre) [1] & 0x0FF),
	         (((unsigned char*)&filtre) [2] & 0x0FF), (((unsigned char*)&filtre) [3] & 0x0FF));

  /* open channel */
  MhwEdliDevice_Open_Channel(&clientID, &error);
  if (error != PROCEDURE_OK) {
	MhwTraces (0, "\nethernet_open : MhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }

  /* open  the device */
  MhwEdliDevice_Open_Device(clientID, deviceID, &error);
  if (error != PROCEDURE_OK) {
	if (error == W_ALREADY_DONE)
	  MhwTraces(0, ("\nethernet_open : device already opened\n"));
	else {
	  MhwTraces(0, "\nethernet_open : MhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	  return PROCEDURE_KO;
	}
  }
  ethernet_desc.deviceID               = deviceID;
  ethernet_desc.clientID               = clientID;
  ethernet_desc.circular_buffer_size   = circular_buffer_size;

  /* configuration de la taille du buffer ciculaire */
  memset (em_addr, 0, 128);

  *p = 0x01; p+=2;
  NET_WRITE_SHORT(p,(short)(16)); /* !! */
  NET_WRITE_INT(p, circular_buffer_size);
  memcpy (p, mac_addr, 6);
  MhwEdliDevice_Call(ethernet_desc.clientID,
					 ethernet_desc.deviceID,
					 ETHERNET_SET_CONFIG,
					 em_addr,
					 NET_NULL,
					 &report,
					 &error);
  if ((error != PROCEDURE_OK) || report != 0) {
	MhwTraces(0, "ethernet_open : ETHERNET_SET_CONFIG <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	return PROCEDURE_KO;
  }

  ret = MhwEdliUnexpectedIO (ethernet_desc.clientID, ethernet_desc.deviceID, EV_ETHERNET_SEND_READY, 0, &ethernet_desc.sendready_ID);
  if (ret == -1) {
	MhwTraces(0, ("ethernet_open : MhwEdliUnexpectedIO(EV_ETHERNET_SEND_READY) \n"));
	return PROCEDURE_KO;
  }

  ret = MhwEdliUnexpectedIO (ethernet_desc.clientID, ethernet_desc.deviceID, EV_ETHERNET_FRAME_READY, 0, &ethernet_desc.frameready_ID);
  if (ret == -1) {
	MhwTraces(0, ("ethernet_open : MhwEdliUnexpectedIO(EV_ETHERNET_FRAME_READY) \n"));
	return PROCEDURE_KO;
  }
  
  MhwNetSleep (3);

  MhwTraces(0, "\nEthernet Network Interface is UP\n");
  return clientID;
}

#ifdef ETH_STAT
static int write_count = 0, write_ok = 0, write_waitIO = 0;
#endif
int ethernet_write (const char *data, short length) {
  long ret = 0, error = 0, report = 0;
  char em_addr [128], *p;

/*    t_MhwEdliIOIdent IoId_TabIn [1]; */
/*    t_MhwEdliIOIdent IoId_TabOut [1]; */

/*    int id_count = 0; */

/*    { */
/*  	int len = 0; */
/*  	MhwTraces(0, "ethernet_write : \n"); */
/*  	while (len < length) */
/*  	  MhwTraces(0, ".%02x", (int)((data [len++]) & 0x000000FF)); */
/*  	MhwTraces(0, "\n"); */
/*    } */

  do {
#ifdef ETH_STAT
	write_count++;
	if ((write_count % 100) == 0) MhwTraces(0, "write_count = %d, write_waitIO = %d, write_ok = %d\n",
											write_count, write_waitIO, write_ok);
#endif

#ifdef THREAD_SEQ
	THREAD_SEQ_SET("TX", 2, 0);
#endif
	p = em_addr;
	NET_WRITE_SHORT(p,(short)(1));      /* 1 seul segment */
	NET_WRITE_SHORT(p,(short)(length)); /* data length */
	NET_WRITE_INT(p,(int)(data));       /* data location*/
	MhwEdliDevice_Call(ethernet_desc.clientID,
					   ethernet_desc.deviceID,
					   ETHERNET_SEND,
					   em_addr,
					   NET_NULL,
					   &report,
					   &error);
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("TX", 2, 1);
#endif

	if (((error != PROCEDURE_OK) || (report != 0)) && (report != E_BUSY)) {
	  MhwTraces(0, "ethernet_write : ETHERNET_SEND <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
	}

	if (report == E_BUSY) { /* the device is busy !! */
	  /* wait until the ethernet device will be free */
#ifdef ETH_STAT
	  write_waitIO++;
#endif
/*  	  IoId_TabIn [0] = ethernet_desc.sendready_ID; */
/*  	  IoId_TabOut [0] = 0; */
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("TXW", 3, 0);
#endif
	  ret = MhwEdliWaitIO/*S*/ (&ethernet_desc.sendready_ID/*IoId_TabIn  , 1, IoId_TabOut, &id_count */);
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("TXW", 3, 1);
#endif
	  if (ret == 0) {
		short p2;
		long p1, prio;

		ret = MhwEdliResultIO (&ethernet_desc.sendready_ID, &prio, &p1, &p2);
		if (ret != 0) {
		  MhwTraces(0, "\n ethernet_write : MhwEdliResultIO error\n");
		  return PROCEDURE_KO;
		} 
	  } else {
		MhwTraces(0, "\n ethernet_write : MhwEdliWaitIO error\n");
		return PROCEDURE_KO;
	  }
	  continue; /* retry to send frame */
	} else
	  break;
  } while (1);

#ifdef ETH_STAT
  write_ok++;
#endif

  return PROCEDURE_OK;
}
#ifdef ETH_STAT
static int read_count = 0, notdone_count = 0, arp_count = 0, our_arp_count = 0, udp_count = 0, forward_count = 0;
#endif
/**
 * data : frame address (output parameter)
 * Returns The Length Of The Frame Without The Ethernet Header
 */
int ethernet_read (char **data) {
  long ret = 0, error = 0, report = 0;
  char rec_addr [128], *p = rec_addr;
  int len = 0;

/*    t_MhwEdliIOIdent IoId_TabIn [1], IoId_TabOut [1]; */
/*    int id_count = 0; */

/*    memset (rec_addr, 0, 128); */

  do {
#ifdef ETH_STAT
	read_count++;
	if ((read_count % 100) == 0) MhwTraces(0, "read_count = %d, notdone_count = %d, arp_count = %d, our_arp_count = %d, udp_count = %d, forward_count = %d\n",
										   read_count, notdone_count, arp_count, our_arp_count, udp_count, forward_count);
#endif
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("RX", 2, 0);
#endif
	MhwEdliDevice_Call(ethernet_desc.clientID,
					   ethernet_desc.deviceID,
					   ETHERNET_RECEIVE,
					   NET_NULL,
					   rec_addr,
					   &report,
					   &error);
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("RX", 2, 1);
#endif
	if (((error != PROCEDURE_OK) || (report != 0)) && (report != E_NOT_DONE)) {
	  MhwTraces(0, "ethernet_read : ETHERNET_RECEIVE <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
	}

	if (report == E_NOT_DONE) { /* no frame is available :-(( !! */
#ifdef ETH_STAT
	  notdone_count++;
#endif

	  /* wait until frame reception */
/*  	  MhwTraces(0, "<Rx> ethernet_read : wait until frame reception ... \n"); */
/*  	  IoId_TabIn [0] = ethernet_desc.frameready_ID; */
/*  	  IoId_TabOut [0] = 0; */
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("RXW", 3, 0);
#endif
	  ret = MhwEdliWaitIO/*S*/ (&ethernet_desc.frameready_ID/*IoId_TabIn  , 1, IoId_TabOut, &id_count */);
#ifdef THREAD_SEQ
	THREAD_SEQ_SET("RXW", 3, 1);
#endif
	  if (ret == 0) {
		short p2;
		long p1, prio;

		ret = MhwEdliResultIO (&ethernet_desc.frameready_ID, &prio, &p1, &p2);
		if (ret != 0) {
		  MhwTraces(0, "\n ethernet_read : MhwEdliResultIO error\n");
		  return PROCEDURE_KO;
		}
	  } else {
		MhwTraces(0, "\n ethernet_read : MhwEdliWaitIO error\n");
		return PROCEDURE_KO;
	  }
	} else { /* valid ethernet frame */
	  p = rec_addr;
	  len = dev_ntohs (*((short*)p));
	  p += sizeof (short);
	  {
		unsigned long d = 0, d_addr = 0;
		memcpy ((char*)&d, p, 4);
		d_addr = dev_ntohl (d);
		*data = (char*)d_addr;
	  }
#ifdef ETH_FILTRE
	  {
		unsigned char * pdata/*   , cc */;
		pdata = *data;
		if (pdata [12] == 0x08) {
		  if (pdata [13] == 0x00) { /* ip protocol */
			if (pdata [30] != -1 && pdata [33] == -1) { /* drop all paquets with destination : xx.xx.xx.FF */
			  /*  			MhwTraces(0, "<Rx> ethernet_read : ip broadcast packet, drop it\n", len); */
			  continue;
			}
			if (pdata [23] == 0x11) { /* drop all udp paquets */
#ifdef ETH_STAT
			  udp_count++;
#endif
			  continue;
			}
		  } else if (pdata [13] == 0x06) { /* arp protocol */
#ifdef ETH_STAT
			arp_count++;
#endif
			if ((pdata [14] == 0x00) && (pdata [15] == 0x01)) { /* type ethernet */
			  if ((pdata [16] == 0x08) && (pdata [17] == 0x00)) { /* IP Paquets */
				if ((pdata [41] != 0xDC)  || (pdata [40] != 0x6B) || (pdata [39] != 0x15) || (pdata [38] != 0xAC)) {
/*  				  MhwTraces(0, "arp : <%d.%d.%d.%d>\n",  */
/*  							(int)(((*data) [38]) & 0x000000FF), (int)(((*data) [39]) & 0x000000FF),  */
/*  							(int)(((*data) [40]) & 0x000000FF), (int)(((*data) [41]) & 0x000000FF)); */
				  continue;
				} else 
#ifdef ETH_STAT
				  our_arp_count++;
#endif
			  } else /* ce n'est pas de l'IP !! */
				continue;
			} else /* le type de matériel n'est pas de l'ethernet !! */
			  continue;
		  } else if (pdata [13] != 0x35) /* rarp protocol */
			continue;
		}
	  }
#endif /* ETH_FILTRE */

/*  	  { */
/*  		int i, j = len > 14 ? 14 : len; */
/*  		MhwTraces(0, "<Rx> ethernet_read : %d bytes received\n", len); */
/*  		MhwTraces(0, "ethernet_read :\n"); */
/*  		while (i < j) */
/*  		  MhwTraces(0, ".%02x", (int)(((*data) [i++]) & 0x000000FF)); */
/*  		MhwTraces(0, "\n"); */
/*  	  } */
#ifdef ETH_STAT
	  forward_count++;
#endif
	  return len;
	}
  } while (1);
}

int ethernet_close (long clientID, long deviceID) {
  long error = 0;
  /* faire le commit pour evtOFF !!! */
  if (clientID == -1)
	clientID = ethernet_desc.clientID;
  /* faire le commit pour l'ensemble des abonnements !!! */
  error = MhwEdliCommitIO (&ethernet_desc.sendready_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	MhwTraces(0, "\nethernet_close : MhwEdliCommitIO  (sendready_ID) WARNING\n");
  ethernet_desc.sendready_ID = (t_MhwEdliIOIdent)-1;

  error = MhwEdliCommitIO (&ethernet_desc.frameready_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	MhwTraces(0, "\nethernet_close : MhwEdliCommitIO  (frameready_ID) WARNING\n");
  ethernet_desc.frameready_ID = (t_MhwEdliIOIdent)-1;

  MhwEdliDevice_Close_Device(clientID, deviceID/* ETHERNET_DEVICE_ID */, &error);
  if (error != PROCEDURE_OK) {
	MhwTraces(0, "\nMhwEdliDevice_Open_Device Error <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }

  MhwEdliDevice_Close_Channel(clientID, &error);
  if (error != PROCEDURE_OK) {
	MhwTraces(0, "\nMhwEdliDevice_Close_Channel Error : <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }
  ethernet_desc.clientID = -1;
  ethernet_desc.deviceID = -1;

  return PROCEDURE_OK;
}

int getMACAddress (char* address) {
  long error = 0, report = 0;
  char rec_addr [128];
  
  if (address == NET_NULL)
	return -1;
  MhwEdliDevice_Call(ethernet_desc.clientID,
					 ethernet_desc.deviceID,
					 ETHERNET_GET_CONFIG,
					 NET_NULL,
					 rec_addr,
					 &report,
					 &error);
  if ((error != PROCEDURE_OK) || report != 0) {
	MhwTraces(0, "getMACAddress : ETHERNET_GET_CONFIG <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	return PROCEDURE_KO;
  }

  memcpy (address, &rec_addr[14], 6);
  return PROCEDURE_OK;
}



/**
 * do nothing. 
 * la connection avec les vrais fcts sera faite +tard
 */
int do_setup (int fd, int local) {
  (void)fd;
  (void)local;
  return 0;
}

long do_open(const char *pathname, int flags, void (*notify)(int)) {
  (void)pathname;
  (void)flags;
  (void)notify;
  return -1;
}

int do_write(int desc, const char* buf, unsigned int count) {
  (void)desc;
  (void)buf;
  (void)count;
  return -1;
}

int do_read (int desc, char* buff, int len, int to) {
  (void)desc;
  (void)buff;
  (void)len;
  return -1;
}

int do_close(int desc) {
  (void) desc;
  return -1;
}

int do_connect (int desc, const char *target) {
  (void)desc;
  (void)target;
  return -1;
}

int do_disconnect(int fd) {
  (void)fd;
  return -1;
}

#endif /* ETHERNET_DEVICE */

