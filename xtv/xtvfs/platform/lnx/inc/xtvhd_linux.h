/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTVFS xtvhdlinux header file 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


#ifndef _XTVHD_LINUX_H_
#define _XTVHD_LINUX_H_

#include "xtvtypes.h"
#include "xtvhd.h"


#define SELECT 0xe0	/* drive=0, LBA=1,     (0xa0|DEV_bit|LBA_bit) */
#define ATA_STAT_ERR_BIT 0x01

/* defines for SCSI  */
#define SCSI_CHECK_CONDITION	0x02
#define SCSI_DRIVER_SENSE		0x08
#define SCSI_DRIVER_HARD         0x07


/* defines for SCSI SAT ATA Pass Through */
#define SATL_EXTEND 1
#define SATL_PROTOCOL_NO_DATA (3<<1)
#define SATL_PROTOCOL_PIO_IN (4<<1)
#define SATL_PROTOCOL_PIO_OUT (5<<1)
#define SATL_PROTOCOL_UDMA_IN (10<<1)
#define SATL_PROTOCOL_UDMA_OUT (11<<1)
#define SATL_T_LENGTH_NO_DATA 0
#define SATL_T_LENGTH_FEATURE 1
#define SATL_T_LENGTH_SECTOR_COUNT 2
#define SATL_T_LENGTH_STPSIU 3
#define SATL_BYTE_BLOCK_BYTES 0
#define SATL_BYTE_BLOCK_BLOCKS (1<<2)
#define SATL_T_DIR_OUT 0
#define SATL_T_DIR_IN (1<<3)
#define SATL_CK_COND (1<<5)
#define SATL_OPCODE_12 0xa1
#define SATL_OPCODE_16 0x85
#define SGIO_TIMEOUT 10000  /* msecs */
#define SCSI_SAT16_LEN 16
#define SENSE_BYTES_LEN 32

XSTATUS XHddLnxChangePowerState(int diskno, XTV_POWER_STATE powerState);

#endif  /* _XTVHD_LINUX_H_ */

