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
**  COMPOSANT    : modem.c
**  VERSION      : 
**
**  IDENTIFIER   : $Id: modem.c,v 1.28 2006/08/02 13:07:57 rduhem Exp $
**
**  CREATION     : 08 Mars 2004 (15:40) 
**  AUTEUR       : Lahcen ELALEM (lelalem)
**
**  MODIFICATION : 04 Mai 2006 (17:12) 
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
#include <port/os_dep.h>
#include <port/MhwNetError.h>

#undef __FreeBSD__
#include <MhwEdliDefs.h>
#include <MhwEdliTypes.h>
#include <MhwEdliProto.h>
#include <MhwEdliDliDefs.h>
#include <protofMhwEdliAll.h>
#include <MHOK.h>
#define __FreeBSD__ 4
#include "common.h"
#include "modem.h"

/* cache interne */
#define MAX_RX_LEN 8*1024
static char rx_buffer [MAX_RX_LEN];
static char *rx_current;
static int rx_count;


/* maximum transmit unit */
#define MODEM_MTU 2048

/* méthodes internes */
static int setPatterns (
	int count,
	char *patterns [],
	int type /* UNIMODEM_EVENT_PATTERN / UNIMODEM_ACK_PATTERN / UNIMODEM_NACK_PATTERN*/
	);
static int setPauseChar (char c, int delay);
static int mdm_attachDevice (
	long clientID,
	int disposition, int device /* 0x1 : unimodem*/, 
	int dbits,      /* number of data bits */ 
	int parity,     /* parity */
	int stop_bits,   /* number of stop_bits */
	int rate,       /* rate */
	int susp_mode       /* suspend of communication line */
	);
static int mdm_setInternalParameters (
	int len_buff_cmd,
	int len_buff_data,
	int delay_between_char /* command mode */,
	int freq_cmd_event,
	int freq_data_event
	);
static long writeATCommand (char *command, short length, int type /* UNIMODEM_ACTION / UNIMODEM_CMD */, int timeout);
static int mdmOFF (int error); 

struct ModemDescriptor mdm_desc;

__inline struct common_desc *mdm_getDeviceInstance () {
  return (struct common_desc*)(&mdm_desc);
}

static char *default_patterns [] = {
  "ACK", "OK", "READY", "CONNECT", "HANG", "RING", 
	/* NACK Patterns */
  "NACK", "KO", "NO CARRIER", "Idle Timeout", "ERROR", "NO DIAL TONE", "BUSY", "NO ANSWER", "DELAYED", "NO LINE", "BLACKLISTED", "NO DIALTONE"
};
/* le nombre des ack et nack sont remis à jours à la mano.*/
static int  ack_patt = 6;
static int  nack_patt = 12;
#define DLI_BUFFER_HEADER 6
/* paramettres internes */ /* on ne doit pas jouer avec ça :-)))*/ /* ne sont pas accéssible à l'user ! */
#define CMD_BUFFER_SIZE        1024 /* cmd buffer*/
#define DATA_BUFFER_SIZE       1536 /* = MTU / MRU */
#define DELAY_BETWEEN_CMD_CHAR    0 /* delay in ms between char of command*/
#define CMD_EVT_FREQUENCY	    150 /* 500 / 2000 */ /* cmd event frequency */
#define DATA_EVT_FREQUENCY      100 /* 1000 */ /* data event frequency */

/* donnees reservation du modem */
static MHOK_pthread_mutex_t resmdm_mutex = MHOK_PTHREAD_MUTEX_INITIALIZER;
static int mdmInitialized = 0;
static int mdm_lock = -1;

/* implémentation */

/*
 * Once the modem has been initialised with mdm_open, but before it gets connected, it can be usefull
 * to send more AT commands. mdm_appendATcmd allows to do that.
*/

long mdm_appendATcmd(char* cmd){
  long error;
  PMESSAGE(1, "mdm_appendATcmd: send init command : <%s>\n", cmd);
  error = writeATCommand (cmd, strlen (cmd), UNIMODEM_ACTION, 0/* default 2 min */);
  if (error != 0) {
	PMESSAGE(0, "mdm_appendATcmd : init command Error\n");
	return (int)error;
  }
  return 0;
}

/*
 * returns the client ID if OK
 * otherwise -1 (error case);
 * synchronous call
 */
long mdm_open (
	long deviceID /* UNIMODEM_DEVICE_ID */,
	int disposition,
	char *init_cmd, 
	int idle, /* idle time in sec*/
	int baude_rate,
	void (*notify) (int)
) {
  long clientID, error, ret;
  int len = 0;
  char *str = NET_NULL;

  PMESSAGE (1, "\n >>>>> opening modem <<<<<\n");
  if (mdm_reserve() != PROCEDURE_OK)
  {
      PMESSAGE (0, ("\n!!! Modem already in use\n"));
      return PROCEDURE_KO;
  }

  mdm_desc.common.connected = 0;
  mdm_desc.common.connecting = 0;
  mdm_desc.common.deviceID = deviceID;
  mdm_desc.common.rx_init_done = 0;

  rx_count = 0;
  memset (rx_buffer, 0, MAX_RX_LEN);

  /* open channel */
  MhwEdliDevice_Open_Channel(&clientID, &error);
  if (error != PROCEDURE_OK) {
	PMESSAGE (0, "\nMhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	return NET_ENXIO;
  }

  /* open  the device */
  MhwEdliDevice_Open_Device(clientID, deviceID, &error);
  if (error != PROCEDURE_OK) {
	if (error == W_ALREADY_DONE)
	  PMESSAGE(0, "\ndevice already opened\n");
	else {
	  PMESSAGE(0, "\nMhwEdliDevice_Open_Channel Error : <0x%08lx>\n", error);
	  return NET_ENXIO;
	}
  }
  mdm_desc.common.clientID    = clientID;
  mdm_desc.disposition = disposition;

  /* 
   * préparation de la commande d'initialisation pour le modem
   */
  str = mdm_desc.initCommand;
  memset (str, 0, INIT_COMMAND_LEN);
  if (init_cmd) {
	len = strlen(init_cmd);
	strcat(str, init_cmd);
  } else
	strcat(str, "AT");
  /* il faut trouver une manière géénérique pour programmer le temps d'inactivité */
  /*  if (idle > 0) */ /*le registre S30 n'a pas tjrs la même fonction .!.?.!.?*/
/*  	sprintf(&(str[strlen (str)]), "S30=%03d", idle / 10);  *//* il faut vérifier la portabilité !!*/

  /* set ACK / NACK / EVENT Patterns */
  error = setPatterns (ack_patt, &default_patterns[0], UNIMODEM_ACK_PATTERN);
  if (error < 0) {PMESSAGE(0, "\nsetPatterns error\n"); return NET_ENXIO; }
  error = setPatterns (nack_patt, &default_patterns[ack_patt], UNIMODEM_NACK_PATTERN);
  if (error < 0) {PMESSAGE(0, "\nsetPatterns error\n"); return NET_ENXIO; }
  {
	int count_ev_patt = (ack_patt + nack_patt) > 16 ? 16 : (ack_patt + nack_patt); /* on ne peut pas dépasser 16 patterns <= spec DLI */
	error = setPatterns (count_ev_patt, default_patterns, UNIMODEM_EVENT_PATTERN);
  }
  if (error < 0) {PMESSAGE(0, "\nsetPatterns error\n"); return NET_ENXIO; }

  /* set char pause and the associated delay */
  error = setPauseChar (',', 1000 /* 1 sec */);

  if (baude_rate == 0)
	baude_rate = MODEM_BAUDERATE;
  /* attach the unimodem device to the internal or external modem */
  error = mdm_attachDevice (clientID, disposition, 1 /* unimodem */, 
					  DATA_LENGTH, MODEM_PARITY, STOP_BIT_COUNT, baude_rate, 0/* suspend mode OFF */);
  /* set internal parameters */
  error = mdm_setInternalParameters (CMD_BUFFER_SIZE, DATA_BUFFER_SIZE, DELAY_BETWEEN_CMD_CHAR,
								 CMD_EVT_FREQUENCY, DATA_EVT_FREQUENCY);

/*     int MhwEdliUnexpectedIO ( long Device_Id, long Event_Code, long Event_Priority, t_MhwEdliIOIdent *PtIO_Id ); */
  ret = MhwEdliUnexpectedIO (mdm_desc.common.clientID, mdm_desc.common.deviceID, EV_UNIMODEM_OFF, 0, &mdm_desc.common.OFFIo_ID);
  if (ret == -1) {
	PMESSAGE(0, "mdm_write : MhwEdliUnexpectedIO(EV_UNIMODEM_OFF) \n");
	return NET_ENXIO;
  }

  ret = MhwEdliUnexpectedIO (mdm_desc.common.clientID, mdm_desc.common.deviceID, EV_UNIMODEM_RCV, 0, &mdm_desc.common.dataRxIo_ID);
  if (ret == -1) {
	PMESSAGE(0, "mdm_open : MhwEdliUnexpectedIO(EV_UNIMODEM_RCV) \n");
	return NET_ENXIO;
  }

  mdm_desc.common.write  = mdm_write;
  mdm_desc.common.read   = mdm_read;
  mdm_desc.common.close  = mdm_close;

  mdm_desc.common.notify = notify;
	
  PMESSAGE(1, "port.mhw.modem.mdm_open : init command : <%s>\n", mdm_desc.initCommand);
  error = writeATCommand (mdm_desc.initCommand, strlen (mdm_desc.initCommand), UNIMODEM_ACTION, 0 /*default 2 min*/);
  if (error != 0) {
	PMESSAGE(0, "port.mhw.modem.mdm_open : init command Error\n");
	return (int)error;
  }

  PMESSAGE(1, "port.mhw.modem.mdm_open : [client id= %d]", clientID);
  return clientID;
}

/*
 * type =
 * 0 : ACK   => UNIMODEM_ACK_PATTERN
 * 1 : NACK  => UNIMODEM_NACK_PATTERN
 * 2 : EVENT => UNIMODEM_EVENT_PATTERN
 */
int setPatterns (int count, char *patterns [], int type) {
  char buffer [2048]; /* pour la programation des patterns */ /* pas de danger, aucune recurssivité */
  char *p = buffer, *t = 0;
  int i, pattern_len;
  long error, report;

  if (type == UNIMODEM_ACK_PATTERN)  { mdm_desc.ack_count  = 0; t = "ACK"; }
  if (type == UNIMODEM_NACK_PATTERN) { mdm_desc.nack_count = 0; t = "NACK"; }
  if (t == 0) t = "EVENT";

  p = buffer;
  *p = *((char *)(&(mdm_desc.disposition))); p++; /* EXTERNAL or INTERNAL */
  *p = *((char *)(&(count))); p++; /* patterns count */
  
  for (i = 0; i < count; i++) {
	pattern_len = strlen (patterns[i]);
	*p = *((char *)(&(pattern_len)));     p++; /* pattern length */
	memcpy (p, patterns[i], pattern_len); p += pattern_len; /* pattern */
	if (type == UNIMODEM_ACK_PATTERN)  memcpy (mdm_desc.ack_patterns [i], patterns[i], pattern_len);
	if (type == UNIMODEM_NACK_PATTERN) memcpy (mdm_desc.nack_patterns [i], patterns[i], pattern_len);
  }

  MhwEdliDevice_Call(mdm_desc.common.clientID, mdm_desc.common.deviceID,
			  type, buffer, NET_NULL,
			  &report, &error);
  if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE(0, "setPatterns => %s patterns <error : 0x%08lx / call report : 0x%08lx>", t, error, report);
	  return -1;
  }
  if (type == UNIMODEM_ACK_PATTERN)  mdm_desc.ack_count  = count;
  if (type == UNIMODEM_NACK_PATTERN) mdm_desc.nack_count = count;

  return PROCEDURE_OK /* 0 */;
}

int setPauseChar (char c, int delay) {
  long error, report;
  char em_addr [8], *p;
  p = em_addr;
  *p = *((char *)(&(mdm_desc.disposition))); p++; /* EXTERNAL or INTERNAL */
  *p = c; p++; /* pause character  */
  NET_WRITE_INT(p,delay);

  MhwEdliDevice_Call(mdm_desc.common.clientID, mdm_desc.common.deviceID,
			  UNIMODEM_CHAR_SET, em_addr, NET_NULL,
			  &report, &error);
  if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE((int)report, "setPauseChar : <error = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
  }

  mdm_desc.pause_char  = c;
  mdm_desc.pause_delay = delay;

  return PROCEDURE_OK;
}

/*
 * disposition : INTERNAL_MDM or EXTERNAL_MDM
 */
int mdm_attachDevice (
	long clientID,
	int disposition, int device /* 0x1 : unimodem*/, 
	int dbits,      /* number of data bits */ 
	int parity,     /* parity */
	int stop_bits,  /* number of stop_bits */
	int rate,       /* rate */
	int susp_mode   /* suspend of communication line */
) {
  long error, report;
  char em_addr [8], *p;

  p = em_addr;
  *p = *((char *)(&disposition)); p++; /* EXTERNAL or INTERNAL */
  *p = *((char *)(&device)); p++;      /* device Identifier    */
  *p = *((char *)(&dbits)); p++;       /* number of data bits    */
  *p = *((char *)(&parity)); p++;      /* parity    */
  *p = *((char *)(&stop_bits)); p++;   /* number of stop bits   */
  *p = *((char *)(&rate)); p++;        /* transmission rate   */
  *p = 0; p++;                         /* OFF*/

    MhwEdliDevice_Call(clientID,
            UNIMODEM_DEVICE_ID,
            UNIMODEM_SET_LINK,
            em_addr,
            NET_NULL,
            &report,
            &error);
    if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE(0, "mdm_attachDevice : UNIMODEM_SET_LINK <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
    }

	mdm_desc.disposition = disposition;
	mdm_desc.common.databits    = dbits;
	mdm_desc.common.parity      = parity;
	mdm_desc.common.stop_bits   = stop_bits;
	mdm_desc.common.rate        = rate;

	return PROCEDURE_OK;
}

int mdm_setInternalParameters (
	int len_buff_cmd,
	int len_buff_data,
	int delay_between_char /* command mode */,
	int freq_cmd_event,
	int freq_data_event
) {
  long error, report;
  char em_addr [32], *p;

  p = em_addr;
  *p = *((char *)(&mdm_desc.disposition));         p++;               /* EXTERNAL or INTERNAL */

  NET_WRITE_INT(p,len_buff_cmd);       /* size in bytes of the command buffer               (par default 1024)*/
  NET_WRITE_INT(p,len_buff_data);      /* size in bytes of the data buffer                  (par default 1536)*/
  NET_WRITE_INT(p,delay_between_char); /* delay in ms inserted between each char of command (par defaul     0) */
  NET_WRITE_INT(p,freq_cmd_event);     /* delay between event linked to command             (par defaul   100) */
  NET_WRITE_INT(p,freq_data_event);    /* delay between event linked to data                (par defaul    25) */

    MhwEdliDevice_Call(mdm_desc.common.clientID,
            UNIMODEM_DEVICE_ID,
            UNIMODEM_SET,
            em_addr,
            NET_NULL,
            &report,
            &error);
    if ((error != PROCEDURE_OK) || (report != 0)) {
	  PMESSAGE(0, "mdm_setInternalParameters : UNIMODEM_SET <error code = 0x%08lx / call report = 0x%08lx>", error, report);
	  return PROCEDURE_KO;
    }

	mdm_desc.len_buff_cmd       = len_buff_cmd;
	mdm_desc.common.len_buff_data      = len_buff_data; 
	mdm_desc.delay_between_char = delay_between_char; /* command mode*/ 
	mdm_desc.freq_cmd_event     = freq_cmd_event; 
	mdm_desc.common.freq_data_event    = freq_data_event;

	return PROCEDURE_OK;
}

/*
 * synchronous calls : writeATCommand & mdm_write & mdm_read
 */
static char commandCB_buffer [256];
static int commandCB_buffer_length = 0;
long writeATCommand (char *command, short length, int type /* UNIMODEM_ACTION / UNIMODEM_CMD */, int timeout) {
  long error, report, ret;
  char em_addr [128], *p; /**/
  t_MhwEdliIOIdent IoId_TabIn [2];
  t_MhwEdliIOIdent IoId_TabOut [2];
  int id_count;

  p = em_addr;
  *p = *((char *)(&(mdm_desc.disposition))); p++; /* EXTERNAL or INTERNAL */

  if (timeout == 0) timeout = 120000; /* 2 min si l'utilisateur ne précise rien*/
  NET_WRITE_INT(p,timeout);
  NET_WRITE_SHORT(p,(short)(length+1));
  memcpy (p, command, length);
  p += length;
  *p = '\r'; /* '\n' ne fonctionne pas / il faut obligatoirement '\r' */

  /* lancement de la command */
  ret = MhwEdliStartIO (mdm_desc.common.clientID, mdm_desc.common.deviceID, type, 0, em_addr, NET_NULL, &report, &error, &mdm_desc.commandIo_ID);
  if (ret == -1 || (error != PROCEDURE_OK) || (report != 0)) {
	PMESSAGE(0, "writeATCommand : error = 0x%08lx, report = 0x%08lx", error, report);
	return NET_EIO;
  }

  /* attente réponse à la commande */
  IoId_TabIn [0] = mdm_desc.commandIo_ID;
  IoId_TabIn [1] = mdm_desc.common.OFFIo_ID;
  IoId_TabOut [0] = IoId_TabOut [1] = 0;
  ret = MhwEdliWaitIOS (IoId_TabIn, 2, IoId_TabOut, &id_count);
  if (ret == 0) {
	long prio, p1 = 0; 
	short p2 = 0;

	ret = MhwEdliResultIO (&mdm_desc.common.OFFIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 != E_NO_BUFFER) {
		mdmOFF (p2);
		error = NET_ECONNABORTED;
	  } else {
		PMESSAGE(1, "\n Il n y a plus de BUFFER DLI : E_NO_BUFFER !!!\n");
#ifdef DEVICE_BUFFER_DEBUG
		buffer_pool_info (1);
#endif /* DEVICE_BUFFER_DEBUG */
		error = NET_ENOBUFS;
	  }
	  MhwEdliCommitIO (&mdm_desc.commandIo_ID, NET_NULL, NET_NULL);
	  return error;
	}
	
	ret = MhwEdliResultIO (&mdm_desc.commandIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  char pattern_index, *mdm_type;
	  short pattern_off = 0, len = 0;
/* 	  char *dli_buffer = (char*)p1; */

	  p = (char*)p1;
	  if (p2 != 0) { /* E_TIME_OUT / E_NOT_DONE */
		if (p2 == E_TIME_OUT) {
		  PMESSAGE(1, "\n writeATCommand : E_TIME_OUT\n");
		  return NET_ETIMEDOUT;
		}
		if (p2 == E_NOT_DONE) {
		  PMESSAGE(1, "\n writeATCommand : E_NOT_DONE\n");
		  return NET_EIO; /*command aborted */
		}
	  }
	  
	  mdm_type      = ((*p == 1) ? "EXTERNAL" : "INTERNAL"); p++;
	  pattern_index = *p; p++;
	  pattern_off   = dev_ntohs (*((short*)p)); p += sizeof (short);
	  len           = dev_ntohs (*((short*)p)); p += sizeof (short);
	  /* memset (commandCB_buffer, 0, 256); */ /* !? */
	  memcpy (commandCB_buffer, p, (len < 255 ? len : 255));
	  commandCB_buffer [(len < 255 ? len : 255)] = 0;
/* 	  PMESSAGE(1, "\n writeATCommand (%s modem) => response (length=%d) : (to do)\n", mdm_type, len); */
/* 	  if (p2 == 0) */
/* 		PMESSAGE(1, "\n writeATCommand => patt index %d / offset : %d / org patt : <%s> / recv patt : <%s>\n",pattern_index-1, pattern_off - DLI_BUFFER_HEADER, */
/* 				 default_patterns[pattern_index-1], &commandCB_buffer[pattern_off - DLI_BUFFER_HEADER]); */
/* 	  PMESSAGE(1, "\n writeATCommand => toute la data : <%s>\n", commandCB_buffer); */

	  /* release of dli buffers */
/* 	  memset (dli_buffer, 0, len); */
	  PMESSAGE(1, "\n writeATCommand : MhwEdliDevice_Free_Buffer(0x%x8)\n", p1);
	  MhwEdliDevice_Free_Buffer (mdm_desc.common.clientID, (char*)p1, &error);
	  if (error /*Free_Buffer*/)
		PMESSAGE(0, "\nwriteATCommand : MhwEdliDevice_Free_Buffer1 error => 0x%08lx\n", error);

/*  	  DUMP_IO(commandCB_buffer,len,writeATCommand); */

	  if (p2 != 0) { /* E_BUFFER_FULL / E_NACK / E_NOT_DONE / E_NO_MATCH */
		if (p2 == E_NACK) {
/* 		  PMESSAGE(1, "\n writeATCommand => NACK Pattern : org : [%s] / recv : [%s]\n", mdm_desc.nack_patterns [pattern_index-1], &commandCB_buffer[pattern_off - DLI_BUFFER_HEADER]); */
		  return ((long)pattern_index-1);
		} else { /* (p2 == E_BUFFER_FULL) || (p2 == E_NO_MATCH)) */
/* 		  PMESSAGE(1, "\n writeATCommand => E_BUFFER_FULL / E_NO_MATCH : [%s]\n", commandCB_buffer); */
		  commandCB_buffer_length = len;
		  return ((long)mdm_desc.nack_count + 1);
		}
	  } else { /* >>> command OK <<<*/
/* 		PMESSAGE(1, "\n writeATCommand => ACK Pattern : org:[%s] / recv:[%s]\n", mdm_desc.ack_patterns [pattern_index-1], &commandCB_buffer[pattern_off - DLI_BUFFER_HEADER]); */
		return PROCEDURE_OK;
	  }
	} else {
	  PMESSAGE(0, "\n writeATCommand : MhwEdliResultIO ERROR\n");
	  return NET_EIO;
	}
  } else {
	PMESSAGE(0, ("\n writeATCommand : MhwEdliWaitIO ERROR\n"));
	return NET_EIO;
  }
}

int  mdm_getMTU(void) {
  return MODEM_MTU;
}

/**
 * Dans le cas d'une erreur
 *
 */
int mdm_getPattern (int idx, char* pattern, unsigned int buff_length) {
  unsigned int patt_len = 0, out_len = -1;
  char *source = NET_NULL;
  unsigned int count = (mdm_desc.common.connected == 0)? mdm_desc.nack_count : mdm_desc.ack_count;
  
  if (idx == (count + 1))
  { /* The index is out of patterns array bounds*/
	  out_len = (commandCB_buffer_length > buff_length) ? buff_length : commandCB_buffer_length;
	  source = commandCB_buffer;
  }
  else
  { /* If connected, get pattern from ack array. Else get pattern from nack array */
    if (idx >= 0 && idx < count)
      source = (mdm_desc.common.connected == 0)? mdm_desc.nack_patterns[idx] : mdm_desc.ack_patterns[idx];

    if (source)
    {
      patt_len = strlen (source);
      out_len = (patt_len <= buff_length) ? patt_len : buff_length;	
      memcpy (pattern, source, out_len);

      if (out_len >= 0 && out_len < buff_length)
        pattern[out_len] = 0;
    }
  }
  return out_len;
}

/*  static unsigned int evt_rx = 0; */
/*  static unsigned int evt_tx = 0; */
int mdm_write (const char *data, short length) {
  long ret, error, report;
  char em_addr [MODEM_MTU + 128], *p; /* tableau  volontairement mis dans la pile */
  int len = 0;

  if (length > MODEM_MTU) {
	PMESSAGE(0, "port.mhw.modem.mdm_write : ERROR >>>>> data too BIG\n");
	return NET_EMSGSIZE;
  }
/*    PMESSAGE(2, "port.mhw.modem.mdm_write : writing %d bytes\n", length); */
  if (mdm_desc.common.connected == 0) {
	PMESSAGE(0, "port.mhw.modem.mdm_write : ERROR => modem not connected\n");
	return NET_EIO;
  }

/*    PMESSAGE(0, "\n\tmdm_write <%d : %d>\n",++evt_tx, length); */
  p = em_addr;
  *p = *((char *)(&(mdm_desc.disposition))); p++; /* EXTERNAL or INTERNAL */

  NET_WRITE_SHORT(p,(short)(length /*  + 1  *//* l'ajout de '\n' => +1*/));
  memcpy (p, data, length);
  p += length;
/*    *p = '\n'; */

 ret = MhwEdliStartIO (mdm_desc.common.clientID, mdm_desc.common.deviceID, UNIMODEM_SEND, 0, em_addr, NET_NULL, &report, &error, &mdm_desc.common.dataTxIo_ID);
  if (ret != 0 || (error != PROCEDURE_OK) || (report != 0)) {
	PMESSAGE(0, "port.mhw.modem.mdm_write : MhwEdliStartIO(UNIMODEM_SEND) error = 0x%08lx, report = 0x%08lx", error, report);
	return NET_EIO;
  }

/*    PMESSAGE(0, "\tmdm_write mise en attente\n"); */
  /* attente de l'envoi des data */
  ret = MhwEdliWaitIO (&mdm_desc.common.dataTxIo_ID);
  if (ret == 0) {
	short p2;
	long p1, prio;

	ret = MhwEdliResultIO (&mdm_desc.common.dataTxIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 != 0) {
		PMESSAGE(0, "port.mhw.modem.mdm_write : ERROR => [0x%08x]\n", p2);
		return NET_EIO;
	  } else
		len           = (int)(p1 /*  - 1 */) /* '\n' il ne compte pas pour les couches superieures */;
	} else {
	  PMESSAGE(0, "port.mhw.modem.mdm_write : MhwEdliResultIO ERROR\n");
	  return NET_EIO;
	}
  } else {
	PMESSAGE(0, "port.mhw.modem.mdm_write : MhwEdliWaitIO ERROR\n");
	MhwEdliCancelIO (&mdm_desc.common.dataTxIo_ID);
	return NET_EIO;
  }
/*   PMESSAGE(2, "port.mhw.modem.mdm_write : %d bytes are written\n", len); */
  return len;
}

int mdm_read (char *data, int length, int to) {
  long ret, error;
  int len, x, copy_len = 0, pattern_idx = 0;
  t_MhwEdliIOIdent IoId_TabIn [2];
  t_MhwEdliIOIdent IoId_TabOut [2];
  int id_count;

/*   PMESSAGE(0, "port.mhw.modem.mdm_read : user request => %d bytes and timeout = %d msec\n", length, to); */
  if (mdm_desc.common.connected == 0) {
	PMESSAGE(1, "port.mhw.modem.mdm_read : modem not connected\n");
	return NET_EIO;
  }

/*    PMESSAGE(0, "\n\tmdm_read <%d>\n", ++evt_rx); */
  if (mdm_desc.common.rx_init_done == 0) {
	memset (rx_buffer, 0, MAX_RX_LEN);
	rx_current = rx_buffer;
	rx_count = 0;
	mdm_desc.common.rx_init_done = 1;
  }

  /* voir s'il y a des data dans le cache ?*/
  if (rx_count != 0) { /* si oui : copier les data et retour immediat */
/* 	PMESSAGE(0, "port.mhw.modem.mdm_read : cache state => %d bytes available\n", rx_count); */
	if (length <= rx_count)
	  memcpy (data, rx_current, copy_len = length);
	else 
	  memcpy (data, rx_current, copy_len = rx_count);

	/* remise à jour du cache */
	rx_current += copy_len;
	rx_count   -= copy_len;
	length     -= copy_len;
	if (rx_count == 0) rx_current = rx_buffer; /* cache vide */
/* 	PMESSAGE(1, "port.mhw.modem.mdm_read : %d bytes from cache\n", copy_len); */
	return copy_len;
  }

/*   PMESSAGE(1, "port.mhw.modem.mdm_read : start I/O request\n", copy_len); */
  /* le cache est vide */
  /* attendre l'arrivé des data */
  IoId_TabIn [0] = mdm_desc.common.dataRxIo_ID;
  IoId_TabIn [1] = mdm_desc.common.OFFIo_ID;
  IoId_TabOut [0] = IoId_TabOut [1] = 0;

#ifdef USE_MHEDLI_TIMEOUT
  ret = MhwEdliTimedWaitIOS (IoId_TabIn, 2, (int)to, IoId_TabOut, &id_count);
#else
  ret = MhwEdliWaitIOS (IoId_TabIn, 2, IoId_TabOut, &id_count);
#endif

  if (ret == 0) {
	short p2;
	long p1, prio;

	ret = MhwEdliResultIO (&mdm_desc.common.OFFIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 != E_NO_BUFFER) {
 		mdmOFF (p2);
		error = NET_ECONNABORTED;
	  } else {
		PMESSAGE(1, "\n Il n y a plus de BUFFER DLI : E_NO_BUFFER !!!\n");
#ifdef DEVICE_BUFFER_DEBUG
		buffer_pool_info (1);
#endif /* DEVICE_BUFFER_DEBUG */
		error = NET_ENOBUFS;
	  }
	  return (int)error;
	}

	ret = MhwEdliResultIO (&mdm_desc.common.dataRxIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  unsigned char pattern_index;
	  char *p = (char*)p1, *mdm_type;
	  unsigned short pattern_off = 0;
/* 	  char *dli_buffer = p; */

	  mdm_type      = ((*p == 1) ? "EXTERNAL" : "INTERNAL"); p++;
	  pattern_index = *p; p++;
	  pattern_off   = dev_ntohs (*((short*)p)); p += sizeof (short);
	  x = len       = dev_ntohs (*((short*)p)); p += sizeof (short);

	  if ((pattern_index != 0xFF) && (pattern_off != 0xFFFF)) {
/* 		PMESSAGE(1, "port.mhw.modem.mdm_read (%s modem)", mdm_type); */
		if (pattern_index >= mdm_desc.ack_count) { /* nack pattern */
/* 		  PMESSAGE (1, "port.mhw.modem.mdm_read => NACK Pattern : org:[%s] / recv:[%s]\n", mdm_desc.nack_patterns [(pattern_index - 1) - mdm_desc.ack_count], &p[pattern_off - DLI_BUFFER_HEADER]); */
/* 		  PMESSAGE (1, "port.mhw.modem.mdm_read => NACK Pattern : toute la data:[%s]\n", p); */
		  pattern_idx = (pattern_index - 1 - mdm_desc.ack_count) << 16;
		} else {
/* 		  PMESSAGE (1, "port.mhw.modem.mdm_read => ACK Pattern : org:[%s] / recv:[%s] / (data length = %d)\n", mdm_desc.ack_patterns [pattern_index - 1], &p[pattern_off-DLI_BUFFER_HEADER], len); */
		}
	  }

/* 	  { */
/* 		char buff [256]; */
/* 		char *t = len > 255 ? " ..." : ""; */
/* 		int i = len > 255 ? 255 : len; */
/* 		memcpy (buff, p, i); */
/* 		buff [i] = 0; */
/* 		if (len > 255) PMESSAGE (1, "port.mhw.modem.mdm_read => ACK Pattern : toute la data:(len = %d)[%s%s]\n", i, buff, t); */
/* 	  } */
	  if (length <= len) {
		memcpy (data, p, copy_len = length);
	  } else { 
		memcpy (data, p, copy_len = len);
	  }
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
	  /* release of DLI BUFFERs */
/* 	  memset (dli_buffer, 0, len); */
	  PMESSAGE(1, "\nport.mhw.modem.mdm_read : MhwEdliDevice_Free_Buffer(0x%x8)\n", p1);
	  MhwEdliDevice_Free_Buffer (mdm_desc.common.clientID, (char*)p1, &ret);
	  if (ret) PMESSAGE(0, "port.mhw.modem.mdm_read : MhwEdliDevice_Free_Buffer2 error => 0x%08lx\n", ret);
/*  	  buffer_pool_info (); */
	} else {
	  PMESSAGE(0, "port.mhw.modem.mdm_read : MhwEdliResultIO ERROR\n");
	  return NET_EIO;
	}
  } else {
#ifdef USE_MHEDLI_TIMEOUT
	if (to > 0) return NET_ETIMEDOUT;
	else 
	  if (to == -1) return NET_EWOULDBLOCK;
	else
	  return NET_EIO;
#else
	return NET_EIO;
#endif
  }

/*   PMESSAGE(0, "port.mhw.modem.mdm_read : <%d> bytes received\n", copy_len); */
  if (pattern_idx) {
	copy_len |= pattern_idx;
/* 	PMESSAGE(0, "port.mhw.modem.mdm_read : pattern index => %d\n", pattern_idx); */
  }
  return copy_len;
}

int mdm_connect (char* target, int timeout /*sec*/) {
  long  error;

  if (mdm_desc.common.connected || mdm_desc.common.connecting) {
	PMESSAGE(1, "port.mhw.modem.mdm_connect : modem already connected or connection in progress : nothing to do\n", mdm_desc.initCommand);
	return PROCEDURE_OK;
  }

  mdm_desc.common.connecting = 1;

/*    PMESSAGE(1, "port.mhw.modem.mdm_connect : disconnect the modem first\n"); */
/*    error = writeATCommand ("ATH0", 4, UNIMODEM_ACTION, 60000); */
/*    if (error != 0) { */
/*  	PMESSAGE(0, "port.mhw.modem.mdm_connect : ATH0 cmd Error\n"); */
/*  	return PROCEDURE_KO; */
/*    } */

/*   PMESSAGE(1, "port.mhw.modem.mdm_connect : init commant : <%s>\n", mdm_desc.initCommand); */
/*   error = writeATCommand (mdm_desc.initCommand, strlen (mdm_desc.initCommand), UNIMODEM_ACTION, 60000); */
/*   if (error != 0) { */
/* 	PMESSAGE(0, "port.mhw.modem.mdm_connect : init command Error\n"); */
/* 	return (int)error; *//*!!*/
/*   } */

  PMESSAGE(1, "port.mhw.modem.mdm_connect : calling target : <%s>\n", target);
  error = writeATCommand (target, strlen (target), UNIMODEM_ACTION, timeout*1000);
  if (error != 0) {
	mdm_desc.common.connecting = 0;
	PMESSAGE(1, "port.mhw.modem.mdm_connect : connect Error (%d)\n", error);
	return (int)error;/*!!*/
  }

  PMESSAGE(1, "port.mhw.modem.mdm_connect : modem connected\n");
  mdm_desc.common.connecting = 0;
  mdm_desc.common.connected = 1;

  return PROCEDURE_OK;
}

int mdm_disconnect () {
  long ret, error, report;
  char em_addr [1], *p;

  if ((mdm_desc.common.connected == 0) && (mdm_desc.common.connecting == 0)) {
	PMESSAGE(1, "port.mhw.modem.mdm_disconnect : modem not connected and no connection in progress => nothing to do\n");
	return  PROCEDURE_OK;
  }
/*    PMESSAGE(1, "port.mhw.modem.mdm_disconnect ...\n"); */
/*    if (mdm_desc.common.connected) { */
/*    PMESSAGE(1, "port.mhw.modem.mdm_disconnect : sending \"+++\" ...\n"); */
/*  	mdm_write ("+++", 3); */
/*  	MhwNetSleep (1); */
/*    } */
  rx_count = 0;
  memset (rx_buffer, 0, MAX_RX_LEN);
  mdm_desc.common.connecting = 0;
  mdm_desc.common.connected = 0;
  p = em_addr;
  *p = *((char *)(&(mdm_desc.disposition))); /* EXTERNAL or INTERNAL */

  PMESSAGE(1, "port.mhw.modem.mdm_disconnect : MhwEdliStartIO ...\n");
 ret = MhwEdliStartIO (mdm_desc.common.clientID, mdm_desc.common.deviceID, UNIMODEM_DISCONNECT, 0, em_addr, NET_NULL, &report, &error, &mdm_desc.disconnectIo_ID);
  if (ret != 0 || (error != PROCEDURE_OK) || (report != 0)) {
	PMESSAGE(0, "port.mhw.modem.mdm_disconnect : MhwEdliStartIO(UNIMODEM_DISCONNECT) error = 0x%08lx, report = 0x%08lx", error, report);
	return NET_EIO;
  }

  /* attente de la deconnection */
  PMESSAGE(1, "port.mhw.modem.mdm_disconnect : MhwEdliWaitIO ... [id=0x%08x]\n", mdm_desc.disconnectIo_ID);
  ret = MhwEdliWaitIO (&mdm_desc.disconnectIo_ID);
  if (ret == 0) {
	short p2;
	long p1, prio;

	PMESSAGE(1, "port.mhw.modem.mdm_disconnect : MhwEdliResultIO ... [id=0x%08x]\n", mdm_desc.disconnectIo_ID);
	ret = MhwEdliResultIO (&mdm_desc.disconnectIo_ID, &prio, &p1, &p2);
	if (ret == 0) {
	  if (p2 == E_BAD_VALUE) {
		PMESSAGE(1, "port.mhw.modem.mdm_disconnect : MhwEdliResultIO [ret == 0 / p2 == E_BAD_VALUE]\n");
		return PROCEDURE_KO;
	  }
	  if ((p2 == E_REFUSED) || (p2 == 0)) {
		if (p2 == E_REFUSED) /* already done */
		  PMESSAGE(1, "port.mhw.modem.mdm_disconnect : MhwEdliResultIO [p2 == 0x%08x (E_REFUSED <already done>)]\n", p2);
		if (p2 == 0) /* procedure completed */
		  PMESSAGE(1, "port.mhw.modem.mdm_disconnect : procedure completed\n");
		mdm_desc.common.connected = 0;
		return PROCEDURE_OK; /* OK */
	  }
	} else {
	  PMESSAGE(0, "\nport.mhw.modem.mdm_disconnect : MhwEdliResultIO error\n");
	}
  } else {
	PMESSAGE(0, "\nport.mhw.modem.mdm_disconnect : MhwEdliWaitIO error\n");
  }
  return NET_EIO;
}

int mdmOFF (int error) {
  PMESSAGE(1, "port.mhw.modem.mdmOFF : CARRIER LOST / cause : 0x%08x\n", error);
/*    mdm_close (mdm_desc.common.clientID, mdm_desc.common.deviceID); */  
  if ((mdm_desc.common.connected || mdm_desc.common.connecting) && (mdm_desc.common.notify != NET_NULL)) {
	mdm_desc.common.notify(NET_DISCONNECTED);
  }
  return 0;
}

int mdm_close (long clientID, long deviceID) {
  long error;

  /* faire le commit pour evtOFF !!! */

  rx_count = 0;
  memset (rx_buffer, 0, MAX_RX_LEN);

  PMESSAGE(1, "\nport.mhw.modem.mdm_close call : [device id = %d / client id = %d]", deviceID, clientID);
  if ((mdm_desc.common.clientID == -1) && (mdm_desc.common.deviceID == -1)) {
	PMESSAGE(1, "\nport.mhw.modem.mdm_close : modem not opened");
	return PROCEDURE_OK;
  }
  /* faire le commit pour l'ensemble des abonnements !!! */
  error = MhwEdliCommitIO (&mdm_desc.common.OFFIo_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	PMESSAGE(0, "\nmdm_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
  error = MhwEdliCommitIO (&mdm_desc.common.dataRxIo_ID, NET_NULL, NET_NULL);
  if (error != PROCEDURE_OK)
	PMESSAGE(0, "\nmdm_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
  if (mdm_desc.common.connected || mdm_desc.common.connecting) {
	error = MhwEdliCommitIO (&mdm_desc.commandIo_ID, NET_NULL, NET_NULL);
	if (error != PROCEDURE_OK)
	  PMESSAGE(0, "\nmdm_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
	error = MhwEdliCommitIO (&mdm_desc.common.dataTxIo_ID, NET_NULL, NET_NULL);
	if (error != PROCEDURE_OK)
	  PMESSAGE(0, "\nmdm_close : MhwEdliCommitIO  (unimodemOFFIo) WARNING\n");
  }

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
  mdm_desc.common.clientID = -1;
  mdm_desc.common.deviceID = -1;

  mdm_release();

  return PROCEDURE_OK;
}

/* XXX
 * les fonctions suivantes sont temporaire en attendant un systeme
 * de reservation global de ressource pour l'ensemble des threads
 * utilisateurs
 */

int mdm_init()
{
    if (MHOK_pthread_mutex_init(&resmdm_mutex, NET_NULL) != 0)
        return PROCEDURE_KO;
    mdmInitialized = 1;
    return PROCEDURE_OK;
}


int mdm_reserve()
{
    MHOK_pthread_t caller = MHOK_pthread_self();
    int ret = PROCEDURE_KO;

    if (!mdmInitialized)
        mdm_init();

    PMESSAGE(0, "nmdm : thread 0x%x try to reserve modem", (unsigned int)caller);
    if (MHOK_pthread_mutex_lock(&resmdm_mutex) != 0)
        return PROCEDURE_KO;

    if (mdm_lock == -1)
    {
        mdm_lock = 1;
        PMESSAGE(0, "mdm : modem reserved ");
        ret = PROCEDURE_OK;/* pas reseve */
    } 
    else
    {
        PMESSAGE(0, "mdm : ERROR modem already reserved");
        ret = PROCEDURE_KO;/* reserve par un autre thread */
    }
        
    MHOK_pthread_mutex_unlock(&resmdm_mutex);

    return ret;
}

int mdm_release()
{
    MHOK_pthread_t caller = MHOK_pthread_self();
    int ret = PROCEDURE_KO;

    PMESSAGE(0, "\nmdm : thread 0x%x try to release", (unsigned int)caller); 
    if (MHOK_pthread_mutex_lock(&resmdm_mutex) != 0)
        return PROCEDURE_KO;

    if (mdm_lock == -1)
    {
        ret = PROCEDURE_OK;/* pas reseve */
    } 
    else
    {
        mdm_lock = -1;
        ret = PROCEDURE_OK;/* c'est lui qui le possede, c'est bon */
    }
    PMESSAGE(0, "mdm : modem released");
        
    MHOK_pthread_mutex_unlock(&resmdm_mutex);

    return ret;
}

