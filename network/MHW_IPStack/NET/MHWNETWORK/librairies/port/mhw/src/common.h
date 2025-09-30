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
**  COMPOSANT    : common.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: common.h,v 1.16 2006/11/09 16:39:19 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 09 Novembre 2006 (17:30) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/


#ifndef _PORT_MHW_COMMON_H_
#define _PORT_MHW_COMMON_H_

#define PROCEDURE_OK  0
#define PROCEDURE_KO -1

#include <port/os_dep.h>
#if defined (__FreeBSD__)
#undef __FreeBSD__
#include <MhwEdliDefs.h>
#include <MhwEdliTypes.h>
#include <MhwEdliProto.h>
#include <MhwEdliDliDefs.h>
#define __FreeBSD__ 4
#else
#include <MhwEdliDefs.h>
#include <MhwEdliTypes.h>
#include <MhwEdliProto.h>
#include <MhwEdliDliDefs.h>
#endif

/* vérification de la consomation mémoire (buffer DLI) */
#ifdef DEVICE_BUFFER_DEBUG
/*  void buffer_pool_info (void); */
int buffer_pool_info (int b);
#endif /* DEVICE_BUFFER_DEBUG */

void MhwTraces (int type, const char* msg, ...);
#define PMESSAGE MhwTraces

#define NET_WRITE_INT(buf,data) {          \
{                                          \
  int val = (int)dev_htonl((long)data);                   \
  memcpy (buf, (char*)&val, sizeof (int)); \
  buf += sizeof (int);                     \
}                                          \
}
#define NET_WRITE_SHORT(buf,data) {          \
{                                            \
  short val = dev_htons((short)data);                   \
  memcpy (buf, (char*)&val, sizeof (short)); \
  buf += sizeof (short);                     \
}                                            \
}

/**
 * rate definiton
 */
#define RATE_300    0x00
#define RATE_600    0x01
#define RATE_1200   0x02
#define RATE_2400   0x03
#define RATE_4800   0x04
#define RATE_9600   0x05
#define RATE_19200  0x06
#define RATE_38400  0x07
#define RATE_57600  0x08
#define RATE_115200 0x09
#define RATE_230400 0x0A

/* formatage */
#define DATA_LENGTH        8 /* 8 bits     */
#define MODEM_PARITY       0 /* no parity  */
#define STOP_BIT_COUNT     0 /* 1 stop bit */
#define MODEM_BAUDERATE RATE_115200 /* 115200 bps */

/**
 * common part of the line descriptor
 */
struct common_desc {
  long deviceID; /* XXXX_DEVICE_ID */
  long clientID;

  int databits;      /* number of data bits */ 
  int parity;     /* parity */
  int stop_bits;   /* number of stop_bits */
  int rate;       /* rate */

  int len_buff_data; 
  int freq_data_event;

  /* Mhedli IOs IDs */
  t_MhwEdliIOIdent OFFIo_ID;
  t_MhwEdliIOIdent dataTxIo_ID;
  t_MhwEdliIOIdent dataRxIo_ID;

  int rx_init_done;

  /* read, write and close methods */
  int (*write)(const char*, short);
  int (*read) (char*, int, int);
  int (*close) (long, long);
  void (*notify) (int);
  int connected;
  int connecting;
  int interrupt; /* 1 : meaning => stop all; 0 : normal functionning; */
};

__inline struct common_desc *net_getDeviceInstance (void);
int attachDevice (
	long clientID,
	int disposition, int device /* 0x1 : unimodem*/, 
	int dbits,      /* number of data bits */ 
	int parity,     /* parity */
	int stop_bits,   /* number of stop_bits */
	int rate,       /* rate */
	int susp_mode       /* suspend of communication line */
);
int setInternalParameters (
	int len_buff_cmd,
	int len_buff_data,
	int delay_between_char,
	int freq_cmd_event,
	int freq_data_event
);

/* temporaire */
unsigned long	dev_htonl (unsigned long l);
unsigned short	dev_htons (unsigned short s);
unsigned long	dev_ntohl (unsigned long l);
unsigned short	dev_ntohs (unsigned short s);

#endif /* _PORT_MHW_COMMON_H_ */

