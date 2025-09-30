/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CMCF
*  Task/Module Name    :  crc
*  File Name           :  systemutil_crc32.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   Jul 05 2013   $
*
******************************************************************************/

#ifndef CRC32_H
#define CRC32_H

#include <stdint.h>

/*As per CQ 879519 */
#define crc32  crc32_check
#define get_crc_table  get_crc32_table

/* This computes a 32 bit CRC of the data in the buffer, and returns the
   CRC.  The polynomial used is 0xedb88320. */
const uint32_t  *  get_crc_table(void);
uint32_t  crc32(uint32_t crc, const uint8_t *buf, uint32_t len);

#endif /* CRC32_H */
