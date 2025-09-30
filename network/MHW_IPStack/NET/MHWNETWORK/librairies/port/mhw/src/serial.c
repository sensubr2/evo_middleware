/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : mhw
**
**  COMPOSANT    : serial.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: serial.c,v 1.17 2006/11/09 17:19:50 lelalem Exp $
**
**  CREATION     : 08 Mars 2004 (15:40) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 09 Novembre 2006 (18:19) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/

#include <stdarg.h> /* fichier extern */
#include <port/types.h>

#include "common.h"
#include "serial.h"

#undef __FreeBSD__
#include <protofMhwEdliAll.h>
#define __FreeBSD__ 4

#ifdef NET_DEBUG
static void rate_msg (char *msg, int rate);
#endif

/* méthodes internes */
static int serial_attachDevice (
	long clientID,
	int device /* 0x1 : SERIAL*/, 
	int dbits,      /* number of data bits */ 
	int parity,     /* parity */
	int stop_bits,   /* number of stop_bits */
	int rate       /* rate */
	);
static int serial_setInternalParameters (
	int len_buff_data,
	unsigned char freq_data_event
	);
static int serialOFF (int error);

struct SerialDescriptor serial_desc;
__inline struct common_desc *serial_getDeviceInstance () {
  return (struct common_desc*)(&serial_desc);
}

/* paramettres internes */ /* on ne doit pas jouer avec ça :-)))*/ /* ne sont pas accéssible à l'user ! */
#define DATA_BUFFER_SIZE       1536 /* = MTU / MRU */
#define DATA_EVT_FREQUENCY        1 /* data event frequency */

/* implémentation */
/*
 * returns the client ID if OK
 * otherwise -1 (error case);
 * synchronous call
 */
long serial_open (
	long deviceID /* UNIMODEM_DEVICE_ID */,
	int idle, /* idle time in sec*/
	void (*notify) (int)
) {
  long clientID, error, ret;

#ifdef NET_DEBUG
  PMESSAGE (0, "\n >>>>> serial_open [%ld] <<<<<\n", deviceID);
#endif
  serial_desc.common.deviceID = deviceID;
  serial_desc.common.rx_init_done = 0;

  /* open channel */
  MhwEdliDevice_Open_Channel(&clientID, &error);
  if (error != PROCEDURE_OK) {
	PMESSAGE (0, "\nserial_open : MhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }

  /* open  the device */
  MhwEdliDevice_Open_Device(clientID, deviceID, &error);
  if (error != PROCEDURE_OK) {
	if (error == W_ALREADY_DONE)
	  PMESSAGE(0, "\nserial_open : device already opened\n");
	else {
	  PMESSAGE(0, "\nserial_open : MhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	  return PROCEDURE_KO;
	}
  }
  serial_desc.common.clientID    = clientID;

  /* attach the unimodem device to the internal or external modem */
  error = serial_attachDevice (clientID, 1/* SERIAL_device */, DATA_LENGTH, MODEM_PARITY, STOP_BIT_COUNT, MODEM_BAUDERATE);
  if (error != 0)
	return PROCEDURE_KO;
  /* set internal parameters */
  error = serial_setInternalParameters (DATA_BUFFER_SIZE, DATA_EVT_FREQUENCY);
  if (error != 0)
	return PROCEDURE_KO;

  ret = MhwEdliUnexpectedIO (serial_desc.common.clientID, serial_desc.common.deviceID, EV_SERIAL_OFF, 0, &serial_desc.common.OFFIo_ID);
  if (ret == -1) {
	PMESSAGE(0, "serial_open : MhwEdliUnexpectedIO(EV_SERIAL_OFF) \n");
	return PROCEDURE_KO;
  }

  ret = MhwEdliUnexpectedIO (serial_desc.common.clientID, serial_desc.common.deviceID, EV_SERIAL_RECEIVE, 0, &serial_desc.common.dataRxIo_ID);
  if (ret == -1) {
	PMESSAGE(0, "serial_open : MhwEdliUnexpectedIO(EV_SERIAL_RECEIVE) \n");
	return PROCEDURE_KO;
  }
  serial_desc.common.write  = serial_write;
  serial_desc.common.read   = serial_read;
  serial_desc.common.close  = serial_close;
  serial_desc.common.notify = notify;

  /* flow control */
  setFlowControl ();

#ifdef WIN_PPP
/*  #if	((defined (WIN_PPP)) && (defined (NO_MODEM))) */
  /* eh oui le monde micro crote nécessite des choses proprios */
  { /*
	  le RING à la windows est conditionné par une macro définit à la compile !! c'est une solution temporaire : 
	  si on branche un modem deriere la ligne serie => deadline
	  il faut detecter le fait de vouloir utiliser la liaison serie directement sans modem avec un flags lors de l'ouverture de la liaison
	  cela va être fait dans la version 1.2.0.
	*/
	char buf [128];
	int l = 0;
	PMESSAGE (1, "\ndev__open : 3 x CLIENT\n");
	MhwNetSleep (3);
	serial_write ("CLIENT", 6); /* RING à la windows */
	serial_write ("CLIENT", 6); /* RING à la windows */
	serial_write ("CLIENT", 6); /* RING à la windows */
	PMESSAGE (1, "dev__open : reading ...\n", l, buf);
	l = serial_read (buf, 128, 0); /* RING à la windows */
	if (l > 0) {
	  buf [l] = 0;
	  PMESSAGE (1, "dev__open : receive => (%d) [%s]\n", l, buf);
	} else
	  PMESSAGE (1, "dev__open : receive error !! <expected : CLIENTSERVER>\n");
  }
#endif

  return clientID;
}

/*
 * disposition : INTERNAL_MDM or EXTERNAL_MDM
 */
int serial_attachDevice (
	long clientID,
	int device, /* 0x1 : SERIAL_device*/
	int dbits,      /* number of data bits */ 
	int parity,     /* parity */
	int stop_bits,  /* number of stop_bits */
	int rate
) {
  long error = 0, report = 0;
  char em_addr [8], *p;

#ifdef NET_DEBUG
  PMESSAGE(0, "serial_attachDevice >>\n");
#endif

  p = em_addr;
  *p = *((char *)(&device));    p++;   /* device Identifier    */
  *p = *((char *)(&dbits));     p++;   /* number of data bits  */
  *p = *((char *)(&parity));    p++;   /* parity               */
  *p = *((char *)(&stop_bits)); p++;   /* number of stop bits  */
  *p = *((char *)(&rate));      p++;   /* transmission rate    */
  *p = 0; p++;                         /* OFF*/

    MhwEdliDevice_Call(clientID,
            SERIAL_DEVICE_ID,
            SERIAL_SET_LINK,
            em_addr,
            NET_NULL,
            &report,
            &error);
    if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE(0, "serial_attachDevice : SERIAL_SET_LINK <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
    }

	serial_desc.common.databits    = dbits;
	serial_desc.common.parity      = parity;
	serial_desc.common.stop_bits   = stop_bits;
	serial_desc.common.rate        = rate;
#ifdef NET_DEBUG
	{
	  char *parity_msg   = parity == 0 ? "NONE" : (parity == 1 ? "EVEN" : (parity == 2 ? "ODD" : "???"));
	  char *stop_bits_msg = stop_bits == 0 ? "1" : (stop_bits == 1 ? "1.5" : (stop_bits == 2 ? "2" : "???"));
	  char ratemsg[16];
	  rate_msg (ratemsg, rate);

	  PMESSAGE (0, "\r\n\t[number of data bits : %d]\r\n\t[parity : %s]\r\n\t[number of stop bits : %s]\r\n\t[transmission rate : %s]\r\n", 
				dbits, parity_msg, stop_bits_msg, ratemsg);
	}
#endif
	return PROCEDURE_OK;
}

int serial_setInternalParameters (
	int len_buff_data,
	unsigned char freq_data_event /* x 100 msec */
) {
  long error, report;
  char em_addr [32], *p;


#ifdef NET_DEBUG
  PMESSAGE(0, "serial_setInternalParameters >>\n");
#endif
  p = em_addr;
  *p = freq_data_event;         p++;               /* timeout */
  NET_WRITE_INT(p,len_buff_data);      /* size in bytes of the data buffer                  (par default 1536)*/

    MhwEdliDevice_Call(serial_desc.common.clientID,
            SERIAL_DEVICE_ID,
            SERIAL_SETUP,
            em_addr,
            NET_NULL,
            &report,
            &error);
    if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE(0, "serial_setInternalParameters : SERIAL_SETUP <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
    }

	serial_desc.common.len_buff_data      = len_buff_data; 
	serial_desc.common.freq_data_event    = freq_data_event;

	return PROCEDURE_OK;
}

static int flow_control_state = 0; /* flow control : [1 => active / 0 => not active] */
void flow_control_activation (int state) {
  if (state) flow_control_state = 1;
  else       flow_control_state = 0;
}

/* flow control */
int setFlowControl () {
  long error, report;
  char p;

  MhwEdliDevice_Call(serial_desc.common.clientID,
					 SERIAL_DEVICE_ID,
					 SERIAL_HWR_CTRL,
					 &p,
					 NET_NULL,
					 &report,
					 &error);
  if ((error != PROCEDURE_OK) || (report != 0)) {
	PMESSAGE(0, "\nsetFlowControl : SERIAL_HWR_CTRL <error code = 0x%08lx / call report = 0x%08lx>\n", error, report);
	return PROCEDURE_KO;
  }
#ifdef NET_DEBUG
  if (flow_control_state == 0) PMESSAGE(2, "\nFLOW CONTROL NOT ACTIVE");
  else                         PMESSAGE(2, "\nFLOW CONTROL ACTIVE");
#endif
  return PROCEDURE_OK;
}


int serial_write (const char *data, short length) {
  long ret, error, report;
  char em_addr [2048], *p;
  int len = 0;
  t_MhwEdliIOIdent IoId_TabIn [1];
  t_MhwEdliIOIdent IoId_TabOut [1];
  int id_count;

  p = em_addr;
  *p = 5; p++; /* 1 sec !! : timeout */
  NET_WRITE_SHORT(p,(short)(length /*  + 1 */ /* l'ajout de '\r' => +1*/));
  memcpy (p, data, length);
  p += length;
/*    *p = '\n'; */

 ret = MhwEdliStartIO (serial_desc.common.clientID, serial_desc.common.deviceID, SERIAL_SEND, 0, em_addr, NET_NULL, &report, &error, &serial_desc.common.dataTxIo_ID);
  if ((ret != 0) || (error != PROCEDURE_OK) || (report != 0)) {
	PMESSAGE(0, "serial_write : MhwEdliStartIO(UNIMODEM_SEND) error = 0x%08lx, report = 0x%08lx", error, report);
	return PROCEDURE_KO;
  }

  /* attente de l'envoi des data */
  IoId_TabIn [0] = serial_desc.common.dataTxIo_ID;
  IoId_TabOut [0] = 0;
  ret = MhwEdliWaitIOS (IoId_TabIn, 1, IoId_TabOut, &id_count);
  if (ret == 0) {
	short p2;
	long p1, prio;

	ret = MhwEdliResultIO (&serial_desc.common.dataTxIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 != 0) {
		PMESSAGE(0, "\n serial_write error : [0x%08x (%d octets sent)]\n", p2, p1);
		return -p2;
	  } else {
		/*  len           = p1 - 1 */ /* '\r' il ne compte pas pour les couches superieures */;
		len = length; /* BUG DLI*/
	  }
	} else {
	  PMESSAGE(0, "\n serial_write : MhwEdliResultIO error\n");
	  return PROCEDURE_KO;
	}
  } else {
	PMESSAGE(0, "\n serial_write : MhwEdliWaitIO error\n");
	MhwEdliCancelIO (&serial_desc.common.dataTxIo_ID);
	return PROCEDURE_KO;
  }
#ifdef SERIAL_STAT
	MhwTraces (0, "OUT : %8d \n", length);
#endif
  return len;
}

#define MAX_RX_LEN 1536
static char rx_buffer [MAX_RX_LEN];
static char *rx_current;
static int rx_count;

int serial_read (char *data, int length, int to) {
  long ret;
  int len, x, serial_off = 0, copy_len = 0;
  t_MhwEdliIOIdent IoId_TabIn [2];
  t_MhwEdliIOIdent IoId_TabOut [2];
  int id_count;

  if (serial_desc.common.rx_init_done == 0) {
	rx_current = rx_buffer;
	rx_count = 0;
	serial_desc.common.rx_init_done = 1;
  }

  /* voir s'il y a des data dans le cache ?*/
  if (rx_count != 0) { /* si oui : copier les data et retour immediat */
	if (length <= rx_count)
	  memcpy (data, rx_current, copy_len = length);
	else 
	  memcpy (data, rx_current, copy_len = rx_count);

	/* remise à jour du cache */
	rx_current += copy_len;
	rx_count   -= copy_len;
	length     -= copy_len;
	if (rx_count == 0) rx_current = rx_buffer; /* cache vide */
#ifdef SERIAL_STAT
	MhwTraces (0, "IN  : %8d\n", copy_len);
#endif
	return copy_len;
  }

  /* le cache est vide */
  /* attendre l'arrivé des datas */
  IoId_TabIn [0] = serial_desc.common.dataRxIo_ID;
  IoId_TabIn [1] = serial_desc.common.OFFIo_ID;
  IoId_TabOut [0] = IoId_TabOut [1] = 0;
  ret = MhwEdliTimedWaitIOS (IoId_TabIn, 2, to, IoId_TabOut, &id_count);
  if (ret == 0) {
	short p2;
	long p1, prio;

	ret = MhwEdliResultIO (&serial_desc.common.OFFIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 != E_NO_BUFFER) {
		serialOFF (p2);
		serial_off = 1;
	  } else {
		PMESSAGE(0, "\n La DLI dit qu'elle n'a plus de buffer !!!\n");
#ifdef DEVICE_BUFFER_DEBUG
		buffer_pool_info (1);
#endif /* DEVICE_BUFFER_DEBUG */
	  }
/*  	  ret = MhwEdliWaitIO (&serial_desc.common.dataRxIo_ID); */
/*  	  if (ret != 0) */
/*  		return -1; */
	}

	ret = MhwEdliResultIO (&serial_desc.common.dataRxIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  char *p = (char*)p1;
	  
	  x = len           = dev_ntohs (*((short*)p)); p += sizeof (short);

	  if (length <= len)
		memcpy (data, p, copy_len = length);
	  else
		memcpy (data, p, copy_len = len);
	  len -= copy_len;

	  /* cacher le reste des data */
	  if (len != 0)	{
		memcpy (rx_buffer, p + copy_len, len);
		rx_current = rx_buffer;
		rx_count   = len;
	  }
#ifdef DEVICE_BUFFER_DEBUG
	  {
		char c = *(char*)(p1 - 31);
		PMESSAGE(0, "Free Buffer <addr : 0x%08x / used : %d / flags : %d / len : %d>\n", 
				 (int)p1, buffer_pool_info (0), ((int)(c)&0xFF), x);
	  }
/*  	  buffer_pool_info (1); */
#endif /* DEVICE_BUFFER_DEBUG */
	  MhwEdliDevice_Free_Buffer (serial_desc.common.clientID, (char*)p1, &ret);
	  if (ret) PMESSAGE(0, "\nserial_read : MhwEdliDevice_Free_Buffer2 error => 0x%08lx\n", ret);
/*  	  buffer_pool_info (); */
	} else {
	  PMESSAGE(0, "\n serial_read : MhwEdliResultIO ERROR\n");
	  return PROCEDURE_KO;
	}
  } else {
	PMESSAGE(0, "\n serial_read : MhwEdliWaitIO error\n");
	return PROCEDURE_KO;
  }

  if (serial_off == 0)  {
#ifdef SERIAL_STAT
	MhwTraces (0, "IN  : %8d\n", copy_len);
#endif
	return copy_len;
  } else              return -1;
}

int serialOFF (int error) {
  PMESSAGE(0, "\n serialOFF : EV_SERIAL_OFF event => the DSR signal is not active, parity error or framing error (cause : 0x%08x)\n", error);
/*    serial_close (serial_desc.common.clientID, serial_desc.common.deviceID); */  
  if (serial_desc.common.notify != NET_NULL) 
	serial_desc.common.notify (NET_DISCONNECTED);
  return 0;
}

int serial_close (long clientID, long deviceID) {
  long error;
  /* faire le commit pour evtOFF !!! */

  /* faire le commit pour l'ensemble des abonnements !!! */
  error = MhwEdliCommitIO (&serial_desc.common.OFFIo_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	PMESSAGE(0, "\nserial_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
  error = MhwEdliCommitIO (&serial_desc.common.dataTxIo_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	PMESSAGE(0, "\nserial_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
  error = MhwEdliCommitIO (&serial_desc.common.dataRxIo_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	PMESSAGE(0, "\nserial_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");

  MhwEdliDevice_Close_Device(clientID, deviceID/* UNIMODEM_DEVICE_ID */, &error);
  if (error != PROCEDURE_OK) {
	PMESSAGE(0, "\nMhwEdliDevice_Open_Device Error <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }
  MhwEdliDevice_Close_Channel(clientID, &error);
  if (error != PROCEDURE_OK) {
	PMESSAGE(0, "\nMhwEdliDevice_Close_Channel Error : <0x%08lx>\n", error);
	return PROCEDURE_KO;
  }
  serial_desc.common.clientID = -1;
  serial_desc.common.deviceID = -1;
  return PROCEDURE_OK;
}

#ifdef NET_DEBUG
void rate_msg (char *msg, int rate) {
  switch (rate) {
  case 0 :
	memcpy (msg, "   300", 6);
	break;

  case 1 :
	memcpy (msg, "   600", 6);
	break;
	
  case 2 :
	memcpy (msg, "  1200", 6);
	break;
	
  case 3 :
	memcpy (msg, "  2400", 6);
	break;
	
  case 4 :
	memcpy (msg, "  4800", 6);
	break;
	
  case 5 :
	memcpy (msg, "  9600", 6);
	break;
	
  case 6 :
	memcpy (msg, " 19200", 6);
	break;
	
  case 7 :
	memcpy (msg, " 38400", 6);
	break;
	
  case 8 :
	memcpy (msg, " 57600", 6);
	break;
	
  case 9 :
	memcpy (msg, "115200", 6);
	break;
	
  default :
	memcpy (msg, "??????", 6);
  }
  msg [6] = 0;
}
#endif /* NET_DEBUG */
