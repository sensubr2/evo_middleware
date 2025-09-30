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
**  COMPOSANT    : modem.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: modem.h,v 1.9 2005/11/22 15:15:56 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 22 Novembre 2005 (15:16) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _PORT_MHW_MODEM_H_
#define _PORT_MHW_MODEM_H_

#include <MhwEdliTypes.h>

long mdm_open (long deviceID /* UNIMODEM_DEVICE_ID */, int disposition, char *init_cmd, int idle /* idle time in sec*/, int baude_rate, void (*notify) (int));
long mdm_appendATcmd(char* cmd);
int  mdm_close (long clientID, long deviceID);
int  mdm_write (const char *data, short length);
int  mdm_read (char *data, int length, int timeout);
int  mdm_connect (char* target, int timeout /*sec*/);
int  mdm_disconnect (void);
int  mdm_getPattern (int idx, char* pattern, unsigned int buff_length);
int  mdm_getMTU(void);
int  mdm_init(void);
int  mdm_reserve(void);
int  mdm_release(void);

#define INTERNAL_MDM 0x0
#define EXTERNAL_MDM 0x1

#define INIT_COMMAND_LEN 128

struct ModemDescriptor {
  struct common_desc common;

  /* specific modem */
  t_MhwEdliIOIdent commandIo_ID;
  t_MhwEdliIOIdent disconnectIo_ID;

  int disposition;

  int ack_count;
  char ack_patterns[16][32]; 
  int nack_count;
  char nack_patterns[16][32];

  char pause_char;
  int  pause_delay;

  int len_buff_cmd;
  int delay_between_char; /* command mode*/ 
  int freq_cmd_event; 

  char initCommand [INIT_COMMAND_LEN]; /*!?!? dont exceed this length limit please :o) (atmE0)*/
  int idleTime;
};

__inline struct common_desc *mdm_getDeviceInstance (void);

#endif /* _PORT_MHW_MODEM_H_ */
